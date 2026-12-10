/*
===========================================================================
Copyright (C) 2026, MovieDuels contributors

This file is part of the MovieDuels source code (based on OpenJK).

This program is free software; you can redistribute it and/or modify it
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

// cl_voip.cpp -- (DH 2026-12-07) MP voice chat, client side.
//
// Sending:   microphone (SDL2 capture, 48 kHz mono) -> mic gain -> echo cancellation (SpeexDSP: what this game plays
//            through the speakers - the others' voices and the game sound, taken from the mixer - out of the
//            microphone again) -> RNNoise (neural noise suppression; its speech probability also drives voice
//            activation) -> automatic gain control -> soft limiter -> push-to-talk (+voip) or voice activation ->
//            Opus (20 ms frames, in-band FEC) -> clc_voip in the next client packet.
// Receiving: svc_voip -> one Opus decoder per talking player (lost frames rebuilt from the next one's FEC or
//            concealed) -> a stream per player in the software mixer (48 kHz -> the mixer's rate, linear), the game
//            sound ducked while someone talks; team radio is heard flat, "near" voices (and with cl_voip3D 1 all)
//            from where the player stands.
// HUD:       cl_voipSpeakers (who talks, a hex bit mask of client numbers, the own one while sending),
//            cl_voipSending and cl_voipLevel for the cgame (name + icon on the left, icon above heads).
// Commands:  +voip, voip devices | test | mute | unmute | muteall | unmuteall | volume | list | status.
// Nothing is sent unless the server announces sv_voipProtocol, and the server sends nothing to a client that does
// not announce cl_voipProtocol: old programs on either side are never sent the new commands.

#include "client.h"
#include "cl_voip.h"
#include "snd_local.h"

#include <SDL.h>
#include <opus.h>
#include <rnnoise.h>
#include <speex/speex_echo.h>
#include <speex/speex_preprocess.h>

#include <chrono>
#include <cmath>
#include <cstring>
#include <cstdint>

extern vec3_t s_entityPosition[MAX_GENTITIES];
extern int s_soundStarted;
extern int s_soundtime; // the mixer sample the sound device plays now
void S_SpatializeOrigin(const vec3_t origin, float master_vol, int* left_vol, int* right_vol, int channel);

namespace
{
	constexpr int VOIP_RATE = 48000;
	constexpr int VOIP_FRAME = 960; // 20 ms: one Opus frame
	constexpr int VOIP_BLOCK = 480; // 10 ms: one RNNoise frame
	constexpr int VOIP_DECODE_MAX = 5760; // the longest Opus frame (120 ms)
	constexpr int VOIP_OUT_MAX = 25; // 500 ms of frames may wait for client packets
	constexpr int VOIP_SELF_STREAM = MAX_CLIENTS; // "voip test": the own voice back
	constexpr int VOIP_STREAMS = MAX_CLIENTS + 1;
	constexpr int VOIP_RING = 16384; // samples per stream at the mixer's rate (a power of two)
	constexpr int VOIP_SPEAK_MSEC = 600; // a player counts as talking this long after his last frame (bridges the short
	                                     // pauses between sentences, so his name does not blink in the list)
	constexpr int VOIP_PTT_TAIL_MSEC = 250; // push-to-talk keeps sending this long after the key is let go
	constexpr int VOIP_VAD_HOLD_MSEC = 400; // voice activation keeps sending this long after the last speech
	constexpr int VOIP_REF_RING = 1 << 17; // echo reference: 2.7 s of what the mixer plays, mono, 48 kHz
	constexpr int VOIP_ECHO_REALIGN = VOIP_RATE / 10; // the microphone is this far off the mixer (a stall): line up anew

	// a steady clock that follows the sound device: where a stream of microphone samples lies in the echo reference.
	// The device's play position is only known in steps (its buffer) and the microphone delivers in steps too, so each
	// look is off by up to a step (and by the frame's timing). Two devices run at a fixed rate to each other (each has
	// its own quartz), so the looks lie on a straight line: it is fitted through them (old looks fading out), its slope
	// is the rate (reference samples per microphone sample), and the clock creeps towards it, so the canceller sees a
	// steady echo path.
	struct voipClock_t
	{
		double S, Sx, Sy, Sxx, Sxy; // the looks' weighted sums, relative to x0 / y0
		double x0, y0;
		long long count; // microphone samples taken in so far
		long long posIndex; // the microphone sample the clock's position belongs to
		double pos; // its reference index (fractional)
		double rate;
		double prior; // the rate known before the line started (1 at first, the measured one after a stall)
		double priorWeight; // how much it counts, as the spread of the looks it stands for
		double lineOff; // for "voip status": the line minus the clock at the last look
		int startTime, lastTime;
		qboolean valid;
		qboolean settled; // the line has run long enough for its rate to count after a stall
	};

	struct voipOutFrame_t
	{
		int generation;
		int sequence;
		int len;
		byte data[VOIP_MAX_FRAME_BYTES];
	};

	struct voipSpeaker_t
	{
		OpusDecoder* dec;
		qboolean known;
		int generation;
		int nextSeq;
		int lastTime; // cls.realtime of his last frame
		int target;
	};

	struct voipStream_t
	{
		portable_samplepair_t* ring;
		int start; // first valid sample (mixer time)
		int end; // one past the last
		float phase; // resampling position carried over to the next piece
		float last; // last input sample of the piece before
	};

	struct voipState_t
	{
		// what the server allows
		qboolean serverVoip;
		int serverRules;

		// recording
		SDL_AudioDeviceID dev;
		qboolean sdlAudioStarted; // we started SDL's audio subsystem ourselves
		int devRetryTime;
		qboolean devFailPrinted;
		qboolean pttDown;
		qboolean pttEver; // the key was used: keep the microphone open from now on
		int pttReleaseTime;
		DenoiseState* denoise;
		OpusEncoder* enc;
		int encBitrate;
		float in[VOIP_BLOCK];
		int inFill;
		float frame[VOIP_FRAME];
		int frameFill;
		float frameSpeech;
		float prevFrame[VOIP_FRAME]; // pre-roll for voice activation: the start of the first word
		qboolean prevFrameValid;
		qboolean talking;
		int vadHoldUntil;
		int generation;
		int sequence;
		float agcLevel;
		float agcGain;
		float level;

		// waiting for the next client packet
		voipOutFrame_t out[VOIP_OUT_MAX];
		int outCount;

		// "voip test" and the test input
		qboolean loopback;
		OpusDecoder* loopDec;
		int loopGeneration;
		short* testPcm;
		int testSamples;
		int testPos;
		int testClock;
		char testName[MAX_QPATH];

		// receiving
		voipSpeaker_t spk[MAX_CLIENTS];
		qboolean muted[MAX_CLIENTS];
		char mutedName[MAX_CLIENTS][MAX_NAME_LENGTH];
		float playerVolume[MAX_CLIENTS];

		// mixer
		voipStream_t stream[VOIP_STREAMS];
		float duckGain;

		// echo cancellation
		float* refRing; // what the mixer plays (voices and game), mono -1..1, 48 kHz, at index refWrite - 1 and before
		long long refWrite; // next 48 kHz index (index = mixer time * 48000 / the mixer's rate)
		int refNextMixTime; // the mixer time the next painted piece should start at (else the mixer started over)
		float refPrevSample; // the last mixer sample of the piece before
		qboolean refValid;
		voipClock_t micClock; // the microphone's samples in the reference
		long long echoBlockStart; // the microphone sample the block being filled starts with
		SpeexEchoState* echo;
		SpeexPreprocessState* echoPre; // only its residual echo suppression
		int echoTail; // the filter length it was made with (samples)
		double echoMicEnergy; // for "voip status": microphone and output energy while the speakers play
		double echoOutEnergy;
		int echoBlocks;
		double echoMicros; // for "voip status": time the canceller took
		int echoNoRefBlocks;
		int echoRealigns; // for "voip status": line-ups after a stall
		int clockStartReal; // for "voip status": real time and sound device time when the canceller started
		int clockStartSound;
		voipClock_t testEchoClock; // the simulated speakers (cl_voipTestEcho): the test input's samples in the reference

		// HUD cvars as last set
		char speakersValue[24];
		int sendingValue;
		int levelValue;

		// test dumps (raw 48 kHz mono 16 bit)
		fileHandle_t dumpSend;
		fileHandle_t dumpRecv;
		fileHandle_t dumpEcho; // stereo: the microphone before the canceller, the speakers' sound it is given
	};

	voipState_t voip;
	qboolean voipInitialized = qfalse;

	cvar_t* cl_voip;
	cvar_t* cl_voipMode;
	cvar_t* cl_voipTarget;
	cvar_t* cl_voipVADThreshold;
	cvar_t* cl_voipNoiseSuppression;
	cvar_t* cl_voipAGC;
	cvar_t* cl_voipGain;
	cvar_t* cl_voipVolume;
	cvar_t* cl_voipDuck;
	cvar_t* cl_voipBitrate;
	cvar_t* cl_voipDevice;
	cvar_t* cl_voip3D;
	cvar_t* cl_voipProtocol;
	cvar_t* cl_voipTestFile;
	cvar_t* cl_voipDumpSend;
	cvar_t* cl_voipDumpRecv;
	cvar_t* cl_voipDumpEcho;
	cvar_t* cl_voipDebug;
	cvar_t* cl_voipEchoCancel;
	cvar_t* cl_voipEchoTail;
	cvar_t* cl_voipEchoSuppress;
	cvar_t* cl_voipTestEcho;

	// wall clock in ms: the same for every program on this PC, so a sender's and a receiver's lines can be compared
	long long CL_VoipWallMsec(void)
	{
		return std::chrono::duration_cast<std::chrono::milliseconds>(
			std::chrono::system_clock::now().time_since_epoch()).count();
	}
}

/*
===============================================================================

players

===============================================================================
*/

static const char* CL_VoipPlayerInfo(const int clientNum)
{
	if (clientNum < 0 || clientNum >= MAX_CLIENTS)
	{
		return "";
	}
	const int offset = cl.gameState.stringOffsets[CS_PLAYERS + clientNum];
	return offset ? cl.gameState.stringData + offset : "";
}

static void CL_VoipPlayerName(const int clientNum, char* out, const int outSize)
{
	const char* info = CL_VoipPlayerInfo(clientNum);
	Q_strncpyz(out, info[0] ? Info_ValueForKey(info, "n") : "", outSize);
}

static qboolean CL_VoipIsMuted(const int clientNum)
{
	if (clientNum < 0 || clientNum >= MAX_CLIENTS || !voip.muted[clientNum])
	{
		return qfalse;
	}
	char name[MAX_NAME_LENGTH];
	CL_VoipPlayerName(clientNum, name, sizeof name);
	if (strcmp(name, voip.mutedName[clientNum]))
	{
		voip.muted[clientNum] = qfalse; // someone else has his slot now
		voip.playerVolume[clientNum] = 1.0f;
		return qfalse;
	}
	return qtrue;
}

// a player by client number or by (a unique piece of) his name, -1 when none or more than one fit
static int CL_VoipFindPlayer(const char* arg)
{
	if (!arg || !arg[0])
	{
		return -1;
	}
	qboolean digits = qtrue;
	for (const char* p = arg; *p; p++)
	{
		if (*p < '0' || *p > '9')
		{
			digits = qfalse;
		}
	}
	if (digits)
	{
		const int n = atoi(arg);
		return n >= 0 && n < MAX_CLIENTS && CL_VoipPlayerInfo(n)[0] ? n : -1;
	}
	char want[MAX_NAME_LENGTH];
	Q_strncpyz(want, arg, sizeof want);
	Q_StripColor(want);
	Q_strlwr(want);
	int found = -1;
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		char name[MAX_NAME_LENGTH];
		CL_VoipPlayerName(i, name, sizeof name);
		if (!name[0])
		{
			continue;
		}
		Q_StripColor(name);
		Q_strlwr(name);
		if (strstr(name, want))
		{
			if (found >= 0)
			{
				return -2; // more than one
			}
			found = i;
		}
	}
	return found;
}

/*
===============================================================================

mixer streams

===============================================================================
*/

static void CL_VoipStreamPush(const int index, const short* pcm, const int n, const float volume, const float lscale,
	const float rscale)
{
	if (!s_soundStarted || dma.speed <= 0 || n <= 0)
	{
		return;
	}
	voipStream_t* st = &voip.stream[index];
	if (!st->ring)
	{
		st->ring = new portable_samplepair_t[VOIP_RING];
		st->start = st->end = 0;
	}

	const int prebuffer = dma.speed * 60 / 1000; // a little room for the next packets to come in
	const int maxAhead = dma.speed * 250 / 1000; // never more delay than this
	if (st->end < s_paintedtime)
	{
		// starting (again): the mixer has played everything before
		st->start = st->end = s_paintedtime + prebuffer;
		st->phase = 0.0f;
		st->last = pcm[0];
	}
	else if (st->end - s_paintedtime > maxAhead)
	{
		return; // a burst of late packets: this piece is dropped to keep the delay short
	}

	const float step = static_cast<float>(VOIP_RATE) / dma.speed;
	const float vl = volume * lscale;
	const float vr = volume * rscale;
	float q = st->phase;
	while (q < n)
	{
		const int i = static_cast<int>(q);
		const float frac = q - i;
		const float a = i == 0 ? st->last : pcm[i - 1];
		const float b = pcm[i];
		const float v = (a + (b - a) * frac) * 256.0f; // the paint buffer holds samples * 256
		portable_samplepair_t* d = &st->ring[st->end & VOIP_RING - 1];
		d->left = static_cast<int>(v * vl);
		d->right = static_cast<int>(v * vr);
		st->end++;
		q += step;
	}
	st->phase = q - n;
	st->last = pcm[n - 1];
}

// the finished mix of a painted piece (the paint buffer holds samples * 256), mono -1..1
static float CL_VoipMixMono(const portable_samplepair_t* p)
{
	return Com_Clamp(-1.0f, 1.0f, static_cast<float>(p->left + p->right) * (0.5f / (256.0f * 32768.0f)));
}

// echo cancellation: keep what the speakers will play, at 48 kHz (linear resampling from the mixer's rate), indexed by
// mixer time, so the microphone can be lined up with it. The mixer paints again from just ahead of the play position
// every frame (s_mixPreStep), over what it painted the frame before: the newest paint is what the device plays, so an
// overlapping piece simply overwrites the reference from where it starts.
static void CL_VoipEchoReference(const portable_samplepair_t* buffer, const int startTime, const int count)
{
	if (!voip.refRing || count <= 0 || dma.speed <= 0)
	{
		return;
	}
	const long long first = (static_cast<long long>(startTime) * VOIP_RATE + dma.speed - 1) / dma.speed; // its first index
	if (!voip.refValid || first > voip.refWrite + VOIP_RATE / 4 || first < voip.refWrite - VOIP_REF_RING / 2)
	{
		// the first piece, or the mixer started over (sound restart, a long stall): the microphone lines up anew
		voip.refWrite = first;
		voip.refPrevSample = CL_VoipMixMono(&buffer[0]);
		voip.refValid = qtrue;
		voip.micClock.valid = qfalse;
		voip.testEchoClock.valid = qfalse;
	}
	else if (startTime != voip.refNextMixTime)
	{
		// painted over (or a small gap, filled with the piece's first sample): write on from the piece's start
		const float hold = CL_VoipMixMono(&buffer[0]);
		while (voip.refWrite < first)
		{
			voip.refRing[voip.refWrite++ & VOIP_REF_RING - 1] = hold;
		}
		voip.refWrite = first;
	}
	const double step = static_cast<double>(dma.speed) / VOIP_RATE;
	for (;;)
	{
		const double rel = voip.refWrite * step - startTime; // where this 48 kHz sample lies in the piece (>= -1)
		const int i = static_cast<int>(floor(rel));
		if (i + 1 >= count)
		{
			break;
		}
		const float f = static_cast<float>(rel - i);
		const float a = i < 0 ? voip.refPrevSample : CL_VoipMixMono(&buffer[i]);
		const float b = CL_VoipMixMono(&buffer[i + 1]);
		voip.refRing[voip.refWrite & VOIP_REF_RING - 1] = a + (b - a) * f;
		voip.refWrite++;
	}
	voip.refPrevSample = CL_VoipMixMono(&buffer[count - 1]);
	voip.refNextMixTime = startTime + count;
}

// the reference at the fractional positions [from, to] is all there
static qboolean CL_VoipEchoHasReference(const double from, const double to)
{
	return voip.refValid && floor(from) >= voip.refWrite - (VOIP_REF_RING - VOIP_RATE / 4) && floor(to) + 1 < voip.refWrite
		? qtrue : qfalse;
}

// the reference at a fractional index (linear)
static float CL_VoipEchoRefAt(const double pos)
{
	const double fl = floor(pos);
	const long long i = static_cast<long long>(fl);
	const float f = static_cast<float>(pos - fl);
	const float a = voip.refRing[i & VOIP_REF_RING - 1];
	return a + (voip.refRing[i + 1 & VOIP_REF_RING - 1] - a) * f;
}

// the reference index (fractional) of a microphone sample
static double CL_VoipClockAt(const voipClock_t* c, const long long index)
{
	return c->pos + static_cast<double>(index - c->posIndex) * c->rate;
}

// one look at the device: the newest of the 'pending' microphone samples still to come in (taken = how many of them
// come in now) was recorded at device position now48 (48 kHz reference index). forget: seconds after which old looks
// count a third; creep: seconds the clock takes to go most of the way to the line. qtrue when it lined up anew.
// Tried on the looks of a hidden game and on made-up real devices (10 ms steps, frame jitter, hitches): after 20 s the
// clock is a few samples off the true line and moves less than a sample per second (the loop before moved 7 to 120).
static qboolean CL_VoipClockLook(voipClock_t* c, const double now48, const int pending, const int taken, const double forget,
	const double creep)
{
	const long long x = c->count + pending;
	const int now = cls.realtime;
	if (!c->valid || fabs(now48 - CL_VoipClockAt(c, x)) > VOIP_ECHO_REALIGN)
	{
		if (c->settled)
		{
			// after a stall the devices' rates are still what they were: the new line starts out with the measured
			// rate, counting as much as 20 s of looks (simulated: 5 to 10 times steadier in the first seconds)
			c->prior = c->rate;
			c->priorWeight = 1e14;
		}
		else
		{
			c->rate = c->prior = 1.0;
			c->priorWeight = 0.0;
		}
		c->S = 1.0;
		c->Sx = c->Sy = c->Sxx = c->Sxy = 0.0;
		c->x0 = static_cast<double>(x);
		c->y0 = now48;
		c->posIndex = x;
		c->pos = now48;
		c->lineOff = 0.0;
		c->startTime = c->lastTime = now;
		c->count += taken;
		c->valid = qtrue;
		return qtrue;
	}
	const double dt = (now - c->lastTime) * 0.001;
	c->lastTime = now;
	const double keep = exp(-dt / forget);
	c->S *= keep;
	c->Sx *= keep;
	c->Sy *= keep;
	c->Sxx *= keep;
	c->Sxy *= keep;
	const double dx = static_cast<double>(x) - c->x0, dy = now48 - c->y0;
	c->S += 1.0;
	c->Sx += dx;
	c->Sy += dy;
	c->Sxx += dx * dx;
	c->Sxy += dx * dy;

	double p = CL_VoipClockAt(c, x);
	const double age = (now - c->startTime) * 0.001;
	const double mx = c->Sx / c->S, my = c->Sy / c->S;
	const double cxx = c->Sxx - c->Sx * mx, cxy = c->Sxy - c->Sx * my; // the looks' spread and co-spread
	if (c->priorWeight > 0.0 || (age >= 1.0 && cxx > c->S))
	{
		const double slope = (cxy + c->priorWeight * c->prior) / (cxx + c->priorWeight);
		c->lineOff = c->y0 + my + slope * (dx - mx) - p;
		// while the line is young it is followed faster
		const double tc = age / 4.0 < 0.5 ? 0.5 : age / 4.0 > creep ? creep : age / 4.0;
		p += c->lineOff * (dt < tc ? dt / tc : 1.0);
		c->rate = slope < 0.9 ? 0.9 : slope > 1.1 ? 1.1 : slope;
	}
	else
	{
		// the first second: no line yet, the device is followed directly (smoothed)
		c->lineOff = now48 - p;
		p += c->lineOff * (dt < 0.5 ? dt / 0.5 : 1.0);
	}
	c->posIndex = x;
	c->pos = p;
	c->count += taken;
	if (age >= 20.0)
	{
		c->settled = qtrue;
	}
	if (fabs(dx) > 1e7)
	{
		// keep the sums' numbers small: their origin moves to this look
		c->Sxx += dx * dx * c->S - 2.0 * dx * c->Sx;
		c->Sxy += dx * dy * c->S - dx * c->Sy - dy * c->Sx;
		c->Sx -= dx * c->S;
		c->Sy -= dy * c->S;
		c->x0 += dx;
		c->y0 += dy;
	}
	return qfalse;
}

void S_VoipPaint(portable_samplepair_t* buffer, const int startTime, const int endTime)
{
	if (!voipInitialized || endTime <= startTime)
	{
		return;
	}
	const int count = endTime - startTime;

	qboolean any = qfalse;
	for (int s = 0; s < VOIP_STREAMS; s++)
	{
		const voipStream_t* st = &voip.stream[s];
		if (st->ring && st->end > startTime && st->start < endTime)
		{
			any = qtrue;
			break;
		}
	}

	// duck the game while someone talks: down in 80 ms, back up in 400 ms
	const float duckTarget = any ? Com_Clamp(0.0f, 1.0f, cl_voipDuck->value) : 1.0f;
	if (voip.duckGain < 0.999f || duckTarget < 0.999f)
	{
		const float stepDown = 1.0f / (dma.speed * 0.08f);
		const float stepUp = 1.0f / (dma.speed * 0.4f);
		for (int i = 0; i < count; i++)
		{
			if (voip.duckGain > duckTarget)
			{
				voip.duckGain = voip.duckGain - stepDown > duckTarget ? voip.duckGain - stepDown : duckTarget;
			}
			else if (voip.duckGain < duckTarget)
			{
				voip.duckGain = voip.duckGain + stepUp < duckTarget ? voip.duckGain + stepUp : duckTarget;
			}
			buffer[i].left = static_cast<int>(buffer[i].left * voip.duckGain);
			buffer[i].right = static_cast<int>(buffer[i].right * voip.duckGain);
		}
	}

	for (int s = 0; any && s < VOIP_STREAMS; s++)
	{
		const voipStream_t* st = &voip.stream[s];
		if (!st->ring)
		{
			continue;
		}
		const int from = st->start > startTime ? st->start : startTime;
		const int to = st->end < endTime ? st->end : endTime;
		for (int t = from; t < to; t++)
		{
			const portable_samplepair_t* v = &st->ring[t & VOIP_RING - 1];
			buffer[t - startTime].left += v->left;
			buffer[t - startTime].right += v->right;
		}
	}

	// the finished mix (game, music, voices) is what the speakers play: the echo canceller's reference
	CL_VoipEchoReference(buffer, startTime, count);
}

// a decoded piece of a player's (or the own test) voice into the mixer
static void CL_VoipPlay(const int stream, const short* pcm, const int n, const int target)
{
	float volume = cl_voipVolume->value;
	float lscale = 1.0f, rscale = 1.0f;
	if (stream < MAX_CLIENTS)
	{
		volume *= voip.playerVolume[stream];
		if ((target == VOIP_TARGET_NEAR || cl_voip3D->integer) && cls.state == CA_ACTIVE)
		{
			int left = 255, right = 255;
			S_SpatializeOrigin(s_entityPosition[stream], 255, &left, &right, CHAN_VOICE_ATTEN);
			lscale = left / 255.0f;
			rscale = right / 255.0f;
			if (target != VOIP_TARGET_NEAR)
			{
				// team radio in 3D: the direction, but never fading out with the distance
				const float loudest = lscale > rscale ? lscale : rscale;
				if (loudest < 0.6f)
				{
					const float up = 0.6f / (loudest > 0.01f ? loudest : 0.01f);
					lscale = loudest > 0.01f ? lscale * up : 0.6f;
					rscale = loudest > 0.01f ? rscale * up : 0.6f;
				}
			}
		}
		if (voip.dumpRecv)
		{
			FS_Write(pcm, n * sizeof(short), voip.dumpRecv);
		}
	}
	CL_VoipStreamPush(stream, pcm, n, volume, lscale, rscale);
}

/*
===============================================================================

receiving

===============================================================================
*/

static void CL_VoipReceiveFrame(const int sender, const int target, const int generation, const int seq,
	const byte* data, const int len)
{
	voipSpeaker_t* sp = &voip.spk[sender];
	if (!sp->dec)
	{
		int err = OPUS_OK;
		sp->dec = opus_decoder_create(VOIP_RATE, 1, &err);
		if (err != OPUS_OK || !sp->dec)
		{
			sp->dec = nullptr;
			return;
		}
	}
	if (!sp->known || generation != sp->generation || cls.realtime - sp->lastTime > 1000)
	{
		// a new talk burst: a fresh decoder state, as the sender's encoder starts fresh too
		opus_decoder_ctl(sp->dec, OPUS_RESET_STATE);
		sp->known = qtrue;
		sp->generation = generation;
		sp->nextSeq = seq;
	}
	const int diff = seq - sp->nextSeq & 0xFFFF;
	if (diff >= 0x8000)
	{
		return; // an old or doubled frame
	}

	static short pcm[VOIP_DECODE_MAX];
	if (diff > 0 && diff <= 3)
	{
		// frames lost on the way: the one just before this is rebuilt from this frame's FEC, older ones concealed
		for (int k = 0; k < diff; k++)
		{
			const int n = k == diff - 1
				? opus_decode(sp->dec, data, len, pcm, VOIP_FRAME, 1)
				: opus_decode(sp->dec, nullptr, 0, pcm, VOIP_FRAME, 0);
			if (n > 0)
			{
				CL_VoipPlay(sender, pcm, n, target);
			}
		}
	}
	const int n = opus_decode(sp->dec, data, len, pcm, VOIP_DECODE_MAX, 0);
	if (n > 0)
	{
		CL_VoipPlay(sender, pcm, n, target);
	}
	sp->nextSeq = seq + 1 & 0xFFFF;
	sp->lastTime = cls.realtime;
	sp->target = target;
}

void CL_VoipParse(msg_t* msg)
{
	const int sender = MSG_ReadByte(msg);
	const int target = MSG_ReadByte(msg);
	const int generation = MSG_ReadByte(msg);
	const int sequence = MSG_ReadShort(msg) & 0xFFFF;
	const int frames = MSG_ReadByte(msg);
	const int dataLen = MSG_ReadShort(msg);
	if (frames < 1 || frames > VOIP_MAX_FRAMES || dataLen < 2 || dataLen > VOIP_MAX_DATA)
	{
		Com_Error(ERR_DROP, "CL_VoipParse: bad voice packet (%i frames, %i bytes)", frames, dataLen);
	}
	byte data[VOIP_MAX_DATA];
	MSG_ReadData(msg, data, dataLen);

	if (!voipInitialized || !cl_voip->integer || sender < 0 || sender >= MAX_CLIENTS || sender == clc.clientNum
		|| CL_VoipIsMuted(sender))
	{
		return;
	}
	int pos = 0;
	for (int f = 0; f < frames; f++)
	{
		if (pos + 2 > dataLen)
		{
			return;
		}
		const int size = data[pos] | data[pos + 1] << 8;
		pos += 2;
		if (size < 1 || pos + size > dataLen)
		{
			return;
		}
		CL_VoipReceiveFrame(sender, target, generation, sequence + f & 0xFFFF, data + pos, size);
		pos += size;
	}
	if (cl_voipDebug->integer && dma.speed > 0)
	{
		// how much of this voice waits in the mixer now: it is heard after that
		const voipStream_t* st = &voip.stream[sender];
		const int queued = st->ring && st->end > s_paintedtime ? (st->end - s_paintedtime) * 1000 / dma.speed : 0;
		Com_Printf("[VOIP] recv from %i gen %i seq %i frames %i wall %lld queued %i ms\n", sender, generation, sequence, frames,
			CL_VoipWallMsec(), queued);
	}
}

void CL_VoipSystemInfo(const char* systemInfo)
{
	if (!voipInitialized)
	{
		return;
	}
	voip.serverVoip = !Q_stricmp(Info_ValueForKey(systemInfo, "sv_voipProtocol"), VOIP_PROTOCOL) ? qtrue : qfalse;
	voip.serverRules = atoi(Info_ValueForKey(systemInfo, "sv_voipRules"));
}

/*
===============================================================================

sending

===============================================================================
*/

static qboolean CL_VoipMaySend(void)
{
	return cl_voip->integer && voip.serverVoip && cls.state == CA_ACTIVE && !clc.demoplaying ? qtrue : qfalse;
}

static int CL_VoipTargetCode(void)
{
	if (!Q_stricmp(cl_voipTarget->string, "all"))
	{
		return VOIP_TARGET_ALL;
	}
	if (!Q_stricmp(cl_voipTarget->string, "near"))
	{
		return VOIP_TARGET_NEAR;
	}
	return VOIP_TARGET_TEAM;
}

void CL_VoipWritePacket(msg_t* msg)
{
	if (!voipInitialized || !voip.outCount)
	{
		return;
	}
	if (!CL_VoipMaySend())
	{
		voip.outCount = 0;
		return;
	}
	// one packet carries consecutive frames of one talk burst
	const voipOutFrame_t* first = &voip.out[0];
	int n = 1;
	while (n < voip.outCount && n < VOIP_MAX_FRAMES && voip.out[n].generation == first->generation
		&& voip.out[n].sequence == (first->sequence + n & 0xFFFF))
	{
		n++;
	}
	int dataLen = 0;
	for (int i = 0; i < n; i++)
	{
		dataLen += 2 + voip.out[i].len;
	}
	MSG_WriteByte(msg, clc_voip);
	MSG_WriteByte(msg, CL_VoipTargetCode());
	MSG_WriteByte(msg, first->generation);
	MSG_WriteShort(msg, first->sequence);
	MSG_WriteByte(msg, n);
	MSG_WriteShort(msg, dataLen);
	for (int i = 0; i < n; i++)
	{
		MSG_WriteByte(msg, voip.out[i].len & 0xFF);
		MSG_WriteByte(msg, voip.out[i].len >> 8);
		MSG_WriteData(msg, voip.out[i].data, voip.out[i].len);
	}
	if (cl_voipDebug->integer)
	{
		Com_Printf("[VOIP] send gen %i seq %i frames %i bytes %i wall %lld\n", first->generation, first->sequence, n, dataLen,
			CL_VoipWallMsec());
	}
	voip.outCount -= n;
	if (voip.outCount)
	{
		memmove(voip.out, &voip.out[n], voip.outCount * sizeof(voipOutFrame_t));
	}
}

static void CL_VoipEncode(const float* pcm)
{
	if (!voip.enc)
	{
		return;
	}
	const int bitrate = static_cast<int>(Com_Clamp(8000.0f, 96000.0f, cl_voipBitrate->value));
	if (bitrate != voip.encBitrate)
	{
		opus_encoder_ctl(voip.enc, OPUS_SET_BITRATE(bitrate));
		voip.encBitrate = bitrate;
	}
	byte packet[VOIP_MAX_FRAME_BYTES];
	const int len = opus_encode_float(voip.enc, pcm, VOIP_FRAME, packet, sizeof packet);
	if (len <= 0)
	{
		return;
	}
	const int seq = voip.sequence;
	voip.sequence = voip.sequence + 1 & 0xFFFF;

	if (voip.loopback)
	{
		// "voip test": the own voice back through the whole chain, codec included
		if (!voip.loopDec)
		{
			int err = OPUS_OK;
			voip.loopDec = opus_decoder_create(VOIP_RATE, 1, &err);
			if (err != OPUS_OK)
			{
				voip.loopDec = nullptr;
			}
		}
		if (voip.loopDec)
		{
			if (voip.loopGeneration != voip.generation)
			{
				opus_decoder_ctl(voip.loopDec, OPUS_RESET_STATE);
				voip.loopGeneration = voip.generation;
			}
			static short out[VOIP_DECODE_MAX];
			const int n = opus_decode(voip.loopDec, packet, len, out, VOIP_DECODE_MAX, 0);
			if (n > 0)
			{
				CL_VoipPlay(VOIP_SELF_STREAM, out, n, VOIP_TARGET_TEAM);
			}
		}
	}

	if (!CL_VoipMaySend())
	{
		return;
	}
	if (voip.outCount == VOIP_OUT_MAX)
	{
		// no packets went out for half a second: the oldest frame goes
		memmove(voip.out, &voip.out[1], (VOIP_OUT_MAX - 1) * sizeof(voipOutFrame_t));
		voip.outCount--;
	}
	voipOutFrame_t* f = &voip.out[voip.outCount++];
	f->generation = voip.generation;
	f->sequence = seq;
	f->len = len;
	memcpy(f->data, packet, len);
}

// a whole 20 ms frame is cleaned: is he talking, then encode it
static void CL_VoipFrameReady(void)
{
	const int now = cls.realtime;
	qboolean want;
	if (cl_voipMode->integer == 1)
	{
		if (voip.frameSpeech >= cl_voipVADThreshold->value)
		{
			voip.vadHoldUntil = now + VOIP_VAD_HOLD_MSEC;
		}
		want = now < voip.vadHoldUntil ? qtrue : qfalse;
	}
	else
	{
		want = voip.pttDown || now - voip.pttReleaseTime < VOIP_PTT_TAIL_MSEC ? qtrue : qfalse;
	}
	if (!CL_VoipMaySend() && !voip.loopback)
	{
		want = qfalse;
	}

	if (want && !voip.talking)
	{
		// a new talk burst: the decoders on the other side start fresh with the new generation
		voip.talking = qtrue;
		voip.generation = voip.generation + 1 & 0xFF;
		if (voip.enc)
		{
			opus_encoder_ctl(voip.enc, OPUS_RESET_STATE);
		}
		if (cl_voipMode->integer == 1 && voip.prevFrameValid)
		{
			CL_VoipEncode(voip.prevFrame); // the 20 ms before the speech was heard: the start of the word
		}
	}
	else if (!want && voip.talking)
	{
		voip.talking = qfalse;
	}
	if (voip.talking)
	{
		CL_VoipEncode(voip.frame);
	}
	memcpy(voip.prevFrame, voip.frame, sizeof voip.frame);
	voip.prevFrameValid = qtrue;
	voip.frameFill = 0;
	voip.frameSpeech = 0.0f;
}

/*
===============================================================================

echo cancellation

===============================================================================
*/

static void CL_VoipEchoStop(void)
{
	if (voip.echoPre)
	{
		speex_preprocess_state_destroy(voip.echoPre);
		voip.echoPre = nullptr;
	}
	if (voip.echo)
	{
		speex_echo_state_destroy(voip.echo);
		voip.echo = nullptr;
	}
	voip.micClock.valid = qfalse;
}

// the canceller (cl_voipEchoCancel) and the reference ring it needs (also for cl_voipTestEcho)
static void CL_VoipEchoUpdate(const qboolean testEcho)
{
	const qboolean wantCancel = cl_voipEchoCancel->integer && s_soundStarted && dma.speed > 0 ? qtrue : qfalse;
	if ((wantCancel || testEcho) && !voip.refRing)
	{
		voip.refRing = new float[VOIP_REF_RING]();
		voip.refValid = qfalse;
	}
	const int tail = static_cast<int>(Com_Clamp(50.0f, 500.0f, cl_voipEchoTail->value)) * (VOIP_RATE / 1000);
	if (voip.echo && (!wantCancel || tail != voip.echoTail))
	{
		CL_VoipEchoStop();
	}
	if (wantCancel && !voip.echo)
	{
		voip.echo = speex_echo_state_init(VOIP_BLOCK, tail);
		int rate = VOIP_RATE;
		speex_echo_ctl(voip.echo, SPEEX_ECHO_SET_SAMPLING_RATE, &rate);
		voip.echoPre = speex_preprocess_state_init(VOIP_BLOCK, VOIP_RATE);
		int off = 0;
		speex_preprocess_ctl(voip.echoPre, SPEEX_PREPROCESS_SET_DENOISE, &off); // RNNoise does that
		speex_preprocess_ctl(voip.echoPre, SPEEX_PREPROCESS_SET_AGC, &off); // and our gain control this
		speex_preprocess_ctl(voip.echoPre, SPEEX_PREPROCESS_SET_VAD, &off);
		speex_preprocess_ctl(voip.echoPre, SPEEX_PREPROCESS_SET_DEREVERB, &off);
		speex_preprocess_ctl(voip.echoPre, SPEEX_PREPROCESS_SET_ECHO_STATE, voip.echo);
		voip.echoTail = tail;
		voip.micClock.valid = qfalse;
		voip.clockStartReal = cls.realtime;
		voip.clockStartSound = s_soundtime;
		cl_voipEchoSuppress->modified = qtrue;
	}
	if (voip.echoPre && cl_voipEchoSuppress->modified)
	{
		cl_voipEchoSuppress->modified = qfalse;
		// what the filter leaves of the echo is pressed down per frequency band by this much (less while you talk)
		int suppress = -static_cast<int>(Com_Clamp(0.0f, 60.0f, cl_voipEchoSuppress->value));
		int active = suppress * 3 / 8;
		speex_preprocess_ctl(voip.echoPre, SPEEX_PREPROCESS_SET_ECHO_SUPPRESS, &suppress);
		speex_preprocess_ctl(voip.echoPre, SPEEX_PREPROCESS_SET_ECHO_SUPPRESS_ACTIVE, &active);
	}
}

// line the microphone up with the reference. pending = how many microphone samples are still to come in (the queue,
// with the piece about to come in at its start), taken = the piece's size: the newest queued sample was recorded just
// now, while the device played mixer sample s_soundtime. The sound only really comes out of the speakers a little
// later and reaches the microphone later still: that delay is what the canceller's filter (cl_voipEchoTail) finds.
static void CL_VoipEchoAlign(const int pending, const int taken)
{
	if (!voip.refRing || !voip.refValid || dma.speed <= 0)
	{
		voip.micClock.valid = qfalse;
		return;
	}
	const qboolean wasValid = voip.micClock.valid;
	const double now48 = static_cast<double>(s_soundtime) * VOIP_RATE / dma.speed;
	voip.echoBlockStart = voip.micClock.count - voip.inFill;
	if (CL_VoipClockLook(&voip.micClock, now48, pending, taken, 300.0, 20.0) && voip.echo)
	{
		// the first line-up, or a stall (map load, the device dropped audio): the filter learns the room again
		speex_echo_state_reset(voip.echo);
		if (wasValid)
		{
			voip.echoRealigns++;
		}
	}
}

// the microphone block in 16-bit range: the speakers' sound taken out
static void CL_VoipEchoCancelBlock(float* s)
{
	if (!voip.echo || !voip.micClock.valid)
	{
		return;
	}
	const double pos = CL_VoipClockAt(&voip.micClock, voip.echoBlockStart);
	const double rate = voip.micClock.rate;
	if (!CL_VoipEchoHasReference(pos, pos + VOIP_BLOCK * rate))
	{
		voip.echoNoRefBlocks++;
		return;
	}
	spx_int16_t rec[VOIP_BLOCK], play[VOIP_BLOCK], out[VOIP_BLOCK];
	float playEnergy = 0.0f;
	for (int i = 0; i < VOIP_BLOCK; i++)
	{
		rec[i] = static_cast<spx_int16_t>(Com_Clamp(-32767.0f, 32767.0f, s[i]));
		const float p = CL_VoipEchoRefAt(pos + i * rate) * 32767.0f;
		play[i] = static_cast<spx_int16_t>(p);
		playEnergy += p * p;
	}
	if (voip.dumpEcho)
	{
		spx_int16_t both[VOIP_BLOCK * 2];
		for (int i = 0; i < VOIP_BLOCK; i++)
		{
			both[i * 2] = rec[i];
			both[i * 2 + 1] = play[i];
		}
		FS_Write(both, sizeof both, voip.dumpEcho);
	}
	const auto t0 = std::chrono::steady_clock::now();
	speex_echo_cancellation(voip.echo, rec, play, out);
	if (cl_voipEchoSuppress->value > 0.0f)
	{
		speex_preprocess_run(voip.echoPre, out);
	}
	voip.echoMicros += std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count();
	double mic = 0.0, res = 0.0;
	for (int i = 0; i < VOIP_BLOCK; i++)
	{
		mic += static_cast<double>(rec[i]) * rec[i];
		res += static_cast<double>(out[i]) * out[i];
		s[i] = out[i];
	}
	if (playEnergy > VOIP_BLOCK * 300.0f * 300.0f) // the speakers play something (about -40 dBFS or more)
	{
		voip.echoMicEnergy += mic;
		voip.echoOutEnergy += res;
	}
	voip.echoBlocks++;
}

// the next microphone block
static void CL_VoipEchoNextBlock(void)
{
	voip.echoBlockStart += VOIP_BLOCK;
}

// cl_voipTestEcho "<gain> <delay ms>": the test input gets what the speakers play added, as a microphone in a room
// would hear it (the delay, two weaker reflections, a little speaker distortion). The simulated speakers play on a
// clock of their own that never forgets and creeps slowly: a straight line, as a real device's quartz would give.
static void CL_VoipTestEchoAdd(float* buf, const int n)
{
	float gain = 0.0f, delayMs = 0.0f;
	if (sscanf(cl_voipTestEcho->string, "%f %f", &gain, &delayMs) < 1 || gain <= 0.0f || !voip.refRing || !voip.refValid
		|| dma.speed <= 0)
	{
		voip.testEchoClock.valid = qfalse;
		return;
	}
	const double delay = Com_Clamp(0.0f, 400.0f, delayMs) * (VOIP_RATE / 1000);
	const double r1 = VOIP_RATE * 0.007, r2 = VOIP_RATE * 0.017;
	const double now48 = static_cast<double>(s_soundtime) * VOIP_RATE / dma.speed;
	voipClock_t* c = &voip.testEchoClock;
	CL_VoipClockLook(c, now48, n, n, 1e9, 60.0);
	const double p0 = CL_VoipClockAt(c, c->count - n) - delay; // the piece's first sample
	if (CL_VoipEchoHasReference(p0 - r2, p0 + n * c->rate))
	{
		for (int i = 0; i < n; i++)
		{
			const double p = p0 + i * c->rate;
			const float x = CL_VoipEchoRefAt(p) + 0.5f * CL_VoipEchoRefAt(p - r1) + 0.25f * CL_VoipEchoRefAt(p - r2);
			buf[i] += tanhf(gain * x * 1.2f) / 1.2f;
		}
	}
}

// 10 ms of microphone (-1..1): echo cancellation, noise suppression, gain control, limiter
static void CL_VoipProcessBlock(const float* in)
{
	float s[VOIP_BLOCK];
	const float gain = Com_Clamp(0.0f, 8.0f, cl_voipGain->value) * 32768.0f; // RNNoise works in 16-bit range
	for (int i = 0; i < VOIP_BLOCK; i++)
	{
		s[i] = in[i] * gain;
	}
	CL_VoipEchoCancelBlock(s);
	CL_VoipEchoNextBlock();

	float speech;
	if (voip.denoise)
	{
		float out[VOIP_BLOCK];
		speech = rnnoise_process_frame(voip.denoise, out, s);
		if (cl_voipNoiseSuppression->integer)
		{
			memcpy(s, out, sizeof s);
		}
	}
	else
	{
		speech = -1.0f; // decided by the level below
	}

	float sum = 0.0f;
	for (int i = 0; i < VOIP_BLOCK; i++)
	{
		sum += s[i] * s[i];
	}
	const float rms = sqrtf(sum / VOIP_BLOCK) / 32768.0f;
	if (speech < 0.0f)
	{
		speech = rms > 0.02f ? 1.0f : 0.0f;
	}

	// automatic gain control: the speech level towards -18 dBFS, between half and six times
	float agc = 1.0f;
	if (cl_voipAGC->integer)
	{
		if (speech > 0.6f && rms > 0.002f)
		{
			voip.agcLevel = voip.agcLevel * 0.97f + rms * 0.03f;
		}
		float wantGain = 0.125f / (voip.agcLevel > 0.005f ? voip.agcLevel : 0.005f);
		wantGain = Com_Clamp(0.5f, 6.0f, wantGain);
		voip.agcGain += (wantGain - voip.agcGain) * 0.05f;
		agc = voip.agcGain;
	}

	// back to -1..1 with a soft limiter above 0.9
	float sumOut = 0.0f;
	for (int i = 0; i < VOIP_BLOCK; i++)
	{
		float v = s[i] * agc / 32768.0f;
		const float a = fabsf(v);
		if (a > 0.9f)
		{
			const float soft = 0.9f + 0.1f * tanhf((a - 0.9f) / 0.1f);
			v = v < 0.0f ? -soft : soft;
		}
		voip.frame[voip.frameFill + i] = v;
		sumOut += v * v;
	}
	const float level = sqrtf(sumOut / VOIP_BLOCK);
	voip.level = level > voip.level * 0.85f ? level : voip.level * 0.85f;

	if (voip.dumpSend)
	{
		short pcm[VOIP_BLOCK];
		for (int i = 0; i < VOIP_BLOCK; i++)
		{
			pcm[i] = static_cast<short>(Com_Clamp(-32767.0f, 32767.0f, voip.frame[voip.frameFill + i] * 32767.0f));
		}
		FS_Write(pcm, sizeof pcm, voip.dumpSend);
	}

	voip.frameFill += VOIP_BLOCK;
	if (speech > voip.frameSpeech)
	{
		voip.frameSpeech = speech;
	}
	if (voip.frameFill == VOIP_FRAME)
	{
		CL_VoipFrameReady();
	}
}

static void CL_VoipInput(const float* samples, const int count)
{
	for (int i = 0; i < count; i++)
	{
		voip.in[voip.inFill++] = samples[i];
		if (voip.inFill == VOIP_BLOCK)
		{
			CL_VoipProcessBlock(voip.in);
			voip.inFill = 0;
		}
	}
}

/*
===============================================================================

microphone

===============================================================================
*/

static qboolean CL_VoipStartProcessing(void)
{
	if (!voip.denoise)
	{
		voip.denoise = rnnoise_create(nullptr);
		voip.agcLevel = 0.1f;
		voip.agcGain = 1.0f;
	}
	if (!voip.enc)
	{
		int err = OPUS_OK;
		voip.enc = opus_encoder_create(VOIP_RATE, 1, OPUS_APPLICATION_VOIP, &err);
		if (err != OPUS_OK || !voip.enc)
		{
			voip.enc = nullptr;
			Com_Printf(S_COLOR_YELLOW "Voice chat: the Opus encoder could not start (%s)\n", opus_strerror(err));
			return qfalse;
		}
		opus_encoder_ctl(voip.enc, OPUS_SET_SIGNAL(OPUS_SIGNAL_VOICE));
		opus_encoder_ctl(voip.enc, OPUS_SET_COMPLEXITY(8));
		opus_encoder_ctl(voip.enc, OPUS_SET_VBR(1));
		opus_encoder_ctl(voip.enc, OPUS_SET_INBAND_FEC(1));
		opus_encoder_ctl(voip.enc, OPUS_SET_PACKET_LOSS_PERC(10));
		opus_encoder_ctl(voip.enc, OPUS_SET_DTX(0));
		voip.encBitrate = 0;
	}
	return qtrue;
}

static void CL_VoipCloseCapture(void)
{
	if (voip.dev)
	{
		SDL_CloseAudioDevice(voip.dev);
		voip.dev = 0;
		Com_DPrintf("Voice chat: microphone closed\n");
	}
	voip.inFill = voip.frameFill = 0;
	voip.prevFrameValid = qfalse;
	voip.talking = qfalse;
	voip.level = 0.0f;
	voip.micClock.valid = qfalse;
}

static void CL_VoipOpenCapture(void)
{
	if (voip.dev || cls.realtime < voip.devRetryTime)
	{
		return;
	}
	if (!SDL_WasInit(SDL_INIT_AUDIO))
	{
		if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0)
		{
			Com_DPrintf("Voice chat: no audio (%s)\n", SDL_GetError()); // (DH 2026-12-10: developer only)
			voip.devRetryTime = cls.realtime + 10000;
			return;
		}
		voip.sdlAudioStarted = qtrue;
	}
	// (DH 2026-12-10) Is there a recording device at all? SDL keeps that list itself (Windows tells it when one is plugged
	// in or out), so asking costs nothing. Opening a device when there is none made Windows search for one, on this
	// thread, for up to a few seconds: the game stood still (0 - 1 fps) every time it looked again. Now it only looks
	// at the list until a microphone is there.
	if (SDL_GetNumAudioDevices(1) <= 0)
	{
		if (!voip.devFailPrinted)
		{
			Com_DPrintf("Voice chat: no microphone connected\n");
			voip.devFailPrinted = qtrue;
		}
		voip.devRetryTime = cls.realtime + 2000;
		return;
	}
	SDL_AudioSpec want = {};
	SDL_AudioSpec have = {};
	want.freq = VOIP_RATE;
	want.format = AUDIO_F32SYS;
	want.channels = 1;
	want.samples = VOIP_BLOCK;
	want.callback = nullptr; // queued: SDL_DequeueAudio
	const char* name = cl_voipDevice->string[0] ? cl_voipDevice->string : nullptr;
	voip.dev = SDL_OpenAudioDevice(name, 1, &want, &have, 0); // SDL converts to what we asked for
	if (!voip.dev)
	{
		// (DH 2026-12-10) no microphone (off, unplugged, no device): the game goes on with its normal sound and the
		// other players' voices, quietly - the reason is told with developer 1 only, and it is looked for again now and then
		if (!voip.devFailPrinted)
		{
			Com_DPrintf("Voice chat: no microphone (%s)\n", SDL_GetError());
			voip.devFailPrinted = qtrue;
		}
		voip.devRetryTime = cls.realtime + 60000; // (a device that is there but will not open: not tried again so soon)
		return;
	}
	voip.devFailPrinted = qfalse;
	Com_Printf("Voice chat: microphone %s\n", name ? name : "(Windows default)");
	SDL_PauseAudioDevice(voip.dev, 0);
}

static void CL_VoipReadCapture(void)
{
	if (!voip.dev)
	{
		return;
	}
	// (DH 2026-12-10) the microphone was switched off or unplugged: Windows removes it and SDL stops the device for good
	// - nothing more came in, also after it was switched on again (only a new map, which opens it again, brought the
	// voice back). Closed here; CL_VoipOpenCapture looks for one again (SDL's device list, every 2 s).
	if (SDL_GetAudioDeviceStatus(voip.dev) == SDL_AUDIO_STOPPED)
	{
		Com_DPrintf("Voice chat: the microphone is gone\n");
		CL_VoipCloseCapture();
		voip.devRetryTime = cls.realtime + 2000;
		return;
	}
	static float buf[VOIP_BLOCK * 16];
	Uint32 avail = SDL_GetQueuedAudioSize(voip.dev);
	// after a long stall (map load) only the last half second is kept
	const Uint32 keep = VOIP_RATE / 2 * sizeof(float);
	while (avail > keep)
	{
		const Uint32 drop = avail - keep < sizeof buf ? avail - keep : static_cast<Uint32>(sizeof buf);
		SDL_DequeueAudio(voip.dev, buf, drop - drop % sizeof(float));
		avail = SDL_GetQueuedAudioSize(voip.dev);
		if (drop < sizeof(float))
		{
			break;
		}
	}
	while (avail >= sizeof(float) * VOIP_BLOCK)
	{
		Uint32 want = avail < sizeof buf ? avail : static_cast<Uint32>(sizeof buf);
		want -= want % (sizeof(float) * VOIP_BLOCK);
		const int pending = static_cast<int>(avail / sizeof(float)); // the newest queued sample was recorded just now
		const Uint32 got = SDL_DequeueAudio(voip.dev, buf, want);
		if (!got)
		{
			break;
		}
		CL_VoipEchoAlign(pending, static_cast<int>(got / sizeof(float)));
		CL_VoipInput(buf, got / sizeof(float));
		avail = SDL_GetQueuedAudioSize(voip.dev);
	}
}

// cl_voipTestFile: a 48 kHz mono 16-bit WAV from the game folders instead of the microphone, at real time, looped
static void CL_VoipLoadTestFile(void)
{
	if (!Q_stricmp(cl_voipTestFile->string, voip.testName))
	{
		return;
	}
	Q_strncpyz(voip.testName, cl_voipTestFile->string, sizeof voip.testName);
	delete[] voip.testPcm;
	voip.testPcm = nullptr;
	voip.testSamples = voip.testPos = 0;
	if (!voip.testName[0])
	{
		return;
	}
	void* file = nullptr;
	const int len = FS_ReadFile(voip.testName, &file);
	if (len <= 44 || !file)
	{
		Com_Printf(S_COLOR_YELLOW "Voice chat: test file %s not found\n", voip.testName);
		return;
	}
	const byte* b = static_cast<const byte*>(file);
	int pos = 12, channels = 0, rate = 0, bits = 0;
	const byte* pcm = nullptr;
	int pcmLen = 0;
	while (pos + 8 <= len)
	{
		const int size = b[pos + 4] | b[pos + 5] << 8 | b[pos + 6] << 16 | b[pos + 7] << 24;
		if (!memcmp(b + pos, "fmt ", 4) && pos + 24 <= len)
		{
			channels = b[pos + 10] | b[pos + 11] << 8;
			rate = b[pos + 12] | b[pos + 13] << 8 | b[pos + 14] << 16 | b[pos + 15] << 24;
			bits = b[pos + 22] | b[pos + 23] << 8;
		}
		else if (!memcmp(b + pos, "data", 4))
		{
			pcm = b + pos + 8;
			pcmLen = size < len - pos - 8 ? size : len - pos - 8;
			break;
		}
		pos += 8 + size + (size & 1);
	}
	if (!pcm || channels != 1 || rate != VOIP_RATE || bits != 16)
	{
		Com_Printf(S_COLOR_YELLOW "Voice chat: test file %s must be a 48 kHz mono 16-bit WAV\n", voip.testName);
	}
	else
	{
		voip.testSamples = pcmLen / 2;
		voip.testPcm = new short[voip.testSamples];
		memcpy(voip.testPcm, pcm, voip.testSamples * 2);
		voip.testClock = cls.realtime;
		Com_Printf("Voice chat: test input %s (%.1f s)\n", voip.testName, voip.testSamples / static_cast<float>(VOIP_RATE));
	}
	FS_FreeFile(file);
}

static void CL_VoipReadTestFile(void)
{
	int due = (cls.realtime - voip.testClock) * (VOIP_RATE / 1000);
	if (due <= 0)
	{
		return;
	}
	if (due > VOIP_RATE / 2)
	{
		due = VOIP_RATE / 2;
	}
	voip.testClock += due / (VOIP_RATE / 1000);
	static float buf[VOIP_RATE / 2];
	for (int i = 0; i < due; i++)
	{
		buf[i] = voip.testPcm[voip.testPos] / 32768.0f;
		voip.testPos = (voip.testPos + 1) % voip.testSamples;
	}
	CL_VoipTestEchoAdd(buf, due);
	CL_VoipEchoAlign(due, due);
	CL_VoipInput(buf, due);
}

static void CL_VoipOpenDump(cvar_t* var, fileHandle_t* handle)
{
	if (!var->modified)
	{
		return;
	}
	var->modified = qfalse;
	if (*handle)
	{
		FS_FCloseFile(*handle);
		*handle = 0;
	}
	if (var->string[0])
	{
		if (Q_stricmp(COM_GetExtension(var->string), "raw"))
		{
			Com_Printf(S_COLOR_YELLOW "Voice chat: %s must name a .raw file\n", var->name);
			return;
		}
		*handle = FS_FOpenFileWrite(var->string);
	}
}

/*
===============================================================================

HUD cvars

===============================================================================
*/

static void CL_VoipUpdateHud(void)
{
	uint64_t mask = 0;
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		const voipSpeaker_t* sp = &voip.spk[i];
		if (sp->known && cls.realtime - sp->lastTime < VOIP_SPEAK_MSEC && !voip.muted[i])
		{
			mask |= 1ull << i;
		}
	}
	const int sending = voip.talking && (CL_VoipMaySend() || voip.loopback) ? 1 : 0;
	if (sending && clc.clientNum >= 0 && clc.clientNum < MAX_CLIENTS)
	{
		mask |= 1ull << clc.clientNum;
	}
	char value[24];
	Com_sprintf(value, sizeof value, "%016llx", static_cast<unsigned long long>(mask));
	if (strcmp(value, voip.speakersValue))
	{
		Q_strncpyz(voip.speakersValue, value, sizeof voip.speakersValue);
		Cvar_Set("cl_voipSpeakers", value);
	}
	if (sending != voip.sendingValue)
	{
		voip.sendingValue = sending;
		Cvar_Set("cl_voipSending", va("%i", sending));
	}
	const int level = voip.dev || voip.testPcm ? static_cast<int>(Com_Clamp(0.0f, 1.0f, voip.level * 3.0f) * 20.0f) : 0;
	if (level != voip.levelValue)
	{
		voip.levelValue = level;
		Cvar_Set("cl_voipLevel", va("%.2f", level / 20.0f));
	}
}

/*
===============================================================================

frame

===============================================================================
*/

void CL_VoipFrame(void)
{
	if (!voipInitialized)
	{
		return;
	}
	if (cl_voip->modified)
	{
		cl_voip->modified = qfalse;
		Cvar_Set("cl_voipProtocol", cl_voip->integer ? VOIP_PROTOCOL : "");
	}
	CL_VoipOpenDump(cl_voipDumpSend, &voip.dumpSend);
	CL_VoipOpenDump(cl_voipDumpRecv, &voip.dumpRecv);
	CL_VoipOpenDump(cl_voipDumpEcho, &voip.dumpEcho);
	CL_VoipLoadTestFile();

	const qboolean connected = CL_VoipMaySend();
	const qboolean wantInput = cl_voip->integer
		&& (voip.loopback || connected && (cl_voipMode->integer == 1 || voip.pttEver)) ? qtrue : qfalse;

	if (wantInput && CL_VoipStartProcessing())
	{
		CL_VoipEchoUpdate(voip.testPcm && cl_voipTestEcho->string[0] ? qtrue : qfalse);
		if (voip.testPcm)
		{
			// the test file stands in for the microphone (closing only when one is open: closing also empties the
			// half-filled blocks and ends the talk burst, which every frame cut the test input to pieces)
			if (voip.dev)
			{
				CL_VoipCloseCapture();
			}
			CL_VoipReadTestFile();
		}
		else
		{
			CL_VoipOpenCapture();
			CL_VoipReadCapture();
		}
	}
	else
	{
		if (voip.dev)
		{
			CL_VoipCloseCapture();
		}
		voip.talking = qfalse;
		voip.testClock = cls.realtime;
		voip.level = 0.0f;
		voip.micClock.valid = qfalse;
	}
	CL_VoipUpdateHud();
}

void CL_VoipDisconnect(void)
{
	if (!voipInitialized)
	{
		return;
	}
	voip.serverVoip = qfalse;
	voip.serverRules = 0;
	voip.outCount = 0;
	voip.talking = qfalse;
	voip.pttDown = qfalse;
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		voip.spk[i].known = qfalse;
	}
	for (int s = 0; s < VOIP_STREAMS; s++)
	{
		voip.stream[s].start = voip.stream[s].end = 0;
	}
	if (!voip.loopback)
	{
		CL_VoipCloseCapture();
	}
	CL_VoipUpdateHud();
}

/*
===============================================================================

commands

===============================================================================
*/

static void CL_VoipPushToTalkDown_f(void)
{
	voip.pttDown = qtrue;
	voip.pttEver = qtrue;
}

static void CL_VoipPushToTalkUp_f(void)
{
	if (voip.pttDown)
	{
		voip.pttReleaseTime = cls.realtime;
	}
	voip.pttDown = qfalse;
}

static void CL_VoipPrintUsage(void)
{
	Com_Printf("usage: voip <command>\n"
		"  devices                 list the microphones (cl_voipDevice picks one, \"\" = Windows default)\n"
		"  test                    hear yourself through the whole chain (again to stop)\n"
		"  mute <name|number>      stop hearing a player      unmute <name|number>\n"
		"  muteall / unmuteall\n"
		"  volume <name|number> <0..2>   how loud one player is\n"
		"  list                    the players, who talks, who is muted\n"
		"  status                  microphone, server, settings\n"
		"Push-to-talk: bind a key to +voip (bind v +voip). Voice activation: cl_voipMode 1.\n");
}

static void CL_VoipCommand_f(void)
{
	const char* cmd = Cmd_Argv(1);
	if (!cmd[0])
	{
		CL_VoipPrintUsage();
		return;
	}
	if (!Q_stricmp(cmd, "devices"))
	{
		if (!SDL_WasInit(SDL_INIT_AUDIO) && SDL_InitSubSystem(SDL_INIT_AUDIO) == 0)
		{
			voip.sdlAudioStarted = qtrue;
		}
		const int n = SDL_GetNumAudioDevices(1);
		Com_Printf("%i microphone(s):\n", n > 0 ? n : 0);
		for (int i = 0; i < n; i++)
		{
			const char* name = SDL_GetAudioDeviceName(i, 1);
			Com_Printf("  %s%s\n", name ? name : "?", name && !Q_stricmp(name, cl_voipDevice->string) ? "   <- cl_voipDevice" : "");
		}
		Com_Printf("set it with: cl_voipDevice \"<name>\"  (empty = Windows default)\n");
		return;
	}
	if (!Q_stricmp(cmd, "test"))
	{
		voip.loopback = voip.loopback ? qfalse : qtrue;
		Com_Printf(voip.loopback
			? "Voice test ON: you hear yourself as the others will (%s). \"voip test\" again to stop.\n"
			: "Voice test off.\n", cl_voipMode->integer == 1 ? "voice activation" : "hold your push-to-talk key");
		return;
	}
	if (!Q_stricmp(cmd, "mute") || !Q_stricmp(cmd, "unmute"))
	{
		const int who = CL_VoipFindPlayer(Cmd_Argv(2));
		if (who < 0)
		{
			Com_Printf(who == -2 ? "More than one player fits \"%s\" - use more of the name or the number (voip list)\n"
				: "No player \"%s\" (voip list)\n", Cmd_Argv(2));
			return;
		}
		const qboolean mute = !Q_stricmp(cmd, "mute") ? qtrue : qfalse;
		voip.muted[who] = mute;
		CL_VoipPlayerName(who, voip.mutedName[who], sizeof voip.mutedName[who]);
		if (mute)
		{
			voip.stream[who].end = voip.stream[who].start; // stop what is still playing
		}
		Com_Printf("%s %s" S_COLOR_WHITE "\n", mute ? "Muted" : "Unmuted", voip.mutedName[who]);
		return;
	}
	if (!Q_stricmp(cmd, "muteall") || !Q_stricmp(cmd, "unmuteall"))
	{
		const qboolean mute = !Q_stricmp(cmd, "muteall") ? qtrue : qfalse;
		for (int i = 0; i < MAX_CLIENTS; i++)
		{
			char name[MAX_NAME_LENGTH];
			CL_VoipPlayerName(i, name, sizeof name);
			if (name[0] && i != clc.clientNum)
			{
				voip.muted[i] = mute;
				Q_strncpyz(voip.mutedName[i], name, sizeof voip.mutedName[i]);
			}
			else if (!mute)
			{
				voip.muted[i] = qfalse;
			}
		}
		Com_Printf(mute ? "Everyone muted.\n" : "Everyone unmuted.\n");
		return;
	}
	if (!Q_stricmp(cmd, "volume"))
	{
		const int who = CL_VoipFindPlayer(Cmd_Argv(2));
		if (who < 0 || Cmd_Argc() < 4)
		{
			Com_Printf("usage: voip volume <name|number> <0..2>   (voip list shows the numbers)\n");
			return;
		}
		voip.playerVolume[who] = Com_Clamp(0.0f, 2.0f, atof(Cmd_Argv(3)));
		Com_Printf("Voice volume of player %i: %.2f\n", who, voip.playerVolume[who]);
		return;
	}
	if (!Q_stricmp(cmd, "list"))
	{
		for (int i = 0; i < MAX_CLIENTS; i++)
		{
			char name[MAX_NAME_LENGTH];
			CL_VoipPlayerName(i, name, sizeof name);
			if (!name[0])
			{
				continue;
			}
			const voipSpeaker_t* sp = &voip.spk[i];
			const qboolean talking = sp->known && cls.realtime - sp->lastTime < VOIP_SPEAK_MSEC ? qtrue : qfalse;
			Com_Printf("%2i  %s" S_COLOR_WHITE "%s%s%s\n", i, name, i == clc.clientNum ? "  (you)" : "",
				CL_VoipIsMuted(i) ? "  MUTED" : talking ? "  talking" : "",
				voip.playerVolume[i] != 1.0f ? va("  volume %.2f", voip.playerVolume[i]) : "");
		}
		return;
	}
	if (!Q_stricmp(cmd, "status"))
	{
		Com_Printf("voice chat %s; server: %s%s%s\n", cl_voip->integer ? "on" : "OFF (cl_voip 0)",
			voip.serverVoip ? "passes voice on" : "no voice chat",
			voip.serverRules & 1 ? ", all-talk" : "", voip.serverRules & 2 ? ", proximity allowed" : "");
		Com_Printf("microphone: %s; mode: %s; talking to: %s\n", voip.dev ? "open" : voip.testPcm ? "test file" : "closed",
			cl_voipMode->integer == 1 ? va("voice activation (threshold %.2f)", cl_voipVADThreshold->value) : "push-to-talk (+voip)",
			cl_voipTarget->string);
		Com_Printf("noise suppression %s, auto gain %s, mic gain %.2f, volume %.2f, game while someone talks %.0f%%, %i kbit/s\n",
			cl_voipNoiseSuppression->integer ? "on" : "off", cl_voipAGC->integer ? "on" : "off", cl_voipGain->value,
			cl_voipVolume->value, cl_voipDuck->value * 100.0f, cl_voipBitrate->integer / 1000);
		if (!cl_voipEchoCancel->integer)
		{
			Com_Printf("echo cancellation off (cl_voipEchoCancel 0)\n");
		}
		else if (!voip.echo)
		{
			Com_Printf("echo cancellation on, starts with the microphone\n");
		}
		else
		{
			const double removed = voip.echoMicEnergy > 0.0 && voip.echoOutEnergy > 0.0
				? 10.0 * log10(voip.echoMicEnergy / voip.echoOutEnergy) : 0.0;
			Com_Printf("echo cancellation on (%i ms): %.1f dB taken out of the microphone while the speakers played, "
				"%i blocks (%.0f us each for 10 ms), %i without the speakers' sound\n", voip.echoTail / (VOIP_RATE / 1000),
				removed, voip.echoBlocks, voip.echoBlocks > 0 ? voip.echoMicros / voip.echoBlocks : 0.0, voip.echoNoRefBlocks);
			const int realMs = cls.realtime - voip.clockStartReal;
			Com_Printf("  line-up: %i anew, rate %.5f, %+.0f samples off; sound device %.4f x real time over %.0f s\n",
				voip.echoRealigns, voip.micClock.rate, voip.micClock.lineOff,
				realMs > 0 && dma.speed > 0 ? (s_soundtime - voip.clockStartSound) * 1000.0 / dma.speed / realMs : 0.0,
				realMs / 1000.0);
		}
		return;
	}
	CL_VoipPrintUsage();
}

/*
===============================================================================

init / shutdown

===============================================================================
*/

void CL_VoipInit(void)
{
	memset(&voip, 0, sizeof voip);
	voip.pttReleaseTime = -100000; // otherwise push-to-talk counts as "just let go" for the first 250 ms
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		voip.playerVolume[i] = 1.0f;
	}
	voip.duckGain = 1.0f;
	voip.sendingValue = -1;
	voip.levelValue = -1;

	cl_voip = Cvar_Get("cl_voip", "1", CVAR_ARCHIVE, "Voice chat: 1 = on (talk with +voip, hear the others), 0 = off");
	cl_voipMode = Cvar_Get("cl_voipMode", "0", CVAR_ARCHIVE, "Voice chat: 0 = push-to-talk (+voip), 1 = voice activation");
	cl_voipTarget = Cvar_Get("cl_voipTarget", "team", CVAR_ARCHIVE,
		"Voice chat: who hears you - team, all (only where the server allows all-talk) or near (where it allows proximity)");
	cl_voipVADThreshold = Cvar_Get("cl_voipVADThreshold", "0.5", CVAR_ARCHIVE,
		"Voice chat: how sure the speech detector must be before voice activation sends (0..1)");
	cl_voipNoiseSuppression = Cvar_Get("cl_voipNoiseSuppression", "1", CVAR_ARCHIVE,
		"Voice chat: 1 = remove background noise (keyboard, fan, room) from your microphone");
	cl_voipAGC = Cvar_Get("cl_voipAGC", "1", CVAR_ARCHIVE, "Voice chat: 1 = keep your voice at an even loudness");
	cl_voipGain = Cvar_Get("cl_voipGain", "1", CVAR_ARCHIVE, "Voice chat: microphone gain before everything else");
	cl_voipVolume = Cvar_Get("cl_voipVolume", "1", CVAR_ARCHIVE, "Voice chat: how loud the others are");
	cl_voipDuck = Cvar_Get("cl_voipDuck", "0.5", CVAR_ARCHIVE, "Voice chat: game sound while someone talks (1 = not lowered)");
	cl_voipBitrate = Cvar_Get("cl_voipBitrate", "32000", CVAR_ARCHIVE, "Voice chat: Opus bit rate of your voice (8000-96000)");
	cl_voipDevice = Cvar_Get("cl_voipDevice", "", CVAR_ARCHIVE, "Voice chat: microphone name (voip devices), empty = Windows default");
	cl_voip3D = Cvar_Get("cl_voip3D", "0", CVAR_ARCHIVE, "Voice chat: 1 = hear team mates from the direction they stand in");
	cl_voipProtocol = Cvar_Get("cl_voipProtocol", cl_voip->integer ? VOIP_PROTOCOL : "", CVAR_USERINFO | CVAR_ROM,
		"Voice chat protocol this program speaks (set from cl_voip)");
	cl_voipTestFile = Cvar_Get("cl_voipTestFile", "", CVAR_TEMP | CVAR_PROTECTED,
		"Voice chat test: a 48 kHz mono 16-bit WAV in the game folders instead of the microphone");
	cl_voipDumpSend = Cvar_Get("cl_voipDumpSend", "", CVAR_TEMP | CVAR_PROTECTED,
		"Voice chat test: write the cleaned microphone to this .raw file (48 kHz mono 16 bit)");
	cl_voipDumpRecv = Cvar_Get("cl_voipDumpRecv", "", CVAR_TEMP | CVAR_PROTECTED,
		"Voice chat test: write the decoded voices to this .raw file (48 kHz mono 16 bit)");
	cl_voipDumpEcho = Cvar_Get("cl_voipDumpEcho", "", CVAR_TEMP | CVAR_PROTECTED,
		"Voice chat test: write the echo canceller's input to this .raw file (48 kHz stereo 16 bit: microphone, speakers)");
	cl_voipDebug = Cvar_Get("cl_voipDebug", "0", CVAR_TEMP,
		"Voice chat test: 1 = a console line for every voice packet sent and received (wall clock, for the delay)");
	cl_voipEchoCancel = Cvar_Get("cl_voipEchoCancel", "1", CVAR_ARCHIVE,
		"Voice chat: 1 = take what the game plays through your speakers (the others' voices, the game) out of your "
		"microphone, so the others do not hear themselves; not needed with headphones");
	cl_voipEchoTail = Cvar_Get("cl_voipEchoTail", "200", CVAR_ARCHIVE,
		"Voice chat: how long an echo the echo cancellation covers, in ms (50-500; longer for slow speakers or big rooms)");
	cl_voipEchoSuppress = Cvar_Get("cl_voipEchoSuppress", "40", CVAR_ARCHIVE,
		"Voice chat: how far what is left of the echo is pressed down afterwards, in dB (0 = not at all, up to 60; "
		"more presses harder but can make your voice sound thinner while others talk)");
	cl_voipTestEcho = Cvar_Get("cl_voipTestEcho", "", CVAR_TEMP | CVAR_PROTECTED,
		"Voice chat test: \"<gain> <delay ms>\" adds what the speakers play to the test file input, like a microphone "
		"in a room");
	Cvar_Get("cl_voipSpeakers", "0000000000000000", CVAR_ROM | CVAR_TEMP, "Voice chat: who talks (bit mask of client numbers, for the HUD)");
	Cvar_Get("cl_voipSending", "0", CVAR_ROM | CVAR_TEMP, "Voice chat: 1 while your voice goes out");
	Cvar_Get("cl_voipLevel", "0", CVAR_ROM | CVAR_TEMP, "Voice chat: your microphone level 0..1");
	Cvar_Get("cl_voipShowSpeakers", "1", CVAR_ARCHIVE, "Voice chat: 1 = show who talks on the left of the screen and above their heads");
	cl_voip->modified = qtrue;
	cl_voipDumpSend->modified = cl_voipDumpRecv->modified = cl_voipDumpEcho->modified = qtrue;

	Cmd_AddCommand("+voip", CL_VoipPushToTalkDown_f, "Voice chat: talk while the key is held");
	Cmd_AddCommand("-voip", CL_VoipPushToTalkUp_f);
	Cmd_AddCommand("voip", CL_VoipCommand_f, "Voice chat: devices, test, mute, unmute, muteall, unmuteall, volume, list, status");

	voipInitialized = qtrue;
}

void CL_VoipShutdown(void)
{
	if (!voipInitialized)
	{
		return;
	}
	CL_VoipCloseCapture();
	if (voip.sdlAudioStarted)
	{
		SDL_QuitSubSystem(SDL_INIT_AUDIO);
	}
	if (voip.enc)
	{
		opus_encoder_destroy(voip.enc);
	}
	if (voip.loopDec)
	{
		opus_decoder_destroy(voip.loopDec);
	}
	if (voip.denoise)
	{
		rnnoise_destroy(voip.denoise);
	}
	CL_VoipEchoStop();
	delete[] voip.refRing;
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		if (voip.spk[i].dec)
		{
			opus_decoder_destroy(voip.spk[i].dec);
		}
	}
	for (int s = 0; s < VOIP_STREAMS; s++)
	{
		delete[] voip.stream[s].ring;
	}
	delete[] voip.testPcm;
	if (voip.dumpSend)
	{
		FS_FCloseFile(voip.dumpSend);
	}
	if (voip.dumpRecv)
	{
		FS_FCloseFile(voip.dumpRecv);
	}
	if (voip.dumpEcho)
	{
		FS_FCloseFile(voip.dumpEcho);
	}
	Cmd_RemoveCommand("+voip");
	Cmd_RemoveCommand("-voip");
	Cmd_RemoveCommand("voip");
	memset(&voip, 0, sizeof voip);
	voipInitialized = qfalse;
}
