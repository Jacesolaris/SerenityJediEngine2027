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

#ifdef SP_GAME
/*****************************************************************************
 * name:		snd_dma.c
 *
 * desc:		main control for any streaming sound output device
 *
 *
 *****************************************************************************/
#include "server/exe_headers.h"
#include "q_profile.h"
#endif
/*****************************************************************************
 * name:		snd_dma.c
 *
 * desc:		main control for any streaming sound output device
 *
 *
 *****************************************************************************/
#include "sdl/sdl_sound.h"
#ifndef SP_GAME
#include "q_profile.h"
#endif
#include "client/snd_local.h"
#ifdef SP_GAME
#include "client/cl_mp3.h"
#else
#include "client/cl_mp3.h"
#endif
#include "client/snd_music.h"
#ifndef SP_GAME
#include "client/client.h"
#endif
#define __STDC_FORMAT_MACROS
#include <cinttypes>
#if defined(_WIN32)
#include <windows.h>
#endif

#ifdef SP_GAME
static void S_Play_f();
static void S_SoundList_f();
static void S_Music_f();
static void S_StopMusic_f();
static void S_SetDynamicMusic_f();

void S_Update_();
void S_StopAllSounds();
static void S_UpdateBackgroundTrack();
#else
qboolean s_shutUp = qfalse;

static void S_Play_f(void);
static void S_SoundList_f(void);
static void S_Music_f(void);
static void S_StopMusic_f(void);
static void S_SetDynamicMusic_f(void);

void S_Update_();
void S_StopAllSounds(void);
static void S_UpdateBackgroundTrack(void);
#endif
sfx_t* S_FindName(const char* name);
static int SND_FreeSFXMem(sfx_t* sfx);

extern qboolean Sys_LowPhysicalMemory();

//////////////////////////
//
// vars for bgrnd music track...
//
constexpr int iMP3MusicStream_DiskBytesToRead = 10000; //4096;
constexpr int iMP3MusicStream_DiskBufferSize = iMP3MusicStream_DiskBytesToRead * 2; //*10;

#ifdef SP_GAME
using MusicInfo_t = struct
{
#else
using MusicInfo_t = struct MusicInfo_s
{
#endif
	qboolean bIsMP3;
	//
	// MP3 specific...
	//
	sfx_t sfxMP3_Bgrnd;
	MP3STREAM streamMP3_Bgrnd;
	// this one is pointed at by the sfx_t's ptr, and is NOT the one the decoder uses every cycle
	channel_t chMP3_Bgrnd; // ... but the one in this struct IS.
	//
	// MP3 disk streamer stuff... (if music is non-dynamic)
	//
	byte byMP3MusicStream_DiskBuffer[iMP3MusicStream_DiskBufferSize];
	int iMP3MusicStream_DiskReadPos;
	int iMP3MusicStream_DiskWindowPos;
	//
	// MP3 disk-load stuff (for use during dynamic music, which is mem-resident)
	//
	byte* pLoadedData; // Z_Malloc, Z_Free	// these two MUST be kept as valid/invalid together
	char sLoadedDataName[MAX_QPATH]; //  " " " " "
	int iLoadedDataLen;
	//
	// remaining dynamic fields...
	//
	int iXFadeVolumeSeekTime;
	int iXFadeVolumeSeekTo; // when changing this, set the above timer to Sys_Milliseconds().
	//	Note that this should be thought of more as an up/down bool rather than as a
	//	number now, in other words set it only to 0 or 255. I'll probably change this
	//	to actually be a bool later.
	int iXFadeVolume; // 0 = silent, 255 = max mixer vol, though still modulated via overall music_volume
	float fSmoothedOutVolume;
	qboolean bActive; // whether playing or not
	qboolean bExists; // whether was even loaded for this level (ie don't try and start playing it)
	//
	// new dynamic fields...
	//
	qboolean bTrackSwitchPending;
	MusicState_e eTS_NewState;
	float fTS_NewTime;
	//
	// Generic...
	//
	fileHandle_t s_backgroundFile; // valid handle, else -1 if an MP3 (so that NZ compares still work)
	wavinfo_t s_backgroundInfo;
	int s_backgroundSamples;

	void Rewind()
	{
		MP3Stream_Rewind(&chMP3_Bgrnd);
		s_backgroundSamples = sfxMP3_Bgrnd.iSoundLengthInSamples;
	}

	void SeekTo(const float fTime)
	{
		chMP3_Bgrnd.iMP3SlidingDecodeWindowPos = 0;
		chMP3_Bgrnd.iMP3SlidingDecodeWritePos = 0;
		MP3Stream_SeekTo(&chMP3_Bgrnd, fTime);
		s_backgroundSamples = sfxMP3_Bgrnd.iSoundLengthInSamples;
	}
};

#ifdef SP_GAME
static void S_SetDynamicMusicState(MusicState_e musicState);
#else
static void S_SetDynamicMusicState(MusicState_e music_state);
#endif

constexpr auto fDYNAMIC_XFADE_SECONDS = 1.0f;

static MusicInfo_t tMusic_Info[eBGRNDTRACK_NUMBEROF] = {};
static qboolean bMusic_IsDynamic = qfalse;
static MusicState_e eMusic_StateActual = eBGRNDTRACK_EXPLORE; // actual state, can be any enum
static MusicState_e eMusic_StateRequest = eBGRNDTRACK_EXPLORE;
// requested state, can only be explore, action, boss, or silence
static char sMusic_BackgroundLoop[MAX_QPATH] = { 0 }; // only valid for non-dynamic music
static char sInfoOnly_CurrentDynamicMusicSet[64]; // any old reasonable size, only has to fit stuff like "kejim_post"
//
//////////////////////////

// =======================================================================
// Internal sound data & structures
// =======================================================================

// only begin attenuating sound volumes when outside the FULLVOLUME range
constexpr auto SOUND_FULLVOLUME = 256;

constexpr auto SOUND_ATTENUATE = 0.0008f;
constexpr auto VOICE_ATTENUATE = 0.004f;

constexpr float SOUND_FMAXVOL = 0.75; //1.0;
constexpr int SOUND_MAXVOL = 255;

channel_t s_channels[MAX_CHANNELS];

int s_soundStarted;
qboolean s_soundMuted;

dma_t dma;

int listener_number;
vec3_t listener_origin;
#ifdef SP_GAME
vec3_t listener_axis[3];
#else
matrix3_t listener_axis;
#endif

int s_soundtime; // sample PAIRS
int s_paintedtime; // sample PAIRS

// MAX_SFX may be larger than MAX_SOUNDS because
// of custom player sounds
constexpr auto MAX_SFX = 10000; //512 * 2;
sfx_t s_knownSfx[MAX_SFX];
int s_numSfx;

constexpr auto LOOP_HASH = 128;
static sfx_t* sfxHash[LOOP_HASH];

cvar_t* s_volume;
cvar_t* s_volumeVoice;
cvar_t* s_pazaakMute; // the Pazaak board is open: only interface sounds (CHAN_LOCAL_SOUND) play
cvar_t* s_testsound;
cvar_t* s_khz;
cvar_t* s_allowDynamicMusic;
cvar_t* s_show;
cvar_t* s_mixahead;
cvar_t* s_mixPreStep;
cvar_t* s_musicVolume;
cvar_t* s_separation;
cvar_t* s_lip_threshold_1;
cvar_t* s_lip_threshold_2;
cvar_t* s_lip_threshold_3;
cvar_t* s_lip_threshold_4;
cvar_t* s_language; // note that this is distinct from "g_language"
cvar_t* s_dynamix;
cvar_t* s_debugdynamic;

#ifndef SP_GAME
cvar_t* s_doppler;
#endif

using loopSound_t = struct
{
	unsigned char volume;
	vec3_t origin;
#ifdef SP_GAME
	//	vec3_t			velocity;
	/*	const*/
	sfx_t* sfx;
	int mergeFrame;
	int entnum;
	soundChannel_t entchan;

	// For Open AL
	qboolean bProcessed;
	qboolean bRelative;
};

constexpr auto MAX_LOOP_SOUNDS = 64;
#else
	vec3_t velocity;
	sfx_t* sfx;
	int mergeFrame;
	int entnum;

	qboolean doppler;
	float dopplerScale;

	// For Open AL
	bool bProcessed;
	bool bRelative;
};

constexpr auto MAX_LOOP_SOUNDS = 32;
#endif
int numLoopSounds;
loopSound_t loopSounds[MAX_LOOP_SOUNDS];

int s_rawend;
portable_samplepair_t s_rawsamples[MAX_RAW_SAMPLES];
vec3_t s_entityPosition[MAX_GENTITIES];
int s_entityWavVol[MAX_GENTITIES];
int s_entityWavVol_back[MAX_GENTITIES];

int s_numChannels; // Number of AL Sources == Num of Channels

#ifdef USE_OPENAL

/**************************************************************************************************\
*
*	Open AL Specific
*
\**************************************************************************************************/

#define sqr(a)			((a)*(a))
constexpr auto ENV_UPDATE_RATE = 100; // Environmental audio update rate (in ms);

//#define DISPLAY_CLOSEST_ENVS		// Displays the closest env. zones (including the one the listener is in)

constexpr auto DEFAULT_REF_DISTANCE = 300.0f; // Default reference distance;
constexpr auto DEFAULT_VOICE_REF_DISTANCE = 1500.0f; // Default voice reference distance;

int s_UseOpenAL = 0; // Determines if using Open AL or the default software mixer

ALfloat listener_pos[3]; // Listener Position
ALfloat listener_ori[6]; // Listener Orientation

short s_rawdata[MAX_RAW_SAMPLES * 2]; // Used for Raw Samples (Music etc...)

channel_t* S_OpenALPickChannel(int entnum, int entchannel);
int S_MP3PreProcessLipSync(const channel_t* ch, const short* data);
void UpdateSingleShotSounds();
void UpdateLoopingSounds();
void AL_UpdateRawSamples();
void S_SetLipSyncs();

// EAX Related

#ifdef SP_GAME
typedef struct
{
#else
typedef struct ENVTABLE_s
{
#endif
	ALuint ulNumApertures;
	ALint lFXSlotID;
	ALboolean bUsed;

	struct
	{
		ALfloat vPos1[3];
		ALfloat vPos2[3];
		ALfloat vCenter[3];
	} Aperture[64];
} ENVTABLE, * LPENVTABLE;

#ifdef SP_GAME
typedef struct
{
#else
typedef struct REVERBDATA_s
{
#endif
	long lEnvID;
	long lApertureNum;
	float flDist;
} REVERBDATA, * LPREVERBDATA;

#ifdef SP_GAME
typedef struct
{
#else
typedef struct FXSLOTINFO_s
{
#endif
	GUID FXSlotGuid;
	ALint lEnvID;
} FXSLOTINFO, * LPFXSLOTINFO;

ALboolean s_bEAX; // Is EAX 4.0 support available
bool s_bEALFileLoaded; // Has an .eal file been loaded for the current level
bool s_bInWater; // Underwater effect currently active
int s_EnvironmentID; // EAGLE ID of current environment
LPEAXMANAGER s_lpEAXManager; // Pointer to EAXManager object
HINSTANCE s_hEAXManInst; // Handle of EAXManager DLL
EAXSet s_eaxSet; // EAXSet() function
EAXGet s_eaxGet; // EAXGet() function
EAXREVERBPROPERTIES s_eaxLPCur; // Current EAX Parameters
LPENVTABLE s_lpEnvTable = nullptr; // Stores information about each environment zone
long s_lLastEnvUpdate; // Time of last EAX update
long s_lNumEnvironments; // Number of environment zones
long s_NumFXSlots; // Number of EAX 4.0 FX Slots
FXSLOTINFO s_FXSlotInfo[EAX_MAX_FXSLOTS]; // Stores information about the EAX 4.0 FX Slots

#ifdef SP_GAME
static void InitEAXManager();
static void ReleaseEAXManager();
static bool LoadEALFile(char* szEALFilename);
static void UnloadEALFile();
static void UpdateEAXListener();
static void UpdateEAXBuffer(channel_t* ch);
static void EALFileInit(const char* level);
float CalcDistance(EMPOINT A, EMPOINT B);

static void Normalize(EAXVECTOR* v)
{
	const float flMagnitude = sqrt(sqr(v->x) + sqr(v->y) + sqr(v->z));
#else
void InitEAXManager();
void ReleaseEAXManager();
bool LoadEALFile(char* szEALFilename);
void UnloadEALFile();
void UpdateEAXListener();
void UpdateEAXBuffer(channel_t* ch);
void EALFileInit(const char* level);
float CalcDistance(EMPOINT A, EMPOINT B);

void Normalize(EAXVECTOR* v)
{
	const float flMagnitude = static_cast<float>(sqrt(sqr(v->x) + sqr(v->y) + sqr(v->z)));
#endif

	v->x = v->x / flMagnitude;
	v->y = v->y / flMagnitude;
	v->z = v->z / flMagnitude;
}

// EAX 4.0 GUIDS ... confidential information ...

const GUID EAXPROPERTYID_EAX40_FXSlot0 = { 0xc4d79f1e, 0xf1ac, 0x436b,{ 0xa8, 0x1d, 0xa7, 0x38, 0xe7, 0x4, 0x54, 0x69 } };

const GUID EAXPROPERTYID_EAX40_FXSlot1 = { 0x8c00e96, 0x74be, 0x4491,{ 0x93, 0xaa, 0xe8, 0xad, 0x35, 0xa4, 0x91, 0x17 } };

const GUID EAXPROPERTYID_EAX40_FXSlot2 = { 0x1d433b88, 0xf0f6, 0x4637,{ 0x91, 0x9f, 0x60, 0xe7, 0xe0, 0x6b, 0x5e, 0xdd } };

const GUID EAXPROPERTYID_EAX40_FXSlot3 = { 0xefff08ea, 0xc7d8, 0x44ab,{ 0x93, 0xad, 0x6d, 0xbd, 0x5f, 0x91, 0x0, 0x64 } };

const GUID EAXPROPERTYID_EAX40_Context = { 0x1d4870ad, 0xdef, 0x43c0,{ 0xa4, 0xc, 0x52, 0x36, 0x32, 0x29, 0x63, 0x42 } };

const GUID EAXPROPERTYID_EAX40_Source = { 0x1b86b823, 0x22df, 0x4eae,{ 0x8b, 0x3c, 0x12, 0x78, 0xce, 0x54, 0x42, 0x27 } };

const GUID EAX_NULL_GUID = { 0x00000000, 0x0000, 0x0000,{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } };

const GUID EAX_PrimaryFXSlotID = { 0xf317866d, 0x924c, 0x450c,{ 0x86, 0x1b, 0xe6, 0xda, 0xa2, 0x5e, 0x7c, 0x20 } };

const GUID EAX_REVERB_EFFECT = { 0xcf95c8f, 0xa3cc, 0x4849,{ 0xb0, 0xb6, 0x83, 0x2e, 0xcc, 0x18, 0x22, 0xdf } };

/**************************************************************************************************\
*
*	End of Open AL Specific
*
\**************************************************************************************************/

#endif /* USE_OPENAL */

// instead of clearing a whole channel_t struct, we're going to skip the MP3SlidingDecodeBuffer[] buffer in the middle...
//
#ifndef offsetof
#include <stddef.h>
#endif
static inline void Channel_Clear(channel_t* ch)
{
	// memset (ch, 0, sizeof(*ch));

	memset(ch, 0, offsetof(channel_t, MP3SlidingDecodeBuffer));

	byte* const p = (byte*)ch + offsetof(channel_t, MP3SlidingDecodeBuffer) + sizeof ch->MP3SlidingDecodeBuffer;

	memset(p, 0, sizeof * ch - offsetof(channel_t, MP3SlidingDecodeBuffer) - sizeof ch->MP3SlidingDecodeBuffer);
}

// ====================================================================
// User-setable variables
// ====================================================================
#ifdef SP_GAME
static void DynamicMusicInfoPrint()
{
#else
static void DynamicMusicInfoPrint(void)
{
#endif
	if (bMusic_IsDynamic)
	{
		// horribly lazy... ;-)
		//
		const char* psRequestMusicState = Music_BaseStateToString(eMusic_StateRequest);
		const char* psActualMusicState = Music_BaseStateToString(eMusic_StateActual, qtrue);
		if (psRequestMusicState == nullptr)
		{
			psRequestMusicState = "<unknown>";
		}
		if (psActualMusicState == nullptr)
		{
			psActualMusicState = "<unknown>";
		}

		Com_Printf("( Dynamic music ON, request state: '%s'(%d), actual: '%s' (%d) )\n", psRequestMusicState,
			eMusic_StateRequest, psActualMusicState, eMusic_StateActual);
	}
	else
	{
		Com_Printf("( Dynamic music OFF )\n");
	}
}

#ifdef SP_GAME
static void S_SoundInfo_f()
{
#else
void S_SoundInfo_f(void)
{
#endif
	Com_Printf("----- Sound Info -----\n");

	if (!s_soundStarted)
	{
		Com_Printf("sound system not started\n");
	}
	else
	{
#ifdef USE_OPENAL
		if (s_UseOpenAL)
		{
			Com_Printf("EAX 4.0 %s supported\n", s_bEAX ? "is" : "not");
			Com_Printf("Eal file %s loaded\n", s_bEALFileLoaded ? "is" : "not");
			Com_Printf("s_EnvironmentID = %d\n", s_EnvironmentID);
			Com_Printf("s_bInWater = %s\n", s_bInWater ? "true" : "false");
		}
		else
		{
#endif
			Com_Printf("%5d stereo\n", dma.channels - 1);
			Com_Printf("%5d samples\n", dma.samples);
			Com_Printf("%5d samplebits\n", dma.samplebits);
			Com_Printf("%5d submission_chunk\n", dma.submission_chunk);
			Com_Printf("%5d speed\n", dma.speed);
			Com_Printf("0x%" PRIxPTR " dma buffer\n", dma.buffer);
#ifdef USE_OPENAL
		}
#endif

		if (bMusic_IsDynamic)
		{
			DynamicMusicInfoPrint();
			Com_Printf("( Dynamic music set name: \"%s\" )\n", sInfoOnly_CurrentDynamicMusicSet);
		}
		else
		{
			if (!s_allowDynamicMusic->integer)
			{
				Com_Printf("( Dynamic music inhibited (s_allowDynamicMusic == 0) )\n", sMusic_BackgroundLoop);
			}
			if (tMusic_Info[eBGRNDTRACK_NONDYNAMIC].s_backgroundFile)
			{
				Com_Printf("Background file: %s\n", sMusic_BackgroundLoop);
			}
			else
			{
				Com_Printf("No background file.\n");
			}
		}
	}
	S_DisplayFreeMemory();
	Com_Printf("----------------------\n");
}

/*
================
S_Init
================
*/
#ifdef SP_GAME
void S_Init()
{
#else
void S_Init(void)
{
#endif
	Com_Printf("\n------- sound initialization -------\n");

#ifdef SP_GAME
	s_volume = Cvar_Get("s_volume", "0.5", CVAR_ARCHIVE);
	s_volumeVoice = Cvar_Get("s_volumeVoice", "1.0", CVAR_ARCHIVE);
#else
	s_volume = Cvar_Get("s_volume", "0.5", CVAR_ARCHIVE, "Volume");
	s_volumeVoice = Cvar_Get("s_volumeVoice", "1.0", CVAR_ARCHIVE, "Volume for voice channels");
#endif
	s_pazaakMute = Cvar_Get("s_pazaakMute", "0", CVAR_TEMP);
#ifdef SP_GAME
	s_musicVolume = Cvar_Get("s_musicvolume", "0", CVAR_ARCHIVE);
#else
	s_musicVolume = Cvar_Get("s_musicvolume", "0", CVAR_ARCHIVE, "Music Volume");
#endif
	s_separation = Cvar_Get("s_separation", "0.5", CVAR_ARCHIVE);
	s_khz = Cvar_Get("s_khz", "44", CVAR_ARCHIVE | CVAR_LATCH);
	s_allowDynamicMusic = Cvar_Get("s_allowDynamicMusic", "1", CVAR_ARCHIVE_ND);
	s_mixahead = Cvar_Get("s_mixahead", "0.2", CVAR_ARCHIVE);

	s_mixPreStep = Cvar_Get("s_mixPreStep", "0.05", CVAR_ARCHIVE);
	s_show = Cvar_Get("s_show", "0", CVAR_CHEAT);
	s_testsound = Cvar_Get("s_testsound", "0", CVAR_CHEAT);
#ifdef SP_GAME
	s_debugdynamic = Cvar_Get("s_debugdynamic", "0", 0);
	s_lip_threshold_1 = Cvar_Get("s_threshold1", "0.3", 0);
	s_lip_threshold_2 = Cvar_Get("s_threshold2", "4", 0);
	s_lip_threshold_3 = Cvar_Get("s_threshold3", "6", 0);
	s_lip_threshold_4 = Cvar_Get("s_threshold4", "8", 0);

	s_language = Cvar_Get("s_language", "english", CVAR_ARCHIVE | CVAR_NORESTART);
#else
	s_debugdynamic = Cvar_Get("s_debugdynamic", "0", CVAR_CHEAT);
	s_lip_threshold_1 = Cvar_Get("s_threshold1", "0.5", 0);
	s_lip_threshold_2 = Cvar_Get("s_threshold2", "4.0", 0);
	s_lip_threshold_3 = Cvar_Get("s_threshold3", "7.0", 0);
	s_lip_threshold_4 = Cvar_Get("s_threshold4", "8.0", 0);

	s_language = Cvar_Get("s_language", "english", CVAR_ARCHIVE | CVAR_NORESTART, "Sound language");

	s_doppler = Cvar_Get("s_doppler", "1", CVAR_ARCHIVE_ND);
#endif

	MP3_InitCvars();

	const cvar_t* cv = Cvar_Get("s_initsound", "1", 0);
	if (!cv->integer)
	{
		s_soundStarted = 0;
		// needed in case you set s_initsound to 0 midgame then snd_restart (div0 err otherwise later)
		Com_Printf("not initializing.\n");
		Com_Printf("------------------------------------\n");
		return;
	}

#ifdef SP_GAME
	Cmd_AddCommand("play", S_Play_f);
	Cmd_AddCommand("music", S_Music_f);
	Cmd_AddCommand("stopmusic", S_StopMusic_f);
	Cmd_AddCommand("soundlist", S_SoundList_f);
	Cmd_AddCommand("soundinfo", S_SoundInfo_f);
	Cmd_AddCommand("soundstop", S_StopAllSounds);
#else
	Cmd_AddCommand("play", S_Play_f, "Plays a sound fx file");
	Cmd_AddCommand("music", S_Music_f, "Plays a music file");
	Cmd_AddCommand("stopmusic", S_StopMusic_f, "Stops all music");
	Cmd_AddCommand("soundlist", S_SoundList_f, "Lists all cached sound and music files");
	Cmd_AddCommand("soundinfo", S_SoundInfo_f, "Display information about the sound backend");
	Cmd_AddCommand("soundstop", S_StopAllSounds, "Stops all sounds including music");
#endif
	Cmd_AddCommand("mp3_calcvols", S_MP3_CalcVols_f);
#ifdef SP_GAME
	Cmd_AddCommand("s_dynamic", S_SetDynamicMusic_f);
#else
	Cmd_AddCommand("s_dynamic", S_SetDynamicMusic_f, "Change dynamic music state");
#endif

#ifdef USE_OPENAL
	cv = Cvar_Get("s_UseOpenAL", "0", CVAR_ARCHIVE | CVAR_LATCH);
	s_UseOpenAL = !!cv->integer;

	if (s_UseOpenAL)
	{
		int i;

		ALCdevice* ALCDevice = alcOpenDevice((ALubyte*)"DirectSound3D");
		if (!ALCDevice)
			return;

		//Create context(s)
		ALCcontext* ALCContext = alcCreateContext(ALCDevice, nullptr);
		if (!ALCContext)
			return;

		//Set active context
		alcMakeContextCurrent(ALCContext);
		if (alcGetError(ALCDevice) != ALC_NO_ERROR)
			return;

		s_soundStarted = 1;
		s_soundMuted = qtrue;
		s_soundtime = 0;
		s_paintedtime = 0;
		s_rawend = 0;

		S_StopAllSounds();

#ifndef SP_GAME
		S_SoundInfo_f();
#endif

		//S_SoundInfo_f();

		// Set Listener attributes
		ALfloat listenerPos[] = { 0.0, 0.0, 0.0 };
		ALfloat listenerVel[] = { 0.0, 0.0, 0.0 };
		ALfloat listenerOri[] = { 0.0, 0.0, -1.0, 0.0, 1.0, 0.0 };
		alListenerfv(AL_POSITION, listenerPos);
		alListenerfv(AL_VELOCITY, listenerVel);
		alListenerfv(AL_ORIENTATION, listenerOri);

		InitEAXManager();

		memset(s_channels, 0, sizeof s_channels);

		s_numChannels = 0;

		// Create as many AL Sources (up to Max) as possible
		for (i = 0; i < MAX_CHANNELS; i++)
		{
			alGenSources(1, &s_channels[i].alSource); // &g_Sources[i]);
			if (alGetError() != AL_NO_ERROR)
			{
				// Reached limit of sources
				break;
			}
			alSourcef(s_channels[i].alSource, AL_REFERENCE_DISTANCE, DEFAULT_REF_DISTANCE);
			if (alGetError() != AL_NO_ERROR)
			{
				break;
			}

			// Sources / Channels are not sending to any Slots (other than the Listener / Primary FX Slot)
			s_channels[i].lSlotID = -1;

			if (s_bEAX)
			{
				// Remove the RoomAuto flag from each Source (to remove Reverb Engine Statistical
				// model that is assuming units are in metres)
				// Without this call reverb sends from the sources will attenuate too quickly
				// with distance, especially for the non-primary reverb zones.

				unsigned long ulFlags = 0;

#ifdef SP_GAME
				if (s_eaxSet(&EAXPROPERTYID_EAX40_Source, EAXSOURCE_FLAGS,
					s_channels[i].alSource, &ulFlags, sizeof ulFlags) != AL_NO_ERROR)
				{
#ifdef _WIN32
					OutputDebugString("Failed to to remove Source flags\n");
#endif
				}
#else
				s_eaxSet(&EAXPROPERTYID_EAX40_Source, EAXSOURCE_FLAGS,
					s_channels[i].alSource, &ulFlags, sizeof ulFlags);
#endif
			}

			s_numChannels++;
		}

		// Generate AL Buffers for streaming audio playback (used for MP3s)
		channel_t* ch = s_channels + 1;
		for (i = 1; i < s_numChannels; i++, ch++)
		{
			for (int j = 0; j < NUM_STREAMING_BUFFERS; j++)
			{
				alGenBuffers(1, &ch->buffers[j].BufferID);
				ch->buffers[j].Status = UNQUEUED;
				ch->buffers[j].Data = static_cast<char*>(Z_Malloc(STREAMING_BUFFER_SIZE, TAG_SND_RAWDATA, qfalse));
			}
		}

		// clear out the lip synching override array
		memset(s_entityWavVol, 0, sizeof s_entityWavVol);

		// These aren't really relevant for Open AL, but for completeness ...
		dma.speed = 22050;
		dma.channels = 2;
		dma.samplebits = 16;
		dma.samples = 0;
		dma.submission_chunk = 0;
		dma.buffer = nullptr;

		// Clamp sound volumes between 0.0f and 1.0f (just in case they aren't already)
		if (s_volume->value < 0.f)
			s_volume->value = 0.f;
		if (s_volume->value > 1.f)
			s_volume->value = 1.f;

		if (s_volumeVoice->value < 0.f)
			s_volumeVoice->value = 0.f;
		if (s_volumeVoice->value > 1.f)
			s_volumeVoice->value = 1.f;

		if (s_musicVolume->value < 0.f)
			s_musicVolume->value = 0.f;
		if (s_musicVolume->value > 1.f)
			s_musicVolume->value = 1.f;

		// s_init could be called in game, if so there may be an .eal file
		// for this level

		const char* mapname = Cvar_VariableString("mapname");
		EALFileInit(mapname);
	}
	else
	{
#endif
		const qboolean r = SNDDMA_Init(s_khz->integer);

		if (r)
		{
			s_soundStarted = 1;
			s_soundMuted = qtrue;
			//		s_numSfx = 0;	// do NOT do this here now!!!

			s_soundtime = 0;
			s_paintedtime = 0;

			S_StopAllSounds();

#ifndef SP_GAME
			S_SoundInfo_f();
#endif
		}
#ifdef USE_OPENAL
	}
#endif

#ifdef SP_GAME
	//	Com_Printf("------------------------------------\n");

	//	Com_Printf("\n--- ambient sound initialization ---\n");

	AS_Init();
}

// only called from snd_restart. QA request...
//
void S_ReloadAllUsedSounds()
{
#else
	Com_Printf("------------------------------------\n");

	Com_Printf("\n--- ambient sound initialization ---\n");

	AS_Init();
}

// only called from snd_restart. QA request...
//
void S_ReloadAllUsedSounds(void)
{
#endif
	if (s_soundStarted && !s_soundMuted)
	{
		// new bit, reload all soundsthat are used on the current level...
		//
		for (int i = 1; i < s_numSfx; i++) // start @ 1 to skip freeing default sound
		{
			sfx_t* sfx = &s_knownSfx[i];

#ifdef SP_GAME
			if (!sfx->bInMemory && !sfx->bDefaultSound && sfx->iLastLevelUsedOn == re.RegisterMedia_GetLevel())
			{
				S_memoryLoad(sfx);
			}
		}
	}
}

// =======================================================================
// Shutdown sound engine
// =======================================================================

void S_Shutdown()
{
#else
			if (!sfx->bInMemory && !sfx->bDefaultSound && sfx->iLastLevelUsedOn == re->RegisterMedia_GetLevel())
			{
				S_memoryLoad(sfx);
			}
		}
	}
}

// =======================================================================
// Shutdown sound engine
// =======================================================================

void S_Shutdown(void)
{
#endif
	if (!s_soundStarted)
	{
		return;
	}

	S_FreeAllSFXMem();
	S_UnCacheDynamicMusic();

#ifdef USE_OPENAL
	if (s_UseOpenAL)
	{
		int i;
		// Release all the AL Sources (including Music channel (Source 0))
		for (i = 0; i < s_numChannels; i++)
		{
			alDeleteSources(1, &s_channels[i].alSource);
		}

		// Release Streaming AL Buffers
		channel_t* ch = s_channels + 1;
		for (i = 1; i < s_numChannels; i++, ch++)
		{
			for (int j = 0; j < NUM_STREAMING_BUFFERS; j++)
			{
				alDeleteBuffers(1, &ch->buffers[j].BufferID);
				ch->buffers[j].BufferID = 0;
				ch->buffers[j].Status = UNQUEUED;
				if (ch->buffers[j].Data)
				{
					Z_Free(ch->buffers[j].Data);
					ch->buffers[j].Data = nullptr;
				}
			}
		}

		// Get active context
		ALCcontext* ALCContext = alcGetCurrentContext();
		// Get device for active context
		ALCdevice* ALCDevice = alcGetContextsDevice(ALCContext);
		// Release context(s)
		alcDestroyContext(ALCContext);
		// Close device
		alcCloseDevice(ALCDevice);

		ReleaseEAXManager();

		s_numChannels = 0;
	}
	else
	{
#endif
		SNDDMA_Shutdown();
#ifdef USE_OPENAL
	}
#endif

	s_soundStarted = 0;

	Cmd_RemoveCommand("play");
	Cmd_RemoveCommand("music");
	Cmd_RemoveCommand("stopmusic");
	Cmd_RemoveCommand("stopsound");
	Cmd_RemoveCommand("soundlist");
	Cmd_RemoveCommand("soundinfo");
	Cmd_RemoveCommand("soundstop");
	Cmd_RemoveCommand("mp3_calcvols");
	Cmd_RemoveCommand("s_dynamic");
	AS_Free();
}

/*
	Mutes / Unmutes all OpenAL sound
*/
#ifdef USE_OPENAL
void S_AL_MuteAllSounds(const qboolean bMute)
{
	if (!s_soundStarted)
		return;

	if (!s_UseOpenAL)
		return;

	if (bMute)
	{
		alListenerf(AL_GAIN, 0.0f);
	}
	else
	{
		alListenerf(AL_GAIN, 1.0f);
	}
}
#endif

// =======================================================================
// Load a sound
// =======================================================================
/*
================
return a hash value for the sfx name
================
*/
static long S_HashSFXName(const char* name)
{
	long hash = 0;
	int i = 0;
	while (name[i] != '\0')
	{
		char letter = tolower(name[i]);
		if (letter == '.') break; // don't include extension
		if (letter == '\\') letter = '/'; // damn path names
		hash += static_cast<long>(letter) * (i + 119);
		i++;
	}
	hash &= LOOP_HASH - 1;
	return hash;
}

// 2026-12-23: MAX_SFX names are in use and none of them is a sound that could not be found: the one that nobody asked for
// the longest makes room, if it is from before this map (every map registers its sounds anew, menus and effects too) and
// no channel plays it. MP ended with "out of sfx_t" here after some 70 maps in one session.
// Returns its number, or MAX_SFX when there is none.
// 2026-12-23: MAX_SFX names are in use and none of them is a sound that could not be found: the one that nobody asked for
// the longest makes room, if it is from before this map (every map registers its sounds anew, menus and effects too) and
// no channel plays it. A client that had gone through some 70 maps in one session ended with "out of sfx_t" here.
// Returns its number, or MAX_SFX when there is none.
static int s_registrationTime = 0;	// when this map began to register its sounds

static int S_OldestUnusedSfx()
{
	int oldest = s_registrationTime;
	int found = MAX_SFX;

	for (int i = 1; i < s_numSfx; i++) // start @ 1 to keep the default sound
	{
		const sfx_t* sfx = &s_knownSfx[i];

		if (sfx->iLastTimeUsed >= oldest)
		{
			continue;
		}

		bool playing = false;
		for (const channel_t& ch : s_channels)
		{
			playing = playing || ch.thesfx == sfx;
		}
		if (!playing)
		{
			oldest = sfx->iLastTimeUsed;
			found = i;
		}
	}
	return found;
}

/*
==================
S_FindName

Will allocate a new sfx if it isn't found
==================
*/
sfx_t* S_FindName(const char* name)
{
	// ------------------------------------------------------------
	// Validate input pointer
	// ------------------------------------------------------------
	if (name == NULL)
	{
		Com_Printf(
			S_COLOR_RED "ERROR: S_FindName: NULL name! Prevented crash from bad sound file.\n" S_COLOR_WHITE);
		return NULL;
	}

	// ------------------------------------------------------------
	// Validate non-empty string
	// ------------------------------------------------------------
	if (name[0] == '\0')
	{
		Com_Printf(
			S_COLOR_RED "ERROR: S_FindName: empty name! Prevented crash from bad sound file.\n" S_COLOR_WHITE);
		return NULL;
	}

	// ------------------------------------------------------------
	// Validate length
	// ------------------------------------------------------------
	if (strlen(name) >= MAX_QPATH)
	{
		Com_Error(ERR_FATAL, "Sound name too long: %s", name);
		return NULL; // unreachable, but keeps compiler happy
	}

	// ------------------------------------------------------------
	// Strip extension
	// ------------------------------------------------------------
	char sSoundNameNoExt[MAX_QPATH];
	COM_StripExtension(name, sSoundNameNoExt, sizeof(sSoundNameNoExt));

	// ------------------------------------------------------------
	// Hash lookup
	// ------------------------------------------------------------
	const int hash = S_HashSFXName(sSoundNameNoExt);

	sfx_t* sfx = sfxHash[hash];

	// Check if already loaded
	while (sfx != NULL)
	{
		if (Q_stricmp(sfx->sSoundName, sSoundNameNoExt) == 0)
		{
			return sfx;
		}
		sfx = sfx->next;
	}

	// ------------------------------------------------------------
	// Allocate new sfx slot
	// ------------------------------------------------------------
	int i = s_numSfx;

	if (s_numSfx == MAX_SFX)
	{
		// Try to recycle a default sound
		for (i = 0; i < s_numSfx; i++)
		{
			if (s_knownSfx[i].bDefaultSound == qtrue)
			{
				break;
			}

#ifndef SP_GAME
		// The slot used again is still in the hash chain of its OLD name: out of it first, or the chain runs in a circle
		// and the next look for a new sound never ends (a hang while a map loads, once a game has seen MAX_SFX sound names;
		// as SP, 2026-12-23)
		sfx_t* recycled = &s_knownSfx[i];
		for (sfx_t** link = &sfxHash[S_HashSFXName(recycled->sSoundName)]; *link; link = &(*link)->next)
		{
			if (*link == recycled)
			{
				*link = recycled->next;
				break;
			}
		}
#endif
		}

		if (i == s_numSfx)
		{
			i = S_OldestUnusedSfx();
			if (i < s_numSfx)
			{
				SND_FreeSFXMem(&s_knownSfx[i]);
			}
		}

		if (i == s_numSfx)
		{
			Com_Error(ERR_FATAL, "S_FindName: out of sfx_t handles");
			return NULL; // unreachable
		}

		// The recycled slot is still linked into the hash chain of its OLD name.
		// Unlink it before it is re-inserted below, otherwise the chains get
		// crossed and can form a cycle - the next lookup of a new sound then loops
		// forever (seen as a hang while loading a map after ~120 map loads, when
		// the table is full: s_numSfx == MAX_SFX).
		sfx_t* recycled = &s_knownSfx[i];
		for (sfx_t** link = &sfxHash[S_HashSFXName(recycled->sSoundName)]; *link; link = &(*link)->next)
		{
			if (*link == recycled)
			{
				*link = recycled->next;
				break;
			}
		}
	}
	else
	{
		s_numSfx++;
	}

	// ------------------------------------------------------------
	// Initialize new sfx entry
	// ------------------------------------------------------------
	sfx = &s_knownSfx[i];
	memset(sfx, 0, sizeof(*sfx));

	Q_strncpyz(sfx->sSoundName, sSoundNameNoExt, sizeof(sfx->sSoundName));
	Q_strlwr(sfx->sSoundName);

	// Insert into hash table
	sfx->next = sfxHash[hash];
	sfxHash[hash] = sfx;

	return sfx;
}

/*
=================
S_DefaultSound
=================
*/
#ifdef SP_GAME
#ifdef _DEBUG
static void S_DefaultSound(sfx_t* sfx)
{
	sfx->iSoundLengthInSamples = 512; // #samples, ie shorts
	sfx->pSoundData = (short*)SND_malloc(512 * 2, sfx); // ... so *2 for alloc bytes
	sfx->bInMemory = true;

	for (int i = 0; i < sfx->iSoundLengthInSamples; i++)
	{
		sfx->pSoundData[i] = i;
	}
}
#endif

/*
===================
S_DisableSounds

Disables sounds until the next S_BeginRegistration.
This is called when the hunk is cleared and the sounds
are no longer valid.
===================
*/
void S_DisableSounds()
{
	S_StopAllSounds();
	s_soundMuted = qtrue;
}

/*
=====================
S_BeginRegistration

=====================
*/
void S_BeginRegistration()
{
#else
static void S_DefaultSound(sfx_t* sfx)
{
	sfx->iSoundLengthInSamples = 512; // #samples, ie shorts
	sfx->pSoundData = (short*)SND_malloc(512 * 2, sfx); // ... so *2 for alloc bytes
	sfx->bInMemory = qtrue;

	for (int i = 0; i < sfx->iSoundLengthInSamples; i++)
	{
		sfx->pSoundData[i] = i;
	}
}

/*
===================
S_DisableSounds

Disables sounds until the next S_BeginRegistration.
This is called when the hunk is cleared and the sounds
are no longer valid.
===================
*/
void S_DisableSounds(void)
{
	S_StopAllSounds();
	s_soundMuted = qtrue;
}

/*
=====================
S_BeginRegistration

=====================
*/
void S_BeginRegistration(void)
{
#endif
	s_soundMuted = qfalse; // we can play again
	s_registrationTime = Com_Milliseconds();
	AS_FreePartial();

#ifdef USE_OPENAL
	// Find name of level so we can load in the appropriate EAL file
	if (s_UseOpenAL)
	{
		const char* mapname = Cvar_VariableString("mapname");
		EALFileInit(mapname);
		// clear carry crap from previous map
		for (auto& i : s_FXSlotInfo)
		{
			i.lEnvID = -1;
		}
	}
#endif

	if (s_numSfx == 0)
	{
		SND_setup();

		s_numSfx = 0;
		memset(s_knownSfx, 0, sizeof s_knownSfx);
		memset(sfxHash, 0, sizeof(sfx_t*) * LOOP_HASH);

#ifdef _DEBUG
		sfx_t* sfx = S_FindName("***DEFAULT***");
		S_DefaultSound(sfx);
#else
		S_RegisterSound("sound/null.wav");
#endif
	}

	// (2026-12-11) Jedi Academy and Jedi Outcast have different sounds under the same names (files.cpp
	// FS_OtherGameSound): after a change of game the sounds in memory are the other game's - they load again
	static int s_lastOutcastData = -1;
	const int outcastData = FS_OutcastData() ? 1 : 0;
	if (s_lastOutcastData != -1 && outcastData != s_lastOutcastData && s_numSfx > 0)
	{
		S_StopAllSounds();
		S_FreeAllSFXMem();
		S_UnCacheDynamicMusic();
		Com_Printf("Sounds of %s from now on: the sounds in memory load again\n",
			outcastData ? "Jedi Outcast" : "Jedi Academy");
	}
	s_lastOutcastData = outcastData;
}

#ifdef USE_OPENAL
#ifdef SP_GAME
static void EALFileInit(const char* level)
{
#else
void EALFileInit(const char* level)
{
#endif
	// If an EAL File is already unloaded, remove it
	if (s_bEALFileLoaded)
	{
		UnloadEALFile();
	}

	// Reset variables
	s_bInWater = false;

	// Try and load an EAL file for the new level
	char name[MAX_QPATH];
#ifdef SP_GAME
	COM_StripExtension(level, name, sizeof name);

	char szEALFilename[MAX_QPATH];
#else
	char szEALFilename[MAX_QPATH];
	COM_StripExtension(level, name, sizeof name);
#endif
	Com_sprintf(szEALFilename, MAX_QPATH, "eagle/%s.eal", name);

	s_bEALFileLoaded = LoadEALFile(szEALFilename);

	if (!s_bEALFileLoaded)
	{
		Com_sprintf(szEALFilename, MAX_QPATH, "base/eagle/%s.eal", name);
		s_bEALFileLoaded = LoadEALFile(szEALFilename);
	}

	if (s_bEALFileLoaded)
	{
		s_lLastEnvUpdate = timeGetTime();
	}
	else
	{
		// Mute reverbs if no EAL file is found
		if (s_bEAX && s_eaxSet)
		{
			long lRoom = -10000;
			for (int i = 0; i < s_NumFXSlots; i++)
			{
				s_eaxSet(&s_FXSlotInfo[i].FXSlotGuid, EAXREVERB_ROOM, NULL,
					&lRoom, sizeof(long));
			}
		}
	}
}
#endif

/*
==================
S_RegisterSound

Creates a default buzz sound if the file can't be loaded
==================
*/
sfxHandle_t S_RegisterSound(const char* name)
{
	if (!s_soundStarted)
	{
		return 0;
	}

#ifndef SP_GAME
	// (2026-12-09) no name: no sound. S_FindName ends the program for it (ERR_FATAL), and a module gets here with
	// the text of a config string that is not set (yet) - a sound event whose index the client does not know.
	if (!name || !name[0])
	{
		Com_DPrintf(S_COLOR_YELLOW"S_RegisterSound: a sound without a name is asked for\n");
		return 0;
	}
#endif

	if (strlen(name) >= MAX_QPATH)
	{
		Com_Printf(S_COLOR_RED"Sound name exceeds MAX_QPATH - %s\n", name);
		return 0;
	}

	sfx_t* sfx = S_FindName(name);

	SND_TouchSFX(sfx);

	if (sfx->bDefaultSound)
		return 0;

#ifdef USE_OPENAL
	if (s_UseOpenAL)
	{
		if (sfx->pSoundData || sfx->Buffer)
			return sfx - s_knownSfx;
	}
	else
#endif
	{
		if (sfx->pSoundData)
		{
			return sfx - s_knownSfx;
		}
	}

#ifdef SP_GAME
	sfx->bInMemory = false;
#else
	sfx->bInMemory = qfalse;
#endif

	S_memoryLoad(sfx);

	if (sfx->bDefaultSound)
	{
#ifndef FINAL_BUILD
#ifdef SP_GAME
		Com_DPrintf(S_COLOR_YELLOW "WARNING: could not find %s - using default\n", sfx->sSoundName);
#else
		if (!s_shutUp)
		{
			Com_Printf(S_COLOR_YELLOW "WARNING: could not find %s - using default\n", sfx->sSoundName);
		}
#endif
#endif
		return 0;
	}

	return sfx - s_knownSfx;
}

void S_memoryLoad(sfx_t* sfx)
{
	// load the sound file...
	//
	if (!S_LoadSound(sfx))
	{
		//		Com_Printf( S_COLOR_YELLOW "WARNING: couldn't load sound: %s\n", sfx->sSoundName );
#ifdef SP_GAME
		sfx->bDefaultSound = true;
	}
	sfx->bInMemory = true;
#else
		sfx->bDefaultSound = qtrue;
	}
	sfx->bInMemory = qtrue;
#endif
}

//=============================================================================
static qboolean S_CheckChannelStomp(const int chan1, const int chan2)
{
#ifdef USE_OPENAL
	if (!s_UseOpenAL)
#endif
	{
		if (chan1 == chan2)
		{
			return qtrue;
		}
	}

	if ((chan1 == CHAN_VOICE || chan1 == CHAN_VOICE_ATTEN || chan1 == CHAN_VOICE_GLOBAL) && (chan2 == CHAN_VOICE ||
		chan2 == CHAN_VOICE_ATTEN || chan2 == CHAN_VOICE_GLOBAL))
	{
		return qtrue;
	}

	return qfalse;
}

/*
=================
S_PickChannel
=================
*/
channel_t* S_PickChannel(const int entnum, const int entchannel)
{
	int ch_idx = 0;
	channel_t* ch = nullptr, * firstToDie = nullptr;
	qboolean foundChan = qfalse;

#ifdef USE_OPENAL
	if (s_UseOpenAL)
		return S_OpenALPickChannel(entnum, entchannel);
#endif

	if (entchannel < 0)
	{
		Com_Error(ERR_DROP, "S_PickChannel: entchannel<0");
	}

	// Check for replacement sound, or find the best one to replace

	firstToDie = &s_channels[0];

	for (int pass = 0; pass < (entchannel == CHAN_AUTO || entchannel == CHAN_LESS_ATTEN ? 1 : 2) && !foundChan; pass++)
	{
		for (ch_idx = 0, ch = &s_channels[0]; ch_idx < MAX_CHANNELS; ch_idx++, ch++)
		{
			if (entchannel == CHAN_AUTO || entchannel == CHAN_LESS_ATTEN || pass > 0)
			{
				//if we're on the second pass, just find the first open chan
				if (!ch->thesfx)
				{
					//grab the first open channel
					firstToDie = ch;
					break;
				}
			}
			else if (ch->entnum == entnum && S_CheckChannelStomp(ch->entchannel, entchannel))
			{
				// always override sound from same entity
				if (s_show->integer == 1 && ch->thesfx)
				{
					Com_Printf(S_COLOR_YELLOW"...overrides %s\n", ch->thesfx->sSoundName);
					ch->thesfx = nullptr; //just to clear the next error msg
				}
				firstToDie = ch;
				foundChan = qtrue;
				break;
			}

			// don't let anything else override local player sounds
			if (ch->entnum == listener_number && entnum != listener_number && ch->thesfx)
			{
				continue;
			}

			// don't override loop sounds
			if (ch->loopSound)
			{
				continue;
			}

			if (ch->startSample < firstToDie->startSample)
			{
				firstToDie = ch;
			}
		}
	}

	if (s_show->integer == 1 && firstToDie->thesfx)
	{
		Com_Printf(S_COLOR_RED"***kicking %s\n", firstToDie->thesfx->sSoundName);
	}

	Channel_Clear(firstToDie); // memset(firstToDie, 0, sizeof(*firstToDie));

	return firstToDie;
}

/*
	For use with Open AL

	Allows more than one sound of the same type to emanate from the same entity - sounds much better
	on hardware this way esp. rapid fire modes of weapons!
*/
#ifdef USE_OPENAL
channel_t* S_OpenALPickChannel(const int entnum, const int entchannel)
{
	int ch_idx;
	channel_t* ch;
	bool foundChan = false;

	if (entchannel < 0)
	{
		Com_Error(ERR_DROP, "S_PickChannel: entchannel<0");
	}

	// Check for replacement sound, or find the best one to replace

	channel_t* ch_firstToDie = s_channels + 1; // channel 0 is reserved for Music

	for (ch_idx = 1, ch = s_channels + ch_idx; ch_idx < s_numChannels; ch_idx++, ch++)
	{
		if (ch->entnum == entnum && S_CheckChannelStomp(ch->entchannel, entchannel))
		{
			// always override sound from same entity
			if (s_show->integer == 1 && ch->thesfx)
			{
				Com_Printf(S_COLOR_YELLOW"...overrides %s\n", ch->thesfx->sSoundName);
				ch->thesfx = nullptr; //just to clear the next error msg
			}
			ch_firstToDie = ch;
			foundChan = true;
			break;
		}
	}

	if (!foundChan)
		for (ch_idx = 1, ch = s_channels + ch_idx; ch_idx < s_numChannels; ch_idx++, ch++)
		{
			// See if the channel is free
			if (!ch->thesfx)
			{
				ch_firstToDie = ch;
				foundChan = true;
				break;
			}
		}

	if (!foundChan)
	{
		for (ch_idx = 1, ch = s_channels + ch_idx; ch_idx < s_numChannels; ch_idx++, ch++)
		{
			if (ch->entnum == entnum && ch->entchannel == entchannel && ch->entchannel != CHAN_AMBIENT
				&& ch->entnum != listener_number)
			{
				// Same entity and same type of sound effect (entchannel)
				ch_firstToDie = ch;
				foundChan = true;
				break;
			}
		}
	}

	if (!foundChan)
	{
		int dist;
		int longestDist;
		float source_pos[3]{};
		// Find sound effect furthest from listener
		ch = s_channels + 1;

		if (ch->fixed_origin)
		{
			// Convert to Open AL co-ordinates
			source_pos[0] = ch->origin[0];
			source_pos[1] = ch->origin[2];
			source_pos[2] = -ch->origin[1];

			longestDist = (listener_pos[0] - source_pos[0]) * (listener_pos[0] - source_pos[0]) +
				(listener_pos[1] - source_pos[1]) * (listener_pos[1] - source_pos[1]) +
				(listener_pos[2] - source_pos[2]) * (listener_pos[2] - source_pos[2]);
		}
		else
		{
			if (ch->entnum == listener_number)
				longestDist = 0;
			else
			{
				if (ch->bLooping)
				{
					// Convert to Open AL co-ordinates
					source_pos[0] = loopSounds[ch->entnum].origin[0];
					source_pos[1] = loopSounds[ch->entnum].origin[2];
					source_pos[2] = -loopSounds[ch->entnum].origin[1];
				}
				else
				{
					// Convert to Open AL co-ordinates
					source_pos[0] = s_entityPosition[ch->entnum][0];
					source_pos[1] = s_entityPosition[ch->entnum][2];
					source_pos[2] = -s_entityPosition[ch->entnum][1];
				}

				longestDist = (listener_pos[0] - source_pos[0]) * (listener_pos[0] - source_pos[0]) +
					(listener_pos[1] - source_pos[1]) * (listener_pos[1] - source_pos[1]) +
					(listener_pos[2] - source_pos[2]) * (listener_pos[2] - source_pos[2]);
			}
		}

		for (ch_idx = 2, ch = s_channels + ch_idx; ch_idx < s_numChannels; ch_idx++, ch++)
		{
			if (ch->fixed_origin)
			{
				// Convert to Open AL co-ordinates
				source_pos[0] = ch->origin[0];
				source_pos[1] = ch->origin[2];
				source_pos[2] = -ch->origin[1];

				dist = (listener_pos[0] - source_pos[0]) * (listener_pos[0] - source_pos[0]) +
					(listener_pos[1] - source_pos[1]) * (listener_pos[1] - source_pos[1]) +
					(listener_pos[2] - source_pos[2]) * (listener_pos[2] - source_pos[2]);
			}
			else
			{
				if (ch->entnum == listener_number)
					dist = 0;
				else
				{
					if (ch->bLooping)
					{
						// Convert to Open AL co-ordinates
						source_pos[0] = loopSounds[ch->entnum].origin[0];
						source_pos[1] = loopSounds[ch->entnum].origin[2];
						source_pos[2] = -loopSounds[ch->entnum].origin[1];
					}
					else
					{
						// Convert to Open AL co-ordinates
						source_pos[0] = s_entityPosition[ch->entnum][0];
						source_pos[1] = s_entityPosition[ch->entnum][2];
						source_pos[2] = -s_entityPosition[ch->entnum][1];
					}

					dist = (listener_pos[0] - source_pos[0]) * (listener_pos[0] - source_pos[0]) +
						(listener_pos[1] - source_pos[1]) * (listener_pos[1] - source_pos[1]) +
						(listener_pos[2] - source_pos[2]) * (listener_pos[2] - source_pos[2]);
				}
			}

			if (dist > longestDist)
			{
				longestDist = dist;
				ch_firstToDie = ch;
			}
		}
	}

	if (ch_firstToDie->bPlaying)
	{
		if (s_show->integer == 1 && ch_firstToDie->thesfx)
		{
			Com_Printf(S_COLOR_RED"***kicking %s\n", ch_firstToDie->thesfx->sSoundName);
		}

		// Stop sound
		alSourceStop(ch_firstToDie->alSource);
		ch_firstToDie->bPlaying = false;
	}

	// Reset channel variables
	memset(&ch_firstToDie->MP3StreamHeader, 0, sizeof(MP3STREAM));
	ch_firstToDie->bLooping = false;
	ch_firstToDie->bProcessed = false;
	ch_firstToDie->bStreaming = false;

	return ch_firstToDie;
}
#endif

/*
=================
S_SpatializeOrigin

Used for spatializing s_channels
=================
*/
#ifdef SP_GAME
static void S_SpatializeOrigin(const vec3_t origin, const float master_vol, int* left_vol, int* right_vol,
	const soundChannel_t channel)
{
	vec_t lscale = 0.0f, rscale = 0.0f;
#else
void S_SpatializeOrigin(const vec3_t origin, const float master_vol, int* left_vol, int* right_vol, const int channel) // (not static: the voice chat places voices with it, cl_voip.cpp)
{
	float lscale = 0.0f, rscale = 0.0f;
#endif
	vec3_t source_vec;
	float dist_mult = SOUND_ATTENUATE;

	// calculate stereo seperation and distance attenuation
	VectorSubtract(origin, listener_origin, source_vec);

#ifdef SP_GAME
	vec_t dist = VectorNormalize(source_vec);
#else
	float dist = VectorNormalize(source_vec);
#endif
	if (channel == CHAN_VOICE)
	{
		dist -= SOUND_FULLVOLUME * 3.0f;
		//		dist_mult = VOICE_ATTENUATE;	// tweak added (this fixes an NPC dialogue "in your ears" bug, but we're not sure if it'll make a bunch of others fade too early. Too close to shipping...)
	}
	else if (channel == CHAN_LESS_ATTEN)
	{
#ifdef SP_GAME
		dist -= SOUND_FULLVOLUME * 5.0f; // maybe is too large
#else
		dist -= SOUND_FULLVOLUME * 8.0f; // maybe is too large
#endif
	}
	else if (channel == CHAN_VOICE_ATTEN)
	{
		dist -= SOUND_FULLVOLUME * 1.35f; // used to be 0.15f, dropped off too sharply - dmv
		dist_mult = VOICE_ATTENUATE;
	}
	else if (channel == CHAN_VOICE_GLOBAL)
	{
		dist = -1;
	}
	else // use normal attenuation.
	{
		dist -= SOUND_FULLVOLUME;
	}

	if (dist < 0)
	{
		dist = 0; // close enough to be at full volume
	}
	dist *= dist_mult; // different attenuation levels

#ifdef SP_GAME
	const vec_t dot = -DotProduct(listener_axis[1], source_vec);
#else
	const float dot = -DotProduct(listener_axis[1], source_vec);
#endif

	if (dma.channels == 1) // || !dist_mult)
	{
		// no attenuation = no spatialization
		rscale = SOUND_FMAXVOL;
		lscale = SOUND_FMAXVOL;
	}
	else
	{
		//rscale = 0.5 * (1.0 + dot);
		//lscale = 0.5 * (1.0 - dot);
		rscale = s_separation->value + (1.0f - s_separation->value) * dot;
		lscale = s_separation->value - (1.0f - s_separation->value) * dot;
		if (rscale < 0)
		{
			rscale = 0;
		}
		if (lscale < 0)
		{
			lscale = 0;
		}
	}

	// add in distance effect
#ifdef SP_GAME
	vec_t scale = (1.0f - dist) * rscale;
#else
	float scale = (1.0f - dist) * rscale;
#endif
	*right_vol = static_cast<int>(master_vol * scale);
	if (*right_vol < 0)
	{
		*right_vol = 0;
	}

	scale = (1.0f - dist) * lscale;
	*left_vol = static_cast<int>(master_vol * scale);
	if (*left_vol < 0)
	{
		*left_vol = 0;
	}
}

// =======================================================================
// Start a sound effect
// =======================================================================

/*
====================
S_StartAmbientSound

Starts an ambient, 'one-shot" sound.
====================
*/

// The Pazaak board is open (s_pazaakMute, set by the UI): everything but the interface sounds is quiet
int Key_GetCatcher();

#ifndef SP_GAME
static qboolean s_startingUISound; // S_StartLocalSoundUI is starting a menu sound

// The in-game menu is open (Escape: the UI has the keys while in a game, not a demo): game sounds, loops, ambience and
// music are quiet, only the menu's own sounds play (DH 2026-10-13). The cgame weapon / force wheel has its own key
// catcher and keeps the sound; the main menu and the loading screen are not "in a game".
static qboolean S_InGameMenuOpen()
{
	return cls.state == CA_ACTIVE && !clc.demoplaying && Key_GetCatcher() & KEYCATCH_UI ? qtrue : qfalse;
}
#endif

static qboolean S_PazaakMuted(const int entchannel)
{
#ifndef SP_GAME
	if (s_startingUISound)
	{
		return qfalse;
	}
	if (S_InGameMenuOpen())
	{
		return qtrue;
	}
#endif
	return s_pazaakMute && s_pazaakMute->integer && entchannel != CHAN_LOCAL_SOUND ? qtrue : qfalse;
}

static float S_MusicVolume()
{
#ifdef SP_GAME
	return s_pazaakMute && s_pazaakMute->integer ? 0.0f : s_musicVolume->value;
#else
	return s_pazaakMute && s_pazaakMute->integer || S_InGameMenuOpen() ? 0.0f : s_musicVolume->value;
#endif
}

void S_StartAmbientSound(const vec3_t origin, const int entityNum, const unsigned char volume,
	const sfxHandle_t sfxHandle)
{
	channel_t* ch = nullptr;

	if (!s_soundStarted || s_soundMuted)
	{
		return;
	}
	if (S_PazaakMuted(-1))
	{
		return;
	}
	if (!origin && (entityNum < 0 || entityNum >= MAX_GENTITIES))
		Com_Error(ERR_DROP, "S_StartAmbientSound: bad entityNum %i", entityNum);

	if (sfxHandle < 0 || sfxHandle >= s_numSfx)
		Com_Error(ERR_DROP, "S_StartAmbientSound: handle %i out of range", sfxHandle);

	sfx_t* sfx = &s_knownSfx[sfxHandle];
	if (sfx->bInMemory == qfalse)
	{
		S_memoryLoad(sfx);
	}
	SND_TouchSFX(sfx);

#ifdef USE_OPENAL
	if (s_UseOpenAL)
	{
		if (volume == 0)
			return;
	}
#endif

	if (s_show->integer == 1)
	{
		Com_Printf("%i : %s on (%d) Ambient\n", s_paintedtime, sfx->sSoundName, entityNum);
	}

	// pick a channel to play on
	ch = S_PickChannel(entityNum, CHAN_AMBIENT);
	if (!ch)
	{
		return;
	}

	if (origin)
	{
		VectorCopy(origin, ch->origin);
		ch->fixed_origin = qtrue;
	}
	else
	{
		ch->fixed_origin = qfalse;
	}

	ch->master_vol = volume;
	ch->entnum = entityNum;
	ch->entchannel = CHAN_AMBIENT;
	ch->thesfx = sfx;
#ifndef SP_GAME
	ch->uiSound = s_startingUISound;
#endif
	ch->startSample = START_SAMPLE_IMMEDIATE;

	ch->leftvol = ch->master_vol; // these will get calced at next spatialize
	ch->rightvol = ch->master_vol; // unless the game isn't running

	if (sfx->pMP3StreamHeader)
	{
		memcpy(&ch->MP3StreamHeader, sfx->pMP3StreamHeader, sizeof ch->MP3StreamHeader);
		//ch->iMP3SlidingDecodeWritePos = 0; // These will be zero from the memset in S_PickChannel(), but keep them here for reference...
		//ch->iMP3SlidingDecodeWindowPos= 0; //
	}
	else
	{
		memset(&ch->MP3StreamHeader, 0, sizeof ch->MP3StreamHeader);
	}
}

#ifdef SP_GAME
/*
====================
S_StartSound

Validates the parms and ques the sound up
if pos is NULL, the sound will be dynamically sourced from the entity
Entchannel 0 will never override a playing sound
====================
*/
void S_StartSound(const vec3_t origin, const int entityNum, soundChannel_t entchannel, const sfxHandle_t sfxHandle)
{
#else
/*
====================
S_MuteSound

Mutes sound on specified channel for specified entity.
====================
*/
void S_MuteSound(const int entityNum, const int entchannel)
{
	//I guess this works.
	channel_t* ch = S_PickChannel(entityNum, entchannel);

	if (!ch)
	{
		return;
	}

	ch->master_vol = 0;
	ch->entnum = 0;
	ch->entchannel = 0;
	ch->thesfx = nullptr;
	ch->startSample = 0;

	ch->leftvol = 0;
	ch->rightvol = 0;
}

/*
====================
S_StartSound

Validates the parms and ques the sound up
if pos is NULL, the sound will be dynamically sourced from the entity
entchannel 0 will never override a playing sound
====================
*/
void S_StartSound(const vec3_t origin, const int entityNum, const int entchannel, const sfxHandle_t sfxHandle)
{
#endif
	channel_t* ch = nullptr;

	if (!s_soundStarted || s_soundMuted)
	{
		return;
	}
	if (S_PazaakMuted(entchannel))
	{
		return;
	}

	if (!origin && (entityNum < 0 || entityNum >= MAX_GENTITIES))
	{
		Com_Error(ERR_DROP, "S_StartSound: bad entityNum %i", entityNum);
	}

	if (sfxHandle < 0 || sfxHandle >= s_numSfx)
	{
		Com_Error(ERR_DROP, "S_StartSound: handle %i out of range", sfxHandle);
	}

	sfx_t* sfx = &s_knownSfx[sfxHandle];
	if (sfx->bInMemory == qfalse)
	{
		S_memoryLoad(sfx);
	}
	SND_TouchSFX(sfx);

	if (s_show->integer == 1)
	{
#ifdef SP_GAME
		Com_Printf("%i : %s for ent %d, chan=%d\n", s_paintedtime, sfx->sSoundName, entityNum, entchannel);
#else
		Com_Printf("%i : %s on (%d)\n", s_paintedtime, sfx->sSoundName, entityNum);
#endif
	}
#ifdef USE_OPENAL
	if (s_UseOpenAL)
	{
		int i;
#ifdef SP_GAME
		if (entchannel == CHAN_VOICE)
		{
			// Make howlers and sand_creature VOICE effects use the normal fall-off (they will still be affected
			// by the Voice Volume)
			if (strstr(sfx->sSoundName, "sand_creature") != nullptr || strstr(sfx->sSoundName, "howler") != nullptr)
			{
				entchannel = CHAN_VOICE_ATTEN;
			}
		}
#endif
		if (entchannel == CHAN_WEAPON)
		{
			// Check if we are playing a 'charging' sound, if so, stop it now ..
			ch = s_channels + 1;
			for (i = 1; i < s_numChannels; i++, ch++)
			{
				if (ch->entnum == entityNum && ch->entchannel == CHAN_WEAPON && ch->thesfx && strstr(
					ch->thesfx->sSoundName, "altcharge") != nullptr)
				{
					// Stop this sound
					alSourceStop(ch->alSource);
					alSourcei(ch->alSource, AL_BUFFER, NULL);
					ch->bPlaying = false;
					ch->thesfx = nullptr;
					break;
				}
			}
		}
		else
		{
			ch = s_channels + 1;
			for (i = 1; i < s_numChannels; i++, ch++)
			{
				if (ch->entnum == entityNum && ch->thesfx && strstr(ch->thesfx->sSoundName, "falling") != nullptr)
				{
					// Stop this sound
					alSourceStop(ch->alSource);
					alSourcei(ch->alSource, AL_BUFFER, NULL);
					ch->bPlaying = false;
					ch->thesfx = nullptr;
					break;
				}
			}
		}
	}
#endif

	// pick a channel to play on

	ch = S_PickChannel(entityNum, entchannel);
	if (!ch)
	{
		return;
	}

	if (origin)
	{
		VectorCopy(origin, ch->origin);
		ch->fixed_origin = qtrue;
	}
	else
	{
		ch->fixed_origin = qfalse;
	}

	ch->master_vol = SOUND_MAXVOL; //FIXME: Um.. control?
	ch->entnum = entityNum;
	ch->entchannel = entchannel;
	ch->thesfx = sfx;
#ifndef SP_GAME
	ch->uiSound = s_startingUISound;
#endif
	ch->startSample = START_SAMPLE_IMMEDIATE;

	ch->leftvol = ch->master_vol; // these will get calced at next spatialize
	ch->rightvol = ch->master_vol; // unless the game isn't running

	if (entchannel < CHAN_AMBIENT && entityNum == listener_number)
	{
		//only do it for body sounds not local sounds
		ch->master_vol = SOUND_MAXVOL * SOUND_FMAXVOL; //this won't be attenuated so let it scale down
	}
	if (entchannel == CHAN_VOICE || entchannel == CHAN_VOICE_ATTEN || entchannel == CHAN_VOICE_GLOBAL)
	{
		s_entityWavVol[ch->entnum] = -1; //we've started the sound but it's silent for now
	}

	if (sfx->pMP3StreamHeader)
	{
		memcpy(&ch->MP3StreamHeader, sfx->pMP3StreamHeader, sizeof ch->MP3StreamHeader);
		//ch->iMP3SlidingDecodeWritePos = 0; // These will be zero from the memset in S_PickChannel(), but keep them here for reference...
		//ch->iMP3SlidingDecodeWindowPos= 0; //
	}
	else
	{
		memset(&ch->MP3StreamHeader, 0, sizeof ch->MP3StreamHeader);
	}
}

/*
==================
S_StartLocalSound
==================
*/
#ifdef SP_GAME
void S_StartLocalSound(const sfxHandle_t sfxHandle, int channelNum)
{
#else
void S_StartLocalSound(const sfxHandle_t sfxHandle, const int channelNum)
{
#endif
	if (!s_soundStarted || s_soundMuted)
	{
		return;
	}

	if (sfxHandle < 0 || sfxHandle >= s_numSfx)
	{
		Com_Error(ERR_DROP, "S_StartLocalSound: handle %i out of range", sfxHandle);
	}

#ifdef SP_GAME
	S_StartSound(nullptr, listener_number, static_cast<soundChannel_t>(channelNum), sfxHandle);
}
#else
	S_StartSound(nullptr, listener_number, channelNum, sfxHandle);
}

// a sound from the ui module (menu button / focus sounds): it still plays while the in-game menu mutes the game
void S_StartLocalSoundUI(const sfxHandle_t sfxHandle, const int channelNum)
{
	s_startingUISound = qtrue;
	S_StartLocalSound(sfxHandle, channelNum);
	s_startingUISound = qfalse;
}
#endif

/*
==================
S_StartLocalLoopingSound
==================
*/
void S_StartLocalLoopingSound(const sfxHandle_t sfxHandle)
{
	constexpr vec3_t null_vec = { 0, 0, 0 };

	if (!s_soundStarted || s_soundMuted)
	{
		return;
	}

	if (sfxHandle < 0 || sfxHandle >= s_numSfx)
	{
		Com_Error(ERR_DROP, "S_StartLocalLoopingSound: handle %i out of range", sfxHandle);
	}

	S_AddLoopingSound(listener_number, null_vec, null_vec, sfxHandle);
}

// returns length in milliseconds of supplied sound effect...  (else 0 for bad handle now)
//
float S_GetSampleLengthInMilliSeconds(const sfxHandle_t sfxHandle)
{
	if (!s_soundStarted)
	{
		//we have no sound, so let's just make a reasonable guess
		return 512 * 1000;
	}

	if (sfxHandle < 0 || sfxHandle >= s_numSfx)
		return 0.0f;

	const sfx_t* sfx = &s_knownSfx[sfxHandle];

	const float f = static_cast<float>(sfx->iSoundLengthInSamples) / static_cast<float>(dma.speed);

	return f * 1000;
}

/*
==================
S_ClearSoundBuffer

If we are about to perform file access, clear the buffer
so sound doesn't stutter.
==================
*/
#ifdef SP_GAME
void S_ClearSoundBuffer()
{
#else
void S_ClearSoundBuffer(void)
{
#endif
	if (!s_soundStarted || s_soundMuted)
	{
		return;
	}
#if 0	//this causes scripts to freak when the sounds get cut...
	// clear all the sounds so they don't
	// start back up after the load finishes
	memset(s_channels, 0, sizeof(s_channels));
	// clear out the lip synching override array
	memset(s_entityWavVol, 0, sizeof(s_entityWavVol));
#endif
	s_rawend = 0;

#ifdef USE_OPENAL
	if (!s_UseOpenAL)
#endif
	{
		int clear = 0;
		if (dma.samplebits == 8)
			clear = 0x80;
		else
			clear = 0;

		SNDDMA_BeginPainting();
#ifdef SP_GAME
		if (dma.buffer)
			memset(dma.buffer, clear, static_cast<size_t>(dma.samples) * dma.samplebits / 8);
#else
		if (dma.buffer)
			memset(dma.buffer, clear, dma.samples * dma.samplebits / 8);
#endif
		SNDDMA_Submit();
	}
#ifdef USE_OPENAL
	else
	{
		s_paintedtime = 0;
		s_soundtime = 0;
	}
#endif
}

// kinda kludgy way to stop a special-use sfx_t playing...
//
void S_CIN_StopSound(const sfxHandle_t sfxHandle)
{
	if (sfxHandle < 0 || sfxHandle >= s_numSfx)
	{
		Com_Error(ERR_DROP, "S_CIN_StopSound: handle %i out of range", sfxHandle);
	}

	const sfx_t* sfx = &s_knownSfx[sfxHandle];
	channel_t* ch = s_channels;

	for (int i = 0; i < MAX_CHANNELS; i++, ch++)
	{
		if (!ch->thesfx || ch->leftvol < 0.25 && ch->rightvol < 0.25)
		{
			continue;
		}
		if (ch->thesfx == sfx)
		{
#ifdef USE_OPENAL
			if (s_UseOpenAL)
			{
				alSourceStop(s_channels[i].alSource);
			}
#endif
			SND_FreeSFXMem(ch->thesfx); // heh, may as well...
			ch->thesfx = nullptr;
			memset(&ch->MP3StreamHeader, 0, sizeof(MP3STREAM));
			ch->bLooping = false;
			ch->bProcessed = false;
			ch->bPlaying = false;
			ch->bStreaming = false;
			break;
		}
	}
}

/*
==================
S_StopAllSounds
==================
*/
#ifdef SP_GAME
void S_StopSounds()
{
#else
void S_StopSounds(void)
{
#endif
	if (!s_soundStarted)
	{
		return;
	}

	// stop looping sounds
	S_ClearLoopingSounds();

#ifdef USE_OPENAL
	// clear all the s_channels
	if (s_UseOpenAL)
	{
		channel_t* ch = s_channels;
		for (int i = 0; i < s_numChannels; i++, ch++)
		{
			alSourceStop(s_channels[i].alSource);
			alSourcei(s_channels[i].alSource, AL_BUFFER, NULL);
			ch->thesfx = nullptr;
			memset(&ch->MP3StreamHeader, 0, sizeof(MP3STREAM));
			ch->bLooping = false;
			ch->bProcessed = false;
			ch->bPlaying = false;
			ch->bStreaming = false;
		}
	}
	else
	{
#endif
		memset(s_channels, 0, sizeof s_channels);
#ifdef USE_OPENAL
	}
#endif

	// clear out the lip synching override array
	memset(s_entityWavVol, 0, sizeof s_entityWavVol);

	S_ClearSoundBuffer();
}

/*
==================
S_StopAllSounds
 and music
==================
*/
#ifdef SP_GAME
void S_StopAllSounds()
{
#else
void S_StopAllSounds(void)
{
#endif
	if (!s_soundStarted)
	{
		return;
	}
	// stop the background music
	S_StopBackgroundTrack();

	S_StopSounds();
}

/*
==============================================================

continuous looping sounds are added each frame

==============================================================
*/

/*
==================
S_ClearLoopingSounds

==================
*/
#ifdef SP_GAME
void S_ClearLoopingSounds()
{
#else
void S_ClearLoopingSounds(void)
{
#endif
#ifdef USE_OPENAL
	if (s_UseOpenAL)
	{
#ifdef SP_GAME
		for (auto& loopSound : loopSounds)
			loopSound.bProcessed = qfalse;
#else
		for (auto& loopSound : loopSounds)
			loopSound.bProcessed = false;
#endif
	}
#endif
	numLoopSounds = 0;
}

#ifdef SP_GAME
/*
==================
S_AddLoopingSound

Called during entity generation for a frame
Include velocity in case I get around to doing doppler...
==================
*/
void S_AddLoopingSound(const int entityNum, const vec3_t origin, const vec3_t velocity, const sfxHandle_t sfxHandle,
	const soundChannel_t chan)
{
#else
/*
==================
S_StopLoopingSound

Stops all active looping sounds on a specified entity.
Sort of a slow method though, isn't there some better way?
==================
*/
void S_StopLoopingSound(const int entityNum)
{
	int i = 0;

	while (i < numLoopSounds)
	{
		if (loopSounds[i].entnum == entityNum)
		{
			int x = i + 1;
			while (x < numLoopSounds)
			{
				memcpy(&loopSounds[x - 1], &loopSounds[x], sizeof loopSounds[x]);
				x++;
			}
			numLoopSounds--;
		}
		i++;
	}
}

constexpr auto MAX_DOPPLER_SCALE = 50.0f; //arbitrary;

/*
==================
S_AddLoopingSound

Called during entity generation for a frame
Include velocity in case I get around to doing doppler...
==================
*/
void S_AddLoopingSound(const int entityNum, const vec3_t origin, const vec3_t velocity, const sfxHandle_t sfxHandle)
{
#endif
	if (!s_soundStarted || s_soundMuted)
	{
		return;
	}
	if (S_PazaakMuted(-1))
	{
		return;
	}
	if (numLoopSounds >= MAX_LOOP_SOUNDS)
	{
#ifdef SP_GAME
		//assert(numLoopSounds<MAX_LOOP_SOUNDS);
#ifndef FINAL_BUILD
		Com_Printf("S_AddLoopingSound: MAX_LOOP_SOUNDS\n");
#endif
#endif
		return;
	}

	if (sfxHandle < 0 || sfxHandle >= s_numSfx)
	{
		Com_Error(ERR_DROP, "S_AddLoopingSound: handle %i out of range", sfxHandle);
	}

	sfx_t* sfx = &s_knownSfx[sfxHandle];
#ifdef SP_GAME
	if (!sfx->bInMemory)
	{
#else
	if (sfx->bInMemory == qfalse)
	{
#endif
		S_memoryLoad(sfx);
	}
	SND_TouchSFX(sfx);

	if (!sfx->iSoundLengthInSamples)
	{
		Com_Error(ERR_DROP, "%s has length 0", sfx->sSoundName);
	}
	assert(!sfx->pMP3StreamHeader);
	VectorCopy(origin, loopSounds[numLoopSounds].origin);
#ifndef SP_GAME
	VectorCopy(velocity, loopSounds[numLoopSounds].velocity);
	loopSounds[numLoopSounds].doppler = qfalse;
	loopSounds[numLoopSounds].dopplerScale = 1.0;
#endif
	//	VectorCopy( velocity, loopSounds[numLoopSounds].velocity );
	loopSounds[numLoopSounds].sfx = sfx;
	loopSounds[numLoopSounds].volume = SOUND_MAXVOL;
	loopSounds[numLoopSounds].entnum = entityNum;

#ifdef SP_GAME
	loopSounds[numLoopSounds].entchan = chan;
#else
	if (s_doppler->integer && VectorLengthSquared(velocity) > 0.0)
	{
		vec3_t out;

		loopSounds[numLoopSounds].doppler = qtrue;
		const float lena = DistanceSquared(listener_origin, loopSounds[numLoopSounds].origin);
		VectorAdd(loopSounds[numLoopSounds].origin, loopSounds[numLoopSounds].velocity, out);
		const float lenb = DistanceSquared(listener_origin, out);

		loopSounds[numLoopSounds].dopplerScale = lenb / (lena * 100);
		if (loopSounds[numLoopSounds].dopplerScale > MAX_DOPPLER_SCALE)
		{
			loopSounds[numLoopSounds].dopplerScale = MAX_DOPPLER_SCALE;
		}
		else if (loopSounds[numLoopSounds].dopplerScale <= 1.0)
		{
			loopSounds[numLoopSounds].doppler = qfalse; // don't bother doing the math
		}
	}
#endif
	numLoopSounds++;
}

/*
==================
S_AddAmbientLoopingSound
==================
*/
void S_AddAmbientLoopingSound(const vec3_t origin, const unsigned char volume, const sfxHandle_t sfxHandle)
{
	/*const*/
	sfx_t* sfx = nullptr;

	if (!s_soundStarted || s_soundMuted)
	{
		return;
	}
	if (S_PazaakMuted(-1))
	{
		return;
	}
	if (numLoopSounds >= MAX_LOOP_SOUNDS)
	{
		return;
	}

#ifdef USE_OPENAL
	if (s_UseOpenAL)
	{
		if (volume == 0)
			return;
	}
#endif

	if (sfxHandle < 0 || sfxHandle >= s_numSfx)
	{
		Com_Error(ERR_DROP, "S_StartSound: handle %i out of range", sfxHandle);
	}

	sfx = &s_knownSfx[sfxHandle];
	if (sfx->bInMemory == qfalse)
	{
		S_memoryLoad(sfx);
	}
	SND_TouchSFX(sfx);

	if (!sfx->iSoundLengthInSamples)
	{
		Com_Error(ERR_DROP, "%s has length 0", sfx->sSoundName);
	}
	VectorCopy(origin, loopSounds[numLoopSounds].origin);
#ifndef SP_GAME
	loopSounds[numLoopSounds].doppler = qfalse;
	loopSounds[numLoopSounds].dopplerScale = 1.0;
#endif
	loopSounds[numLoopSounds].sfx = sfx;
	assert(!sfx->pMP3StreamHeader);

	//TODO: Calculate the distance falloff
	loopSounds[numLoopSounds].volume = volume;
	numLoopSounds++;
}

/*
==================
S_AddLoopSounds

Spatialize all of the looping sounds.
All sounds are on the same cycle, so any duplicates can just
sum up the channel multipliers.
==================
*/
#ifdef SP_GAME
static void S_AddLoopSounds()
{
#else
static void S_AddLoopSounds(void)
{
#endif
	int left = 0, right = 0, right_total = 0;
	static int loopFrame;

	loopFrame++;
	for (int i = 0; i < numLoopSounds; i++)
	{
		const loopSound_t* loop = &loopSounds[i];
		if (loop->mergeFrame == loopFrame)
		{
			continue; // already merged into an earlier sound
		}

		// find the total contribution of all sounds of this type
		int left_total = right_total = 0;

		for (int j = i; j < numLoopSounds; j++)
		{
			loopSound_t* loop2 = &loopSounds[j];
			if (loop2->sfx != loop->sfx)
			{
				continue;
			}
			loop2->mergeFrame = loopFrame; // don't check this again later

#ifdef SP_GAME
			S_SpatializeOrigin(loop2->origin, loop2->volume, &left, &right, loop2->entchan);
#else
			S_SpatializeOrigin(loop2->origin, loop2->volume, &left, &right, CHAN_AUTO);
#endif
			//FIXME: Allow for volume change!!

			left_total += left;
			right_total += right;
		}

		if (left_total == 0 && right_total == 0)
			continue; // not audible

		// allocate a channel
		channel_t* ch = S_PickChannel(0, 0);
		if (!ch)
			return;

		if (left_total > SOUND_MAXVOL)
			left_total = SOUND_MAXVOL;
		if (right_total > SOUND_MAXVOL)
			right_total = SOUND_MAXVOL;
		ch->leftvol = left_total;
		ch->rightvol = right_total;
		ch->loopSound = qtrue; // remove next frame
		ch->thesfx = loop->sfx;
#ifndef SP_GAME
		ch->uiSound = qfalse;

		ch->doppler = loop->doppler;
		ch->dopplerScale = loop->dopplerScale;
#endif

		// you cannot use MP3 files here because they offer only streaming access, not random
		//
		if (loop->sfx->pMP3StreamHeader)
		{
			Com_Error(ERR_DROP, "S_AddLoopSounds(): Cannot use streamed MP3 files here for random access (%s)\n",
				loop->sfx->sSoundName);
		}
		memset(&ch->MP3StreamHeader, 0, sizeof ch->MP3StreamHeader);
	}
}

//=============================================================================

/*
=================
S_ByteSwapRawSamples

If raw data has been loaded in little endien binary form, this must be done.
If raw data was calculated, as with ADPCM, this should not be called.
=================
*/
static void S_ByteSwapRawSamples(int samples, const int width, int s_channels, const byte* data)
{
	if (width != 2)
	{
		return;
	}
	if (LittleShort 256 == 256)
	{
	}
}

portable_samplepair_t* S_GetRawSamplePointer()
{
	return s_rawsamples;
}

/*
============
S_RawSamples

Music streaming
============
*/
#ifdef SP_GAME
void S_RawSamples(const int samples, const int rate, const int width, const int channels, const byte* data,
	const float volume,
	const qboolean bFirstOrOnlyUpdateThisFrame)
{
#else
void S_RawSamples(const int samples, const int rate, const int width, const int channels, const byte* data,
	const float volume,
	const int bFirstOrOnlyUpdateThisFrame)
{
#endif
	int i = 0;
	int src = 0, dst = 0;

	if (!s_soundStarted || s_soundMuted)
	{
		return;
	}

	int intVolume = 256 * volume;

	if (s_rawend < s_soundtime)
	{
		Com_DPrintf("S_RawSamples: resetting minimum: %i < %i\n", s_rawend, s_soundtime);
		s_rawend = s_soundtime;
	}

#ifdef SP_GAME
	const int rawEndStart = s_rawend;
#endif

	const float scale = static_cast<float>(rate) / dma.speed;

	//Com_Printf ("%i < %i < %i\n", s_soundtime, s_paintedtime, s_rawend);
	if (channels == 2 && width == 2)
	{
		if (scale == 1.0)
		{
			// optimized case
			if (bFirstOrOnlyUpdateThisFrame)
			{
				for (i = 0; i < samples; i++)
				{
					dst = s_rawend & MAX_RAW_SAMPLES - 1;
					s_rawend++;
					s_rawsamples[dst].left = ((short*)data)[i * 2] * intVolume;
					s_rawsamples[dst].right = ((short*)data)[i * 2 + 1] * intVolume;
				}
			}
			else
			{
				for (i = 0; i < samples; i++)
				{
					dst = s_rawend & MAX_RAW_SAMPLES - 1;
					s_rawend++;
					s_rawsamples[dst].left += ((short*)data)[i * 2] * intVolume;
					s_rawsamples[dst].right += ((short*)data)[i * 2 + 1] * intVolume;
				}
			}
		}
		else
		{
			if (bFirstOrOnlyUpdateThisFrame)
			{
				for (i = 0; ; i++)
				{
					src = i * scale;
					if (src >= samples)
						break;
					dst = s_rawend & MAX_RAW_SAMPLES - 1;
					s_rawend++;
#ifdef SP_GAME
					//Don't overflow if resampling.
					if (s_rawend > rawEndStart + MAX_RAW_SAMPLES)
						break;
#endif
					s_rawsamples[dst].left = ((short*)data)[src * 2] * intVolume;
					s_rawsamples[dst].right = ((short*)data)[src * 2 + 1] * intVolume;
				}
			}
			else
			{
				for (i = 0; ; i++)
				{
					src = i * scale;
					if (src >= samples)
						break;
					dst = s_rawend & MAX_RAW_SAMPLES - 1;
					s_rawend++;
#ifdef SP_GAME
					//Don't overflow if resampling.
					if (s_rawend > rawEndStart + MAX_RAW_SAMPLES)
						break;
#endif
					s_rawsamples[dst].left += ((short*)data)[src * 2] * intVolume;
					s_rawsamples[dst].right += ((short*)data)[src * 2 + 1] * intVolume;
				}
			}
		}
	}
	else if (channels == 1 && width == 2)
	{
		if (bFirstOrOnlyUpdateThisFrame)
		{
			for (i = 0; ; i++)
			{
				src = i * scale;
				if (src >= samples)
					break;
				dst = s_rawend & MAX_RAW_SAMPLES - 1;
				s_rawend++;
#ifdef SP_GAME
				//Don't overflow if resampling.
				if (s_rawend > rawEndStart + MAX_RAW_SAMPLES)
					break;
#endif
				s_rawsamples[dst].left = ((short*)data)[src] * intVolume;
				s_rawsamples[dst].right = ((short*)data)[src] * intVolume;
			}
		}
		else
		{
			for (i = 0; ; i++)
			{
				src = i * scale;
				if (src >= samples)
					break;
				dst = s_rawend & MAX_RAW_SAMPLES - 1;
				s_rawend++;
#ifdef SP_GAME
				//Don't overflow if resampling.
				if (s_rawend > rawEndStart + MAX_RAW_SAMPLES)
					break;
#endif
				s_rawsamples[dst].left += ((short*)data)[src] * intVolume;
				s_rawsamples[dst].right += ((short*)data)[src] * intVolume;
			}
		}
	}
	else if (channels == 2 && width == 1)
	{
		intVolume *= 256;

		if (bFirstOrOnlyUpdateThisFrame)
		{
			for (i = 0; ; i++)
			{
				src = i * scale;
				if (src >= samples)
					break;
				dst = s_rawend & MAX_RAW_SAMPLES - 1;
				s_rawend++;
#ifdef SP_GAME
				//Don't overflow if resampling.
				if (s_rawend > rawEndStart + MAX_RAW_SAMPLES)
					break;
#endif
				s_rawsamples[dst].left = ((char*)data)[src * 2] * intVolume;
				s_rawsamples[dst].right = ((char*)data)[src * 2 + 1] * intVolume;
			}
		}
		else
		{
			for (i = 0; ; i++)
			{
				src = i * scale;
				if (src >= samples)
					break;
				dst = s_rawend & MAX_RAW_SAMPLES - 1;
				s_rawend++;
#ifdef SP_GAME
				//Don't overflow if resampling.
				if (s_rawend > rawEndStart + MAX_RAW_SAMPLES)
					break;
#endif
				s_rawsamples[dst].left += ((char*)data)[src * 2] * intVolume;
				s_rawsamples[dst].right += ((char*)data)[src * 2 + 1] * intVolume;
			}
		}
	}
	else if (channels == 1 && width == 1)
	{
		intVolume *= 256;

		if (bFirstOrOnlyUpdateThisFrame)
		{
			for (i = 0; ; i++)
			{
				src = i * scale;
				if (src >= samples)
					break;
				dst = s_rawend & MAX_RAW_SAMPLES - 1;
				s_rawend++;
#ifdef SP_GAME
				//Don't overflow if resampling.
				if (s_rawend > rawEndStart + MAX_RAW_SAMPLES)
					break;
				s_rawsamples[dst].left = (const_cast<byte*>(data)[src] - 128) * intVolume;
				s_rawsamples[dst].right = (const_cast<byte*>(data)[src] - 128) * intVolume;
#else
				s_rawsamples[dst].left = (((byte*)data)[src] - 128) * intVolume;
				s_rawsamples[dst].right = (((byte*)data)[src] - 128) * intVolume;
#endif
			}
		}
		else
		{
			for (i = 0; ; i++)
			{
				src = i * scale;
				if (src >= samples)
					break;
				dst = s_rawend & MAX_RAW_SAMPLES - 1;
				s_rawend++;
#ifdef SP_GAME
				//Don't overflow if resampling.
				if (s_rawend > rawEndStart + MAX_RAW_SAMPLES)
					break;
				s_rawsamples[dst].left += (const_cast<byte*>(data)[src] - 128) * intVolume;
				s_rawsamples[dst].right += (const_cast<byte*>(data)[src] - 128) * intVolume;
#else
				s_rawsamples[dst].left += (((byte*)data)[src] - 128) * intVolume;
				s_rawsamples[dst].right += (((byte*)data)[src] - 128) * intVolume;
#endif
			}
		}
	}

	if (s_rawend > s_soundtime + MAX_RAW_SAMPLES)
	{
		Com_DPrintf("S_RawSamples: overflowed %i > %i\n", s_rawend, s_soundtime);
	}
}

//=============================================================================

/*
=====================
S_UpdateEntityPosition

let the sound system know where an entity currently is
======================
*/
void S_UpdateEntityPosition(const int entityNum, const vec3_t origin)
{
	if (entityNum < 0 || entityNum >= MAX_GENTITIES)
	{
		Com_Error(ERR_DROP, "S_UpdateEntityPosition: bad entityNum %i", entityNum);
	}

#ifdef USE_OPENAL
	if (s_UseOpenAL)
	{
		if (entityNum == 0)
			return;

		channel_t* ch = s_channels + 1;
		for (int i = 1; i < s_numChannels; i++, ch++)
		{
			if (s_channels[i].bPlaying && s_channels[i].entnum == entityNum && !s_channels[i].bLooping)
			{
				// Ignore position updates for CHAN_VOICE_GLOBAL
				if (ch->entchannel != CHAN_VOICE_GLOBAL && ch->entchannel != CHAN_ANNOUNCER)
				{
					ALfloat pos[3]{};
					pos[0] = origin[0];
					pos[1] = origin[2];
					pos[2] = -origin[1];
					alSourcefv(s_channels[i].alSource, AL_POSITION, pos);

					UpdateEAXBuffer(ch);
				}

				/*				pos[0] = origin[0];
								pos[1] = origin[2];
								pos[2] = -origin[1];
								alSourcefv(s_channels[i].alSource, AL_POSITION, pos);

								if ((s_bEALFileLoaded) && !( ch->entchannel == CHAN_VOICE || ch->entchannel == CHAN_VOICE_ATTEN || ch->entchannel == CHAN_VOICE_GLOBAL ) )
								{
									UpdateEAXBuffer(ch);
								}
				*/
			}
		}
	}
#endif

	VectorCopy(origin, s_entityPosition[entityNum]);
}

// Given a current wav we are playing, and our position within it, lets figure out its volume...
//
// (this is mostly Jake's code from EF1, which explains a lot...:-)
//
static int next_amplitude = 0;

#ifdef SP_GAME
static int S_CheckAmplitude(channel_t* ch, const int s_oldpaintedtime)
{
	if (!ch->thesfx || !ch->thesfx->pSoundData || ch->thesfx->iSoundLengthInSamples <= 0)
	{
		// optional: log once for diagnostics
		if (s_entityWavVol_back[ch->entnum]) return s_entityWavVol_back[ch->entnum];
		return 0;
	}
#else
static int S_CheckAmplitude(channel_t* ch, const unsigned int s_oldpaintedtime)
{
#endif
	// now, is this a cycle - or have we just started a new sample - where we should update the backup table, and write this value
	// into the new table? or should we just take the value FROM the back up table and feed it out.
	assert(ch->startSample != START_SAMPLE_IMMEDIATE);
	if (ch->startSample == s_oldpaintedtime || next_amplitude < s_soundtime)
		//(ch->startSample == START_SAMPLE_IMMEDIATE)//!s_entityWavVol_back[ch->entnum]
	{
		int sample = 0;
		int sample_total = 0;
		int count = 0;

		// if we haven't started the sample yet, we must be at the beginning
		auto current_pos_s = ch->thesfx->pSoundData;
		//		current_pos_c = ((char*)ch->thesfx->data);

		//if (ch->startSample != START_SAMPLE_IMMEDIATE)
		//{
		// figure out where we are in the sample right now.
		const int offset = s_oldpaintedtime - ch->startSample; //s_paintedtime
		current_pos_s += offset;
		//			current_pos_c += offset;
		//}

		// scan through 10 samples 100( at 11hz or 200 at 22hz) samples apart.
		//
		for (int i = 0; i < 10; i++)
		{
			//
			// have we run off the end?
			if (offset + i * 100 > ch->thesfx->iSoundLengthInSamples)
			{
				break;
			}
			//			if (ch->thesfx->width == 1)
			//			{
			//				sample = current_pos_c[i*100];
			//			}
			//			else
			{
				switch (ch->thesfx->eSoundCompressionMethod)
				{
				case ct_16:
				{
					sample = current_pos_s[i * 100];
				}
				break;

				case ct_MP3:
				{
					const int iIndex = i * 100 + (offset * /*ch->thesfx->width*/2 - ch->iMP3SlidingDecodeWindowPos);
					const short* pwSamples = (short*)(ch->MP3SlidingDecodeBuffer + iIndex);

					sample = *pwSamples;
				}
				break;

				default:
				{
					assert(0);
					sample = 0;
				}
				break;
				}

				//				if (sample < 0)
				//					sample = -sample;
				sample = sample >> 8;
			}
			// square it for better accuracy
			sample_total += sample * sample;
			count++;
		}

		// if we are already done with this sample, then its silence
		if (!count)
		{
			return 0;
		}
		sample_total /= count;

		// I hate doing this, but its the simplest way
		if (sample_total < ch->thesfx->fVolRange * s_lip_threshold_1->value)
		{
			// tell the scripts that are relying on this that we are still going, but actually silent right now.
			sample = -1;
		}
		else if (sample_total < ch->thesfx->fVolRange * s_lip_threshold_2->value)
		{
			sample = 1;
		}
		else if (sample_total < ch->thesfx->fVolRange * s_lip_threshold_3->value)
		{
			sample = 2;
		}
		else if (sample_total < ch->thesfx->fVolRange * s_lip_threshold_4->value)
		{
			sample = 3;
		}
		else
		{
			sample = 4;
		}

#ifdef SP_GAME
#ifdef _MSC_VER
		//		OutputDebugString(va("Returning sample %d\n",sample));
#endif
#endif

		// store away the value we got into the back up table
		s_entityWavVol_back[ch->entnum] = sample;
		return sample;
	}
	// no, just get last value calculated from backup table
	assert(s_entityWavVol_back[ch->entnum]);
	return s_entityWavVol_back[ch->entnum];
}

/*
============
S_Respatialize

Change the volumes of all the playing sounds for changes in their positions
============
*/
#ifdef SP_GAME
void S_Respatialize(const int entityNum, const vec3_t head, vec3_t axis[3], const qboolean inwater)
{
#else
void S_Respatialize(const int entityNum, const vec3_t head, matrix3_t axis, const int inwater)
{
#endif
#ifdef USE_OPENAL
	EAXOCCLUSIONPROPERTIES eaxOCProp{};
	EAXACTIVEFXSLOTS eaxActiveSlots{};
#endif
	int i = 0;
	channel_t* ch = nullptr;

	if (!s_soundStarted || s_soundMuted)
	{
		return;
	}

#ifdef USE_OPENAL
	if (s_UseOpenAL)
	{
		listener_pos[0] = head[0];
		listener_pos[1] = head[2];
		listener_pos[2] = -head[1];
		alListenerfv(AL_POSITION, listener_pos);

		listener_ori[0] = axis[0][0];
		listener_ori[1] = axis[0][2];
		listener_ori[2] = -axis[0][1];
		listener_ori[3] = axis[2][0];
		listener_ori[4] = axis[2][2];
		listener_ori[5] = -axis[2][1];
		alListenerfv(AL_ORIENTATION, listener_ori);

		// Update EAX effects here
		if (s_bEALFileLoaded)
		{
			// Check if the Listener is underwater
			if (inwater)
			{
				// Check if we have already applied Underwater effect
				if (!s_bInWater)
				{
					// New underwater fix
					for (i = 0; i < EAX_MAX_FXSLOTS; i++)
					{
						s_FXSlotInfo[i].lEnvID = -1;
					}

					// Load underwater reverb effect into FX Slot 0, and set this as the Primary FX Slot
					unsigned int ulEnvironment = EAX_ENVIRONMENT_UNDERWATER;
					s_eaxSet(&EAXPROPERTYID_EAX40_FXSlot0, EAXREVERB_ENVIRONMENT,
						NULL, &ulEnvironment, sizeof(unsigned int));
					s_EnvironmentID = 999;

					s_eaxSet(&EAXPROPERTYID_EAX40_Context, EAXCONTEXT_PRIMARYFXSLOTID, NULL,
						(ALvoid*)&EAXPROPERTYID_EAX40_FXSlot0,
						sizeof(GUID));

					// Occlude all sounds into this environment, and mute all their sends to other reverbs
					eaxOCProp.lOcclusion = -3000;
					eaxOCProp.flOcclusionLFRatio = 0.0f;
					eaxOCProp.flOcclusionRoomRatio = 1.37f;
					eaxOCProp.flOcclusionDirectRatio = 1.0f;

					eaxActiveSlots.guidActiveFXSlots[0] = EAX_NULL_GUID;
					eaxActiveSlots.guidActiveFXSlots[1] = EAX_PrimaryFXSlotID;

					ch = s_channels + 1;
					for (i = 1; i < s_numChannels; i++, ch++)
					{
						// New underwater fix
						s_channels[i].lSlotID = -1;

						s_eaxSet(&EAXPROPERTYID_EAX40_Source, EAXSOURCE_OCCLUSIONPARAMETERS,
							ch->alSource, &eaxOCProp, sizeof(EAXOCCLUSIONPROPERTIES));

						s_eaxSet(&EAXPROPERTYID_EAX40_Source, EAXSOURCE_ACTIVEFXSLOTID, ch->alSource,
							&eaxActiveSlots, 2 * sizeof(GUID));
					}

					s_bInWater = true;
				}
			}
			else
			{
				// Not underwater ... check if the underwater effect is still present
				if (s_bInWater)
				{
					s_bInWater = false;

					// Remove underwater Reverb effect, and reset Occlusion / Obstruction amount on all Sources
					UpdateEAXListener();

					ch = s_channels + 1;
					for (i = 1; i < s_numChannels; i++, ch++)
					{
						UpdateEAXBuffer(ch);
					}
				}
				else
				{
					UpdateEAXListener();
				}
			}
		}
	}
	else
	{
#endif
		listener_number = entityNum;
		VectorCopy(head, listener_origin);
		VectorCopy(axis[0], listener_axis[0]);
		VectorCopy(axis[1], listener_axis[1]);
		VectorCopy(axis[2], listener_axis[2]);

		// update spatialization for dynamic sounds
		ch = s_channels;
		for (i = 0; i < MAX_CHANNELS; i++, ch++)
		{
			if (!ch->thesfx)
			{
				continue;
			}
			if (ch->loopSound)
			{
				// loopSounds are regenerated fresh each frame
				Channel_Clear(ch); // memset (ch, 0, sizeof(*ch));
				continue;
			}

			// anything coming from the view entity will always be full volume
			// anything coming from the view entity will always be full volume
			// (2026-12-22) and a global voice, as in SP: it was weighted by the speaker's direction, so a line of a scene had
			// half the volume with the speaker in front of the camera, and was in one ear only with him at the side
			if (ch->entnum == listener_number || ch->entchannel == CHAN_VOICE_GLOBAL || ch->entchannel ==
				CHAN_ANNOUNCER)
			{
				ch->leftvol = ch->master_vol;
				ch->rightvol = ch->master_vol;
			}
			else
			{
#ifdef SP_GAME
				const vec3_t* origin = nullptr;
				if (ch->fixed_origin)
				{
					origin = &ch->origin;
				}
				else
				{
					origin = &s_entityPosition[ch->entnum];
				}

				S_SpatializeOrigin(*origin, static_cast<float>(ch->master_vol), &ch->leftvol, &ch->rightvol,
					ch->entchannel);
#else
				vec3_t origin;
				if (ch->fixed_origin)
				{
					VectorCopy(ch->origin, origin);
				}
				else
				{
					VectorCopy(s_entityPosition[ch->entnum], origin);
				}

				S_SpatializeOrigin(origin, static_cast<float>(ch->master_vol), &ch->leftvol, &ch->rightvol,
					ch->entchannel);
#endif
			}

			//NOTE: Made it so that voice sounds keep playing, even out of range
			//		so that tasks waiting for sound completion keep proper timing
			if (!(ch->entchannel == CHAN_VOICE || ch->entchannel == CHAN_VOICE_ATTEN || ch->entchannel ==
				CHAN_VOICE_GLOBAL) && !ch->leftvol && !ch->rightvol)
			{
				Channel_Clear(ch); // memset (ch, 0, sizeof(*ch));
			}
		}

		// add loopsounds
		S_AddLoopSounds();
#ifdef USE_OPENAL
	}
#endif
}

/*
========================
S_ScanChannelStarts

Returns qtrue if any new sounds were started since the last mix
========================
*/
#ifdef SP_GAME
static qboolean S_ScanChannelStarts()
{
#else
static qboolean S_ScanChannelStarts(void)
{
#endif
	qboolean newSamples = qfalse;
	channel_t* ch = s_channels;
	for (int i = 0; i < MAX_CHANNELS; i++, ch++)
	{
		if (!ch->thesfx)
		{
			continue;
		}
		if (ch->loopSound)
		{
			continue;
		}

		// if this channel was just started this frame,
		// set the sample count to it begins mixing
		// into the very first sample
		if (ch->startSample == START_SAMPLE_IMMEDIATE)
		{
			ch->startSample = s_paintedtime;
			newSamples = qtrue;
			continue;
		}

		// if it is completely finished by now, clear it
#ifdef SP_GAME
		if (ch->startSample + ch->thesfx->iSoundLengthInSamples <= s_paintedtime)
		{
			ch->thesfx = nullptr;
		}
	}

	return newSamples;
}

// this is now called AFTER the DMA painting, since it's only the painter calls that cause the MP3s to be unpacked,
//	and therefore to have data readable by the lip-sync volume calc code.
//
static void S_DoLipSynchs(const int s_oldpaintedtime)
{
#else
		if (static_cast<int>(ch->startSample + ch->thesfx->iSoundLengthInSamples) <= s_paintedtime)
		{
			ch->thesfx = nullptr;
		}
	}

	return newSamples;
}

// this is now called AFTER the DMA painting, since it's only the painter calls that cause the MP3s to be unpacked,
//	and therefore to have data readable by the lip-sync volume calc code.
//
static void S_DoLipSynchs(const unsigned s_oldpaintedtime)
{
#endif
	// clear out the lip synching override array for this frame
	memset(s_entityWavVol, 0, MAX_GENTITIES * 4);

	channel_t* ch = s_channels;
	for (int i = 0; i < MAX_CHANNELS; i++, ch++)
	{
		if (!ch->thesfx)
		{
			continue;
		}
		if (ch->loopSound)
		{
			continue;
		}

		// if we are playing a sample that should override the lip texture on its owning model, lets figure out
		// what the amplitude is, stick it in a table, then return it
		if (ch->entchannel == CHAN_VOICE || ch->entchannel == CHAN_VOICE_ATTEN || ch->entchannel == CHAN_VOICE_GLOBAL)
		{
			// go away and work out amplitude for this sound we are playing right now.
			s_entityWavVol[ch->entnum] = S_CheckAmplitude(ch, s_oldpaintedtime);
			if (s_show->integer == 3)
			{
				Com_Printf("(%i)%i %s vol = %i\n", ch->entnum, i, ch->thesfx->sSoundName, s_entityWavVol[ch->entnum]);
			}
		}
	}

	if (next_amplitude < s_soundtime)
	{
		next_amplitude = s_soundtime + 800;
	}
}

#ifdef SP_GAME
/*
============
S_Update

Called once each time through the main loop
============
*/
void S_Update()
{
#else
// stops every sound but the menu's own (the in-game menu opened)
static void S_StopGameSounds()
{
	S_ClearLoopingSounds();

	channel_t* ch = s_channels;
	for (int i = 0; i < MAX_CHANNELS; i++, ch++)
	{
		if (!ch->thesfx || ch->uiSound)
		{
			continue;
		}
#ifdef USE_OPENAL
		if (s_UseOpenAL)
		{
			alSourceStop(ch->alSource);
			alSourcei(ch->alSource, AL_BUFFER, NULL);
			ch->thesfx = nullptr;
			memset(&ch->MP3StreamHeader, 0, sizeof(MP3STREAM));
			ch->bLooping = false;
			ch->bProcessed = false;
			ch->bPlaying = false;
			ch->bStreaming = false;
			continue;
		}
#endif
		ch->thesfx = nullptr;
		ch->loopSound = qfalse;
	}

	// clear out the lip synching override array
	memset(s_entityWavVol, 0, sizeof s_entityWavVol);
}

/*
============
S_Update

Called once each time through the main loop
============
*/
void S_Update(void)
{
#endif
	PROFILE_ZONE("Sound update");
	if (s_pazaakMute && s_pazaakMute->modified)
	{
		s_pazaakMute->modified = qfalse;
		if (s_pazaakMute->integer)
		{
			S_StopSounds(); // the Pazaak board opened: only its sounds from now on
		}
	}
	if (s_pazaakMute && s_pazaakMute->integer && !(Key_GetCatcher() & 0x0002))
	{
		Cvar_Set("s_pazaakMute", "0"); // no UI any more (KEYCATCH_UI): the board was closed some other way
	}
#ifndef SP_GAME
	// the in-game menu just opened: stop the game's sounds and loops (new ones are kept out while it stays open), the
	// menu's own sounds keep playing; closing it lets everything back in
	static qboolean s_menuMuted = qfalse;
	if (S_InGameMenuOpen() != s_menuMuted)
	{
		s_menuMuted = S_InGameMenuOpen();
		if (s_menuMuted && s_soundStarted)
		{
			S_StopGameSounds();
		}
	}
#endif

	if (!s_soundStarted || s_soundMuted)
	{
		return;
	}

	//
	// debugging output
	//
	if (s_show->integer == 2)
	{
#ifndef SP_GAME
		int total = 0;
		int totalMeg = 0;
#endif
		//int total = 0;
		//int totalMeg =0;
		channel_t* ch = s_channels;
		for (int i = 0; i < MAX_CHANNELS; i++, ch++)
		{
			if (ch->thesfx && (ch->leftvol || ch->rightvol))
			{
				Com_Printf("(%i) %3i %3i %s\n", ch->entnum, ch->leftvol, ch->rightvol, ch->thesfx->sSoundName);
#ifdef SP_GAME
				//total++;
				//totalMeg += Z_Size(ch->thesfx->pSoundData);
				//if (ch->thesfx->pMP3StreamHeader)
				//{
				//	totalMeg += sizeof(*ch->thesfx->pMP3StreamHeader);
				//}
			}
		}
#else
				total++;
				totalMeg += Z_Size(ch->thesfx->pSoundData);
				if (ch->thesfx->pMP3StreamHeader)
				{
					totalMeg += sizeof * ch->thesfx->pMP3StreamHeader;
				}
			}
		}

		if (total)
			Com_Printf("----(%i)---- painted: %i, SND %.2fMB\n", total, s_paintedtime, totalMeg / 1024.0f / 1024.0f);
#endif

		//if (total)
		//	Com_Printf ("----(%i)---- painted: %i, SND %.2fMB\n", total, s_paintedtime, totalMeg/1024.0f/1024.0f);
	}

	// The Open AL code, handles background music in the S_UpdateRawSamples function
#ifdef USE_OPENAL
	if (!s_UseOpenAL)
#endif
	{
		// add raw data from streamed samples
		S_UpdateBackgroundTrack();
	}

	// mix some sound
	S_Update_();
}

#ifdef SP_GAME
static void S_GetSoundtime()
{
#else
static void S_GetSoundtime(void)
{
#endif
	static int buffers;
	static int oldsamplepos;

	const int fullsamples = dma.samples / dma.channels;

#ifndef SP_GAME
	if (CL_VideoRecording())
	{
		const float fps = Q_min(cl_aviFrameRate->value, 1000.0f);
		const float frameDuration = Q_max(dma.speed / fps, 1.0f) + clc.aviSoundFrameRemainder;
		const int msec = static_cast<int>(frameDuration);
		s_soundtime += msec;
		clc.aviSoundFrameRemainder = frameDuration - msec;
		return;
	}
#endif

	// it is possible to miscount buffers if it has wrapped twice between
	// calls to S_Update.  Oh well.
	const int samplepos = SNDDMA_GetDMAPos();
	if (samplepos < oldsamplepos)
	{
		buffers++; // buffer wrapped

		if (s_paintedtime > 0x40000000)
		{
			// time to chop things off to avoid 32 bit limits
			buffers = 0;
			s_paintedtime = fullsamples;
			S_StopAllSounds();
		}
	}
	oldsamplepos = samplepos;

	s_soundtime = buffers * fullsamples + samplepos / dma.channels;

#if 0
	// check to make sure that we haven't overshot
	if (s_paintedtime < s_soundtime)
	{
		Com_DPrintf("S_Update_ : overflow\n");
		s_paintedtime = s_soundtime;
	}
#endif

	if (dma.submission_chunk < 256)
	{
		s_paintedtime = static_cast<int>(s_soundtime + s_mixPreStep->value * dma.speed);
	}
	else
	{
		s_paintedtime = s_soundtime + dma.submission_chunk;
	}
}

#ifdef SP_GAME
// video recording (cl_avi.cpp): SP's mixer repaints the mix-ahead window every frame, so the audio is taken from
// the DMA buffer once it has been played (s_soundtime passed it), not where it is mixed
qboolean CL_VideoRecording(void);
void CL_WriteAVIAudioFrame(const byte* pcmBuffer, int size);

static void S_CaptureVideoAudio()
{
	static int aviSoundTime = -1;

	if (!CL_VideoRecording() || dma.samplebits != 16 || dma.channels != 2 || !dma.buffer)
	{
		aviSoundTime = -1;
		return;
	}
	if (aviSoundTime < 0 || aviSoundTime > s_soundtime)
	{// recording just started (or the sound time was reset): from now on
		aviSoundTime = s_soundtime;
		return;
	}

	const int ringFrames = dma.samples >> 1; // stereo sample pairs in the buffer
	int count = s_soundtime - aviSoundTime;

	if (count > ringFrames)
	{// a long hitch: the buffer was overwritten, keep the sync with silence
		static byte silence[4096];
		int missing = (count - ringFrames) * 4;
		while (missing > 0)
		{
			const int n = missing < static_cast<int>(sizeof silence) ? missing : static_cast<int>(sizeof silence);
			CL_WriteAVIAudioFrame(silence, n);
			missing -= n;
		}
		aviSoundTime = s_soundtime - ringFrames;
		count = ringFrames;
	}

	const short* ring = reinterpret_cast<const short*>(dma.buffer);
	while (count > 0)
	{
		const int pos = aviSoundTime & (ringFrames - 1);
		const int n = count < ringFrames - pos ? count : ringFrames - pos;
		CL_WriteAVIAudioFrame(reinterpret_cast<const byte*>(ring + pos * 2), n * 4);
		aviSoundTime += n;
		count -= n;
	}
}

void S_Update_()
{
#else
void S_Update_(void)
{
#endif
	if (!s_soundStarted || s_soundMuted)
	{
		return;
	}

#ifdef USE_OPENAL
	if (s_UseOpenAL)
	{
#ifndef SP_GAME
		float pos[3]{};
#endif
		UpdateSingleShotSounds();

		channel_t* ch = s_channels + 1;
		for (int i = 1; i < MAX_CHANNELS; i++, ch++)
		{
#ifdef SP_GAME
			float pos[3]{};

			if (!ch->thesfx || ch->bPlaying)
				continue;
#else
			if (!ch->thesfx || (ch->bPlaying))
				continue;
#endif

			const int source = ch - s_channels;

			if (ch->entchannel == CHAN_VOICE_GLOBAL || ch->entchannel == CHAN_ANNOUNCER)
			{
				// Always play these sounds at 0,0,-1 (in front of listener)
				pos[0] = 0.0f;
				pos[1] = 0.0f;
				pos[2] = -1.0f;

				alSourcefv(s_channels[source].alSource, AL_POSITION, pos);
				alSourcei(s_channels[source].alSource, AL_LOOPING, AL_FALSE);
				alSourcei(s_channels[source].alSource, AL_SOURCE_RELATIVE, AL_TRUE);
				if (ch->entchannel == CHAN_ANNOUNCER)
				{
#ifdef SP_GAME
					alSourcef(s_channels[source].alSource, AL_GAIN,
						static_cast<float>(ch->master_vol) * s_volume->value / 255.0f);
				}
				else
				{
					alSourcef(s_channels[source].alSource, AL_GAIN,
						static_cast<float>(ch->master_vol) * s_volumeVoice->value / 255.0f);
#else
					alSourcef(s_channels[source].alSource, AL_GAIN,
						(static_cast<float>(ch->master_vol) * s_volume->value) / 255.0f);
				}
				else
				{
					alSourcef(s_channels[source].alSource, AL_GAIN,
						(static_cast<float>(ch->master_vol) * s_volumeVoice->value) / 255.0f);
#endif
				}
			}
			else
			{
				// Get position of source
				if (ch->fixed_origin)
				{
					pos[0] = ch->origin[0];
					pos[1] = ch->origin[2];
					pos[2] = -ch->origin[1];
					alSourcei(s_channels[source].alSource, AL_SOURCE_RELATIVE, AL_FALSE);
				}
				else
				{
					if (ch->entnum == listener_number)
					{
						pos[0] = 0.0f;
						pos[1] = 0.0f;
						pos[2] = 0.0f;
						alSourcei(s_channels[source].alSource, AL_SOURCE_RELATIVE, AL_TRUE);
					}
					else
					{
						// Get position of Entity
						if (ch->bLooping)
						{
							pos[0] = loopSounds[ch->entnum].origin[0];
							pos[1] = loopSounds[ch->entnum].origin[2];
							pos[2] = -loopSounds[ch->entnum].origin[1];
						}
						else
						{
							pos[0] = s_entityPosition[ch->entnum][0];
							pos[1] = s_entityPosition[ch->entnum][2];
							pos[2] = -s_entityPosition[ch->entnum][1];
						}
						alSourcei(s_channels[source].alSource, AL_SOURCE_RELATIVE, AL_FALSE);
					}
				}

				alSourcefv(s_channels[source].alSource, AL_POSITION, pos);
				alSourcei(s_channels[source].alSource, AL_LOOPING, AL_FALSE);

				if (ch->entchannel == CHAN_VOICE)
				{
					// Reduced fall-off (Large Reference Distance), affected by Voice Volume
					alSourcef(s_channels[source].alSource, AL_REFERENCE_DISTANCE, DEFAULT_VOICE_REF_DISTANCE);
#ifdef SP_GAME
					alSourcef(s_channels[source].alSource, AL_GAIN,
						static_cast<float>(ch->master_vol) * s_volumeVoice->value / 255.0f);
#else
					alSourcef(s_channels[source].alSource, AL_GAIN,
						(static_cast<float>(ch->master_vol) * s_volumeVoice->value) / 255.0f);
#endif
				}
				else if (ch->entchannel == CHAN_VOICE_ATTEN)
				{
					// Normal fall-off, affected by Voice Volume
					alSourcef(s_channels[source].alSource, AL_REFERENCE_DISTANCE, DEFAULT_REF_DISTANCE);
#ifdef SP_GAME
					alSourcef(s_channels[source].alSource, AL_GAIN,
						static_cast<float>(ch->master_vol) * s_volumeVoice->value / 255.0f);
#else
					alSourcef(s_channels[source].alSource, AL_GAIN,
						(static_cast<float>(ch->master_vol) * s_volumeVoice->value) / 255.0f);
#endif
				}
				else if (ch->entchannel == CHAN_LESS_ATTEN)
				{
					// Reduced fall-off, affected by Sound Effect Volume
					alSourcef(s_channels[source].alSource, AL_REFERENCE_DISTANCE, DEFAULT_VOICE_REF_DISTANCE);
#ifdef SP_GAME
					alSourcef(s_channels[source].alSource, AL_GAIN,
						static_cast<float>(ch->master_vol) * s_volume->value / 255.f);
#else
					alSourcef(s_channels[source].alSource, AL_GAIN,
						(static_cast<float>(ch->master_vol) * s_volume->value) / 255.f);
#endif
				}
				else
				{
					// Normal fall-off, affect by Sound Effect Volume
					alSourcef(s_channels[source].alSource, AL_REFERENCE_DISTANCE, DEFAULT_REF_DISTANCE);
#ifdef SP_GAME
					alSourcef(s_channels[source].alSource, AL_GAIN,
						static_cast<float>(ch->master_vol) * s_volume->value / 255.f);
#else
					alSourcef(s_channels[source].alSource, AL_GAIN,
						(static_cast<float>(ch->master_vol) * s_volume->value) / 255.f);
#endif
				}
			}

			if (s_bEALFileLoaded)
				UpdateEAXBuffer(ch);

			if (ch->thesfx->pMP3StreamHeader)
			{
				int nBuffersToAdd;
#ifdef SP_GAME
				memcpy(&ch->MP3StreamHeader, ch->thesfx->pMP3StreamHeader, sizeof ch->MP3StreamHeader);
#else
				memcpy(&ch->MP3StreamHeader, ch->thesfx->pMP3StreamHeader, sizeof(ch->MP3StreamHeader));
#endif
				ch->iMP3SlidingDecodeWritePos = 0;
				ch->iMP3SlidingDecodeWindowPos = 0;

				// Reset streaming buffers status's
				for (i = 0; i < NUM_STREAMING_BUFFERS; i++)
					ch->buffers[i].Status = UNQUEUED;

				// Decode (STREAMING_BUFFER_SIZE / 1152) MP3 frames for each of the NUM_STREAMING_BUFFERS AL Buffers
				for (i = 0; i < NUM_STREAMING_BUFFERS; i++)
				{
					int nTotalBytesDecoded = 0;

#ifdef SP_GAME
					for (int j = 0; j < STREAMING_BUFFER_SIZE / 1152; j++)
					{
#else
					for (int j = 0; j < (STREAMING_BUFFER_SIZE / 1152); j++)
					{
#endif
						const int nBytesDecoded = C_MP3Stream_Decode(&ch->MP3StreamHeader, 0); // added ,0 ?
						memcpy(ch->buffers[i].Data + nTotalBytesDecoded, ch->MP3StreamHeader.bDecodeBuffer,
							nBytesDecoded);
						if (ch->entchannel == CHAN_VOICE || ch->entchannel == CHAN_VOICE_ATTEN || ch->entchannel ==
							CHAN_VOICE_GLOBAL)
						{
							if (ch->thesfx->lipSyncData)
							{
#ifdef SP_GAME
								ch->thesfx->lipSyncData[i * NUM_STREAMING_BUFFERS + j] = S_MP3PreProcessLipSync(
									ch, (short*)ch->MP3StreamHeader.bDecodeBuffer);
#else
								ch->thesfx->lipSyncData[(i * NUM_STREAMING_BUFFERS) + j] = S_MP3PreProcessLipSync(
									ch, (short*)(ch->MP3StreamHeader.bDecodeBuffer));
#endif
							}
							else
							{
#ifdef _DEBUG
#ifdef SP_GAME
#ifdef _MSC_VER
								char szString[256];
								sprintf(szString, "Missing lip-sync info. for %s\n", ch->thesfx->sSoundName);
								OutputDebugString(szString);
#endif
#else
								Com_OPrintf("Missing lip-sync info. for %s\n", ch->thesfx->sSoundName);
#endif
#endif
							}
						}
						nTotalBytesDecoded += nBytesDecoded;
					}

					if (nTotalBytesDecoded != STREAMING_BUFFER_SIZE)
					{
#ifdef SP_GAME
						memset(ch->buffers[i].Data + nTotalBytesDecoded, 0, STREAMING_BUFFER_SIZE - nTotalBytesDecoded);
#else
						memset(ch->buffers[i].Data + nTotalBytesDecoded, 0,
							(STREAMING_BUFFER_SIZE - nTotalBytesDecoded));
#endif
						break;
					}
				}

				if (i >= NUM_STREAMING_BUFFERS)
					nBuffersToAdd = NUM_STREAMING_BUFFERS;
				else
					nBuffersToAdd = i + 1;

				// Make sure queue is empty first
				alSourcei(s_channels[source].alSource, AL_BUFFER, NULL);

				for (i = 0; i < nBuffersToAdd; i++)
				{
					// Copy decoded data to AL Buffer
					alBufferData(ch->buffers[i].BufferID, AL_FORMAT_MONO16, ch->buffers[i].Data, STREAMING_BUFFER_SIZE,
						22050);

					// Queue AL Buffer on Source
#ifdef SP_GAME
					alSourceQueueBuffers(s_channels[source].alSource, 1, &ch->buffers[i].BufferID);
#else
					alSourceQueueBuffers(s_channels[source].alSource, 1, &(ch->buffers[i].BufferID));
#endif
					if (alGetError() == AL_NO_ERROR)
					{
						ch->buffers[i].Status = QUEUED;
					}
				}

				// Clear error state, and check for successful Play call
				alGetError();
				alSourcePlay(s_channels[source].alSource);
				if (alGetError() == AL_NO_ERROR)
					s_channels[source].bPlaying = true;

				ch->bStreaming = true;

				if (ch->entchannel == CHAN_VOICE || ch->entchannel == CHAN_VOICE_ATTEN || ch->entchannel ==
					CHAN_VOICE_GLOBAL)
				{
					if (ch->thesfx->lipSyncData)
					{
						// Record start time for Lip-syncing
						s_channels[source].iStartTime = timeGetTime();

						// Prepare lipsync value(s)
						s_entityWavVol[ch->entnum] = ch->thesfx->lipSyncData[0];
					}
					else
					{
#ifdef _DEBUG
#ifdef SP_GAME
#ifdef _MSC_VER
						char szString[256];
						sprintf(szString, "Missing lip-sync info. for %s\n", ch->thesfx->sSoundName);
						OutputDebugString(szString);
#endif
#else
						Com_OPrintf("Missing lip-sync info. for %s\n", ch->thesfx->sSoundName);
#endif
#endif
					}
				}

				return;
			}
			// Attach buffer to source
			alSourcei(s_channels[source].alSource, AL_BUFFER, ch->thesfx->Buffer);

			ch->bStreaming = false;

			// Clear error state, and check for successful Play call
			alGetError();
			alSourcePlay(s_channels[source].alSource);
			if (alGetError() == AL_NO_ERROR)
				s_channels[source].bPlaying = true;

			if (ch->entchannel == CHAN_VOICE || ch->entchannel == CHAN_VOICE_ATTEN || ch->entchannel ==
				CHAN_VOICE_GLOBAL)
			{
				if (ch->thesfx->lipSyncData)
				{
					// Record start time for Lip-syncing
					s_channels[source].iStartTime = timeGetTime();

					// Prepare lipsync value(s)
					s_entityWavVol[ch->entnum] = ch->thesfx->lipSyncData[0];
				}
				else
				{
#ifdef _DEBUG
#ifdef SP_GAME
					char szString[256];
					sprintf(szString, "Missing lip-sync info. for %s\n", ch->thesfx->sSoundName);
					OutputDebugString(szString);
#else
					Com_OPrintf("Missing lip-sync info. for %s\n", ch->thesfx->sSoundName);
#endif
#endif
				}
			}
		}

		S_SetLipSyncs();

		UpdateLoopingSounds();

		AL_UpdateRawSamples();
	}
	else
	{
#endif
		// Updates s_soundtime
		S_GetSoundtime();

#ifdef SP_GAME
		const int s_oldpaintedtime = s_paintedtime;
#else
		const unsigned s_oldpaintedtime = s_paintedtime;
#endif

		// clear any sound effects that end before the current time,
		// and start any new sounds
		S_ScanChannelStarts();

		// mix ahead of current position
		unsigned endtime = static_cast<int>(s_soundtime + s_mixahead->value * dma.speed);

		// mix to an even submission block size
#ifdef SP_GAME
		endtime = endtime + dma.submission_chunk - 1
			& ~(dma.submission_chunk - 1);
#else
		endtime = (endtime + dma.submission_chunk - 1)
			& ~(dma.submission_chunk - 1);
#endif

		// never mix more than the complete buffer
		const int samps = dma.samples >> (dma.channels - 1);
		if (endtime - s_soundtime > static_cast<unsigned>(samps))
			endtime = s_soundtime + samps;

		SNDDMA_BeginPainting();

#ifdef SP_GAME
		// what was played since the last frame, before it is painted over
		S_CaptureVideoAudio();
#endif

		S_PaintChannels(endtime);
		// (a video being recorded reads the ring after the device has played it: keep it then - sdl_sound.cpp)
		extern void SNDDMA_KeepPlayed(qboolean keep);
		SNDDMA_KeepPlayed(CL_VideoRecording() ? qtrue : qfalse);

		SNDDMA_Submit();

		S_DoLipSynchs(s_oldpaintedtime);
#ifdef USE_OPENAL
	}
#endif
}

#ifdef USE_OPENAL
void UpdateSingleShotSounds()
{
	int j;
	ALint state;
	ALint processed;

	// Firstly, check if any single-shot sounds have completed, or if they need more data (for streaming Sources),
	// and/or if any of the currently playing (non-Ambient) looping sounds need to be stopped
	channel_t* ch = s_channels + 1;
	for (int i = 1; i < s_numChannels; i++, ch++)
	{
		ch->bProcessed = false;
		if (s_channels[i].bPlaying && !ch->bLooping)
		{
			// Single-shot
			if (s_channels[i].bStreaming == false)
			{
				alGetSourcei(s_channels[i].alSource, AL_SOURCE_STATE, &state);
				if (state == AL_STOPPED)
				{
					s_channels[i].thesfx = nullptr;
					s_channels[i].bPlaying = false;
				}
			}
			else
			{
				// Process streaming sample

				// Procedure :-
				// if more data to play
				//		if any UNQUEUED Buffers
				//			fill them with data
				//		(else ?)
				//			get number of buffers processed
				//			fill them with data
				//		restart playback if it has stopped (buffer underrun)
				// else
				//		free channel

				if (ch->thesfx->pMP3StreamHeader)
				{
					if (ch->MP3StreamHeader.iSourceBytesRemaining == 0)
					{
						// Finished decoding data - if the source has finished playing then we're done
						alGetSourcei(ch->alSource, AL_SOURCE_STATE, &state);
						if (state == AL_STOPPED)
						{
							// Attach NULL buffer to Source to remove any buffers left in the queue
							alSourcei(ch->alSource, AL_BUFFER, NULL);
							ch->thesfx = nullptr;
							ch->bPlaying = false;
						}
						// Move on to next channel ...
						continue;
					}

					// Check to see if any Buffers have been processed
					alGetSourcei(ch->alSource, AL_BUFFERS_PROCESSED, &processed);

					ALuint buffer;
					while (processed)
					{
						alSourceUnqueueBuffers(ch->alSource, 1, &buffer);
						for (j = 0; j < NUM_STREAMING_BUFFERS; j++)
						{
							if (ch->buffers[j].BufferID == buffer)
							{
								ch->buffers[j].Status = UNQUEUED;
								break;
							}
						}
						processed--;
					}

					for (j = 0; j < NUM_STREAMING_BUFFERS; j++)
					{
						if (ch->buffers[j].Status == UNQUEUED && ch->MP3StreamHeader.iSourceBytesRemaining > 0)
						{
							int nTotalBytesDecoded = 0;

							for (int k = 0; k < STREAMING_BUFFER_SIZE / 1152; k++)
							{
								const int nBytesDecoded = C_MP3Stream_Decode(&ch->MP3StreamHeader, 0); // added ,0

								if (nBytesDecoded > 0)
								{
									memcpy(ch->buffers[j].Data + nTotalBytesDecoded, ch->MP3StreamHeader.bDecodeBuffer,
										nBytesDecoded);

									if (ch->entchannel == CHAN_VOICE || ch->entchannel == CHAN_VOICE_ATTEN || ch->
										entchannel == CHAN_VOICE_GLOBAL)
									{
										if (ch->thesfx->lipSyncData)
										{
											ch->thesfx->lipSyncData[j * 4 + k] = S_MP3PreProcessLipSync(
												ch, (short*)ch->buffers[j].Data);
										}
										else
										{
#ifdef _DEBUG
#ifdef SP_GAME
											char szString[256];
											sprintf(szString, "Missing lip-sync info. for %s\n",
												ch->thesfx->sSoundName);
											OutputDebugString(szString);
#else
											Com_OPrintf("Missing lip-sync info. for %s\n", ch->thesfx->sSoundName);
#endif
#endif
										}
									}
									nTotalBytesDecoded += nBytesDecoded;
								}
								else
								{
									// Make sure that iSourceBytesRemaining is 0
									if (ch->MP3StreamHeader.iSourceBytesRemaining != 0)
									{
										ch->MP3StreamHeader.iSourceBytesRemaining = 0;
										break;
									}
								}
							}

							if (nTotalBytesDecoded != STREAMING_BUFFER_SIZE)
							{
								memset(ch->buffers[j].Data + nTotalBytesDecoded, 0,
									STREAMING_BUFFER_SIZE - nTotalBytesDecoded);

								// Move data to buffer
								alBufferData(ch->buffers[j].BufferID, AL_FORMAT_MONO16, ch->buffers[j].Data,
									STREAMING_BUFFER_SIZE, 22050);

								// Queue Buffer on Source
								alSourceQueueBuffers(ch->alSource, 1, &ch->buffers[j].BufferID);

								// Update status of Buffer
								ch->buffers[j].Status = QUEUED;

								break;
							}
							// Move data to buffer
							alBufferData(ch->buffers[j].BufferID, AL_FORMAT_MONO16, ch->buffers[j].Data,
								STREAMING_BUFFER_SIZE, 22050);

							// Queue Buffer on Source
							alSourceQueueBuffers(ch->alSource, 1, &ch->buffers[j].BufferID);

							// Update status of Buffer
							ch->buffers[j].Status = QUEUED;
						}
					}

					// Get state of Buffer
					alGetSourcei(ch->alSource, AL_SOURCE_STATE, &state);
					if (state != AL_PLAYING)
					{
						alSourcePlay(ch->alSource);
#ifdef _DEBUG
#ifdef SP_GAME
						char sz_string[256];
						sprintf(sz_string,
							"[%d] Restarting playback of single-shot streaming MP3 sample - still have %d bytes to decode\n",
							i, ch->MP3StreamHeader.iSourceBytesRemaining);
						OutputDebugString(sz_string);
#else
						Com_OPrintf(
							"[%d] Restarting playback of single-shot streaming MP3 sample - still have %d bytes to decode\n",
							i, ch->MP3StreamHeader.iSourceBytesRemaining);
#endif
#endif
					}
				}
			}
		}
	}
}

void UpdateLoopingSounds()
{
	int i, j;
	ALuint source;
	loopSound_t* loop;
	float pos[3]{};

	// First check to see if any of the looping sounds are already playing at the correct positions
	channel_t* ch = s_channels + 1;
	for (i = 1; i < s_numChannels; i++, ch++)
	{
		if (ch->bLooping && s_channels[i].bPlaying)
		{
			for (j = 0; j < numLoopSounds; j++)
			{
				loop = &loopSounds[j];

				// If this channel is playing the right sound effect at the right position then mark this channel and looping sound
				// as processed
				if (loop->bProcessed == false && ch->thesfx == loop->sfx)
				{
					if (loop->origin[0] == listener_pos[0] && loop->origin[1] == -listener_pos[2]
						&& loop->origin[2] == listener_pos[1])
					{
						// Assume that this sound is head relative
						if (!loop->bRelative)
						{
							// Set position to 0,0,0 and turn on Head Relative Mode
							float values[3]{};
							values[0] = 0.f;
							values[1] = 0.f;
							values[2] = 0.f;

							alSourcefv(s_channels[i].alSource, AL_POSITION, values);
							alSourcei(s_channels[i].alSource, AL_SOURCE_RELATIVE, AL_TRUE);
#ifdef SP_GAME
							loop->bRelative = qtrue;
#else
							loop->bRelative = true;
#endif
						}

						// Make sure Gain is set correctly
						if (ch->master_vol != loop->volume)
						{
							ch->master_vol = loop->volume;
							alSourcef(s_channels[i].alSource, AL_GAIN,
								static_cast<float>(ch->master_vol) * s_volume->value / 255.f);
						}

						ch->bProcessed = true;
#ifdef SP_GAME
						loop->bProcessed = qtrue;
#else
						loop->bProcessed = true;
#endif
					}
					else if (loop->bProcessed == false && ch->thesfx == loop->sfx && memcmp(
						ch->origin, loop->origin, sizeof ch->origin) == 0)
					{
						// Match !
						ch->bProcessed = true;
#ifdef SP_GAME
						loop->bProcessed = qtrue;
#else
						loop->bProcessed = true;
#endif

						// Make sure Gain is set correctly
						if (ch->master_vol != loop->volume)
						{
							ch->master_vol = loop->volume;
							alSourcef(s_channels[i].alSource, AL_GAIN,
								static_cast<float>(ch->master_vol) * s_volume->value / 255.f);
						}

						break;
					}
				}
			}
		}
	}

	// Next check if the correct looping sound is playing, but at the wrong position
	ch = s_channels + 1;
	for (i = 1; i < s_numChannels; i++, ch++)
	{
		if (ch->bLooping && ch->bProcessed == false && s_channels[i].bPlaying)
		{
			for (j = 0; j < numLoopSounds; j++)
			{
				loop = &loopSounds[j];

				if (loop->bProcessed == false && ch->thesfx == loop->sfx)
				{
					// Same sound - wrong position
					ch->origin[0] = loop->origin[0];
					ch->origin[1] = loop->origin[1];
					ch->origin[2] = loop->origin[2];

					pos[0] = loop->origin[0];
					pos[1] = loop->origin[2];
					pos[2] = -loop->origin[1];
					alSourcefv(s_channels[i].alSource, AL_POSITION, pos);

					ch->master_vol = loop->volume;
					alSourcef(s_channels[i].alSource, AL_GAIN,
						static_cast<float>(ch->master_vol) * s_volume->value / 255.f);

					if (s_bEALFileLoaded)
						UpdateEAXBuffer(ch);

					ch->bProcessed = true;
#ifdef SP_GAME
					loop->bProcessed = qtrue;
#else
					loop->bProcessed = true;
#endif
					break;
				}
			}
		}
	}

	// If any non-procesed looping sounds are still playing on a channel, they can be removed as they are no longer
	// required
	ch = s_channels + 1;
	for (i = 1; i < s_numChannels; i++, ch++)
	{
		if (s_channels[i].bPlaying && ch->bLooping && !ch->bProcessed)
		{
			// Sound no longer needed
			alSourceStop(s_channels[i].alSource);
			ch->thesfx = nullptr;
			ch->bPlaying = false;
		}
	}

#ifdef _DEBUG
	alGetError();
#endif
	// Finally if there are any non-processed sounds left, we need to try and play them
	for (j = 0; j < numLoopSounds; j++)
	{
		loop = &loopSounds[j];

#ifdef SP_GAME
		if (!loop->bProcessed)
		{
#else
		if (loop->bProcessed == false)
		{
#endif
			ch = S_PickChannel(0, 0);

			ch->master_vol = loop->volume;
			ch->entnum = loop->entnum;
#ifdef SP_GAME
			ch->entchannel = loop->entchan;
			ch->thesfx = loop->sfx;
#else
			ch->entchannel = CHAN_AMBIENT; // Make sure this gets set to something
			ch->thesfx = loop->sfx;
			ch->uiSound = qfalse;
#endif
			ch->bLooping = true;

			// Check if the Source is positioned at exactly the same location as the listener
			if (loop->origin[0] == listener_pos[0] && loop->origin[1] == -listener_pos[2]
				&& loop->origin[2] == listener_pos[1])
			{
				// Assume that this sound is head relative
#ifdef SP_GAME
				loop->bRelative = qtrue;
#else
				loop->bRelative = true;
#endif
				ch->origin[0] = 0.f;
				ch->origin[1] = 0.f;
				ch->origin[2] = 0.f;
			}
			else
			{
				ch->origin[0] = loop->origin[0];
				ch->origin[1] = loop->origin[1];
				ch->origin[2] = loop->origin[2];
#ifdef SP_GAME
				loop->bRelative = qfalse;
			}

			ch->fixed_origin = loop->bRelative;
#else
				loop->bRelative = false;
			}

			ch->fixed_origin = static_cast<qboolean>(loop->bRelative);
#endif
			pos[0] = ch->origin[0];
			pos[1] = ch->origin[2];
			pos[2] = -ch->origin[1];

			source = ch - s_channels;
			alSourcei(s_channels[source].alSource, AL_BUFFER, ch->thesfx->Buffer);
			alSourcefv(s_channels[source].alSource, AL_POSITION, pos);
			alSourcei(s_channels[source].alSource, AL_LOOPING, AL_TRUE);
#ifndef SP_GAME
			alSourcef(s_channels[source].alSource, AL_REFERENCE_DISTANCE, DEFAULT_REF_DISTANCE);
#endif
			alSourcef(s_channels[source].alSource, AL_GAIN,
				static_cast<float>(ch->master_vol) * s_volume->value / 255.0f);
			alSourcei(s_channels[source].alSource, AL_SOURCE_RELATIVE, ch->fixed_origin ? AL_TRUE : AL_FALSE);
#ifdef SP_GAME
			if (ch->entchannel == CHAN_LESS_ATTEN)
			{
				// Reduced fall-off
				alSourcef(s_channels[source].alSource, AL_REFERENCE_DISTANCE, DEFAULT_VOICE_REF_DISTANCE);
			}
			else
			{
				alSourcef(s_channels[source].alSource, AL_REFERENCE_DISTANCE, DEFAULT_REF_DISTANCE);
			}
#endif
			if (s_bEALFileLoaded)
				UpdateEAXBuffer(ch);

			alGetError();
			alSourcePlay(s_channels[source].alSource);
			if (alGetError() == AL_NO_ERROR)
				s_channels[source].bPlaying = true;
		}
	}
}

void AL_UpdateRawSamples()
{
	ALuint buffer;
	ALint size;
	ALint processed;
	ALint state;

#ifdef _DEBUG
	// Clear Open AL Error
	alGetError();
#endif

	S_UpdateBackgroundTrack();

	// Find out how many buffers have been processed (played) by the Source
	alGetSourcei(s_channels[0].alSource, AL_BUFFERS_PROCESSED, &processed);

	while (processed)
	{
		// Unqueue each buffer, determine the length of the buffer, and then delete it
		alSourceUnqueueBuffers(s_channels[0].alSource, 1, &buffer);
		alGetBufferi(buffer, AL_SIZE, &size);
		alDeleteBuffers(1, &buffer);

		// Update sg.soundtime (+= number of samples played (number of bytes / 4))
#ifdef SP_GAME
		s_soundtime += size >> 2;
#else
		s_soundtime += (size >> 2);
#endif

		processed--;
	}

	// Add new data to a new Buffer and queue it on the Source
	if (s_rawend > s_paintedtime)
	{
		int j;
		int i;
		size = (s_rawend - s_paintedtime) << 2;
		if (size > (MAX_RAW_SAMPLES << 2))
		{
#ifdef SP_GAME
			OutputDebugString("UpdateRawSamples :- Raw Sample buffer has overflowed !!!\n");
#else
			Com_OPrintf("UpdateRawSamples :- Raw Sample buffer has overflowed !!!\n");
#endif
			size = MAX_RAW_SAMPLES << 2;
			s_paintedtime = s_rawend - MAX_RAW_SAMPLES;
		}

		// Copy samples from RawSamples to audio buffer (sg.rawdata)
		for (i = s_paintedtime, j = 0; i < s_rawend; i++, j += 2)
		{
#ifdef SP_GAME
			const int src = i & MAX_RAW_SAMPLES - 1;
#else
			const int src = i & (MAX_RAW_SAMPLES - 1);
#endif
			s_rawdata[j] = static_cast<short>(s_rawsamples[src].left >> 8);
			s_rawdata[j + 1] = static_cast<short>(s_rawsamples[src].right >> 8);
		}

		// Need to generate more than 1 buffer for music playback
		// iterations = 0;
		// largestBufferSize = (MAX_RAW_SAMPLES / 4) * 4
		// while (size)
		//	generate a buffer
		//	if size > largestBufferSize
		//		copy sg.rawdata + ((iterations * largestBufferSize)>>1) to buffer
		//		size -= largestBufferSize
		//	else
		//		copy remainder
		//		size = 0
		//	queue the buffer
		//  iterations++;

		int iterations = 0;
		constexpr int largest_buffer_size = MAX_RAW_SAMPLES; // in bytes (== quarter of Raw Samples data)
		while (size)
		{
			alGenBuffers(1, &buffer);

			if (size > largest_buffer_size)
			{
				alBufferData(buffer, AL_FORMAT_STEREO16, s_rawdata + (iterations * largest_buffer_size >> 1),
					largest_buffer_size, 22050);
				size -= largest_buffer_size;
			}
			else
			{
				alBufferData(buffer, AL_FORMAT_STEREO16, s_rawdata + (iterations * largest_buffer_size >> 1), size,
					22050);
				size = 0;
			}

			alSourceQueueBuffers(s_channels[0].alSource, 1, &buffer);
			iterations++;
		}

		// Update paintedtime
		s_paintedtime = s_rawend;

		// Check that the Source is actually playing
		alGetSourcei(s_channels[0].alSource, AL_SOURCE_STATE, &state);
		if (state != AL_PLAYING)
		{
			// Stopped playing ... due to buffer underrun
			// Unqueue any buffers still on the Source (they will be PROCESSED), and restart playback
			alGetSourcei(s_channels[0].alSource, AL_BUFFERS_PROCESSED, &processed);
			while (processed)
			{
				alSourceUnqueueBuffers(s_channels[0].alSource, 1, &buffer);
				processed--;
				alGetBufferi(buffer, AL_SIZE, &size);
				alDeleteBuffers(1, &buffer);

				// Update sg.soundtime (+= number of samples played (number of bytes / 4))
#ifdef SP_GAME
				s_soundtime += size >> 2;
			}

#ifdef _DEBUG
			OutputDebugString("Restarting / Starting playback of Raw Samples\n");
#endif
#else
				s_soundtime += (size >> 2);
			}

#ifdef _DEBUG
			Com_OPrintf("Restarting / Starting playback of Raw Samples\n");
#endif
#endif
			alSourcePlay(s_channels[0].alSource);
		}
	}

#ifdef _DEBUG
#ifdef SP_GAME
	if (alGetError() != AL_NO_ERROR)
		OutputDebugString("OAL Error : UpdateRawSamples\n");
#else
	if (alGetError() != AL_NO_ERROR)
		Com_OPrintf("OAL Error : UpdateRawSamples\n");
#endif
#endif
}
#endif

int S_MP3PreProcessLipSync(const channel_t* ch, const short* data)
{
	int sample = 0;
	int sampleTotal = 0;

	for (int i = 0; i < 576; i += 100)
	{
		sample = LittleShort data[i];
		sample = sample >> 8;
		sampleTotal += sample * sample;
	}

	sampleTotal /= 6;

	if (sampleTotal < ch->thesfx->fVolRange * s_lip_threshold_1->value)
		sample = -1;
	else if (sampleTotal < ch->thesfx->fVolRange * s_lip_threshold_2->value)
		sample = 1;
	else if (sampleTotal < ch->thesfx->fVolRange * s_lip_threshold_3->value)
		sample = 2;
	else if (sampleTotal < ch->thesfx->fVolRange * s_lip_threshold_4->value)
		sample = 3;
	else
		sample = 4;

	return sample;
}

void S_SetLipSyncs()
{
	unsigned int samples = 0;
	int currentTime = 0, timePlayed = 0;
	channel_t* ch = nullptr;

#ifdef _WIN32
	currentTime = timeGetTime();
#else
	// FIXME: alternative to timeGetTime ?
	currentTime = 0;
#endif

	memset(s_entityWavVol, 0, sizeof s_entityWavVol);

	ch = s_channels + 1;
	for (int i = 1; i < s_numChannels; i++, ch++)
	{
		if (!ch->thesfx || !ch->bPlaying)
			continue;

		if (ch->entchannel == CHAN_VOICE || ch->entchannel == CHAN_VOICE_ATTEN || ch->entchannel == CHAN_VOICE_GLOBAL)
		{
			// Calculate how much time has passed since the sample was started
			timePlayed = currentTime - ch->iStartTime;

			if (ch->thesfx->eSoundCompressionMethod == ct_16)
			{
				// There is a new computed lip-sync value every 1000 samples - so find out how many samples
				// have been played and lookup the value in the lip-sync table
				samples = timePlayed * 22050 / 1000;

				if (ch->thesfx->lipSyncData == nullptr)
				{
#ifdef SP_GAME
#ifdef _DEBUG
#ifdef _MSC_VER
					char szString[256];
					sprintf(szString, "Missing lip-sync info. for %s\n", ch->thesfx->sSoundName);
					OutputDebugString(szString);
#endif
#endif
				}

				if (ch->thesfx->lipSyncData && samples < static_cast<unsigned>(ch->thesfx->iSoundLengthInSamples))
				{
#else
#ifdef _DEBUG
					Com_OPrintf("Missing lip-sync info. for %s\n", ch->thesfx->sSoundName);
#endif
				}

				if (ch->thesfx->lipSyncData && static_cast<int>(samples) < ch->thesfx->iSoundLengthInSamples)
				{
#endif
					s_entityWavVol[ch->entnum] = ch->thesfx->lipSyncData[samples / 1000];

					//					Com_Printf("%s,  total samples = %d, current sample = %d, lip type = %d \n", ch->thesfx->sSoundName, ch->thesfx->iSoundLengthInSamples, samples, s_entityWavVol[ ch->entnum ] );
					if (s_show->integer == 3)
					{
						Com_Printf("(%i)%i %s vol = %i\n", ch->entnum, i, ch->thesfx->sSoundName,
							s_entityWavVol[ch->entnum]);
					}
				}
			}
			else
			{
				// MP3

				// There is a new computed lip-sync value every 576 samples - so find out how many samples
				// have been played and lookup the value in the lip-sync table
				samples = timePlayed * 22050 / 1000;

				if (ch->thesfx->lipSyncData == nullptr)
				{
#ifdef _DEBUG
#ifdef SP_GAME
#ifdef _MSC_VER
					char szString[256];
					sprintf(szString, "Missing lip-sync info. for %s\n", ch->thesfx->sSoundName);
					OutputDebugString(szString);
#endif
#else
					Com_OPrintf("Missing lip-sync info. for %s\n", ch->thesfx->sSoundName);
#endif
#endif
				}

				if (ch->thesfx->lipSyncData && samples < static_cast<unsigned>(ch->thesfx->iSoundLengthInSamples))
				{
					s_entityWavVol[ch->entnum] = ch->thesfx->lipSyncData[samples / 576 % 16];

					if (s_show->integer == 3)
					{
						Com_Printf("(%i)%i %s vol = %i\n", ch->entnum, i, ch->thesfx->sSoundName,
							s_entityWavVol[ch->entnum]);
					}
				}
			}
		}
	}
}

/*
===============================================================================

console functions

===============================================================================
*/

#ifdef SP_GAME
static void S_Play_f()
{
#else
static void S_Play_f(void)
{
#endif
	int i = 1;
	while (i < Cmd_Argc())
	{
		char name[256];
		if (!strrchr(Cmd_Argv(i), '.'))
		{
			Com_sprintf(name, sizeof name, "%s.wav", Cmd_Argv(1));
		}
		else
		{
			Q_strncpyz(name, Cmd_Argv(i), sizeof name);
		}
		const sfxHandle_t h = S_RegisterSound(name);
		if (h)
		{
			S_StartLocalSound(h, CHAN_LOCAL_SOUND);
		}
		i++;
	}
}

#ifdef SP_GAME
static void S_Music_f()
{
#else
static void S_Music_f(void)
{
#endif
	const int c = Cmd_Argc();

	if (c == 2)
	{
		S_StartBackgroundTrack(Cmd_Argv(1), Cmd_Argv(1), qfalse);
	}
	else if (c == 3)
	{
		S_StartBackgroundTrack(Cmd_Argv(1), Cmd_Argv(2), qfalse);
	}
	else
	{
		Com_Printf("music <musicfile> [loopfile]\n");
	}
}

#ifdef SP_GAME
static void S_StopMusic_f()
{
	S_StopBackgroundTrack();
}

// a debug function, but no harm to leave in...
//
static void S_SetDynamicMusic_f()
{
#else
static void S_StopMusic_f(void)
{
	S_StopBackgroundTrack();
}

// a debug function, but no harm to leave in...
//
static void S_SetDynamicMusic_f(void)
{
#endif
	const int c = Cmd_Argc();

	if (c == 2)
	{
		if (bMusic_IsDynamic)
		{
			// don't need to check existance of 'explore' or 'action' music, since music wouldn't
			//	be counted as dynamic if either were missing, but other types are optional...
			//
			if (!Q_stricmp(Cmd_Argv(1), "explore"))
			{
				S_SetDynamicMusicState(eBGRNDTRACK_EXPLORE);
				return;
			}
			if (!Q_stricmp(Cmd_Argv(1), "action"))
			{
				S_SetDynamicMusicState(eBGRNDTRACK_ACTION);
				return;
			}
			if (!Q_stricmp(Cmd_Argv(1), "silence"))
			{
				S_SetDynamicMusicState(eBGRNDTRACK_SILENCE);
				return;
			}
			if (!Q_stricmp(Cmd_Argv(1), "boss"))
			{
				if (tMusic_Info[eBGRNDTRACK_BOSS].bExists)
				{
					S_SetDynamicMusicState(eBGRNDTRACK_BOSS);
				}
				else
				{
					Com_Printf("No 'boss' music defined in current dynamic set\n");
				}
				return;
			}
			if (!Q_stricmp(Cmd_Argv(1), "death"))
			{
				if (tMusic_Info[eBGRNDTRACK_DEATH].bExists)
				{
					S_SetDynamicMusicState(eBGRNDTRACK_DEATH);
				}
				else
				{
					Com_Printf("No 'death' music defined in current dynamic set\n");
				}
				return;
			}
		}
		else
		{
			DynamicMusicInfoPrint(); // print "inactive" string
			return;
		}
	}

	// show usage...
	//
	Com_Printf("Usage: s_dynamic <explore/action/silence/boss/death>\n");
	DynamicMusicInfoPrint();
}

// this table needs to be in-sync with the typedef'd enum "SoundCompressionMethod_t"...	-ste
//
static const char* sSoundCompressionMethodStrings[ct_NUMBEROF] =
{
	"16b", // ct_16
	"mp3" // ct_MP3
};

#ifdef SP_GAME
void S_SoundList_f()
{
#else
void S_SoundList_f(void)
{
#endif
	int i = 0;
	sfx_t* sfx = nullptr;
	int iVariantCap = -1; // for %d-inquiry stuff
	int iTotalBytes = 0;

	qboolean bWavOnly = qfalse;
	qboolean bShouldBeMP3 = qfalse;

	if (Cmd_Argc() == 2)
	{
#ifdef SP_GAME
		if (!Q_stricmp(Cmd_Argv(1), "shouldbeMP3"))
		{
			bShouldBeMP3 = qtrue;
		}
		else if (!Q_stricmp(Cmd_Argv(1), "wavonly"))
		{
			bWavOnly = qtrue;
		}
		else
		{
			if (!Q_stricmp(Cmd_Argv(1), "1"))
			{
				iVariantCap = 1;
			}
			else if (!Q_stricmp(Cmd_Argv(1), "2"))
			{
				iVariantCap = 2;
			}
			else if (!Q_stricmp(Cmd_Argv(1), "3"))
			{
#else
		const char* arg = Cmd_Argv(1);
		if (!Q_stricmp(arg, "shouldbeMP3"))
		{
			bShouldBeMP3 = qtrue;
		}
		else if (!Q_stricmp(arg, "wavonly"))
		{
			bWavOnly = qtrue;
		}
		else
		{
			if (!Q_stricmp(arg, "1"))
			{
				iVariantCap = 1;
			}
			else if (!Q_stricmp(arg, "2"))
			{
				iVariantCap = 2;
			}
			else if (!Q_stricmp(arg, "3"))
			{
#endif
				iVariantCap = 3;
			}
		}
	}
	else
	{
		Com_Printf(
			"( additional (mutually exclusive) options available:\n'wavonly', 'ShouldBeMP3', '1'/'2'/'3' for %%d-variant capping )\n");
	}

	int total = 0;

	Com_Printf("\n");
	Com_Printf("                    InMemory?\n");
	Com_Printf("                    |\n");
	Com_Printf("                    |  LevelLastUsedOn\n");
	Com_Printf("                    |  |\n");
	Com_Printf("                    |  |\n");
	Com_Printf(" Slot   Smpls Type  |  |   Name\n");
	//	Com_Printf(" Slot   Smpls Type  InMem?   Name\n");

	for (sfx = s_knownSfx, i = 0; i < s_numSfx; i++, sfx++)
	{
		extern cvar_t* cv_MP3overhead;
		const auto bMP3DumpOverride = static_cast<qboolean>(bShouldBeMP3 &&
			cv_MP3overhead &&
			!sfx->bDefaultSound &&
			!sfx->pMP3StreamHeader &&
			sfx->pSoundData &&
			Z_Size(sfx->pSoundData) > cv_MP3overhead->integer);

		if (bMP3DumpOverride || !bShouldBeMP3 && (!bWavOnly || sfx->eSoundCompressionMethod == ct_16))
		{
			qboolean bDumpThisOne = qtrue;
			if (iVariantCap >= 1 && iVariantCap <= 3)
			{
				const int iStrLen = strlen(sfx->sSoundName);
				if (iStrLen > 2) // crash-safety, jic.
				{
					const char c = sfx->sSoundName[iStrLen - 1];
					const char c2 = sfx->sSoundName[iStrLen - 2];
					if (!isdigit(c2) // quick-avoid of stuff like "pain75"
						&& isdigit(c) && atoi(va("%c", c)) > iVariantCap)
					{
						// need to see if this %d-variant should be omitted, in other words if there's a %1 version then skip this...
						//
						char sFindName[MAX_QPATH];
						Q_strncpyz(sFindName, sfx->sSoundName, sizeof sFindName);
						sFindName[iStrLen - 1] = '1';
						int i2 = 0;
						sfx_t* sfx2 = nullptr;
						for (sfx2 = s_knownSfx, i2 = 0; i2 < s_numSfx; i2++, sfx2++)
						{
							if (!Q_stricmp(sFindName, sfx2->sSoundName))
							{
								bDumpThisOne = qfalse;
								// found a %1-variant of this, so use variant capping and ignore this sfx_t
								break;
							}
						}
					}
				}
			}

			const int size = sfx->iSoundLengthInSamples;
			if (sfx->bDefaultSound)
			{
				Com_Printf("%5d Missing file: \"%s\"\n", i, sfx->sSoundName);
			}
			else
			{
				if (bDumpThisOne)
				{
					iTotalBytes += sfx->bInMemory && sfx->pSoundData ? Z_Size(sfx->pSoundData) : 0;
					iTotalBytes += sfx->bInMemory && sfx->pMP3StreamHeader ? sizeof * sfx->pMP3StreamHeader : 0;
					total += sfx->bInMemory ? size : 0;
				}
				Com_Printf("%5d %7i [%s] %s %2d %s", i, size,
					sSoundCompressionMethodStrings[sfx->eSoundCompressionMethod], sfx->bInMemory ? "y" : "n",
					sfx->iLastLevelUsedOn, sfx->sSoundName);

				if (!bDumpThisOne)
				{
					Com_Printf("   ( Skipping, variant capped )");
					//OutputDebugString(va("Variant capped: %s\n",sfx->sSoundName));
				}
				Com_Printf("\n");
			}
		}
	}
	Com_Printf(" Slot   Smpls Type  In? Lev  Name\n");

	Com_Printf("Total resident samples: %i %s ( not mem usage, see 'meminfo' ).\n", total,
		bWavOnly ? "(WAV only)" : "");
	Com_Printf("%d out of %d sfx_t slots used\n", s_numSfx, MAX_SFX);
	Com_Printf("%.2fMB bytes used when counting sfx_t->pSoundData + MP3 headers (if any)\n",
		static_cast<float>(iTotalBytes) / 1024.0f / 1024.0f);
	S_DisplayFreeMemory();
}

/*
===============================================================================

background music functions

===============================================================================
*/

static int FGetLittleLong(const fileHandle_t f)
{
	int v = 0;

	FS_Read(&v, sizeof v, f);

	return LittleLong v;
}

static int FGetLittleShort(const fileHandle_t f)
{
	short v = 0;

	FS_Read(&v, sizeof v, f);

	return LittleShort v;
}

// returns the length of the data in the chunk, or 0 if not found
static int S_FindWavChunk(const fileHandle_t f, const char* chunk)
{
	char name[5]{};

	name[4] = 0;
	const int r = FS_Read(name, 4, f);
	if (r != 4)
	{
		return 0;
	}
	int len = FGetLittleLong(f);
	if (len < 0 || len > 0xfffffff)
	{
		len = 0;
		return 0;
	}
	len = len + 1 & ~1; // pad to word boundary
	//	s_nextWavChunk += len + 8;

	if (strcmp(name, chunk) != 0)
	{
		return 0;
	}
	return len;
}

// fixme: need to move this into qcommon sometime?, but too much stuff altered by other people and I won't be able
//	to compile again for ages if I check that out...
//
// DO NOT replace this with a call to FS_FileExists, that's for checking about writing out, and doesn't work for this.
//
qboolean S_FileExists(const char* psFilename)
{
	fileHandle_t fhTemp = 0;

	FS_FOpenFileRead(psFilename, &fhTemp, qtrue); // qtrue so I can fclose the handle without closing a PAK
	if (!fhTemp)
		return qfalse;

	FS_FCloseFile(fhTemp);
	return qtrue;
}

// some stuff for streaming MP3 files from disk (not pleasant, but nothing about MP3 is, other than compression ratios...)
//
static void MP3MusicStream_Reset(MusicInfo_t* pMusicInfo)
{
	pMusicInfo->iMP3MusicStream_DiskReadPos = 0;
	pMusicInfo->iMP3MusicStream_DiskWindowPos = 0;
}

//
// return is where the decoder should read from...
//
static byte* MP3MusicStream_ReadFromDisk(MusicInfo_t* pMusicInfo, const int iReadOffset, const int iReadBytesNeeded)
{
	if (iReadOffset < pMusicInfo->iMP3MusicStream_DiskWindowPos)
	{
		assert(0); // should never happen
		return pMusicInfo->byMP3MusicStream_DiskBuffer; // ...but return something safe anyway
	}

	while (iReadOffset + iReadBytesNeeded > pMusicInfo->iMP3MusicStream_DiskReadPos)
	{
		const int iBytesRead = FS_Read(
			pMusicInfo->byMP3MusicStream_DiskBuffer + (pMusicInfo->iMP3MusicStream_DiskReadPos - pMusicInfo->
				iMP3MusicStream_DiskWindowPos), iMP3MusicStream_DiskBytesToRead, pMusicInfo->s_backgroundFile);

		pMusicInfo->iMP3MusicStream_DiskReadPos += iBytesRead;

		if (iBytesRead != iMP3MusicStream_DiskBytesToRead) // quietly ignore any requests to read past file end
		{
			break; // we need to do this because the disk read code can't know how much source data we need to
			//	read for a given number of requested output bytes, so we'll always be asking for too many
		}
	}

	// if reached halfway point in buffer (approx 20k), backscroll it...
	//
	if (pMusicInfo->iMP3MusicStream_DiskReadPos - pMusicInfo->iMP3MusicStream_DiskWindowPos >
		iMP3MusicStream_DiskBufferSize / 2)
	{
		const int iMoveSrcOffset = iReadOffset - pMusicInfo->iMP3MusicStream_DiskWindowPos;
		const int iMoveCount = pMusicInfo->iMP3MusicStream_DiskReadPos - pMusicInfo->iMP3MusicStream_DiskWindowPos -
			iMoveSrcOffset;
		memmove(&pMusicInfo->byMP3MusicStream_DiskBuffer, &pMusicInfo->byMP3MusicStream_DiskBuffer[iMoveSrcOffset],
			iMoveCount);
		pMusicInfo->iMP3MusicStream_DiskWindowPos += iMoveSrcOffset;
	}

	return pMusicInfo->byMP3MusicStream_DiskBuffer + (iReadOffset - pMusicInfo->iMP3MusicStream_DiskWindowPos);
}

// does NOT set s_rawend!...
//
static void S_StopBackgroundTrack_Actual(MusicInfo_t* pMusicInfo)
{
	if (pMusicInfo->s_backgroundFile)
	{
		if (pMusicInfo->s_backgroundFile != -1)
		{
			FS_FCloseFile(pMusicInfo->s_backgroundFile);
		}
		pMusicInfo->s_backgroundFile = 0;
	}
}

static void FreeMusic(MusicInfo_t* pMusicInfo)
{
	if (pMusicInfo->pLoadedData)
	{
		Z_Free(pMusicInfo->pLoadedData);
		pMusicInfo->pLoadedData = nullptr; // these two MUST be kept as valid/invalid together
		pMusicInfo->sLoadedDataName[0] = '\0'; //
		pMusicInfo->iLoadedDataLen = 0;
	}
}

// called only by snd_shutdown (from snd_restart or app exit)
//
#ifdef SP_GAME
void S_UnCacheDynamicMusic()
{
#else
void S_UnCacheDynamicMusic(void)
{
#endif
	for (int i = eBGRNDTRACK_DATABEGIN; i != eBGRNDTRACK_DATAEND; i++)
	{
		FreeMusic(&tMusic_Info[i]);
	}
}

static qboolean S_StartBackgroundTrack_Actual(MusicInfo_t* pMusicInfo, const qboolean qbDynamic, const char* intro,
	const char* loop)
{
	int len = 0;
	char dump[16];
	char name[MAX_QPATH];

	if (loop != sMusic_BackgroundLoop) // restarting the loop passes this buffer itself: copying onto itself is undefined (ASan)
	{
		Q_strncpyz(sMusic_BackgroundLoop, loop, sizeof sMusic_BackgroundLoop);
	}

	Q_strncpyz(name, intro, sizeof name - 4); // this seems to be so that if the filename hasn't got an extension
	//	but doesn't have the room to append on either then you'll just
	//	get the "soft" fopen() error, rather than the ERR_DROP you'd get
	//	if COM_DefaultExtension didn't have room to add it on.
	COM_DefaultExtension(name, sizeof name, ".mp3");

	// close the background track, but DON'T reset s_rawend (or remaining music bits that haven't been output yet will be cut off)
	//
	S_StopBackgroundTrack_Actual(pMusicInfo);

	pMusicInfo->bIsMP3 = qfalse;

	if (!intro[0])
	{
		return qfalse;
	}

	// new bit, if file requested is not same any loaded one (if prev was in-mem), ditch it...
	//
	if (Q_stricmp(name, pMusicInfo->sLoadedDataName))
	{
		FreeMusic(pMusicInfo);
	}

	if (!Q_stricmpn(name + (strlen(name) - 4), ".mp3", 4))
	{
		if (pMusicInfo->pLoadedData)
		{
			pMusicInfo->s_backgroundFile = -1;
		}
		else
		{
			pMusicInfo->iLoadedDataLen = FS_FOpenFileRead(name, &pMusicInfo->s_backgroundFile, qtrue);
		}

		if (!pMusicInfo->s_backgroundFile)
		{
			Com_Printf(S_COLOR_RED"Couldn't open music file %s\n", name);
			return qfalse;
		}

		MP3MusicStream_Reset(pMusicInfo);

		byte* pbMP3DataSegment = nullptr;
		int iInitialMP3ReadSize = 8192; // fairly arbitrary, whatever size this is then the decoder is allowed to
		// scan up to halfway of it to find floating headers, so don't make it
		// too small. 8k works fine.
		qboolean bMusicSucceeded = qfalse;
		if (qbDynamic)
		{
			if (!pMusicInfo->pLoadedData)
			{
				pMusicInfo->pLoadedData = static_cast<byte*>(Z_Malloc(pMusicInfo->iLoadedDataLen, TAG_SND_DYNAMICMUSIC,
					qfalse));

				// (no S_ClearSoundBuffer before this read any more, 2026-12-16: it cut the sound mixed ahead - the music
				// changing to its action part went silent for a moment; the sound device no longer plays old sound in a
				// stall, sdl_sound.cpp SNDDMA_AudioCallback)
				FS_Read(pMusicInfo->pLoadedData, pMusicInfo->iLoadedDataLen, pMusicInfo->s_backgroundFile);
				Q_strncpyz(pMusicInfo->sLoadedDataName, name, sizeof pMusicInfo->sLoadedDataName);
			}

			// enable the rest of the code to work as before...
			//
			pbMP3DataSegment = pMusicInfo->pLoadedData;
			iInitialMP3ReadSize = pMusicInfo->iLoadedDataLen;
		}
		else
		{
			pbMP3DataSegment = MP3MusicStream_ReadFromDisk(pMusicInfo, 0, iInitialMP3ReadSize);
		}

		if (MP3_IsValid(name, pbMP3DataSegment, iInitialMP3ReadSize, qtrue /*bStereoDesired*/))
		{
			// init stream struct...
			//
			memset(&pMusicInfo->streamMP3_Bgrnd, 0, sizeof pMusicInfo->streamMP3_Bgrnd);
			char* psError = C_MP3Stream_DecodeInit(&pMusicInfo->streamMP3_Bgrnd, pbMP3DataSegment,
				pMusicInfo->iLoadedDataLen,
				dma.speed,
				16, // sfx->width * 8,
				qtrue // bStereoDesired
			);

			if (psError == nullptr)
			{
				// init sfx struct & setup the few fields I actually need...
				//
				memset(&pMusicInfo->sfxMP3_Bgrnd, 0, sizeof pMusicInfo->sfxMP3_Bgrnd);
				//			pMusicInfo->sfxMP3_Bgrnd.width					= 2;			// read by MP3_GetSamples()
				pMusicInfo->sfxMP3_Bgrnd.iSoundLengthInSamples = 0x7FFFFFFF;
				// max possible +ve int, since music finishes when decoder stops
				pMusicInfo->sfxMP3_Bgrnd.pMP3StreamHeader = &pMusicInfo->streamMP3_Bgrnd;
				Q_strncpyz(pMusicInfo->sfxMP3_Bgrnd.sSoundName, name, sizeof pMusicInfo->sfxMP3_Bgrnd.sSoundName);

				if (qbDynamic)
				{
					MP3Stream_InitPlayingTimeFields(&pMusicInfo->streamMP3_Bgrnd, name, pbMP3DataSegment,
						pMusicInfo->iLoadedDataLen, qtrue);
				}

				pMusicInfo->s_backgroundInfo.format = WAV_FORMAT_MP3;
				// not actually used this way, but just ensures we don't match one of the legit formats
				pMusicInfo->s_backgroundInfo.channels = 2; // always, for our MP3s when used for music (else 1 for FX)
				pMusicInfo->s_backgroundInfo.rate = dma.speed;
				pMusicInfo->s_backgroundInfo.width = 2; // always, for our MP3s
				pMusicInfo->s_backgroundInfo.samples = pMusicInfo->sfxMP3_Bgrnd.iSoundLengthInSamples;
				pMusicInfo->s_backgroundSamples = pMusicInfo->sfxMP3_Bgrnd.iSoundLengthInSamples;

				memset(&pMusicInfo->chMP3_Bgrnd, 0, sizeof pMusicInfo->chMP3_Bgrnd);
				pMusicInfo->chMP3_Bgrnd.thesfx = &pMusicInfo->sfxMP3_Bgrnd;
				memcpy(&pMusicInfo->chMP3_Bgrnd.MP3StreamHeader, pMusicInfo->sfxMP3_Bgrnd.pMP3StreamHeader,
					sizeof * pMusicInfo->sfxMP3_Bgrnd.pMP3StreamHeader);

				if (qbDynamic)
				{
					if (pMusicInfo->s_backgroundFile != -1)
					{
						FS_FCloseFile(pMusicInfo->s_backgroundFile);
						pMusicInfo->s_backgroundFile = -1; // special mp3 value for "valid, but not a real file"
					}
				}

				pMusicInfo->bIsMP3 = qtrue;
				bMusicSucceeded = qtrue;
			}
			else
			{
				Com_Printf(S_COLOR_RED"Error streaming file %s: %s\n", name, psError);
				if (pMusicInfo->s_backgroundFile != -1)
				{
					FS_FCloseFile(pMusicInfo->s_backgroundFile);
				}
				pMusicInfo->s_backgroundFile = 0;
			}
		}
		else
		{
			// MP3_IsValid() will already have printed any errors via Com_Printf at this point...
			//
			if (pMusicInfo->s_backgroundFile != -1)
			{
				FS_FCloseFile(pMusicInfo->s_backgroundFile);
			}
			pMusicInfo->s_backgroundFile = 0;
		}

		return bMusicSucceeded;
	}
	// not an mp3 file
	//
	// open up a wav file and get all the info
	//
	FS_FOpenFileRead(name, &pMusicInfo->s_backgroundFile, qtrue);
	if (!pMusicInfo->s_backgroundFile)
	{
		Com_Printf(S_COLOR_YELLOW "WARNING: couldn't open music file %s\n", name);
		return qfalse;
	}

	// skip the riff wav header

	FS_Read(dump, 12, pMusicInfo->s_backgroundFile);

	if (!S_FindWavChunk(pMusicInfo->s_backgroundFile, "fmt "))
	{
		Com_Printf(S_COLOR_YELLOW "WARNING: No fmt chunk in %s\n", name);
		FS_FCloseFile(pMusicInfo->s_backgroundFile);
		pMusicInfo->s_backgroundFile = 0;
		return qfalse;
	}

	// save name for soundinfo
	pMusicInfo->s_backgroundInfo.format = FGetLittleShort(pMusicInfo->s_backgroundFile);
	pMusicInfo->s_backgroundInfo.channels = FGetLittleShort(pMusicInfo->s_backgroundFile);
	pMusicInfo->s_backgroundInfo.rate = FGetLittleLong(pMusicInfo->s_backgroundFile);
	FGetLittleLong(pMusicInfo->s_backgroundFile);
	FGetLittleShort(pMusicInfo->s_backgroundFile);
	pMusicInfo->s_backgroundInfo.width = FGetLittleShort(pMusicInfo->s_backgroundFile) / 8;

	if (pMusicInfo->s_backgroundInfo.format != WAV_FORMAT_PCM)
	{
		FS_FCloseFile(pMusicInfo->s_backgroundFile);
		pMusicInfo->s_backgroundFile = 0;
		Com_Printf(S_COLOR_YELLOW "WARNING: Not a microsoft PCM format wav: %s\n", name);
		return qfalse;
	}

	if (pMusicInfo->s_backgroundInfo.channels != 2 || pMusicInfo->s_backgroundInfo.rate != 22050)
	{
		Com_Printf(S_COLOR_YELLOW "WARNING: music file %s is not 22k stereo\n", name);
	}

	if ((len = S_FindWavChunk(pMusicInfo->s_backgroundFile, "data")) == 0)
	{
		FS_FCloseFile(pMusicInfo->s_backgroundFile);
		pMusicInfo->s_backgroundFile = 0;
		Com_Printf(S_COLOR_YELLOW "WARNING: No data chunk in %s\n", name);
		return qfalse;
	}

	pMusicInfo->s_backgroundInfo.samples = len / (pMusicInfo->s_backgroundInfo.width * pMusicInfo->s_backgroundInfo.
		channels);

	pMusicInfo->s_backgroundSamples = pMusicInfo->s_backgroundInfo.samples;

	return qtrue;
}

static void S_SwitchDynamicTracks(const MusicState_e eOldState, const MusicState_e eNewState,
	const qboolean bNewTrackStartsFullVolume)
{
	// copy old track into fader...
	//
	tMusic_Info[eBGRNDTRACK_FADE] = tMusic_Info[eOldState];
	//	tMusic_Info[ eBGRNDTRACK_FADE ].bActive = qtrue;	// inherent
	//	tMusic_Info[ eBGRNDTRACK_FADE ].bExists = qtrue;	// inherent
	tMusic_Info[eBGRNDTRACK_FADE].iXFadeVolumeSeekTime = Sys_Milliseconds();
	tMusic_Info[eBGRNDTRACK_FADE].iXFadeVolumeSeekTo = 0;
	//
	// ... and deactivate...
	//
	tMusic_Info[eOldState].bActive = qfalse;
	//
	// set new track to either full volume or fade up...
	//
	tMusic_Info[eNewState].bActive = qtrue;
	tMusic_Info[eNewState].iXFadeVolumeSeekTime = Sys_Milliseconds();
	tMusic_Info[eNewState].iXFadeVolumeSeekTo = 255;
	tMusic_Info[eNewState].iXFadeVolume = bNewTrackStartsFullVolume ? 255 : 0;

	eMusic_StateActual = eNewState;

	if (s_debugdynamic->integer)
	{
		const char* psNewStateString = Music_BaseStateToString(eNewState, qtrue);
		psNewStateString = psNewStateString ? psNewStateString : "<unknown>";

		Com_Printf(S_COLOR_MAGENTA "S_SwitchDynamicTracks( \"%s\" )\n", psNewStateString);
	}
}

// called by both the config-string parser and the console-command state-changer...
//
// This either changes the music right now (copying track structures etc), or leaves the new state as pending
//	so it gets picked up by the general music player if in a transition that can't be overridden...
//
static void S_SetDynamicMusicState(const MusicState_e musicState)
{
	if (eMusic_StateRequest != musicState)
	{
		eMusic_StateRequest = musicState;

		if (s_debugdynamic->integer)
		{
			const char* psNewStateString = Music_BaseStateToString(musicState, qtrue);
			psNewStateString = psNewStateString ? psNewStateString : "<unknown>";

			Com_Printf(S_COLOR_MAGENTA "S_SetDynamicMusicState( Request: \"%s\" )\n", psNewStateString);
		}
	}
}

#ifdef SP_GAME
static void S_HandleDynamicMusicStateChange()
{
#else
static void S_HandleDynamicMusicStateChange(void)
{
#endif
	if (eMusic_StateRequest != eMusic_StateActual)
	{
		// check whether or not the new request can be honoured, given what's currently playing...
		//
		if (Music_StateCanBeInterrupted(eMusic_StateActual, eMusic_StateRequest))
		{
			const LP_MP3STREAM pMP3StreamActual = &tMusic_Info[eMusic_StateActual].chMP3_Bgrnd.MP3StreamHeader;

			switch (eMusic_StateRequest)
			{
			case eBGRNDTRACK_EXPLORE: // ... from action or silence
			{
				switch (eMusic_StateActual)
				{
				case eBGRNDTRACK_ACTION: // action->explore
				{
					// find the transition track to play, and the entry point for explore when we get there,
					//	and also see if we're at a permitted exit point to switch at all...
					//
					const float fPlayingTimeElapsed = MP3Stream_GetPlayingTimeInSeconds(pMP3StreamActual) -
						MP3Stream_GetRemainingTimeInSeconds(pMP3StreamActual);

					// supply:
					//
					// playing point in float seconds
					// enum of track being queried
					//
					// get:
					//
					// enum of transition track to switch to
					// float time of entry point of new track *after* transition

					MusicState_e eTransition;
					float fNewTrackEntryTime = 0.0f;
					if (Music_AllowedToTransition(fPlayingTimeElapsed, eBGRNDTRACK_ACTION, &eTransition,
						&fNewTrackEntryTime))
					{
						S_SwitchDynamicTracks(eMusic_StateActual, eTransition, qfalse);
						// qboolean bNewTrackStartsFullVolume

						tMusic_Info[eTransition].Rewind();
						tMusic_Info[eTransition].bTrackSwitchPending = qtrue;
						tMusic_Info[eTransition].eTS_NewState = eMusic_StateRequest;
						tMusic_Info[eTransition].fTS_NewTime = fNewTrackEntryTime;
					}
				}
				break;

				case eBGRNDTRACK_SILENCE: // silence->explore
				{
					S_SwitchDynamicTracks(eMusic_StateActual, eMusic_StateRequest, qfalse);
					// qboolean bNewTrackStartsFullVolume

					//							float fEntryTime = Music_GetRandomEntryTime( eMusic_StateRequest );
					//							tMusic_Info[ eMusic_StateRequest ].SeekTo(fEntryTime);
					tMusic_Info[eMusic_StateRequest].Rewind();
				}
				break;

				default:
					// trying to transition from some state I wasn't aware you could transition from (shouldn't happen), so ignore
				{
					assert(0);
					S_SwitchDynamicTracks(eMusic_StateActual, eBGRNDTRACK_SILENCE, qfalse);
					// qboolean bNewTrackStartsFullVolume
				}
				break;
				}
			}
			break;

			case eBGRNDTRACK_SILENCE: // from explore or action
			{
				switch (eMusic_StateActual)
				{
				case eBGRNDTRACK_ACTION: // action->silence
				case eBGRNDTRACK_EXPLORE: // explore->silence
				{
					// find the transition track to play, and the entry point for explore when we get there,
					//	and also see if we're at a permitted exit point to switch at all...
					//
					const float fPlayingTimeElapsed = MP3Stream_GetPlayingTimeInSeconds(pMP3StreamActual) -
						MP3Stream_GetRemainingTimeInSeconds(pMP3StreamActual);

					MusicState_e eTransition;
					float fNewTrackEntryTime = 0.0f;
					if (Music_AllowedToTransition(fPlayingTimeElapsed, eMusic_StateActual, &eTransition,
						&fNewTrackEntryTime))
					{
						S_SwitchDynamicTracks(eMusic_StateActual, eTransition, qfalse);
						// qboolean bNewTrackStartsFullVolume

						tMusic_Info[eTransition].Rewind();
						tMusic_Info[eTransition].bTrackSwitchPending = qtrue;
						tMusic_Info[eTransition].eTS_NewState = eMusic_StateRequest;
						tMusic_Info[eTransition].fTS_NewTime = 0.0f;
						//fNewTrackEntryTime;  irrelevant when switching to silence
					}
				}
				break;

				default: // some unhandled type switching to silence
					assert(0); // fall through since boss case just does silence->switch anyway
					[[fallthrough]];

				case eBGRNDTRACK_BOSS: // boss->silence
				{
					S_SwitchDynamicTracks(eMusic_StateActual, eBGRNDTRACK_SILENCE, qfalse);
					// qboolean bNewTrackStartsFullVolume
				}
				break;
				}
			}
			break;

			case eBGRNDTRACK_ACTION: // anything->action
			{
				switch (eMusic_StateActual)
				{
				case eBGRNDTRACK_SILENCE: // silence->action
				{
					S_SwitchDynamicTracks(eMusic_StateActual, eMusic_StateRequest, qfalse);
					// qboolean bNewTrackStartsFullVolume
					tMusic_Info[eMusic_StateRequest].Rewind();
				}
				break;

				default: // !silence->action
				{
					S_SwitchDynamicTracks(eMusic_StateActual, eMusic_StateRequest, qtrue);
					// qboolean bNewTrackStartsFullVolume
					const float fEntryTime = Music_GetRandomEntryTime(eMusic_StateRequest);
					tMusic_Info[eMusic_StateRequest].SeekTo(fEntryTime);
				}
				break;
				}
			}
			break;

			case eBGRNDTRACK_BOSS:
			{
				S_SwitchDynamicTracks(eMusic_StateActual, eMusic_StateRequest, qfalse);
				// qboolean bNewTrackStartsFullVolume
				//
				// ( no need to fast forward or rewind, boss track is only entered into once, at start, and can't exit )
				//
			}
			break;

			case eBGRNDTRACK_DEATH:
			{
				S_SwitchDynamicTracks(eMusic_StateActual, eMusic_StateRequest, qtrue);
				// qboolean bNewTrackStartsFullVolume
				//
				// ( no need to fast forward or rewind, death track is only entered into once, at start, and can't exit or loop)
				//
			}
			break;

			default: assert(0);
				break; // unknown new mode request, so just ignore it
			}
		}
	}
}

static char gsIntroMusic[MAX_QPATH] = { 0 };
static char gsLoopMusic[MAX_QPATH] = { 0 };

#ifdef SP_GAME
void S_RestartMusic()
{
#else
void S_RestartMusic(void)
{
#endif
	if (s_soundStarted && !s_soundMuted)
	{
		//if (gsIntroMusic[0] || gsLoopMusic[0])	// dont test this anymore (but still *use* them), they're blank for JK2 dynamic-music levels anyway
		{
			const MusicState_e ePrevState = eMusic_StateRequest;
			S_StartBackgroundTrack(gsIntroMusic, gsLoopMusic, qfalse);
			// ( default music start will set the state to EXPLORE )
			S_SetDynamicMusicState(ePrevState); // restore to prev state
		}
	}
}

// Basic logic here is to see if the intro file specified actually exists, and if so, then it's not dynamic music,
//	When called by the cgame start it loads up, then stops the playback (because of stutter issues), so that when the
//	actual snapshot is received and the real play request is processed the data has already been loaded so will be quicker.
//
// to be honest, although the code still plays WAVs some of the file-check logic only works for MP3s, so if you ever want
//	to use WAV music you'll have to do some tweaking below (but I've got other things to do so it'll have to wait - Ste)
//
void S_StartBackgroundTrack(const char* intro, const char* loop, const qboolean bCalledByCGameStart)
{
	bMusic_IsDynamic = qfalse;

	if (!s_soundStarted)
	{
		//we have no sound, so don't even bother trying
		return;
	}

	if (!intro)
	{
		intro = "";
	}
	if (!loop || !loop[0])
	{
		loop = intro;
	}

	if (intro != gsIntroMusic)
	{
		Q_strncpyz(gsIntroMusic, intro, sizeof gsIntroMusic);
	}
	if (loop != gsLoopMusic)
	{
		Q_strncpyz(gsLoopMusic, loop, sizeof gsLoopMusic);
	}

	char sNameIntro[MAX_QPATH];
	char sNameLoop[MAX_QPATH];
	Q_strncpyz(sNameIntro, intro, sizeof sNameIntro);
	Q_strncpyz(sNameLoop, loop, sizeof sNameLoop);

	COM_DefaultExtension(sNameIntro, sizeof sNameIntro, ".mp3");
	COM_DefaultExtension(sNameLoop, sizeof sNameLoop, ".mp3");

	// if dynamic music not allowed, then just stream the explore music instead of playing dynamic...
	//
	if (!s_allowDynamicMusic->integer && Music_DynamicDataAvailable(intro))
		// "intro", NOT "sName" (i.e. don't use version with ".mp3" extension)
	{
		const char* psMusicName = Music_GetFileNameForState(eBGRNDTRACK_DATABEGIN);
		if (psMusicName && S_FileExists(psMusicName))
		{
			Q_strncpyz(sNameIntro, psMusicName, sizeof sNameIntro);
			Q_strncpyz(sNameLoop, psMusicName, sizeof sNameLoop);
		}
	}

	// conceptually we always play the 'intro'[/sName] track, intro-to-loop transition is handled in UpdateBackGroundTrack().
	//
	if (strstr(sNameIntro, "/") && S_FileExists(sNameIntro))
		// strstr() check avoids extra file-exists check at runtime if reverting from streamed music to dynamic since literal files all need at least one slash in their name (eg "music/blah")
	{
		const char* psLoopName = S_FileExists(sNameLoop) ? sNameLoop : sNameIntro;
		Com_DPrintf("S_StartBackgroundTrack: Found/using non-dynamic music track '%s' (loop: '%s')\n", sNameIntro,
			psLoopName);
		S_StartBackgroundTrack_Actual(&tMusic_Info[eBGRNDTRACK_NONDYNAMIC], bMusic_IsDynamic, sNameIntro, psLoopName);
	}
	else
	{
		if (Music_DynamicDataAvailable(intro)) // "intro", NOT "sName" (i.e. don't use version with ".mp3" extension)
		{
#ifdef SP_GAME
			extern const char* Music_GetLevelSetName();
#else
			extern const char* Music_GetLevelSetName(void);
#endif
			Q_strncpyz(sInfoOnly_CurrentDynamicMusicSet, Music_GetLevelSetName(),
				sizeof sInfoOnly_CurrentDynamicMusicSet);
			for (int i = eBGRNDTRACK_DATABEGIN; i != eBGRNDTRACK_DATAEND; i++)
			{
				qboolean bOk = qfalse;
				const char* psMusicName = Music_GetFileNameForState(static_cast<MusicState_e>(i));
				if (psMusicName && (!Q_stricmp(tMusic_Info[i].sLoadedDataName, psMusicName) ||
					S_FileExists(psMusicName)))
				{
					bOk = S_StartBackgroundTrack_Actual(&tMusic_Info[i], qtrue, psMusicName, loop);
				}

				tMusic_Info[i].bExists = bOk;

				if (!tMusic_Info[i].bExists)
				{
					FreeMusic(&tMusic_Info[i]);
				}
			}

			//
			// default all tracks to OFF first (and set any other vars)
			//
			for (auto& i : tMusic_Info)
			{
				i.bActive = qfalse;
				i.bTrackSwitchPending = qfalse;
				i.fSmoothedOutVolume = 0.25f;
			}

			if (tMusic_Info[eBGRNDTRACK_EXPLORE].bExists &&
				tMusic_Info[eBGRNDTRACK_ACTION].bExists
				)
			{
				Com_DPrintf("S_StartBackgroundTrack: Found dynamic music tracks\n");
				bMusic_IsDynamic = qtrue;

				//
				// ... then start the default music state...
				//
				eMusic_StateActual = eMusic_StateRequest = eBGRNDTRACK_EXPLORE;

				MusicInfo_t* pMusicInfo = &tMusic_Info[eMusic_StateActual];

				pMusicInfo->bActive = qtrue;
				pMusicInfo->iXFadeVolumeSeekTime = Sys_Milliseconds();
				pMusicInfo->iXFadeVolumeSeekTo = 255;
				pMusicInfo->iXFadeVolume = 0;

				//#ifdef _DEBUG
				//			float fRemaining = MP3Stream_GetPlayingTimeInSeconds( &pMusicInfo->chMP3_Bgrnd.MP3StreamHeader);
				//#endif
			}
			else
			{
				Com_Printf(
					S_COLOR_RED "Dynamic music did not have both 'action' and 'explore' versions, inhibiting...\n");
				S_StopBackgroundTrack();
			}
		}
		else
		{
			if (sNameIntro[0] != '.') // blank name with ".mp3" or whatever attached - no error print out
			{
				Com_Printf(S_COLOR_RED "Unable to find music \"%s\" as explicit track or dynamic music entry!\n",
					sNameIntro);
				S_StopBackgroundTrack();
			}
		}
	}

	if (bCalledByCGameStart)
	{
		S_StopBackgroundTrack();
	}
}

#ifdef SP_GAME
void S_StopBackgroundTrack()
{
#else
void S_StopBackgroundTrack(void)
{
#endif
	for (auto& i : tMusic_Info)
	{
		S_StopBackgroundTrack_Actual(&i);
	}

	s_rawend = 0;
}

// qboolean return is true only if we're changing from a streamed intro to a dynamic loop...
//
static qboolean S_UpdateBackgroundTrack_Actual(MusicInfo_t* pMusicInfo, const qboolean bFirstOrOnlyMusicTrack,
	const float fDefaultVolume)
{
#ifndef SP_GAME
	/* Defensive: validate pointer */
	if (pMusicInfo == NULL)
	{
		Com_Printf(S_COLOR_RED "S_UpdateBackgroundTrack_Actual: NULL pMusicInfo\n");
		return qfalse;
	}
#endif

	/* Master volume for this update (smoothed later) */
	float fMasterVol = fDefaultVolume; // s_musicVolume->value;

	/* Dynamic crossfade handling (if dynamic music system enabled) */
	if (bMusic_IsDynamic == qtrue)
	{
		// Step crossfade volume...
		if (pMusicInfo->iXFadeVolume != pMusicInfo->iXFadeVolumeSeekTo)
		{
			const int iFadeMillisecondsElapsed = Sys_Milliseconds() - pMusicInfo->iXFadeVolumeSeekTime;

			if (iFadeMillisecondsElapsed > (int)(fDYNAMIC_XFADE_SECONDS * 1000.0f))
			{
				pMusicInfo->iXFadeVolume = pMusicInfo->iXFadeVolumeSeekTo;
			}
			else
			{
#ifdef SP_GAME
				pMusicInfo->iXFadeVolume = (int)(255.0f * ((float)iFadeMillisecondsElapsed /
					(fDYNAMIC_XFADE_SECONDS * 1000.0f)));
#else
				/* compute fade fraction and apply; keep integer volume 0..255 */
				const float frac = (float)iFadeMillisecondsElapsed / (fDYNAMIC_XFADE_SECONDS * 1000.0f);
				pMusicInfo->iXFadeVolume = (int)(255.0f * frac);
#endif
				if (pMusicInfo->iXFadeVolumeSeekTo == 0)
				{
					// Fade out
					pMusicInfo->iXFadeVolume = 255 - pMusicInfo->iXFadeVolume;
				}
			}
		}

#ifdef SP_GAME
		fMasterVol *= ((float)pMusicInfo->iXFadeVolume / 255.0f);
#else
		/* scale master volume by crossfade (0..255) */
		fMasterVol *= ((float)pMusicInfo->iXFadeVolume) / 255.0f;
#endif
	}

	// Workaround for MP3 decoder window size vs raw buffer size.
#define SIZEOF_RAW_BUFFER_FOR_MP3 4096
#ifdef SP_GAME
#define RAW_STACK_SIZE            30000
#define RAWSIZE (pMusicInfo->bIsMP3 ? SIZEOF_RAW_BUFFER_FOR_MP3 : RAW_STACK_SIZE)
#else
#define MAX_WAV_RAW_BUFFER 30000
#endif

	 /* Ensure we have an open background file/stream */
	if (pMusicInfo->s_backgroundFile == 0)
	{
		return qfalse;
	}

#ifdef SP_GAME
	// Allocate raw buffer on heap to avoid large stack usage (C6262).
	const int rawHeapSize = (SIZEOF_RAW_BUFFER_FOR_MP3 > RAW_STACK_SIZE) ? SIZEOF_RAW_BUFFER_FOR_MP3 : RAW_STACK_SIZE;
	byte* raw = (byte*)Z_Malloc(rawHeapSize, TAG_TEMP_WORKSPACE, qfalse);
	if (raw == NULL)
	{
		Com_Printf(S_COLOR_RED "S_UpdateBackgroundTrack_Actual: Z_Malloc failed for raw buffer\n");
		return qfalse;
	}
#endif

	/* Smooth the output volume toward the requested master volume */
	pMusicInfo->fSmoothedOutVolume = (pMusicInfo->fSmoothedOutVolume + fMasterVol) / 2.0f;

	// Don't bother playing anything if music volume is effectively 0.
	if (pMusicInfo->fSmoothedOutVolume <= 0.0f)
	{
#ifdef SP_GAME
		Z_Free(raw);
#endif
		return qfalse;
	}

	// See how many samples should be copied into the raw buffer.
	if (s_rawend < s_soundtime)
	{
		s_rawend = s_soundtime;
	}

#ifdef SP_GAME
	while (s_rawend < (s_soundtime + MAX_RAW_SAMPLES))
	{
#else
	/*
	 * Use a single thread-local buffer to avoid large stack usage.
	 * thread_local gives one buffer per thread; if your build is C-only or
	 * thread_local is not available, replace with a file-scope static buffer
	 * and ensure single-threaded access.
	 */
#if defined(__cplusplus)
	static thread_local byte s_rawBuffer[MAX_WAV_RAW_BUFFER];
#else
	static byte s_rawBuffer[MAX_WAV_RAW_BUFFER];
#endif

	/* Main fill loop: keep filling until the raw buffer has MAX_RAW_SAMPLES ahead */
	while (s_rawend < s_soundtime + MAX_RAW_SAMPLES)
	{
#endif
		/* bufferSamples: how many samples we want to push into the raw buffer this iteration */
		const int bufferSamples = MAX_RAW_SAMPLES - (s_rawend - s_soundtime);

#ifdef SP_GAME
		// Decide how much data needs to be read from the file.
		int fileSamples = bufferSamples * pMusicInfo->s_backgroundInfo.rate / dma.speed;

		// Don't try to play if there are no more samples in the file.
		if (fileSamples == 0)
		{
			Z_Free(raw);
#else
		/* compute how many file samples correspond to bufferSamples at file rate */
		int fileSamples = (int)((long)bufferSamples * (long)pMusicInfo->s_backgroundInfo.rate / (long)dma.speed);

		/* If no samples are requested, nothing to do */
		if (fileSamples == 0)
		{
#endif
			return qfalse;
		}

		// Don't try and read past the end of the file.
		if (fileSamples > pMusicInfo->s_backgroundSamples)
		{
			fileSamples = pMusicInfo->s_backgroundSamples;
		}

#ifdef SP_GAME
		// Our max buffer size.
		int fileBytes = fileSamples * (pMusicInfo->s_backgroundInfo.width * pMusicInfo->s_backgroundInfo.channels);
		if ((unsigned int)fileBytes > (unsigned int)RAWSIZE)
		{
			fileBytes = RAWSIZE;
			fileSamples = fileBytes / (pMusicInfo->s_backgroundInfo.width * pMusicInfo->s_backgroundInfo.channels);
		}
#else
		/* compute requested bytes for these samples */
		const int sampleWidth = pMusicInfo->s_backgroundInfo.width * pMusicInfo->s_backgroundInfo.channels;
		if (sampleWidth <= 0)
		{
			Com_Printf(S_COLOR_RED "S_UpdateBackgroundTrack_Actual: invalid sample width/channels\n");
			return qfalse;
		}

		int fileBytes = fileSamples * sampleWidth;

		/* Determine RAWSIZE for this iteration (MP3 uses small buffer) */
		const int maxRawSize = (pMusicInfo->bIsMP3 == qtrue) ? SIZEOF_RAW_BUFFER_FOR_MP3 : MAX_WAV_RAW_BUFFER;

		/* Clamp fileBytes to available raw buffer size */
		if (fileBytes > maxRawSize)
		{
			fileBytes = maxRawSize;
			fileSamples = fileBytes / sampleWidth;
		}

		/* Pointer to the shared raw buffer */
		byte* raw = s_rawBuffer;
#endif

		/* Flag to indicate the track finished early or MP3 decode forced finish */
		qboolean qbForceFinish = qfalse;

		if (pMusicInfo->bIsMP3 == qtrue)
		{
			/* MP3 path: either in-memory MP3 or streaming from disk */
			const int iStartingSampleNum =
				pMusicInfo->chMP3_Bgrnd.thesfx->iSoundLengthInSamples - pMusicInfo->s_backgroundSamples;

			if (pMusicInfo->s_backgroundFile == -1)
			{
#ifdef SP_GAME
				// In-memory MP3.
				qbForceFinish = (MP3Stream_GetSamples(&pMusicInfo->chMP3_Bgrnd,
					iStartingSampleNum,
					fileBytes / 2,
					(short*)raw,
					qtrue) == qtrue)
					? qfalse
					: qtrue;
#else
				/* in-memory MP3: MP3Stream_GetSamples returns non-zero on success */
				qbForceFinish = (MP3Stream_GetSamples(&pMusicInfo->chMP3_Bgrnd, iStartingSampleNum, fileBytes / 2,
					(short*)raw, qtrue) != 0) ? qfalse : qtrue;
#endif
			}
			else
			{
				// Streaming MP3 from disk.
				byte* pbScrolledStreamData = MP3MusicStream_ReadFromDisk(
					pMusicInfo,
					pMusicInfo->chMP3_Bgrnd.MP3StreamHeader.iSourceReadIndex,
					fileBytes);
#ifndef SP_GAME
				if (pbScrolledStreamData == NULL)
				{
					Com_Printf(S_COLOR_RED "S_UpdateBackgroundTrack_Actual: MP3MusicStream_ReadFromDisk returned NULL\n");
					return qfalse;
				}
#endif

				/* adjust header pointer as original code expects */
				pMusicInfo->chMP3_Bgrnd.MP3StreamHeader.pbSourceData =
					pbScrolledStreamData - pMusicInfo->chMP3_Bgrnd.MP3StreamHeader.iSourceReadIndex;

#ifdef SP_GAME
				qbForceFinish = (MP3Stream_GetSamples(&pMusicInfo->chMP3_Bgrnd,
					iStartingSampleNum,
					fileBytes / 2,
					(short*)raw,
					qtrue) == qtrue)
					? qfalse
					: qtrue;
#else
				qbForceFinish = (MP3Stream_GetSamples(&pMusicInfo->chMP3_Bgrnd, iStartingSampleNum, fileBytes / 2,
					(short*)raw, qtrue) != 0) ? qfalse : qtrue;
#endif
			}
		}
		else
		{
			// Streaming a WAV off disk.
			const int r = FS_Read(raw, fileBytes, pMusicInfo->s_backgroundFile);
			if (r != fileBytes)
			{
				Com_Printf(S_COLOR_RED "StreamedRead failure on music track\n");
				S_StopBackgroundTrack();
#ifdef SP_GAME
				Z_Free(raw);
#endif
				return qfalse;
			}

			// Byte swap if needed (not for MP3).
			S_ByteSwapRawSamples(fileSamples,
				pMusicInfo->s_backgroundInfo.width,
				pMusicInfo->s_backgroundInfo.channels,
				raw);
		}

#ifdef SP_GAME
		// Add to raw buffer.
		S_RawSamples(fileSamples,
			pMusicInfo->s_backgroundInfo.rate,
			pMusicInfo->s_backgroundInfo.width,
			pMusicInfo->s_backgroundInfo.channels,
			raw,
			pMusicInfo->fSmoothedOutVolume,
			bFirstOrOnlyMusicTrack);
#else
		/* Submit the raw samples to the mixer */
		S_RawSamples(fileSamples,
			pMusicInfo->s_backgroundInfo.rate,
			pMusicInfo->s_backgroundInfo.width,
			pMusicInfo->s_backgroundInfo.channels,
			raw,
			pMusicInfo->fSmoothedOutVolume,
			(bFirstOrOnlyMusicTrack == qtrue) ? qtrue : qfalse);
#endif

		/* Decrement remaining samples in this background chunk */
		pMusicInfo->s_backgroundSamples -= fileSamples;

#ifdef SP_GAME
		if (pMusicInfo->s_backgroundSamples == 0 || qbForceFinish == qtrue)
		{
#else
		/* If we've exhausted this chunk or the decoder signalled finish, handle looping/next track */
		if ((pMusicInfo->s_backgroundSamples == 0) || (qbForceFinish == qtrue))
		{
#endif
			// Loop the music, or play the next piece if we were on the intro.
			if (bMusic_IsDynamic == qtrue)
			{
				// Dynamic music: special rewind logic.
				pMusicInfo->Rewind();
			}
			else
			{
				// Non-dynamic music: check if loop file exists or is a dynamic specifier.
				char sTestName[MAX_QPATH * 2]; /* *2 to allow COM_DefaultExtension to append safely */
				Q_strncpyz(sTestName, sMusic_BackgroundLoop, sizeof sTestName);
				COM_DefaultExtension(sTestName, sizeof sTestName, ".mp3");

				if (S_FileExists(sTestName) == qtrue)
				{
					/* start the next background track (preserve original semantics) */
					S_StartBackgroundTrack_Actual(pMusicInfo,
						qfalse,
						sMusic_BackgroundLoop,
						sMusic_BackgroundLoop);
				}
				else
				{
#ifdef SP_GAME
					// Proposed file doesn't exist; may be dynamic track specifier.
					Z_Free(raw);
#endif
					/* Not a real file; may be a dynamic specifier — signal special-case exit */
					return qtrue;
				}
			}

			/* If the loop failed to restart the background file, bail out */
			if (pMusicInfo->s_backgroundFile == 0)
			{
#ifdef SP_GAME
				Z_Free(raw);
				return qfalse; // Loop failed to restart.
			}
		}
	}

	Z_Free(raw);
#else
				return qfalse;
			}
		}
	} /* end while */
#endif

#undef SIZEOF_RAW_BUFFER_FOR_MP3
#ifdef SP_GAME
#undef RAW_STACK_SIZE
#undef RAWSIZE

	return qfalse;
}

// used to be just for dynamic, but now even non-dynamic music has to know whether it should be silent or not...
//
static const char* S_Music_GetRequestedState()
{
	const int iStringOffset = cl.gameState.stringOffsets[CS_DYNAMIC_MUSIC_STATE];
	if (iStringOffset)
	{
		const char* psCommand = cl.gameState.stringData + iStringOffset;

		return psCommand;
	}

	return nullptr;
}

// scan the configstring to see if there's been a state-change requested...
// (note that even if the state doesn't change it still gets here, so do a same-state check for applying)
//
// then go on to do transition handling etc...
//
static void S_CheckDynamicMusicState()
{
#else
#undef MAX_WAV_RAW_BUFFER

	/* Nothing more to push this frame */
	return qfalse;
}

// used to be just for dynamic, but now even non-dynamic music has to know whether it should be silent or not...
//
static const char* S_Music_GetRequestedState(void)
{
	/*
	int iStringOffset = cl.gameState.stringOffsets[CS_DYNAMIC_MUSIC_STATE];
	if (iStringOffset)
	{
		const char *psCommand = cl.gameState.stringData+iStringOffset;

		return psCommand;
	}
	*/
	//rwwFIXMEFIXME: Maybe use the above for something in MP?

	return nullptr;
}

// scan the configstring to see if there's been a state-change requested...
// (note that even if the state doesn't change it still gets here, so do a same-state check for applying)
//
// then go on to do transition handling etc...
//
static void S_CheckDynamicMusicState(void)
{
#endif
	const char* psCommand = S_Music_GetRequestedState();

	if (psCommand)
	{
		MusicState_e eNewState;

		if (!Q_stricmpn(psCommand, "silence", 7))
		{
			eNewState = eBGRNDTRACK_SILENCE;
		}
		else if (!Q_stricmpn(psCommand, "action", 6))
		{
			eNewState = eBGRNDTRACK_ACTION;
		}
		else if (!Q_stricmpn(psCommand, "boss", 4))
		{
			// special case, boss music is optional and may not be defined...
			//
			if (tMusic_Info[eBGRNDTRACK_BOSS].bExists)
			{
				eNewState = eBGRNDTRACK_BOSS;
			}
			else
			{
				// ( leave it playing current track )
				//
				eNewState = eMusic_StateActual;
			}
		}
		else if (!Q_stricmpn(psCommand, "death", 5))
		{
			// special case, death music is optional and may not be defined...
			//
			if (tMusic_Info[eBGRNDTRACK_DEATH].bExists)
			{
				eNewState = eBGRNDTRACK_DEATH;
			}
			else
			{
				// ( leave it playing current track, typically either boss or action )
				//
				eNewState = eMusic_StateActual;
			}
		}
		else
		{
			// seems a reasonable default...
			//
			eNewState = eBGRNDTRACK_EXPLORE;
		}

		S_SetDynamicMusicState(eNewState);
	}

	S_HandleDynamicMusicStateChange();
}

#ifdef SP_GAME
static void S_UpdateBackgroundTrack()
{
#else
static void S_UpdateBackgroundTrack(void)
{
#endif
	if (bMusic_IsDynamic)
	{
		if (s_debugdynamic->integer == 2)
		{
			DynamicMusicInfoPrint();
		}

		S_CheckDynamicMusicState();

		if (eMusic_StateActual != eBGRNDTRACK_SILENCE)
		{
			MusicInfo_t* pMusicInfoCurrent = &tMusic_Info[eMusic_StateActual == eBGRNDTRACK_FADE
				? eBGRNDTRACK_EXPLORE
				: eMusic_StateActual];
			MusicInfo_t* pMusicInfoFadeOut = &tMusic_Info[eBGRNDTRACK_FADE];

			if (pMusicInfoCurrent->s_backgroundFile == -1)
			{
				const int iRawEnd = s_rawend;
				S_UpdateBackgroundTrack_Actual(pMusicInfoCurrent, qtrue, S_MusicVolume());

				/*			static int iPrevFrontVol = 0;
							if (iPrevFrontVol != pMusicInfoCurrent->iXFadeVolume)
							{
								iPrevFrontVol  = pMusicInfoCurrent->iXFadeVolume;
								Com_Printf("front vol = %d\n",pMusicInfoCurrent->iXFadeVolume);
							}
				*/
				if (pMusicInfoFadeOut->bActive)
				{
					s_rawend = iRawEnd;
					S_UpdateBackgroundTrack_Actual(pMusicInfoFadeOut, qfalse, S_MusicVolume());
					// inactive-checked internally
					/*
									static int iPrevFadeVol = 0;
									if (iPrevFadeVol != pMusicInfoFadeOut->iXFadeVolume)
									{
										iPrevFadeVol  = pMusicInfoFadeOut->iXFadeVolume;
										Com_Printf("fade vol = %d\n",pMusicInfoFadeOut->iXFadeVolume);
									}
					*/
					//
					// only do this for the fader!...
					//
					if (pMusicInfoFadeOut->iXFadeVolume == 0)
					{
						pMusicInfoFadeOut->bActive = qfalse;
					}
				}

				const float fRemainingTimeInSeconds = MP3Stream_GetRemainingTimeInSeconds(
					&pMusicInfoCurrent->chMP3_Bgrnd.MP3StreamHeader);
				// Com_Printf("Remaining: %3.3f\n",fRemainingTimeInSeconds);

				if (fRemainingTimeInSeconds < fDYNAMIC_XFADE_SECONDS * 2)
				{
					// now either loop current track, switch if finishing a transition, or stop if finished a death...
					//
					if (pMusicInfoCurrent->bTrackSwitchPending)
					{
						pMusicInfoCurrent->bTrackSwitchPending = qfalse; // ack
						S_SwitchDynamicTracks(eMusic_StateActual, pMusicInfoCurrent->eTS_NewState, qfalse);
						// qboolean bNewTrackStartsFullVolume
						if (tMusic_Info[pMusicInfoCurrent->eTS_NewState].bExists)
							// don't do this if switching to silence
						{
							tMusic_Info[pMusicInfoCurrent->eTS_NewState].SeekTo(pMusicInfoCurrent->fTS_NewTime);
						}
					}
					else
					{
						// normal looping, so set rewind current track, set volume to 0 and fade up to full (unless death track playing, then stays quiet)
						//	(while fader copy of end-section fades down)
						//
						// copy current track to fader...
						//
						*pMusicInfoFadeOut = *pMusicInfoCurrent; // struct copy
						pMusicInfoFadeOut->iXFadeVolumeSeekTime = Sys_Milliseconds();
						pMusicInfoFadeOut->iXFadeVolumeSeekTo = 0;
						//
						pMusicInfoCurrent->Rewind();
						pMusicInfoCurrent->iXFadeVolumeSeekTime = Sys_Milliseconds();
						pMusicInfoCurrent->iXFadeVolumeSeekTo = eMusic_StateActual == eBGRNDTRACK_DEATH ? 0 : 255;
						pMusicInfoCurrent->iXFadeVolume = 0;
					}
				}
			}
		}
		else
		{
			// special case, when foreground music is shut off but fader still running to fade off previous track...
			//
			MusicInfo_t* pMusicInfoFadeOut = &tMusic_Info[eBGRNDTRACK_FADE];
			if (pMusicInfoFadeOut->bActive)
			{
				S_UpdateBackgroundTrack_Actual(pMusicInfoFadeOut, qtrue, S_MusicVolume());
				if (pMusicInfoFadeOut->iXFadeVolume == 0)
				{
					pMusicInfoFadeOut->bActive = qfalse;
				}
			}
		}
	}
	else
	{
		// standard / non-dynamic one-track music...
		//
		const char* psCommand = S_Music_GetRequestedState(); // special check just for "silence" case...
		const auto bShouldBeSilent = static_cast<qboolean>(psCommand && !Q_stricmp(psCommand, "silence"));
		const float fDesiredVolume = bShouldBeSilent ? 0.0f : S_MusicVolume();
		//
		// internal to this code is a volume-smoother...
		//
		const qboolean bNewTrackDesired = S_UpdateBackgroundTrack_Actual(
			&tMusic_Info[eBGRNDTRACK_NONDYNAMIC], qtrue, fDesiredVolume);

		if (bNewTrackDesired)
		{
			S_StartBackgroundTrack(sMusic_BackgroundLoop, sMusic_BackgroundLoop, qfalse);
		}
	}
}

cvar_t* s_soundpoolmegs = nullptr;

// currently passing in sfx as a param in case I want to do something with it later.
//
byte* SND_malloc(const int iSize, const sfx_t* sfx)
{
	const auto pData = static_cast<byte*>(Z_Malloc(iSize, TAG_SND_RAWDATA, qfalse));
	// don't bother asking for zeroed mem

	// if "s_soundpoolmegs" is < 0, then the -ve of the value is the maximum amount of sounds we're allowed to have loaded...
	//
	if (s_soundpoolmegs && s_soundpoolmegs->integer < 0)
	{
		while (Z_MemSize(TAG_SND_RAWDATA) + Z_MemSize(TAG_SND_MP3STREAMHDR) > -s_soundpoolmegs->integer * 1024 * 1024)
		{
			const int iBytesFreed = SND_FreeOldestSound(sfx);
			if (iBytesFreed == 0)
				break; // sanity
		}
	}

	return pData;
}

// called once-only in EXE lifetime...
//
void SND_setup()
{
	s_soundpoolmegs = Cvar_Get("s_soundpoolmegs", "25", CVAR_ARCHIVE);
	if (Sys_LowPhysicalMemory())
	{
		Cvar_Set("s_soundpoolmegs", "0");
	}

#ifndef SP_GAME
	Com_Printf("Sound memory manager started\n");
#endif

	//	Com_Printf("Sound memory manager started\n");
}

// ask how much mem an sfx has allocated...
//
static int SND_MemUsed(const sfx_t* sfx)
{
	int iSize = 0;
	if (sfx->pSoundData)
	{
		iSize += Z_Size(sfx->pSoundData);
	}

	if (sfx->pMP3StreamHeader)
	{
		iSize += Z_Size(sfx->pMP3StreamHeader);
	}

	return iSize;
}

// free any allocated sfx mem...
//
// now returns # bytes freed to help with z_malloc()-fail recovery
//
static int SND_FreeSFXMem(sfx_t* sfx)
{
	int iBytesFreed = 0;

#ifdef USE_OPENAL
	if (s_UseOpenAL)
	{
		alGetError();
		if (sfx->Buffer)
		{
			alDeleteBuffers(1, &sfx->Buffer);
#ifdef SP_GAME
#ifdef _DEBUG
#ifdef _MSC_VER
			if (alGetError() != AL_NO_ERROR)
			{
				char szString[256];
				sprintf(szString, "Failed to delete AL Buffer (%s) ... !\n", sfx->sSoundName);
				OutputDebugString(szString);
			}
#endif
#endif
			sfx->Buffer = 0;
		}

		if (sfx->lipSyncData)
		{
			iBytesFreed += Z_Free(sfx->lipSyncData);
#else
#ifdef _DEBUG
			if (alGetError() != AL_NO_ERROR)
			{
				Com_OPrintf("Failed to delete AL Buffer (%s) ... !\n", sfx->sSoundName);
			}
#endif
			sfx->Buffer = 0;
		}

		if (sfx->lipSyncData)
		{
			iBytesFreed += Z_Size(sfx->lipSyncData);
			Z_Free(sfx->lipSyncData);
#endif
			sfx->lipSyncData = nullptr;
		}
	}
#endif

	if (sfx->pSoundData)
	{
#ifdef SP_GAME
		iBytesFreed += Z_Free(sfx->pSoundData);
		sfx->pSoundData = nullptr;
	}

	sfx->bInMemory = false;

	if (sfx->pMP3StreamHeader)
	{
		iBytesFreed += Z_Free(sfx->pMP3StreamHeader);
#else
		iBytesFreed += Z_Size(sfx->pSoundData);
		Z_Free(sfx->pSoundData);
		sfx->pSoundData = nullptr;
	}

	sfx->bInMemory = qfalse;

	if (sfx->pMP3StreamHeader)
	{
		iBytesFreed += Z_Size(sfx->pMP3StreamHeader);
		Z_Free(sfx->pMP3StreamHeader);
#endif
		sfx->pMP3StreamHeader = nullptr;
	}

	return iBytesFreed;
}

void S_DisplayFreeMemory()
{
	int iSoundDataSize = Z_MemSize(TAG_SND_RAWDATA) + Z_MemSize(TAG_SND_MP3STREAMHDR);
	const int iMusicDataSize = Z_MemSize(TAG_SND_DYNAMICMUSIC);

	if (iSoundDataSize || iMusicDataSize)
	{
		Com_Printf("\n%.2fMB audio data:  ( %.2fMB WAV/MP3 ) + ( %.2fMB Music )\n",
			static_cast<float>(iSoundDataSize + iMusicDataSize) / 1024.0f / 1024.0f,
			static_cast<float>(iSoundDataSize) / 1024.0f / 1024.0f,
			static_cast<float>(iMusicDataSize) / 1024.0f / 1024.0f
		);

		// now count up amount used on this level...
		//
		iSoundDataSize = 0;
		for (int i = 1; i < s_numSfx; i++)
		{
			const sfx_t* sfx = &s_knownSfx[i];

#ifdef SP_GAME
			if (sfx->iLastLevelUsedOn == re.RegisterMedia_GetLevel())
			{
#else
			if (sfx->iLastLevelUsedOn == re->RegisterMedia_GetLevel())
			{
#endif
				iSoundDataSize += SND_MemUsed(sfx);
			}
		}

		Com_Printf("%.2fMB in sfx_t alloc data (WAV/MP3) loaded this level\n",
			static_cast<float>(iSoundDataSize) / 1024.0f / 1024.0f);
	}
}

void SND_TouchSFX(sfx_t* sfx)
{
	sfx->iLastTimeUsed = Com_Milliseconds() + 1;
#ifdef SP_GAME
	sfx->iLastLevelUsedOn = re.RegisterMedia_GetLevel();
}

// currently this is only called during snd_shutdown or snd_restart
//
void S_FreeAllSFXMem()
{
#else
	sfx->iLastLevelUsedOn = re->RegisterMedia_GetLevel();
}

// currently this is only called during snd_shutdown or snd_restart
//
void S_FreeAllSFXMem(void)
{
#endif
	for (int i = 1; i < s_numSfx; i++) // start @ 1 to skip freeing default sound
	{
		SND_FreeSFXMem(&s_knownSfx[i]);
	}
}

// returns number of bytes freed up...
//
// new param is so we can be usre of not freeing ourselves (without having to rely on possible uninitialised timers etc)
//
int SND_FreeOldestSound(const sfx_t* pButNotThisOne /* = NULL */)
{
	int iBytesFreed = 0;
	sfx_t* sfx = nullptr;

	int iOldest = Com_Milliseconds();
	int iUsed = 0;

	// start on 1 so we never dump the default sound...
	//
	for (int i = 1; i < s_numSfx; i++)
	{
		sfx = &s_knownSfx[i];

		if (sfx != pButNotThisOne)
		{
			if (!sfx->bDefaultSound && sfx->bInMemory && sfx->iLastTimeUsed < iOldest)
			{
				// new bit, we can't throw away any sfx_t struct in use by a channel, else the paint code will crash...
				//
				int iChannel = 0;
				for (iChannel = 0; iChannel < MAX_CHANNELS; iChannel++)
				{
					const channel_t* ch = &s_channels[iChannel];

					if (ch->thesfx == sfx)
						break; // damn, being used
				}
				if (iChannel == MAX_CHANNELS)
				{
					// this sfx_t struct wasn't used by any channels, so we can lose it...
					//
					iUsed = i;
					iOldest = sfx->iLastTimeUsed;
				}
			}
		}
	}

	if (iUsed)
	{
		sfx = &s_knownSfx[iUsed];

		Com_DPrintf("SND_FreeOldestSound: freeing sound %s\n", sfx->sSoundName);

		iBytesFreed = SND_FreeSFXMem(sfx);
	}

	return iBytesFreed;
}

#ifdef SP_GAME
int SND_FreeOldestSound()
{
#else
int SND_FreeOldestSound(void)
{
#endif
	return SND_FreeOldestSound(nullptr); // I had to add a void-arg version of this because of link issues, sigh
}

// just before we drop into a level, ensure the audio pool is under whatever the maximum
//	pool size is (but not by dropping out sounds used by the current level)...
//
// returns qtrue if at least one sound was dropped out, so z_malloc-fail recovery code knows if anything changed
//
extern qboolean gbInsideLoadSound;

qboolean SND_RegisterAudio_LevelLoadEnd(const qboolean bDeleteEverythingNotUsedThisLevel /* 99% qfalse */)
{
	qboolean bAtLeastOneSoundDropped = qfalse;

	Com_DPrintf("SND_RegisterAudio_LevelLoadEnd():\n");

	if (gbInsideLoadSound)
	{
		Com_DPrintf("(Inside S_LoadSound (z_malloc recovery?), exiting...\n");
	}
	else
	{
		int iLoadedAudioBytes = Z_MemSize(TAG_SND_RAWDATA) + Z_MemSize(TAG_SND_MP3STREAMHDR);
		const int iMaxAudioBytes = s_soundpoolmegs->integer * 1024 * 1024;

		for (int i = 1; i < s_numSfx && (iLoadedAudioBytes > iMaxAudioBytes || bDeleteEverythingNotUsedThisLevel); i++)
			// i=1 so we never page out default sound
		{
			sfx_t* sfx = &s_knownSfx[i];

			if (sfx->bInMemory)
			{
				qboolean bDeleteThis;

				if (bDeleteEverythingNotUsedThisLevel)
				{
#ifdef SP_GAME
					bDeleteThis = static_cast<qboolean>(sfx->iLastLevelUsedOn != re.RegisterMedia_GetLevel());
				}
				else
				{
					bDeleteThis = static_cast<qboolean>(sfx->iLastLevelUsedOn < re.RegisterMedia_GetLevel());
#else
					bDeleteThis = static_cast<qboolean>(sfx->iLastLevelUsedOn != re->RegisterMedia_GetLevel());
				}
				else
				{
					bDeleteThis = static_cast<qboolean>(sfx->iLastLevelUsedOn < re->RegisterMedia_GetLevel());
#endif
				}

				if (bDeleteThis)
				{
					Com_DPrintf("Dumping sfx_t \"%s\"\n", sfx->sSoundName);

					if (SND_FreeSFXMem(sfx))
					{
						bAtLeastOneSoundDropped = qtrue;
					}

					iLoadedAudioBytes = Z_MemSize(TAG_SND_RAWDATA) + Z_MemSize(TAG_SND_MP3STREAMHDR);
				}
			}
		}
	}

	Com_DPrintf("SND_RegisterAudio_LevelLoadEnd(): Ok\n");

	return bAtLeastOneSoundDropped;
}

#ifdef SP_GAME
/****************************************************************************************************\
*
*	EAX Related
*
\****************************************************************************************************/

/*
	Initialize the EAX Manager
*/
void InitEAXManager()
{
#ifdef USE_OPENAL
	EAXFXSLOTPROPERTIES FXSlotProp{};
	GUID Effect{};

	s_bEALFileLoaded = false;

	// Check for EAX 4.0 support
	s_bEAX = alIsExtensionPresent((ALubyte*)"EAX4.0");

	if (s_bEAX)
	{
		Com_Printf("Found EAX 4.0 native support\n");
	}
	else
	{
		// Support for EAXUnified (automatic translation of EAX 4.0 calls into EAX 3.0)
		if (alIsExtensionPresent((ALubyte*)"EAX3.0") && alIsExtensionPresent((ALubyte*)"EAX4.0Emulated"))
		{
			s_bEAX = AL_TRUE;
			Com_Printf("Found EAX 4.0 EMULATION support\n");
		}
	}

	if (s_bEAX)
	{
		s_eaxSet = static_cast<EAXSet>(alGetProcAddress((ALubyte*)"EAXSet"));
		if (s_eaxSet == nullptr)
			s_bEAX = false;
		s_eaxGet = static_cast<EAXGet>(alGetProcAddress((ALubyte*)"EAXGet"));
		if (s_eaxGet == nullptr)
			s_bEAX = false;
	}

	// If we have detected EAX support, then try and load the EAX Manager DLL
	if (s_bEAX)
	{
		s_hEAXManInst = LoadLibrary("EAXMan.dll");
		if (s_hEAXManInst)
		{
			const auto lpEAXManagerCreateFn = (LPEAXMANAGERCREATE)GetProcAddress(s_hEAXManInst, "EaxManagerCreate");
			if (lpEAXManagerCreateFn)
			{
				if (lpEAXManagerCreateFn(&s_lpEAXManager) == EM_OK)
				{
					GUID FXSlotGuids[4]{};
					int i;
					// Configure our EAX 4.0 Effect Slots

					s_NumFXSlots = 0;
					for (i = 0; i < EAX_MAX_FXSLOTS; i++)
					{
						s_FXSlotInfo[i].FXSlotGuid = EAX_NULL_GUID;
						s_FXSlotInfo[i].lEnvID = -1;
					}

					FXSlotGuids[0] = EAXPROPERTYID_EAX40_FXSlot0;
					FXSlotGuids[1] = EAXPROPERTYID_EAX40_FXSlot1;
					FXSlotGuids[2] = EAXPROPERTYID_EAX40_FXSlot2;
					FXSlotGuids[3] = EAXPROPERTYID_EAX40_FXSlot3;

					// For each effect slot, try and load a reverb and lock the slot
					FXSlotProp.guidLoadEffect = EAX_REVERB_EFFECT;
					FXSlotProp.lVolume = 0;
					FXSlotProp.lLock = EAXFXSLOT_LOCKED;
					FXSlotProp.ulFlags = EAXFXSLOTFLAGS_ENVIRONMENT;

					for (i = 0; i < EAX_MAX_FXSLOTS; i++)
					{
						if (s_eaxSet(&FXSlotGuids[i], EAXFXSLOT_ALLPARAMETERS, NULL, &FXSlotProp,
							sizeof(EAXFXSLOTPROPERTIES)) == AL_NO_ERROR)
						{
							// We can use this slot
							s_FXSlotInfo[s_NumFXSlots].FXSlotGuid = FXSlotGuids[i];
							s_NumFXSlots++;
						}
						else
						{
							// If this slot already contains a reverb, then we will use it anyway (Slot 0 will
							// be in this category).  (It probably means that Slot 0 is locked)
							if (s_eaxGet(&FXSlotGuids[i], EAXFXSLOT_LOADEFFECT, NULL, &Effect, sizeof(GUID)) ==
								AL_NO_ERROR)
							{
								if (Effect == EAX_REVERB_EFFECT)
								{
									// We can use this slot
									// Make sure the environment flag is on
									s_eaxSet(&FXSlotGuids[i], EAXFXSLOT_FLAGS, NULL, &FXSlotProp.ulFlags,
										sizeof(unsigned long));
									s_FXSlotInfo[s_NumFXSlots].FXSlotGuid = FXSlotGuids[i];
									s_NumFXSlots++;
								}
							}
						}
					}

					return;
				}
			}
		}
	}

	// If the EAXManager library was loaded (and there was a problem), then unload it
	if (s_hEAXManInst)
	{
		FreeLibrary(s_hEAXManInst);
		s_hEAXManInst = nullptr;
	}

	s_lpEAXManager = nullptr;
	s_bEAX = false;

#endif
}

/*
	Release the EAX Manager
*/
void ReleaseEAXManager()
{
#ifdef USE_OPENAL
	s_bEAX = false;

	UnloadEALFile();

	if (s_lpEAXManager)
	{
		s_lpEAXManager->Release();
		s_lpEAXManager = nullptr;
	}
	if (s_hEAXManInst)
	{
		FreeLibrary(s_hEAXManInst);
		s_hEAXManInst = nullptr;
	}
#endif
}

#ifdef USE_OPENAL
/*
	Try to load the given .eal file
*/
static bool LoadEALFile(char* szEALFilename)
{
	char* ealData = nullptr;
	long lID, lEnvID;
	EMPOINT EMPoint;
	long lNumInst, lNumInstA, lNumInstB;
	bool bLoaded = false;

	if (!s_lpEAXManager || !s_bEAX)
		return false;

	if (strstr(szEALFilename, "nomap"))
		return false;

	s_EnvironmentID = 0xFFFFFFFF;

	// Assume there is no aperture information in the .eal file
	s_lpEnvTable = nullptr;

	// Load EAL file from PAK file
	const int result = FS_ReadFile(szEALFilename, (void**)&ealData);

	if (ealData && result != -1)
	{
		const HRESULT hr = s_lpEAXManager->LoadDataSet(ealData, EMFLAG_LOADFROMMEMORY);

		// Unload EAL file
		FS_FreeFile(ealData);

		if (hr == EM_OK)
		{
			Com_DPrintf("Loaded %s by Quake loader\n", szEALFilename);
			bLoaded = true;
		}
	}
	else
	{
		char szFullEALFilename[MAX_QPATH];
		// Failed to load via Quake loader, try manually
		Com_sprintf(szFullEALFilename, MAX_QPATH, "base/%s", szEALFilename);
		if (SUCCEEDED(s_lpEAXManager->LoadDataSet(szFullEALFilename, 0)))
		{
			Com_DPrintf("Loaded %s by EAXManager\n", szEALFilename);
			bLoaded = true;
		}
	}

	if (bLoaded)
	{
		bool bValid = true;
		char szAperture[128];
		long i;
		// For a valid eal file ... need to find 'Center' tag, record num of instances,  and then find
		// the right number of instances of 'Aperture0a' and 'Aperture0b'.

		if (s_lpEAXManager->GetSourceID("Center", &lID) == EM_OK)
		{
			if (s_lpEAXManager->GetSourceNumInstances(lID, &s_lNumEnvironments) == EM_OK)
			{
				if (s_lpEAXManager->GetSourceID("Aperture0a", &lID) == EM_OK)
				{
					if (s_lpEAXManager->GetSourceNumInstances(lID, &lNumInst) == EM_OK)
					{
						if (lNumInst == s_lNumEnvironments)
						{
							if (s_lpEAXManager->GetSourceID("Aperture0b", &lID) == EM_OK)
							{
								if (s_lpEAXManager->GetSourceNumInstances(lID, &lNumInst) == EM_OK)
								{
									if (lNumInst == s_lNumEnvironments)
									{
										// Check equal numbers of ApertureXa and ApertureXb
										i = 1;
										while (true)
										{
											lNumInstA = lNumInstB = 0;

											sprintf(szAperture, "Aperture%da", i);
											if (s_lpEAXManager->GetSourceID(szAperture, &lID) == EM_OK && s_lpEAXManager
												->GetSourceNumInstances(lID, &lNumInstA) == EM_OK)
											{
												sprintf(szAperture, "Aperture%db", i);
												s_lpEAXManager->GetSourceID(szAperture, &lID);
												s_lpEAXManager->GetSourceNumInstances(lID, &lNumInstB);

												if (lNumInstA != lNumInstB)
												{
													Com_DPrintf(
														S_COLOR_YELLOW
														"Invalid EAL file - %d Aperture%da tags, and %d Aperture%db tags\n",
														lNumInstA, i, lNumInstB, i);
													bValid = false;
												}
											}
											else
											{
												break;
											}

											i++;
										}

										if (bValid)
										{
											s_lpEnvTable = static_cast<LPENVTABLE>(Z_Malloc(
												s_lNumEnvironments * sizeof(ENVTABLE), TAG_NEWDEL, qtrue));
										}
									}
									else
										Com_DPrintf(
											S_COLOR_YELLOW
											"Invalid EAL File - expected %d instances of Aperture0b, found %d\n",
											s_lNumEnvironments, lNumInst);
								}
								else
									Com_DPrintf(S_COLOR_YELLOW "EAXManager- failed GetSourceNumInstances()\n");
							}
							else
								Com_DPrintf(
									S_COLOR_YELLOW "Invalid EAL File - no instances of 'Aperture0b' source-tag\n");
						}
						else
							Com_DPrintf(
								S_COLOR_YELLOW
								"Invalid EAL File - found %d instances of the 'Center' tag, but only %d instances of 'Aperture0a'\n",
								s_lNumEnvironments, lNumInst);
					}
					else
						Com_DPrintf(S_COLOR_YELLOW "EAXManager- failed GetSourceNumInstances()\n");
				}
				else
					Com_DPrintf(S_COLOR_YELLOW "Invalid EAL File - no instances of 'Aperture0a' source-tag\n");
			}
			else
				Com_DPrintf(S_COLOR_YELLOW "EAXManager- failed GetSourceNumInstances()\n");
		}
		else
			Com_DPrintf(S_COLOR_YELLOW "Invalid EAL File - no instances of 'Center' source-tag\n");

		if (s_lpEnvTable)
		{
			long j;
			i = 0;
			while (true)
			{
				char szString[256];
				sprintf(szAperture, "Aperture%da", i);
				if (s_lpEAXManager->GetSourceID(szAperture, &lID) == EM_OK)
				{
					if (s_lpEAXManager->GetSourceNumInstances(lID, &lNumInst) == EM_OK)
					{
						for (j = 0; j < s_lNumEnvironments; j++)
						{
							s_lpEnvTable[j].bUsed = false;
						}

						for (j = 0; j < lNumInst; j++)
						{
							if (s_lpEAXManager->GetSourceInstancePos(lID, j, &EMPoint) == EM_OK)
							{
								if (s_lpEAXManager->GetListenerDynamicAttributes(0, &EMPoint, &lEnvID, 0) == EM_OK)
								{
									if (lEnvID >= 0 && lEnvID < s_lNumEnvironments)
									{
										assert(s_lpEnvTable[lEnvID].ulNumApertures < 64);
										if (!s_lpEnvTable[lEnvID].bUsed)
										{
											s_lpEnvTable[lEnvID].bUsed = true;
											s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].vPos1[0]
												= EMPoint.fX;
											s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].vPos1[1]
												= EMPoint.fY;
											s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].vPos1[2]
												= EMPoint.fZ;
										}
										else
										{
											s_lpEAXManager->GetEnvironmentName(lEnvID, szString, 256);
											Com_DPrintf(
												S_COLOR_YELLOW
												"Found more than one occurance of Aperture%da in %s sub-space\n", i,
												szString);
											Com_DPrintf(
												S_COLOR_YELLOW "One tag at %.3f,%.3f,%.3f, other at %.3f,%.3f,%.3f\n",
												EMPoint.fX, EMPoint.fY, EMPoint.fZ,
												s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].vPos1
												[0], s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].
												vPos1[1],
												s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].vPos1
												[2]);
											bValid = false;
										}
									}
									else
									{
										if (lEnvID == -1)
											Com_DPrintf(
												S_COLOR_YELLOW
												"%s (%.3f,%.3f,%.3f) in Default Environment - please remove\n",
												szAperture, EMPoint.fX, EMPoint.fY, EMPoint.fZ);
										else
											Com_DPrintf(
												S_COLOR_YELLOW
												"Detected more reverb presets than zones - please delete unused presets\n");
										bValid = false;
									}
								}
							}
						}
					}
				}
				else
				{
					break;
				}

				if (bValid)
				{
					sprintf(szAperture, "Aperture%db", i);
					if (s_lpEAXManager->GetSourceID(szAperture, &lID) == EM_OK)
					{
						if (s_lpEAXManager->GetSourceNumInstances(lID, &lNumInst) == EM_OK)
						{
							for (j = 0; j < s_lNumEnvironments; j++)
							{
								s_lpEnvTable[j].bUsed = false;
							}

							for (j = 0; j < lNumInst; j++)
							{
								if (s_lpEAXManager->GetSourceInstancePos(lID, j, &EMPoint) == EM_OK)
								{
									if (s_lpEAXManager->GetListenerDynamicAttributes(0, &EMPoint, &lEnvID, 0) == EM_OK)
									{
										if (lEnvID >= 0 && lEnvID < s_lNumEnvironments)
										{
											if (!s_lpEnvTable[lEnvID].bUsed)
											{
												s_lpEnvTable[lEnvID].bUsed = true;
												s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].vPos2
													[0] = EMPoint.fX;
												s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].vPos2
													[1] = EMPoint.fY;
												s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].vPos2
													[2] = EMPoint.fZ;
											}
											else
											{
												s_lpEAXManager->GetEnvironmentName(lEnvID, szString, 256);
												Com_DPrintf(
													S_COLOR_YELLOW
													"Found more than one occurance of Aperture%db in %s sub-space\n", i,
													szString);
												bValid = false;
											}

											// Calculate center position of aperture (average of 2 points)

											s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].vCenter[
												0] =
												(s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].
													vPos1[0] +
													s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].
													vPos2[0]) / 2;

												s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].vCenter[
													1] =
													(s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].
														vPos1[1] +
														s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].
														vPos2[1]) / 2;

													s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].vCenter[
														2] =
														(s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].
															vPos1[2] +
															s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].
															vPos2[2]) / 2;

														s_lpEnvTable[lEnvID].ulNumApertures++;
														assert(s_lpEnvTable[lEnvID].ulNumApertures < 64);
										}
										else
										{
											if (lEnvID == -1)
												Com_DPrintf(
													S_COLOR_YELLOW
													"%s (%.3f,%.3f,%.3f) in Default Environment - please remove\n",
													szAperture, EMPoint.fX, EMPoint.fY, EMPoint.fZ);
											else
												Com_DPrintf(
													S_COLOR_YELLOW
													"Detected more reverb presets than zones - please delete unused presets\n");
											bValid = false;
										}
									}
								}
							}
						}
					}
				}

				if (!bValid)
				{
					// Found a problem
					Com_DPrintf(S_COLOR_YELLOW "EAX legacy behaviour invoked (one reverb)\n");

					Z_Free(s_lpEnvTable);
					s_lpEnvTable = nullptr;
					break;
				}

				i++;
			}
		}
		else
		{
			Com_DPrintf(S_COLOR_YELLOW "EAX legacy behaviour invoked (one reverb)\n");
		}

		return true;
	}

	Com_DPrintf(S_COLOR_YELLOW "Failed to load %s\n", szEALFilename);
	return false;
}
#endif

#ifdef USE_OPENAL
/*
	Unload current .eal file
*/
static void UnloadEALFile()
{
	if (!s_lpEAXManager || !s_bEAX)
		return;

	s_bEALFileLoaded = false;

	if (s_lpEnvTable)
	{
		Z_Free(s_lpEnvTable);
		s_lpEnvTable = nullptr;
	}
}
#endif

#ifdef USE_OPENAL
/*
	Updates the current EAX Reverb setting, based on the location of the listener
*/
static void UpdateEAXListener()
{
	EMPOINT ListPos{};
	EMPOINT EMSourcePoint{};
	long lID, lSourceID;
	EAXREVERBPROPERTIES Reverb;
	long lVolume;
	long lCurTime;
	EAXVECTOR LP1{}, LP2{}, Pan{};
#ifdef DISPLAY_CLOSEST_ENVS
	char szEnvName[256];
#endif

	if (!s_lpEAXManager || !s_bEAX)
		return;

	lCurTime = timeGetTime();

	if (s_lLastEnvUpdate + ENV_UPDATE_RATE < lCurTime)
	{
		REVERBDATA ReverbData[3]{};
		channel_t* ch;
		bool bFound;
		float flNearest;
		float flDistance;
		int k;
		int j;
		int i;
		long lApertureNum;
		EMPOINT EMAperture{};
		EMPOINT ListOri{};
		// Update closest reverbs
		s_lLastEnvUpdate = lCurTime;

		// No panning information in .eal file, or we only have 1 FX Slot to use, revert to legacy
		// behaviour (i.e only one reverb)
		if (!s_lpEnvTable || s_NumFXSlots == 1)
		{
			// Convert Listener co-ordinate to left-handed system
			ListPos.fX = listener_pos[0];
			ListPos.fY = listener_pos[1];
			ListPos.fZ = -listener_pos[2];

			if (SUCCEEDED(s_lpEAXManager->GetListenerDynamicAttributes(0, &ListPos, &lID, EMFLAG_LOCKPOSITION)))
			{
				if (lID != s_EnvironmentID)
				{
#ifdef DISPLAY_CLOSEST_ENVS
					if (SUCCEEDED(s_lpEAXManager->GetEnvironmentName(lID, szEnvName, 256)))
						Com_Printf("Changing to '%s' zone !\n", szEnvName);
#endif
					// Get EAX Preset info.
					if (SUCCEEDED(s_lpEAXManager->GetEnvironmentAttributes(lID, &s_eaxLPCur)))
					{
						// Override
						s_eaxLPCur.flAirAbsorptionHF = 0.0f;

						// Set Environment
						s_eaxSet(&EAXPROPERTYID_EAX40_FXSlot0, EAXREVERB_ALLPARAMETERS,
							NULL, &s_eaxLPCur, sizeof(EAXREVERBPROPERTIES));

						s_EnvironmentID = lID;
					}
				}
			}

			return;
		}

		// Convert Listener position and orientation to left-handed system
		ListPos.fX = listener_pos[0];
		ListPos.fY = listener_pos[1];
		ListPos.fZ = -listener_pos[2];

		ListOri.fX = listener_ori[0];
		ListOri.fY = listener_ori[1];
		ListOri.fZ = -listener_ori[2];

		// Need to find closest s_NumFXSlots (including the Listener's slot)

		if (s_lpEAXManager->GetListenerDynamicAttributes(0, &ListPos, &lID, EMFLAG_LOCKPOSITION) == EM_OK)
		{
			if (lID == -1)
			{
				// Found default environment
				//				Com_Printf( S_COLOR_YELLOW "Listener in default environment - ignoring zone !\n");
				return;
			}

			ReverbData[0].lEnvID = -1;
			ReverbData[0].lApertureNum = -1;
			ReverbData[0].flDist = FLT_MAX;

			ReverbData[1].lEnvID = -1;
			ReverbData[1].lApertureNum = -1;
			ReverbData[1].flDist = FLT_MAX;

			ReverbData[2].lEnvID = lID;
			ReverbData[2].lApertureNum = -1;
			ReverbData[2].flDist = 0.0f;

			for (i = 0; i < s_lNumEnvironments; i++)
			{
				// Ignore Environment id lID as this one will always be used
				if (i != lID)
				{
					flNearest = FLT_MAX;
					lApertureNum = 0; //shut up compile warning

					for (j = 0; j < s_lpEnvTable[i].ulNumApertures; j++)
					{
						EMAperture.fX = s_lpEnvTable[i].Aperture[j].vCenter[0];
						EMAperture.fY = s_lpEnvTable[i].Aperture[j].vCenter[1];
						EMAperture.fZ = s_lpEnvTable[i].Aperture[j].vCenter[2];

						flDistance = CalcDistance(EMAperture, ListPos);

						if (flDistance < flNearest)
						{
							flNearest = flDistance;
							lApertureNum = j;
						}
					}

					// Now have closest point for this Environment - see if this is closer than any others

					if (flNearest < ReverbData[1].flDist)
					{
						if (flNearest < ReverbData[0].flDist)
						{
							ReverbData[1] = ReverbData[0];
							ReverbData[0].flDist = flNearest;
							ReverbData[0].lApertureNum = lApertureNum;
							ReverbData[0].lEnvID = i;
						}
						else
						{
							ReverbData[1].flDist = flNearest;
							ReverbData[1].lApertureNum = lApertureNum;
							ReverbData[1].lEnvID = i;
						}
					}
				}
			}
		}

#ifdef DISPLAY_CLOSEST_ENVS
		char szEnvName1[256] = { 0 };
		char szEnvName2[256] = { 0 };
		char szEnvName3[256] = { 0 };

		s_lpEAXManager->GetEnvironmentName(ReverbData[0].lEnvID, szEnvName1, 256);
		s_lpEAXManager->GetEnvironmentName(ReverbData[1].lEnvID, szEnvName2, 256);
		s_lpEAXManager->GetEnvironmentName(ReverbData[2].lEnvID, szEnvName3, 256);

		Com_Printf("Closest zones are %s, %s (Listener in %s)\n", szEnvName1,
			szEnvName2, szEnvName3);
#endif

		// Mute any reverbs no longer required ...

		for (i = 0; i < s_NumFXSlots; i++)
		{
			if (s_FXSlotInfo[i].lEnvID != -1 && s_FXSlotInfo[i].lEnvID != ReverbData[0].lEnvID && s_FXSlotInfo[i].lEnvID
				!= ReverbData[1].lEnvID
				&& s_FXSlotInfo[i].lEnvID != ReverbData[2].lEnvID)
			{
				// This environment is no longer needed

				// Mute it
				lVolume = -10000;
				if (s_eaxSet(&s_FXSlotInfo[i].FXSlotGuid, EAXFXSLOT_VOLUME, NULL, &lVolume, sizeof(long)) !=
					AL_NO_ERROR)
					OutputDebugString("Failed to Mute FX Slot\n");

				// If any source is sending to this Slot ID then we need to stop them sending to the slot
				for (j = 1; j < s_numChannels; j++)
				{
					if (s_channels[j].lSlotID == i)
					{
						if (s_eaxSet(&EAXPROPERTYID_EAX40_Source, EAXSOURCE_ACTIVEFXSLOTID, s_channels[j].alSource,
							(void*)&EAX_NULL_GUID, sizeof(GUID)) != AL_NO_ERROR)
						{
							OutputDebugString("Failed to set Source ActiveFXSlotID to NULL\n");
						}

						s_channels[j].lSlotID = -1;
					}
				}

				assert(s_FXSlotInfo[i].lEnvID < s_lNumEnvironments && s_FXSlotInfo[i].lEnvID >= 0);
				if (s_FXSlotInfo[i].lEnvID < s_lNumEnvironments && s_FXSlotInfo[i].lEnvID >= 0)
				{
					s_lpEnvTable[s_FXSlotInfo[i].lEnvID].lFXSlotID = -1;
				}
				s_FXSlotInfo[i].lEnvID = -1;
			}
		}

		// Make sure all the reverbs we want are being rendered, if not, find an empty slot
		// and apply appropriate reverb settings
		for (j = 0; j < 3; j++)
		{
			bFound = false;

			for (i = 0; i < s_NumFXSlots; i++)
			{
				if (s_FXSlotInfo[i].lEnvID == ReverbData[j].lEnvID)
				{
					bFound = true;
					break;
				}
			}

			if (!bFound)
			{
				// Find the first available slot and use that one
				for (i = 0; i < s_NumFXSlots; i++)
				{
					if (s_FXSlotInfo[i].lEnvID == -1)
					{
						// Found slot

						// load reverb here

						// Retrieve reverb properties from EAX Manager
						if (s_lpEAXManager->GetEnvironmentAttributes(ReverbData[j].lEnvID, &Reverb) == EM_OK)
						{
							// Override Air Absorption HF
							Reverb.flAirAbsorptionHF = 0.0f;

							s_eaxSet(&s_FXSlotInfo[i].FXSlotGuid, EAXREVERB_ALLPARAMETERS, NULL, &Reverb,
								sizeof(EAXREVERBPROPERTIES));

							// See if any Sources are in this environment, if they are, enable their sends
							ch = s_channels + 1;
							for (k = 1; k < s_numChannels; k++, ch++)
							{
								if (ch->fixed_origin)
								{
									// Converting from Quake -> DS3D (for EAGLE) ... swap Y and Z
									EMSourcePoint.fX = ch->origin[0];
									EMSourcePoint.fY = ch->origin[2];
									EMSourcePoint.fZ = ch->origin[1];
								}
								else
								{
									if (ch->entnum == listener_number)
									{
										// Source at same position as listener
										// Probably won't be any Occlusion / Obstruction effect -- unless the listener is underwater
										// Converting from Open AL -> DS3D (for EAGLE) ... invert Z
										EMSourcePoint.fX = listener_pos[0];
										EMSourcePoint.fY = listener_pos[1];
										EMSourcePoint.fZ = -listener_pos[2];
									}
									else
									{
										// Get position of Entity
										// Converting from Quake -> DS3D (for EAGLE) ... swap Y and Z
										EMSourcePoint.fX = loopSounds[ch->entnum].origin[0];
										EMSourcePoint.fY = loopSounds[ch->entnum].origin[2];
										EMSourcePoint.fZ = loopSounds[ch->entnum].origin[1];
									}
								}

								// Get Source Environment point
								if (s_lpEAXManager->GetListenerDynamicAttributes(0, &EMSourcePoint, &lSourceID, 0) !=
									EM_OK)
									OutputDebugString("Failed to get environment zone for Source\n");

								if (lSourceID == i)
								{
									if (s_eaxSet(&EAXPROPERTYID_EAX40_Source, EAXSOURCE_ACTIVEFXSLOTID, ch->alSource,
										static_cast<void*>(&s_FXSlotInfo[i].FXSlotGuid),
										sizeof(GUID)) != AL_NO_ERROR)
									{
										OutputDebugString("Failed to set Source ActiveFXSlotID to new environment\n");
									}

									ch->lSlotID = i;
								}
							}

							assert(ReverbData[j].lEnvID < s_lNumEnvironments && ReverbData[j].lEnvID >= 0);
							if (ReverbData[j].lEnvID < s_lNumEnvironments && ReverbData[j].lEnvID >= 0)
							{
								s_FXSlotInfo[i].lEnvID = ReverbData[j].lEnvID;
								s_lpEnvTable[ReverbData[j].lEnvID].lFXSlotID = i;
							}

							break;
						}
					}
				}
			}
		}

		// Make sure Primary FX Slot ID is set correctly
		if (s_EnvironmentID != ReverbData[2].lEnvID)
		{
			s_eaxSet(&EAXPROPERTYID_EAX40_Context, EAXCONTEXT_PRIMARYFXSLOTID, NULL,
				&s_FXSlotInfo[s_lpEnvTable[ReverbData[2].lEnvID].lFXSlotID].FXSlotGuid, sizeof(GUID));
			s_EnvironmentID = ReverbData[2].lEnvID;
		}

		// Have right reverbs loaded ... now to pan them and adjust volume

		// We need to rotate the vector from the Listener to the reverb Aperture by minus the listener
		// orientation

		// Need dot product of Listener Orientation and the straight ahead vector (0, 0, 1)

		// Since both vectors are already normalized, and two terms cancel out (0's), the angle
		// is the arc cosine of the z component of the Listener Orientation

		float flTheta = acos(ListOri.fZ);

		// If the Listener Orientation is to the left of straight ahead, then invert the angle
		if (ListOri.fX < 0)
			flTheta = -flTheta;

		float flSin = sin(-flTheta);
		float flCos = cos(-flTheta);

		for (i = 0; i < Q_min(s_NumFXSlots, s_lNumEnvironments); i++)
		{
			EAXVECTOR LR{};
			if (s_FXSlotInfo[i].lEnvID == s_EnvironmentID)
			{
				// Listener's environment

				// Find the closest Aperture in *this* environment

				flNearest = FLT_MAX;
				lApertureNum = 0; //shut up compile warning

				for (j = 0; j < s_lpEnvTable[s_EnvironmentID].ulNumApertures; j++)
				{
					EMAperture.fX = s_lpEnvTable[s_EnvironmentID].Aperture[j].vCenter[0];
					EMAperture.fY = s_lpEnvTable[s_EnvironmentID].Aperture[j].vCenter[1];
					EMAperture.fZ = s_lpEnvTable[s_EnvironmentID].Aperture[j].vCenter[2];

					flDistance = CalcDistance(EMAperture, ListPos);

					if (flDistance < flNearest)
					{
						flNearest = flDistance;
						lApertureNum = j;
					}
				}

				// Have closest environment, work out pan vector direction

				LR.x = s_lpEnvTable[s_EnvironmentID].Aperture[lApertureNum].vCenter[0] - ListPos.fX;
				LR.y = s_lpEnvTable[s_EnvironmentID].Aperture[lApertureNum].vCenter[1] - ListPos.fY;
				LR.z = s_lpEnvTable[s_EnvironmentID].Aperture[lApertureNum].vCenter[2] - ListPos.fZ;

				Pan.x = LR.x * flCos + LR.z * flSin;
				Pan.y = 0.0f;
				Pan.z = LR.x * -flSin + LR.z * flCos;

				Normalize(&Pan);

				// Adjust magnitude ...

				// Magnitude is based on the angle subtended by the aperture, so compute the angle between
				// the vector from the Listener to Pos1 of the aperture, and the vector from the
				// Listener to Pos2 of the aperture.

				LP1.x = s_lpEnvTable[s_EnvironmentID].Aperture[lApertureNum].vPos1[0] - ListPos.fX;
				LP1.y = s_lpEnvTable[s_EnvironmentID].Aperture[lApertureNum].vPos1[1] - ListPos.fY;
				LP1.z = s_lpEnvTable[s_EnvironmentID].Aperture[lApertureNum].vPos1[2] - ListPos.fZ;

				LP2.x = s_lpEnvTable[s_EnvironmentID].Aperture[lApertureNum].vPos2[0] - ListPos.fX;
				LP2.y = s_lpEnvTable[s_EnvironmentID].Aperture[lApertureNum].vPos2[1] - ListPos.fY;
				LP2.z = s_lpEnvTable[s_EnvironmentID].Aperture[lApertureNum].vPos2[2] - ListPos.fZ;

				Normalize(&LP1);
				Normalize(&LP2);

				float flGamma = acos(LP1.x * LP2.x + LP1.y * LP2.y + LP1.z * LP2.z);

				// We want opposite magnitude (because we are 'in' this environment)
				float flMagnitude = 1.0f - 2.0f * sin(flGamma / 2.0f) / flGamma;

				// Negative (because pan should be 180 degrees)
				Pan.x *= -flMagnitude;
				Pan.y *= -flMagnitude;
				Pan.z *= -flMagnitude;

				if (s_eaxSet(&s_FXSlotInfo[i].FXSlotGuid, EAXREVERB_REVERBPAN, NULL, &Pan, sizeof(EAXVECTOR)) !=
					AL_NO_ERROR)
					OutputDebugString("Failed to set Listener Reverb Pan\n");

				if (s_eaxSet(&s_FXSlotInfo[i].FXSlotGuid, EAXREVERB_REFLECTIONSPAN, NULL, &Pan, sizeof(EAXVECTOR)) !=
					AL_NO_ERROR)
					OutputDebugString("Failed to set Listener Reflections Pan\n");
			}
			else
			{
				// Find out which Reverb this is
				if (ReverbData[0].lEnvID == s_FXSlotInfo[i].lEnvID)
					k = 0;
				else
					k = 1;

				LR.x = s_lpEnvTable[ReverbData[k].lEnvID].Aperture[ReverbData[k].lApertureNum].vCenter[0] - ListPos.fX;
				LR.y = s_lpEnvTable[ReverbData[k].lEnvID].Aperture[ReverbData[k].lApertureNum].vCenter[1] - ListPos.fY;
				LR.z = s_lpEnvTable[ReverbData[k].lEnvID].Aperture[ReverbData[k].lApertureNum].vCenter[2] - ListPos.fZ;

				// Rotate the vector

				Pan.x = LR.x * flCos + LR.z * flSin;
				Pan.y = 0.0f;
				Pan.z = LR.x * -flSin + LR.z * flCos;

				Normalize(&Pan);

				// Adjust magnitude ...

				// Magnitude is based on the angle subtended by the aperture, so compute the angle between
				// the vector from the Listener to Pos1 of the aperture, and the vector from the
				// Listener to Pos2 of the aperture.

				LP1.x = s_lpEnvTable[ReverbData[k].lEnvID].Aperture[ReverbData[k].lApertureNum].vPos1[0] - ListPos.fX;
				LP1.y = s_lpEnvTable[ReverbData[k].lEnvID].Aperture[ReverbData[k].lApertureNum].vPos1[1] - ListPos.fY;
				LP1.z = s_lpEnvTable[ReverbData[k].lEnvID].Aperture[ReverbData[k].lApertureNum].vPos1[2] - ListPos.fZ;

				LP2.x = s_lpEnvTable[ReverbData[k].lEnvID].Aperture[ReverbData[k].lApertureNum].vPos2[0] - ListPos.fX;
				LP2.y = s_lpEnvTable[ReverbData[k].lEnvID].Aperture[ReverbData[k].lApertureNum].vPos2[1] - ListPos.fY;
				LP2.z = s_lpEnvTable[ReverbData[k].lEnvID].Aperture[ReverbData[k].lApertureNum].vPos2[2] - ListPos.fZ;

				Normalize(&LP1);
				Normalize(&LP2);

				float flGamma = acos(LP1.x * LP2.x + LP1.y * LP2.y + LP1.z * LP2.z);
				float flMagnitude = 2.0f * sin(flGamma / 2.0f) / flGamma;

				Pan.x *= flMagnitude;
				Pan.y *= flMagnitude;
				Pan.z *= flMagnitude;

				if (s_eaxSet(&s_FXSlotInfo[i].FXSlotGuid, EAXREVERB_REVERBPAN, NULL, &Pan, sizeof(EAXVECTOR)) !=
					AL_NO_ERROR)
					OutputDebugString("Failed to set Reverb Pan\n");

				if (s_eaxSet(&s_FXSlotInfo[i].FXSlotGuid, EAXREVERB_REFLECTIONSPAN, NULL, &Pan, sizeof(EAXVECTOR)) !=
					AL_NO_ERROR)
					OutputDebugString("Failed to set Reflections Pan\n");
			}
		}

		lVolume = 0;
		for (i = 0; i < s_NumFXSlots; i++)
		{
			if (s_eaxSet(&s_FXSlotInfo[i].FXSlotGuid, EAXFXSLOT_VOLUME, NULL, &lVolume, sizeof(long)) != AL_NO_ERROR)
				OutputDebugString("Failed to set FX Slot Volume to 0\n");
		}
	}
}

/*
	Updates the EAX Buffer related effects on the given Source
*/
static void UpdateEAXBuffer(channel_t* ch)
{
	EMPOINT EMSourcePoint{};
	EMPOINT EMVirtualSourcePoint;
	EAXOBSTRUCTIONPROPERTIES eaxOBProp{};
	EAXOCCLUSIONPROPERTIES eaxOCProp{};
	long lSourceID;

	// If EAX Manager is not initialized, or there is no EAX support, or the listener
	// is underwater, return
	if (!s_lpEAXManager || !s_bEAX || s_bInWater)
		return;

	// Set Occlusion Direct Ratio to the default value (it won't get set by the current version of
	// EAX Manager)
	eaxOCProp.flOcclusionDirectRatio = EAXSOURCE_DEFAULTOCCLUSIONDIRECTRATIO;

	// Convert Source co-ordinate to left-handed system
	if (ch->fixed_origin)
	{
		// Converting from Quake -> DS3D (for EAGLE) ... swap Y and Z
		EMSourcePoint.fX = ch->origin[0];
		EMSourcePoint.fY = ch->origin[2];
		EMSourcePoint.fZ = ch->origin[1];
	}
	else
	{
		if (ch->entnum == listener_number)
		{
			// Source at same position as listener
			// Probably won't be any Occlusion / Obstruction effect -- unless the listener is underwater
			// Converting from Open AL -> DS3D (for EAGLE) ... invert Z
			EMSourcePoint.fX = listener_pos[0];
			EMSourcePoint.fY = listener_pos[1];
			EMSourcePoint.fZ = -listener_pos[2];
		}
		else
		{
			// Get position of Entity
			// Converting from Quake -> DS3D (for EAGLE) ... swap Y and Z
			if (ch->bLooping)
			{
				EMSourcePoint.fX = loopSounds[ch->entnum].origin[0];
				EMSourcePoint.fY = loopSounds[ch->entnum].origin[2];
				EMSourcePoint.fZ = loopSounds[ch->entnum].origin[1];
			}
			else
			{
				EMSourcePoint.fX = s_entityPosition[ch->entnum][0];
				EMSourcePoint.fY = s_entityPosition[ch->entnum][2];
				EMSourcePoint.fZ = s_entityPosition[ch->entnum][1];
			}
		}
	}

	long lExclusion;

	// Just determine what environment the source is in
	if (s_lpEAXManager->GetListenerDynamicAttributes(0, &EMSourcePoint, &lSourceID, 0) == EM_OK)
	{
		// See if a Slot is rendering this environment
		for (int i = 0; i < s_NumFXSlots; i++)
		{
			if (s_FXSlotInfo[i].lEnvID == lSourceID)
			{
				// If the Source is not sending to this slot, then enable the send now
				if (ch->lSlotID != i)
				{
					// Set this
					if (s_eaxSet(&EAXPROPERTYID_EAX40_Source, EAXSOURCE_ACTIVEFXSLOTID, ch->alSource,
						&s_FXSlotInfo[i].FXSlotGuid, sizeof(GUID)) != AL_NO_ERROR)
						OutputDebugString("UpdateEAXBuffer = failed to set ActiveFXSlotID\n");

					ch->lSlotID = i;
				}

				break;
			}
		}
	}
	else
	{
		OutputDebugString("UpdateEAXBuffer::Failed to get Source environment zone\n");
	}

	// Add some Exclusion to sounds that are not located in the Listener's environment
	if (s_FXSlotInfo[ch->lSlotID].lEnvID == s_EnvironmentID)
	{
		lExclusion = 0;
		if (s_eaxSet(&EAXPROPERTYID_EAX40_Source, EAXSOURCE_EXCLUSION, ch->alSource, &lExclusion, sizeof(long)) !=
			AL_NO_ERROR)
			OutputDebugString("UpdateEAXBuffer : Failed to set exclusion to 0\n");
	}
	else
	{
		lExclusion = -1000;
		if (s_eaxSet(&EAXPROPERTYID_EAX40_Source, EAXSOURCE_EXCLUSION, ch->alSource, &lExclusion, sizeof(long)) !=
			AL_NO_ERROR)
			OutputDebugString("UpdateEAXBuffer : Failed to set exclusion to -1000\n");
	}

	if (ch->entchannel == CHAN_VOICE || ch->entchannel == CHAN_VOICE_ATTEN || ch->entchannel == CHAN_VOICE_GLOBAL)
	{
		// Remove any Occlusion + Obstruction
		eaxOBProp.lObstruction = EAXSOURCE_DEFAULTOBSTRUCTION;
		eaxOBProp.flObstructionLFRatio = EAXSOURCE_DEFAULTOBSTRUCTIONLFRATIO;

		eaxOCProp.lOcclusion = EAXSOURCE_DEFAULTOCCLUSION;
		eaxOCProp.flOcclusionLFRatio = EAXSOURCE_DEFAULTOCCLUSIONLFRATIO;
		eaxOCProp.flOcclusionRoomRatio = EAXSOURCE_DEFAULTOCCLUSIONROOMRATIO;
		eaxOCProp.flOcclusionDirectRatio = EAXSOURCE_DEFAULTOCCLUSIONDIRECTRATIO;

		s_eaxSet(&EAXPROPERTYID_EAX40_Source, EAXSOURCE_OBSTRUCTIONPARAMETERS,
			ch->alSource, &eaxOBProp, sizeof(EAXOBSTRUCTIONPROPERTIES));

		s_eaxSet(&EAXPROPERTYID_EAX40_Source, EAXSOURCE_OCCLUSIONPARAMETERS,
			ch->alSource, &eaxOCProp, sizeof(EAXOCCLUSIONPROPERTIES));
	}
	else
	{
		// Check for Occlusion + Obstruction
		const HRESULT hr = s_lpEAXManager->GetSourceDynamicAttributes(0, &EMSourcePoint, &eaxOBProp.lObstruction,
			&eaxOBProp.flObstructionLFRatio,
			&eaxOCProp.lOcclusion,
			&eaxOCProp.flOcclusionLFRatio,
			&eaxOCProp.flOcclusionRoomRatio,
			&EMVirtualSourcePoint,
			0);
		if (hr == EM_OK)
		{
			// Set EAX effect !
			s_eaxSet(&EAXPROPERTYID_EAX40_Source, EAXSOURCE_OBSTRUCTIONPARAMETERS,
				ch->alSource, &eaxOBProp, sizeof(EAXOBSTRUCTIONPROPERTIES));

			s_eaxSet(&EAXPROPERTYID_EAX40_Source, EAXSOURCE_OCCLUSIONPARAMETERS,
				ch->alSource, &eaxOCProp, sizeof(EAXOCCLUSIONPROPERTIES));
		}
	}
}

float CalcDistance(const EMPOINT A, const EMPOINT B)
{
	return sqrt(sqr(A.fX - B.fX) + sqr(A.fY - B.fY) + sqr(A.fZ - B.fZ));
}
#endif
#else
#ifdef USE_OPENAL
/****************************************************************************************************\
*
*	EAX Related
*
\****************************************************************************************************/

/*
	Initialize the EAX Manager
*/
void InitEAXManager()
{
	EAXFXSLOTPROPERTIES FXSlotProp{};
	GUID Effect{};

	s_bEALFileLoaded = false;

	// Check for EAX 4.0 support
	s_bEAX = alIsExtensionPresent((ALubyte*)"EAX4.0");

	if (s_bEAX)
	{
		Com_Printf("Found EAX 4.0 native support\n");
	}
	else
	{
		// Support for EAXUnified (automatic translation of EAX 4.0 calls into EAX 3.0)
		if (alIsExtensionPresent((ALubyte*)"EAX3.0") && alIsExtensionPresent((ALubyte*)"EAX4.0Emulated"))
		{
			s_bEAX = AL_TRUE;
			Com_Printf("Found EAX 4.0 EMULATION support\n");
		}
	}

	if (s_bEAX)
	{
		s_eaxSet = static_cast<EAXSet>(alGetProcAddress((ALubyte*)"EAXSet"));
		if (s_eaxSet == nullptr)
			s_bEAX = false;
		s_eaxGet = static_cast<EAXGet>(alGetProcAddress((ALubyte*)"EAXGet"));
		if (s_eaxGet == nullptr)
			s_bEAX = false;
	}

	// If we have detected EAX support, then try and load the EAX Manager DLL
	if (s_bEAX)
	{
		s_hEAXManInst = LoadLibrary("EAXMan.dll");
		if (s_hEAXManInst)
		{
			const auto lpEAXManagerCreateFn = (LPEAXMANAGERCREATE)GetProcAddress(s_hEAXManInst, "EaxManagerCreate");
			if (lpEAXManagerCreateFn)
			{
				if (lpEAXManagerCreateFn(&s_lpEAXManager) == EM_OK)
				{
					int i;
					GUID FXSlotGuids[4]{};
					// Configure our EAX 4.0 Effect Slots

					s_NumFXSlots = 0;
					for (i = 0; i < EAX_MAX_FXSLOTS; i++)
					{
						s_FXSlotInfo[i].FXSlotGuid = EAX_NULL_GUID;
						s_FXSlotInfo[i].lEnvID = -1;
					}

					FXSlotGuids[0] = EAXPROPERTYID_EAX40_FXSlot0;
					FXSlotGuids[1] = EAXPROPERTYID_EAX40_FXSlot1;
					FXSlotGuids[2] = EAXPROPERTYID_EAX40_FXSlot2;
					FXSlotGuids[3] = EAXPROPERTYID_EAX40_FXSlot3;

					// For each effect slot, try and load a reverb and lock the slot
					FXSlotProp.guidLoadEffect = EAX_REVERB_EFFECT;
					FXSlotProp.lVolume = 0;
					FXSlotProp.lLock = EAXFXSLOT_LOCKED;
					FXSlotProp.ulFlags = EAXFXSLOTFLAGS_ENVIRONMENT;

					for (i = 0; i < EAX_MAX_FXSLOTS; i++)
					{
						if (s_eaxSet(&FXSlotGuids[i], EAXFXSLOT_ALLPARAMETERS, NULL, &FXSlotProp,
							sizeof(EAXFXSLOTPROPERTIES)) == AL_NO_ERROR)
						{
							// We can use this slot
							s_FXSlotInfo[s_NumFXSlots].FXSlotGuid = FXSlotGuids[i];
							s_NumFXSlots++;
						}
						else
						{
							// If this slot already contains a reverb, then we will use it anyway (Slot 0 will
							// be in this category).  (It probably means that Slot 0 is locked)
							if (s_eaxGet(&FXSlotGuids[i], EAXFXSLOT_LOADEFFECT, NULL, &Effect, sizeof(GUID)) ==
								AL_NO_ERROR)
							{
								if (Effect == EAX_REVERB_EFFECT)
								{
									// We can use this slot
									// Make sure the environment flag is on
									s_eaxSet(&FXSlotGuids[i], EAXFXSLOT_FLAGS, NULL, &FXSlotProp.ulFlags,
										sizeof(unsigned long));
									s_FXSlotInfo[s_NumFXSlots].FXSlotGuid = FXSlotGuids[i];
									s_NumFXSlots++;
								}
							}
						}
					}

					return;
				}
			}
		}
	}

	// If the EAXManager library was loaded (and there was a problem), then unload it
	if (s_hEAXManInst)
	{
		FreeLibrary(s_hEAXManInst);
		s_hEAXManInst = nullptr;
	}

	s_lpEAXManager = nullptr;
	s_bEAX = false;
}

/*
	Release the EAX Manager
*/
void ReleaseEAXManager()
{
	s_bEAX = false;

	UnloadEALFile();

	if (s_lpEAXManager)
	{
		s_lpEAXManager->Release();
		s_lpEAXManager = nullptr;
	}
	if (s_hEAXManInst)
	{
		FreeLibrary(s_hEAXManInst);
		s_hEAXManInst = nullptr;
	}
}

/*
	Try to load the given .eal file
*/
bool LoadEALFile(char* szEALFilename)
{
	char* ealData = nullptr;
	long lID, lEnvID;
	EMPOINT EMPoint;
	long lNumInst, lNumInstA, lNumInstB;
	bool bLoaded = false;

	if (!s_lpEAXManager || !s_bEAX)
		return false;

	if (strstr(szEALFilename, "nomap"))
		return false;

	s_EnvironmentID = 0xFFFFFFFF;

	// Assume there is no aperture information in the .eal file
	s_lpEnvTable = nullptr;

	// Load EAL file from PAK file
	const int result = FS_ReadFile(szEALFilename, (void**)&ealData);

	if (ealData && result != -1)
	{
		const HRESULT hr = s_lpEAXManager->LoadDataSet(ealData, EMFLAG_LOADFROMMEMORY);

		// Unload EAL file
		FS_FreeFile(ealData);

		if (hr == EM_OK)
		{
			Com_DPrintf("Loaded %s by Quake loader\n", szEALFilename);
			bLoaded = true;
		}
	}
	else
	{
		char szFullEALFilename[MAX_QPATH];
		// Failed to load via Quake loader, try manually
		Com_sprintf(szFullEALFilename, MAX_QPATH, "base/%s", szEALFilename);
		if (SUCCEEDED(s_lpEAXManager->LoadDataSet(szFullEALFilename, 0)))
		{
			Com_DPrintf("Loaded %s by EAXManager\n", szEALFilename);
			bLoaded = true;
		}
	}

	if (bLoaded)
	{
		bool bValid = true;
		char szAperture[128];
		long i;
		// For a valid eal file ... need to find 'Center' tag, record num of instances,  and then find
		// the right number of instances of 'Aperture0a' and 'Aperture0b'.

		if (s_lpEAXManager->GetSourceID("Center", &lID) == EM_OK)
		{
			if (s_lpEAXManager->GetSourceNumInstances(lID, &s_lNumEnvironments) == EM_OK)
			{
				if (s_lpEAXManager->GetSourceID("Aperture0a", &lID) == EM_OK)
				{
					if (s_lpEAXManager->GetSourceNumInstances(lID, &lNumInst) == EM_OK)
					{
						if (lNumInst == s_lNumEnvironments)
						{
							if (s_lpEAXManager->GetSourceID("Aperture0b", &lID) == EM_OK)
							{
								if (s_lpEAXManager->GetSourceNumInstances(lID, &lNumInst) == EM_OK)
								{
									if (lNumInst == s_lNumEnvironments)
									{
										// Check equal numbers of ApertureXa and ApertureXb
										i = 1;
										while (true)
										{
											lNumInstA = lNumInstB = 0;

											sprintf(szAperture, "Aperture%da", i);
											if (s_lpEAXManager->GetSourceID(szAperture, &lID) == EM_OK && s_lpEAXManager
												->GetSourceNumInstances(lID, &lNumInstA) == EM_OK)
											{
												sprintf(szAperture, "Aperture%db", i);
												s_lpEAXManager->GetSourceID(szAperture, &lID);
												s_lpEAXManager->GetSourceNumInstances(lID, &lNumInstB);

												if (lNumInstA != lNumInstB)
												{
													Com_DPrintf(
														S_COLOR_YELLOW
														"Invalid EAL file - %d Aperture%da tags, and %d Aperture%db tags\n",
														lNumInstA, i, lNumInstB, i);
													bValid = false;
												}
											}
											else
											{
												break;
											}

											i++;
										}

										if (bValid)
										{
											s_lpEnvTable = static_cast<LPENVTABLE>(Z_Malloc(
												s_lNumEnvironments * sizeof(ENVTABLE), TAG_GENERAL, qtrue));
										}
									}
									else
										Com_DPrintf(
											S_COLOR_YELLOW
											"Invalid EAL File - expected %d instances of Aperture0b, found %d\n",
											s_lNumEnvironments, lNumInst);
								}
								else
									Com_DPrintf(S_COLOR_YELLOW "EAXManager- failed GetSourceNumInstances()\n");
							}
							else
								Com_DPrintf(
									S_COLOR_YELLOW "Invalid EAL File - no instances of 'Aperture0b' source-tag\n");
						}
						else
							Com_DPrintf(
								S_COLOR_YELLOW
								"Invalid EAL File - found %d instances of the 'Center' tag, but only %d instances of 'Aperture0a'\n",
								s_lNumEnvironments, lNumInst);
					}
					else
						Com_DPrintf(S_COLOR_YELLOW "EAXManager- failed GetSourceNumInstances()\n");
				}
				else
					Com_DPrintf(S_COLOR_YELLOW "Invalid EAL File - no instances of 'Aperture0a' source-tag\n");
			}
			else
				Com_DPrintf(S_COLOR_YELLOW "EAXManager- failed GetSourceNumInstances()\n");
		}
		else
			Com_DPrintf(S_COLOR_YELLOW "Invalid EAL File - no instances of 'Center' source-tag\n");

		if (s_lpEnvTable)
		{
			long j;
			i = 0;
			while (true)
			{
				char szString[256];
				sprintf(szAperture, "Aperture%da", i);
				if (s_lpEAXManager->GetSourceID(szAperture, &lID) == EM_OK)
				{
					if (s_lpEAXManager->GetSourceNumInstances(lID, &lNumInst) == EM_OK)
					{
						for (j = 0; j < s_lNumEnvironments; j++)
						{
							s_lpEnvTable[j].bUsed = false;
						}

						for (j = 0; j < lNumInst; j++)
						{
							if (s_lpEAXManager->GetSourceInstancePos(lID, j, &EMPoint) == EM_OK)
							{
								if (s_lpEAXManager->GetListenerDynamicAttributes(0, &EMPoint, &lEnvID, 0) == EM_OK)
								{
									if (lEnvID >= 0 && lEnvID < s_lNumEnvironments)
									{
										if (!s_lpEnvTable[lEnvID].bUsed)
										{
											s_lpEnvTable[lEnvID].bUsed = true;
											s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].vPos1[0]
												= EMPoint.fX;
											s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].vPos1[1]
												= EMPoint.fY;
											s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].vPos1[2]
												= EMPoint.fZ;
										}
										else
										{
											s_lpEAXManager->GetEnvironmentName(lEnvID, szString, 256);
											Com_DPrintf(
												S_COLOR_YELLOW
												"Found more than one occurance of Aperture%da in %s sub-space\n", i,
												szString);
											Com_DPrintf(
												S_COLOR_YELLOW "One tag at %.3f,%.3f,%.3f, other at %.3f,%.3f,%.3f\n",
												EMPoint.fX, EMPoint.fY, EMPoint.fZ,
												s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].vPos1
												[0], s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].
												vPos1[1],
												s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].vPos1
												[2]);
											bValid = false;
										}
									}
									else
									{
										if (lEnvID == -1)
											Com_DPrintf(
												S_COLOR_YELLOW
												"%s (%.3f,%.3f,%.3f) in Default Environment - please remove\n",
												szAperture, EMPoint.fX, EMPoint.fY, EMPoint.fZ);
										else
											Com_DPrintf(
												S_COLOR_YELLOW
												"Detected more reverb presets than zones - please delete unused presets\n");
										bValid = false;
									}
								}
							}
						}
					}
				}
				else
				{
					break;
				}

				if (bValid)
				{
					sprintf(szAperture, "Aperture%db", i);
					if (s_lpEAXManager->GetSourceID(szAperture, &lID) == EM_OK)
					{
						if (s_lpEAXManager->GetSourceNumInstances(lID, &lNumInst) == EM_OK)
						{
							for (j = 0; j < s_lNumEnvironments; j++)
							{
								s_lpEnvTable[j].bUsed = false;
							}

							for (j = 0; j < lNumInst; j++)
							{
								if (s_lpEAXManager->GetSourceInstancePos(lID, j, &EMPoint) == EM_OK)
								{
									if (s_lpEAXManager->GetListenerDynamicAttributes(0, &EMPoint, &lEnvID, 0) == EM_OK)
									{
										if (lEnvID >= 0 && lEnvID < s_lNumEnvironments)
										{
											if (!s_lpEnvTable[lEnvID].bUsed)
											{
												s_lpEnvTable[lEnvID].bUsed = true;
												s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].vPos2
													[0] = EMPoint.fX;
												s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].vPos2
													[1] = EMPoint.fY;
												s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].vPos2
													[2] = EMPoint.fZ;
											}
											else
											{
												s_lpEAXManager->GetEnvironmentName(lEnvID, szString, 256);
												Com_DPrintf(
													S_COLOR_YELLOW
													"Found more than one occurance of Aperture%db in %s sub-space\n", i,
													szString);
												bValid = false;
											}

											// Calculate center position of aperture (average of 2 points)

											s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].vCenter[
												0] =
												(s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].
													vPos1[0] +
													s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].
													vPos2[0]) / 2;

												s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].vCenter[
													1] =
													(s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].
														vPos1[1] +
														s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].
														vPos2[1]) / 2;

													s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].vCenter[
														2] =
														(s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].
															vPos1[2] +
															s_lpEnvTable[lEnvID].Aperture[s_lpEnvTable[lEnvID].ulNumApertures].
															vPos2[2]) / 2;

														s_lpEnvTable[lEnvID].ulNumApertures++;
										}
										else
										{
											if (lEnvID == -1)
												Com_DPrintf(
													S_COLOR_YELLOW
													"%s (%.3f,%.3f,%.3f) in Default Environment - please remove\n",
													szAperture, EMPoint.fX, EMPoint.fY, EMPoint.fZ);
											else
												Com_DPrintf(
													S_COLOR_YELLOW
													"Detected more reverb presets than zones - please delete unused presets\n");
											bValid = false;
										}
									}
								}
							}
						}
					}
				}

				if (!bValid)
				{
					// Found a problem
					Com_DPrintf(S_COLOR_YELLOW "EAX legacy behaviour invoked (one reverb)\n");

					Z_Free(s_lpEnvTable);
					s_lpEnvTable = nullptr;
					break;
				}

				i++;
			}
		}
		else
		{
			Com_DPrintf(S_COLOR_YELLOW "EAX legacy behaviour invoked (one reverb)\n");
		}

		return true;
	}

	Com_DPrintf(S_COLOR_YELLOW "Failed to load %s\n", szEALFilename);
	return false;
}

/*
	Unload current .eal file
*/
void UnloadEALFile()
{
	if (!s_lpEAXManager || !s_bEAX)
		return;

	s_bEALFileLoaded = false;

	if (s_lpEnvTable)
	{
		Z_Free(s_lpEnvTable);
		s_lpEnvTable = nullptr;
	}
}

/*
	Updates the current EAX Reverb setting, based on the location of the listener
*/
void UpdateEAXListener()
{
	EMPOINT ListPos{};
	EMPOINT EMSourcePoint{};
	long lID, lSourceID;
	EAXREVERBPROPERTIES Reverb;
	long lVolume;
	long lCurTime;
	EAXVECTOR LP1{}, LP2{}, Pan{};
#ifdef DISPLAY_CLOSEST_ENVS
	char szEnvName[256];
#endif

	if (!s_lpEAXManager || !s_bEAX)
		return;

	lCurTime = timeGetTime();

	if (s_lLastEnvUpdate + ENV_UPDATE_RATE < lCurTime)
	{
		REVERBDATA ReverbData[3]{};
		channel_t* ch;
		bool bFound;
		float flNearest;
		float flDistance;
		int k;
		int j;
		int i;
		long lApertureNum;
		EMPOINT EMAperture{};
		EMPOINT ListOri{};
		// Update closest reverbs
		s_lLastEnvUpdate = lCurTime;

		// No panning information in .eal file, or we only have 1 FX Slot to use, revert to legacy
		// behaviour (i.e only one reverb)
		if (!s_lpEnvTable || s_NumFXSlots == 1)
		{
			// Convert Listener co-ordinate to left-handed system
			ListPos.fX = listener_pos[0];
			ListPos.fY = listener_pos[1];
			ListPos.fZ = -listener_pos[2];

			if (SUCCEEDED(s_lpEAXManager->GetListenerDynamicAttributes(0, &ListPos, &lID, EMFLAG_LOCKPOSITION)))
			{
				if (lID != s_EnvironmentID)
				{
#ifdef DISPLAY_CLOSEST_ENVS
					if (SUCCEEDED(s_lpEAXManager->GetEnvironmentName(lID, szEnvName, 256)))
						Com_Printf("Changing to '%s' zone !\n", szEnvName);
#endif
					// Get EAX Preset info.
					if (SUCCEEDED(s_lpEAXManager->GetEnvironmentAttributes(lID, &s_eaxLPCur)))
					{
						// Override
						s_eaxLPCur.flAirAbsorptionHF = 0.0f;

						// Set Environment
						s_eaxSet(&EAXPROPERTYID_EAX40_FXSlot0, EAXREVERB_ALLPARAMETERS,
							NULL, &s_eaxLPCur, sizeof(EAXREVERBPROPERTIES));

						s_EnvironmentID = lID;
					}
				}
			}

			return;
		}

		// Convert Listener position and orientation to left-handed system
		ListPos.fX = listener_pos[0];
		ListPos.fY = listener_pos[1];
		ListPos.fZ = -listener_pos[2];

		ListOri.fX = listener_ori[0];
		ListOri.fY = listener_ori[1];
		ListOri.fZ = -listener_ori[2];

		// Need to find closest s_NumFXSlots (including the Listener's slot)

		if (s_lpEAXManager->GetListenerDynamicAttributes(0, &ListPos, &lID, EMFLAG_LOCKPOSITION) == EM_OK)
		{
			if (lID == -1)
			{
				// Found default environment
				//				Com_Printf( S_COLOR_YELLOW "Listener in default environment - ignoring zone !\n");
				return;
			}

			ReverbData[0].lEnvID = -1;
			ReverbData[0].lApertureNum = -1;
			ReverbData[0].flDist = FLT_MAX;

			ReverbData[1].lEnvID = -1;
			ReverbData[1].lApertureNum = -1;
			ReverbData[1].flDist = FLT_MAX;

			ReverbData[2].lEnvID = lID;
			ReverbData[2].lApertureNum = -1;
			ReverbData[2].flDist = 0.0f;

			for (i = 0; i < s_lNumEnvironments; i++)
			{
				// Ignore Environment id lID as this one will always be used
				if (i != lID)
				{
					flNearest = FLT_MAX;
					lApertureNum = 0; //shut up compile warning

					for (j = 0; j < s_lpEnvTable[i].ulNumApertures; j++)
					{
						EMAperture.fX = s_lpEnvTable[i].Aperture[j].vCenter[0];
						EMAperture.fY = s_lpEnvTable[i].Aperture[j].vCenter[1];
						EMAperture.fZ = s_lpEnvTable[i].Aperture[j].vCenter[2];

						flDistance = CalcDistance(EMAperture, ListPos);

						if (flDistance < flNearest)
						{
							flNearest = flDistance;
							lApertureNum = j;
						}
					}

					// Now have closest point for this Environment - see if this is closer than any others

					if (flNearest < ReverbData[1].flDist)
					{
						if (flNearest < ReverbData[0].flDist)
						{
							ReverbData[1] = ReverbData[0];
							ReverbData[0].flDist = flNearest;
							ReverbData[0].lApertureNum = lApertureNum;
							ReverbData[0].lEnvID = i;
						}
						else
						{
							ReverbData[1].flDist = flNearest;
							ReverbData[1].lApertureNum = lApertureNum;
							ReverbData[1].lEnvID = i;
						}
					}
				}
			}
		}

#ifdef DISPLAY_CLOSEST_ENVS
		char szEnvName1[256] = { 0 };
		char szEnvName2[256] = { 0 };
		char szEnvName3[256] = { 0 };

		s_lpEAXManager->GetEnvironmentName(ReverbData[0].lEnvID, szEnvName1, 256);
		s_lpEAXManager->GetEnvironmentName(ReverbData[1].lEnvID, szEnvName2, 256);
		s_lpEAXManager->GetEnvironmentName(ReverbData[2].lEnvID, szEnvName3, 256);

		Com_Printf("Closest zones are %s, %s (Listener in %s)\n", szEnvName1,
			szEnvName2, szEnvName3);
#endif

		// Mute any reverbs no longer required ...

		for (i = 0; i < s_NumFXSlots; i++)
		{
			if (s_FXSlotInfo[i].lEnvID != -1 && s_FXSlotInfo[i].lEnvID != ReverbData[0].lEnvID && s_FXSlotInfo[i].lEnvID
				!= ReverbData[1].lEnvID
				&& s_FXSlotInfo[i].lEnvID != ReverbData[2].lEnvID)
			{
				// This environment is no longer needed

				// Mute it
				lVolume = -10000;
				if (s_eaxSet(&s_FXSlotInfo[i].FXSlotGuid, EAXFXSLOT_VOLUME, NULL, &lVolume, sizeof(long)) !=
					AL_NO_ERROR)
					Com_OPrintf("Failed to Mute FX Slot\n");

				// If any source is sending to this Slot ID then we need to stop them sending to the slot
				for (j = 1; j < s_numChannels; j++)
				{
					if (s_channels[j].lSlotID == i)
					{
						if (s_eaxSet(&EAXPROPERTYID_EAX40_Source, EAXSOURCE_ACTIVEFXSLOTID, s_channels[j].alSource,
							(void*)&EAX_NULL_GUID, sizeof(GUID)) != AL_NO_ERROR)
						{
							Com_OPrintf("Failed to set Source ActiveFXSlotID to NULL\n");
						}

						s_channels[j].lSlotID = -1;
					}
				}

				assert(s_FXSlotInfo[i].lEnvID < s_lNumEnvironments && s_FXSlotInfo[i].lEnvID >= 0);
				if (s_FXSlotInfo[i].lEnvID < s_lNumEnvironments && s_FXSlotInfo[i].lEnvID >= 0)
				{
					s_lpEnvTable[s_FXSlotInfo[i].lEnvID].lFXSlotID = -1;
				}
				s_FXSlotInfo[i].lEnvID = -1;
			}
		}

		// Make sure all the reverbs we want are being rendered, if not, find an empty slot
		// and apply appropriate reverb settings
		for (j = 0; j < 3; j++)
		{
			bFound = false;

			for (i = 0; i < s_NumFXSlots; i++)
			{
				if (s_FXSlotInfo[i].lEnvID == ReverbData[j].lEnvID)
				{
					bFound = true;
					break;
				}
			}

			if (!bFound)
			{
				// Find the first available slot and use that one
				for (i = 0; i < s_NumFXSlots; i++)
				{
					if (s_FXSlotInfo[i].lEnvID == -1)
					{
						// Found slot

						// load reverb here

						// Retrieve reverb properties from EAX Manager
						if (s_lpEAXManager->GetEnvironmentAttributes(ReverbData[j].lEnvID, &Reverb) == EM_OK)
						{
							// Override Air Absorption HF
							Reverb.flAirAbsorptionHF = 0.0f;

							s_eaxSet(&s_FXSlotInfo[i].FXSlotGuid, EAXREVERB_ALLPARAMETERS, NULL, &Reverb,
								sizeof(EAXREVERBPROPERTIES));

							// See if any Sources are in this environment, if they are, enable their sends
							ch = s_channels + 1;
							for (k = 1; k < s_numChannels; k++, ch++)
							{
								if (ch->fixed_origin)
								{
									// Converting from Quake -> DS3D (for EAGLE) ... swap Y and Z
									EMSourcePoint.fX = ch->origin[0];
									EMSourcePoint.fY = ch->origin[2];
									EMSourcePoint.fZ = ch->origin[1];
								}
								else
								{
									if (ch->entnum == listener_number)
									{
										// Source at same position as listener
										// Probably won't be any Occlusion / Obstruction effect -- unless the listener is underwater
										// Converting from Open AL -> DS3D (for EAGLE) ... invert Z
										EMSourcePoint.fX = listener_pos[0];
										EMSourcePoint.fY = listener_pos[1];
										EMSourcePoint.fZ = -listener_pos[2];
									}
									else
									{
										// Get position of Entity
										// Converting from Quake -> DS3D (for EAGLE) ... swap Y and Z
										EMSourcePoint.fX = loopSounds[ch->entnum].origin[0];
										EMSourcePoint.fY = loopSounds[ch->entnum].origin[2];
										EMSourcePoint.fZ = loopSounds[ch->entnum].origin[1];
									}
								}

								// Get Source Environment point
								if (s_lpEAXManager->GetListenerDynamicAttributes(0, &EMSourcePoint, &lSourceID, 0) !=
									EM_OK)
									Com_OPrintf("Failed to get environment zone for Source\n");

								if (lSourceID == i)
								{
									if (s_eaxSet(&EAXPROPERTYID_EAX40_Source, EAXSOURCE_ACTIVEFXSLOTID, ch->alSource,
										static_cast<void*>(&s_FXSlotInfo[i].FXSlotGuid),
										sizeof(GUID)) != AL_NO_ERROR)
									{
										Com_OPrintf("Failed to set Source ActiveFXSlotID to new environment\n");
									}

									ch->lSlotID = i;
								}
							}

							assert(ReverbData[j].lEnvID < s_lNumEnvironments && ReverbData[j].lEnvID >= 0);
							if (ReverbData[j].lEnvID < s_lNumEnvironments && ReverbData[j].lEnvID >= 0)
							{
								s_FXSlotInfo[i].lEnvID = ReverbData[j].lEnvID;
								s_lpEnvTable[ReverbData[j].lEnvID].lFXSlotID = i;
							}
							break;
						}
					}
				}
			}
		}

		// Make sure Primary FX Slot ID is set correctly
		if (s_EnvironmentID != ReverbData[2].lEnvID)
		{
			s_eaxSet(&EAXPROPERTYID_EAX40_Context, EAXCONTEXT_PRIMARYFXSLOTID, NULL,
				&s_FXSlotInfo[s_lpEnvTable[ReverbData[2].lEnvID].lFXSlotID].FXSlotGuid, sizeof(GUID));
			s_EnvironmentID = ReverbData[2].lEnvID;
		}

		// Have right reverbs loaded ... now to pan them and adjust volume

		// We need to rotate the vector from the Listener to the reverb Aperture by minus the listener
		// orientation

		// Need dot product of Listener Orientation and the straight ahead vector (0, 0, 1)

		// Since both vectors are already normalized, and two terms cancel out (0's), the angle
		// is the arc cosine of the z component of the Listener Orientation

		float flTheta = static_cast<float>(acos(ListOri.fZ));

		// If the Listener Orientation is to the left of straight ahead, then invert the angle
		if (ListOri.fX < 0)
			flTheta = -flTheta;

		float flSin = static_cast<float>(sin(-flTheta));
		float flCos = static_cast<float>(cos(-flTheta));

		for (i = 0; i < Q_min(s_NumFXSlots, s_lNumEnvironments); i++)
		{
			EAXVECTOR LR{};
			if (s_FXSlotInfo[i].lEnvID == s_EnvironmentID)
			{
				// Listener's environment

				// Find the closest Aperture in *this* environment

				flNearest = FLT_MAX;
				lApertureNum = 0; //shut up compile warning

				for (j = 0; j < s_lpEnvTable[s_EnvironmentID].ulNumApertures; j++)
				{
					EMAperture.fX = s_lpEnvTable[s_EnvironmentID].Aperture[j].vCenter[0];
					EMAperture.fY = s_lpEnvTable[s_EnvironmentID].Aperture[j].vCenter[1];
					EMAperture.fZ = s_lpEnvTable[s_EnvironmentID].Aperture[j].vCenter[2];

					flDistance = CalcDistance(EMAperture, ListPos);

					if (flDistance < flNearest)
					{
						flNearest = flDistance;
						lApertureNum = j;
					}
				}

				// Have closest environment, work out pan vector direction

				LR.x = s_lpEnvTable[s_EnvironmentID].Aperture[lApertureNum].vCenter[0] - ListPos.fX;
				LR.y = s_lpEnvTable[s_EnvironmentID].Aperture[lApertureNum].vCenter[1] - ListPos.fY;
				LR.z = s_lpEnvTable[s_EnvironmentID].Aperture[lApertureNum].vCenter[2] - ListPos.fZ;

				Pan.x = LR.x * flCos + LR.z * flSin;
				Pan.y = 0.0f;
				Pan.z = LR.x * -flSin + LR.z * flCos;

				Normalize(&Pan);

				// Adjust magnitude ...

				// Magnitude is based on the angle subtended by the aperture, so compute the angle between
				// the vector from the Listener to Pos1 of the aperture, and the vector from the
				// Listener to Pos2 of the aperture.

				LP1.x = s_lpEnvTable[s_EnvironmentID].Aperture[lApertureNum].vPos1[0] - ListPos.fX;
				LP1.y = s_lpEnvTable[s_EnvironmentID].Aperture[lApertureNum].vPos1[1] - ListPos.fY;
				LP1.z = s_lpEnvTable[s_EnvironmentID].Aperture[lApertureNum].vPos1[2] - ListPos.fZ;

				LP2.x = s_lpEnvTable[s_EnvironmentID].Aperture[lApertureNum].vPos2[0] - ListPos.fX;
				LP2.y = s_lpEnvTable[s_EnvironmentID].Aperture[lApertureNum].vPos2[1] - ListPos.fY;
				LP2.z = s_lpEnvTable[s_EnvironmentID].Aperture[lApertureNum].vPos2[2] - ListPos.fZ;

				Normalize(&LP1);
				Normalize(&LP2);

				float flGamma = acos(LP1.x * LP2.x + LP1.y * LP2.y + LP1.z * LP2.z);

				// We want opposite magnitude (because we are 'in' this environment)
				float flMagnitude = 1.0f - 2.0f * static_cast<float>(sin(flGamma / 2.0f)) / flGamma;

				// Negative (because pan should be 180 degrees)
				Pan.x *= -flMagnitude;
				Pan.y *= -flMagnitude;
				Pan.z *= -flMagnitude;

				if (s_eaxSet(&s_FXSlotInfo[i].FXSlotGuid, EAXREVERB_REVERBPAN, NULL, &Pan, sizeof(EAXVECTOR)) !=
					AL_NO_ERROR)
					Com_OPrintf("Failed to set Listener Reverb Pan\n");

				if (s_eaxSet(&s_FXSlotInfo[i].FXSlotGuid, EAXREVERB_REFLECTIONSPAN, NULL, &Pan, sizeof(EAXVECTOR)) !=
					AL_NO_ERROR)
					Com_OPrintf("Failed to set Listener Reflections Pan\n");
			}
			else
			{
				// Find out which Reverb this is
				if (ReverbData[0].lEnvID == s_FXSlotInfo[i].lEnvID)
					k = 0;
				else
					k = 1;

				LR.x = s_lpEnvTable[ReverbData[k].lEnvID].Aperture[ReverbData[k].lApertureNum].vCenter[0] - ListPos.fX;
				LR.y = s_lpEnvTable[ReverbData[k].lEnvID].Aperture[ReverbData[k].lApertureNum].vCenter[1] - ListPos.fY;
				LR.z = s_lpEnvTable[ReverbData[k].lEnvID].Aperture[ReverbData[k].lApertureNum].vCenter[2] - ListPos.fZ;

				// Rotate the vector

				Pan.x = LR.x * flCos + LR.z * flSin;
				Pan.y = 0.0f;
				Pan.z = LR.x * -flSin + LR.z * flCos;

				Normalize(&Pan);

				// Adjust magnitude ...

				// Magnitude is based on the angle subtended by the aperture, so compute the angle between
				// the vector from the Listener to Pos1 of the aperture, and the vector from the
				// Listener to Pos2 of the aperture.

				LP1.x = s_lpEnvTable[ReverbData[k].lEnvID].Aperture[ReverbData[k].lApertureNum].vPos1[0] - ListPos.fX;
				LP1.y = s_lpEnvTable[ReverbData[k].lEnvID].Aperture[ReverbData[k].lApertureNum].vPos1[1] - ListPos.fY;
				LP1.z = s_lpEnvTable[ReverbData[k].lEnvID].Aperture[ReverbData[k].lApertureNum].vPos1[2] - ListPos.fZ;

				LP2.x = s_lpEnvTable[ReverbData[k].lEnvID].Aperture[ReverbData[k].lApertureNum].vPos2[0] - ListPos.fX;
				LP2.y = s_lpEnvTable[ReverbData[k].lEnvID].Aperture[ReverbData[k].lApertureNum].vPos2[1] - ListPos.fY;
				LP2.z = s_lpEnvTable[ReverbData[k].lEnvID].Aperture[ReverbData[k].lApertureNum].vPos2[2] - ListPos.fZ;

				Normalize(&LP1);
				Normalize(&LP2);

				float flGamma = acos(LP1.x * LP2.x + LP1.y * LP2.y + LP1.z * LP2.z);
				float flMagnitude = 2.0f * static_cast<float>(sin(flGamma / 2.0f)) / flGamma;

				Pan.x *= flMagnitude;
				Pan.y *= flMagnitude;
				Pan.z *= flMagnitude;

				if (s_eaxSet(&s_FXSlotInfo[i].FXSlotGuid, EAXREVERB_REVERBPAN, NULL, &Pan, sizeof(EAXVECTOR)) !=
					AL_NO_ERROR)
					Com_OPrintf("Failed to set Reverb Pan\n");

				if (s_eaxSet(&s_FXSlotInfo[i].FXSlotGuid, EAXREVERB_REFLECTIONSPAN, NULL, &Pan, sizeof(EAXVECTOR)) !=
					AL_NO_ERROR)
					Com_OPrintf("Failed to set Reflections Pan\n");
			}
		}

		lVolume = 0;
		for (i = 0; i < s_NumFXSlots; i++)
		{
			if (s_eaxSet(&s_FXSlotInfo[i].FXSlotGuid, EAXFXSLOT_VOLUME, NULL, &lVolume, sizeof(long)) != AL_NO_ERROR)
				Com_OPrintf("Failed to set FX Slot Volume to 0\n");
		}
	}
}

/*
	Updates the EAX Buffer related effects on the given Source
*/
void UpdateEAXBuffer(channel_t* ch)
{
	EMPOINT EMSourcePoint{};
	EMPOINT EMVirtualSourcePoint;
	EAXOBSTRUCTIONPROPERTIES eaxOBProp{};
	EAXOCCLUSIONPROPERTIES eaxOCProp{};
	long lSourceID;

	// If EAX Manager is not initialized, or there is no EAX support, or the listener
	// is underwater, return
	if (!s_lpEAXManager || !s_bEAX || s_bInWater)
		return;

	// Set Occlusion Direct Ratio to the default value (it won't get set by the current version of
	// EAX Manager)
	eaxOCProp.flOcclusionDirectRatio = EAXSOURCE_DEFAULTOCCLUSIONDIRECTRATIO;

	// Convert Source co-ordinate to left-handed system
	if (ch->fixed_origin)
	{
		// Converting from Quake -> DS3D (for EAGLE) ... swap Y and Z
		EMSourcePoint.fX = ch->origin[0];
		EMSourcePoint.fY = ch->origin[2];
		EMSourcePoint.fZ = ch->origin[1];
	}
	else
	{
		if (ch->entnum == listener_number)
		{
			// Source at same position as listener
			// Probably won't be any Occlusion / Obstruction effect -- unless the listener is underwater
			// Converting from Open AL -> DS3D (for EAGLE) ... invert Z
			EMSourcePoint.fX = listener_pos[0];
			EMSourcePoint.fY = listener_pos[1];
			EMSourcePoint.fZ = -listener_pos[2];
		}
		else
		{
			// Get position of Entity
			// Converting from Quake -> DS3D (for EAGLE) ... swap Y and Z
			if (ch->bLooping)
			{
				EMSourcePoint.fX = loopSounds[ch->entnum].origin[0];
				EMSourcePoint.fY = loopSounds[ch->entnum].origin[2];
				EMSourcePoint.fZ = loopSounds[ch->entnum].origin[1];
			}
			else
			{
				EMSourcePoint.fX = s_entityPosition[ch->entnum][0];
				EMSourcePoint.fY = s_entityPosition[ch->entnum][2];
				EMSourcePoint.fZ = s_entityPosition[ch->entnum][1];
			}
		}
	}

	long lExclusion;

	// Just determine what environment the source is in
	if (s_lpEAXManager->GetListenerDynamicAttributes(0, &EMSourcePoint, &lSourceID, 0) == EM_OK)
	{
		// See if a Slot is rendering this environment
		for (int i = 0; i < s_NumFXSlots; i++)
		{
			if (s_FXSlotInfo[i].lEnvID == lSourceID)
			{
				// If the Source is not sending to this slot, then enable the send now
				if (ch->lSlotID != i)
				{
					// Set this
					if (s_eaxSet(&EAXPROPERTYID_EAX40_Source, EAXSOURCE_ACTIVEFXSLOTID, ch->alSource,
						&s_FXSlotInfo[i].FXSlotGuid, sizeof(GUID)) != AL_NO_ERROR)
						Com_OPrintf("UpdateEAXBuffer = failed to set ActiveFXSlotID\n");

					ch->lSlotID = i;
				}

				break;
			}
		}
	}
	else
	{
		Com_OPrintf("UpdateEAXBuffer::Failed to get Source environment zone\n");
	}

	// Add some Exclusion to sounds that are not located in the Listener's environment
	if (s_FXSlotInfo[ch->lSlotID].lEnvID == s_EnvironmentID)
	{
		lExclusion = 0;
		if (s_eaxSet(&EAXPROPERTYID_EAX40_Source, EAXSOURCE_EXCLUSION, ch->alSource, &lExclusion, sizeof(long)) !=
			AL_NO_ERROR)
			Com_OPrintf("UpdateEAXBuffer : Failed to set exclusion to 0\n");
	}
	else
	{
		lExclusion = -1000;
		if (s_eaxSet(&EAXPROPERTYID_EAX40_Source, EAXSOURCE_EXCLUSION, ch->alSource, &lExclusion, sizeof(long)) !=
			AL_NO_ERROR)
			Com_OPrintf("UpdateEAXBuffer : Failed to set exclusion to -1000\n");
	}

	if (ch->entchannel == CHAN_VOICE || ch->entchannel == CHAN_VOICE_ATTEN || ch->entchannel == CHAN_VOICE_GLOBAL)
	{
		// Remove any Occlusion + Obstruction
		eaxOBProp.lObstruction = EAXSOURCE_DEFAULTOBSTRUCTION;
		eaxOBProp.flObstructionLFRatio = EAXSOURCE_DEFAULTOBSTRUCTIONLFRATIO;

		eaxOCProp.lOcclusion = EAXSOURCE_DEFAULTOCCLUSION;
		eaxOCProp.flOcclusionLFRatio = EAXSOURCE_DEFAULTOCCLUSIONLFRATIO;
		eaxOCProp.flOcclusionRoomRatio = EAXSOURCE_DEFAULTOCCLUSIONROOMRATIO;
		eaxOCProp.flOcclusionDirectRatio = EAXSOURCE_DEFAULTOCCLUSIONDIRECTRATIO;

		s_eaxSet(&EAXPROPERTYID_EAX40_Source, EAXSOURCE_OBSTRUCTIONPARAMETERS,
			ch->alSource, &eaxOBProp, sizeof(EAXOBSTRUCTIONPROPERTIES));

		s_eaxSet(&EAXPROPERTYID_EAX40_Source, EAXSOURCE_OCCLUSIONPARAMETERS,
			ch->alSource, &eaxOCProp, sizeof(EAXOCCLUSIONPROPERTIES));
	}
	else
	{
		// Check for Occlusion + Obstruction
		const HRESULT hr = s_lpEAXManager->GetSourceDynamicAttributes(0, &EMSourcePoint, &eaxOBProp.lObstruction,
			&eaxOBProp.flObstructionLFRatio,
			&eaxOCProp.lOcclusion,
			&eaxOCProp.flOcclusionLFRatio,
			&eaxOCProp.flOcclusionRoomRatio,
			&EMVirtualSourcePoint,
			0);
		if (hr == EM_OK)
		{
			// Set EAX effect !
			s_eaxSet(&EAXPROPERTYID_EAX40_Source, EAXSOURCE_OBSTRUCTIONPARAMETERS,
				ch->alSource, &eaxOBProp, sizeof(EAXOBSTRUCTIONPROPERTIES));

			s_eaxSet(&EAXPROPERTYID_EAX40_Source, EAXSOURCE_OCCLUSIONPARAMETERS,
				ch->alSource, &eaxOCProp, sizeof(EAXOCCLUSIONPROPERTIES));
		}
	}
}

float CalcDistance(const EMPOINT A, const EMPOINT B)
{
	return static_cast<float>(sqrt(sqr(A.fX - B.fX) + sqr(A.fY - B.fY) + sqr(A.fZ - B.fZ)));
}
#endif
#endif
