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

// snd_mix.c -- portable code to mix sounds for snd_dma.c

#ifdef SP_GAME
#include "server/exe_headers.h"
#else
#include "client/client.h"
#endif

#include "client/snd_local.h"
#ifndef SP_GAME
#include "client/cl_voip.h"
#endif

portable_samplepair_t paintbuffer[PAINTBUFFER_SIZE];
int* snd_p, snd_linear_count, snd_vol;
short* snd_out;

#ifdef SP_GAME
static void S_WriteLinearBlastStereo16()
{
	for (int i = 0; i < snd_linear_count; i += 2)
	{
		int val = snd_p[i] >> 8;
		if (val > 0x7fff)
			snd_out[i] = 0x7fff;
		else if (val < static_cast<short>(0x8000))
			snd_out[i] = static_cast<short>(0x8000);
		else
			snd_out[i] = val;

		val = snd_p[i + 1] >> 8;
		if (val > 0x7fff)
			snd_out[i + 1] = 0x7fff;
		else if (val < static_cast<short>(0x8000))
			snd_out[i + 1] = static_cast<short>(0x8000);
		else
			snd_out[i + 1] = val;
	}
}
#else
// FIXME: proper fix for that ?
#if !defined(_MSC_VER) || !id386
static void S_WriteLinearBlastStereo16(void)
{
	int		i = 0;
	int		val = 0;

	for (i = 0; i < snd_linear_count; i += 2)
	{
		val = snd_p[i] >> 8;
		if (val > 0x7fff)
			snd_out[i] = 0x7fff;
		else if (val < (short)0x8000)
			snd_out[i] = (short)0x8000;
		else
			snd_out[i] = val;

		val = snd_p[i + 1] >> 8;
		if (val > 0x7fff)
			snd_out[i + 1] = 0x7fff;
		else if (val < (short)0x8000)
			snd_out[i + 1] = (short)0x8000;
		else
			snd_out[i + 1] = val;
	}
}
#else
unsigned int uiMMXAvailable = 0;	// leave as 32 bit
__declspec(naked) void S_WriteLinearBlastStereo16(void)
{
	__asm {
		push edi
		push ebx

		mov ecx, ds:dword ptr[snd_linear_count]		// snd_linear_count is always even at this point, but not nec. mult of 4
		mov ebx, ds : dword ptr[snd_p]
		mov edi, ds : dword ptr[snd_out]

		cmp[uiMMXAvailable], dword ptr 0
		je			NoMMX

		// writes 8 items (128 bits) per loop pass...
		//
		cmp		ecx, 8
		jb			NoMMX

		LWLBLoopTop_MMX :

		movq		mm1, [-8 + ebx + ecx * 4]
			movq		mm0, [-16 + ebx + ecx * 4]
			movq		mm3, [-24 + ebx + ecx * 4]
			movq		mm2, [-32 + ebx + ecx * 4]
			psrad		mm0, 8
			psrad		mm1, 8
			psrad		mm2, 8
			psrad		mm3, 8
			packssdw	mm0, mm1
			packssdw	mm2, mm3
			movq[-8 + edi + ecx * 2], mm0
			movq[-16 + edi + ecx * 2], mm2

			sub		ecx, 8
			cmp		ecx, 8
			jae		LWLBLoopTop_MMX

			emms

			// now deal with any remaining count...
			//
			jecxz		LExit

			NoMMX :

		// writes 2 items (32 bits) per loop pass...
		//
	LWLBLoopTop:
		mov eax, ds : dword ptr[-8 + ebx + ecx * 4]
			sar eax, 8
			cmp eax, 07FFFh
			jg LClampHigh
			cmp eax, 0FFFF8000h
			jnl LClampDone
			mov eax, 0FFFF8000h
			jmp LClampDone
			LClampHigh :
		mov eax, 07FFFh
			LClampDone :
		mov edx, ds : dword ptr[-4 + ebx + ecx * 4]
			sar edx, 8
			cmp edx, 07FFFh
			jg LClampHigh2
			cmp edx, 0FFFF8000h
			jnl LClampDone2
			mov edx, 0FFFF8000h
			jmp LClampDone2
			LClampHigh2 :
		mov edx, 07FFFh
			LClampDone2 :
		shl edx, 16
			and eax, 0FFFFh
			or edx, eax
			mov ds : dword ptr[-4 + edi + ecx * 2], edx

			sub ecx, 2
			jnz LWLBLoopTop

			LExit :
		pop ebx
			pop edi
			ret
	}
}

#endif
#endif

static void S_TransferStereo16(unsigned long* pbuf, const int endtime)
{
	/* snd_p points into paintbuffer (global mix buffer) */
	snd_p = (int*)paintbuffer;

	int ls_paintedtime = s_paintedtime;

	while (ls_paintedtime < endtime)
	{
		/* Safe half-sample count */
		const int halfSamples = (int)(dma.samples >> 1);

		/* Ring-buffer mask */
		const int mask = (halfSamples - 1);

		/* Wrapped position */
		const int lpos = (ls_paintedtime & mask);

		/* Compute stereo output pointer safely using ptrdiff_t */
		const ptrdiff_t stereoOffset = ((ptrdiff_t)lpos << 1);
		snd_out = (short*)pbuf + stereoOffset;

		/* Remaining samples until wrap/end */
		int remaining = (halfSamples - lpos);

		if ((ls_paintedtime + remaining) > endtime)
		{
			remaining = (endtime - ls_paintedtime);
		}

		/* Convert sample count to stereo 16-bit count using ptrdiff_t */
		const ptrdiff_t stereoCount = ((ptrdiff_t)remaining << 1);
		snd_linear_count = (int)stereoCount;

		/* Write samples */
		S_WriteLinearBlastStereo16();

		/* Advance pointers */
		snd_p += snd_linear_count;

		/* Advance painted time (divide by 2 safely) */
		ls_paintedtime += (snd_linear_count >> 1);
	}
}

/*
===================
S_TransferPaintBuffer

===================
*/
#ifdef SP_GAME
static void S_TransferPaintBuffer(const int endtime)
{
	const auto pbuf = (unsigned long*)dma.buffer;

	if (s_testsound->integer)
	{
		// write a fixed sine wave
		const int count = endtime - s_paintedtime;
		for (int i = 0; i < count; i++)
			paintbuffer[i].left = paintbuffer[i].right = static_cast<int>(sin((static_cast<double>(s_paintedtime) + i) * 0.1) * 20000 * 256);
#else
static void S_TransferPaintBuffer(int endtime)
{
	int 	out_idx = 0;
	int 	count = 0;
	int 	out_mask = 0;
	int* p = nullptr;
	int 	step = 0;
	int		val = 0;
	unsigned long* pbuf = nullptr;

	pbuf = (unsigned long*)dma.buffer;

	if (s_testsound->integer) {
		int		i = 0;
		int		count = 0;

		// write a fixed sine wave
		count = (endtime - s_paintedtime);
		for (i = 0; i < count; i++)
			paintbuffer[i].left = paintbuffer[i].right = (int)(sin((static_cast<double>(s_paintedtime) + i) * 0.1) * 20000 * 256);
#endif
	}

	if (dma.samplebits == 16 && dma.channels == 2)
	{	// optimized case
		// optimized case
		S_TransferStereo16(pbuf, endtime);
	}
	else
	{	// general case
#ifdef SP_GAME
		int val = 0;
		// general case
		auto p = (int*)paintbuffer;
		int count = (endtime - s_paintedtime) * dma.channels;
		const int out_mask = dma.samples - 1;
		int out_idx = s_paintedtime * dma.channels & out_mask;
		const int step = 3 - dma.channels;

		if (dma.samplebits == 16)
		{
			const auto out = (short*)pbuf;
#else
		p = (int*)paintbuffer;
		count = (endtime - s_paintedtime) * dma.channels;
		out_mask = dma.samples - 1;
		out_idx = s_paintedtime * dma.channels & out_mask;
		step = 3 - dma.channels;

		if (dma.samplebits == 16)
		{
			short* out = (short*)pbuf;
#endif
			while (count--)
			{
				val = *p >> 8;
				p += step;
				if (val > 0x7fff)
					val = 0x7fff;
				else if (val < (short)(0x8000))
					val = (short)(0x8000);
				out[out_idx] = (short)(val);
#ifdef SP_GAME
				out_idx = out_idx + 1 & out_mask;
			}
		}
		else if (dma.samplebits == 8)
		{
			const auto out = (unsigned char*)pbuf;
#else
				out_idx = (out_idx + 1) & out_mask;
			}
		}
		else if (dma.samplebits == 8)
		{
			unsigned char* out = (unsigned char*)pbuf;
#endif
			while (count--)
			{
				val = *p >> 8;
				p += step;
				if (val > 0x7fff)
					val = 0x7fff;
				else if (val < (short)(0x8000))
					val = (short)(0x8000);
				out[out_idx] = (short)((val >> 8) + 128);
#ifdef SP_GAME
				out_idx = out_idx + 1 & out_mask;
			}
		}
	}
}

/*
===============================================================================

CHANNEL MIXING

===============================================================================
*/
static void S_PaintChannelFrom16(const channel_t* ch, const sfx_t* sfx, const int count, int sampleOffset, const int buffer_offset)
{
	const int iLeftVol = ch->leftvol * snd_vol;
	const int iRightVol = ch->rightvol * snd_vol;

	portable_samplepair_t* pSamplesDest = &paintbuffer[buffer_offset];

	for (int i = 0; i < count; i++)
	{
		const int iData = sfx->pSoundData[sampleOffset++];

		pSamplesDest[i].left += iData * iLeftVol >> 8;
		pSamplesDest[i].right += iData * iRightVol >> 8;
	}
}

static void S_PaintChannelFromMP3(channel_t* ch, const sfx_t* sc, int count, const int sampleOffset, const int buffer_offset)
{
	int data = 0;
	static short tempMP3Buffer[PAINTBUFFER_SIZE];

	MP3Stream_GetSamples(ch, sampleOffset, count, tempMP3Buffer, qfalse); // qfalse = not stereo

	const int leftvol = ch->leftvol * snd_vol;
	const int rightvol = ch->rightvol * snd_vol;
	signed short* sfx = tempMP3Buffer;

	portable_samplepair_t* samp = &paintbuffer[buffer_offset];

	while (count & 3)
	{
		data = *sfx;
		samp->left += data * leftvol >> 8;
		samp->right += data * rightvol >> 8;

		sfx++;
		samp++;
		count--;
	}

	for (int i = 0; i < count; i += 4)
	{
		data = sfx[i];
		samp[i].left += data * leftvol >> 8;
		samp[i].right += data * rightvol >> 8;

		data = sfx[i + 1];
		samp[i + 1].left += data * leftvol >> 8;
		samp[i + 1].right += data * rightvol >> 8;

		data = sfx[i + 2];
		samp[i + 2].left += data * leftvol >> 8;
		samp[i + 2].right += data * rightvol >> 8;

		data = sfx[i + 3];
		samp[i + 3].left += data * leftvol >> 8;
		samp[i + 3].right += data * rightvol >> 8;
	}
}

// subroutinised to save code dup (called twice)	-ste
//
static void ChannelPaint(channel_t* ch, const sfx_t* sc, const int count, const int sampleOffset, const int buffer_offset)
{
#else
				out_idx = (out_idx + 1) & out_mask;
			}
		}
	}
}

/*
===============================================================================

CHANNEL MIXING

===============================================================================
*/
static void S_PaintChannelFrom16(channel_t* ch, const sfx_t* sfx, int count, int sampleOffset, int buffer_offset)
{
	portable_samplepair_t* pSamplesDest = nullptr;
	int iData = 0;
	float ofst = sampleOffset;

	int iLeftVol = ch->leftvol * snd_vol;
	int iRightVol = ch->rightvol * snd_vol;

	pSamplesDest = &paintbuffer[buffer_offset];

	for (int i = 0; i < count; i++)
	{
		iData = sfx->pSoundData[(int)ofst];

		pSamplesDest[i].left += (iData * iLeftVol) >> 8;
		pSamplesDest[i].right += (iData * iRightVol) >> 8;
		if (ch->doppler && ch->dopplerScale > 1) {
			ofst += 1 * ch->dopplerScale;
		}
		else {
			ofst++;
		}
	}
}

static void S_PaintChannelFromMP3(channel_t* ch, const sfx_t* sc, int count, int sampleOffset, int buffer_offset)
{
	int data = 0;
	int leftvol = 0, rightvol = 0;
	signed short* sfx = nullptr;
	int	i = 0;
	portable_samplepair_t* samp = nullptr;
	static short tempMP3Buffer[PAINTBUFFER_SIZE];

	MP3Stream_GetSamples(ch, sampleOffset, count, tempMP3Buffer, qfalse);	// qfalse = not stereo

	leftvol = ch->leftvol * snd_vol;
	rightvol = ch->rightvol * snd_vol;
	sfx = tempMP3Buffer;

	samp = &paintbuffer[buffer_offset];

	while (count & 3) {
		data = *sfx;
		samp->left += (data * leftvol) >> 8;
		samp->right += (data * rightvol) >> 8;

		sfx++;
		samp++;
		count--;
	}

	for (i = 0; i < count; i += 4) {
		data = sfx[i];
		samp[i].left += (data * leftvol) >> 8;
		samp[i].right += (data * rightvol) >> 8;

		data = sfx[i + 1];
		samp[i + 1].left += (data * leftvol) >> 8;
		samp[i + 1].right += (data * rightvol) >> 8;

		data = sfx[i + 2];
		samp[i + 2].left += (data * leftvol) >> 8;
		samp[i + 2].right += (data * rightvol) >> 8;

		data = sfx[i + 3];
		samp[i + 3].left += (data * leftvol) >> 8;
		samp[i + 3].right += (data * rightvol) >> 8;
	}
}

// subroutinised to save code dup (called twice)	-ste
//
static void ChannelPaint(channel_t* ch, sfx_t* sc, int count, int sampleOffset, int buffer_offset)
{
#endif
	switch (sc->eSoundCompressionMethod)
	{
	case ct_16:

		S_PaintChannelFrom16(ch, sc, count, sampleOffset, buffer_offset);
		break;

	case ct_MP3:

		S_PaintChannelFromMP3(ch, sc, count, sampleOffset, buffer_offset);
		break;

	default:

		assert(0); // debug aid, ignored in release. FIXME: Should we ERR_DROP here for badness-catch?
		break;
	}
}

#ifdef SP_GAME
void S_PaintChannels(const int endtime)
{
	int i = 0;
	int sampleOffset = 0;
	int normal_vol = 0;

	snd_vol = normal_vol = s_volume->value * 256.0f;
	const int voice_vol = s_volumeVoice->value * 256.0f;

	while (s_paintedtime < endtime)
	{
		// if paintbuffer is smaller than DMA buffer
		// we may need to fill it multiple times
		int end = endtime;
#else
void S_PaintChannels(int endtime)
{
	int 	i = 0;
	int 	end = 0;
	channel_t* ch = nullptr;
	sfx_t* sc = nullptr;
	int		ltime = 0, count = 0;
	int		sampleOffset = 0;
	int	normal_vol = 0, voice_vol = 0;

	snd_vol = normal_vol = s_volume->value * 256;
	voice_vol = (int)(s_volumeVoice->value * 256);

	//Com_Printf ("%i to %i\n", s_paintedtime, endtime);
	while (s_paintedtime < endtime) {
		// if paintbuffer is smaller than DMA buffer
		// we may need to fill it multiple times
		end = endtime;
#endif
		if (endtime - s_paintedtime > PAINTBUFFER_SIZE)
		{
			end = s_paintedtime + PAINTBUFFER_SIZE;
		}

		// clear the paint buffer to either music or zeros
		if (s_rawend < s_paintedtime)
		{
			if (s_rawend)
			{
				//Com_DPrintf ("background sound underrun\n");
			}
			memset(paintbuffer, 0, (static_cast<unsigned long long>(end) - s_paintedtime) * sizeof(portable_samplepair_t));
		}
		else
		{
#ifdef SP_GAME
			const int stop = end < s_rawend ? end : s_rawend;

			for (i = s_paintedtime; i < stop; i++)
			{
				const int s = i & MAX_RAW_SAMPLES - 1;
#else
			// copy from the streaming sound source
			int		s = 0;
			int		stop = 0;

			stop = (end < s_rawend) ? end : s_rawend;

			for (i = s_paintedtime; i < stop; i++) {
				s = i & (MAX_RAW_SAMPLES - 1);
#endif
				paintbuffer[i - s_paintedtime] = s_rawsamples[s];
			}
			for (; i < end; i++)
			{
				paintbuffer[i - s_paintedtime].left =
					paintbuffer[i - s_paintedtime].right = 0;
			}
		}

		// paint in the channels.
#ifdef SP_GAME
		channel_t* ch = s_channels;
		for (i = 0; i < MAX_CHANNELS; i++, ch++)
		{
			if (!ch->thesfx || ch->leftvol < 0.25 && ch->rightvol < 0.25)
			{
#else
		ch = s_channels;
		for (i = 0; i < MAX_CHANNELS; i++, ch++) {
			if (!ch->thesfx || (ch->leftvol < 0.25 && ch->rightvol < 0.25)) {
#endif
				continue;
			}

			if (ch->entchannel == CHAN_VOICE || ch->entchannel == CHAN_VOICE_ATTEN || ch->entchannel ==
				CHAN_VOICE_GLOBAL)
				snd_vol = voice_vol;
			else
				snd_vol = normal_vol;

#ifdef SP_GAME
			int ltime = s_paintedtime;
			const sfx_t* sc = ch->thesfx;
#else
			ltime = s_paintedtime;
			sc = ch->thesfx;
#endif

			// we might have to make 2 passes if it is
			//	a looping sound effect and the end of
			//	the sameple is hit...
			//
			do
			{
				if (ch->loopSound)
				{
					sampleOffset = ltime % sc->iSoundLengthInSamples;
				}
				else
				{
					sampleOffset = ltime - ch->startSample;
				}

#ifdef SP_GAME
				int count = end - ltime;
#else
				count = end - ltime;
				if (ch->doppler && ch->dopplerScale > 1) {
					if (sampleOffset + (count * ch->dopplerScale) > sc->iSoundLengthInSamples) {
						count = (sc->iSoundLengthInSamples - sampleOffset) / ch->dopplerScale;

						// avoid infinite loop once length of remaining pSoundData (numerator)
						//	is smaller than dopplerScale (denominator), resulting in 0.
						if (count == 0) {
							break;
						}
					}
				}
				else {
#endif
				if (sampleOffset + count > sc->iSoundLengthInSamples)
				{
					count = sc->iSoundLengthInSamples - sampleOffset;
				}
#ifndef SP_GAME
				}
#endif

				if (count > 0)
				{
					ChannelPaint(ch, sc, count, sampleOffset, ltime - s_paintedtime);
					ltime += count;
				}
			} while (ltime < end && ch->loopSound);
		}
#ifndef SP_GAME
		// (DH 2026-12-07) voice chat: the game ducked while someone talks, the voices on top
		S_VoipPaint(paintbuffer, s_paintedtime, end);
#endif
		// transfer out according to DMA format
		S_TransferPaintBuffer(end);
		s_paintedtime = end;
	}
}
