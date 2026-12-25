/*
===========================================================================
Cut-off body parts as bodies, run by the server (DH 2026-12-04, as single player's g_limbbody.h: 8a92d62 stage B,
e3ad24d stage C, 8b168ee, f8cbeba, 66cc0e4, 689b78e)

In single player a cut-off part - a classic limb or a saber slice piece - is a body: points at the joints it really
has, each with the thickness of the flesh round it, moved every 25 ms by their speed and gravity, stopped by the world
one by one and held in the part's shape (shape matching). It lands on what it really lands on, rolls off an edge, lies
on a slope and against a wall the way its shape lets it, and no point of it is in the world. Its root (a limb's first
bone, a trunk with the shoulders and the neck's foot) is rigid; the joints below hang on sticks of their bones' length.

In MP the server moved a part as one point and laid it flat by a rule (g_combat.c: G_LimbPhysMP). Here the server runs
single player's body for it: the points are read once, when the part is cut, from the body's own skeleton - the pose
the clients freeze the part's model in (the body's animation; a slice piece's copy drops the ragdoll) - in the part's
model space: the joint the clients hang the model on (G2API_SetNewOrigin) is its origin. What is sent is the model's
frame: origin and angles, the root's place and turn, as a trajectory from the last think to this one (TR_LINEAR_STOP,
drawn one think late, so the clients have no step to smooth). The joints that hang are each client's own, as before
(cg_limbbody.c, run from that frame). Asleep, a part is TR_STATIONARY and costs nothing to send.

The grip leads the part as before (G_LimbHoldMP, the clients swing it); the body waits and is set going where the grip
let go. A kick, a blast, a blade or a push gives the body its speed (G_LimbSetGoingMP: the entity's epVelocity is the
root's speed). g_limbBody 0 (or g_limbPhysics 0) = the old code, from where the part is.
===========================================================================
*/
#include "g_local.h"
#include "rd-common/tr_types.h" // saber slice helpers (SaberSlice_*)
#include "ghoul2/G2.h"

#define LB_POINTS 16 // (a trunk with both arms, neck, head and the two joints of its spine: 14)
#define LB_COUNT 64
#define LB_THINK_MS 50 // LimbThink's physics: two steps of 25 ms, as single player
#define LB_STEP 0.025f
#define LB_FRICTION 0.55f // single player's LIMB_FRICTION, LIMB_RESTITUTION, LIMB_WATER_DRAG, LIMB_WATER_LIFT
#define LB_RESTITUTION 0.3f
#define LB_WATER_DRAG 3.0f
#define LB_WATER_LIFT 0.8f
#define LB_SPINE_FOLD 0.96f // the trunk's joints below the chest: a bend of about 33 degrees at each (an arm's joint: 0.5)
#define LB_CHEST_TOP 5.4f // a trunk piece: the thickness of the flesh at the neck's foot

typedef struct
{
	const char* bone;
	float radius; // of the flesh round the joint
	float mass;
} lbMark_t;

// the joints of a humanoid, limb by limb from the trunk outwards (as single player and cg_limbbody.c)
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
	int root_joints; // how many joints of the next chain are rigid with the root (99: all of it)
	int chain_before; // the point the next chain's first joint comes after (a piece's cut point), -1 none
} lbBuild_t;

typedef struct
{
	int entNum; // -1: free
	int life; // the entity's freetime when the body was made: one life of that entity number
	int count;
	float mass[LB_POINTS];
	float radius[LB_POINTS];
	vec3_t rest[LB_POINTS]; // each point against the root's centre, in the model's space
	vec3_t conf[LB_POINTS]; // ... as the part is now (its joints have bent): set by every think
	vec3_t centre; // the root's centre in the model's space (the model's origin: the joint it hangs on)
	signed char parent[LB_POINTS];
	signed char grand[LB_POINTS];
	float length[LB_POINTS]; // of the stick
	float fold[LB_POINTS]; // the least distance to 'grand'
	qboolean down[LB_POINTS];
	int spineA, spineB;
	float rootMass;
	qboolean limp;
	// the run
	qboolean placed; // it has been set going as a body (else its next think does it)
	qboolean awake;
	qboolean going; // the old code's hooks have given it a speed (G_LimbSetGoingMP): taken at its next think
	qboolean touching;
	qboolean wet;
	int restSince, wakeTime, airTime, lookTime;
	// what it lies on, if that can go (a lift, a crate; LB_Ride): 'under' is what a point last came down on
	int under, rideEnt; // ENTITYNUM_NONE: the world
	vec3_t rideOrg; // where that was at the last think
	vec3_t rideLead; // how far that goes until the next think (LB_Out)
	vec3_t pos[LB_POINTS];
	vec3_t old[LB_POINTS];
	float quat[4]; // the root's turn (model space -> world)
	vec3_t drawOrg, drawAng; // the entity's origin and angles after the last think
	vec3_t vel; // the root's speed after the last think (units/s): the entity's epVelocity
} lbBody_t;

static lbBody_t lb_bodies[LB_COUNT];
static short lb_of[MAX_GENTITIES]; // slot + 1 by entity number

// the skeleton a part is read from: its body's, as g_combat.c reads it for its cuts
typedef struct
{
	gentity_t* body;
	vec3_t origin, angles;
} lbSrc_t;

void G_LimbBodyReset(void)
{
	memset(lb_of, 0, sizeof lb_of);
	for (int i = 0; i < LB_COUNT; i++)
	{
		lb_bodies[i].entNum = -1;
	}
}

static lbBody_t* LB_Of(const gentity_t* ent)
{
	const int n = ent ? ent->s.number : -1;
	lbBody_t* b;
	if (n < 0 || n >= MAX_GENTITIES || !lb_of[n])
	{
		return NULL;
	}
	b = &lb_bodies[lb_of[n] - 1];
	return b->entNum == n && b->life == ent->freetime && ent->inuse ? b : NULL;
}

static void LB_Forget(const gentity_t* ent)
{
	lbBody_t* b = LB_Of(ent);
	if (b)
	{
		b->entNum = -1;
	}
	if (ent && ent->s.number >= 0 && ent->s.number < MAX_GENTITIES)
	{
		lb_of[ent->s.number] = 0;
	}
}

static lbBody_t* LB_Alloc(const gentity_t* ent)
{
	for (int i = 0; i < LB_COUNT; i++)
	{
		lbBody_t* b = &lb_bodies[i];
		if (b->entNum >= 0)
		{
			const gentity_t* had = &g_entities[b->entNum];
			if (had->inuse && had->freetime == b->life && lb_of[b->entNum] == i + 1)
			{
				continue; // (its part is still there)
			}
		}
		memset(b, 0, sizeof * b);
		b->entNum = ent->s.number;
		b->life = ent->freetime;
		b->quat[0] = 1.0f;
		b->under = b->rideEnt = ENTITYNUM_NONE;
		lb_of[ent->s.number] = (short)(i + 1);
		return b;
	}
	return NULL; // (64 parts are bodies: this one is moved the old way)
}

// ---------------------------------------------------------------- turns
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

// ---------------------------------------------------------------- the points, from the body's skeleton (as cg_limbbody.c)
static qboolean LB_BoneMatrix(const lbSrc_t* src, const char* bone, mdxaBone_t* m)
{
	const int bolt = trap->G2API_AddBolt(src->body->ghoul2, 0, bone);
	if (bolt < 0)
	{
		return qfalse;
	}
	memset(m, 0, sizeof * m);
	trap->G2API_GetBoltMatrix(src->body->ghoul2, 0, bolt, m, src->angles, src->origin, level.time, NULL, src->body->modelScale);
	return qtrue;
}

static qboolean LB_BonePos(const lbSrc_t* src, const char* bone, vec3_t out)
{
	mdxaBone_t m;
	if (!LB_BoneMatrix(src, bone, &m))
	{
		return qfalse;
	}
	VectorSet(out, m.matrix[0][3], m.matrix[1][3], m.matrix[2][3]);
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
static void LB_AddChain(const lbSrc_t* src, lbBuild_t* build, const int c, const int from, const int to, float (*planes)[4], const float* signs,
	const int plane_count, const float scale)
{
	const lbChain_t* chain = &lb_chains[c];
	vec3_t last = { 0 }, before = { 0 };
	qboolean have_last = qfalse, have_before = qfalse;
	int last_point = -1, before_point = build->chain_before, kept_joints = 0;
	const char* last_bone = NULL;
	for (int i = 0; i < chain->count && i < to; i++)
	{
		vec3_t p;
		qboolean kept = qtrue;
		int n;
		if (!LB_BonePos(src, chain->marks[i].bone, p))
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
	if (have_last && have_before && chain->tip > 0.0f && to >= chain->count)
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

// a trunk piece: which arms and legs go with it, as the renderer draws them (single player f8cbeba; cg_limbbody.c)
static int LB_ChainSide(const lbSrc_t* src, const int c, float (*planes)[4], const float* signs, const int* slots, const int plane_count)
{
	vec3_t first;
	int with = 3;
	if (!LB_BonePos(src, lb_chains[c].marks[0].bone, first))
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

// a piece cut through the trunk gives at the spine (single player 66cc0e4): its root is the chest, what is left of the
// trunk below hangs on the chest's joint, "down"
static void LB_SpineDown(const lbSrc_t* src, lbBuild_t* build, const qboolean two, const float scale)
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
		build->radius[neck] = LB_CHEST_TOP * scale;
	}
	if (two && LB_BonePos(src, "upper_lumbar", at) && Distance(at, build->pos[chest]) > 1.0f && Distance(at, build->pos[0]) > 1.0f)
	{
		mid = LB_Add(build, at, 6.0f * scale, 2.0f);
	}
	if (mid >= 0)
	{
		build->self[mid] = "upper_lumbar";
		build->parent[mid] = (signed char)chest;
		build->grand[mid] = (signed char)neck;
		build->bone[mid] = "thoracic";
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

// A saber slice piece (cg_limbbody.c LB_Build, the same points): the side of its own cut that flies, less what earlier
// cuts had taken off the body. The body's earlier cuts are 'gone_*' (g_combat.c keeps four), its own is 'slot' /
// 'bone_plane' (in its anchor bone's space, as sent). In the world, as the body stands.
static qboolean LB_BuildSlice(const lbSrc_t* src, const int slot, const float* bone_plane, const int* gone_slot, float (*gone_plane)[4],
	const int gone_count, const float scale, lbBuild_t* build)
{
	float planes[MAX_SABER_SLICES][4] = { { 0 } };
	float signs[MAX_SABER_SLICES] = { 0 };
	int plane_slot[MAX_SABER_SLICES] = { 0 };
	int plane_count = 0, own = -1, own_slot = -1;
	int chain_end[LB_CHAINS];
	const saberSliceSeg_t* own_seg = NULL;
	vec3_t joint, child, along, cut;
	float across, t;
	for (int c = 0; c < LB_CHAINS; c++)
	{
		chain_end[c] = lb_chains[c].count;
	}
	for (int s = 0; s <= gone_count && plane_count < MAX_SABER_SLICES; s++)
	{
		const qboolean is_own = s == gone_count ? qtrue : qfalse;
		const int cut_slot = is_own ? slot : gone_slot[s];
		const saberSliceSeg_t* seg = SaberSlice_FindSeg(cut_slot, LB_HasBone, src->body->ghoul2);
		mdxaBone_t m;
		if (!seg || !LB_BoneMatrix(src, seg->bone, &m))
		{
			continue;
		}
		if (!SaberSlice_PlaneFromBone((const float(*)[4])m.matrix, is_own ? bone_plane : gone_plane[s], planes[plane_count]))
		{
			continue;
		}
		if (!is_own && !SaberSlice_IsTorso(cut_slot))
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
		plane_slot[plane_count] = cut_slot;
		if (is_own)
		{
			own = plane_count;
			own_slot = cut_slot;
			own_seg = seg;
		}
		plane_count++;
	}
	if (own < 0 || !own_seg)
	{
		return qfalse;
	}
	// where the cut crosses its bone: the part's cut end
	if (!LB_BonePos(src, own_seg->bone, joint) || !LB_BonePos(src, own_seg->child, child))
	{
		return qfalse;
	}
	VectorSubtract(child, joint, along);
	across = DotProduct(planes[own], along);
	t = fabsf(across) > 0.001f ? (planes[own][3] - DotProduct(planes[own], joint)) / across : 0.5f;
	t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
	VectorMA(joint, t, along, cut);
	LB_Add(build, cut, own_seg->radius * scale * 0.8f, 1.0f);
	if (SaberSlice_IsTorso(own_slot))
	{
		for (int c = 0; c < LB_CHAINS; c++)
		{
			build->root_joints = c == 5 ? 99 : 1;
			build->chain_before = -1;
			if (c < 4)
			{
				const int with = LB_ChainSide(src, c, planes, signs, plane_slot, plane_count);
				if (with == 3)
				{
					LB_AddChain(src, build, c, 0, chain_end[c], NULL, NULL, 0, scale);
				}
				else if (with == 1)
				{
					LB_AddChain(src, build, c, 0, chain_end[c] < 1 ? chain_end[c] : 1, NULL, NULL, 0, scale); // the shoulder's cap
				}
				else if (with == 2)
				{
					LB_AddChain(src, build, c, 1, chain_end[c], NULL, NULL, 0, scale); // forearm and hand alone
				}
				continue;
			}
			LB_AddChain(src, build, c, 0, chain_end[c], planes, signs, plane_count, scale);
		}
		if (own_slot == SABERSLICE_BONE_LOWER_LUMBAR || own_slot == SABERSLICE_BONE_UPPER_LUMBAR)
		{
			LB_SpineDown(src, build, own_slot == SABERSLICE_BONE_LOWER_LUMBAR ? qtrue : qfalse, scale);
		}
	}
	else
	{
		// through a limb or the neck: what hangs on it below the cut. A head is one piece.
		int index = 0;
		const int c = LB_FindMark(own_seg->bone, &index);
		if (c >= 0)
		{
			build->root_joints = c == 4 ? 99 : 1;
			build->chain_before = 0;
			LB_AddChain(src, build, c, index + 1, 99, planes, signs, plane_count, scale);
		}
		if (build->count < 2)
		{
			LB_Add(build, child, own_seg->radius * scale * 0.8f, 1.0f); // a skeleton this does not know
		}
	}
	return build->count >= 2 ? qtrue : qfalse;
}

// a classic limb (cg_limbbody.c LB_Build): by the limb it is
static qboolean LB_BuildLimb(const lbSrc_t* src, const int part, const float scale, lbBuild_t* build)
{
	build->chain_before = -1;
	build->root_joints = 2; // an arm or a leg: its upper bone is the root, the lower one and the hand / foot hang
	switch (part)
	{
	case G2_MODELPART_RLEG:
		LB_AddChain(src, build, 2, 0, 99, NULL, NULL, 0, scale);
		break;
	case G2_MODELPART_LLEG:
		LB_AddChain(src, build, 3, 0, 99, NULL, NULL, 0, scale);
		break;
	case G2_MODELPART_RARM:
		LB_AddChain(src, build, 0, 0, 99, NULL, NULL, 0, scale);
		break;
	case G2_MODELPART_LARM:
		LB_AddChain(src, build, 1, 0, 99, NULL, NULL, 0, scale);
		break;
	case G2_MODELPART_RHAND:
		build->root_joints = 99;
		LB_AddChain(src, build, 0, 2, 99, NULL, NULL, 0, scale);
		break;
	case G2_MODELPART_LHAND:
		build->root_joints = 99;
		LB_AddChain(src, build, 1, 2, 99, NULL, NULL, 0, scale);
		break;
	case G2_MODELPART_HEAD:
		build->root_joints = 99;
		LB_AddChain(src, build, 4, 0, 99, NULL, NULL, 0, scale);
		break;
	case G2_MODELPART_WAIST:
	{
		vec3_t chest;
		if (LB_BonePos(src, "thoracic", chest))
		{
			LB_Add(build, chest, 6.4f * scale, 3.0f);
		}
		build->root_joints = 1;
		LB_AddChain(src, build, 0, 0, 99, NULL, NULL, 0, scale);
		LB_AddChain(src, build, 1, 0, 99, NULL, NULL, 0, scale);
		LB_AddChain(src, build, 4, 0, 99, NULL, NULL, 0, scale);
		break;
	}
	default:
		return qfalse;
	}
	return build->count >= 2 ? qtrue : qfalse;
}

// A body's points from a build (in the model's space): which of them hang, the root's centre, every point's place
// against it (single player LimbBody_Wire; its joints hang from the start - the pose they were read from does not blend
// on here)
static void LB_Wire(lbBody_t* b, const lbBuild_t* build)
{
	float total = 0.0f;
	b->count = build->count;
	b->limp = qfalse;
	b->spineA = b->spineB = -1;
	for (int i = 0; i < build->count; i++)
	{
		const int p = build->parent[i];
		b->parent[i] = -1;
		b->grand[i] = -1;
		b->down[i] = qfalse;
		if (p < 0 || !build->bone[i])
		{
			continue;
		}
		b->parent[i] = (signed char)p;
		b->grand[i] = build->grand[i];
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
	for (int i = 0; i < build->count; i++)
	{
		if (b->down[i] && b->parent[i] >= 0 && b->parent[b->parent[i]] < 0)
		{
			b->spineA = i;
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

// the joint the clients hang a classic limb's model on (cg_ents.c; g_combat.c G_GetDismemberBolt)
static const char* LB_LimbAnchor(const gentity_t* body, const int part)
{
	switch (part)
	{
	case G2_MODELPART_HEAD:
		return "cranium";
	case G2_MODELPART_WAIST:
		return BG_AnimSetIsHumanoidLike(body->localAnimIndex) ? "thoracic" : "pelvis";
	case G2_MODELPART_LARM:
		return "lradius";
	case G2_MODELPART_RARM:
		return "rradius";
	case G2_MODELPART_RHAND:
		return "rhand";
	case G2_MODELPART_LHAND:
		return "lhand";
	case G2_MODELPART_LLEG:
		return "ltibia";
	default:
		return "rtibia";
	}
}

// A part has just been cut off 'body' (g_combat.c: G_SaberSlice with its cut and anchor bone, G_Dismember with slot -1):
// its points are read now from the body's skeleton, against the joint the clients hang its model on. No body (another
// skeleton, no slot, g_limbBody 0): it is moved the old way.
void G_LimbBodyStart(gentity_t* part, gentity_t* body, const char* anchor_bone, const int slot, const float* bone_plane)
{
	lbSrc_t src;
	lbBuild_t build;
	lbBody_t* b;
	vec3_t anchor;
	float m[3][3];
	const float scale = body && body->modelScale[2] > 0.0f ? body->modelScale[2] : 1.0f;
	if (!part)
	{
		return;
	}
	LB_Forget(part);
	if (!g_limbBody.integer || !g_limbPhysics.integer || !body || !body->client || !body->ghoul2 || !trap->G2API_HaveWeGhoul2Models(body->ghoul2))
	{
		return;
	}
	if (!anchor_bone)
	{
		anchor_bone = LB_LimbAnchor(body, part->s.modelGhoul2);
	}
	if (slot < 0 && body->client->NPC_class == CLASS_PROTOCOL)
	{
		return; // (the protocol droid's halves play their own animation: the clients draw them rigid)
	}
	memset(&src, 0, sizeof src);
	src.body = body;
	VectorCopy(body->client->ps.origin, src.origin);
	VectorSet(src.angles, 0.0f, body->client->ps.viewangles[YAW], 0.0f);
	if (slot < 0 && BG_AnimSetIsHumanoid(body->localAnimIndex))
	{
		// (the clients take these turns off the body before they copy it for a classic limb: cg_ents.c)
		static const char* const straight[] = { "model_root", "pelvis", "thoracic", "upper_lumbar", "lower_lumbar" };
		for (int i = 0; i < (int)ARRAY_LEN(straight); i++)
		{
			trap->G2API_SetBoneAngles(body->ghoul2, 0, straight[i], vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z,
				NULL, 0, level.time);
		}
		trap->G2API_SetBoneAngles(body->ghoul2, 0, "cranium", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_Z, NEGATIVE_Y, POSITIVE_X, NULL, 0,
			level.time);
	}
	memset(&build, 0, sizeof build);
	if (!LB_BonePos(&src, anchor_bone, anchor))
	{
		return;
	}
	if (slot >= 0)
	{
		const int gone_count = body->saberSliceCount < 0 ? 0 : body->saberSliceCount > 4 ? 4 : body->saberSliceCount;
		if (!LB_BuildSlice(&src, slot, bone_plane, body->saberSliceGoneSlot, body->saberSliceGonePlane, gone_count, scale, &build))
		{
			return;
		}
	}
	else if (!LB_BuildLimb(&src, part->s.modelGhoul2, scale, &build))
	{
		return;
	}
	// in the model's space: the anchor's joint is its origin
	LB_AnglesMatrix(src.angles, m);
	for (int i = 0; i < build.count; i++)
	{
		vec3_t d;
		VectorSubtract(build.pos[i], anchor, d);
		LB_TurnBack(m, d, build.pos[i]);
	}
	if (!(b = LB_Alloc(part)))
	{
		return;
	}
	LB_Wire(b, &build);
	// it starts as it stood on the body (a classic limb had the body's pitch)
	VectorCopy(src.angles, part->r.currentAngles);
	VectorCopy(src.angles, part->s.apos.trBase);
	VectorClear(part->s.apos.trDelta);
	part->s.apos.trType = TR_STATIONARY;
	part->physicsObject = qfalse; // (G_RunItem would move it by its trajectory: the body moves it)
}

// ---------------------------------------------------------------- the run (single player's LimbBody_*)
static void LB_Match(lbBody_t* b)
{
	vec3_t centre = { 0 };
	float total = 0.0f, a[3][3] = { { 0 } }, m[3][3];
	for (int i = 0; i < b->count; i++)
	{
		if (b->parent[i] < 0)
		{
			VectorMA(centre, b->mass[i], b->pos[i], centre);
			total += b->mass[i];
		}
	}
	VectorScale(centre, 1.0f / total, centre);
	for (int i = 0; i < b->count; i++)
	{
		vec3_t d;
		if (b->parent[i] >= 0)
		{
			continue; // it hangs (LB_Sticks)
		}
		VectorSubtract(b->pos[i], centre, d);
		for (int r = 0; r < 3; r++)
		{
			for (int c = 0; c < 3; c++)
			{
				a[r][c] += b->mass[i] * d[r] * b->rest[i][c];
			}
		}
	}
	for (int iter = 0; iter < 4; iter++)
	{
		vec3_t omega = { 0 };
		float dots = 0.0f, angle, half, s, len;
		float dq[4], nq[4];
		const float* q = b->quat;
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
		dq[0] = cosf(half); dq[1] = omega[0] * s; dq[2] = omega[1] * s; dq[3] = omega[2] * s;
		nq[0] = dq[0] * q[0] - dq[1] * q[1] - dq[2] * q[2] - dq[3] * q[3];
		nq[1] = dq[0] * q[1] + dq[1] * q[0] + dq[2] * q[3] - dq[3] * q[2];
		nq[2] = dq[0] * q[2] - dq[1] * q[3] + dq[2] * q[0] + dq[3] * q[1];
		nq[3] = dq[0] * q[3] + dq[1] * q[2] - dq[2] * q[1] + dq[3] * q[0];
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
			vec3_t turned;
			LB_Turn(m, b->rest[i], turned);
			VectorAdd(centre, turned, b->pos[i]);
		}
	}
}

// a joint of the trunk gives only so far (single player LimbBody_SpineLimit)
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
	cos_in = (before * before + stick * stick - b->fold[i] * b->fold[i]) / (2.0f * before * stick);
	cos_in = cos_in < -1.0f ? -1.0f : cos_in > 1.0f ? 1.0f : cos_in;
	most = (float)M_PI - acosf(cos_in);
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

// the points that hang: each at its stick's length from its parent, and no nearer to the point before the parent than a
// joint can fold (single player LimbBody_Sticks)
static void LB_Sticks(lbBody_t* b)
{
	for (int i = 0; i < b->count; i++)
	{
		const int p = b->parent[i];
		vec3_t d;
		float len, parent_mass, mine, off;
		int g;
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
		parent_mass = b->parent[p] < 0 ? b->rootMass : b->mass[p];
		mine = parent_mass / (parent_mass + b->mass[i]);
		off = (len - b->length[i]) / len;
		VectorMA(b->pos[i], -off * mine, d, b->pos[i]);
		VectorMA(b->pos[p], off * (1.0f - mine), d, b->pos[p]);
		g = b->grand[i];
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

static void LB_Trace(trace_t* tr, const gentity_t* ent, const vec3_t start, const float r, const vec3_t end)
{
	const vec3_t mins = { -r, -r, -r }, maxs = { r, r, r };
	trap->Trace(tr, start, mins, maxs, end, ent->s.number, ent->clipmask, qfalse, 0, 0);
}

// a point that sits in the world (a door closed on it, a lift came up under it): to the nearest free spot, upwards first
static qboolean LB_Unstick(const gentity_t* ent, vec3_t point, const float radius)
{
	static const float way[9][3] = { { 0, 0, 1 },{ 1, 0, 0 },{ -1, 0, 0 },{ 0, 1, 0 },{ 0, -1, 0 },
		{ 0.7f, 0.7f, 0 },{ 0.7f, -0.7f, 0 },{ -0.7f, 0.7f, 0 },{ -0.7f, -0.7f, 0 } };
	for (int far_out = 0; far_out <= 20; far_out += 4)
	{
		for (int w = 0; w < (far_out ? 9 : 1); w++)
		{
			trace_t tr;
			vec3_t at;
			VectorMA(point, (float)far_out, way[w], at);
			LB_Trace(&tr, ent, at, radius, at);
			if (!tr.startsolid && !tr.allsolid)
			{
				VectorCopy(at, point);
				return qtrue;
			}
		}
	}
	return qfalse;
}

// one step of 'h' seconds (single player LimbBody_Substep, without the grip: the server leads a held part as before).
// Returns the hardest hit of a point into the world (units/s), 'hit_at' / 'hit_normal' = where.
static float LB_Substep(const gentity_t* ent, lbBody_t* b, const float h, vec3_t hit_at, vec3_t hit_normal)
{
	vec3_t prev[LB_POINTS], want[LB_POINTS], aim[LB_POINTS], normal[LB_POINTS];
	qboolean hit[LB_POINTS];
	const float gravity = g_gravity.value;
	float hardest = 0.0f, all_mass = 0.0f, held_mass = 0.0f, share;
	memset(hit, 0, sizeof hit);
	memset(normal, 0, sizeof normal);
	memset(aim, 0, sizeof aim);
	for (int i = 0; i < b->count; i++)
	{
		VectorCopy(b->pos[i], prev[i]);
		VectorSubtract(b->pos[i], b->old[i], want[i]);
		if (b->wet)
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
		LB_Match(b);
		if (b->limp)
		{
			LB_Sticks(b);
		}
		for (int i = 0; i < b->count; i++)
		{
			const float r = b->radius[i];
			trace_t tr;
			VectorSubtract(b->pos[i], prev[i], aim[i]); // the way the part's shape wants this point to go
			LB_Trace(&tr, ent, prev[i], r, b->pos[i]);
			// (in it: only if its top is near - a lift come up under it, not a door that closes on it)
			if (tr.entityNum < ENTITYNUM_WORLD && (tr.startsolid ? g_entities[tr.entityNum].r.absmax[2] < prev[i][2] + 24.0f
				: tr.fraction < 1.0f && tr.plane.normal[2] > 0.5f))
			{
				b->under = tr.entityNum;
			}
			if (tr.startsolid || tr.allsolid)
			{
				// it sat in the world already: out of it, and from there (no way out: it holds the part there)
				vec3_t out;
				VectorCopy(prev[i], out);
				VectorCopy(LB_Unstick(ent, out, r) ? out : prev[i], b->pos[i]);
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
				LB_Trace(&slide, ent, tr.endpos, r, slide_to);
				VectorCopy(slide.startsolid || slide.allsolid ? tr.endpos : slide.endpos, b->pos[i]);
				VectorCopy(tr.plane.normal, normal[i]);
				hit[i] = qtrue;
			}
		}
	}
	if (b->limp)
	{
		// the sticks at their length to the end, as far as the world lets each hanging point
		for (int i = 0; i < b->count; i++)
		{
			const int p = b->parent[i];
			vec3_t d, to;
			float len;
			trace_t tr;
			if (p < 0)
			{
				continue;
			}
			VectorSubtract(b->pos[i], b->pos[p], d);
			len = VectorNormalize(d);
			if (len < 0.01f || fabsf(len - b->length[i]) < 0.05f)
			{
				continue;
			}
			VectorMA(b->pos[p], b->length[i], d, to);
			LB_Trace(&tr, ent, b->pos[i], b->radius[i], to);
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
		// the trunk's joints once more: no further bent than a spine gives
		for (int k = 0; k < 2; k++)
		{
			const int i = k == 0 ? b->spineA : b->spineB;
			vec3_t to;
			trace_t tr;
			if (i < 0 || b->grand[i] < 0 || !LB_SpineLimit(b, i, to))
			{
				continue;
			}
			LB_Trace(&tr, ent, b->pos[i], b->radius[i], to);
			if (!tr.startsolid && !tr.allsolid)
			{
				VectorCopy(tr.endpos, b->pos[i]);
			}
		}
	}
	// what each point takes into the next step. The points that touch carry the whole part: each presses as much harder
	// as they are few.
	for (int i = 0; i < b->count; i++)
	{
		all_mass += b->mass[i];
		held_mass += hit[i] ? b->mass[i] : 0.0f;
	}
	share = held_mass > 0.0f ? (all_mass / held_mass > 6.0f ? 6.0f : all_mass / held_mass) : 1.0f;
	b->touching = qfalse;
	for (int i = 0; i < b->count; i++)
	{
		float into, along_len, bounce;
		vec3_t along, next;
		if (!hit[i])
		{
			VectorCopy(prev[i], b->old[i]);
			continue;
		}
		b->touching = qtrue;
		into = -DotProduct(want[i], normal[i]);
		VectorMA(aim[i], -DotProduct(aim[i], normal[i]), normal[i], along); // its way along the surface
		along_len = VectorLength(along);
		if (into > 0.0f && along_len > 0.0f)
		{
			const float left = along_len - LB_FRICTION * (1.0f + LB_RESTITUTION) * into * share;
			VectorScale(along, left > 0.0f ? left / along_len : 0.0f, along);
		}
		bounce = into > 4.0f * gravity * h * h ? into * LB_RESTITUTION : 0.0f; // (its own weight alone is not a bounce)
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

static void LB_RootCentre(const lbBody_t* b, const vec3_t* points, vec3_t centre)
{
	float total = 0.0f;
	VectorClear(centre);
	for (int i = 0; i < b->count; i++)
	{
		if (b->parent[i] < 0)
		{
			VectorMA(centre, b->mass[i], points[i], centre);
			total += b->mass[i];
		}
	}
	VectorScale(centre, 1.0f / (total > 0.0f ? total : 1.0f), centre);
}

// The entity's origin and angles out of the points: the model's frame (the root's turn; its origin where the anchor's
// joint is). Sent as the way from the last think to this one, starting now: the clients draw it one think late, and
// smoothly (single player's trajectory starts a think back: its client reads the game's own entity, which is ahead).
static void LB_Out(gentity_t* ent, lbBody_t* b)
{
	const float per_second = 1000.0f / (float)LB_THINK_MS;
	float m[3][3];
	vec3_t centre, centre_old, turned, origin, angles;
	LB_RootCentre(b, (const vec3_t*)b->pos, centre);
	LB_RootCentre(b, (const vec3_t*)b->old, centre_old);
	LB_QuatMatrix(b->quat, m);
	for (int i = 0; i < b->count; i++)
	{
		vec3_t off;
		VectorSubtract(b->pos[i], centre, off);
		LB_TurnBack(m, off, b->conf[i]);
	}
	LB_Turn(m, b->centre, turned);
	VectorSubtract(centre, turned, origin);
	LB_MatrixAngles(m, angles);

	// (drawn one think late, but the lift it lies on is not: as far ahead as that goes until then)
	VectorAdd(b->drawOrg, b->rideLead, ent->s.pos.trBase);
	VectorClear(b->rideLead);
	if (b->rideEnt != ENTITYNUM_NONE && g_entities[b->rideEnt].inuse && g_entities[b->rideEnt].r.bmodel)
	{
		vec3_t then;
		BG_EvaluateTrajectory(&g_entities[b->rideEnt].s.pos, level.time + LB_THINK_MS, then);
		VectorSubtract(then, b->rideOrg, b->rideLead);
	}
	VectorAdd(origin, b->rideLead, ent->s.pos.trDelta);
	VectorSubtract(ent->s.pos.trDelta, ent->s.pos.trBase, ent->s.pos.trDelta);
	VectorScale(ent->s.pos.trDelta, per_second, ent->s.pos.trDelta);
	ent->s.pos.trTime = level.time;
	ent->s.pos.trDuration = LB_THINK_MS;
	ent->s.pos.trType = TR_LINEAR_STOP;
	VectorCopy(b->drawAng, ent->s.apos.trBase);
	for (int i = 0; i < 3; i++)
	{
		ent->s.apos.trDelta[i] = AngleNormalize180(angles[i] - b->drawAng[i]) * per_second;
	}
	ent->s.apos.trTime = level.time;
	ent->s.apos.trDuration = LB_THINK_MS;
	ent->s.apos.trType = TR_LINEAR_STOP;
	VectorCopy(origin, b->drawOrg);
	VectorCopy(angles, b->drawAng);
	VectorCopy(origin, ent->r.currentOrigin);
	VectorCopy(angles, ent->r.currentAngles);
	// its speed, for whatever gives it more (G_LimbKickMP adds to it) and for the old code if it is switched off
	VectorSubtract(centre, centre_old, b->vel);
	VectorScale(b->vel, 1.0f / LB_STEP, b->vel);
	VectorCopy(b->vel, ent->epVelocity);
	trap->LinkEntity((sharedEntity_t*)ent);
}

// Where the thing 'num' is now: a mover by its trajectory (its own think may come after the part's). qfalse: it is gone.
static qboolean LB_RideAt(const int num, vec3_t at)
{
	if (num < MAX_CLIENTS || num >= ENTITYNUM_WORLD || !g_entities[num].inuse)
	{
		return qfalse;
	}
	VectorCopy(g_entities[num].r.currentOrigin, at);
	if (g_entities[num].r.bmodel)
	{
		BG_EvaluateTrajectory(&g_entities[num].s.pos, level.time, at);
	}
	return qtrue;
}

// Does what it lies on stand where it stood?
static qboolean LB_RideStill(const lbBody_t* b)
{
	vec3_t at;
	return LB_RideAt(b->rideEnt, at) && VectorCompare(at, b->rideOrg) ? qtrue : qfalse;
}

// A part goes along with the lift it lies on (2026-12-22), as a player and a crate do. It looked under itself twice a
// second only: a lift went through it in that time, and the part lay in the shaft. A crate under it lifts it; to the
// side it is pulled away from under it. (As single player LimbBody_Ride)
static void LB_Ride(lbBody_t* b)
{
	vec3_t at, way;
	float far_gone;
	if (!LB_RideAt(b->rideEnt, at))
	{
		b->rideEnt = ENTITYNUM_NONE;
		return;
	}
	VectorSubtract(at, b->rideOrg, way);
	VectorCopy(at, b->rideOrg);
	if (!g_entities[b->rideEnt].r.bmodel)
	{
		VectorSet(way, 0.0f, 0.0f, way[2] > 0.0f ? way[2] : 0.0f);
	}
	far_gone = VectorLength(way);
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

static void LB_Sleep(gentity_t* ent, lbBody_t* b, const int ground)
{
	b->awake = qfalse;
	VectorClear(b->rideLead);
	b->restSince = 0;
	b->lookTime = level.time + 500;
	VectorClear(b->vel);
	G_SetOrigin(ent, b->drawOrg);
	VectorCopy(b->drawAng, ent->r.currentAngles);
	VectorCopy(b->drawAng, ent->s.apos.trBase);
	VectorClear(ent->s.apos.trDelta);
	ent->s.apos.trTime = level.time;
	ent->s.apos.trDuration = 0;
	ent->s.apos.trType = TR_STATIONARY;
	VectorClear(ent->epVelocity);
	// (it lies: the old code's marks, for a foot that kicks it and a blade that sweeps it - g_combat.c)
	ent->genericValue7 = level.time + 100;
	ent->genericValue8 = 0;
	ent->s.groundEntityNum = ground;
	trap->LinkEntity((sharedEntity_t*)ent);
}

// the points where the entity is now, going with 'velocity' and turning with 'spin' (radians/s about a world axis)
static void LB_Place(gentity_t* ent, lbBody_t* b, const vec3_t origin, const vec3_t angles, const vec3_t velocity, const vec3_t spin)
{
	float m[3][3];
	vec3_t centre, anchor, turned;
	trace_t tr;
	LB_AnglesMatrix(angles, m);
	LB_MatrixQuat(m, b->quat);
	LB_Turn(m, b->centre, turned);
	VectorAdd(origin, turned, centre);
	// the points are led to their places from a spot that is free: the entity's origin, or - if that sits in the world
	// (cut inside a door that then closed) - the nearest free spot on the way from its body or the one who cut it
	VectorCopy(origin, anchor);
	trap->Trace(&tr, origin, NULL, NULL, origin, ent->s.number, ent->clipmask, qfalse, 0, 0);
	if (tr.startsolid || tr.allsolid)
	{
		const int body_num = ent->s.modelIndex >= 0 ? ent->s.modelIndex : ent->s.otherentityNum2;
		const gentity_t* from[2];
		from[0] = body_num >= 0 && body_num < ENTITYNUM_WORLD ? &g_entities[body_num] : NULL;
		from[1] = ent->enemy;
		for (int k = 0; k < 2; k++)
		{
			const gentity_t* who = from[k];
			if (!who || !who->inuse || Distance(who->r.currentOrigin, origin) > 400.0f)
			{
				continue;
			}
			trap->Trace(&tr, who->r.currentOrigin, NULL, NULL, origin, who->s.number, ent->clipmask, qfalse, 0, 0);
			if (!tr.startsolid && !tr.allsolid && tr.fraction < 1.0f)
			{
				VectorMA(tr.endpos, 4.0f, tr.plane.normal, anchor);
				break;
			}
		}
	}
	for (int i = 0; i < b->count; i++)
	{
		const float r = b->radius[i];
		vec3_t arm, around, v;
		LB_Turn(m, b->conf[i], arm);
		VectorAdd(centre, arm, b->pos[i]);
		// every point starts in free space: from the anchor towards its place, as far as it gets
		LB_Trace(&tr, ent, anchor, r, b->pos[i]);
		if (tr.startsolid || tr.allsolid)
		{
			trap->Trace(&tr, anchor, NULL, NULL, b->pos[i], ent->s.number, ent->clipmask, qfalse, 0, 0);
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
			LB_Unstick(ent, b->pos[i], r);
		}
		else
		{
			VectorCopy(tr.endpos, b->pos[i]);
		}
		CrossProduct(spin, arm, around);
		VectorAdd(velocity, around, v);
		VectorMA(b->pos[i], -LB_STEP, v, b->old[i]);
	}
	VectorCopy(origin, b->drawOrg);
	VectorCopy(angles, b->drawAng);
	VectorCopy(velocity, b->vel);
	b->placed = qtrue;
	b->awake = qtrue;
	b->rideEnt = ENTITYNUM_NONE;
	VectorClear(b->rideLead);
	b->going = qfalse;
	b->touching = qfalse;
	b->restSince = 0;
	b->wakeTime = level.time;
	b->airTime = level.time;
	// drawn where it is until its first step
	VectorCopy(origin, ent->r.currentOrigin);
	VectorCopy(angles, ent->r.currentAngles);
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
	ent->physicsObject = qfalse;
	ent->genericValue7 = 0;
	ent->genericValue8 = 0;
	ent->s.groundEntityNum = ENTITYNUM_NONE;
	trap->LinkEntity((sharedEntity_t*)ent);
}

// set going (just cut off; let go by the grip; kicked or pushed while it lay): from where it is, with the entity's
// epVelocity, tumbling by its speed and over the way it is thrown (single player LimbBody_Launch)
static void LB_Launch(gentity_t* ent, lbBody_t* b)
{
	vec3_t velocity, spin;
	float speed, along;
	VectorScale(ent->epVelocity, ent->genericValue6 ? 1.0f : 2.0f, velocity); // (just cut: still in ExPhys' units)
	ent->genericValue6 = 1;
	speed = VectorLength(velocity);
	if (!b->placed && speed < 120.0f)
	{
		speed = 120.0f; // (just cut off: a tumble at least as the old code's)
	}
	VectorSet(spin, Q_flrand(-1.0f, 1.0f), Q_flrand(-1.0f, 1.0f), Q_flrand(-1.0f, 1.0f));
	VectorScale(spin, DEG2RAD(speed * 0.6f > 480.0f ? 480.0f : speed * 0.6f), spin);
	along = sqrtf(velocity[0] * velocity[0] + velocity[1] * velocity[1]);
	if (along > 150.0f)
	{
		const float over = DEG2RAD(along * 0.5f > 360.0f ? 360.0f : along * 0.5f);
		spin[0] += -velocity[1] / along * over; // about the axis to the left of its way: its top goes first
		spin[1] += velocity[0] / along * over;
	}
	LB_Place(ent, b, ent->r.currentOrigin, b->placed ? b->drawAng : ent->r.currentAngles, velocity, spin);
}

// switched off (g_limbBody 0, g_limbPhysics 0): the old code goes on from where it is, as it went
static void LB_HandBack(gentity_t* ent, lbBody_t* b)
{
	if (b->placed)
	{
		VectorCopy(b->drawAng, ent->r.currentAngles);
		G_SetOrigin(ent, ent->r.currentOrigin);
		VectorCopy(b->drawAng, ent->s.apos.trBase);
		VectorClear(ent->s.apos.trDelta);
		ent->s.apos.trTime = level.time;
		ent->s.apos.trType = TR_STATIONARY;
		VectorCopy(b->awake ? b->vel : vec3_origin, ent->epVelocity);
		ent->genericValue6 = 1;
		ent->genericValue7 = b->awake ? 0 : level.time + 100;
		ent->genericValue8 = 0;
		ent->genericValue10 = level.time;
	}
	ent->physicsObject = qtrue;
	LB_Forget(ent);
}

// is the part a body (g_combat.c: a slice piece's push gives it no turn of the old code's)
qboolean G_LimbBodyHas(const gentity_t* ent)
{
	return g_limbBody.integer && g_limbPhysics.integer && LB_Of(ent) ? qtrue : qfalse;
}
// DH 2026-12-15 (as single player g_limbbody.h G_LimbBodyPoints, g_gripCutBodies): where the points of the part's body are
// now, for Force Grip's and Force Grasp's search near the aim (w_force.c WP_GripFindNearMP) - a part is found wherever on
// it he aims, not only at its cut end. 0: not a body, or one that has been moved since its last think (held: it is where
// the grip has it, and the points are not).
int G_LimbBodyPointsMP(const gentity_t* ent, vec3_t* out, const int most)
{
	const lbBody_t* b = g_limbBody.integer && g_limbPhysics.integer ? LB_Of(ent) : NULL;
	int n = 0;
	if (!b || !b->placed || !VectorCompare(ent->r.currentOrigin, b->drawOrg))
	{
		return 0;
	}
	for (int i = 0; i < b->count && n < most; i++)
	{
		VectorCopy(b->pos[i], out[n]);
		n++;
	}
	return n;
}

// the old code's hooks have given the part a speed (epVelocity: kicked, pushed, let go). qtrue: the body takes it at its
// next think - a body that flies gets the change of its speed, one that lies is set going.
qboolean G_LimbBodyGoing(gentity_t* ent)
{
	lbBody_t* b = g_limbBody.integer && g_limbPhysics.integer ? LB_Of(ent) : NULL;
	if (!b)
	{
		return qfalse;
	}
	b->going = qtrue;
	return qtrue;
}

// A part's think as a body (g_combat.c LimbThink, every 50 ms while it is not held). qtrue: done - the caller makes the
// thud of 'hardest' (units/s) at 'hit_at'. qfalse: no body, the old code moves it. A part that falls out of the world is
// freed here (its think is G_FreeEntity then).
qboolean G_LimbBodyThink(gentity_t* ent, float* hardest_out, vec3_t hit_at, vec3_t hit_normal)
{
	lbBody_t* b = LB_Of(ent);
	vec3_t at = { 0 }, normal = { 0 };
	float hardest = 0.0f, fastest = 0.0f;
	qboolean touched = qfalse;
	*hardest_out = 0.0f;
	if (!b)
	{
		return qfalse;
	}
	if (!g_limbBody.integer || !g_limbPhysics.integer)
	{
		LB_HandBack(ent, b);
		return qfalse;
	}
	if (!b->placed || (b->awake && ent->s.pos.trType != TR_LINEAR_STOP))
	{
		// just cut off, or let go by the grip (which moved it without the body)
		LB_Launch(ent, b);
		return qtrue; // its first step at its next think
	}
	if (!b->awake)
	{
		// it lies
		if (b->going || !VectorCompare(ent->r.currentOrigin, b->drawOrg))
		{
			LB_Launch(ent, b); // kicked, pushed, or moved by the grip
			return qtrue;
		}
		const qboolean moved = b->rideEnt != ENTITYNUM_NONE && !LB_RideStill(b) ? qtrue : qfalse;
		if (!moved && level.time < b->lookTime)
		{
			return qtrue;
		}
		// is anything under it still, and does that stand still?
		{
			float m[3][3];
			vec3_t centre, turned;
			qboolean held = qfalse, rides = qfalse;
			b->lookTime = level.time + 500;
			LB_QuatMatrix(b->quat, m);
			LB_Turn(m, b->centre, turned);
			VectorAdd(b->drawOrg, turned, centre);
			for (int i = 0; i < b->count && !rides && !moved; i++)
			{
				vec3_t point, below;
				trace_t tr;
				LB_Turn(m, b->conf[i], turned);
				VectorAdd(centre, turned, point);
				VectorCopy(point, below);
				below[2] -= 4.0f;
				LB_Trace(&tr, ent, point, b->radius[i], below);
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
				return qtrue;
			}
		}
		// its floor has gone or moves: its points are still right - they only stand still
		for (int i = 0; i < b->count; i++)
		{
			VectorCopy(b->pos[i], b->old[i]);
		}
		b->awake = qtrue;
		b->restSince = 0;
		b->wakeTime = level.time;
		b->airTime = level.time;
		ent->genericValue7 = 0;
		ent->s.groundEntityNum = ENTITYNUM_NONE;
	}
	else if (b->going)
	{
		// a kick while it flies: the change of its speed, to every point
		vec3_t add;
		VectorSubtract(ent->epVelocity, b->vel, add);
		for (int i = 0; i < b->count; i++)
		{
			VectorMA(b->old[i], -LB_STEP, add, b->old[i]);
		}
		b->going = qfalse;
		b->restSince = 0;
		b->wakeTime = level.time;
	}

	// water: by its centre, once per think
	{
		vec3_t centre = { 0 };
		for (int i = 0; i < b->count; i++)
		{
			VectorMA(centre, 1.0f / (float)b->count, b->pos[i], centre);
		}
		b->wet = trap->PointContents(centre, ent->s.number) & MASK_WATER ? qtrue : qfalse;
	}
	LB_Ride(b);
	b->under = ENTITYNUM_NONE;
	for (int step = 0; step < 2; step++)
	{
		vec3_t step_at = { 0 }, step_normal = { 0 };
		const float into = LB_Substep(ent, b, LB_STEP, step_at, step_normal);
		touched = b->touching ? qtrue : touched;
		if (into > hardest)
		{
			hardest = into;
			VectorCopy(step_at, at);
			VectorCopy(step_normal, normal);
		}
	}
	b->touching = touched;
	if (b->under != b->rideEnt)
	{
		b->rideEnt = LB_RideAt(b->under, b->rideOrg) ? b->under : ENTITYNUM_NONE;
	}
	LB_Out(ent, b);
	*hardest_out = hardest;
	VectorCopy(at, hit_at);
	VectorCopy(normal, hit_normal);
	ent->genericValue8 = touched ? 1 : 0; // (it slides: a blade sweeps it along - g_combat.c)

	// does it lie?
	for (int i = 0; i < b->count; i++)
	{
		const float way = Distance(b->pos[i], b->old[i]) / LB_STEP;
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
			// A part that has come down on its end stands there - nothing in the step tips it. If it stands steeply, its
			// top gets a small push to one side, once as it comes to rest.
			int top = 0, bottom = 0;
			float longest = 0.0f;
			b->restSince = level.time;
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
				const float way = Q_flrand(0.0f, 2.0f * (float)M_PI);
				const vec3_t push = { cosf(way) * 70.0f, sinf(way) * 70.0f, 0.0f };
				VectorMA(b->old[top], -LB_STEP, push, b->old[top]);
				b->restSince = 0;
			}
		}
	}
	else
	{
		b->restSince = 0;
	}
	if ((b->restSince && level.time - b->restSince >= 250) || level.time - b->wakeTime > 15000)
	{
		LB_Sleep(ent, b, ENTITYNUM_WORLD);
		return qtrue;
	}
	if (!b->wet && level.time - b->airTime > 10000)
	{
		// ten seconds of fall: out of the world
		ent->think = G_FreeEntity;
		ent->nextthink = level.time;
	}
	return qtrue;
}