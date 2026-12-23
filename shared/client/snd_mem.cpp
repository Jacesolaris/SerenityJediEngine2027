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
// snd_mem.c: sound caching
#include "server/exe_headers.h"
#include "q_profile.h"
#endif
// snd_mem.c: sound caching

#include "client/snd_local.h"
#ifdef SP_GAME
#include "client/cl_mp3.h"
#else
#include "q_profile.h"
#include "client/cl_mp3.h"
#include "client/snd_ambient.h"
#endif

#include <string>

#ifdef USE_OPENAL
// Open AL
void S_PreProcessLipSync(const sfx_t* sfx);
extern int s_UseOpenAL;
#endif
/*
===============================================================================

WAV loading

===============================================================================
*/

byte* data_p;
byte* iff_end;
byte* last_chunk;
byte* iff_data;
int iff_chunk_len;
extern sfx_t s_knownSfx[];
extern int s_numSfx;

extern cvar_t* s_lip_threshold_1;
extern cvar_t* s_lip_threshold_2;
extern cvar_t* s_lip_threshold_3;
extern cvar_t* s_lip_threshold_4;

#ifdef SP_GAME
static short GetLittleShort()
{
#else
static short GetLittleShort(void)
{
#endif
	short val = *data_p;
	val = static_cast<short>(val + (*(data_p + 1) << 8));
	data_p += 2;
	return val;
}

#ifdef SP_GAME
static int GetLittleLong()
{
#else
static int GetLittleLong(void)
{
#endif
	int val = *data_p;
	val = val + (*(data_p + 1) << 8);
	val = val + (*(data_p + 2) << 16);
	val = val + (*(data_p + 3) << 24);
	data_p += 4;
	return val;
}

static void FindNextChunk(const char* name)
{
	while (true)
	{
		data_p = last_chunk;

		if (data_p >= iff_end)
		{	// didn't find the chunk
			// didn't find the chunk
			data_p = nullptr;
			return;
		}

		data_p += 4;
		iff_chunk_len = GetLittleLong();
		if (iff_chunk_len < 0)
		{
			data_p = nullptr;
			return;
		}
		data_p -= 8;
		last_chunk = data_p + 8 + (iff_chunk_len + 1 & ~1);
#ifdef SP_GAME
		if (strncmp(reinterpret_cast<char*>(data_p), name, 4) == 0)
			return;
#else
		if (!Q_strncmp(reinterpret_cast<char*>(data_p), name, 4))
			return;
#endif
	}
}

static void FindChunk(const char* name)
{
	last_chunk = iff_data;
	FindNextChunk(name);
}

#ifdef SP_GAME
static void DumpChunks()
{
#else
static void DumpChunks(void)
{
#endif
	char str[5]{};

	str[4] = 0;
	data_p = iff_data;
	do
	{
		memcpy(str, data_p, 4);
		data_p += 4;
		iff_chunk_len = GetLittleLong();
		Com_Printf("0x%x : %s (%d)\n", reinterpret_cast<intptr_t>(data_p - 4), str, iff_chunk_len);
		data_p += iff_chunk_len + 1 & ~1;
	} while (data_p < iff_end);
}

/*
============
GetWavinfo
============
*/
#ifdef SP_GAME
wavinfo_t GetWavinfo(const char* name, byte* wav, int wavlength)
{
#else
wavinfo_t GetWavinfo(const char* name, byte* wav, const int wavlength)
{
#endif
	wavinfo_t info = {};

	if (!wav)
		return info;

	iff_data = wav;
	iff_end = wav + wavlength;

	// find "RIFF" chunk
	FindChunk("RIFF");
#ifdef SP_GAME
	if (!(data_p && strncmp(reinterpret_cast<char*>(data_p) + 8, "WAVE", 4) == 0))
	{
#else
	if (!(data_p && !Q_strncmp(reinterpret_cast<char*>(data_p) + 8, "WAVE", 4)))
	{
#endif
		Com_Printf("Missing RIFF/WAVE chunks\n");
		return info;
	}

	// get "fmt " chunk
	iff_data = data_p + 12;
	// DumpChunks ();

	FindChunk("fmt ");
	if (!data_p)
	{
		Com_Printf("Missing fmt chunk\n");
		return info;
	}
	data_p += 8;
	info.format = GetLittleShort();
	info.channels = GetLittleShort();
	info.rate = GetLittleLong();
	data_p += 4 + 2;
	info.width = GetLittleShort() / 8;

	if (info.format != 1)
	{
		Com_Printf("Microsoft PCM format only\n");
		return info;
	}

	// find data chunk
	FindChunk("data");
	if (!data_p)
	{
		Com_Printf("Missing data chunk\n");
		return info;
	}

	data_p += 4;
	const int samples = GetLittleLong() / info.width;

	if (info.samples)
	{
		if (samples < info.samples)
			Com_Error(ERR_DROP, "Sound %s has a bad loop length", name);
	}
	else
		info.samples = samples;

	info.dataofs = data_p - wav;

	return info;
}

/*
================
ResampleSfx

resample / decimate to the current source rate
================
*/
#ifdef SP_GAME
static void ResampleSfx(sfx_t* sfx, const int iInRate, const int iInWidth, byte* p_data)
{
#else
static void ResampleSfx(sfx_t* sfx, int iInRate, int iInWidth, byte* p_data)
{
#endif
	int		i_sample = 0;

	const float f_step_scale = static_cast<float>(iInRate) / dma.speed;	// this is usually 0.5, 1, or 2

	// When step scale is > 1 (we're down sampling), we really ought to run a low pass filter on the samples

	const int iOutCount = static_cast<int>(sfx->iSoundLengthInSamples / f_step_scale);
	sfx->iSoundLengthInSamples = iOutCount;

	sfx->pSoundData = reinterpret_cast<short*>(SND_malloc(sfx->iSoundLengthInSamples * 2, sfx));

	sfx->fVolRange = 0;
	unsigned int ui_sample_frac = 0;
	const unsigned int ui_frac_step = static_cast<int>(f_step_scale * 256);

	for (int i = 0; i < sfx->iSoundLengthInSamples; i++)
	{
		const int iSrcSample = ui_sample_frac >> 8;
		ui_sample_frac += ui_frac_step;
		if (iInWidth == 2) {
			i_sample = LittleShort reinterpret_cast<short*>(p_data)[iSrcSample];
		}
		else {
			i_sample = (int)((unsigned char)p_data[iSrcSample] - 128) << 8;
		}

		sfx->pSoundData[i] = static_cast<short>(i_sample);

		// work out max vol for this sample...
		//
		if (i_sample < 0)
			i_sample = -i_sample;
		if (sfx->fVolRange < i_sample >> 8)
		{
			sfx->fVolRange = i_sample >> 8;
		}
	}
}

//=============================================================================

static void S_LoadSound_Finalize(const wavinfo_t* info, sfx_t* sfx, byte* data)
{
	sfx->eSoundCompressionMethod = ct_16;
	sfx->iSoundLengthInSamples = info->samples;
	ResampleSfx(sfx, info->rate, info->width, data + info->dataofs);
}

// maybe I'm re-inventing the wheel, here, but I can't see any functions that already do this, so...
//
static char* Filename_WithoutPath(const char* psFilename)
{
	static char sString[MAX_QPATH]; // !!
	const char* p = strrchr(psFilename, '\\');

	if (!p++)
		p = psFilename;

	strcpy(sString, p);

	return sString;
}

// returns (eg) "\dir\name" for "\dir\name.bmp"
//
static char* Filename_WithoutExt(const char* psFilename)
{
	static char sString[MAX_QPATH]; // !

	strcpy(sString, psFilename);

	char* p = strrchr(sString, '.');
	const char* p2 = strrchr(sString, '\\');

	// special check, make sure the first suffix we found from the end wasn't just a directory suffix (eg on a path'd filename with no extension anyway)
	//
	if (p && (p2 == nullptr || p2 && p > p2))
		*p = 0;

	return sString;
}

int iFilesFound;
int iFilesUpdated;
int iErrors;
qboolean qbForceRescan;
qboolean qbForceStereo;
std::string strErrors;

// ============================================================================
// R_CheckMP3s
//
// Recursively scans a directory for .mp3 files, validates them, updates ID3
// tags with max volume and unpacked size, and reports errors. Modernized to
// use safe string handling, explicit qboolean usage, debug prints instead of
// asserts, and to avoid null-pointer and buffer issues.
// ============================================================================
static void R_CheckMP3s(const char* psDir)
{
	// Basic progress indicator to avoid flooding the console
	Com_Printf("."); // stops useful info scrolling off screen

#ifdef SP_GAME
	int numSysFiles = 0, i = 0, numdirs = 0;
#else
	int numSysFiles = 0;
	int numdirs = 0;
#endif

	// ----------------------------------------------------------------------
	// List subdirectories
	// ----------------------------------------------------------------------
	char** dirFiles = FS_ListFiles(psDir, "/", &numdirs);

#ifdef SP_GAME
	if (numdirs > 2)
	{
		for (i = 2; i < numdirs; i++)
		{
			char sDirName[MAX_QPATH];
			sprintf(sDirName, "%s\\%s", psDir, dirFiles[i]);
#else
	if (dirFiles != nullptr && numdirs > 2)
	{
		for (int i = 2; i < numdirs; ++i)
		{
			char sDirName[MAX_QPATH];

			Com_sprintf(sDirName, sizeof(sDirName), "%s\\%s", psDir, dirFiles[i]);
#endif
			R_CheckMP3s(sDirName);
		}
	}

	// ----------------------------------------------------------------------
	// List .mp3 files in this directory
	// ----------------------------------------------------------------------
	char** sysFiles = FS_ListFiles(psDir, ".mp3", &numSysFiles);

#ifdef SP_GAME
	for (i = 0; i < numSysFiles; i++)
	{
		char sFilename[MAX_QPATH];
		sprintf(sFilename, "%s\\%s", psDir, sysFiles[i]);

		Com_Printf("%sFound file: %s", !i ? "\n" : "", sFilename);
#else
	if (sysFiles != nullptr)
	{
		for (int i = 0; i < numSysFiles; ++i)
		{
			char sFilename[MAX_QPATH];

			Com_sprintf(sFilename, sizeof(sFilename), "%s\\%s", psDir, sysFiles[i]);

			Com_Printf("%sFound file: %s", (i == 0) ? "\n" : "", sFilename);
#endif

		iFilesFound++;

			// ------------------------------------------------------------------
			// Read file into memory
			// ------------------------------------------------------------------
		byte* pbData = nullptr;
		const int iSize = FS_ReadFile(sFilename, reinterpret_cast<void**>(&pbData));

#ifdef SP_GAME
		if (pbData)
		{
			id3v1_1* pTAG = nullptr;

			const qboolean qbTagNeedsUpdating =
				!MP3_ReadSpecialTagInfo(pbData, iSize, &pTAG) ? qtrue : qfalse;

			if (pTAG == nullptr || qbTagNeedsUpdating || qbForceRescan)
			{
#else
			if (pbData == nullptr || iSize <= 0)
			{
				Com_Printf("*********** Failed to read file \"%s\"!\n", sFilename);
				iErrors++;
				strErrors += va("Failed to read: \"%s\"\n", sFilename);
				continue;
			}

			id3v1_1* pTAG = nullptr;

			// Do NOT check qbForceRescan here as an opt, because we need to
			// actually fill in pTAG if there is one.
			const qboolean qbTagNeedsUpdating =
				(MP3_ReadSpecialTagInfo(pbData, iSize, &pTAG) == qtrue) ? qfalse : qtrue;

			if (pTAG == nullptr || qbTagNeedsUpdating == qtrue || qbForceRescan == qtrue)
			{
#endif
				Com_Printf(" ( Updating )\n");

				// ------------------------------------------------------------------
				// Use a reserved sfx_t entry for MP3 processing
				// ------------------------------------------------------------------
				extern sfx_t* S_FindName(const char* name);

				static sfx_t* pSFX = nullptr;
				constexpr char sReservedSFXEntrynameForMP3[] = "reserved_for_mp3";

				if (pSFX == nullptr)
				{
					pSFX = S_FindName(sReservedSFXEntrynameForMP3);

#ifdef SP_GAME
					/* ⭐ SAFETY FIX: S_FindName can return NULL */
					if (!pSFX)
					{
						Com_Printf("^1R_CheckMP3s: S_FindName failed for '%s'\n",
							sReservedSFXEntrynameForMP3);
						FS_FreeFile(pbData);
						continue;
					}
				}

				if (MP3_IsValid(sFilename, pbData, iSize, qbForceStereo))
				{
#else
					if (pSFX == nullptr)
					{
						Com_Printf("*********** S_FindName failed for \"%s\"!\n", sReservedSFXEntrynameForMP3);
						iErrors++;
						strErrors += va("Failed to get reserved sfx entry for MP3\n");
						FS_FreeFile(pbData);
						continue;
					}
				}

				// ------------------------------------------------------------------
				// Validate MP3 and process it
				// ------------------------------------------------------------------
				if (MP3_IsValid(sFilename, pbData, iSize, qbForceStereo) == qtrue)
				{
#endif
					wavinfo_t info{};

					const int iRawp_CmdataSize =
						MP3_GetUnpackedSize(sFilename, pbData, iSize, qtrue, qbForceStereo);

#ifdef SP_GAME
					if (iRawp_CmdataSize)
					{
#else
					if (iRawp_CmdataSize > 0)
					{
#endif
						float fMaxVol = 128.0f; // default
						int iActualUnpackedSize = iRawp_CmdataSize;

#ifdef SP_GAME
						if (!qbForceStereo)
						{
							const auto pbUnpackBuffer = static_cast<byte*>(
								Z_Malloc(iRawp_CmdataSize + 10, TAG_TEMP_WORKSPACE, qfalse));
#else
						// No point for stereo files (music, no lip-sync)
						if (qbForceStereo == qfalse)
						{
							byte* pbUnpackBuffer =
								static_cast<byte*>(Z_Malloc(iRawp_CmdataSize + 10, TAG_TEMP_WORKSPACE, qfalse));
#endif

							iActualUnpackedSize =
								MP3_UnpackRawPCM(sFilename, pbData, iSize, pbUnpackBuffer);

							if (iActualUnpackedSize != iRawp_CmdataSize)
							{
								Com_Error(ERR_DROP,
									"******* Whoah! MP3 %s unpacked to %d bytes, but size calc said %d!\n",
									sFilename, iActualUnpackedSize, iRawp_CmdataSize);
							}

							// Fake up a WAV structure so we can use post-load sound code
							MP3_FakeUpWAVInfo(sFilename, pbData, iSize, iActualUnpackedSize,
								info.format, info.rate, info.width, info.channels,
								info.samples, info.dataofs);

#ifdef SP_GAME
							/* ⭐ SAFETY FIX: pSFX must be valid here */
							if (!pSFX)
							{
								Com_Printf("^1R_CheckMP3s: pSFX unexpectedly NULL during finalize\n");
								Z_Free(pbUnpackBuffer);
								FS_FreeFile(pbData);
								continue;
							}
#endif

							S_LoadSound_Finalize(&info, pSFX, pbUnpackBuffer);

							fMaxVol = pSFX->fVolRange;

							// Free sfx->data by forcing this to be the oldest sound
#ifndef INT_MIN
#define INT_MIN (-2147483647 - 1)
#endif

							pSFX->iLastTimeUsed = INT_MIN;
#ifdef SP_GAME
							pSFX->bInMemory = true;
							SND_FreeOldestSound();

							strcpy(pSFX->sSoundName, sReservedSFXEntrynameForMP3);
							pSFX->bDefaultSound = false;
#else
							pSFX->bInMemory = qtrue;
							SND_FreeOldestSound();

							// Restore reserved name so nothing else accidentally uses it
							Q_strncpyz(pSFX->sSoundName,
								sReservedSFXEntrynameForMP3,
								sizeof(pSFX->sSoundName));
							pSFX->bDefaultSound = qfalse;
#endif

							Z_Free(pbUnpackBuffer);
						}

						// ------------------------------------------------------------------
						// Update file: write data and ID3 tag
						// ------------------------------------------------------------------
						const fileHandle_t f = FS_FOpenFileWrite(sFilename);
						if (f)
						{
#ifdef SP_GAME
							const int iWritten =
								FS_Write(pbData, iSize - (pTAG ? sizeof * pTAG : 0), f);

							if (iWritten)
							{
								id3v1_1 TAG{};
								if (!pTAG)
								{
									pTAG = &TAG;
									memset(&TAG, 0, sizeof TAG);
									strncpy(pTAG->id, "TAG", 3);
								}

								strncpy(pTAG->title,
									Filename_WithoutPath(Filename_WithoutExt(sFilename)),
									sizeof pTAG->title);
								strncpy(pTAG->artist, "Raven Software", sizeof pTAG->artist);
								strncpy(pTAG->year, "2002", sizeof pTAG->year);
								strncpy(pTAG->comment,
									va("%s %g", sKEY_MAXVOL, fMaxVol),
									sizeof pTAG->comment);
								strncpy(pTAG->album,
									va("%s %d", sKEY_UNCOMP, iActualUnpackedSize),
									sizeof pTAG->album);

								if (FS_Write(pTAG, sizeof * pTAG, f))
								{
									iFilesUpdated++;
								}
								else
								{
									Com_Printf("*********** Failed write to file \"%s\"!\n",
										sFilename);
									iErrors++;
									strErrors += va("Failed to write: \"%s\"\n", sFilename);
#else
							const int iWritten =
								FS_Write(pbData, iSize - (pTAG ? sizeof(*pTAG) : 0), f);

							if (iWritten > 0)
							{
								id3v1_1 TAG{};
								if (pTAG == nullptr)
								{
									pTAG = &TAG;
									memset(&TAG, 0, sizeof(TAG));
									Q_strncpyz(pTAG->id, "TAG", sizeof(pTAG->id));
								}

								Q_strncpyz(pTAG->title,
									Filename_WithoutPath(Filename_WithoutExt(sFilename)),
									sizeof(pTAG->title));
								Q_strncpyz(pTAG->artist,
									"Raven Software",
									sizeof(pTAG->artist));
								Q_strncpyz(pTAG->year,
									"2002",
									sizeof(pTAG->year));
								Q_strncpyz(pTAG->comment,
									va("%s %g", sKEY_MAXVOL, fMaxVol),
									sizeof(pTAG->comment));
								Q_strncpyz(pTAG->album,
									va("%s %d", sKEY_UNCOMP, iActualUnpackedSize),
									sizeof(pTAG->album));

								const int tagWritten = FS_Write(pTAG, sizeof(*pTAG), f);
								if (tagWritten > 0)
								{
									iFilesUpdated++;
								}
								else
								{
									Com_Printf("*********** Failed write tag to file \"%s\"!\n", sFilename);
									iErrors++;
									strErrors += va("Failed to write tag: \"%s\"\n", sFilename);
#endif
								}
							}
							else
							{
								Com_Printf("*********** Failed write to file \"%s\"!\n",
									sFilename);
								iErrors++;
								strErrors += va("Failed to write: \"%s\"\n", sFilename);
							}

							FS_FCloseFile(f);
						}
						else
						{
							Com_Printf("*********** Failed to re-open for write \"%s\"!\n",
								sFilename);
							iErrors++;
							strErrors += va("Failed to re-open for write: \"%s\"\n", sFilename);
						}
					}
					else
					{
						Com_Error(ERR_DROP,
							"******* This MP3 should be deleted: \"%s\"\n",
							sFilename);
					}
				}
				else
				{
					Com_Printf("*********** File was not a valid MP3!: \"%s\"\n", sFilename);
					iErrors++;
					strErrors += va("Not game-legal MP3 format: \"%s\"\n", sFilename);
				}
			}
			else
			{
				Com_Printf(" ( OK )\n");
			}

			FS_FreeFile(pbData);
		}
	}

#ifdef SP_GAME
	FS_FreeFileList(sysFiles);
	FS_FreeFileList(dirFiles);
}

// this console-function is for development purposes, and makes sure that sound/*.mp3 /s have tags in them
//	specifying stuff like their max volume (and uncompressed size) etc...
//
void S_MP3_CalcVols_f()
{
#else
	if (sysFiles != nullptr)
	{
		FS_FreeFileList(sysFiles);
	}

	if (dirFiles != nullptr)
	{
		FS_FreeFileList(dirFiles);
	}
}

// this console-function is for development purposes, and makes sure that sound/*.mp3 /s have tags in them
//	specifying stuff like their max volume (and uncompressed size) etc...
//
void S_MP3_CalcVols_f(void)
{
#endif
	char sStartDir[MAX_QPATH] = { "sound" };
	constexpr char sUsage[] = "Usage: mp3_calcvols [-rescan] <startdir>\ne.g. mp3_calcvols sound/chars";

	if (Cmd_Argc() == 1 || Cmd_Argc() > 4) // 3 optional arguments
	{
		Com_Printf(sUsage);
		return;
	}

	S_StopAllSounds();

	qbForceRescan = qfalse;
	qbForceStereo = qfalse;
	iFilesFound = 0;
	iFilesUpdated = 0;
	iErrors = 0;
	strErrors = "";

	for (int i = 1; i < Cmd_Argc(); i++)
	{
		if (Cmd_Argv(i)[0] == '-')
		{
			if (!Q_stricmp(Cmd_Argv(i), "-rescan"))
			{
				qbForceRescan = qtrue;
			}
			else if (!Q_stricmp(Cmd_Argv(i), "-stereo"))
			{
				qbForceStereo = qtrue;
			}
			else
			{
				// unknown switch...
				//
				Com_Printf(sUsage);
				return;
			}
			continue;
		}
		strcpy(sStartDir, Cmd_Argv(i));
	}

	Com_Printf(va("Starting Scan for Updates in Dir: %s\n", sStartDir));
	R_CheckMP3s(sStartDir);

	Com_Printf("\n%d files found/scanned, %d files updated      ( %d errors total)\n", iFilesFound, iFilesUpdated,
		iErrors);

	if (iErrors)
	{
		Com_Printf("\nBad Files:\n%s\n", strErrors.c_str());
	}
}

// adjust filename for foreign languages and WAV/MP3 issues.
//
// returns qfalse if failed to load, else fills in *pData
//
extern cvar_t* com_buildScript;

static qboolean S_LoadSound_FileLoadAndNameAdjuster(char* psFilename, byte** pData, int* piSize, int iNameStrlen)
{
	char* psVoice = strstr(psFilename, "chars");
	if (psVoice)
	{
		// cache foreign voices...
		//
		if (com_buildScript->integer)
		{
			fileHandle_t hFile = 0;
			//German
			strncpy(psVoice, "chr_d", 5); // same number of letters as "chars"
			FS_FOpenFileRead(psFilename, &hFile, qfalse); //cache the wav
			if (!hFile)
			{
				strcpy(&psFilename[iNameStrlen - 3], "mp3"); //not there try mp3
				FS_FOpenFileRead(psFilename, &hFile, qfalse); //cache the mp3
			}
			if (hFile)
			{
				FS_FCloseFile(hFile);
			}
			strcpy(&psFilename[iNameStrlen - 3], "wav"); //put it back to wav

			//French
			strncpy(psVoice, "chr_f", 5); // same number of letters as "chars"
			FS_FOpenFileRead(psFilename, &hFile, qfalse); //cache the wav
			if (!hFile)
			{
				strcpy(&psFilename[iNameStrlen - 3], "mp3"); //not there try mp3
				FS_FOpenFileRead(psFilename, &hFile, qfalse); //cache the mp3
			}
			if (hFile)
			{
				FS_FCloseFile(hFile);
			}
			strcpy(&psFilename[iNameStrlen - 3], "wav"); //put it back to wav

			//Spanish
			strncpy(psVoice, "chr_e", 5); // same number of letters as "chars"
			FS_FOpenFileRead(psFilename, &hFile, qfalse); //cache the wav
			if (!hFile)
			{
				strcpy(&psFilename[iNameStrlen - 3], "mp3"); //not there try mp3
				FS_FOpenFileRead(psFilename, &hFile, qfalse); //cache the mp3
			}
			if (hFile)
			{
				FS_FCloseFile(hFile);
			}
			strcpy(&psFilename[iNameStrlen - 3], "wav"); //put it back to wav

			strncpy(psVoice, "chars", 5); //put it back to chars
		}

		// account for foreign voices...
		//
		extern cvar_t* s_language;
#ifdef SP_GAME
		if (s_language && Q_stricmp("DEUTSCH", s_language->string) == 0)
		{
			strncpy(psVoice, "chr_d", 5); // same number of letters as "chars"
		}
		else if (s_language && Q_stricmp("FRANCAIS", s_language->string) == 0)
		{
			strncpy(psVoice, "chr_f", 5); // same number of letters as "chars"
		}
		else if (s_language && Q_stricmp("ESPANOL", s_language->string) == 0)
		{
			strncpy(psVoice, "chr_e", 5); // same number of letters as "chars"
#else
		if (s_language) {
			if (!Q_stricmp("DEUTSCH", s_language->string))
				strncpy(psVoice, "chr_d", 5);	// same number of letters as "chars"
			else if (!Q_stricmp("FRANCAIS", s_language->string))
				strncpy(psVoice, "chr_f", 5);	// same number of letters as "chars"
			else if (!Q_stricmp("ESPANOL", s_language->string))
				strncpy(psVoice, "chr_e", 5);	// same number of letters as "chars"
			else
				psVoice = nullptr;
#endif
		}
		else
		{
			psVoice = nullptr; // use this ptr as a flag as to whether or not we substituted with a foreign version
		}
	}

	*piSize = FS_ReadFile(psFilename, reinterpret_cast<void**>(pData)); // try WAV
	if (!*pData)
	{
		psFilename[iNameStrlen - 3] = 'm';
		psFilename[iNameStrlen - 2] = 'p';
		psFilename[iNameStrlen - 1] = '3';
		*piSize = FS_ReadFile(psFilename, reinterpret_cast<void**>(pData)); // try MP3

		if (!*pData)
		{
			//hmmm, not found, ok, maybe we were trying a foreign noise ("arghhhhh.mp3" that doesn't matter?) but it
			// was missing?   Can't tell really, since both types are now in sound/chars. Oh well, fall back to English for now...

			if (psVoice) // were we trying to load foreign?
			{
				// yep, so fallback to re-try the english...
				//
#ifndef FINAL_BUILD
				Com_Printf(S_COLOR_YELLOW "Foreign file missing: \"%s\"! (using English...)\n", psFilename);
#endif

				strncpy(psVoice, "chars", 5);

				psFilename[iNameStrlen - 3] = 'w';
				psFilename[iNameStrlen - 2] = 'a';
				psFilename[iNameStrlen - 1] = 'v';
				*piSize = FS_ReadFile(psFilename, reinterpret_cast<void**>(pData)); // try English WAV
				if (!*pData)
				{
					psFilename[iNameStrlen - 3] = 'm';
					psFilename[iNameStrlen - 2] = 'p';
					psFilename[iNameStrlen - 1] = '3';
					*piSize = FS_ReadFile(psFilename, reinterpret_cast<void**>(pData)); // try English MP3
				}
			}

			if (!*pData)
			{
				return qfalse; // sod it, give up...
			}
		}
	}

	return qtrue;
}

// returns qtrue if this dir is allowed to keep loaded MP3s, else qfalse if they should be WAV'd instead...
//
// note that this is passed the original, un-language'd name
//
// (I was going to remove this, but on kejim_post I hit an assert because someone had got an ambient sound when the
//	perimter fence goes online that was an MP3, then it tried to get added as looping. Presumably it sounded ok or
//	they'd have noticed, but we therefore need to stop other levels using those. "sound/ambience" I can check for,
//	but doors etc could be anything. Sigh...)
//
#ifdef SP_GAME
constexpr auto SOUND_CHARS_DIR = "sound/chars/";
#else
#define SOUND_CHARS_DIR "sound/chars/"
#endif
constexpr auto SOUND_CHARS_DIR_LENGTH = 12; // strlen( SOUND_CHARS_DIR );
static qboolean S_LoadSound_DirIsAllowedToKeepMP3s(const char* psFilename)
{
	if (Q_stricmpn(psFilename, SOUND_CHARS_DIR, SOUND_CHARS_DIR_LENGTH) == 0)
		return qtrue; // found a dir that's allowed to keep MP3s

	return qfalse;
}

/*
==============
S_LoadSound

The filename may be different than sfx->name in the case
of a forced fallback of a player specific sound	(or of a wav/mp3 substitution now -Ste)
==============
*/
qboolean gbInsideLoadSound = qfalse;

static qboolean S_LoadSound_Actual(sfx_t* sfx)
{
	byte* data = nullptr;
	wavinfo_t info{};
	int size = 0;
	char sLoadName[MAX_QPATH];

	int len = strlen(sfx->sSoundName);
	if (len < 5)
	{
		return qfalse;
	}

	// player specific sounds are never directly loaded...
	//
	if (sfx->sSoundName[0] == '*')
	{
		return qfalse;
	}
	// make up a local filename to try wav/mp3 substitutes...
	//
	Q_strncpyz(sLoadName, sfx->sSoundName, sizeof sLoadName);
	Q_strlwr(sLoadName);
	//
	// Ensure name has an extension (which it must have, but you never know), and get ptr to it...
	//
	// Names shorter than an extension would make strlen - 4 point before the buffer.
	const char* psExt = strlen(sLoadName) >= 4 ? &sLoadName[strlen(sLoadName) - 4] : sLoadName;
	if (strlen(sLoadName) < 4 || *psExt != '.')
	{
		//Com_Printf( "WARNING: soundname '%s' does not have 3-letter extension\n",sLoadName);
		COM_DefaultExtension(sLoadName, sizeof sLoadName, ".wav"); // so psExt below is always valid
		psExt = &sLoadName[strlen(sLoadName) - 4];
		len = strlen(sLoadName);
	}

	if (!S_LoadSound_FileLoadAndNameAdjuster(sLoadName, &data, &size, len))
	{
		return qfalse;
	}

	SND_TouchSFX(sfx);
	//=========
	if (Q_stricmpn(psExt, ".mp3", 4) == 0)
	{
		// load MP3 file instead...
		//
		if (MP3_IsValid(sLoadName, data, size, qfalse))
		{
			const int iRawp_CmdataSize = MP3_GetUnpackedSize(sLoadName, data, size, qfalse, qfalse);

			if (S_LoadSound_DirIsAllowedToKeepMP3s(sfx->sSoundName)
				// NOT sLoadName, this uses original un-languaged name
				&&
				MP3Stream_InitFromFile(sfx, data, size, sLoadName, iRawp_CmdataSize + 2304 /* + 1 MP3 frame size, jic */,
					qfalse)
				)
			{
				//				Com_DPrintf("(Keeping file \"%s\" as MP3)\n",sLoadName);

#ifdef USE_OPENAL
				if (s_UseOpenAL)
				{
					// Create space for lipsync data (4 lip sync values per streaming AL buffer)
#ifdef SP_GAME
					if (strstr(sfx->sSoundName, "chars"))
						sfx->lipSyncData = static_cast<char*>(Z_Malloc(16, TAG_SND_RAWDATA, qfalse));
#else
					if (strstr(sfx->sSoundName, "chars") || strstr(sfx->sSoundName, "CHARS"))
						sfx->lipSyncData = static_cast<char*>(Z_Malloc(16, TAG_SND_RAWDATA, qfalse));
#endif
					else
						sfx->lipSyncData = nullptr;
				}
#endif
			}
			else
			{
				// small file, not worth keeping as MP3 since it would increase in size (with MP3 header etc)...
				//
#ifdef SP_GAME
				Com_DPrintf("S_LoadSound: Unpacking MP3 file \"%s\" to wav.\n", sLoadName);
#else
				Com_DPrintf("S_LoadSound: Unpacking MP3 file(%i) \"%s\" to wav(%i).\n", size, sLoadName, iRawp_CmdataSize);
#endif
				//
				// unpack and convert into WAV...
				//
				{
					// won't return if fails

					{
						const auto pbUnpackBuffer = static_cast<byte*>(Z_Malloc(iRawp_CmdataSize + 10 + 2304 /* <g> */,
							TAG_TEMP_WORKSPACE, qfalse));
						const int iResultBytes = MP3_UnpackRawPCM(sLoadName, data, size, pbUnpackBuffer, qfalse);

						if (iResultBytes != iRawp_CmdataSize)
						{
							Com_Printf(
								S_COLOR_YELLOW"**** MP3 %s final unpack size %d different to previous value %d\n",
								sLoadName, iResultBytes, iRawp_CmdataSize);
							//assert (iResultBytes == iRawp_CmdataSize);
						}

						// fake up a WAV structure so I can use the other post-load sound code such as volume calc for lip-synching
						//
						// (this is a bit crap really, but it lets me drop through into existing code)...
						//
						MP3_FakeUpWAVInfo(sLoadName, data, size, iResultBytes,
							// these params are all references...
							info.format, info.rate, info.width, info.channels, info.samples, info.dataofs,
							qfalse
						);

						S_LoadSound_Finalize(&info, sfx, pbUnpackBuffer);

#ifdef Q3_BIG_ENDIAN
						// the MP3 decoder returns the samples in the correct endianness, but ResampleSfx byteswaps them,
						// so we have to swap them again...
						sfx->fVolRange = 0;

						for (int i = 0; i < sfx->iSoundLengthInSamples; i++)
						{
							sfx->pSoundData[i] = LittleShort(sfx->pSoundData[i]);
							// C++11 defines double abs(short) which is not what we want here,
							// because double >> int is not defined. Force interpretation as int
							if (sfx->fVolRange < (abs(static_cast<int>(sfx->pSoundData[i])) >> 8))
							{
								sfx->fVolRange = abs(static_cast<int>(sfx->pSoundData[i])) >> 8;
							}
						}
#endif

						// Open AL
#ifdef USE_OPENAL
						if (s_UseOpenAL)
						{
#ifdef SP_GAME
							if (strstr(sfx->sSoundName, "chars"))
							{
#else
							if (strstr(sfx->sSoundName, "chars") || strstr(sfx->sSoundName, "CHARS"))
							{
#endif
								sfx->lipSyncData = static_cast<char*>(Z_Malloc(
									sfx->iSoundLengthInSamples / 1000 + 1, TAG_SND_RAWDATA, qfalse));
								S_PreProcessLipSync(sfx);
							}
							else
								sfx->lipSyncData = nullptr;

							// Clear Open AL Error state
							alGetError();

							// Generate AL Buffer
							ALuint Buffer;
							alGenBuffers(1, &Buffer);
							if (alGetError() == AL_NO_ERROR)
							{
								// Copy audio data to AL Buffer
								alBufferData(Buffer, AL_FORMAT_MONO16, sfx->pSoundData, sfx->iSoundLengthInSamples * 2,
									22050);
								if (alGetError() == AL_NO_ERROR)
								{
									sfx->Buffer = Buffer;
									Z_Free(sfx->pSoundData);
									sfx->pSoundData = nullptr;
								}
							}
						}
#endif

						Z_Free(pbUnpackBuffer);
					}
				}
			}
		}
		else
		{
			// MP3_IsValid() will already have printed any errors via Com_Printf at this point...
			//
			FS_FreeFile(data);
			return qfalse;
		}
	}
	else
	{
		// loading a WAV, presumably...

		//=========

		info = GetWavinfo(sLoadName, data, size);
		if (info.channels != 1)
		{
			Com_Printf("%s is a stereo wav file\n", sLoadName);
			FS_FreeFile(data);
			return qfalse;
		}

		/*		if ( info.width == 1 ) {
					Com_Printf(S_COLOR_YELLOW "WARNING: %s is a 8 bit wav file\n", sLoadName);
				}

				if ( info.rate != 22050 ) {
					Com_Printf(S_COLOR_YELLOW "WARNING: %s is not a 22kHz wav file\n", sLoadName);
				}
		*/
		const auto samples = static_cast<short*>(Z_Malloc(info.samples * sizeof(short) * 2, TAG_TEMP_WORKSPACE, qfalse));

		sfx->eSoundCompressionMethod = ct_16;
		sfx->iSoundLengthInSamples = info.samples;
		sfx->pSoundData = nullptr;
		ResampleSfx(sfx, info.rate, info.width, data + info.dataofs);

		// Open AL
#ifdef USE_OPENAL
		if (s_UseOpenAL)
		{
			if (strstr(sfx->sSoundName, "chars") || strstr(sfx->sSoundName, "CHARS"))
			{
				sfx->lipSyncData = static_cast<char*>(Z_Malloc(sfx->iSoundLengthInSamples / 1000 + 1, TAG_SND_RAWDATA,
					qfalse));
				S_PreProcessLipSync(sfx);
			}
			else
				sfx->lipSyncData = nullptr;

			// Clear Open AL Error State
			alGetError();

			// Generate AL Buffer
			ALuint Buffer;
			alGenBuffers(1, &Buffer);
			if (alGetError() == AL_NO_ERROR)
			{
				// Copy audio data to AL Buffer
				alBufferData(Buffer, AL_FORMAT_MONO16, sfx->pSoundData, sfx->iSoundLengthInSamples * 2, 22050);
				if (alGetError() == AL_NO_ERROR)
				{
					// Store AL Buffer in sfx struct, and release sample data
					sfx->Buffer = Buffer;
					Z_Free(sfx->pSoundData);
					sfx->pSoundData = nullptr;
				}
			}
		}
#endif

		Z_Free(samples);
	}

	FS_FreeFile(data);

	return qtrue;
}

// wrapper function for above so I can guarantee that we don't attempt any audio-dumping during this call because
//	of a z_malloc() fail recovery...
//
qboolean S_LoadSound(sfx_t* sfx)
{
	PROFILE_ZONE("Load: sound file");
	gbInsideLoadSound = qtrue; // !!!!!!!!!!!!!

	const qboolean bReturn = S_LoadSound_Actual(sfx);

	gbInsideLoadSound = qfalse; // !!!!!!!!!!!!!

	return bReturn;
}

#ifdef USE_OPENAL
/*
	Precalculate the lipsync values for the whole sample
*/
void S_PreProcessLipSync(const sfx_t* sfx)
{
	int i;
	int sample;
	int sampleTotal = 0;

	int j = 0;
	for (i = 0; i < sfx->iSoundLengthInSamples; i += 100)
	{
		sample = LittleShort sfx->pSoundData[i];

		sample = sample >> 8;
		sampleTotal += sample * sample;
		if ((i + 100) % 1000 == 0)
		{
			sampleTotal /= 10;

			if (sampleTotal < sfx->fVolRange * s_lip_threshold_1->value)
			{
				// tell the scripts that are relying on this that we are still going, but actually silent right now.
				sample = -1;
			}
			else if (sampleTotal < sfx->fVolRange * s_lip_threshold_2->value)
				sample = 1;
			else if (sampleTotal < sfx->fVolRange * s_lip_threshold_3->value)
				sample = 2;
			else if (sampleTotal < sfx->fVolRange * s_lip_threshold_4->value)
				sample = 3;
			else
				sample = 4;

			sfx->lipSyncData[j] = sample;
			j++;

			sampleTotal = 0;
		}
	}

	if (i % 1000 == 0)
		return;

	i -= 100;
	i = i % 1000;
	i = i / 100;
	// Process last < 1000 samples
	if (i != 0)
		sampleTotal /= i;
	else
		sampleTotal = 0;

	if (sampleTotal < sfx->fVolRange * s_lip_threshold_1->value)
	{
		// tell the scripts that are relying on this that we are still going, but actually silent right now.
		sample = -1;
	}
	else if (sampleTotal < sfx->fVolRange * s_lip_threshold_2->value)
		sample = 1;
	else if (sampleTotal < sfx->fVolRange * s_lip_threshold_3->value)
		sample = 2;
	else if (sampleTotal < sfx->fVolRange * s_lip_threshold_4->value)
		sample = 3;
	else
		sample = 4;

	sfx->lipSyncData[j] = sample;
}
#endif
