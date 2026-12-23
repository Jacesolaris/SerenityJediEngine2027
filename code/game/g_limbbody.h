/*
===========================================================================
Cut-off body parts as bodies (g_limbBody 1; 0 = the point physics of LimbThink)

A "limb" entity - a classic limb or a saber slice piece - was a single point
with a small box at its cut bone: its mesh hung over steps, stood in walls and
lay as flat-pose rules said. Here a part is a BODY: points at the joints it
really has (read from its own frozen skeleton), each with the thickness of the
flesh round it, each traced against the world. Every step the points move by
themselves (speed, gravity, water), are stopped by the world (bounce, friction)
and are then put back into the part's shape, turned and moved as a whole to
where they fit best (shape matching: the rotation is taken out of the points'
places step by step, so two or three points in a line are no problem). The
part turns, rolls and comes to lie by itself; the entity's origin and angles
come out of the points.

Drawn through TR_LINEAR_STOP trajectories from the state of the last think to
this one (the cgame reads them from the entity): 50 ms behind, never through
anything.

LIMP parts (g_limbLimp 1): only the part's ROOT is put back into shape - a
limb's first bone, a trunk with its shoulders and the neck's foot. The joints
below hang on sticks of their bones' length (and cannot fold shut), and the
bones are turned to follow them (LimbBody_Pose): a cut-off arm bends at the
elbow and the wrist, a trunk's arms and head hang, and the trunk itself gives
at the spine (its root is the chest; the rest below hangs on it the other
way round, LimbBody_Spine). Drawn, the joints go from
the state of the last think to this one like the part itself
(G_LimbBodyDrawPose, called by the cgame every frame).

The table is not saved: a part in motion after a load is built again from
where it is (G_LimbBodyReset from InitGame).

Included by g_combat.cpp only, after the saber slice helpers.
===========================================================================
*/
#pragma once
#include <vector>
#include "rd-vanilla/tr_saberslice.h" // the cut rules themselves: who goes with the cut-away side of a cut ("a cut's owners", below)

constexpr int LIMB_BODY_POINTS = 16; // (a trunk with both arms, neck, head and the two joints of its spine: 14)
constexpr int LIMB_BODY_COUNT = 64;
constexpr float LIMB_BODY_STEP = 0.025f; // seconds: two steps per think
constexpr int LIMB_BODY_THINK = 50; // ms

struct limbBody_t
{
	int entNum; // 0 = free (entity 0 is the player)
	int lifeStamp; // the entity's 'freetime' when the body was made: the same through one life of the entity number
	int count;
	qboolean awake;
	qboolean touching; // a point touched the world in the last think
	qboolean wet; // its centre is in water
	int restSince; // since when it has hardly moved; 0 = it moves
	int wakeTime;
	int airTime; // since when no point has touched anything
	// what it lies on, if that can go (a lift, a crate; LimbBody_Ride): 'under' is what a point last came down on
	int under, rideEnt; // ENTITYNUM_NONE: the world
	vec3_t rideOrg; // where that was at the last think
	int lookNext; // it lies: when it looks under itself again
	float mass[LIMB_BODY_POINTS];
	float radius[LIMB_BODY_POINTS];
	vec3_t rest[LIMB_BODY_POINTS]; // each point against the root's centre, in the part's own space, in the frozen pose
	vec3_t conf[LIMB_BODY_POINTS]; // ... as the part is now (a limp part's joints have bent)
	vec3_t centre; // the root's centre in the part's own space (the entity's origin is 0 0 0 there)
	// limp parts (g_limbLimp): a point of the ROOT (parent -1) is rigid with the entity; the others hang on their parent
	// by a stick, and the bone at the parent's joint is turned to follow it
	signed char parent[LIMB_BODY_POINTS];
	signed char grand[LIMB_BODY_POINTS]; // the point before the parent along the limb (the joint cannot fold shut), -1 none
	float length[LIMB_BODY_POINTS]; // of the stick
	const char* bone[LIMB_BODY_POINTS]; // the bone that follows the stick
	float frame[LIMB_BODY_POINTS][3][3]; // that bone's turn in the frozen pose (model space)
	const mdxaBone_t* inv[LIMB_BODY_POINTS]; // its BasePoseMatInv
	float fold[LIMB_BODY_POINTS]; // the least distance to 'grand'
	float rootMass;
	float scale; // the model's
	qboolean limp; // it has points that hang
	qboolean known; // it has been in motion as a body before (its points' places 'conf' are its own)
	// A part is made rigid. Its joints are let go when its pose has come to rest: for a moment after the cut the
	// skeleton still blends into the animation it was in (pausing an animation does not stop its blend), and bones
	// turned from a pose that is not the final one end up beside their points.
	qboolean wantLimp;
	int settleNext; // when the pose is looked at again
	const char* self[LIMB_BODY_POINTS]; // the bone whose joint each point is (none: the cut point, a tip)
	vec3_t settleAt[LIMB_BODY_POINTS]; // where each joint was at the last look (the part's own space)
	vec3_t pos[LIMB_BODY_POINTS]; // world, now
	vec3_t old[LIMB_BODY_POINTS]; // world, one step ago: pos - old is the point's way per step
	float quat[4]; // w x y z: the part's own space -> world
	vec3_t drawOrg, drawAng; // the entity's origin and angles at the last think
	// in the grip (G_LimbHoldTo, g_limbHoldSwing): ONE point of the root is led to where the grip wants the part; the
	// part turns about that point, hangs on it and swings
	qboolean held;
	int heldPoint;
	int heldTime; // the grip's last word (a grip that ends without one lets go by itself)
	vec3_t heldTo; // where the grip wants the held point (world)
	qboolean heldDrawn; // 'heldPos' is the trajectory of the last think
	trajectory_t heldPos; // (the grip's own code gives whatever it holds a trajectory every frame: put back from here)
	// drawn (G_LimbBodyDrawPose): a limp part's joints go from 'confOld' to 'conf' over the 'poseMs' before 'poseTime' -
	// as the entity's place and angles do (LimbBody_Out's trajectories)
	vec3_t confOld[LIMB_BODY_POINTS];
	int poseTime, poseMs;
	qboolean poseDone; // the last think's pose stands: nothing new to draw until the next think
	// a trunk piece: which arms / legs go with it - found when it is first built (LimbBody_ChainSide), kept after
	qboolean chainKnown;
	signed char chainWith[4];
	// ... or, for a part whose cuts have their owners (LimbBody_Owned): each chain's joints that are the part's, as bits
	qboolean maskKnown;
	int chainMask[6];
	// the trunk below the chest (LimbBody_Spine): these points hang "down" - the bones that follow them are ABOVE the
	// chest in the skeleton. spineT: the chest's joint they hang on; spineA: the first of them; spineB: the second (-1)
	qboolean down[LIMB_BODY_POINTS];
	int spineT, spineA, spineB;
};

static limbBody_t s_limbBody[LIMB_BODY_COUNT];
static short s_limbBodyOf[MAX_GENTITIES]; // slot + 1 by entity number

static cvar_t* G_LimbBodyCvar()
{
	static cvar_t* cv = nullptr;
	if (!cv)
	{
		cv = gi.cvar("g_limbBody", "1", CVAR_ARCHIVE);
	}
	return cv;
}

// g_limbHoldSwing 1: a part in the grip hangs on the point it was taken by and swings (0 = carried stiff, as before)
constexpr float LIMB_HOLD_RATE = 8.0f; // the held point goes this many times the way that is left per second ...
constexpr float LIMB_HOLD_SPEED = 500.0f; // ... at most this fast (both: as the grip moved a part before)
constexpr float LIMB_HOLD_DRAG = 1.6f; // per second: what the swing loses (the points' way against the held point)
constexpr int LIMB_HOLD_LOST_MS = 300; // no word from the grip for this long: let go
// the trunk's joints below the chest: no nearer to the point before than this part of the two sticks' length - a bend
// of about 33 degrees at each (an arm's joint: 0.5, it folds to 60 degrees)
constexpr float LIMB_SPINE_FOLD = 0.96f;
constexpr float LIMB_CHEST_TOP = 5.4f; // a trunk piece: the thickness of the flesh at the neck's foot (the chest's upper end)

static cvar_t* G_LimbHoldCvar()
{
	static cvar_t* cv = nullptr;
	if (!cv)
	{
		cv = gi.cvar("g_limbHoldSwing", "1", CVAR_ARCHIVE);
	}
	return cv;
}

// a new game or a loaded one: no body is known (the table is not saved)
void G_LimbBodyReset()
{
	memset(s_limbBody, 0, sizeof(s_limbBody));
	memset(s_limbBodyOf, 0, sizeof(s_limbBodyOf));
}

static limbBody_t* LimbBody_Of(const gentity_t* ent)
{
	const int slot = s_limbBodyOf[ent->s.number];
	// (of THIS life of the entity number: a part that was freed leaves its slot as it is, and a new part with the same
	// number was handed the old one's body - its points, joints and bones. DH 2026-12-02)
	if (slot > 0 && s_limbBody[slot - 1].entNum == ent->s.number && s_limbBody[slot - 1].lifeStamp == ent->freetime)
	{
		return &s_limbBody[slot - 1];
	}
	return nullptr;
}

static qboolean LimbBody_Has(const gentity_t* ent)
{
	return LimbBody_Of(ent) && G_LimbBodyCvar()->integer ? qtrue : qfalse;
}

static limbBody_t* LimbBody_Alloc(const gentity_t* ent)
{
	limbBody_t* b = LimbBody_Of(ent);
	if (!b)
	{
		for (auto& slot : s_limbBody)
		{
			const gentity_t* user = slot.entNum > 0 ? &g_entities[slot.entNum] : nullptr;
			if (!user || !user->inuse || user->e_ThinkFunc != thinkF_LimbThink || s_limbBodyOf[slot.entNum] != &slot - s_limbBody + 1)
			{
				b = &slot;
				break;
			}
		}
	}
	if (!b)
	{
		return nullptr;
	}
	memset(b, 0, sizeof(*b));
	b->entNum = ent->s.number;
	b->lifeStamp = ent->freetime;
	b->under = b->rideEnt = ENTITYNUM_NONE;
	s_limbBodyOf[ent->s.number] = static_cast<short>(b - s_limbBody + 1);
	return b;
}

// ---------------------------------------------------------------- small maths
// m = the turn as a matrix: world = m * own (columns: the part's forward, left, up)
static void LimbBody_QuatMatrix(const float* q, float m[3][3])
{
	const float w = q[0], x = q[1], y = q[2], z = q[3];
	m[0][0] = 1 - 2 * (y * y + z * z); m[0][1] = 2 * (x * y - w * z); m[0][2] = 2 * (x * z + w * y);
	m[1][0] = 2 * (x * y + w * z); m[1][1] = 1 - 2 * (x * x + z * z); m[1][2] = 2 * (y * z - w * x);
	m[2][0] = 2 * (x * z - w * y); m[2][1] = 2 * (y * z + w * x); m[2][2] = 1 - 2 * (x * x + y * y);
}

static void LimbBody_MatrixQuat(const float m[3][3], float* q)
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

static void LimbBody_AnglesMatrix(const vec3_t angles, float m[3][3])
{
	vec3_t axis[3] = {};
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
static void LimbBody_MatrixAngles(const float m[3][3], vec3_t angles)
{
	float down = -m[2][0]; // forward's z is -sin(pitch)
	down = down > 1.0f ? 1.0f : down < -1.0f ? -1.0f : down;
	angles[PITCH] = RAD2DEG(asinf(down));
	if (fabsf(down) > 0.9999f)
	{
		// straight up or down: yaw and roll are the same turn - all of it into yaw
		angles[YAW] = RAD2DEG(atan2f(-m[0][1], m[1][1]));
		angles[ROLL] = 0.0f;
	}
	else
	{
		angles[YAW] = RAD2DEG(atan2f(m[1][0], m[0][0]));
		angles[ROLL] = RAD2DEG(atan2f(m[2][1], m[2][2])); // left's z over up's z
	}
}

static void LimbBody_Turn(const float m[3][3], const vec3_t in, vec3_t out)
{
	out[0] = m[0][0] * in[0] + m[0][1] * in[1] + m[0][2] * in[2];
	out[1] = m[1][0] * in[0] + m[1][1] * in[1] + m[1][2] * in[2];
	out[2] = m[2][0] * in[0] + m[2][1] * in[1] + m[2][2] * in[2];
}

static void LimbBody_TurnBack(const float m[3][3], const vec3_t in, vec3_t out)
{
	out[0] = m[0][0] * in[0] + m[1][0] * in[1] + m[2][0] * in[2];
	out[1] = m[0][1] * in[0] + m[1][1] * in[1] + m[2][1] * in[2];
	out[2] = m[0][2] * in[0] + m[1][2] * in[1] + m[2][2] * in[2];
}

static void LimbBody_Mul3(const float a[3][3], const float b[3][3], float out[3][3])
{
	for (int r = 0; r < 3; r++)
	{
		for (int c = 0; c < 3; c++)
		{
			out[r][c] = a[r][0] * b[0][c] + a[r][1] * b[1][c] + a[r][2] * b[2][c];
		}
	}
}

// the shortest turn that takes the direction of 'from' to that of 'to'
static void LimbBody_Between(const vec3_t from, const vec3_t to, float m[3][3])
{
	vec3_t a = {}, b = {}, axis = {};
	VectorCopy(from, a);
	VectorCopy(to, b);
	float q[4] = { 1.0f, 0.0f, 0.0f, 0.0f };
	if (VectorNormalize(a) > 0.001f && VectorNormalize(b) > 0.001f)
	{
		const float dot = DotProduct(a, b);
		if (dot < -0.9999f)
		{
			// straight back: about any axis across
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
			CrossProduct(a, b, axis);
			q[0] = 1.0f + dot; q[1] = axis[0]; q[2] = axis[1]; q[3] = axis[2];
			const float len = sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
			for (float& k : q)
			{
				k /= len;
			}
		}
	}
	LimbBody_QuatMatrix(q, m);
}

// 3x4 matrices as Ghoul2 has them (rotation | translation): out = a * b
static void LimbBody_Mul34(const mdxaBone_t& a, const mdxaBone_t& b, mdxaBone_t* out)
{
	mdxaBone_t r = {};
	for (int i = 0; i < 3; i++)
	{
		for (int j = 0; j < 3; j++)
		{
			r.matrix[i][j] = a.matrix[i][0] * b.matrix[0][j] + a.matrix[i][1] * b.matrix[1][j] + a.matrix[i][2] * b.matrix[2][j];
		}
		r.matrix[i][3] = a.matrix[i][0] * b.matrix[0][3] + a.matrix[i][1] * b.matrix[1][3] + a.matrix[i][2] * b.matrix[2][3] + a.matrix[i][3];
	}
	*out = r;
}

static qboolean LimbBody_Inv34(const mdxaBone_t& m, mdxaBone_t* out)
{
	const float a = m.matrix[0][0], b = m.matrix[0][1], c = m.matrix[0][2];
	const float d = m.matrix[1][0], e = m.matrix[1][1], f = m.matrix[1][2];
	const float g = m.matrix[2][0], h = m.matrix[2][1], i = m.matrix[2][2];
	const float det = a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g);
	if (det > -1.0e-8f && det < 1.0e-8f)
	{
		return qfalse;
	}
	mdxaBone_t r = {};
	r.matrix[0][0] = (e * i - f * h) / det; r.matrix[0][1] = (c * h - b * i) / det; r.matrix[0][2] = (b * f - c * e) / det;
	r.matrix[1][0] = (f * g - d * i) / det; r.matrix[1][1] = (a * i - c * g) / det; r.matrix[1][2] = (c * d - a * f) / det;
	r.matrix[2][0] = (d * h - e * g) / det; r.matrix[2][1] = (b * g - a * h) / det; r.matrix[2][2] = (a * e - b * d) / det;
	for (int k = 0; k < 3; k++)
	{
		r.matrix[k][3] = -(r.matrix[k][0] * m.matrix[0][3] + r.matrix[k][1] * m.matrix[1][3] + r.matrix[k][2] * m.matrix[2][3]);
	}
	*out = r;
	return qtrue;
}

// ---------------------------------------------------------------- limp parts: the skeleton's base pose
// g_limbLimp 1: the joints of a cut-off part give way (0 = every part is one rigid piece)
static cvar_t* G_LimbLimpCvar()
{
	static cvar_t* cv = nullptr;
	if (!cv)
	{
		cv = gi.cvar("g_limbLimp", "1", CVAR_ARCHIVE);
	}
	return cv;
}

// The bones that are turned, and each one's BasePoseMatInv - read once per skeleton file from its skeleton block (the
// game has no other way to it; a bone override works in base pose space, see LimbBody_Pose).
static const char* const s_limbSkelNames[] = { "rhumerus", "rradius", "rhand", "lhumerus", "lradius", "lhand", "rfemurYZ", "rtibia", "rtalus",
	"lfemurYZ", "ltibia", "ltalus", "cervical", "cranium", "thoracic", "upper_lumbar" };
constexpr int LIMB_SKEL_NAMES = 16;
constexpr int LIMB_SKEL_FILES = 8;
struct limbSkel_t
{
	char gla[MAX_QPATH];
	qboolean found[LIMB_SKEL_NAMES];
	mdxaBone_t inv[LIMB_SKEL_NAMES];
};
static limbSkel_t s_limbSkel[LIMB_SKEL_FILES];
static int s_limbSkelNext = 0;

static const mdxaBone_t* LimbBody_BasePoseInv(gentity_t* ent, const char* bone)
{
	const char* gla = gi.G2API_GetGLAName(&ent->ghoul2[ent->playerModel]);
	if (!gla || !gla[0] || !bone)
	{
		return nullptr;
	}
	limbSkel_t* skel = nullptr;
	for (auto& known : s_limbSkel)
	{
		if (Q_stricmp(known.gla, gla) == 0)
		{
			skel = &known;
			break;
		}
	}
	if (!skel)
	{
		skel = &s_limbSkel[s_limbSkelNext];
		s_limbSkelNext = (s_limbSkelNext + 1) % LIMB_SKEL_FILES;
		memset(skel, 0, sizeof(*skel));
		Q_strncpyz(skel->gla, gla, sizeof(skel->gla));
		char path[MAX_QPATH] = {};
		Com_sprintf(path, sizeof(path), "%s%s", gla, strstr(gla, ".gla") ? "" : ".gla");
		fileHandle_t file = 0;
		const int len = gi.FS_FOpenFile(path, &file, FS_READ);
		if (file)
		{
			static byte block[160 * 1024]; // the skeleton block stands right behind the header
			mdxaHeader_t head = {};
			if (len > static_cast<int>(sizeof(head)) && gi.FS_Read(&head, sizeof(head), file) == static_cast<int>(sizeof(head))
				&& head.ident == MDXA_IDENT && head.numBones > 0 && head.numBones < 1024)
			{
				int size = len - static_cast<int>(sizeof(head));
				size = size > static_cast<int>(sizeof(block)) ? static_cast<int>(sizeof(block)) : size;
				if (gi.FS_Read(block, size, file) == size)
				{
					const int* offsets = reinterpret_cast<const int*>(block);
					for (int i = 0; i < head.numBones && (i + 1) * 4 <= size; i++)
					{
						if (offsets[i] < 0 || offsets[i] + static_cast<int>(sizeof(mdxaSkel_t)) > size)
						{
							continue;
						}
						const auto bone_info = reinterpret_cast<const mdxaSkel_t*>(block + offsets[i]);
						for (int n = 0; n < LIMB_SKEL_NAMES; n++)
						{
							if (!skel->found[n] && Q_stricmpn(bone_info->name, s_limbSkelNames[n], MAX_QPATH) == 0)
							{
								skel->inv[n] = bone_info->BasePoseMatInv;
								skel->found[n] = qtrue;
							}
						}
					}
				}
			}
			gi.FS_FCloseFile(file);
		}
	}
	for (int n = 0; n < LIMB_SKEL_NAMES; n++)
	{
		if (skel->found[n] && Q_stricmp(s_limbSkelNames[n], bone) == 0)
		{
			return &skel->inv[n];
		}
	}
	return nullptr;
}

// ---------------------------------------------------------------- the points of a part
// a bone's place in the part's own space (model space: the entity's origin is 0 0 0, no angles)
static qboolean LimbBody_BonePos(gentity_t* ent, const char* bone, vec3_t out, mdxaBone_t* matrix_out = nullptr)
{
	const int bolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], bone);
	if (bolt < 0)
	{
		return qfalse;
	}
	mdxaBone_t m = {};
	gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, bolt, &m, vec3_origin, vec3_origin, cg.time ? cg.time : level.time, nullptr,
		ent->s.modelScale);
	vec3_t at = {};
	gi.G2API_GiveMeVectorFromMatrix(m, ORIGIN, at);
	VectorCopy(at, out);
	if (matrix_out)
	{
		*matrix_out = m;
	}
	return qtrue;
}

struct limbMark_t
{
	const char* bone;
	float radius; // of the flesh round the joint
	float mass;
};

// the joints of a humanoid, limb by limb from the trunk outwards
static const limbMark_t s_limbArmR[] = { { "rhumerus", 3.4f, 1.0f }, { "rradius", 2.6f, 0.8f }, { "rhand", 2.2f, 0.6f } };
static const limbMark_t s_limbArmL[] = { { "lhumerus", 3.4f, 1.0f }, { "lradius", 2.6f, 0.8f }, { "lhand", 2.2f, 0.6f } };
static const limbMark_t s_limbLegR[] = { { "rfemurYZ", 4.6f, 1.6f }, { "rtibia", 3.4f, 1.2f }, { "rtalus", 2.8f, 0.8f } };
static const limbMark_t s_limbLegL[] = { { "lfemurYZ", 4.6f, 1.6f }, { "ltibia", 3.4f, 1.2f }, { "ltalus", 2.8f, 0.8f } };
static const limbMark_t s_limbNeck[] = { { "cervical", 3.2f, 0.8f }, { "cranium", 4.4f, 1.4f } };
static const limbMark_t s_limbSpine[] = { { "pelvis", 6.2f, 3.0f }, { "thoracic", 6.4f, 3.0f } };
struct limbChain_t
{
	const limbMark_t* marks;
	int count;
	float tip; // the flesh goes on this far past the last joint (hand, foot, skull)
};
static const limbChain_t s_limbChains[] = {
	{ s_limbArmR, 3, 5.0f }, { s_limbArmL, 3, 5.0f }, { s_limbLegR, 3, 4.0f }, { s_limbLegL, 3, 4.0f }, { s_limbNeck, 2, 6.0f }, { s_limbSpine, 2, 0.0f }
};
constexpr int LIMB_CHAIN_COUNT = 6;

struct limbBuild_t
{
	int count;
	vec3_t pos[LIMB_BODY_POINTS];
	float radius[LIMB_BODY_POINTS];
	float mass[LIMB_BODY_POINTS];
	// for limp parts: the point each one hangs on (-1: of the root), the one before that, the bone at the parent's joint,
	// and what the point itself is: a bone's joint, or the tip past the last joint
	signed char parent[LIMB_BODY_POINTS];
	signed char grand[LIMB_BODY_POINTS];
	const char* bone[LIMB_BODY_POINTS];
	const char* self[LIMB_BODY_POINTS];
	float tip[LIMB_BODY_POINTS];
	signed char chain_with[4]; // a trunk piece, per arm / leg: 1 its first joint goes with it, 2 the rest does (-1: not asked)
	qboolean mask_known; // the part's cuts have their owners: 'chain_mask' says which joints of each chain are the part's
	int chain_mask[LIMB_CHAIN_COUNT]; // bit i: the chain's joint i (-1: not asked)
	qboolean down[LIMB_BODY_POINTS]; // it hangs on its parent the other way round (the trunk below the chest)
	int root_joints; // how many joints of the next chain are rigid with the root (99: all of it)
	int chain_before; // the point the next chain's first joint comes after (a piece's cut point), -1 none
};

static int LimbBody_Add(limbBuild_t* build, const vec3_t pos, const float radius, const float mass)
{
	if (build->count >= LIMB_BODY_POINTS)
	{
		return -1;
	}
	const int n = build->count++;
	VectorCopy(pos, build->pos[n]);
	build->radius[n] = radius;
	build->mass[n] = mass;
	build->parent[n] = -1;
	build->grand[n] = -1;
	build->bone[n] = nullptr;
	build->self[n] = nullptr;
	build->tip[n] = 0.0f;
	build->down[n] = qfalse;
	return n;
}

// the joints of chain 'c' from index 'from' up to (not with) 'to', and the tip past the last one if the chain is whole. 'planes' / 'signs': a joint has to be on
// the kept side of each (sign +1: the positive side is kept). 'keep_mask': only these joints (bit i: joint i) - a part
// whose cuts have their owners (LimbBody_OwnedMask).
static void LimbBody_AddChain(gentity_t* ent, limbBuild_t* build, const int c, const int from, const int to, float (*planes)[4], const float* signs,
	const int plane_count, const float scale, const int keep_mask = -1)
{
	const limbChain_t& chain = s_limbChains[c];
	vec3_t last = {}, before = {};
	qboolean have_last = qfalse, have_before = qfalse;
	int last_point = -1, before_point = build->chain_before, kept_joints = 0;
	const char* last_bone = nullptr;
	for (int i = 0; i < chain.count && i < to; i++)
	{
		vec3_t p = {};
		if (!LimbBody_BonePos(ent, chain.marks[i].bone, p))
		{
			continue;
		}
		if (i < from)
		{
			VectorCopy(p, before);
			have_before = qtrue;
			continue;
		}
		qboolean kept = keep_mask >> i & 1 ? qtrue : qfalse; // (no mask: every joint)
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
		const int n = LimbBody_Add(build, p, chain.marks[i].radius * scale, chain.marks[i].mass);
		if (n >= 0)
		{
			build->self[n] = chain.marks[i].bone;
			if (kept_joints >= build->root_joints && last_point >= 0)
			{
				// it hangs on the joint before it; that joint's bone follows
				build->parent[n] = static_cast<signed char>(last_point);
				build->grand[n] = static_cast<signed char>(before_point);
				build->bone[n] = last_bone;
			}
			before_point = last_point >= 0 ? last_point : build->chain_before;
			last_point = n;
			last_bone = chain.marks[i].bone;
			kept_joints++;
		}
	}
	if (have_last && have_before && chain.tip > 0.0f && to >= chain.count && (keep_mask >> (chain.count - 1) & 1))
	{
		vec3_t dir = {}, tip = {};
		VectorSubtract(last, before, dir);
		if (VectorNormalize(dir) > 0.1f)
		{
			VectorMA(last, chain.tip * scale, dir, tip);
			const int n = LimbBody_Add(build, tip, chain.marks[chain.count - 1].radius * scale, 0.4f);
			if (n >= 0 && last_point >= 0)
			{
				build->tip[n] = chain.tip * scale;
				if (kept_joints >= build->root_joints)
				{
					build->parent[n] = static_cast<signed char>(last_point);
					build->grand[n] = static_cast<signed char>(before_point);
					build->bone[n] = last_bone;
				}
			}
		}
	}
}

// which chain and which place in it a bone is (-1: none of them)
static int LimbBody_FindMark(const char* bone, int* index)
{
	for (int c = 0; c < LIMB_CHAIN_COUNT; c++)
	{
		for (int i = 0; i < s_limbChains[c].count; i++)
		{
			if (Q_stricmp(s_limbChains[c].marks[i].bone, bone) == 0)
			{
				*index = i;
				return c;
			}
		}
	}
	return -1;
}

// DH 2026-12-02 ("Der Hauptkoerper bleibt starr, statt auch so beweglich zu sein und zu ragdollen"): a piece cut
// through the trunk gives at the spine. Its root is the CHEST - the chest's joint, the shoulders, the neck's foot. What
// is left of the trunk below hangs on the chest's joint: the cut end (point 0), and for a cut of the lowest slot
// ('two') the joint between them. They hang "down": the bones that follow them are above the chest in the skeleton
// (LimbBody_Spine).
static void LimbBody_SpineDown(gentity_t* ent, limbBuild_t* build, const qboolean two, const float scale)
{
	int chest = -1, neck = -1;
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
	if (neck >= 0 && build->radius[neck] < LIMB_CHEST_TOP * scale)
	{
		// (the chest's upper end: as thick as a chest is between the shoulders. With the neck's own 3.2 against the
		// chest joint's 6.4 a chest lay 38 degrees off the floor, and every trunk that lay was folded as far as it went.)
		build->radius[neck] = LIMB_CHEST_TOP * scale;
	}
	int mid = -1;
	vec3_t at = {};
	if (two && LimbBody_BonePos(ent, "upper_lumbar", at) && Distance(at, build->pos[chest]) > 1.0f && Distance(at, build->pos[0]) > 1.0f)
	{
		mid = LimbBody_Add(build, at, 6.0f * scale, 2.0f);
	}
	if (mid >= 0)
	{
		build->self[mid] = "upper_lumbar";
		build->parent[mid] = static_cast<signed char>(chest);
		build->grand[mid] = static_cast<signed char>(neck);
		build->bone[mid] = "thoracic"; // (the bone at the chest's joint)
		build->down[mid] = qtrue;
		build->parent[0] = static_cast<signed char>(mid);
		build->grand[0] = static_cast<signed char>(chest);
		build->bone[0] = "upper_lumbar";
		build->down[0] = qtrue;
	}
	else
	{
		build->parent[0] = static_cast<signed char>(chest);
		build->grand[0] = static_cast<signed char>(neck);
		build->bone[0] = "thoracic";
		build->down[0] = qtrue;
	}
}

// ---------------------------------------------------------------- a cut's owners
// DH 2026-12-02 ("Das model wurde dupliziert ... die Teile sind nicht wirklich alle beweglich"; his word "Weg A ...
// dann lets go"): WHO goes with the cut-away side of a cut - the arm above a slanted cut through the chest, a forearm
// raised over a cut at the neck's foot - is decided by the GAME, once, as it cuts, from the pose of that moment. The
// decision is kept with the cut (two floats: tr_types.h "A cut's OWNERS") and every piece inherits its body's cuts
// with it. The renderer draws by it, and the bodies of the pieces are built by it (LimbBody_Owned): what is drawn with
// a piece is the piece's, and nothing is drawn twice.
// Before, the renderer decided when it first DREW a cut - every entity for itself, and a piece once more for each
// earlier cut of its body, in the pose it had by then (a ragdoll that had fallen meanwhile): an arm could be drawn on
// the body and again on a later piece, or on neither of them; and a piece's body had to guess what would be drawn
// (LimbBody_ChainSide - still the way for a cut without owners: an older save, g_saberSliceOwned 0).
// The rules themselves are the renderer's (tr_saberslice.h), used here as they are.
constexpr int LIMB_GLA_FILES = 48;
struct limbGla_t
{
	char name[MAX_QPATH] = {};
	std::vector<byte> data; // the GLA's header and its skeleton block as the file has them; empty: not readable
};
static limbGla_t s_limbGla[LIMB_GLA_FILES];
static int s_limbGlaCount = 0;

// the skeleton of a body as the cut rules read it. Once read it is kept for good: the rules' own tables go by its address.
static const mdxaHeader_t* LimbBody_Gla(gentity_t* ent)
{
	const char* gla = gi.G2API_GetGLAName(&ent->ghoul2[ent->playerModel]);
	if (!gla || !gla[0])
	{
		return nullptr;
	}
	for (int i = 0; i < s_limbGlaCount; i++)
	{
		if (Q_stricmp(s_limbGla[i].name, gla) == 0)
		{
			return s_limbGla[i].data.empty() ? nullptr : reinterpret_cast<const mdxaHeader_t*>(s_limbGla[i].data.data());
		}
	}
	if (s_limbGlaCount >= LIMB_GLA_FILES)
	{
		return nullptr; // (more skeletons than a game has: such a cut is decided by the renderer, as before)
	}
	limbGla_t& g = s_limbGla[s_limbGlaCount++];
	Q_strncpyz(g.name, gla, sizeof(g.name));
	char path[MAX_QPATH] = {};
	Com_sprintf(path, sizeof(path), "%s%s", gla, strstr(gla, ".gla") ? "" : ".gla");
	fileHandle_t file = 0;
	const int len = gi.FS_FOpenFile(path, &file, FS_READ);
	if (!file)
	{
		return nullptr;
	}
	mdxaHeader_t head = {};
	const int head_size = static_cast<int>(sizeof(head));
	if (len > head_size && gi.FS_Read(&head, head_size, file) == head_size && head.ident == MDXA_IDENT && head.numBones > 0
		&& head.numBones <= SLICE_MAX_BONES)
	{
		// the skeleton block stands right behind the header: the table of offsets, then the bones. (Read with what comes
		// after it: the last bone's entry is shorter than the struct if it has no children.)
		static byte block[512 * 1024];
		int size = len - head_size;
		size = size > static_cast<int>(sizeof(block)) ? static_cast<int>(sizeof(block)) : size;
		qboolean good = gi.FS_Read(block, size, file) == size ? qtrue : qfalse;
		const int* offsets = reinterpret_cast<const int*>(block);
		int used = head.numBones * 4;
		for (int i = 0; good && i < head.numBones; i++)
		{
			if ((i + 1) * 4 > size || offsets[i] < 0 || offsets[i] + static_cast<int>(sizeof(mdxaSkel_t)) > size
				|| reinterpret_cast<const mdxaSkel_t*>(block + offsets[i])->parent >= head.numBones)
			{
				good = qfalse;
			}
			else if (offsets[i] + static_cast<int>(sizeof(mdxaSkel_t)) > used)
			{
				used = offsets[i] + static_cast<int>(sizeof(mdxaSkel_t));
			}
		}
		if (good)
		{
			g.data.resize(static_cast<size_t>(head_size) + static_cast<size_t>(used));
			memcpy(g.data.data(), &head, sizeof(head));
			memcpy(g.data.data() + head_size, block, static_cast<size_t>(used));
		}
	}
	gi.FS_FCloseFile(file);
	return g.data.empty() ? nullptr : reinterpret_cast<const mdxaHeader_t*>(g.data.data());
}

// a body's pose for the cut rules: bone i's joint as the game sees it right now - about the body's origin and without
// the model's scale (the rules' own lengths are the skeleton's)
struct limbCutPose_t
{
	gentity_t* ent;
	const mdxaHeader_t* gla;
	float scale;
	mdxaBone_t m; // (R_SliceJoint: this matrix times the bone's base place. There is no turn in it: the joint's place itself)
	const mdxaBone_t& EvalRender(const int i)
	{
		memset(&m, 0, sizeof(m));
		vec3_t at = {};
		if (G_SaberSliceBonePos(ent, R_SliceSkel(gla, i)->name, at))
		{
			for (int k = 0; k < 3; k++)
			{
				m.matrix[k][3] = (at[k] - ent->currentOrigin[k]) / scale;
			}
		}
		return m;
	}
};

static cvar_t* G_SliceOwnedCvar()
{
	static cvar_t* cv = nullptr;
	if (!cv)
	{
		cv = gi.cvar("g_saberSliceOwned", "1", CVAR_ARCHIVE);
	}
	return cv;
}

// THE GAME'S CALL AT THE CUT: who goes with the cut-away side of a cut of 'ent' through 'slot' along 'world_plane', as
// the two floats kept with the cut. 0 0: not decided (g_saberSliceOwned 0, a skeleton this cannot read) - the renderer
// decides then when it first draws the cut, as before.
static void LimbBody_CutOwners(gentity_t* ent, const int slot, const float* world_plane, float* two)
{
	two[0] = two[1] = 0.0f;
	const mdxaHeader_t* gla = G_SliceOwnedCvar()->integer ? LimbBody_Gla(ent) : nullptr;
	if (!gla || slot < 0 || slot >= SABERSLICE_SLOT_COUNT)
	{
		return;
	}
	const sliceSkelInfo_t* info = R_SliceSkelInfo(gla);
	if (info->anchor[slot] < 0)
	{
		return;
	}
	static sliceCut_t setup;
	R_SliceCutSetup(gla, info, slot, setup);
	if (setup.decisions > SABERSLICE_OWNED_BITS)
	{
		return; // (more bones to ask than a cut has room for)
	}
	limbCutPose_t pose = {};
	pose.ent = ent;
	pose.gla = gla;
	pose.scale = ent->s.modelScale[2] > 0.0f ? ent->s.modelScale[2] : 1.0f;
	const float pl[4] = { world_plane[0], world_plane[1], world_plane[2],
		(world_plane[3] - DotProduct(world_plane, ent->currentOrigin)) / pose.scale };
	SaberSlice_OwnedToFloats(R_SliceDecide(pose, gla, slot, pl), two);
}

// A part's cuts with their owners: what each cut does to each bone (tr_saberslice.h SLICE_KEEP / PLANE / GONE).
struct limbOwned_t
{
	const mdxaHeader_t* gla;
	int count;
	float sign[MAX_SABER_SLICES]; // +1 the part's own cut (the part IS its cut-away side), -1 a cut its body had before
	float plane[MAX_SABER_SLICES][4]; // in the part's own space
	unsigned char mode[MAX_SABER_SLICES][SLICE_MAX_BONES];
};

// qfalse: one of the part's cuts has no owners (an older save, g_saberSliceOwned 0) - the part is built the old way
static qboolean LimbBody_Owned(gentity_t* ent, limbOwned_t* o)
{
	o->count = 0;
	o->gla = LimbBody_Gla(ent);
	if (!o->gla)
	{
		return qfalse;
	}
	for (int s = 0; s < ent->saberSliceCount && s < MAX_SABER_SLICES; s++)
	{
		unsigned long long bits = 0;
		const int slot = ent->saberSliceBone[s];
		const saberSliceSeg_t* seg = SaberSlice_FindSeg(slot, G_SaberSliceHasBone, &ent->ghoul2[ent->playerModel]);
		mdxaBone_t m = {};
		vec3_t joint = {};
		if (!SaberSlice_OwnedFromFloats(&ent->saberSliceLocal[s * 6 + 4], &bits) || !seg || !LimbBody_BonePos(ent, seg->bone, joint, &m)
			|| !SaberSlice_PlaneFromBone(m.matrix, &ent->saberSliceLocal[s * 6], o->plane[o->count])
			|| !R_SliceModesOwned(o->gla, slot, bits, SABERSLICE_OWNED_BITS, o->mode[o->count]))
		{
			return qfalse;
		}
		o->sign[o->count] = ent->saberSliceInvert & 1 << s ? 1.0f : -1.0f;
		o->count++;
	}
	return o->count > 0 ? qtrue : qfalse;
}

// is the joint of 'bone' the part's - is the flesh round it drawn with the part?
static qboolean LimbBody_OwnedJoint(gentity_t* ent, const limbOwned_t* o, const char* bone)
{
	const int i = R_SliceFindBone(o->gla, bone);
	vec3_t p = {};
	if (i < 0 || !LimbBody_BonePos(ent, bone, p))
	{
		return qfalse;
	}
	for (int k = 0; k < o->count; k++)
	{
		const int mode = o->mode[k][i];
		if (mode == SLICE_PLANE)
		{
			// the plane itself cuts this bone's flesh: by the side its joint is on
			if ((DotProduct(o->plane[k], p) - o->plane[k][3]) * o->sign[k] < -1.0f)
			{
				return qfalse;
			}
		}
		else if ((mode == SLICE_GONE) != (o->sign[k] > 0.0f))
		{
			return qfalse; // the cut-away side has it and the part is the other side - or the other way round
		}
	}
	return qtrue;
}

// the joints of chain 'c' that are the part's, as bits (bit i: joint i)
static int LimbBody_OwnedMask(gentity_t* ent, const limbOwned_t* o, const int c)
{
	int mask = 0;
	for (int i = 0; i < s_limbChains[c].count; i++)
	{
		if (LimbBody_OwnedJoint(ent, o, s_limbChains[c].marks[i].bone))
		{
			mask |= 1 << i;
		}
	}
	return mask;
}

// A cut through the trunk: what of limb 'c' (0 / 1 an arm, 2 / 3 a leg) goes with the piece? As it is DRAWN
// (tr_saberslice.h R_SliceBuildModes): the plane cuts the spine, the cut bone and the bones that hang on the cut bone;
// a bone that hangs on one of those goes with the side its JOINT is on, and everything after it follows. The upper
// arm hangs on the chest, the thigh on the pelvis:
//   a cut of a lumbar slot: the whole arm goes with its shoulder's side, a leg with its hip's side;
//   a cut of the chest bone itself (slot THORACIC - a cut at the neck's foot): the plane cuts the upper arm; the
//   piece with the head gets the shoulder's cap. By the renderer's rule forearm and hand would go with the ELBOW's
//   side - in the pictures the head's piece never had them (ds_nah_s2_50: its body said "elbow above the plane",
//   drawn was a cap). So the head's piece gets no forearm and no hand here: a head with points for an arm it does
//   not have lies on them and rolls about them, an arm without points only goes through the floor.
// Returns bits: 1 the limb's first joint goes with the piece, 2 what comes after does. Against every plane that
// counts ('slots': each plane's cut slot; 'signs': +1 the piece's own cut, -1 an earlier cut of the body it is of).
// DH 2026-12-02: joint by joint, a trunk whose arms hung down past the cut had no points below its shoulders (stiff
// arms), and a hand raised over a cut through the upper chest was a point of the piece with the head.
static int LimbBody_ChainSide(gentity_t* ent, const int c, float (*planes)[4], const float* signs, const int* slots, const int plane_count)
{
	vec3_t first = {};
	if (!LimbBody_BonePos(ent, s_limbChains[c].marks[0].bone, first))
	{
		return 0;
	}
	int with = 3;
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

// the points of a part, in its own space. qfalse: not a part this knows (it keeps the point physics).
static qboolean LimbBody_Build(gentity_t* ent, limbBuild_t* build)
{
	build->count = 0;
	memset(build->chain_with, -1, sizeof(build->chain_with));
	build->mask_known = qfalse;
	memset(build->chain_mask, -1, sizeof(build->chain_mask));
	if (!ent->ghoul2.size() || ent->playerModel < 0)
	{
		return qfalse;
	}
	const float scale = ent->s.modelScale[2] > 0.0f ? ent->s.modelScale[2] : 1.0f;
	if (ent->count == -1)
	{
		// a saber slice piece: the side of its own cut that flies, less what earlier cuts had taken off the body
		float planes[MAX_SABER_SLICES][4] = {};
		float signs[MAX_SABER_SLICES] = {};
		int plane_slot[MAX_SABER_SLICES] = {};
		int plane_count = 0, own = -1, own_slot = -1;
		int chain_end[LIMB_CHAIN_COUNT] = {};
		for (int c = 0; c < LIMB_CHAIN_COUNT; c++)
		{
			chain_end[c] = s_limbChains[c].count;
		}
		const saberSliceSeg_t* own_seg = nullptr;
		for (int s = 0; s < ent->saberSliceCount && s < MAX_SABER_SLICES; s++)
		{
			const saberSliceSeg_t* seg = SaberSlice_FindSeg(ent->saberSliceBone[s], G_SaberSliceHasBone, &ent->ghoul2[ent->playerModel]);
			mdxaBone_t m = {};
			vec3_t joint = {};
			if (!seg || !LimbBody_BonePos(ent, seg->bone, joint, &m) || !SaberSlice_PlaneFromBone(m.matrix, &ent->saberSliceLocal[s * 6], planes[plane_count]))
			{
				continue;
			}
			const qboolean is_own = ent->saberSliceInvert & 1 << s ? qtrue : qfalse;
			if (!is_own && !SaberSlice_IsTorso(ent->saberSliceBone[s]))
			{
				// an earlier cut through a limb: that limb ends at the cut bone's joint
				int index = 0;
				const int c = LimbBody_FindMark(seg->bone, &index);
				if (c >= 0)
				{
					chain_end[c] = index + 1;
				}
				continue;
			}
			signs[plane_count] = is_own ? 1.0f : -1.0f;
			plane_slot[plane_count] = ent->saberSliceBone[s];
			if (is_own)
			{
				own = plane_count;
				own_slot = ent->saberSliceBone[s];
				own_seg = seg;
			}
			plane_count++;
		}
		if (own < 0 || !own_seg)
		{
			return qfalse;
		}
		// where the cut crosses its bone: the part's cut end
		vec3_t joint = {}, child = {}, along = {}, cut = {};
		if (!LimbBody_BonePos(ent, own_seg->bone, joint) || !LimbBody_BonePos(ent, own_seg->child, child))
		{
			return qfalse;
		}
		VectorSubtract(child, joint, along);
		const float across = DotProduct(planes[own], along);
		float t = fabsf(across) > 0.001f ? (planes[own][3] - DotProduct(planes[own], joint)) / across : 0.5f;
		t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
		VectorMA(joint, t, along, cut);
		LimbBody_Add(build, cut, own_seg->radius * scale * 0.8f, 1.0f);
		// DH 2026-12-02: a part whose cuts have their owners (decided by the game at the cut) is built by them: the joints
		// whose flesh is drawn with it are its points. (Found when it is first built and kept after - a joint the plane
		// itself cuts goes by its side, and the pose still blends for a moment after the cut.)
		static limbOwned_t owned; // (not small; one build at a time)
		const limbBody_t* had_body = LimbBody_Of(ent);
		const qboolean by_owners = LimbBody_Owned(ent, &owned);
		build->mask_known = by_owners;
		if (SaberSlice_IsTorso(own_slot))
		{
			// through the trunk: the spine's and the neck's joints on the far side, and of every arm and leg what goes
			// with that side as it is drawn (LimbBody_ChainSide). The trunk with the shoulders and the neck's foot is the
			// root; arms and head hang on it.
			const limbBody_t* had = LimbBody_Of(ent);
			for (int c = 0; c < LIMB_CHAIN_COUNT; c++)
			{
				build->root_joints = c == 5 ? 99 : 1;
				build->chain_before = -1;
				if (by_owners)
				{
					const int mask = had_body && had_body->maskKnown && had_body->chainMask[c] != -1 ? had_body->chainMask[c] : LimbBody_OwnedMask(ent, &owned, c);
					build->chain_mask[c] = mask;
					LimbBody_AddChain(ent, build, c, 0, 99, nullptr, nullptr, 0, scale, mask);
					continue;
				}
				if (c < 4)
				{
					// (found once, when the piece is first built - as the renderer decides when the cut is first drawn: the
					// pose still blends for a moment after the cut, and a joint near the plane would change sides)
					const int with = had && had->chainKnown ? had->chainWith[c] : LimbBody_ChainSide(ent, c, planes, signs, plane_slot, plane_count);
					build->chain_with[c] = static_cast<signed char>(with);
					if (with == 3)
					{
						LimbBody_AddChain(ent, build, c, 0, chain_end[c], nullptr, nullptr, 0, scale);
					}
					else if (with == 1)
					{
						LimbBody_AddChain(ent, build, c, 0, chain_end[c] < 1 ? chain_end[c] : 1, nullptr, nullptr, 0, scale); // the shoulder's cap
					}
					else if (with == 2)
					{
						LimbBody_AddChain(ent, build, c, 1, chain_end[c], nullptr, nullptr, 0, scale); // forearm and hand alone
					}
					continue;
				}
				LimbBody_AddChain(ent, build, c, 0, chain_end[c], planes, signs, plane_count, scale);
			}
			// ... and the trunk itself gives at the spine: the chest is the root, the rest below it hangs (a cut at the
			// neck's foot has no chest: one piece, as before)
			if (own_slot == SABERSLICE_BONE_LOWER_LUMBAR || own_slot == SABERSLICE_BONE_UPPER_LUMBAR)
			{
				LimbBody_SpineDown(ent, build, own_slot == SABERSLICE_BONE_LOWER_LUMBAR ? qtrue : qfalse, scale);
			}
		}
		else
		{
			// through a limb or the neck: what hangs on it below the cut
			int index = 0;
			const int c = LimbBody_FindMark(own_seg->bone, &index);
			if (c >= 0)
			{
				// the cut bone's rest - from the cut to its first joint - is the root; what comes after hangs on it. A head
				// is one piece.
				build->root_joints = c == 4 ? 99 : 1;
				build->chain_before = 0;
				if (by_owners)
				{
					// (also: what an earlier cut further down this limb took is not the part's)
					const int mask = had_body && had_body->maskKnown && had_body->chainMask[c] != -1 ? had_body->chainMask[c] : LimbBody_OwnedMask(ent, &owned, c);
					build->chain_mask[c] = mask;
					LimbBody_AddChain(ent, build, c, index + 1, 99, nullptr, nullptr, 0, scale, mask);
				}
				else
				{
					LimbBody_AddChain(ent, build, c, index + 1, 99, planes, signs, plane_count, scale);
				}
			}
			if (build->count < 2)
			{
				// a skeleton this does not know: the far end of the cut bone
				LimbBody_Add(build, child, own_seg->radius * scale * 0.8f, 1.0f);
			}
		}
	}
	else
	{
		// a classic limb: by the surface it is made of
		const char* name = ent->target2;
		if (!name || ent->owner && ent->owner->client && ent->owner->client->NPC_class == CLASS_PROTOCOL)
		{
			return qfalse; // (the protocol droid's halves play their own animation)
		}
		// frozen in the pose it has: it went on with the body's animation. (By the bones' names - a limb does not get the
		// body's "Motion" bone index, and with that one left running its hand moved up to 13 units in 100 ms.)
		for (const char* anim_bone : { "model_root", "lower_lumbar", "Motion" })
		{
			const int bone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], anim_bone, qfalse);
			if (bone >= 0)
			{
				gi.G2API_PauseBoneAnimIndex(&ent->ghoul2[ent->playerModel], bone, cg.time ? cg.time : level.time);
			}
		}
		build->chain_before = -1;
		build->root_joints = 2; // an arm or a leg: its upper bone is the root, the lower one and the hand / foot hang
		if (Q_stricmpn(name, "r_hand", 6) == 0 || Q_stricmpn(name, "l_hand", 6) == 0 || Q_stricmpn(name, "head", 4) == 0)
		{
			build->root_joints = 99;
		}
		if (Q_stricmpn(name, "r_leg", 5) == 0)
		{
			LimbBody_AddChain(ent, build, 2, 0, 99, nullptr, nullptr, 0, scale);
		}
		else if (Q_stricmpn(name, "l_leg", 5) == 0)
		{
			LimbBody_AddChain(ent, build, 3, 0, 99, nullptr, nullptr, 0, scale);
		}
		else if (Q_stricmpn(name, "r_arm", 5) == 0)
		{
			LimbBody_AddChain(ent, build, 0, 0, 99, nullptr, nullptr, 0, scale);
		}
		else if (Q_stricmpn(name, "l_arm", 5) == 0)
		{
			LimbBody_AddChain(ent, build, 1, 0, 99, nullptr, nullptr, 0, scale);
		}
		else if (Q_stricmpn(name, "r_hand", 6) == 0)
		{
			LimbBody_AddChain(ent, build, 0, 2, 99, nullptr, nullptr, 0, scale);
		}
		else if (Q_stricmpn(name, "l_hand", 6) == 0)
		{
			LimbBody_AddChain(ent, build, 1, 2, 99, nullptr, nullptr, 0, scale);
		}
		else if (Q_stricmpn(name, "head", 4) == 0)
		{
			LimbBody_AddChain(ent, build, 4, 0, 99, nullptr, nullptr, 0, scale);
		}
		else if (Q_stricmpn(name, "torso", 5) == 0)
		{
			vec3_t chest = {};
			if (LimbBody_BonePos(ent, "thoracic", chest))
			{
				LimbBody_Add(build, chest, 6.4f * scale, 3.0f);
			}
			build->root_joints = 1;
			LimbBody_AddChain(ent, build, 0, 0, 99, nullptr, nullptr, 0, scale);
			LimbBody_AddChain(ent, build, 1, 0, 99, nullptr, nullptr, 0, scale);
			LimbBody_AddChain(ent, build, 4, 0, 99, nullptr, nullptr, 0, scale);
		}
	}
	return build->count >= 2 ? qtrue : qfalse;
}

// ---------------------------------------------------------------- the step
// the points back into the part's shape: the turn that fits their places best (taken out step by step from the turn
// it had), about their centre. In the grip ('pin_at': where the held point 'pin' is): about the held point - it stays
// where it is led, and the part turns about it as its other points go (a pendulum).
static void LimbBody_Match(limbBody_t* b, const float* pin_at = nullptr, const int pin = -1)
{
	vec3_t centre = {}, rest_centre = {};
	if (pin_at)
	{
		VectorCopy(pin_at, centre);
		VectorCopy(b->rest[pin], rest_centre);
	}
	else
	{
		float total = 0.0f;
		for (int i = 0; i < b->count; i++)
		{
			if (b->parent[i] < 0)
			{
				VectorMA(centre, b->mass[i], b->pos[i], centre);
				total += b->mass[i];
			}
		}
		VectorScale(centre, 1.0f / total, centre);
	}
	float a[3][3] = {};
	for (int i = 0; i < b->count; i++)
	{
		if (b->parent[i] >= 0)
		{
			continue; // it hangs (LimbBody_Sticks)
		}
		vec3_t d = {}, at_rest = {};
		VectorSubtract(b->pos[i], centre, d);
		VectorSubtract(b->rest[i], rest_centre, at_rest);
		for (int r = 0; r < 3; r++)
		{
			for (int c = 0; c < 3; c++)
			{
				a[r][c] += b->mass[i] * d[r] * at_rest[c];
			}
		}
	}
	float m[3][3] = {};
	for (int iter = 0; iter < 4; iter++)
	{
		LimbBody_QuatMatrix(b->quat, m);
		vec3_t omega = {};
		float dots = 0.0f;
		for (int c = 0; c < 3; c++)
		{
			const vec3_t rc = { m[0][c], m[1][c], m[2][c] };
			const vec3_t ac = { a[0][c], a[1][c], a[2][c] };
			vec3_t cross = {};
			CrossProduct(rc, ac, cross);
			VectorAdd(omega, cross, omega);
			dots += DotProduct(rc, ac);
		}
		VectorScale(omega, 1.0f / (fabsf(dots) + 1.0e-9f), omega);
		const float angle = VectorNormalize(omega);
		if (angle < 1.0e-6f)
		{
			break;
		}
		const float half = angle * 0.5f, s = sinf(half);
		const float dq[4] = { cosf(half), omega[0] * s, omega[1] * s, omega[2] * s };
		const float* q = b->quat;
		const float nq[4] = {
			dq[0] * q[0] - dq[1] * q[1] - dq[2] * q[2] - dq[3] * q[3],
			dq[0] * q[1] + dq[1] * q[0] + dq[2] * q[3] - dq[3] * q[2],
			dq[0] * q[2] - dq[1] * q[3] + dq[2] * q[0] + dq[3] * q[1],
			dq[0] * q[3] + dq[1] * q[2] - dq[2] * q[1] + dq[3] * q[0] };
		const float len = sqrtf(nq[0] * nq[0] + nq[1] * nq[1] + nq[2] * nq[2] + nq[3] * nq[3]);
		for (int k = 0; k < 4; k++)
		{
			b->quat[k] = nq[k] / len;
		}
	}
	LimbBody_QuatMatrix(b->quat, m);
	for (int i = 0; i < b->count; i++)
	{
		if (b->parent[i] < 0)
		{
			vec3_t turned = {}, at_rest = {};
			VectorSubtract(b->rest[i], rest_centre, at_rest);
			LimbBody_Turn(m, at_rest, turned);
			VectorAdd(centre, turned, b->pos[i]);
		}
	}
}

// A joint of the trunk gives only so far: point 'i' at its stick's length from its parent, and no further off the
// line from the point before through the parent than the fold span allows. qtrue: it is further off - 'to' is where
// it belongs, turned back about the parent. (Pushed straight away from the point before, as an elbow is, its stick only
// got longer and the trunk stood folded.)
static qboolean LimbBody_SpineLimit(const limbBody_t* b, const int i, vec3_t to)
{
	const int p = b->parent[i], g = b->grand[i];
	if (p < 0 || g < 0)
	{
		return qfalse;
	}
	vec3_t along = {}, d = {}, across = {}, dir = {};
	VectorSubtract(b->pos[p], b->pos[g], along);
	VectorSubtract(b->pos[i], b->pos[p], d);
	const float stick = b->length[i], before = Distance(b->rest[p], b->rest[g]);
	if (VectorNormalize(along) < 0.01f || VectorNormalize(d) < 0.01f || stick < 0.01f || before < 0.01f)
	{
		return qfalse;
	}
	// (the angle at the parent between the two sticks when the point is at the fold span: cosine rule)
	float cos_in = (before * before + stick * stick - b->fold[i] * b->fold[i]) / (2.0f * before * stick);
	cos_in = cos_in < -1.0f ? -1.0f : cos_in > 1.0f ? 1.0f : cos_in;
	const float most = M_PI - acosf(cos_in); // off the straight line, radians
	const float cos_now = DotProduct(d, along);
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

// the points that hang: each at its stick's length from its parent - both give way, the lighter one more (the root
// counts whole) - and no nearer to the point before the parent than a joint can fold
static void LimbBody_Sticks(limbBody_t* b)
{
	for (int i = 0; i < b->count; i++)
	{
		const int p = b->parent[i];
		if (p < 0)
		{
			continue;
		}
		vec3_t d = {};
		VectorSubtract(b->pos[i], b->pos[p], d);
		const float len = VectorLength(d);
		if (len < 0.01f)
		{
			b->pos[i][2] -= b->length[i];
			continue;
		}
		const float parent_mass = b->parent[p] < 0 ? b->rootMass : b->mass[p];
		const float mine = parent_mass / (parent_mass + b->mass[i]);
		const float off = (len - b->length[i]) / len;
		VectorMA(b->pos[i], -off * mine, d, b->pos[i]);
		VectorMA(b->pos[p], off * (1.0f - mine), d, b->pos[p]);
		const int g = b->grand[i];
		if (g >= 0 && b->down[i])
		{
			vec3_t to = {};
			if (LimbBody_SpineLimit(b, i, to))
			{
				VectorCopy(to, b->pos[i]);
			}
		}
		else if (g >= 0)
		{
			vec3_t e = {};
			VectorSubtract(b->pos[i], b->pos[g], e);
			const float span = VectorLength(e);
			if (span < b->fold[i] && span > 0.01f)
			{
				VectorMA(b->pos[i], (b->fold[i] - span) / span, e, b->pos[i]);
			}
		}
	}
}

// A point that sits in the world - a door has closed on it, a lift has come up under it, the part was made there: to the
// nearest free spot, upwards first (a lift), then sideways (a door is thin).
static qboolean LimbBody_Unstick(const gentity_t* ent, vec3_t point, const float radius)
{
	const vec3_t mins = { -radius, -radius, -radius }, maxs = { radius, radius, radius };
	const int pass = ent->owner ? ent->owner->s.number : ENTITYNUM_NONE;
	static const float way[9][3] = { { 0, 0, 1 }, { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 },
		{ 0.7f, 0.7f, 0 }, { 0.7f, -0.7f, 0 }, { -0.7f, 0.7f, 0 }, { -0.7f, -0.7f, 0 } };
	for (int far_out = 0; far_out <= 20; far_out += 4)
	{
		for (int w = 0; w < (far_out ? 9 : 1); w++)
		{
			trace_t tr;
			vec3_t at = {};
			VectorMA(point, static_cast<float>(far_out), way[w], at);
			gi.trace(&tr, at, mins, maxs, at, pass, ent->clipmask, static_cast<EG2_Collision>(0), 0);
			if (!tr.startsolid && !tr.allsolid)
			{
				VectorCopy(at, point);
				return qtrue;
			}
		}
	}
	return qfalse;
}

// one step of 'h' seconds. Returns the hardest hit of a point into the world (units/s), 'hit_at' / 'hit_normal' = where.
static float LimbBody_Substep(const gentity_t* ent, limbBody_t* b, const float h, vec3_t hit_at, vec3_t hit_normal)
{
	vec3_t prev[LIMB_BODY_POINTS] = {}, want[LIMB_BODY_POINTS] = {}, aim[LIMB_BODY_POINTS] = {}, normal[LIMB_BODY_POINTS] = {};
	qboolean hit[LIMB_BODY_POINTS] = {};
	const float gravity = g_gravity->value;
	const int pass = ent->owner ? ent->owner->s.number : ENTITYNUM_NONE;
	float hardest = 0.0f;
	// in the grip: the held point goes towards where the grip wants it, stopped by the world; the part turns about it
	int pin = b->held && b->heldPoint >= 0 && b->heldPoint < b->count ? b->heldPoint : -1;
	for (int up = 0; pin >= 0 && b->parent[pin] >= 0 && up < LIMB_BODY_POINTS; up++)
	{
		pin = b->parent[pin]; // (its joints were let go while it was held, and the held point hangs now: the root it hangs on)
	}
	vec3_t pin_at = {}, pin_step = {};
	if (pin >= 0)
	{
		const float r = b->radius[pin];
		const vec3_t mins = { -r, -r, -r }, maxs = { r, r, r };
		vec3_t v = {}, to = {};
		trace_t tr;
		VectorSubtract(b->heldTo, b->pos[pin], v);
		VectorScale(v, LIMB_HOLD_RATE, v);
		const float speed = VectorLength(v);
		if (speed > LIMB_HOLD_SPEED)
		{
			VectorScale(v, LIMB_HOLD_SPEED / speed, v);
		}
		VectorMA(b->pos[pin], h, v, to);
		gi.trace(&tr, b->pos[pin], mins, maxs, to, pass, ent->clipmask, static_cast<EG2_Collision>(0), 0);
		if (tr.startsolid || tr.allsolid)
		{
			// (it lies with this point in the floor: from where it is free, as the grip always lifted a part)
			VectorCopy(b->pos[pin], pin_at);
			if (LimbBody_Unstick(ent, pin_at, r))
			{
				gi.trace(&tr, pin_at, mins, maxs, to, pass, ent->clipmask, static_cast<EG2_Collision>(0), 0);
				if (!tr.startsolid && !tr.allsolid)
				{
					VectorCopy(tr.endpos, pin_at);
				}
			}
		}
		else
		{
			VectorCopy(tr.endpos, pin_at);
		}
		VectorSubtract(pin_at, b->pos[pin], pin_step);
	}
	for (int i = 0; i < b->count; i++)
	{
		VectorCopy(b->pos[i], prev[i]);
		VectorSubtract(b->pos[i], b->old[i], want[i]);
		if (pin >= 0)
		{
			// the swing dies down: what a point goes AGAINST the held one loses a part of itself (carried along, it loses nothing)
			vec3_t against = {};
			VectorSubtract(want[i], pin_step, against);
			VectorMA(pin_step, 1.0f - LIMB_HOLD_DRAG * h, against, want[i]);
		}
		if (b->wet)
		{
			VectorScale(want[i], 1.0f - LIMB_WATER_DRAG * h, want[i]);
			want[i][2] -= gravity * (1.0f - LIMB_WATER_LIFT) * h * h;
		}
		else
		{
			want[i][2] -= gravity * h * h;
		}
		VectorAdd(prev[i], want[i], b->pos[i]);
	}
	for (int round = 0; round < 2; round++)
	{
		LimbBody_Match(b, pin >= 0 ? pin_at : nullptr, pin);
		if (b->limp)
		{
			LimbBody_Sticks(b);
		}
		if (pin >= 0)
		{
			VectorCopy(pin_at, b->pos[pin]); // (a stick that hangs on the held point has pulled at it)
		}
		for (int i = 0; i < b->count; i++)
		{
			const float r = b->radius[i];
			const vec3_t mins = { -r, -r, -r }, maxs = { r, r, r };
			trace_t tr;
			VectorSubtract(b->pos[i], prev[i], aim[i]); // the way the part's shape wants this point to go
			gi.trace(&tr, prev[i], mins, maxs, b->pos[i], pass, ent->clipmask, static_cast<EG2_Collision>(0), 0);
			// (in it: only if its top is near - a lift come up under it, not a door that closes on it)
			if (tr.entityNum < ENTITYNUM_WORLD && (tr.startsolid ? g_entities[tr.entityNum].absmax[2] < prev[i][2] + 24.0f
				: tr.fraction < 1.0f && tr.plane.normal[2] > 0.5f))
			{
				b->under = tr.entityNum;
			}
			if (tr.startsolid || tr.allsolid)
			{
				// it sat in the world already: out of it, and from there
				vec3_t out = {};
				VectorCopy(prev[i], out);
				if (LimbBody_Unstick(ent, out, r))
				{
					VectorCopy(out, b->pos[i]);
					VectorSet(normal[i], 0.0f, 0.0f, 1.0f);
					hit[i] = qtrue;
				}
				else
				{
					// no way out: it holds the part there
					VectorCopy(prev[i], b->pos[i]);
					VectorSet(normal[i], 0.0f, 0.0f, 1.0f);
					hit[i] = qtrue;
				}
				continue;
			}
			if (tr.fraction < 1.0f)
			{
				// stopped by the world: the rest of its way goes along the surface
				vec3_t rest_way = {}, slide_to = {};
				trace_t slide;
				VectorSubtract(b->pos[i], tr.endpos, rest_way);
				VectorMA(rest_way, -DotProduct(rest_way, tr.plane.normal), tr.plane.normal, rest_way);
				VectorAdd(tr.endpos, rest_way, slide_to);
				gi.trace(&slide, tr.endpos, mins, maxs, slide_to, pass, ent->clipmask, static_cast<EG2_Collision>(0), 0);
				VectorCopy(slide.startsolid || slide.allsolid ? tr.endpos : slide.endpos, b->pos[i]);
				VectorCopy(tr.plane.normal, normal[i]);
				hit[i] = qtrue;
			}
		}
	}
	if (b->limp)
	{
		// the sticks at their length to the end: the rounds above leave them stretched when a part is thrown hard, and the
		// skeleton's joint (which is at the bone's length) was up to 14 units from its point. Each hanging point onto its
		// stick, as far as the world lets it.
		for (int i = 0; i < b->count; i++)
		{
			const int p = b->parent[i];
			if (p < 0)
			{
				continue;
			}
			vec3_t d = {}, to = {};
			VectorSubtract(b->pos[i], b->pos[p], d);
			const float len = VectorNormalize(d);
			if (len < 0.01f || fabsf(len - b->length[i]) < 0.05f)
			{
				continue;
			}
			const float r = b->radius[i];
			const vec3_t mins = { -r, -r, -r }, maxs = { r, r, r };
			trace_t tr;
			VectorMA(b->pos[p], b->length[i], d, to);
			gi.trace(&tr, b->pos[i], mins, maxs, to, pass, ent->clipmask, static_cast<EG2_Collision>(0), 0);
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
	if (b->limp && b->spineA >= 0)
	{
		// the trunk's joints once more: no further bent than a spine gives (a hard swing goes through the rounds above)
		for (int k = 0; k < 2; k++)
		{
			const int i = k == 0 ? b->spineA : b->spineB;
			const int g = i >= 0 ? b->grand[i] : -1;
			if (g < 0)
			{
				continue;
			}
			vec3_t to = {};
			if (!LimbBody_SpineLimit(b, i, to))
			{
				continue;
			}
			const float r = b->radius[i];
			const vec3_t mins = { -r, -r, -r }, maxs = { r, r, r };
			trace_t tr;
			gi.trace(&tr, b->pos[i], mins, maxs, to, pass, ent->clipmask, static_cast<EG2_Collision>(0), 0);
			if (!tr.startsolid && !tr.allsolid)
			{
				VectorCopy(tr.endpos, b->pos[i]);
			}
		}
	}
	// what each point takes into the next step. The points that touch carry the whole part: each presses as much
	// harder as they are few (a part that slid on one end was hardly braked).
	float all_mass = 0.0f, held_mass = 0.0f;
	for (int i = 0; i < b->count; i++)
	{
		all_mass += b->mass[i];
		held_mass += hit[i] ? b->mass[i] : 0.0f;
	}
	const float share = held_mass > 0.0f ? (all_mass / held_mass > 6.0f ? 6.0f : all_mass / held_mass) : 1.0f;
	b->touching = qfalse;
	for (int i = 0; i < b->count; i++)
	{
		if (!hit[i])
		{
			VectorCopy(prev[i], b->old[i]);
			continue;
		}
		b->touching = qtrue;
		// how hard it presses on the surface: what it wanted to go into it by itself (its speed and its weight) - the
		// part's shape has long taken that out of where it really went
		const float into = -DotProduct(want[i], normal[i]);
		vec3_t along = {}, next = {};
		VectorMA(aim[i], -DotProduct(aim[i], normal[i]), normal[i], along); // its way along the surface
		const float along_len = VectorLength(along);
		if (into > 0.0f && along_len > 0.0f)
		{
			// friction: as much of its way along the surface as it presses on it
			const float left = along_len - LIMB_FRICTION * (1.0f + LIMB_RESTITUTION) * into * share;
			VectorScale(along, left > 0.0f ? left / along_len : 0.0f, along);
		}
		// it comes back off the surface if it came in fast (its own weight alone is not a bounce)
		const float bounce = into > 4.0f * gravity * h * h ? into * LIMB_RESTITUTION : 0.0f;
		VectorMA(along, bounce, normal[i], next);
		VectorSubtract(b->pos[i], next, b->old[i]);
		if (into / h > hardest)
		{
			hardest = into / h;
			VectorCopy(b->pos[i], hit_at);
			VectorCopy(normal[i], hit_normal);
		}
	}
	return hardest;
}

static void LimbBody_Transpose(const float m[3][3], float out[3][3])
{
	for (int r = 0; r < 3; r++)
	{
		for (int c = 0; c < 3; c++)
		{
			out[r][c] = m[c][r];
		}
	}
}

// The trunk below the chest (LimbBody_SpineDown). Its bones are ABOVE the chest in the skeleton: the model hangs on its
// cut end, and a bend of the spine turns the chest against that. From the points' places in the chest's own frame
// ('conf'): 'low' - how the cut end's part of the model stands against the chest (the ENTITY's turn is the chest's
// times this); and in the MODEL's space, where the cut end's part is as it was: 'mid' - the turn of the part between
// the two joints, 'chest' - the chest's turn, 'joint' - where the chest's joint is now (against the root's centre,
// like 'rest'). Sticks have no twist: each part is turned the shortest way. qfalse: this body has no such points.
struct limbSpine_t
{
	float low[3][3], mid[3][3], chest[3][3];
	vec3_t joint;
};
static qboolean LimbBody_Spine(const limbBody_t* b, const vec3_t* conf, limbSpine_t* sp)
{
	memset(sp, 0, sizeof(*sp));
	for (int k = 0; k < 3; k++)
	{
		sp->low[k][k] = sp->mid[k][k] = sp->chest[k][k] = 1.0f;
	}
	if (!b->limp || b->spineT < 0 || b->spineA < 0)
	{
		return qfalse;
	}
	const int t = b->spineT, a = b->spineA, c = b->spineB;
	float q1[3][3] = {};
	vec3_t was = {}, is = {};
	VectorSubtract(b->rest[a], b->rest[t], was);
	VectorSubtract(conf[a], conf[t], is);
	LimbBody_Between(was, is, q1);
	if (c >= 0)
	{
		float q2[3][3] = {};
		vec3_t frozen = {}, arm = {}, turned = {};
		VectorSubtract(b->rest[c], b->rest[a], frozen);
		LimbBody_Turn(q1, frozen, was);
		VectorSubtract(conf[c], conf[a], is);
		LimbBody_Between(was, is, q2);
		LimbBody_Mul3(q2, q1, sp->low);
		LimbBody_Transpose(sp->low, sp->chest);
		LimbBody_Mul3(sp->chest, q1, sp->mid);
		// (the lower joint is the cut end's part's own end: it stays; the chest's joint goes round it with the part between)
		VectorSubtract(b->rest[t], b->rest[a], arm);
		LimbBody_Turn(sp->mid, arm, turned);
		VectorAdd(b->rest[a], turned, sp->joint);
	}
	else
	{
		memcpy(sp->low, q1, sizeof(q1));
		LimbBody_Transpose(sp->low, sp->chest);
		VectorCopy(b->rest[t], sp->joint); // (the chest's joint is the cut bone's own end: it stays)
	}
	return qtrue;
}

// The chest's turn ('mc') and the root's centre in the world, from where the ENTITY is: its origin and angles are the
// MODEL's, and with the spine bent that is not the chest's frame.
static void LimbBody_FromEntity(const limbBody_t* b, const vec3_t origin, const vec3_t angles, float mc[3][3], vec3_t centre)
{
	float me[3][3] = {};
	vec3_t turned = {};
	limbSpine_t sp;
	LimbBody_AnglesMatrix(angles, me);
	if (LimbBody_Spine(b, b->conf, &sp))
	{
		float back[3][3] = {};
		vec3_t model_joint = {}, joint_world = {}, arm = {};
		LimbBody_Transpose(sp.low, back);
		LimbBody_Mul3(me, back, mc);
		VectorAdd(sp.joint, b->centre, model_joint);
		LimbBody_Turn(me, model_joint, turned);
		VectorAdd(origin, turned, joint_world);
		LimbBody_Turn(mc, b->rest[b->spineT], arm);
		VectorSubtract(joint_world, arm, centre);
	}
	else
	{
		memcpy(mc, me, sizeof(me));
		LimbBody_Turn(me, b->centre, turned);
		VectorAdd(origin, turned, centre);
	}
}

// the entity's origin and angles out of the points, and the trajectories it is drawn by: from the state of the last
// think to this one
static void LimbBody_Out(gentity_t* ent, limbBody_t* b, const int ms)
{
	float m[3][3] = {};
	vec3_t centre = {}, turned = {}, origin = {}, angles = {};
	float total = 0.0f;
	for (int i = 0; i < b->count; i++)
	{
		if (b->parent[i] < 0)
		{
			VectorMA(centre, b->mass[i], b->pos[i], centre);
			total += b->mass[i];
		}
	}
	VectorScale(centre, 1.0f / total, centre);
	LimbBody_QuatMatrix(b->quat, m);
	memcpy(b->confOld, b->conf, sizeof(b->confOld)); // (the joints are drawn from there to here: G_LimbBodyDrawPose)
	b->poseTime = level.time;
	b->poseMs = ms;
	b->poseDone = qfalse;
	for (int i = 0; i < b->count; i++)
	{
		vec3_t off = {};
		VectorSubtract(b->pos[i], centre, off);
		LimbBody_TurnBack(m, off, b->conf[i]);
	}
	// The entity is the MODEL. A trunk whose spine is bent: the model hangs on its cut end - the chest's turn times how
	// that end's part stands against the chest - and its origin lies where the chest's joint is in the model now.
	limbSpine_t sp;
	if (LimbBody_Spine(b, b->conf, &sp))
	{
		float me[3][3] = {};
		vec3_t model_joint = {}, arm = {}, joint_world = {};
		LimbBody_Mul3(m, sp.low, me);
		LimbBody_Turn(m, b->rest[b->spineT], arm);
		VectorAdd(centre, arm, joint_world);
		VectorAdd(sp.joint, b->centre, model_joint);
		LimbBody_Turn(me, model_joint, turned);
		VectorSubtract(joint_world, turned, origin);
		LimbBody_MatrixAngles(me, angles);
	}
	else
	{
		LimbBody_Turn(m, b->centre, turned);
		VectorSubtract(centre, turned, origin);
		LimbBody_MatrixAngles(m, angles);
	}

	const float per_second = ms > 0 ? 1000.0f / static_cast<float>(ms) : 0.0f;
	VectorCopy(b->drawOrg, ent->s.pos.trBase);
	VectorSubtract(origin, b->drawOrg, ent->s.pos.trDelta);
	VectorScale(ent->s.pos.trDelta, per_second, ent->s.pos.trDelta);
	ent->s.pos.trTime = level.time - ms;
	ent->s.pos.trDuration = ms;
	ent->s.pos.trType = TR_LINEAR_STOP;
	VectorCopy(b->drawAng, ent->s.apos.trBase);
	for (int i = 0; i < 3; i++)
	{
		ent->s.apos.trDelta[i] = AngleNormalize180(angles[i] - b->drawAng[i]) * per_second;
	}
	ent->s.apos.trTime = level.time - ms;
	ent->s.apos.trDuration = ms;
	ent->s.apos.trType = TR_LINEAR_STOP;
	VectorCopy(origin, b->drawOrg);
	VectorCopy(angles, b->drawAng);
	VectorCopy(origin, ent->currentOrigin);
	VectorCopy(angles, ent->currentAngles);
	b->heldPos = ent->s.pos;
	b->heldDrawn = qtrue;
	gi.linkentity(ent);
}

// A limp part's bones follow its sticks. A bone override (BONE_ANGLES_POSTMULT) is multiplied on the right of the bone's
// final matrix, and that matrix takes BASE POSE model space to the animated model space (a bone's bolt = final x its
// BasePoseMat). To turn a bone by q about its joint j in model space - M: x -> q (x - j) + j - the override is
// final^-1 x M x final, with final = (the bone's frame before its own turn) x BasePoseMatInv. The frame before its own
// turn: the frozen pose's frame, turned by what the bones above it have been turned ('above'), at the joint where the
// skeleton has it now ('now'). 'conf': the points' places the bones are turned to (the body's own, or - drawn - a state
// between its last two: G_LimbBodyDrawPose). The renderer takes such an override at once: a blend time means nothing
// for an override that is multiplied on (tr_ghoul2.cpp blends BONE_ANGLES_REPLACE only).
// bone[i] (its frozen frame: frame[i]) is turned by 'q' about its joint 'at' (against the root's centre, like 'rest');
// its frame before that turn is the frozen one turned by 'above'
static void LimbBody_SetTurn(gentity_t* ent, const limbBody_t* b, const int i, const float above[3][3], const vec3_t at, const float q[3][3])
{
	if (!b->bone[i] || !b->inv[i])
	{
		return;
	}
	const float scale = b->scale > 0.0f ? b->scale : 1.0f;
	mdxaBone_t frame = {}, final_m = {}, final_inv = {}, turn = {}, part = {}, over = {};
	float rot[3][3] = {};
	vec3_t joint = {}, moved = {};
	LimbBody_Mul3(above, b->frame[i], rot);
	VectorAdd(at, b->centre, joint);
	VectorScale(joint, 1.0f / scale, joint); // model space as the skeleton file has it
	LimbBody_Turn(q, joint, moved);
	for (int r = 0; r < 3; r++)
	{
		for (int c = 0; c < 3; c++)
		{
			frame.matrix[r][c] = rot[r][c];
			turn.matrix[r][c] = q[r][c];
		}
		frame.matrix[r][3] = joint[r];
		turn.matrix[r][3] = joint[r] - moved[r];
	}
	LimbBody_Mul34(frame, *b->inv[i], &final_m);
	if (!LimbBody_Inv34(final_m, &final_inv))
	{
		return;
	}
	LimbBody_Mul34(turn, final_m, &part);
	LimbBody_Mul34(final_inv, part, &over);
	gi.G2API_SetBoneAnglesMatrix(&ent->ghoul2[ent->playerModel], b->bone[i], over, BONE_ANGLES_POSTMULT, nullptr, 0,
		cg.time ? cg.time : level.time);
}

static void LimbBody_Pose(gentity_t* ent, limbBody_t* b, const vec3_t* conf)
{
	float above[LIMB_BODY_POINTS][3][3] = {};
	vec3_t now[LIMB_BODY_POINTS] = {};
	limbSpine_t sp;
	const qboolean bent = LimbBody_Spine(b, conf, &sp);
	for (int i = 0; i < b->count; i++)
	{
		const int p = b->parent[i];
		if (p < 0 || b->down[i])
		{
			// the root: as the model has it - for a trunk the chest, turned and moved by the spine below it; and the trunk's
			// points below the chest (nothing hangs on them; their bones are turned at the end)
			if (bent && p < 0)
			{
				vec3_t arm = {}, turned = {};
				memcpy(above[i], sp.chest, sizeof(above[i]));
				VectorSubtract(b->rest[i], b->rest[b->spineT], arm);
				LimbBody_Turn(sp.chest, arm, turned);
				VectorAdd(sp.joint, turned, now[i]);
			}
			else
			{
				above[i][0][0] = above[i][1][1] = above[i][2][2] = 1.0f;
				VectorCopy(b->rest[i], now[i]);
			}
			continue;
		}
		vec3_t frozen = {}, was = {}, is = {}, turned = {};
		float q[3][3] = {};
		VectorSubtract(b->rest[i], b->rest[p], frozen);
		LimbBody_Turn(above[p], frozen, was); // the stick as the bones above have it
		VectorSubtract(conf[i], conf[p], is); // the stick as the points have it
		if (bent)
		{
			vec3_t in_model = {};
			LimbBody_Turn(sp.chest, is, in_model); // ('conf' is in the chest's frame, the bones are turned in the model's)
			VectorCopy(in_model, is);
		}
		LimbBody_Between(was, is, q);
		LimbBody_Mul3(q, above[p], above[i]);
		LimbBody_Turn(q, was, turned);
		VectorAdd(now[p], turned, now[i]);
		LimbBody_SetTurn(ent, b, i, above[p], now[p], q);
	}
	if (bent)
	{
		// the trunk's own joints, the other way round: the bone at the lower joint turns the part between the two (and
		// with it everything above), the chest's bone turns the chest against that part
		const float same[3][3] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };
		const int a = b->spineA, c = b->spineB;
		if (c >= 0)
		{
			float back[3][3] = {}, own[3][3] = {};
			LimbBody_SetTurn(ent, b, c, same, b->rest[a], sp.mid);
			LimbBody_Transpose(sp.mid, back);
			LimbBody_Mul3(sp.chest, back, own);
			LimbBody_SetTurn(ent, b, a, sp.mid, sp.joint, own);
		}
		else
		{
			LimbBody_SetTurn(ent, b, a, same, b->rest[b->spineT], sp.chest);
		}
	}
}

// Drawn (cg_ents.cpp, every frame a part is drawn): a limp part's joints at a state between the body's last two - at the
// moment its place and angles are drawn at (LimbBody_Out's trajectories run from the think before to the last one).
// DH 2026-12-02 ("wenn ich ein oberkoerper zerschneide und ihn hoch nehme. Laggt der arm und der Kopf ... als wuerde
// jeder 2. frame nur abgespielt werden statt sauber"): the bones were turned once per think - 20 times a second, in
// steps, and to the state of the think itself, 50 ms ahead of where the part was drawn. A part that falls shows little
// of that; one that is swung about in the grip shows it at every joint.
void G_LimbBodyDrawPose(gentity_t* ent, const int draw_time)
{
	limbBody_t* b = ent && ent->inuse && G_LimbBodyCvar()->integer ? LimbBody_Of(ent) : nullptr;
	if (!b || !b->limp || !b->poseTime || b->poseDone || !ent->ghoul2.size())
	{
		return;
	}
	const int ms = b->poseMs > 0 ? b->poseMs : LIMB_BODY_THINK;
	float part = static_cast<float>(draw_time - (b->poseTime - ms)) / static_cast<float>(ms);
	part = part < 0.0f ? 0.0f : part > 1.0f ? 1.0f : part;
	vec3_t conf[LIMB_BODY_POINTS] = {};
	for (int i = 0; i < b->count; i++)
	{
		for (int k = 0; k < 3; k++)
		{
			conf[i][k] = b->confOld[i][k] + part * (b->conf[i][k] - b->confOld[i][k]);
		}
	}
	LimbBody_Pose(ent, b, conf);
	b->poseDone = part >= 1.0f ? qtrue : qfalse; // (the last think's pose stands until the next think)
}

// it lies: the entity stands still where the body is
// Where the thing 'num' is now: a mover by its trajectory (its own think may come after the part's). qfalse: it is gone.
static qboolean LimbBody_RideAt(const int num, vec3_t at)
{
	if (num <= 0 || num >= ENTITYNUM_WORLD || !g_entities[num].inuse)
	{
		return qfalse;
	}
	VectorCopy(g_entities[num].currentOrigin, at);
	if (g_entities[num].bmodel)
	{
		EvaluateTrajectory(&g_entities[num].s.pos, level.time, at);
	}
	return qtrue;
}

// Does what it lies on stand where it stood?
static qboolean LimbBody_RideStill(const limbBody_t* b)
{
	vec3_t at = {};
	return LimbBody_RideAt(b->rideEnt, at) && VectorCompare(at, b->rideOrg) ? qtrue : qfalse;
}

// A part goes along with the lift it lies on (2026-12-22), as a player and a crate do. It looked under itself twice a
// second only: a lift went through it in that time, and the part lay in the shaft. A crate under it lifts it; to the
// side it is pulled away from under it.
static void LimbBody_Ride(limbBody_t* b)
{
	vec3_t at = {}, way = {};
	if (b->held || !LimbBody_RideAt(b->rideEnt, at))
	{
		b->rideEnt = ENTITYNUM_NONE;
		return;
	}
	VectorSubtract(at, b->rideOrg, way);
	VectorCopy(at, b->rideOrg);
	if (!g_entities[b->rideEnt].bmodel)
	{
		VectorSet(way, 0.0f, 0.0f, way[2] > 0.0f ? way[2] : 0.0f);
	}
	const float far_gone = VectorLength(way);
	if (far_gone == 0.0f || far_gone > 100.0f) // (put somewhere else at once: nothing goes along with that)
	{
		return;
	}
	for (int i = 0; i < b->count; i++)
	{
		VectorAdd(b->pos[i], way, b->pos[i]);
		VectorAdd(b->old[i], way, b->old[i]);
	}
	b->restSince = 0; // (it stays awake as long as that goes)
	b->wakeTime = level.time;
}

// how long a part that lies may wait for its next think: on a thing that can go it looks at every one whether that has
static int LimbBody_LookMs(const gentity_t* ent)
{
	return ent->splashDamage && ent->s.groundEntityNum > 0 && ent->s.groundEntityNum < ENTITYNUM_WORLD ? LIMB_BODY_THINK : 500;
}

static void LimbBody_Sleep(gentity_t* ent, limbBody_t* b)
{
	b->awake = qfalse;
	b->restSince = 0;
	G_SetOrigin(ent, b->drawOrg);
	VectorCopy(b->drawAng, ent->currentAngles);
	VectorCopy(b->drawAng, ent->s.apos.trBase);
	VectorClear(ent->s.apos.trDelta);
	ent->s.apos.trTime = level.time;
	ent->s.apos.trDuration = 0;
	ent->s.apos.trType = TR_STATIONARY;
	ent->bounceCount = 0;
	// (splashDamage, unused for a "limb" entity and saved with it: it lies as a BODY - its origin is no spot to stand
	// on. After a load no body is known, and LimbGround would set the box round its origin on the floor.)
	ent->splashDamage = 1;
	ent->s.groundEntityNum = b->rideEnt != ENTITYNUM_NONE ? b->rideEnt : ENTITYNUM_WORLD; // (saved: LimbBody_LookMs)
	b->lookNext = level.time + 500;
	gi.linkentity(ent);
}

// the points where the entity is now, going with 'velocity' and turning with 'spin' (radians/s about a world axis)
static void LimbBody_Place(gentity_t* ent, limbBody_t* b, const vec3_t origin, const vec3_t angles, const vec3_t velocity, const vec3_t spin)
{
	float m[3][3] = {};
	vec3_t centre = {}, anchor = {};
	LimbBody_FromEntity(b, origin, angles, m, centre); // (the chest's turn - with the spine bent not the entity's)
	LimbBody_MatrixQuat(m, b->quat);
	// The points are led to their places from a spot that is free: the entity's origin. If that sits in the world
	// itself (someone cut inside a gate that then closed; a part born in a wall): the nearest free spot on the way from
	// its body, from the one who cut it or from the player, if one of them is near.
	VectorCopy(origin, anchor);
	{
		const int pass = ent->owner ? ent->owner->s.number : ENTITYNUM_NONE;
		trace_t tr;
		gi.trace(&tr, origin, vec3_origin, vec3_origin, origin, pass, ent->clipmask, static_cast<EG2_Collision>(0), 0);
		if (tr.startsolid || tr.allsolid)
		{
			const gentity_t* from[3] = { ent->owner, ent->enemy, &g_entities[0] };
			for (const gentity_t* who : from)
			{
				if (!who || !who->inuse || Distance(who->currentOrigin, origin) > 400.0f)
				{
					continue;
				}
				gi.trace(&tr, who->currentOrigin, vec3_origin, vec3_origin, origin, who->s.number, ent->clipmask, static_cast<EG2_Collision>(0), 0);
				if (!tr.startsolid && !tr.allsolid && tr.fraction < 1.0f)
				{
					VectorMA(tr.endpos, 4.0f, tr.plane.normal, anchor);
					break;
				}
			}
		}
	}
	for (int i = 0; i < b->count; i++)
	{
		vec3_t arm = {}, around = {}, v = {};
		LimbBody_Turn(m, b->conf[i], arm);
		VectorAdd(centre, arm, b->pos[i]);
		{
			// every point starts in free space: from the entity's origin (which is) towards its place, as far as it gets.
			// (Someone cut at a wall: the piece's shape reaches into the wall - its points sat in it and the part hung.)
			const float r = b->radius[i];
			const vec3_t mins = { -r, -r, -r }, maxs = { r, r, r };
			const int pass = ent->owner ? ent->owner->s.number : ENTITYNUM_NONE;
			trace_t tr;
			gi.trace(&tr, anchor, mins, maxs, b->pos[i], pass, ent->clipmask, static_cast<EG2_Collision>(0), 0);
			if (tr.startsolid || tr.allsolid)
			{
				// (too thick for where the origin is - it lies at a wall: as a point, and where that is stopped, its own
				// thickness off the surface)
				gi.trace(&tr, anchor, vec3_origin, vec3_origin, b->pos[i], pass, ent->clipmask, static_cast<EG2_Collision>(0), 0);
				if (!tr.startsolid && !tr.allsolid)
				{
					VectorCopy(tr.endpos, b->pos[i]);
					if (tr.fraction < 1.0f)
					{
						VectorMA(b->pos[i], r + 0.5f, tr.plane.normal, b->pos[i]);
					}
				}
				else
				{
					VectorCopy(anchor, b->pos[i]);
				}
				LimbBody_Unstick(ent, b->pos[i], r);
			}
			else
			{
				VectorCopy(tr.endpos, b->pos[i]);
			}
		}
		CrossProduct(spin, arm, around);
		VectorAdd(velocity, around, v);
		VectorMA(b->pos[i], -LIMB_BODY_STEP, v, b->old[i]);
	}
	VectorCopy(origin, b->drawOrg);
	VectorCopy(angles, b->drawAng);
	b->awake = qtrue;
	b->known = qtrue;
	b->rideEnt = ENTITYNUM_NONE;
	b->touching = qfalse;
	b->restSince = 0;
	b->wakeTime = level.time;
	b->airTime = level.time;
	// drawn where it is until its first think
	VectorCopy(origin, ent->currentOrigin);
	VectorCopy(angles, ent->currentAngles);
	VectorCopy(origin, ent->s.pos.trBase);
	VectorClear(ent->s.pos.trDelta);
	ent->s.pos.trTime = level.time;
	ent->s.pos.trDuration = 0;
	ent->s.pos.trType = TR_LINEAR_STOP;
	VectorCopy(angles, ent->s.apos.trBase);
	VectorClear(ent->s.apos.trDelta);
	ent->s.apos.trTime = level.time;
	ent->s.apos.trDuration = 0;
	ent->s.apos.trType = TR_LINEAR_STOP;
	ent->bounceCount = 0;
	ent->splashDamage = 0;
	ent->e_ThinkFunc = thinkF_LimbThink;
	ent->nextthink = level.time + LIMB_BODY_THINK;
	gi.linkentity(ent);
}

// A body's points from a build: which of them hang ('limp': those the build says, if their bone can be turned), the
// root's centre, every point's place against it. The points' places in the world are not touched.
static void LimbBody_Wire(gentity_t* ent, limbBody_t* b, const limbBuild_t* build, const qboolean limp)
{
	b->count = build->count;
	b->scale = ent->s.modelScale[2] > 0.0f ? ent->s.modelScale[2] : 1.0f;
	if (build->chain_with[0] >= 0)
	{
		memcpy(b->chainWith, build->chain_with, sizeof(b->chainWith));
		b->chainKnown = qtrue;
	}
	if (build->mask_known)
	{
		static_assert(sizeof(b->chainMask) == sizeof(build->chain_mask), "one mask per chain");
		memcpy(b->chainMask, build->chain_mask, sizeof(b->chainMask));
		b->maskKnown = qtrue;
	}
	b->limp = qfalse;
	b->spineT = b->spineA = b->spineB = -1;
	for (int i = 0; i < build->count; i++)
	{
		b->self[i] = build->self[i];
		b->parent[i] = -1;
		b->grand[i] = -1;
		b->bone[i] = nullptr;
		b->inv[i] = nullptr;
		b->down[i] = qfalse;
		const int p = build->parent[i];
		if (!limp || p < 0 || !build->bone[i])
		{
			continue;
		}
		mdxaBone_t m = {};
		vec3_t at = {};
		const mdxaBone_t* inv = LimbBody_BasePoseInv(ent, build->bone[i]);
		if (!inv || !LimbBody_BonePos(ent, build->bone[i], at, &m))
		{
			continue;
		}
		for (int r = 0; r < 3; r++)
		{
			// (the frame's turn alone: each column to length 1)
			const float len = sqrtf(m.matrix[0][r] * m.matrix[0][r] + m.matrix[1][r] * m.matrix[1][r] + m.matrix[2][r] * m.matrix[2][r]);
			for (int c = 0; c < 3; c++)
			{
				b->frame[i][c][r] = len > 0.0f ? m.matrix[c][r] / len : (c == r ? 1.0f : 0.0f);
			}
		}
		b->parent[i] = static_cast<signed char>(p);
		b->grand[i] = build->grand[i];
		b->bone[i] = build->bone[i];
		b->inv[i] = inv;
		b->down[i] = build->down[i];
		b->limp = qtrue;
	}
	float total = 0.0f;
	VectorClear(b->centre);
	for (int i = 0; i < build->count; i++)
	{
		if (b->parent[i] < 0)
		{
			VectorMA(b->centre, build->mass[i], build->pos[i], b->centre);
			total += build->mass[i];
		}
	}
	VectorScale(b->centre, 1.0f / total, b->centre);
	b->rootMass = total;
	for (int i = 0; i < build->count; i++)
	{
		VectorSubtract(build->pos[i], b->centre, b->rest[i]);
		VectorCopy(b->rest[i], b->conf[i]);
		b->radius[i] = build->radius[i];
		b->mass[i] = build->mass[i];
	}
	for (int i = 0; i < build->count; i++)
	{
		const int p = b->parent[i], g = b->grand[i];
		if (p >= 0)
		{
			b->length[i] = Distance(b->rest[i], b->rest[p]);
			b->fold[i] = g >= 0 ? (b->down[i] ? LIMB_SPINE_FOLD : 0.5f) * (Distance(b->rest[p], b->rest[g]) + b->length[i]) : 0.0f;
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

// Has the part's pose come to rest - does EVERY joint stand where it stood 100 ms ago (a trunk's spine stands at once
// while its arms still blend)? Then its joints are let go: the points are read again from the pose it will keep, and
// those that hang are wired.
static void LimbBody_Settle(gentity_t* ent, limbBody_t* b)
{
	float moved = 0.0f;
	int joints = 0;
	b->settleNext = level.time + 100;
	for (int i = 0; i < b->count; i++)
	{
		vec3_t at = {};
		if (b->self[i] && LimbBody_BonePos(ent, b->self[i], at))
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
	b->wantLimp = qfalse;
	limbBuild_t build = {};
	if (!LimbBody_Build(ent, &build) || build.count != b->count)
	{
		return; // (not the points it was made of: it stays rigid)
	}
	// the bones that will follow the sticks start without a turn of their own (a part that lay limp when the game was
	// saved comes back with its bones turned and no body), and the points are read from that pose
	qboolean cleared = qfalse;
	mdxaBone_t none = {};
	none.matrix[0][0] = none.matrix[1][1] = none.matrix[2][2] = 1.0f;
	for (int i = 0; i < build.count; i++)
	{
		if (build.bone[i])
		{
			gi.G2API_SetBoneAnglesMatrix(&ent->ghoul2[ent->playerModel], build.bone[i], none, BONE_ANGLES_POSTMULT, nullptr, 0,
				cg.time ? cg.time : level.time);
			cleared = qtrue;
		}
	}
	if (!cleared)
	{
		return; // nothing of it can hang
	}
	build = {};
	if (!LimbBody_Build(ent, &build) || build.count != b->count)
	{
		return;
	}
	LimbBody_Wire(ent, b, &build, qtrue);
}

// A part that moves by a trajectory of the old code (just cut off; pushed, pulled or let go; kicked while it lay; after a
// load) becomes a body in motion: from where that trajectory has it at this moment, with its speed and its turn.
// qfalse: no body for this part.
static qboolean LimbBody_Launch(gentity_t* ent)
{
	if (!ent || !G_LimbBodyCvar()->integer || !G_LimbPhysicsCvar()->integer)
	{
		return qfalse;
	}
	limbBody_t* b = LimbBody_Of(ent);
	const qboolean known = b && b->known ? qtrue : qfalse;
	if (!b)
	{
		limbBuild_t build = {};
		if (!LimbBody_Build(ent, &build) || !(b = LimbBody_Alloc(ent)))
		{
			return qfalse;
		}
		LimbBody_Wire(ent, b, &build, qfalse);
		// A part out of a loaded game comes with its bones turned (the turns are saved, the bodies are not). They are
		// set back to none HERE: LimbBody_Settle did it and read the joints again in the same think - a bolt read gives
		// a new skeleton once per time stamp only, so it read the turned pose as the part's rest pose, and the bones
		// stood 31 units from their points for good. (A fresh cut has no turns: nothing changes for it.)
		{
			mdxaBone_t none = {};
			none.matrix[0][0] = none.matrix[1][1] = none.matrix[2][2] = 1.0f;
			for (int n = 0; n < build.count; n++)
			{
				if (build.bone[n])
				{
					gi.G2API_SetBoneAnglesMatrix(&ent->ghoul2[ent->playerModel], build.bone[n], none, BONE_ANGLES_POSTMULT, nullptr, 0,
						cg.time ? cg.time : level.time);
				}
			}
		}
		b->wantLimp = G_LimbLimpCvar()->integer ? qtrue : qfalse;
		b->settleNext = level.time + 100;
		for (int n = 0; n < build.count; n++)
		{
			VectorCopy(build.pos[n], b->settleAt[n]);
		}
	}
	// where it is and how it goes at this moment
	vec3_t origin = {}, angles = {}, velocity = {}, spin = {};
	VectorCopy(ent->currentOrigin, origin);
	if (ent->s.pos.trType == TR_GRAVITY || ent->s.pos.trType == TR_LINEAR)
	{
		trace_t tr;
		EvaluateTrajectoryDelta(&ent->s.pos, level.time, velocity);
		EvaluateTrajectory(&ent->s.pos, level.time, origin);
		gi.trace(&tr, ent->currentOrigin, vec3_origin, vec3_origin, origin, ent->owner ? ent->owner->s.number : ENTITYNUM_NONE, ent->clipmask,
			static_cast<EG2_Collision>(0), 0);
		VectorCopy(tr.endpos, origin);
	}
	EvaluateTrajectory(&ent->s.apos, level.time, angles);
	if (known)
	{
		// set going again (pushed, pulled, let go, kicked): a tumble by its speed, and over the way it is thrown
		const float speed = VectorLength(velocity);
		VectorSet(spin, Q_flrand(-1.0f, 1.0f), Q_flrand(-1.0f, 1.0f), Q_flrand(-1.0f, 1.0f));
		VectorScale(spin, DEG2RAD(speed * 0.6f > 480.0f ? 480.0f : speed * 0.6f), spin);
		const float along = sqrtf(velocity[0] * velocity[0] + velocity[1] * velocity[1]);
		if (along > 150.0f)
		{
			const float over = DEG2RAD(along * 0.5f > 360.0f ? 360.0f : along * 0.5f);
			spin[0] += -velocity[1] / along * over; // about the axis to the left of its way: its top goes first
			spin[1] += velocity[0] / along * over;
		}
	}
	else if (ent->s.apos.trType == TR_LINEAR)
	{
		// the turn the old code gave it (rates of roll, pitch, yaw: about its forward, left and up)
		float m[3][3] = {};
		const vec3_t own = { DEG2RAD(ent->s.apos.trDelta[ROLL]), DEG2RAD(ent->s.apos.trDelta[PITCH]), DEG2RAD(ent->s.apos.trDelta[YAW]) };
		LimbBody_AnglesMatrix(angles, m);
		LimbBody_Turn(m, own, spin);
	}
	LimbBody_Place(ent, b, origin, angles, velocity, spin);
	return qtrue;
}

// a speed from outside for a part that is a body. qfalse: it is none (the caller does it the old way).
static qboolean LimbBody_Kick(gentity_t* ent, const vec3_t add)
{
	limbBody_t* b = ent && G_LimbBodyCvar()->integer ? LimbBody_Of(ent) : nullptr;
	if (!b || !b->awake || ent->s.pos.trType != TR_LINEAR_STOP)
	{
		return qfalse; // asleep or unknown: G_LimbKick gives it a trajectory, its next think makes a body of that
	}
	for (int i = 0; i < b->count; i++)
	{
		VectorMA(b->old[i], -LIMB_BODY_STEP, add, b->old[i]);
	}
	b->restSince = 0;
	b->wakeTime = level.time;
	return qtrue;
}

// A part's think as a body. qtrue: done (it is a body in motion). qfalse: the caller goes on (a part that lies - its
// removal - or a part that is no body).
static qboolean LimbBody_Think(gentity_t* ent)
{
	limbBody_t* b = LimbBody_Of(ent);
	if (!G_LimbBodyCvar()->integer || !G_LimbPhysicsCvar()->integer)
	{
		if (ent->s.pos.trType == TR_LINEAR_STOP)
		{
			// switched off while it flew: it falls on as a point
			VectorCopy(ent->currentOrigin, ent->s.pos.trBase);
			ent->s.pos.trTime = level.time;
			ent->s.pos.trType = TR_GRAVITY;
			EvaluateTrajectory(&ent->s.apos, level.time, ent->currentAngles);
			VectorCopy(ent->currentAngles, ent->s.apos.trBase);
			VectorClear(ent->s.apos.trDelta);
			ent->s.apos.trTime = level.time;
			ent->s.apos.trType = TR_LINEAR;
		}
		return qfalse;
	}
	if (b && b->held)
	{
		if (level.time - b->heldTime > LIMB_HOLD_LOST_MS || !G_LimbHoldCvar()->integer)
		{
			b->held = qfalse; // the grip ended without a word (its holder died), or it was switched off: it falls
		}
		else if (ent->s.pos.trType != TR_LINEAR_STOP && b->awake)
		{
			ent->s.pos = b->heldPos; // (the grip's own code has given it a trajectory since its last think)
		}
	}
	if (ent->s.pos.trType == TR_LINEAR && !ent->bounceCount)
	{
		return qfalse; // held in the grip, carried stiff (g_limbHoldSwing 0, or it is no body)
	}
	if (ent->s.pos.trType == TR_STATIONARY)
	{
		if (!b)
		{
			// (after a load it is no body until it moves: what it lay on was saved with it)
			if (LimbBody_LookMs(ent) < 500 && (!g_entities[ent->s.groundEntityNum].inuse
				|| g_entities[ent->s.groundEntityNum].s.pos.trType != TR_STATIONARY))
			{
				return LimbBody_Launch(ent);
			}
			return qfalse;
		}
		const qboolean moved = b->rideEnt != ENTITYNUM_NONE && !LimbBody_RideStill(b) ? qtrue : qfalse;
		if (b->rideEnt != ENTITYNUM_NONE && !moved && level.time < b->lookNext)
		{
			ent->nextthink = level.time + LIMB_BODY_THINK;
			return qtrue;
		}
		b->lookNext = level.time + 500;
		// it lies: is anything under it still, and does that stand still?
		float m[3][3] = {};
		vec3_t centre = {}, turned = {};
		qboolean held = qfalse, rides = qfalse;
		LimbBody_FromEntity(b, ent->currentOrigin, ent->currentAngles, m, centre);
		for (int i = 0; i < b->count && !rides && !moved; i++)
		{
			const float r = b->radius[i];
			const vec3_t mins = { -r, -r, -r }, maxs = { r, r, r };
			vec3_t at = {}, below = {};
			trace_t tr;
			LimbBody_Turn(m, b->conf[i], turned);
			VectorAdd(centre, turned, at);
			VectorCopy(at, below);
			below[2] -= 4.0f;
			gi.trace(&tr, at, mins, maxs, below, ent->owner ? ent->owner->s.number : ENTITYNUM_NONE, ent->clipmask, static_cast<EG2_Collision>(0), 0);
			if (tr.startsolid || tr.fraction < 1.0f)
			{
				held = qtrue;
				if (tr.entityNum < ENTITYNUM_WORLD && g_entities[tr.entityNum].inuse && g_entities[tr.entityNum].s.pos.trType != TR_STATIONARY)
				{
					rides = qtrue;
				}
			}
		}
		if (held && !rides)
		{
			return qfalse;
		}
		const vec3_t still = { 0.0f, 0.0f, 0.0f };
		if (VectorCompare(ent->currentOrigin, b->drawOrg))
		{
			// where it came to rest: its points are still right - they only stand still
			for (int i = 0; i < b->count; i++)
			{
				VectorCopy(b->pos[i], b->old[i]);
			}
			b->awake = qtrue;
			b->restSince = 0;
			b->wakeTime = level.time;
			b->airTime = level.time;
			ent->s.pos.trType = TR_LINEAR_STOP; // (LimbBody_Out sets the rest)
		}
		else
		{
			LimbBody_Place(ent, b, ent->currentOrigin, ent->currentAngles, still, still);
		}
	}
	else if (!b || !b->awake || ent->s.pos.trType != TR_LINEAR_STOP)
	{
		// it moves, and not as a body yet (just cut off; pushed; after a load)
		if (!LimbBody_Launch(ent))
		{
			return qfalse;
		}
		return qtrue; // its first step at its next think
	}

	// water: by its centre, once per think
	{
		vec3_t centre = {};
		for (int i = 0; i < b->count; i++)
		{
			VectorMA(centre, 1.0f / static_cast<float>(b->count), b->pos[i], centre);
		}
		const qboolean wet = gi.pointcontents(centre, ent->s.number) & MASK_WATER ? qtrue : qfalse;
		if (wet && !b->wet)
		{
			vec3_t v = {};
			VectorSubtract(b->pos[0], b->old[0], v);
			if (VectorLength(v) > 100.0f * LIMB_BODY_STEP)
			{
				vec3_t axis[3] = { { 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 0.0f }, { 1.0f, 0.0f, 0.0f } };
				G_PlayEffect("env/water_impact", centre, axis);
			}
		}
		b->wet = wet;
	}

	LimbBody_Ride(b);
	b->under = ENTITYNUM_NONE;
	vec3_t hit_at = {}, hit_normal = {}, at = {}, normal = {};
	float hardest = 0.0f;
	qboolean touched = qfalse;
	for (int step = 0; step < 2; step++)
	{
		const float into = LimbBody_Substep(ent, b, LIMB_BODY_STEP, at, normal);
		touched = b->touching ? qtrue : touched;
		if (into > hardest)
		{
			hardest = into;
			VectorCopy(at, hit_at);
			VectorCopy(normal, hit_normal);
		}
	}
	b->touching = touched;
	if (b->under != b->rideEnt)
	{
		b->rideEnt = LimbBody_RideAt(b->under, b->rideOrg) ? b->under : ENTITYNUM_NONE;
	}
	if (b->wantLimp && level.time >= b->settleNext)
	{
		LimbBody_Settle(ent, b);
	}
	LimbBody_Out(ent, b, LIMB_BODY_THINK);
	if (b->limp)
	{
		// (for whoever reads its bones in the game, and for a part that is not drawn; drawn, its joints are led from the
		// last state to this one - G_LimbBodyDrawPose)
		LimbBody_Pose(ent, b, b->conf);
	}
	if (hardest >= 150.0f)
	{
		trace_t thud = {};
		VectorCopy(hit_at, thud.endpos);
		VectorCopy(hit_normal, thud.plane.normal);
		LimbThud(ent, &thud, hardest);
	}

	if (b->held)
	{
		// in the grip: it neither comes to rest nor falls out of the world
		b->restSince = 0;
		b->wakeTime = b->airTime = level.time;
		ent->nextthink = level.time + LIMB_BODY_THINK;
		return qtrue;
	}

	// does it lie?
	float fastest = 0.0f;
	for (int i = 0; i < b->count; i++)
	{
		const float way = Distance(b->pos[i], b->old[i]) / LIMB_BODY_STEP;
		fastest = way > fastest ? way : fastest;
	}
	if (touched)
	{
		b->airTime = level.time;
	}
	if (touched && fastest < 16.0f)
	{
		if (!b->restSince)
		{
			b->restSince = level.time;
			// A part that has come down on its end stands there - nothing in the step tips it (a hand stood on its
			// wrist). If it stands steeply, its top gets a small push to one side, once as it comes to rest.
			int top = 0, bottom = 0;
			float longest = 0.0f;
			for (int i = 0; i < b->count; i++)
			{
				top = b->pos[i][2] > b->pos[top][2] ? i : top;
				bottom = b->pos[i][2] < b->pos[bottom][2] ? i : bottom;
				for (int k = i + 1; k < b->count; k++)
				{
					const float apart = Distance(b->pos[i], b->pos[k]);
					longest = apart > longest ? apart : longest;
				}
			}
			if (longest > 4.0f && b->pos[top][2] - b->pos[bottom][2] > 0.75f * longest)
			{
				const float way = Q_flrand(0.0f, 2.0f * M_PI);
				const vec3_t push = { cosf(way) * 70.0f, sinf(way) * 70.0f, 0.0f };
				VectorMA(b->old[top], -LIMB_BODY_STEP, push, b->old[top]);
				b->restSince = 0;
			}
		}
	}
	else
	{
		b->restSince = 0;
	}
	if (b->restSince && level.time - b->restSince >= 250 || level.time - b->wakeTime > 15000)
	{
		LimbBody_Sleep(ent, b);
		ent->nextthink = level.time + LimbBody_LookMs(ent);
		return qtrue;
	}
	if (!b->wet && level.time - b->airTime > 10000)
	{
		ent->e_ThinkFunc = thinkF_G_FreeEntity; // ten seconds of fall: out of the world
	}
	ent->nextthink = level.time + LIMB_BODY_THINK;
	return qtrue;
}

// ---------------------------------------------------------------- in the grip (wp_saber.cpp: WP_GripHoldLimb)
// DH 2026-12-02 ("gerade wenn ich ein abgehacktes teil aufnehme und da der arm oder die beine dran haengen, das es
// ragdollt und sich bewegt wenn ich es nach links und rechts bewege in grasp oder grip"): a part in the grip was carried
// stiff - its origin was moved, its physics rested. Now the grip only says where it wants the part ('to'), every frame;
// the body goes on running: the point of its root nearest to where he aimed when he took it ('eye', 'aim') is led
// there, the part turns about that point - its heavy side comes down, it swings when it is moved - and what hangs on
// it hangs on. qfalse: the part is no body (g_limbBody 0, another skeleton, no slot) or g_limbHoldSwing is 0 - the
// caller carries it the old way.
qboolean G_LimbHoldTo(gentity_t* ent, const vec3_t eye, const vec3_t aim, const vec3_t to)
{
	if (!ent || !G_LimbHoldCvar()->integer || !G_LimbBodyCvar()->integer || !G_LimbPhysicsCvar()->integer)
	{
		return qfalse;
	}
	limbBody_t* b = LimbBody_Of(ent);
	if (!b || !b->held)
	{
		// taken up. A body in motion: as it is. One that lies where it came to rest: its points are right, they stand
		// still. Anything else (a part that never was a body, that flies by an old trajectory, that was moved since):
		// set going from where it is.
		if (b && b->awake && ent->s.pos.trType == TR_LINEAR_STOP)
		{
		}
		else if (b && b->known && ent->s.pos.trType == TR_STATIONARY && VectorCompare(ent->currentOrigin, b->drawOrg))
		{
			for (int i = 0; i < b->count; i++)
			{
				VectorCopy(b->pos[i], b->old[i]);
			}
			b->awake = qtrue;
			b->heldDrawn = qfalse;
			ent->bounceCount = 0;
		}
		else
		{
			if (!LimbBody_Launch(ent) || !(b = LimbBody_Of(ent)))
			{
				return qfalse;
			}
			b->heldDrawn = qfalse;
		}
		float nearest = 0.0f;
		int point = -1;
		for (int i = 0; i < b->count; i++)
		{
			if (b->parent[i] >= 0)
			{
				continue; // it hangs: the part is taken by its root
			}
			vec3_t d = {}, off = {};
			VectorSubtract(b->pos[i], eye, d);
			VectorMA(d, -DotProduct(d, aim), aim, off);
			const float beside = VectorLength(off);
			if (point < 0 || beside < nearest)
			{
				nearest = beside;
				point = i;
			}
		}
		if (point < 0)
		{
			return qfalse;
		}
		b->held = qtrue;
		b->heldPoint = point;
	}
	VectorCopy(to, b->heldTo);
	b->heldTime = level.time;
	b->restSince = 0;
	b->wakeTime = b->airTime = level.time;
	// drawn by the body's own trajectory (the grip's code gives whatever it holds one of its own, every frame)
	if (b->heldDrawn)
	{
		ent->s.pos = b->heldPos;
	}
	else
	{
		VectorCopy(ent->currentOrigin, ent->s.pos.trBase);
		VectorClear(ent->s.pos.trDelta);
		ent->s.pos.trTime = level.time;
		ent->s.pos.trDuration = 0;
		ent->s.pos.trType = TR_LINEAR_STOP;
		b->heldPos = ent->s.pos;
		b->heldDrawn = qtrue;
	}
	if (ent->e_ThinkFunc != thinkF_LimbThink || ent->nextthink > level.time + LIMB_BODY_THINK)
	{
		ent->e_ThinkFunc = thinkF_LimbThink;
		ent->nextthink = level.time + LIMB_BODY_THINK;
	}
	return qtrue;
}

// ... and lets it go: it flies on as it went and swings as it swung. qfalse: it did not hang in the grip as a body
// (the caller throws it the old way).
qboolean G_LimbHoldEnd(gentity_t* ent)
{
	limbBody_t* b = ent ? LimbBody_Of(ent) : nullptr;
	if (!b || !b->held)
	{
		return qfalse;
	}
	b->held = qfalse;
	b->restSince = 0;
	b->wakeTime = b->airTime = level.time;
	if (b->heldDrawn)
	{
		ent->s.pos = b->heldPos;
	}
	return qtrue;
}

// The places of a part's points in the world, for the grip's search (which part lies nearest to the crosshair - a long
// part's origin is at its cut, its far end is somewhere else). Returns how many; 0: it is no body, or it has been moved
// since its points were right - the caller takes its origin.
int G_LimbBodyPoints(const gentity_t* ent, vec3_t* out, const int most)
{
	const limbBody_t* b = ent && G_LimbBodyCvar()->integer ? LimbBody_Of(ent) : nullptr;
	if (!b || !b->known || !(b->awake && ent->s.pos.trType == TR_LINEAR_STOP || VectorCompare(ent->currentOrigin, b->drawOrg)))
	{
		return 0;
	}
	int n = 0;
	for (int i = 0; i < b->count && n < most; i++)
	{
		VectorCopy(b->pos[i], out[n]);
		n++;
	}
	return n;
}
