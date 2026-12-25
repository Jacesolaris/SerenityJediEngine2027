/*
===========================================================================
Cut-off body parts go limp (DH 2026-12-03, as single player's g_limbbody.h: 8a92d62 stage B, e3ad24d stage C, f8cbeba,
8b168ee, 10b91b7)

In single player a cut-off part - a classic limb or a saber slice piece - is a body: points at the joints it really
has (read from its own frozen skeleton), each with the thickness of the flesh round it. Only its ROOT is rigid - a
limb's first bone, a trunk with its shoulders and the neck's foot -; the joints below hang on sticks of their bones'
length (and cannot fold shut), they fall, swing and are stopped by the world, and the bones are turned to follow them:
a cut-off arm bends at the elbow and the wrist, a leg at the knee and the ankle, a trunk's arms and head hang.

In MP the part's motion is the server's (g_combat.c: its origin, angles, landing, sliding, resting, the grip). The
joints are each client's own: they are run here from where the part is drawn and how it is turned, and the bones of
the model this client draws are turned. Nothing more is sent; clients may differ a little in how a joint hangs.
cg_limbLimp 0 = every part one rigid piece, as before.

In the grip (single player ffe1a78) a part hangs on the point of its root that was nearest to the holder's aim when he
took it, and swings: the server leads the part where the grip wants it, as before (s.heldByClient says who holds it);
here the held point goes there and the part turns about it - its heavy side comes down, it swings out when it is moved
and back, and its joints hang on. The swing loses 1.6 of itself per second against the held point. Let go, it is
drawn back to the server's pose (which flies on as before) within 0.3 s - all but how far it turned about the
upright, which it keeps (turned so it still lies flat where the server lays it). cg_limbHoldSwing 0 = carried stiff.
What is cut off a held body that swings (single player 0933b69) begins where that body is drawn, not where the server
made it: as far off as the body's swing had put it, going to nothing (in the grip: led from there).
===========================================================================
*/
#include "cg_local.h"
#include "ghoul2/G2.h"
#include "game/bg_sliceowned.h"

#define LB_POINTS 16 // (a trunk with both arms, neck, head and the two joints of its spine: 14)
#define LB_COUNT 64
#define LB_STEP_MS 25 // as single player's two steps per think of 50 ms
#define LB_STEP 0.025f
#define LB_FRICTION 0.55f // single player's LIMB_FRICTION, LIMB_RESTITUTION, LIMB_WATER_DRAG, LIMB_WATER_LIFT
#define LB_RESTITUTION 0.3f
#define LB_WATER_DRAG 3.0f
#define LB_WATER_LIFT 0.8f
#define LB_HOLD_DRAG 1.6f // per second: what a swing loses against the held part (single player's LIMB_HOLD_DRAG)
#define LB_HOLD_RATE 8.0f // per second: the held point goes this many times the way that is left (single player's LIMB_HOLD_RATE)
#define LB_HOLD_BLEND_MS 300 // let go: from how it swung back to where the server has it, over this long
// the trunk's joints below the chest: no nearer to the point before than this part of the two sticks' length - a bend of
// about 33 degrees at each (an arm's joint: 0.5, it folds to 60 degrees)
#define LB_SPINE_FOLD 0.96f
#define LB_CHEST_TOP 5.4f // a trunk piece: the thickness of the flesh at the neck's foot (the chest's upper end)

typedef struct
{
	const char* bone;
	float radius; // of the flesh round the joint
	float mass;
} lbMark_t;

// the joints of a humanoid, limb by limb from the trunk outwards
static const lbMark_t lb_arm_r[] = { { "rhumerus", 3.4f, 1.0f },{ "rradius", 2.6f, 0.8f },{ "rhand", 2.2f, 0.6f } };
static const lbMark_t lb_arm_l[] = { { "lhumerus", 3.4f, 1.0f },{ "lradius", 2.6f, 0.8f },{ "lhand", 2.2f, 0.6f } };
static const lbMark_t lb_leg_r[] = { { "rfemurYZ", 4.6f, 1.6f },{ "rtibia", 3.4f, 1.2f },{ "rtalus", 2.8f, 0.8f } };
static const lbMark_t lb_leg_l[] = { { "lfemurYZ", 4.6f, 1.6f },{ "ltibia", 3.4f, 1.2f },{ "ltalus", 2.8f, 0.8f } };
static const lbMark_t lb_neck[] = { { "cervical", 3.2f, 0.8f },{ "cranium", 4.4f, 1.4f } };
static const lbMark_t lb_spine[] = { { "pelvis", 6.2f, 3.0f },{ "thoracic", 6.4f, 3.0f } };

typedef struct
{
	const lbMark_t* marks;
	int count;
	float tip; // the flesh goes on this far past the last joint (hand, foot, skull)
} lbChain_t;

static const lbChain_t lb_chains[] = {
	{ lb_arm_r, 3, 5.0f },{ lb_arm_l, 3, 5.0f },{ lb_leg_r, 3, 4.0f },{ lb_leg_l, 3, 4.0f },{ lb_neck, 2, 6.0f },{ lb_spine, 2, 0.0f }
};
#define LB_CHAINS 6

typedef struct
{
	int count;
	vec3_t pos[LB_POINTS];
	float radius[LB_POINTS];
	float mass[LB_POINTS];
	// the point each one hangs on (-1: of the root), the one before that, the bone at the parent's joint, what the point
	// itself is (a bone's joint; none: the cut point, a tip)
	signed char parent[LB_POINTS];
	signed char grand[LB_POINTS];
	const char* bone[LB_POINTS];
	const char* self[LB_POINTS];
	qboolean down[LB_POINTS]; // it hangs on its parent the other way round (the trunk below the chest)
	signed char chain_with[4]; // a trunk piece, per arm / leg: 1 its first joint goes with it, 2 the rest does (-1: not asked)
	qboolean mask_known; // the piece's cuts have their owners: 'chain_mask' says which joints of each chain are the piece's
	int chain_mask[6]; // bit i: the chain's joint i (-1: not asked)
	int root_joints; // how many joints of the next chain are rigid with the root (99: all of it)
	int chain_before; // the point the next chain's first joint comes after (a piece's cut point), -1 none
} lbBuild_t;

typedef struct
{
	qboolean used;
	int entNum;
	void* ghoul2; // the part's model: one life of the entity number (single player 8b168ee)
	int lastSeen;
	int count; // 0: a part with nothing that hangs - drawn rigid
	float mass[LB_POINTS];
	float radius[LB_POINTS];
	vec3_t rest[LB_POINTS]; // each point against the root's centre, in the model's space, in the frozen pose
	vec3_t conf[LB_POINTS]; // ... as the part is now (its joints have bent): the last step
	vec3_t confPrev[LB_POINTS]; // ... the step before (drawn between the two: single player 10b91b7)
	vec3_t centre; // the root's centre in the model's space
	signed char parent[LB_POINTS];
	signed char grand[LB_POINTS];
	float length[LB_POINTS]; // of the stick
	float fold[LB_POINTS]; // the least distance to 'grand'
	const char* bone[LB_POINTS]; // the bone that follows the stick
	float frame[LB_POINTS][3][3]; // that bone's frame in the frozen pose (model space)
	const char* self[LB_POINTS];
	qboolean down[LB_POINTS];
	int spineT, spineA, spineB;
	float rootMass;
	qboolean limp;
	// made rigid; its joints are let go when its pose has come to rest (LB_Settle)
	qboolean wantLimp;
	qboolean settleCleared;
	int settleNext;
	vec3_t settleAt[LB_POINTS];
	qboolean chainKnown;
	signed char chainWith[4];
	qboolean maskKnown; // (as chainWith, by the cuts' owners: LB_OwnedMask)
	int chainMask[6];
	// the run (world)
	qboolean running;
	vec3_t pos[LB_POINTS];
	vec3_t old[LB_POINTS];
	int stepTime; // the time of the last step
	float quatWas[4];
	vec3_t centreWas; // the root where it was drawn the frame before ...
	int poseWasTime; // ... and when
	qboolean touching;
	qboolean asleep;
	int restSince;
	int stillSince; // since when the root has not moved
	qboolean posed;
	// in the grip (cg_limbHoldSwing): ONE point of the root goes where the server has the part; the part turns about it
	int heldBy; // the holder it hangs from (his number + 1; 0: it does not hang)
	int heldPoint;
	vec3_t heldOff; // the held point against the part's origin (world): what was left when it was taken, going to nothing
	float quat[4]; // the root's turn as it swings (model space -> world): after the last step ...
	float quatPrev[4]; // ... and the step before
	float drawQuat[4]; // as it was drawn last, and where its held point was
	vec3_t drawPin;
	// let go: drawn from how it swung back to the server's pose - all but the turn about the upright, which it keeps
	int blendStart; // 0: not
	float blendQuat[4]; // the swing's turn against the server's (world, the turn about the upright taken out), when let go
	vec3_t blendMove; // the held point against where the server has that point, when let go
	qboolean yawKept;
	float yawQuat[4]; // the turn about the upright it kept from the swing (world): drawn turned so about its root's centre
	int yawFadeStart; // the server runs the part as a body (g_limbbody.c): the kept turn goes, from then (0: not)
	// cut off a held body that swings: it begins where the body was drawn - so far off where the server has it at first
	int bornTime; // 0: not
	vec3_t bornOff;
} lbBody_t;

static lbBody_t lb_bodies[LB_COUNT];
static short lb_of[MAX_GENTITIES]; // slot + 1 by entity number

// ---------------------------------------------------------------- small maths
// m = the turn as a matrix: world = m * own (columns: forward, left, up)
static void LB_QuatMatrix(const float* q, float m[3][3])
{
	const float w = q[0], x = q[1], y = q[2], z = q[3];
	m[0][0] = 1 - 2 * (y * y + z * z); m[0][1] = 2 * (x * y - w * z); m[0][2] = 2 * (x * z + w * y);
	m[1][0] = 2 * (x * y + w * z); m[1][1] = 1 - 2 * (x * x + z * z); m[1][2] = 2 * (y * z - w * x);
	m[2][0] = 2 * (x * z - w * y); m[2][1] = 2 * (y * z + w * x); m[2][2] = 1 - 2 * (x * x + y * y);
}

static void LB_MatrixQuat(const float m[3][3], float* q)
{
	const float trace = m[0][0] + m[1][1] + m[2][2];
	if (trace > 0.0f)
	{
		const float s = sqrtf(trace + 1.0f) * 2.0f;
		q[0] = 0.25f * s; q[1] = (m[2][1] - m[1][2]) / s; q[2] = (m[0][2] - m[2][0]) / s; q[3] = (m[1][0] - m[0][1]) / s;
	}
	else if (m[0][0] > m[1][1] && m[0][0] > m[2][2])
	{
		const float s = sqrtf(1.0f + m[0][0] - m[1][1] - m[2][2]) * 2.0f;
		q[0] = (m[2][1] - m[1][2]) / s; q[1] = 0.25f * s; q[2] = (m[0][1] + m[1][0]) / s; q[3] = (m[0][2] + m[2][0]) / s;
	}
	else if (m[1][1] > m[2][2])
	{
		const float s = sqrtf(1.0f + m[1][1] - m[0][0] - m[2][2]) * 2.0f;
		q[0] = (m[0][2] - m[2][0]) / s; q[1] = (m[0][1] + m[1][0]) / s; q[2] = 0.25f * s; q[3] = (m[1][2] + m[2][1]) / s;
	}
	else
	{
		const float s = sqrtf(1.0f + m[2][2] - m[0][0] - m[1][1]) * 2.0f;
		q[0] = (m[1][0] - m[0][1]) / s; q[1] = (m[0][2] + m[2][0]) / s; q[2] = (m[1][2] + m[2][1]) / s; q[3] = 0.25f * s;
	}
}

static void LB_AnglesMatrix(const vec3_t angles, float m[3][3])
{
	vec3_t axis[3];
	AnglesToAxis(angles, axis); // forward, left, up
	for (int r = 0; r < 3; r++)
	{
		for (int c = 0; c < 3; c++)
		{
			m[r][c] = axis[c][r];
		}
	}
}

// the angles AnglesToAxis makes this matrix from (pitch -90..90)
static void LB_MatrixAngles(const float m[3][3], vec3_t angles)
{
	float down = -m[2][0]; // forward's z is -sin(pitch)
	down = down > 1.0f ? 1.0f : down < -1.0f ? -1.0f : down;
	angles[PITCH] = RAD2DEG(asinf(down));
	if (fabsf(down) > 0.9999f)
	{
		angles[YAW] = RAD2DEG(atan2f(-m[0][1], m[1][1]));
		angles[ROLL] = 0.0f;
	}
	else
	{
		angles[YAW] = RAD2DEG(atan2f(m[1][0], m[0][0]));
		angles[ROLL] = RAD2DEG(atan2f(m[2][1], m[2][2]));
	}
}

static void LB_Turn(const float m[3][3], const vec3_t in, vec3_t out)
{
	const vec3_t v = { in[0], in[1], in[2] };
	out[0] = m[0][0] * v[0] + m[0][1] * v[1] + m[0][2] * v[2];
	out[1] = m[1][0] * v[0] + m[1][1] * v[1] + m[1][2] * v[2];
	out[2] = m[2][0] * v[0] + m[2][1] * v[1] + m[2][2] * v[2];
}

static void LB_TurnBack(const float m[3][3], const vec3_t in, vec3_t out)
{
	const vec3_t v = { in[0], in[1], in[2] };
	out[0] = m[0][0] * v[0] + m[1][0] * v[1] + m[2][0] * v[2];
	out[1] = m[0][1] * v[0] + m[1][1] * v[1] + m[2][1] * v[2];
	out[2] = m[0][2] * v[0] + m[1][2] * v[1] + m[2][2] * v[2];
}

static void LB_Mul3(const float a[3][3], const float b[3][3], float out[3][3])
{
	float r[3][3];
	for (int i = 0; i < 3; i++)
	{
		for (int j = 0; j < 3; j++)
		{
			r[i][j] = a[i][0] * b[0][j] + a[i][1] * b[1][j] + a[i][2] * b[2][j];
		}
	}
	memcpy(out, r, sizeof r);
}

static void LB_Transpose(const float m[3][3], float out[3][3])
{
	float r[3][3];
	for (int i = 0; i < 3; i++)
	{
		for (int j = 0; j < 3; j++)
		{
			r[i][j] = m[j][i];
		}
	}
	memcpy(out, r, sizeof r);
}

// the shortest turn that takes the direction of 'from' to that of 'to'
static void LB_Between(const vec3_t from, const vec3_t to, float m[3][3])
{
	vec3_t a, b, axis;
	float q[4] = { 1.0f, 0.0f, 0.0f, 0.0f };
	VectorCopy(from, a);
	VectorCopy(to, b);
	if (VectorNormalize(a) > 0.001f && VectorNormalize(b) > 0.001f)
	{
		const float dot = DotProduct(a, b);
		if (dot < -0.9999f)
		{
			vec3_t any = { 1.0f, 0.0f, 0.0f };
			if (fabsf(a[0]) > 0.9f)
			{
				VectorSet(any, 0.0f, 1.0f, 0.0f);
			}
			CrossProduct(a, any, axis);
			VectorNormalize(axis);
			q[0] = 0.0f; q[1] = axis[0]; q[2] = axis[1]; q[3] = axis[2];
		}
		else
		{
			float len;
			CrossProduct(a, b, axis);
			q[0] = 1.0f + dot; q[1] = axis[0]; q[2] = axis[1]; q[3] = axis[2];
			len = sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
			for (int k = 0; k < 4; k++)
			{
				q[k] /= len;
			}
		}
	}
	LB_QuatMatrix(q, m);
}

static void LB_QuatBlend(const float* a, const float* b, const float f, float* out)
{
	const float sign = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3] < 0.0f ? -1.0f : 1.0f;
	float len = 0.0f;
	for (int k = 0; k < 4; k++)
	{
		out[k] = a[k] + f * (sign * b[k] - a[k]);
		len += out[k] * out[k];
	}
	len = len > 0.0f ? sqrtf(len) : 1.0f;
	for (int k = 0; k < 4; k++)
	{
		out[k] /= len;
	}
}

// out = a x b: the matrix of 'out' is a's matrix times b's (w x y z)
static void LB_QuatMul(const float* a, const float* b, float* out)
{
	const float r[4] = {
		a[0] * b[0] - a[1] * b[1] - a[2] * b[2] - a[3] * b[3],
		a[0] * b[1] + a[1] * b[0] + a[2] * b[3] - a[3] * b[2],
		a[0] * b[2] - a[1] * b[3] + a[2] * b[0] + a[3] * b[1],
		a[0] * b[3] + a[1] * b[2] - a[2] * b[1] + a[3] * b[0] };
	memcpy(out, r, sizeof r);
}

static void LB_Lerp(const vec3_t a, const float f, const vec3_t b, vec3_t out)
{
	for (int k = 0; k < 3; k++)
	{
		out[k] = a[k] + f * (b[k] - a[k]);
	}
}

// ---------------------------------------------------------------- the points of a part
// a bone's place in the model's space (the entity's origin 0 0 0, no angles), and its frame (columns of length 1). A
// bolt read gives the frame turned by 90 degrees about its z (G2API_GetBoltMatrix: "lots of game code is written to
// assume this 90 degree offset"): turned back here, the bone override works in the bone's own frame.
static qboolean LB_BonePos(centity_t* cent, const char* bone, vec3_t out, float frame[3][3])
{
	mdxaBone_t m;
	const int bolt = trap->G2API_AddBolt(cent->ghoul2, 0, bone);
	if (bolt < 0)
	{
		return qfalse;
	}
	memset(&m, 0, sizeof m);
	trap->G2API_GetBoltMatrix(cent->ghoul2, 0, bolt, &m, vec3_origin, vec3_origin, cg.time, cgs.game_models, cent->modelScale);
	VectorSet(out, m.matrix[0][3], m.matrix[1][3], m.matrix[2][3]);
	if (frame)
	{
		float raw[3][3];
		for (int r = 0; r < 3; r++)
		{
			raw[r][0] = m.matrix[r][1];
			raw[r][1] = -m.matrix[r][0];
			raw[r][2] = m.matrix[r][2];
		}
		for (int c = 0; c < 3; c++)
		{
			const float len = sqrtf(raw[0][c] * raw[0][c] + raw[1][c] * raw[1][c] + raw[2][c] * raw[2][c]);
			for (int r = 0; r < 3; r++)
			{
				frame[r][c] = len > 0.0f ? raw[r][c] / len : (r == c ? 1.0f : 0.0f);
			}
		}
	}
	return qtrue;
}

static int LB_HasBone(void* ghoul2, const char* name)
{
	return trap->G2API_AddBolt(ghoul2, 0, name) >= 0;
}

static int LB_Add(lbBuild_t* build, const vec3_t pos, const float radius, const float mass)
{
	int n;
	if (build->count >= LB_POINTS)
	{
		return -1;
	}
	n = build->count++;
	VectorCopy(pos, build->pos[n]);
	build->radius[n] = radius;
	build->mass[n] = mass;
	build->parent[n] = -1;
	build->grand[n] = -1;
	build->bone[n] = NULL;
	build->self[n] = NULL;
	build->down[n] = qfalse;
	return n;
}

// the joints of chain 'c' from index 'from' up to (not with) 'to', and the tip past the last one if the chain is whole.
// 'planes' / 'signs': a joint has to be on the kept side of each (sign +1: the positive side is kept).
// ('keep_mask': the chain's joints that are the part's, bit i joint i - by its cuts' owners; -1 every joint)
static void LB_AddChainMask(centity_t* cent, lbBuild_t* build, const int c, const int from, const int to, float (*planes)[4], const float* signs,
	const int plane_count, const float scale, const int keep_mask)
{
	const lbChain_t* chain = &lb_chains[c];
	vec3_t last = { 0 }, before = { 0 };
	qboolean have_last = qfalse, have_before = qfalse;
	int last_point = -1, before_point = build->chain_before, kept_joints = 0;
	const char* last_bone = NULL;
	for (int i = 0; i < chain->count && i < to; i++)
	{
		vec3_t p;
		qboolean kept = keep_mask >> i & 1 ? qtrue : qfalse; // (no mask: every joint)
		int n;
		if (!LB_BonePos(cent, chain->marks[i].bone, p, NULL))
		{
			continue;
		}
		if (i < from)
		{
			VectorCopy(p, before);
			have_before = qtrue;
			continue;
		}
		for (int k = 0; k < plane_count; k++)
		{
			if ((DotProduct(planes[k], p) - planes[k][3]) * signs[k] < -1.0f)
			{
				kept = qfalse;
			}
		}
		if (!kept)
		{
			if (keep_mask != -1 && !have_last)
			{
				// (a joint that is not the part's still says where the limb comes from: the tip's direction)
				VectorCopy(p, before);
				have_before = qtrue;
			}
			continue;
		}
		if (have_last)
		{
			VectorCopy(last, before);
			have_before = qtrue;
		}
		VectorCopy(p, last);
		have_last = qtrue;
		n = LB_Add(build, p, chain->marks[i].radius * scale, chain->marks[i].mass);
		if (n >= 0)
		{
			build->self[n] = chain->marks[i].bone;
			if (kept_joints >= build->root_joints && last_point >= 0)
			{
				// it hangs on the joint before it; that joint's bone follows
				build->parent[n] = (signed char)last_point;
				build->grand[n] = (signed char)before_point;
				build->bone[n] = last_bone;
			}
			before_point = last_point >= 0 ? last_point : build->chain_before;
			last_point = n;
			last_bone = chain->marks[i].bone;
			kept_joints++;
		}
	}
	if (have_last && have_before && chain->tip > 0.0f && to >= chain->count && keep_mask >> (chain->count - 1) & 1)
	{
		vec3_t dir, tip;
		VectorSubtract(last, before, dir);
		if (VectorNormalize(dir) > 0.1f)
		{
			int n;
			VectorMA(last, chain->tip * scale, dir, tip);
			n = LB_Add(build, tip, chain->marks[chain->count - 1].radius * scale, 0.4f);
			if (n >= 0 && last_point >= 0 && kept_joints >= build->root_joints)
			{
				build->parent[n] = (signed char)last_point;
				build->grand[n] = (signed char)before_point;
				build->bone[n] = last_bone;
			}
		}
	}
}

// which chain and which place in it a bone is (-1: none of them)
static int LB_FindMark(const char* bone, int* index)
{
	for (int c = 0; c < LB_CHAINS; c++)
	{
		for (int i = 0; i < lb_chains[c].count; i++)
		{
			if (!Q_stricmp(lb_chains[c].marks[i].bone, bone))
			{
				*index = i;
				return c;
			}
		}
	}
	return -1;
}

static void LB_AddChain(centity_t* cent, lbBuild_t* build, const int c, const int from, const int to, float (*planes)[4], const float* signs,
	const int plane_count, const float scale)
{
	LB_AddChainMask(cent, build, c, from, to, planes, signs, plane_count, scale, -1);
}

// A piece's cuts with their owners (single player 689b78e, g_limbbody.h LimbBody_Owned): what each cut does to each
// joint of the chains (BG_SLICEOWNED_*), as the server decided at the cut and every client draws it. A piece whose
// cuts have their owners is built by them: the joints whose flesh is drawn with it are its points - what is drawn with
// a piece is the piece's, and an arm that goes with a head piece hangs and swings.
#define LB_MARKS 16
typedef struct
{
	int count;
	float sign[MAX_SABER_SLICES]; // +1 the piece's own cut (it IS its cut-away side), -1 a cut its body had before
	float plane[MAX_SABER_SLICES][4]; // model space
	signed char mode[MAX_SABER_SLICES][LB_MARKS]; // by lb_mark_names
} lbOwned_t;
static const char* lb_mark_names[LB_MARKS]; // every chain's joints, chain by chain (the names stay where they are)
static int lb_mark_first[LB_CHAINS];

// qfalse: one of the piece's cuts has no owners (an older server, g_saberSliceOwned 0) - the piece is built the old way
static qboolean LB_Owned(centity_t* cent, lbOwned_t* o)
{
	int n = 0;
	for (int c = 0; c < LB_CHAINS; c++)
	{
		lb_mark_first[c] = n;
		for (int i = 0; i < lb_chains[c].count && n < LB_MARKS; i++)
		{
			lb_mark_names[n++] = lb_chains[c].marks[i].bone;
		}
	}
	o->count = 0;
	for (int s = 0; s < cent->saberSliceCount && s < MAX_SABER_SLICES; s++)
	{
		const saberSliceSeg_t* seg = SaberSlice_FindSeg(cent->saberSliceBone[s], LB_HasBone, cent->ghoul2);
		const int bolt = seg ? trap->G2API_AddBolt(cent->ghoul2, 0, seg->bone) : -1;
		mdxaBone_t m;
		if (bolt < 0 || !CG_SaberSliceOwnedModes(cent, s, lb_mark_names, n, o->mode[o->count]))
		{
			return qfalse;
		}
		memset(&m, 0, sizeof m);
		trap->G2API_GetBoltMatrix(cent->ghoul2, 0, bolt, &m, vec3_origin, vec3_origin, cg.time, cgs.game_models, cent->modelScale);
		if (!SaberSlice_PlaneFromBone((const float(*)[4])m.matrix, cent->saberSlicePlane[s], o->plane[o->count]))
		{
			return qfalse;
		}
		o->sign[o->count] = cent->saberSliceInvert & 1 << s ? 1.0f : -1.0f;
		o->count++;
	}
	return o->count > 0 ? qtrue : qfalse;
}

// is joint 'i' of chain 'c' the piece's - is the flesh round it drawn with the piece?
static qboolean LB_OwnedJoint(centity_t* cent, const lbOwned_t* o, const int c, const int i)
{
	const int mark = lb_mark_first[c] + i;
	vec3_t p;
	if (mark >= LB_MARKS || !LB_BonePos(cent, lb_chains[c].marks[i].bone, p, NULL))
	{
		return qfalse;
	}
	for (int k = 0; k < o->count; k++)
	{
		const int mode = o->mode[k][mark];
		if (mode < 0)
		{
			return qfalse; // (the skeleton has no such joint)
		}
		if (mode == BG_SLICEOWNED_PLANE)
		{
			// the plane itself cuts this bone's flesh: by the side its joint is on
			if ((DotProduct(o->plane[k], p) - o->plane[k][3]) * o->sign[k] < -1.0f)
			{
				return qfalse;
			}
		}
		else if ((mode == BG_SLICEOWNED_GONE) != (o->sign[k] > 0.0f))
		{
			return qfalse; // the cut-away side has it and the piece is the other side - or the other way round
		}
	}
	return qtrue;
}

// the joints of chain 'c' that are the piece's, as bits (bit i: joint i)
static int LB_OwnedMask(centity_t* cent, const lbOwned_t* o, const int c)
{
	int mask = 0;
	for (int i = 0; i < lb_chains[c].count; i++)
	{
		if (LB_OwnedJoint(cent, o, c, i))
		{
			mask |= 1 << i;
		}
	}
	return mask;
}

// A trunk piece: which arms and legs go with it, as the renderer draws them (single player f8cbeba). The renderer lets
// a bone that hangs on a bone the plane cuts go with the side its joint is on, and everything after it follows: for a
// cut of a lumbar slot the whole arm goes with its shoulder's side, a leg with its hip's side. For a cut of the chest bone
// itself the head's piece gets the shoulder's cap at most. Returns bits: 1 the limb's first joint goes with the piece, 2
// what comes after does. ('slots': each plane's cut slot; 'signs': +1 the piece's own cut, -1 an earlier cut of its body.)
static int LB_ChainSide(centity_t* cent, const int c, float (*planes)[4], const float* signs, const int* slots, const int plane_count)
{
	vec3_t first;
	int with = 3;
	if (!LB_BonePos(cent, lb_chains[c].marks[0].bone, first, NULL))
	{
		return 0;
	}
	for (int k = 0; k < plane_count; k++)
	{
		const qboolean on_side = (DotProduct(planes[k], first) - planes[k][3]) * signs[k] > 0.0f ? qtrue : qfalse;
		if (c < 2 && slots[k] == SABERSLICE_BONE_THORACIC)
		{
			if (signs[k] > 0.0f)
			{
				with &= on_side ? ~2 : 0; // the head's piece: the shoulder's cap at most
			}
			continue; // (an earlier cut at the neck's foot: the arm stayed on the trunk)
		}
		if (!on_side)
		{
			with = 0;
		}
	}
	return with;
}

// A piece cut through the trunk gives at the spine (single player 66cc0e4). Its root is the CHEST - the chest's joint,
// the shoulders, the neck's foot. What is left of the trunk below hangs on the chest's joint: the cut end (point 0), and
// for a cut of the lowest slot ('two') the joint between them. They hang "down": the bones that follow them are above
// the chest in the skeleton (LB_Spine).
static void LB_SpineDown(centity_t* cent, lbBuild_t* build, const qboolean two, const float scale)
{
	int chest = -1, neck = -1, mid = -1;
	vec3_t at;
	for (int i = 1; i < build->count; i++)
	{
		if (build->self[i] && !Q_stricmp(build->self[i], "thoracic"))
		{
			chest = i;
		}
		else if (build->self[i] && !Q_stricmp(build->self[i], "cervical"))
		{
			neck = i;
		}
	}
	if (chest < 0)
	{
		return; // (another skeleton: it stays one rigid piece)
	}
	if (neck >= 0 && build->radius[neck] < LB_CHEST_TOP * scale)
	{
		build->radius[neck] = LB_CHEST_TOP * scale; // (the chest's upper end: as thick as a chest is between the shoulders)
	}
	if (two && LB_BonePos(cent, "upper_lumbar", at, NULL) && Distance(at, build->pos[chest]) > 1.0f && Distance(at, build->pos[0]) > 1.0f)
	{
		mid = LB_Add(build, at, 6.0f * scale, 2.0f);
	}
	if (mid >= 0)
	{
		build->self[mid] = "upper_lumbar";
		build->parent[mid] = (signed char)chest;
		build->grand[mid] = (signed char)neck;
		build->bone[mid] = "thoracic"; // (the bone at the chest's joint)
		build->down[mid] = qtrue;
		build->parent[0] = (signed char)mid;
		build->grand[0] = (signed char)chest;
		build->bone[0] = "upper_lumbar";
		build->down[0] = qtrue;
	}
	else
	{
		build->parent[0] = (signed char)chest;
		build->grand[0] = (signed char)neck;
		build->bone[0] = "thoracic";
		build->down[0] = qtrue;
	}
}

// pause every animating bone of the model where it is now (a classic limb went on with its body's animation)
static void LB_Freeze(void* ghoul2, const char* bone)
{
	float frame = 0.0f;
	if (trap->G2API_GetBoneFrame(ghoul2, bone, cg.time, &frame, cgs.game_models, 0))
	{
		trap->G2API_SetBoneAnim(ghoul2, 0, bone, (int)frame, (int)frame + 1, BONE_ANIM_OVERRIDE_FREEZE, 1.0f, cg.time, frame, 0);
	}
}

static centity_t* LB_Owner(const centity_t* cent)
{
	const int n = cent->currentState.modelIndex >= 0 ? cent->currentState.modelIndex : cent->currentState.otherentityNum2;
	return n >= 0 && n < ENTITYNUM_WORLD ? &cg_entities[n] : NULL;
}

// the points of a part, in the model's space. qfalse: not a part this knows (drawn rigid).
static qboolean LB_Build(centity_t* cent, const lbBody_t* had, lbBuild_t* build)
{
	const int part = cent->currentState.modelGhoul2;
	const float scale = cent->modelScale[2] > 0.0f ? cent->modelScale[2] : 1.0f;
	memset(build, 0, sizeof * build);
	memset(build->chain_with, -1, sizeof build->chain_with);
	memset(build->chain_mask, -1, sizeof build->chain_mask);
	if (part == G2_MODELPART_SLICE)
	{
		// a saber slice piece: the side of its own cut that flies, less what earlier cuts had taken off the body
		float planes[MAX_SABER_SLICES][4] = { { 0 } };
		float signs[MAX_SABER_SLICES] = { 0 };
		int plane_slot[MAX_SABER_SLICES] = { 0 };
		int plane_count = 0, own = -1, own_slot = -1;
		int chain_end[LB_CHAINS];
		const saberSliceSeg_t* own_seg = NULL;
		vec3_t joint, child, along, cut;
		float across, t;
		static lbOwned_t owned; // (one build at a time)
		qboolean by_owners = qfalse;
		for (int c = 0; c < LB_CHAINS; c++)
		{
			chain_end[c] = lb_chains[c].count;
		}
		for (int s = 0; s < cent->saberSliceCount && s < MAX_SABER_SLICES; s++)
		{
			const saberSliceSeg_t* seg = SaberSlice_FindSeg(cent->saberSliceBone[s], LB_HasBone, cent->ghoul2);
			mdxaBone_t m;
			const int bolt = seg ? trap->G2API_AddBolt(cent->ghoul2, 0, seg->bone) : -1;
			const qboolean is_own = cent->saberSliceInvert & 1 << s ? qtrue : qfalse;
			if (bolt < 0)
			{
				continue;
			}
			// (the plane is kept in the bone's space as the bolt read gives it - the renderer's own cut code reads it so)
			memset(&m, 0, sizeof m);
			trap->G2API_GetBoltMatrix(cent->ghoul2, 0, bolt, &m, vec3_origin, vec3_origin, cg.time, cgs.game_models, cent->modelScale);
			if (!SaberSlice_PlaneFromBone((const float(*)[4])m.matrix, cent->saberSlicePlane[s], planes[plane_count]))
			{
				continue;
			}
			if (!is_own && !SaberSlice_IsTorso(cent->saberSliceBone[s]))
			{
				// an earlier cut through a limb: that limb ends at the cut bone's joint
				int index = 0;
				const int c = LB_FindMark(seg->bone, &index);
				if (c >= 0)
				{
					chain_end[c] = index + 1;
				}
				continue;
			}
			signs[plane_count] = is_own ? 1.0f : -1.0f;
			plane_slot[plane_count] = cent->saberSliceBone[s];
			if (is_own)
			{
				own = plane_count;
				own_slot = cent->saberSliceBone[s];
				own_seg = seg;
			}
			plane_count++;
		}
		if (own < 0 || !own_seg)
		{
			return qfalse;
		}
		// where the cut crosses its bone: the part's cut end
		if (!LB_BonePos(cent, own_seg->bone, joint, NULL) || !LB_BonePos(cent, own_seg->child, child, NULL))
		{
			return qfalse;
		}
		VectorSubtract(child, joint, along);
		across = DotProduct(planes[own], along);
		t = fabsf(across) > 0.001f ? (planes[own][3] - DotProduct(planes[own], joint)) / across : 0.5f;
		t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
		VectorMA(joint, t, along, cut);
		LB_Add(build, cut, own_seg->radius * scale * 0.8f, 1.0f);
		// a piece whose cuts have their owners is built by them (LB_Owned; found when it is first built and kept after: a
		// joint the plane itself cuts goes by its side, and the pose still blends for a moment after the cut)
		by_owners = LB_Owned(cent, &owned);
		build->mask_known = by_owners;
		if (SaberSlice_IsTorso(own_slot))
		{
			// through the trunk: the spine's and the neck's joints on the far side, and of every arm and leg what goes
			// with that side as it is drawn. The trunk with the shoulders and the neck's foot is the root; arms and head
			// hang on it.
			for (int c = 0; c < LB_CHAINS; c++)
			{
				build->root_joints = c == 5 ? 99 : 1;
				build->chain_before = -1;
				if (by_owners)
				{
					const int mask = had && had->maskKnown && had->chainMask[c] != -1 ? had->chainMask[c] : LB_OwnedMask(cent, &owned, c);
					build->chain_mask[c] = mask;
					LB_AddChainMask(cent, build, c, 0, 99, NULL, NULL, 0, scale, mask);
					continue;
				}
				if (c < 4)
				{
					// (found once, when the piece is first built: the pose may still blend a moment after the cut)
					const int with = had && had->chainKnown ? had->chainWith[c] : LB_ChainSide(cent, c, planes, signs, plane_slot, plane_count);
					build->chain_with[c] = (signed char)with;
					if (with == 3)
					{
						LB_AddChain(cent, build, c, 0, chain_end[c], NULL, NULL, 0, scale);
					}
					else if (with == 1)
					{
						LB_AddChain(cent, build, c, 0, chain_end[c] < 1 ? chain_end[c] : 1, NULL, NULL, 0, scale); // the shoulder's cap
					}
					else if (with == 2)
					{
						LB_AddChain(cent, build, c, 1, chain_end[c], NULL, NULL, 0, scale); // forearm and hand alone
					}
					continue;
				}
				LB_AddChain(cent, build, c, 0, chain_end[c], planes, signs, plane_count, scale);
			}
			// ... and the trunk itself gives at the spine: the chest is the root, the rest below it hangs (a cut at the neck's
			// foot has no chest: one piece)
			if (own_slot == SABERSLICE_BONE_LOWER_LUMBAR || own_slot == SABERSLICE_BONE_UPPER_LUMBAR)
			{
				LB_SpineDown(cent, build, own_slot == SABERSLICE_BONE_LOWER_LUMBAR ? qtrue : qfalse, scale);
			}
		}
		else
		{
			// through a limb or the neck: what hangs on it below the cut. The cut bone's rest - from the cut to its first
			// joint - is the root; what comes after hangs on it. A head is one piece.
			int index = 0;
			const int c = LB_FindMark(own_seg->bone, &index);
			if (c >= 0)
			{
				build->root_joints = c == 4 ? 99 : 1;
				build->chain_before = 0;
				if (by_owners)
				{
					// (also: what an earlier cut further down this limb took is not the piece's)
					const int mask = had && had->maskKnown && had->chainMask[c] != -1 ? had->chainMask[c] : LB_OwnedMask(cent, &owned, c);
					build->chain_mask[c] = mask;
					LB_AddChainMask(cent, build, c, index + 1, 99, NULL, NULL, 0, scale, mask);
				}
				else
				{
					LB_AddChain(cent, build, c, index + 1, 99, planes, signs, plane_count, scale);
				}
			}
			if (build->count < 2)
			{
				LB_Add(build, child, own_seg->radius * scale * 0.8f, 1.0f); // a skeleton this does not know
			}
		}
	}
	else if (part >= G2_MODELPART_HEAD && part <= G2_MODELPART_LHAND)
	{
		// a classic limb: by the limb it is
		const centity_t* owner = LB_Owner(cent);
		if (owner && owner->currentState.NPC_class == CLASS_PROTOCOL)
		{
			return qfalse; // (the protocol droid's halves play their own animation)
		}
		build->chain_before = -1;
		build->root_joints = 2; // an arm or a leg: its upper bone is the root, the lower one and the hand / foot hang
		switch (part)
		{
		case G2_MODELPART_RLEG:
			LB_AddChain(cent, build, 2, 0, 99, NULL, NULL, 0, scale);
			break;
		case G2_MODELPART_LLEG:
			LB_AddChain(cent, build, 3, 0, 99, NULL, NULL, 0, scale);
			break;
		case G2_MODELPART_RARM:
			LB_AddChain(cent, build, 0, 0, 99, NULL, NULL, 0, scale);
			break;
		case G2_MODELPART_LARM:
			LB_AddChain(cent, build, 1, 0, 99, NULL, NULL, 0, scale);
			break;
		case G2_MODELPART_RHAND:
			build->root_joints = 99;
			LB_AddChain(cent, build, 0, 2, 99, NULL, NULL, 0, scale);
			break;
		case G2_MODELPART_LHAND:
			build->root_joints = 99;
			LB_AddChain(cent, build, 1, 2, 99, NULL, NULL, 0, scale);
			break;
		case G2_MODELPART_HEAD:
			build->root_joints = 99;
			LB_AddChain(cent, build, 4, 0, 99, NULL, NULL, 0, scale);
			break;
		case G2_MODELPART_WAIST:
		{
			vec3_t chest;
			if (LB_BonePos(cent, "thoracic", chest, NULL))
			{
				LB_Add(build, chest, 6.4f * scale, 3.0f);
			}
			build->root_joints = 1;
			LB_AddChain(cent, build, 0, 0, 99, NULL, NULL, 0, scale);
			LB_AddChain(cent, build, 1, 0, 99, NULL, NULL, 0, scale);
			LB_AddChain(cent, build, 4, 0, 99, NULL, NULL, 0, scale);
			break;
		}
		default:
			return qfalse;
		}
	}
	else
	{
		return qfalse;
	}
	return build->count >= 2 ? qtrue : qfalse;
}

static void LB_Wire(centity_t* cent, lbBody_t* b, const lbBuild_t* build, const qboolean limp)
{
	float total = 0.0f;
	b->count = build->count;
	if (build->chain_with[0] >= 0)
	{
		memcpy(b->chainWith, build->chain_with, sizeof b->chainWith);
		b->chainKnown = qtrue;
	}
	if (build->mask_known)
	{
		memcpy(b->chainMask, build->chain_mask, sizeof b->chainMask);
		b->maskKnown = qtrue;
	}
	b->limp = qfalse;
	b->spineT = b->spineA = b->spineB = -1;
	for (int i = 0; i < build->count; i++)
	{
		vec3_t at;
		const int p = build->parent[i];
		b->self[i] = build->self[i];
		b->parent[i] = -1;
		b->grand[i] = -1;
		b->bone[i] = NULL;
		b->down[i] = qfalse;
		if (!limp || p < 0 || !build->bone[i] || !LB_BonePos(cent, build->bone[i], at, b->frame[i]))
		{
			continue;
		}
		b->parent[i] = (signed char)p;
		b->grand[i] = build->grand[i];
		b->bone[i] = build->bone[i];
		b->down[i] = build->down[i];
		b->limp = qtrue;
	}
	VectorClear(b->centre);
	for (int i = 0; i < build->count; i++)
	{
		if (b->parent[i] < 0)
		{
			VectorMA(b->centre, build->mass[i], build->pos[i], b->centre);
			total += build->mass[i];
		}
	}
	VectorScale(b->centre, 1.0f / (total > 0.0f ? total : 1.0f), b->centre);
	b->rootMass = total;
	for (int i = 0; i < build->count; i++)
	{
		VectorSubtract(build->pos[i], b->centre, b->rest[i]);
		VectorCopy(b->rest[i], b->conf[i]);
		VectorCopy(b->rest[i], b->confPrev[i]);
		b->radius[i] = build->radius[i];
		b->mass[i] = build->mass[i];
	}
	for (int i = 0; i < build->count; i++)
	{
		const int p = b->parent[i], g = b->grand[i];
		if (p >= 0)
		{
			b->length[i] = Distance(b->rest[i], b->rest[p]);
			b->fold[i] = g >= 0 ? (b->down[i] ? LB_SPINE_FOLD : 0.5f) * (Distance(b->rest[p], b->rest[g]) + b->length[i]) : 0.0f;
		}
	}
	// the trunk below the chest: the point that hangs "down" on a point of the root, and the one that hangs on it
	for (int i = 0; i < build->count; i++)
	{
		if (b->down[i] && b->parent[i] >= 0 && b->parent[b->parent[i]] < 0)
		{
			b->spineA = i;
			b->spineT = b->parent[i];
		}
	}
	for (int i = 0; i < build->count && b->spineA >= 0; i++)
	{
		if (b->down[i] && b->parent[i] == b->spineA)
		{
			b->spineB = i;
		}
	}
}

// Has the part's pose come to rest - does EVERY joint stand where it stood 100 ms ago? Then the bones that will follow
// the sticks are set back to no turn of their own, and at the next look the points are read again from that pose and
// those that hang are wired. (A bolt read gives a new skeleton once per time stamp only.)
static void LB_Settle(centity_t* cent, lbBody_t* b)
{
	lbBuild_t build;
	b->settleNext = cg.time + 100;
	if (!b->settleCleared)
	{
		float moved = 0.0f;
		int joints = 0;
		qboolean cleared = qfalse;
		for (int i = 0; i < b->count; i++)
		{
			vec3_t at;
			if (b->self[i] && LB_BonePos(cent, b->self[i], at, NULL))
			{
				const float way = Distance(at, b->settleAt[i]);
				moved = way > moved ? way : moved;
				VectorCopy(at, b->settleAt[i]);
				joints++;
			}
		}
		if (!joints)
		{
			b->wantLimp = qfalse;
			return;
		}
		if (moved > 0.05f)
		{
			return;
		}
		if (!LB_Build(cent, b, &build) || build.count != b->count)
		{
			b->wantLimp = qfalse;
			return;
		}
		for (int i = 0; i < build.count; i++)
		{
			if (build.bone[i])
			{
				trap->G2API_SetBoneAngles(cent->ghoul2, 0, build.bone[i], vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_Z, NEGATIVE_Y, POSITIVE_X,
					cgs.game_models, 0, cg.time);
				cleared = qtrue;
			}
		}
		if (!cleared)
		{
			b->wantLimp = qfalse; // nothing of it can hang
			return;
		}
		b->settleCleared = qtrue;
		b->settleNext = cg.time + 1;
		return;
	}
	b->wantLimp = qfalse;
	if (!LB_Build(cent, b, &build) || build.count != b->count)
	{
		return; // (not the points it was made of: it stays rigid)
	}
	LB_Wire(cent, b, &build, qtrue);
	b->running = qfalse;
}

// ---------------------------------------------------------------- the run
// A joint of the trunk gives only so far (single player 66cc0e4): point 'i' at its stick's length from its parent, and no
// further off the line from the point before through the parent than the fold span allows. qtrue: it is further off -
// 'to' is where it belongs, turned back about the parent. (Pushed straight away from the point before, as an elbow is,
// its stick only got longer and the trunk stood folded.)
static qboolean LB_SpineLimit(const lbBody_t* b, const int i, vec3_t to)
{
	const int p = b->parent[i], g = b->grand[i];
	vec3_t along, d, across, dir;
	float stick, before, cos_in, most, cos_now;
	if (p < 0 || g < 0)
	{
		return qfalse;
	}
	VectorSubtract(b->pos[p], b->pos[g], along);
	VectorSubtract(b->pos[i], b->pos[p], d);
	stick = b->length[i];
	before = Distance(b->rest[p], b->rest[g]);
	if (VectorNormalize(along) < 0.01f || VectorNormalize(d) < 0.01f || stick < 0.01f || before < 0.01f)
	{
		return qfalse;
	}
	// (the angle at the parent between the two sticks when the point is at the fold span: cosine rule)
	cos_in = (before * before + stick * stick - b->fold[i] * b->fold[i]) / (2.0f * before * stick);
	cos_in = cos_in < -1.0f ? -1.0f : cos_in > 1.0f ? 1.0f : cos_in;
	most = (float)M_PI - acosf(cos_in); // off the straight line, radians
	cos_now = DotProduct(d, along);
	if (cos_now >= cosf(most))
	{
		return qfalse;
	}
	VectorMA(d, -cos_now, along, across);
	if (VectorNormalize(across) < 0.001f)
	{
		PerpendicularVector(across, along);
	}
	VectorScale(along, cosf(most), dir);
	VectorMA(dir, sinf(most), across, dir);
	VectorMA(b->pos[p], stick, dir, to);
	return qtrue;
}

// the points that hang: each at its stick's length from its parent - a parent that hangs gives way too, the lighter one
// more; the root is where the server has the part and does not give (in the grip it swings by itself: it gives as
// much as it is lighter, LB_Match puts it back into shape) - and no nearer to the point before the parent than a joint
// can fold (a joint of the trunk: LB_SpineLimit)
static void LB_Sticks(lbBody_t* b, const qboolean root_gives)
{
	for (int i = 0; i < b->count; i++)
	{
		const int p = b->parent[i], g = b->grand[i];
		vec3_t d;
		float len, mine, off;
		if (p < 0)
		{
			continue;
		}
		VectorSubtract(b->pos[i], b->pos[p], d);
		len = VectorLength(d);
		if (len < 0.01f)
		{
			b->pos[i][2] -= b->length[i];
			continue;
		}
		if (b->parent[p] < 0)
		{
			mine = root_gives ? b->rootMass / (b->rootMass + b->mass[i]) : 1.0f;
		}
		else
		{
			mine = b->mass[p] / (b->mass[p] + b->mass[i]);
		}
		off = (len - b->length[i]) / len;
		VectorMA(b->pos[i], -off * mine, d, b->pos[i]);
		VectorMA(b->pos[p], off * (1.0f - mine), d, b->pos[p]);
		if (g >= 0 && b->down[i])
		{
			vec3_t to;
			if (LB_SpineLimit(b, i, to))
			{
				VectorCopy(to, b->pos[i]);
			}
		}
		else if (g >= 0)
		{
			vec3_t e;
			float span;
			VectorSubtract(b->pos[i], b->pos[g], e);
			span = VectorLength(e);
			if (span < b->fold[i] && span > 0.01f)
			{
				VectorMA(b->pos[i], (b->fold[i] - span) / span, e, b->pos[i]);
			}
		}
	}
}

// A point that sits in the world - a door has closed on it, the part lies with it in the floor: to the nearest free
// spot, upwards first, then sideways.
static qboolean LB_Unstick(const centity_t* cent, vec3_t point, const float radius)
{
	static const float way[9][3] = { { 0, 0, 1 },{ 1, 0, 0 },{ -1, 0, 0 },{ 0, 1, 0 },{ 0, -1, 0 },
		{ 0.7f, 0.7f, 0 },{ 0.7f, -0.7f, 0 },{ -0.7f, 0.7f, 0 },{ -0.7f, -0.7f, 0 } };
	const vec3_t mins = { -radius, -radius, -radius }, maxs = { radius, radius, radius };
	for (int far_out = 0; far_out <= 20; far_out += 4)
	{
		for (int w = 0; w < (far_out ? 9 : 1); w++)
		{
			trace_t tr;
			vec3_t at;
			VectorMA(point, (float)far_out, way[w], at);
			CG_Trace(&tr, at, mins, maxs, at, cent->currentState.number, MASK_SOLID);
			if (!tr.startsolid && !tr.allsolid)
			{
				VectorCopy(at, point);
				return qtrue;
			}
		}
	}
	return qfalse;
}

// In the grip: the root's points back into its shape, turned about the held point 'pin' (at 'pin_at') - the turn that
// fits their places best, taken out step by step from the turn it had (single player's LimbBody_Match in the grip: the
// part turns about the held point as its other points go, a pendulum).
static void LB_Match(lbBody_t* b, const vec3_t pin_at, const int pin)
{
	float a[3][3], m[3][3];
	memset(a, 0, sizeof a);
	for (int i = 0; i < b->count; i++)
	{
		vec3_t d, at_rest;
		if (b->parent[i] >= 0)
		{
			continue; // it hangs (LB_Sticks)
		}
		VectorSubtract(b->pos[i], pin_at, d);
		VectorSubtract(b->rest[i], b->rest[pin], at_rest);
		for (int r = 0; r < 3; r++)
		{
			for (int c = 0; c < 3; c++)
			{
				a[r][c] += b->mass[i] * d[r] * at_rest[c];
			}
		}
	}
	for (int iter = 0; iter < 4; iter++)
	{
		vec3_t omega = { 0.0f, 0.0f, 0.0f };
		float dots = 0.0f, angle, half, s, len;
		float dq[4], nq[4];
		LB_QuatMatrix(b->quat, m);
		for (int c = 0; c < 3; c++)
		{
			const vec3_t rc = { m[0][c], m[1][c], m[2][c] };
			const vec3_t ac = { a[0][c], a[1][c], a[2][c] };
			vec3_t cross;
			CrossProduct(rc, ac, cross);
			VectorAdd(omega, cross, omega);
			dots += DotProduct(rc, ac);
		}
		VectorScale(omega, 1.0f / (fabsf(dots) + 1.0e-9f), omega);
		angle = VectorNormalize(omega);
		if (angle < 1.0e-6f)
		{
			break;
		}
		half = angle * 0.5f;
		s = sinf(half);
		dq[0] = cosf(half);
		dq[1] = omega[0] * s;
		dq[2] = omega[1] * s;
		dq[3] = omega[2] * s;
		LB_QuatMul(dq, b->quat, nq);
		len = sqrtf(nq[0] * nq[0] + nq[1] * nq[1] + nq[2] * nq[2] + nq[3] * nq[3]);
		for (int k = 0; k < 4; k++)
		{
			b->quat[k] = nq[k] / len;
		}
	}
	LB_QuatMatrix(b->quat, m);
	for (int i = 0; i < b->count; i++)
	{
		if (b->parent[i] < 0)
		{
			vec3_t at_rest, turned;
			VectorSubtract(b->rest[i], b->rest[pin], at_rest);
			LB_Turn(m, at_rest, turned);
			VectorAdd(pin_at, turned, b->pos[i]);
		}
	}
}

// one step of the joints: the root's points where the part is drawn at that moment ('m', 'centre'); the others fall,
// swing out (held: losing 1.6 of their way against the root's per second), hang on their sticks and are stopped by the
// world. In the grip as a pendulum ('pin' >= 0): the root swings too - every point falls and swings, the held point is
// at 'pin_at', the root turns about it (its turn is b->quat) and its other points are stopped by the world as well.
static void LB_Step(const centity_t* cent, lbBody_t* b, const float m[3][3], const vec3_t centre, const vec3_t root_step, const qboolean held,
	const qboolean wet, const float gravity, const int pin, const vec3_t pin_at)
{
	const float h = LB_STEP;
	vec3_t prev[LB_POINTS], want[LB_POINTS], aim[LB_POINTS], normal[LB_POINTS], pin_step = { 0.0f, 0.0f, 0.0f }, root_at;
	qboolean hit[LB_POINTS];
	float all_mass = 0.0f, held_mass = 0.0f, share, root_m[3][3];
	memset(hit, 0, sizeof hit);
	memset(aim, 0, sizeof aim);
	if (pin >= 0)
	{
		VectorSubtract(pin_at, b->pos[pin], pin_step);
	}
	for (int i = 0; i < b->count; i++)
	{
		VectorCopy(b->pos[i], prev[i]);
		VectorClear(want[i]);
		if (b->parent[i] < 0 && pin < 0)
		{
			vec3_t turned;
			LB_Turn(m, b->rest[i], turned);
			VectorAdd(centre, turned, b->pos[i]);
			continue;
		}
		VectorSubtract(b->pos[i], b->old[i], want[i]);
		if (held || pin >= 0)
		{
			// the swing dies down: what a point goes AGAINST the held part loses a part of itself (carried along, nothing)
			const float* along = pin >= 0 ? pin_step : root_step;
			vec3_t against;
			VectorSubtract(want[i], along, against);
			VectorMA(along, 1.0f - LB_HOLD_DRAG * h, against, want[i]);
		}
		if (wet)
		{
			VectorScale(want[i], 1.0f - LB_WATER_DRAG * h, want[i]);
			want[i][2] -= gravity * (1.0f - LB_WATER_LIFT) * h * h;
		}
		else
		{
			want[i][2] -= gravity * h * h;
		}
		VectorAdd(prev[i], want[i], b->pos[i]);
	}
	for (int round = 0; round < 2; round++)
	{
		if (pin >= 0)
		{
			LB_Match(b, pin_at, pin);
		}
		LB_Sticks(b, pin >= 0 ? qtrue : qfalse);
		if (pin >= 0)
		{
			VectorCopy(pin_at, b->pos[pin]); // (a stick that hangs on the held point has pulled at it)
		}
		for (int i = 0; i < b->count; i++)
		{
			const float r = b->radius[i];
			const vec3_t mins = { -r, -r, -r }, maxs = { r, r, r };
			trace_t tr;
			if ((b->parent[i] < 0 && pin < 0) || i == pin)
			{
				continue; // (the server's)
			}
			VectorSubtract(b->pos[i], prev[i], aim[i]);
			CG_Trace(&tr, prev[i], mins, maxs, b->pos[i], cent->currentState.number, MASK_SOLID);
			if (tr.startsolid || tr.allsolid)
			{
				vec3_t out;
				VectorCopy(prev[i], out);
				VectorCopy(LB_Unstick(cent, out, r) ? out : prev[i], b->pos[i]);
				VectorSet(normal[i], 0.0f, 0.0f, 1.0f);
				hit[i] = qtrue;
				continue;
			}
			if (tr.fraction < 1.0f)
			{
				// stopped by the world: the rest of its way goes along the surface
				vec3_t rest_way, slide_to;
				trace_t slide;
				VectorSubtract(b->pos[i], tr.endpos, rest_way);
				VectorMA(rest_way, -DotProduct(rest_way, tr.plane.normal), tr.plane.normal, rest_way);
				VectorAdd(tr.endpos, rest_way, slide_to);
				CG_Trace(&slide, tr.endpos, mins, maxs, slide_to, cent->currentState.number, MASK_SOLID);
				VectorCopy(slide.startsolid || slide.allsolid ? tr.endpos : slide.endpos, b->pos[i]);
				VectorCopy(tr.plane.normal, normal[i]);
				hit[i] = qtrue;
			}
		}
	}
	// the sticks at their length to the end, each hanging point onto its stick as far as the world lets it
	for (int i = 0; i < b->count; i++)
	{
		const int p = b->parent[i];
		vec3_t d, to;
		float len;
		if (p < 0)
		{
			continue;
		}
		VectorSubtract(b->pos[i], b->pos[p], d);
		len = VectorNormalize(d);
		if (len >= 0.01f && fabsf(len - b->length[i]) >= 0.05f)
		{
			const float r = b->radius[i];
			const vec3_t mins = { -r, -r, -r }, maxs = { r, r, r };
			trace_t tr;
			VectorMA(b->pos[p], b->length[i], d, to);
			CG_Trace(&tr, b->pos[i], mins, maxs, to, cent->currentState.number, MASK_SOLID);
			if (!tr.startsolid && !tr.allsolid)
			{
				VectorCopy(tr.endpos, b->pos[i]);
				if (tr.fraction < 1.0f)
				{
					VectorCopy(tr.plane.normal, normal[i]);
					hit[i] = qtrue;
				}
			}
		}
	}
	// the trunk's joints once more: no further bent than a spine gives (a hard swing goes through the rounds above)
	for (int k = 0; b->spineA >= 0 && k < 2; k++)
	{
		const int i = k == 0 ? b->spineA : b->spineB;
		vec3_t to;
		if (i >= 0 && b->grand[i] >= 0 && LB_SpineLimit(b, i, to))
		{
			const float r = b->radius[i];
			const vec3_t mins = { -r, -r, -r }, maxs = { r, r, r };
			trace_t tr;
			CG_Trace(&tr, b->pos[i], mins, maxs, to, cent->currentState.number, MASK_SOLID);
			if (!tr.startsolid && !tr.allsolid)
			{
				VectorCopy(tr.endpos, b->pos[i]);
			}
		}
	}
	// what each point takes into the next step: the points that touch carry the joints, each presses as much harder as
	// they are few
	for (int i = 0; i < b->count; i++)
	{
		if (b->parent[i] >= 0 || pin >= 0)
		{
			all_mass += b->mass[i];
			held_mass += hit[i] ? b->mass[i] : 0.0f;
		}
	}
	share = held_mass > 0.0f ? (all_mass / held_mass > 6.0f ? 6.0f : all_mass / held_mass) : 1.0f;
	b->touching = qfalse;
	// the root it is against: where the server has it - or, swinging, turned as it swings, about its held point
	if (pin >= 0)
	{
		vec3_t turned;
		LB_QuatMatrix(b->quat, root_m);
		LB_Turn(root_m, b->rest[pin], turned);
		VectorSubtract(pin_at, turned, root_at);
	}
	else
	{
		memcpy(root_m, m, sizeof root_m);
		VectorCopy(centre, root_at);
	}
	for (int i = 0; i < b->count; i++)
	{
		vec3_t off;
		if ((b->parent[i] < 0 && pin < 0) || !hit[i])
		{
			VectorCopy(prev[i], b->old[i]);
		}
		else
		{
			// friction: as much of its way along the surface as it presses on it; it comes back off the surface if it came
			// in fast (its own weight alone is not a bounce)
			const float into = -DotProduct(want[i], normal[i]);
			vec3_t along, next;
			float along_len, bounce;
			b->touching = qtrue;
			VectorMA(aim[i], -DotProduct(aim[i], normal[i]), normal[i], along);
			along_len = VectorLength(along);
			if (into > 0.0f && along_len > 0.0f)
			{
				const float left = along_len - LB_FRICTION * (1.0f + LB_RESTITUTION) * into * share;
				VectorScale(along, left > 0.0f ? left / along_len : 0.0f, along);
			}
			bounce = into > 4.0f * gravity * h * h ? into * LB_RESTITUTION : 0.0f;
			VectorMA(along, bounce, normal[i], next);
			VectorSubtract(b->pos[i], next, b->old[i]);
		}
		// where it is against the root, for the bones
		VectorSubtract(b->pos[i], root_at, off);
		LB_TurnBack(root_m, off, b->conf[i]);
	}
}

// A limp part's bones follow its sticks. A bone override (BONE_ANGLES_POSTMULT) given as angles is put into the bone's
// own frame by the renderer (base pose x turn x base pose inverse, G2_Generate_Matrix) and multiplied on: the bone's
// frame becomes its frame x the turn. To turn the bone by q about its joint in the model's space, the turn in its own
// frame is F^-1 q F, F = its frame before its own turn: the frozen one turned by what the bones above it have been
// turned ('above'). (Single player hands the engine the matrix itself, made with the bone's base pose read from the
// skeleton file; the turn is the same.)
static void LB_SetTurn(centity_t* cent, const lbBody_t* b, const int i, const float above[3][3], const float q[3][3])
{
	float f[3][3], f_inv[3][3], own[3][3];
	vec3_t angles;
	if (!b->bone[i])
	{
		return;
	}
	LB_Mul3(above, b->frame[i], f);
	LB_Transpose(f, f_inv);
	LB_Mul3(q, f, own);
	LB_Mul3(f_inv, own, own);
	LB_MatrixAngles(own, angles);
	trap->G2API_SetBoneAngles(cent->ghoul2, 0, b->bone[i], angles, BONE_ANGLES_POSTMULT, POSITIVE_Z, NEGATIVE_Y, POSITIVE_X,
		cgs.game_models, 0, cg.time);
}

// The trunk below the chest (LB_SpineDown, single player 66cc0e4). Its bones are ABOVE the chest in the skeleton: the
// model hangs on its cut end, and a bend of the spine turns the chest against that. From the points' places in the
// chest's own frame ('conf'): 'low' - how the cut end's part of the model stands against the chest (the drawn model's
// turn is the chest's times this); and in the MODEL's space, where the cut end's part is as it was: 'mid' - the turn of
// the part between the two joints, 'chest' - the chest's turn, 'joint' - where the chest's joint is now (against the
// root's centre, like 'rest'). Sticks have no twist: each part is turned the shortest way. qfalse: no such points.
typedef struct
{
	float low[3][3], mid[3][3], chest[3][3];
	vec3_t joint;
} lbSpine_t;

static qboolean LB_Spine(const lbBody_t* b, const vec3_t* conf, lbSpine_t* sp)
{
	const int t = b->spineT, a = b->spineA, c = b->spineB;
	float q1[3][3];
	vec3_t was, is;
	memset(sp, 0, sizeof * sp);
	for (int k = 0; k < 3; k++)
	{
		sp->low[k][k] = sp->mid[k][k] = sp->chest[k][k] = 1.0f;
	}
	if (!b->limp || t < 0 || a < 0)
	{
		return qfalse;
	}
	VectorSubtract(b->rest[a], b->rest[t], was);
	VectorSubtract(conf[a], conf[t], is);
	LB_Between(was, is, q1);
	if (c >= 0)
	{
		float q2[3][3];
		vec3_t frozen, arm, turned;
		VectorSubtract(b->rest[c], b->rest[a], frozen);
		LB_Turn(q1, frozen, was);
		VectorSubtract(conf[c], conf[a], is);
		LB_Between(was, is, q2);
		LB_Mul3(q2, q1, sp->low);
		LB_Transpose(sp->low, sp->chest);
		LB_Mul3(sp->chest, q1, sp->mid);
		// (the lower joint is the cut end's part's own end: it stays; the chest's joint goes round it with the part between)
		VectorSubtract(b->rest[t], b->rest[a], arm);
		LB_Turn(sp->mid, arm, turned);
		VectorAdd(b->rest[a], turned, sp->joint);
	}
	else
	{
		memcpy(sp->low, q1, sizeof q1);
		LB_Transpose(sp->low, sp->chest);
		VectorCopy(b->rest[t], sp->joint); // (the chest's joint is the cut bone's own end: it stays)
	}
	return qtrue;
}

// A trunk whose spine is bent is drawn as single player's entity is placed: the model hangs on its cut end - the
// chest's turn ('mc', the part's turn as the server has it) times how that end's part stands against the chest - and its
// origin lies where the chest's joint is in the model now. qfalse: not bent, drawn where the part is.
static qboolean LB_SpineDrawn(const lbBody_t* b, const vec3_t* conf, const float mc[3][3], const vec3_t centre, vec3_t origin, vec3_t angles)
{
	lbSpine_t sp;
	float me[3][3];
	vec3_t arm, joint_world, model_joint, turned;
	if (!LB_Spine(b, conf, &sp))
	{
		return qfalse;
	}
	LB_Mul3(mc, sp.low, me);
	LB_Turn(mc, b->rest[b->spineT], arm);
	VectorAdd(centre, arm, joint_world);
	VectorAdd(sp.joint, b->centre, model_joint);
	LB_Turn(me, model_joint, turned);
	VectorSubtract(joint_world, turned, origin);
	LB_MatrixAngles(me, angles);
	return qtrue;
}

static void LB_Pose(centity_t* cent, lbBody_t* b, const vec3_t* conf)
{
	static const float same[3][3] = { { 1.0f, 0.0f, 0.0f },{ 0.0f, 1.0f, 0.0f },{ 0.0f, 0.0f, 1.0f } };
	float above[LB_POINTS][3][3];
	vec3_t now[LB_POINTS];
	lbSpine_t sp;
	const qboolean bent = LB_Spine(b, conf, &sp);
	for (int i = 0; i < b->count; i++)
	{
		const int p = b->parent[i];
		vec3_t frozen, was, is, turned;
		float q[3][3];
		if (p < 0 || b->down[i])
		{
			// the root: as the model has it - for a trunk the chest, turned and moved by the spine below it; and the
			// trunk's points below the chest (nothing hangs on them; their bones are turned at the end)
			if (bent && p < 0)
			{
				vec3_t arm;
				memcpy(above[i], sp.chest, sizeof above[i]);
				VectorSubtract(b->rest[i], b->rest[b->spineT], arm);
				LB_Turn(sp.chest, arm, turned);
				VectorAdd(sp.joint, turned, now[i]);
			}
			else
			{
				memcpy(above[i], same, sizeof above[i]);
				VectorCopy(b->rest[i], now[i]);
			}
			continue;
		}
		VectorSubtract(b->rest[i], b->rest[p], frozen);
		LB_Turn(above[p], frozen, was); // the stick as the bones above have it
		VectorSubtract(conf[i], conf[p], is); // the stick as the points have it
		if (bent)
		{
			LB_Turn(sp.chest, is, is); // ('conf' is in the chest's frame, the bones are turned in the model's)
		}
		LB_Between(was, is, q);
		LB_Mul3(q, above[p], above[i]);
		LB_Turn(q, was, turned);
		VectorAdd(now[p], turned, now[i]);
		LB_SetTurn(cent, b, i, above[p], q);
	}
	if (bent)
	{
		// the trunk's own joints, the other way round: the bone at the lower joint turns the part between the two (and
		// with it everything above), the chest's bone turns the chest against that part
		const int a = b->spineA, c = b->spineB;
		if (c >= 0)
		{
			float back[3][3], own[3][3];
			LB_SetTurn(cent, b, c, same, sp.mid);
			LB_Transpose(sp.mid, back);
			LB_Mul3(sp.chest, back, own);
			LB_SetTurn(cent, b, a, sp.mid, own);
		}
		else
		{
			LB_SetTurn(cent, b, a, same, sp.chest);
		}
	}
	b->posed = qtrue;
}

// ---------------------------------------------------------------- the table
static lbBody_t* LB_Of(const centity_t* cent)
{
	const int slot = lb_of[cent->currentState.number];
	if (slot > 0 && lb_bodies[slot - 1].used && lb_bodies[slot - 1].entNum == cent->currentState.number && lb_bodies[slot - 1].ghoul2 == cent->ghoul2)
	{
		return &lb_bodies[slot - 1];
	}
	return NULL;
}

static lbBody_t* LB_Alloc(const centity_t* cent)
{
	lbBody_t* b = NULL;
	for (int i = 0; i < LB_COUNT; i++)
	{
		lbBody_t* slot = &lb_bodies[i];
		if (!slot->used || cg.time - slot->lastSeen > 1000 || cg.time < slot->lastSeen)
		{
			b = slot;
			break;
		}
	}
	if (!b)
	{
		return NULL;
	}
	if (b->used && lb_of[b->entNum] == b - lb_bodies + 1)
	{
		lb_of[b->entNum] = 0;
	}
	memset(b, 0, sizeof * b);
	b->used = qtrue;
	b->entNum = cent->currentState.number;
	b->ghoul2 = cent->ghoul2;
	b->lastSeen = cg.time;
	lb_of[cent->currentState.number] = (short)(b - lb_bodies + 1);
	return b;
}

// ---------------------------------------------------------------- in the grip
// where the holder looks from and to (as the server's grip has it: his eye and his view)
static qboolean LB_HolderAim(const int holder, vec3_t eye, vec3_t fwd)
{
	const int n = holder - 1;
	if (n < 0 || n >= MAX_CLIENTS)
	{
		return qfalse;
	}
	if (cg.snap && n == cg.snap->ps.clientNum)
	{
		VectorCopy(cg.predictedPlayerState.origin, eye);
		eye[2] += cg.predictedPlayerState.viewheight;
		AngleVectors(cg.predictedPlayerState.viewangles, fwd, NULL, NULL);
		return qtrue;
	}
	if (!cg_entities[n].currentValid)
	{
		return qfalse;
	}
	VectorCopy(cg_entities[n].lerpOrigin, eye);
	eye[2] += DEFAULT_VIEWHEIGHT;
	AngleVectors(cg_entities[n].lerpAngles, fwd, NULL, NULL);
	return qtrue;
}

// The root's turn and centre as it is drawn at a moment when the server has it at 'q_srv' / 'c_srv': where the server
// has it, turned about the upright as much as it was when it was let go - and, let go a moment ago, on its way there
// from how it swung (the rest of the swing's turn and the held point's place against the server's, going to nothing);
// just cut off a held body that swings, on its way from where that body was drawn.
static void LB_RootDrawn(const lbBody_t* b, const int t, const float* q_srv, const vec3_t c_srv, float* q_out, vec3_t c_out)
{
	static const float none[4] = { 1.0f, 0.0f, 0.0f, 0.0f };
	float off[4], base[4], m[3][3];
	vec3_t turned, pin_at;
	const float f = b->blendStart ? 1.0f - (float)(t - b->blendStart) / (float)LB_HOLD_BLEND_MS : 0.0f;
	if (b->yawKept)
	{
		float yaw_q[4];
		const float g = b->yawFadeStart ? 1.0f - (float)(t - b->yawFadeStart) / (float)LB_HOLD_BLEND_MS : 1.0f;
		LB_QuatBlend(none, b->yawQuat, g < 0.0f ? 0.0f : g > 1.0f ? 1.0f : g, yaw_q);
		LB_QuatMul(yaw_q, q_srv, base);
	}
	else
	{
		memcpy(base, q_srv, sizeof base);
	}
	if (f <= 0.0f || b->heldPoint < 0 || b->heldPoint >= b->count)
	{
		memcpy(q_out, base, sizeof base);
		VectorCopy(c_srv, c_out);
	}
	else
	{
		LB_QuatBlend(none, b->blendQuat, f > 1.0f ? 1.0f : f, off);
		LB_QuatMul(off, base, q_out);
		LB_QuatMatrix(base, m);
		LB_Turn(m, b->rest[b->heldPoint], turned);
		VectorAdd(c_srv, turned, pin_at);
		VectorMA(pin_at, f > 1.0f ? 1.0f : f, b->blendMove, pin_at);
		LB_QuatMatrix(q_out, m);
		LB_Turn(m, b->rest[b->heldPoint], turned);
		VectorSubtract(pin_at, turned, c_out);
	}
	if (b->bornTime && t >= b->bornTime && t - b->bornTime < LB_HOLD_BLEND_MS)
	{
		VectorMA(c_out, 1.0f - (float)(t - b->bornTime) / (float)LB_HOLD_BLEND_MS, b->bornOff, c_out);
	}
}

// Taken up (or by another): it hangs on the point of its root nearest to his aim (single player's G_LimbHoldTo), from
// how it is drawn now; that point goes where the server has the part's origin.
static void LB_Take(const centity_t* cent, lbBody_t* b, const int holder, const float* q_srv, const vec3_t c_srv)
{
	float q[4], m[3][3], nearest = 0.0f;
	vec3_t c, eye, fwd;
	const qboolean aim = LB_HolderAim(holder, eye, fwd);
	int point = -1;
	LB_RootDrawn(b, cg.time, q_srv, c_srv, q, c);
	LB_QuatMatrix(q, m);
	for (int i = 0; i < b->count; i++)
	{
		vec3_t at, turned, d, off;
		float beside;
		if (b->parent[i] >= 0)
		{
			continue; // it hangs: the part is taken by its root
		}
		LB_Turn(m, b->rest[i], turned);
		VectorAdd(c, turned, at);
		if (aim)
		{
			VectorSubtract(at, eye, d);
			VectorMA(d, -DotProduct(d, fwd), fwd, off);
			beside = VectorLength(off);
		}
		else
		{
			beside = Distance(at, cent->lerpOrigin);
		}
		if (point < 0 || beside < nearest)
		{
			nearest = beside;
			point = i;
		}
	}
	if (point < 0)
	{
		return;
	}
	b->heldBy = holder;
	b->heldPoint = point;
	b->blendStart = 0;
	memcpy(b->quat, q, sizeof q);
	memcpy(b->quatPrev, q, sizeof q);
	memcpy(b->drawQuat, q, sizeof q);
	for (int i = 0; i < b->count; i++)
	{
		if (b->parent[i] < 0)
		{
			vec3_t turned;
			LB_Turn(m, b->rest[i], turned);
			VectorAdd(c, turned, b->pos[i]);
			VectorCopy(b->pos[i], b->old[i]);
		}
	}
	VectorCopy(b->pos[point], b->drawPin);
	VectorSubtract(b->pos[point], cent->lerpOrigin, b->heldOff); // (and where the body it was cut off was drawn: led from there)
	b->bornTime = 0;
	b->asleep = qfalse;
	b->restSince = 0;
}

// Let go: drawn back from how it swung to where the server has it (which flies on as it went). The swing's turn
// against the server's is split: what turns it about the upright it keeps from now on (a part that hangs turns freely
// about the upright - it may have turned right round -, and turned so it still lies on the floor where the server lays
// it); the rest of it and its held point's place against the server's go to nothing within LB_HOLD_BLEND_MS.
static void LB_LetGo(lbBody_t* b, const float* q_srv, const vec3_t c_srv)
{
	const float back[4] = { q_srv[0], -q_srv[1], -q_srv[2], -q_srv[3] };
	float whole[4], base[4], m[3][3], len;
	vec3_t turned, pin_srv;
	LB_QuatMul(b->drawQuat, back, whole);
	len = sqrtf(whole[0] * whole[0] + whole[3] * whole[3]);
	if (len > 0.001f)
	{
		const float yaw_back[4] = { whole[0] / len, 0.0f, 0.0f, -whole[3] / len };
		b->yawQuat[0] = whole[0] / len;
		b->yawQuat[1] = 0.0f;
		b->yawQuat[2] = 0.0f;
		b->yawQuat[3] = whole[3] / len;
		b->yawKept = qtrue;
		b->yawFadeStart = 0;
		LB_QuatMul(whole, yaw_back, b->blendQuat);
		LB_QuatMul(b->yawQuat, q_srv, base);
	}
	else
	{
		// (turned over about a level line: nothing of it turns about the upright)
		b->yawKept = qfalse;
		memcpy(b->blendQuat, whole, sizeof whole);
		memcpy(base, q_srv, sizeof base);
	}
	LB_QuatMatrix(base, m);
	LB_Turn(m, b->rest[b->heldPoint], turned);
	VectorAdd(c_srv, turned, pin_srv);
	VectorSubtract(b->drawPin, pin_srv, b->blendMove);
	b->blendStart = cg.time;
	b->heldBy = 0;
}

// a new model for this entity number (a new part, or this one made again): its body is not the old one's
void CG_LimbBodyForget(const centity_t* cent)
{
	const int slot = cent ? lb_of[cent->currentState.number] : 0;
	if (slot > 0)
	{
		lb_bodies[slot - 1].used = qfalse;
		lb_of[cent->currentState.number] = 0;
	}
}

/*
CG_LimbBodyFrame: for a cut-off part (a classic limb or a saber slice piece) about to be drawn at cent->lerpOrigin /
cent->lerpAngles: its joints are run up to now and its bones turned.
*/
void CG_LimbBodyFrame(centity_t* cent)
{
	lbBody_t* b;
	float m[3][3], quat_now[4], draw_m[3][3];
	vec3_t centre_now, turned, draw_centre;
	qboolean held, moved, wet, can_swing, own_pose = qfalse;
	float gravity, fastest = 0.0f, frac;
	int steps = 0, holder;
	vec3_t conf[LB_POINTS];

	if (!cent || !cent->ghoul2)
	{
		return;
	}
	b = LB_Of(cent);
	if (!cg_limbLimp.integer)
	{
		if (b)
		{
			// switched off: its bones as the model has them
			for (int i = 0; b->posed && i < b->count; i++)
			{
				if (b->bone[i])
				{
					trap->G2API_SetBoneAngles(cent->ghoul2, 0, b->bone[i], vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_Z, NEGATIVE_Y, POSITIVE_X,
						cgs.game_models, 0, cg.time);
				}
			}
			CG_LimbBodyForget(cent);
		}
		return;
	}
	if (!b)
	{
		lbBuild_t build;
		if (!(b = LB_Alloc(cent)))
		{
			return;
		}
		if (cent->currentState.modelGhoul2 != G2_MODELPART_SLICE)
		{
			// a classic limb is frozen in the pose it has: it went on with its body's animation (the slice piece's copy
			// is frozen when it is made)
			LB_Freeze(cent->ghoul2, "model_root");
			LB_Freeze(cent->ghoul2, "lower_lumbar");
			LB_Freeze(cent->ghoul2, "Motion");
		}
		if (!LB_Build(cent, NULL, &build))
		{
			b->count = 0; // (drawn rigid)
			return;
		}
		LB_Wire(cent, b, &build, qfalse);
		b->wantLimp = qtrue;
		b->settleNext = cg.time + 100;
		for (int i = 0; i < build.count; i++)
		{
			VectorCopy(build.pos[i], b->settleAt[i]);
		}
		{
			// cut off a held body that swings (single player 0933b69): the server made it where that body's entity is;
			// the body is drawn where its swing has put it. It begins there, as far off as the body is drawn.
			const centity_t* owner = LB_Owner(cent);
			vec3_t place;
			if (owner && owner != cent && cg_limbHoldSwing.integer)
			{
				VectorCopy(owner->lerpOrigin, place);
				if (CG_RagGripSwingPlace(owner, place))
				{
					VectorSubtract(place, owner->lerpOrigin, b->bornOff);
					b->bornTime = VectorLength(b->bornOff) > 0.5f ? cg.time : 0;
				}
			}
		}
	}
	b->lastSeen = cg.time;
	if (b->wantLimp && cg.time >= b->settleNext)
	{
		LB_Settle(cent, b);
	}
	// (in the grip a part swings from the first frame - while it is still one rigid piece, and if nothing of it ever
	// hangs, a head)
	holder = cent->currentState.heldByClient;
	can_swing = cg_limbHoldSwing.integer && b->count >= 2 ? qtrue : qfalse;
	if (!cg_limbHoldSwing.integer)
	{
		b->yawKept = qfalse; // (switched off: drawn where the server has it)
		b->bornTime = 0;
	}
	// DH 2026-12-04: a part the server runs as a body (g_limbbody.c: its way is a TR_LINEAR_STOP trajectory) lies and turns
	// by its real shape there - drawn turned about the upright as it swung, it would stand into a wall the body keeps it
	// out of. The kept turn goes within 0.3 s of the first think that runs it.
	if (b->yawKept && !holder && !b->yawFadeStart && cent->currentState.pos.trType == TR_LINEAR_STOP)
	{
		b->yawFadeStart = cg.time;
	}
	if (b->yawFadeStart && (cg.time - b->yawFadeStart >= LB_HOLD_BLEND_MS || cg.time < b->yawFadeStart))
	{
		b->yawKept = qfalse;
		b->yawFadeStart = 0;
	}
	if (b->bornTime && (cg.time - b->bornTime >= LB_HOLD_BLEND_MS || cg.time < b->bornTime))
	{
		b->bornTime = 0;
	}
	if (!b->limp && !(can_swing && (holder || b->heldBy || b->blendStart)) && !b->yawKept && !b->bornTime)
	{
		return;
	}

	// the root: where the part is drawn now
	LB_AnglesMatrix(cent->lerpAngles, m);
	LB_MatrixQuat(m, quat_now);
	LB_Turn(m, b->centre, turned);
	VectorAdd(cent->lerpOrigin, turned, centre_now);
	held = holder ? qtrue : qfalse;
	if (!b->running || cg.time - b->stepTime > 250 || cg.time < b->stepTime)
	{
		// (set going, or not drawn for a while: from the pose it had, where it is drawn. Its joints let go while it swings
		// in the grip: from where its points are - it hangs on, by the root its held point hangs on now, as single player's
		// held point goes up to its root)
		const qboolean keep_hold = b->heldBy && !b->running && cg.time >= b->stepTime && cg.time - b->stepTime <= 250 ? qtrue : qfalse;
		float sq[4], sm[3][3];
		vec3_t sc;
		if (keep_hold)
		{
			int pin = b->heldPoint;
			for (int up = 0; pin >= 0 && b->parent[pin] >= 0 && up < LB_POINTS; up++)
			{
				pin = b->parent[pin];
			}
			b->heldPoint = pin;
			LB_QuatMatrix(b->quat, sm);
			LB_Turn(sm, b->rest[pin], turned);
			VectorSubtract(b->pos[pin], turned, sc);
			memcpy(b->quatPrev, b->quat, sizeof b->quatPrev);
		}
		else
		{
			b->heldBy = 0;
			LB_RootDrawn(b, cg.time, quat_now, centre_now, sq, sc);
			LB_QuatMatrix(sq, sm);
		}
		for (int i = 0; i < b->count; i++)
		{
			LB_Turn(sm, b->conf[i], turned);
			VectorAdd(sc, turned, b->pos[i]);
			VectorCopy(b->pos[i], b->old[i]);
			VectorCopy(b->conf[i], b->confPrev[i]);
		}
		if (keep_hold)
		{
			VectorSubtract(b->pos[b->heldPoint], cent->lerpOrigin, b->heldOff);
		}
		b->running = qtrue;
		b->asleep = qfalse;
		b->restSince = 0;
		b->stillSince = cg.time;
		b->stepTime = cg.time;
		b->poseWasTime = cg.time;
		memcpy(b->quatWas, quat_now, sizeof b->quatWas);
		VectorCopy(centre_now, b->centreWas);
	}
	// in the grip: taken up (or by another) - it hangs on the point nearest to his aim; let go - drawn back to the server's pose
	if (can_swing && holder && b->heldBy != holder)
	{
		LB_Take(cent, b, holder, quat_now, centre_now);
	}
	else if (b->heldBy && (!holder || !can_swing))
	{
		LB_LetGo(b, quat_now, centre_now);
	}
	if (b->blendStart && cg.time - b->blendStart >= LB_HOLD_BLEND_MS)
	{
		b->blendStart = 0;
	}
	moved = Distance(centre_now, b->centreWas) > 0.05f || b->blendStart || b->bornTime
		|| fabsf(quat_now[0] * b->quatWas[0] + quat_now[1] * b->quatWas[1] + quat_now[2] * b->quatWas[2] + quat_now[3] * b->quatWas[3]) < 0.99999f;
	if (moved || held)
	{
		b->stillSince = cg.time;
	}
	if (b->asleep && (moved || held))
	{
		b->asleep = qfalse;
		b->restSince = 0;
	}
	if (b->asleep)
	{
		b->stepTime = cg.time;
	}
	gravity = cg.predictedPlayerState.gravity > 0 ? (float)cg.predictedPlayerState.gravity : 800.0f;
	wet = CG_PointContents(centre_now, -1) & MASK_WATER ? qtrue : qfalse;
	while (!b->asleep && b->stepTime + LB_STEP_MS <= cg.time)
	{
		const int t = b->stepTime + LB_STEP_MS;
		const float f = cg.time > b->poseWasTime ? (float)(t - b->poseWasTime) / (float)(cg.time - b->poseWasTime) : 1.0f;
		float q[4], mt[3][3];
		vec3_t c, step;
		LB_QuatBlend(b->quatWas, quat_now, f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f, q);
		LB_QuatMatrix(q, mt);
		LB_Lerp(b->centreWas, f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f, centre_now, c);
		// (the root's way in one step, for a held part's drag)
		VectorSubtract(centre_now, b->centreWas, step);
		VectorScale(step, (float)LB_STEP_MS / (float)(cg.time > b->poseWasTime ? cg.time - b->poseWasTime : LB_STEP_MS), step);
		memcpy(b->confPrev, b->conf, sizeof b->confPrev);
		if (b->heldBy)
		{
			// swinging: its held point goes where the server has the part's origin (what was left between them when it
			// was taken goes as fast as single player's held point goes to the grip), the root turns about it
			const float keep = 1.0f - LB_HOLD_RATE * LB_STEP;
			vec3_t pin_at;
			LB_Turn(mt, b->centre, turned);
			VectorSubtract(c, turned, pin_at);
			VectorScale(b->heldOff, keep > 0.0f ? keep : 0.0f, b->heldOff);
			VectorAdd(pin_at, b->heldOff, pin_at);
			memcpy(b->quatPrev, b->quat, sizeof b->quatPrev);
			LB_Step(cent, b, mt, c, step, qtrue, wet, gravity, b->heldPoint, pin_at);
		}
		else
		{
			float qr[4], mr[3][3];
			vec3_t cr;
			LB_RootDrawn(b, t, q, c, qr, cr);
			LB_QuatMatrix(qr, mr);
			LB_Step(cent, b, mr, cr, step, held, wet, gravity, -1, NULL);
		}
		b->stepTime = t;
		if (++steps >= 10)
		{
			b->stepTime = cg.time; // (a long frame: the rest is let go)
			break;
		}
	}
	b->poseWasTime = cg.time;
	memcpy(b->quatWas, quat_now, sizeof b->quatWas);
	VectorCopy(centre_now, b->centreWas);

	// does it lie? (its joints still while the part lies still: no more steps until the part moves)
	if (steps)
	{
		for (int i = 0; i < b->count; i++)
		{
			if (b->parent[i] >= 0)
			{
				const float way = Distance(b->pos[i], b->old[i]) / LB_STEP;
				fastest = way > fastest ? way : fastest;
			}
		}
		if (b->touching && fastest < 16.0f && !moved && !held)
		{
			if (!b->restSince)
			{
				b->restSince = cg.time;
			}
		}
		else
		{
			b->restSince = 0;
		}
		if ((b->restSince && cg.time - b->restSince >= 250) || cg.time - b->stillSince > 15000)
		{
			b->asleep = qtrue;
			memcpy(b->confPrev, b->conf, sizeof b->confPrev);
		}
	}

	// drawn between its last two steps (single player 10b91b7: the joints as smooth as the part)
	frac = (float)(cg.time - b->stepTime) / (float)LB_STEP_MS;
	frac = frac < 0.0f ? 0.0f : frac > 1.0f ? 1.0f : frac;
	for (int i = 0; i < b->count; i++)
	{
		LB_Lerp(b->confPrev[i], frac, b->conf[i], conf[i]);
	}
	// the root as it is drawn: where the server has the part - in the grip turned as it swings (between its last two
	// steps) on its held point where the server has the part now; let go, on its way back (and turned about the upright
	// as it was let go)
	if (b->heldBy)
	{
		LB_QuatBlend(b->quatPrev, b->quat, frac, b->drawQuat);
		LB_QuatMatrix(b->drawQuat, draw_m);
		VectorAdd(cent->lerpOrigin, b->heldOff, b->drawPin);
		LB_Turn(draw_m, b->rest[b->heldPoint], turned);
		VectorSubtract(b->drawPin, turned, draw_centre);
		own_pose = qtrue;
	}
	else if (b->blendStart || b->yawKept || b->bornTime)
	{
		float q[4];
		LB_RootDrawn(b, cg.time, quat_now, centre_now, q, draw_centre);
		LB_QuatMatrix(q, draw_m);
		own_pose = qtrue;
	}
	else
	{
		memcpy(draw_m, m, sizeof draw_m);
		VectorCopy(centre_now, draw_centre);
	}
	LB_Pose(cent, b, (const vec3_t*)conf);
	{
		// a trunk whose spine is bent: the model is drawn so that its chest is where the root is
		vec3_t origin, angles;
		if (LB_SpineDrawn(b, (const vec3_t*)conf, draw_m, draw_centre, origin, angles))
		{
			VectorCopy(origin, cent->lerpOrigin);
			VectorCopy(angles, cent->lerpAngles);
		}
		else if (own_pose)
		{
			LB_Turn(draw_m, b->centre, turned);
			VectorSubtract(draw_centre, turned, cent->lerpOrigin);
			LB_MatrixAngles(draw_m, cent->lerpAngles);
		}
	}
}