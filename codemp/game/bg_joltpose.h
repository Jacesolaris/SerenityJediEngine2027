/*
===========================================================================
The pose of a ragdoll of the physics, from the server to the clients (DH 2026-12-12: "mach mit MP weiter bis es in beiden
geht" - a crate thrown at an enemy buries him in MP as in single player). In MP the server's physics world moves the body
(game g_ragphys.c): the crates meet its limbs there, lie on them, are slowed by them. The clients draw it (cgame
cg_joltrag.c) - a ragdoll of their own would lie elsewhere on each of them, and a crate would stand in the air over it.

A pose entity goes with each such body: ET_INVISIBLE (a client of an older build passes it by and ragdolls the body as
before), s.generic1 JRP_MARK_ON or JRP_MARK_WAIT, s.otherEntityNum the body. ON: s.pos.trBase is where the body's pelvis
bone is (TR_INTERPOLATE), and 24 float fields (JRP_Word) carry the turn of each of its 16 turned bones (md_ragbody.h
MDR_TURNED) in the world, 24 bits a field: a whole number below 2^24 goes as it is (msg.cpp sends such a float whole).
WAIT: it will be one - a dead body whose death animation still runs -, the client makes no ragdoll of its own for it.

A turn goes as its three smallest parts (the largest one follows from them; which it is, 2 bits), 11 bits each, and a bit
for a bone whose axes are mirrored (the third one turned the other way: no turn can carry that). 16 x 36 bits = 576 = 24 x
24. The parts are off by at most 1/2900: a bone is turned at most a tenth of a degree off.
===========================================================================
*/
#pragma once

#define JRP_MARK_ON 211
#define JRP_MARK_WAIT 212
#define JRP_BONES 16
#define JRP_WORDS 24
#define JRP_WORD_BITS 24
#define JRP_PART_BITS 11
#define JRP_PART_MOST 2047
#define JRP_HALF_SQRT2 0.70710678f

// the field that carries word i
static float* JRP_Word(entityState_t* s, const int i)
{
	float* row = NULL;
	switch (i / 3)
	{
	case 0:
		row = s->pos.trDelta;
		break;
	case 1:
		row = s->apos.trBase;
		break;
	case 2:
		row = s->apos.trDelta;
		break;
	case 3:
		row = s->angles;
		break;
	case 4:
		row = s->angles2;
		break;
	case 5:
		row = s->origin;
		break;
	case 6:
		row = s->origin2;
		break;
	default:
		row = s->boneAngles1;
		break;
	}
	return &row[i % 3];
}

typedef struct jrpBits_s
{
	unsigned int word[JRP_WORDS];
	int bit;
} jrpBits_t;

static void JRP_Put(jrpBits_t* b, const unsigned int value, const int bits)
{
	int i;
	for (i = 0; i < bits && b->bit < JRP_WORDS * JRP_WORD_BITS; i++, b->bit++)
	{
		if (value >> i & 1u)
		{
			b->word[b->bit / JRP_WORD_BITS] |= 1u << b->bit % JRP_WORD_BITS;
		}
	}
}

static unsigned int JRP_Get(jrpBits_t* b, const int bits)
{
	unsigned int value = 0;
	int i;
	for (i = 0; i < bits && b->bit < JRP_WORDS * JRP_WORD_BITS; i++, b->bit++)
	{
		if (b->word[b->bit / JRP_WORD_BITS] >> b->bit % JRP_WORD_BITS & 1u)
		{
			value |= 1u << i;
		}
	}
	return value;
}

// a turn (x y z w) from axes (cols[k]: axis k in the world, of length 1, at right angles; a turn, not mirrored)
static void JRP_AxesTurn(const float cols[3][3], float q[4])
{
	// m[i][j] = cols[j][i]
	const float m00 = cols[0][0], m11 = cols[1][1], m22 = cols[2][2];
	const float m01 = cols[1][0], m10 = cols[0][1], m02 = cols[2][0], m20 = cols[0][2], m12 = cols[2][1], m21 = cols[1][2];
	const float trace = m00 + m11 + m22;
	float s, len;
	int i;
	if (trace > 0.0f)
	{
		s = sqrtf(trace + 1.0f) * 2.0f;
		q[3] = 0.25f * s;
		q[0] = (m21 - m12) / s;
		q[1] = (m02 - m20) / s;
		q[2] = (m10 - m01) / s;
	}
	else if (m00 > m11 && m00 > m22)
	{
		s = sqrtf(1.0f + m00 - m11 - m22) * 2.0f;
		q[3] = (m21 - m12) / s;
		q[0] = 0.25f * s;
		q[1] = (m01 + m10) / s;
		q[2] = (m02 + m20) / s;
	}
	else if (m11 > m22)
	{
		s = sqrtf(1.0f + m11 - m00 - m22) * 2.0f;
		q[3] = (m02 - m20) / s;
		q[0] = (m01 + m10) / s;
		q[1] = 0.25f * s;
		q[2] = (m12 + m21) / s;
	}
	else
	{
		s = sqrtf(1.0f + m22 - m00 - m11) * 2.0f;
		q[3] = (m10 - m01) / s;
		q[0] = (m02 + m20) / s;
		q[1] = (m12 + m21) / s;
		q[2] = 0.25f * s;
	}
	len = sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
	if (len < 1.0e-6f)
	{
		q[0] = q[1] = q[2] = 0.0f;
		q[3] = 1.0f;
		return;
	}
	for (i = 0; i < 4; i++)
	{
		q[i] /= len;
	}
}

// the axes of a turn (cols[k]: axis k in the world)
static void JRP_TurnAxes(const float q[4], float cols[3][3])
{
	const float x = q[0], y = q[1], z = q[2], w = q[3];
	cols[0][0] = 1.0f - 2.0f * (y * y + z * z);
	cols[0][1] = 2.0f * (x * y + w * z);
	cols[0][2] = 2.0f * (x * z - w * y);
	cols[1][0] = 2.0f * (x * y - w * z);
	cols[1][1] = 1.0f - 2.0f * (x * x + z * z);
	cols[1][2] = 2.0f * (y * z + w * x);
	cols[2][0] = 2.0f * (x * z + w * y);
	cols[2][1] = 2.0f * (y * z - w * x);
	cols[2][2] = 1.0f - 2.0f * (x * x + y * y);
}

// a bone's axes in the world (as read: about of length 1, about at right angles) into the bits
static void JRP_PutBone(jrpBits_t* b, const float axes[3][3])
{
	float cols[3][3], q[4], d, len, sign;
	int i, k, big = 0;
	unsigned int mirrored = 0;
	// at right angles, of length 1 (x as it is, y across it, z from them - the other way round when the bone is mirrored)
	for (k = 0; k < 3; k++)
	{
		cols[0][k] = axes[0][k];
	}
	len = sqrtf(cols[0][0] * cols[0][0] + cols[0][1] * cols[0][1] + cols[0][2] * cols[0][2]);
	len = len > 1.0e-6f ? len : 1.0f;
	for (k = 0; k < 3; k++)
	{
		cols[0][k] /= len;
	}
	d = axes[1][0] * cols[0][0] + axes[1][1] * cols[0][1] + axes[1][2] * cols[0][2];
	for (k = 0; k < 3; k++)
	{
		cols[1][k] = axes[1][k] - d * cols[0][k];
	}
	len = sqrtf(cols[1][0] * cols[1][0] + cols[1][1] * cols[1][1] + cols[1][2] * cols[1][2]);
	len = len > 1.0e-6f ? len : 1.0f;
	for (k = 0; k < 3; k++)
	{
		cols[1][k] /= len;
	}
	cols[2][0] = cols[0][1] * cols[1][2] - cols[0][2] * cols[1][1];
	cols[2][1] = cols[0][2] * cols[1][0] - cols[0][0] * cols[1][2];
	cols[2][2] = cols[0][0] * cols[1][1] - cols[0][1] * cols[1][0];
	if (cols[2][0] * axes[2][0] + cols[2][1] * axes[2][1] + cols[2][2] * axes[2][2] < 0.0f)
	{
		mirrored = 1; // (its z is x cross y turned round: sent as a turn whose z is x cross y)
	}
	JRP_AxesTurn((const float(*)[3])cols, q);
	for (i = 1; i < 4; i++)
	{
		if (fabsf(q[i]) > fabsf(q[big]))
		{
			big = i;
		}
	}
	sign = q[big] < 0.0f ? -1.0f : 1.0f;
	JRP_Put(b, (unsigned int)big, 2);
	for (i = 0; i < 4; i++)
	{
		float c;
		int v;
		if (i == big)
		{
			continue;
		}
		c = q[i] * sign / JRP_HALF_SQRT2;
		c = c < -1.0f ? -1.0f : c > 1.0f ? 1.0f : c;
		v = (int)((c * 0.5f + 0.5f) * (float)JRP_PART_MOST + 0.5f);
		v = v < 0 ? 0 : v > JRP_PART_MOST ? JRP_PART_MOST : v;
		JRP_Put(b, (unsigned int)v, JRP_PART_BITS);
	}
	JRP_Put(b, mirrored, 1);
}

// a bone's turn out of the bits; qtrue: its axes are mirrored (its z the other way round)
static qboolean JRP_GetBone(jrpBits_t* b, float q[4])
{
	const int big = (int)JRP_Get(b, 2);
	float sum = 0.0f;
	int i;
	for (i = 0; i < 4; i++)
	{
		if (i == big)
		{
			continue;
		}
		q[i] = ((float)JRP_Get(b, JRP_PART_BITS) / (float)JRP_PART_MOST * 2.0f - 1.0f) * JRP_HALF_SQRT2;
		sum += q[i] * q[i];
	}
	q[big] = sum < 1.0f ? sqrtf(1.0f - sum) : 0.0f;
	return JRP_Get(b, 1) ? qtrue : qfalse;
}

// the bones' axes into a pose entity's fields
static void JRP_Write(entityState_t* s, const float axes[JRP_BONES][3][3])
{
	jrpBits_t b;
	int i;
	memset(&b, 0, sizeof b);
	for (i = 0; i < JRP_BONES; i++)
	{
		JRP_PutBone(&b, axes[i]);
	}
	for (i = 0; i < JRP_WORDS; i++)
	{
		*JRP_Word(s, i) = (float)b.word[i];
	}
}

// ... and out of them: each bone's turn and whether it is mirrored. qfalse: they are no pose
static qboolean JRP_Read(const entityState_t* s, float turn[JRP_BONES][4], qboolean mirrored[JRP_BONES])
{
	jrpBits_t b;
	int i;
	memset(&b, 0, sizeof b);
	for (i = 0; i < JRP_WORDS; i++)
	{
		const float f = *JRP_Word((entityState_t*)s, i);
		if (f < 0.0f || f >= (float)(1 << JRP_WORD_BITS) || f != floorf(f))
		{
			return qfalse;
		}
		b.word[i] = (unsigned int)f;
	}
	for (i = 0; i < JRP_BONES; i++)
	{
		mirrored[i] = JRP_GetBone(&b, turn[i]);
	}
	return qtrue;
}
