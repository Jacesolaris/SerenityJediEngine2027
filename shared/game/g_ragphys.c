/*
===========================================================================
Ragdolls of the physics world (DH 2026-12-11: "ich will das das Ragdoll und die Boxen realistisch reagieren aufeinander",
"ich wuerde gerne auf das neue und moderne umstellen")

A body that becomes a ragdoll (G_RagDoll, g_main.cpp) is made into the limbs of md_ragbody.h - bodies of the same physics
world as the crates (md_physics, g_things.cpp, g_thingPhysics 2) - as its bones stand at that moment. From then on the
physics moves it: it falls and folds as a body does, a crate lands on it and lies there, it slides down a slope, a hand
that drags it leads it by that hand. Each game frame (after the world's step) the game reads where its limbs are; the
cgame turns the model's bones to them each time it draws the body (G_JoltRagDraw) and puts the model where its hips are.
The old ragdoll of the engine is kept for what this one does not take: a body in water, one of a skeleton that is not the
_humanoid's, and any beyond the physics' 64 ragdolls. g_joltRag 0: the old ragdoll for all, as before.
===========================================================================
*/
#include "game/shr_names.h"

/*
===========================================================================
Ragdolls of the physics world in MP (DH 2026-12-12: "mach mit MP weiter bis es in beiden geht"; as single player
g_ragphys.cpp)

An NPC whose body falls as a ragdoll - knocked down by a heavy thing or any knockdown (G_RagFallStart, g_combat.c), dead
as his death animation ends - is made into the limbs of md_ragbody.h in the server's physics world (md_physics,
g_things.c, g_thingPhysics 2) as its bones stand on the server. From then on the physics moves it: the crates meet its
limbs, lie on them, are slowed by them; it falls and folds as a body does. The clients draw it as its pose entity says
(bg_joltpose.h, cgame cg_joltrag.c) - not each a ragdoll of his own, which the server never saw: a crate stood in the
air over a body that lay elsewhere. The server's own model is turned so too (IKS_BONE_MATRIX): a blade, a shot meets the
limbs where they lie.
A player's body (bots too) is one when his death animation ends, as an NPC's; when he respawns, his body is left behind
as another entity (g_client.c CopyToBodyQue) and its ragdoll goes on as that entity's (G_JoltRagToBody) - it lies on as
it lay. The engine's ragdoll of the clients is kept for what this one does not take: a body in water, one of a skeleton
that is not the _humanoid's, one in a creature's hand, and any beyond the physics' 64 ragdolls. g_joltRag 0: the old
ragdoll for all, as before.
===========================================================================
*/
#include "game/g_local.h"
#ifdef SP_GAME
#include "game/g_functions.h"
#include "cgame/cg_local.h"
#include "ghoul2/ghoul2_gore.h"
#else
#include "game/g_things.h"
#include "ghoul2/G2.h"
#include "rd-common/tr_types.h" // the saber slices' cut slots (SABERSLICE_BONE_*)
#include "game/bg_sliceowned.h" // ... and their owners
#include "game/bg_joltpose.h"
#endif
#include "game/md_physics.h"
#include "game/md_ragbody.h"

#ifdef SP_GAME
extern qboolean G_ThingsJoltOn(); // g_things.cpp: the physics world runs (g_thingPhysics 2, the map read)
extern qboolean G_ThingsJoltPending(); // g_things.cpp: g_thingPhysics 2, the map not read yet (the first frame of a map, a load)
extern qboolean G_RagHeldUp(const gentity_t* ent); // g_main.cpp: held up by a Force grip / grasp
extern int G_RagGoneEffectors(const gentity_t* ent); // g_main.cpp: the ragdoll points beyond its cuts

static cvar_t* g_joltRag = nullptr;
static cvar_t* g_joltRagDying = nullptr;
static cvar_t* g_joltRagKnock = nullptr;
static cvar_t* g_joltRagKnockRest = nullptr;

extern qboolean G_RagFalling(const gentity_t* ent); // g_main.cpp: knocked down, alive, a ragdoll till he gets up

enum joltRagState_t
{
	JRAG_NONE, // not one (yet)
	JRAG_ON, // the physics' ragdoll
	JRAG_OLD // not one it can make: the engine's ragdoll
};

struct joltRag_t
{
#else
extern qboolean PM_InKnockDown(const playerState_t* ps);
extern qboolean G_SaberSliceCutModes(const gentity_t* ent, int cut, const char* const* bones, int count, signed char* modes); // g_combat.c

typedef enum
{
	JRAG_NONE, // not one (yet)
	JRAG_WAIT, // dead, his death animation runs: one when it ends (the clients make no ragdoll of their own for him)
	JRAG_ON, // the physics' ragdoll
	JRAG_OLD // not one it can make: the clients' ragdoll
} joltRagState_t;

typedef struct joltRag_s
{
#endif
	joltRagState_t state;
	int stamp; // the entity's 'freetime' when it was made: the same through one life of the entity number
	int made; // level.time
	int bolt[MDR_BONES];
	float bone0[MDR_TURNED][3][3]; // each turned bone's axes in the world as it was made
	float pelvisOff[3]; // the pelvis bone from the hips' middle, as made
#ifdef SP_GAME
	float handAt[3]; // the right hand, as made (a dragged body is led by it)
#endif
	float headAt[3]; // the middle of the head, as made
#ifdef SP_GAME
	// the parts after the last two steps: [0] the older
	int time[2];
	float at[2][MDR_PARTS][3];
	float turn[2][MDR_PARTS][4];
#else
	float at[MDR_PARTS][3]; // the parts after the last step
	float turn[MDR_PARTS][4];
#endif
	float offset[3]; // the model is drawn at the pelvis bone - offset (as it was drawn last)
#ifdef SP_GAME
	qboolean haveOffset;
	qboolean drawn; // its bones carry the parts' turns (taken off when it ends)
#else
	qboolean set; // the server's model's bones carry the parts' turns (taken off when it ends)
#endif
	qboolean led; // held up by a grip: its origin is the grip's (pmove moves it there), the head is held at it
	float leadHead[3]; // ... the head from the entity's origin when the grip took it
	int leadPart; // ... the part it is held by: the head, or the highest part of the trunk that is left (JoltRag_LeadPart)
	float holdAt[MDR_PARTS][3]; // the middle of each part, as made (the point a grip holds it by)
#ifdef SP_GAME
	int gone; // the parts cut off (bits)
#endif
	float velSet[3]; // the entity's speed as the physics gave it last (what is more now, a blow added: G_JoltRagBeforeStep)
	int deadSeen; // (not one yet) when he was first seen dead
	int frozen[3]; // the frame the animation of model_root, lower_lumbar, Motion stands at (-1: none) - kept so (JoltRag_KeepFrozen)
	qboolean living; // made for one knocked down, alive (G_RagFall, g_main.cpp) ...
	int diedAt; // ... who has died since: then (his hold fades from what it was)
	float diedHold;
	qboolean struck; // ... knocked down by a heavy thing that goes on into him (G_JoltRagStruck): limp, then as one who lies
	vec3_t boxLo, boxHi; // round its parts' middles (world: G_JoltRagFrame) ...
	qboolean haveBox;
	vec3_t baseMins, baseMaxs; // ... and the box pmove gives the body: the entity's box takes in both (G_JoltRagBox)
	float boxTop; // (the height G_JoltRagBox gave it last)
	qboolean boxSet;
#ifdef SP_GAME
};

static joltRag_t s_jrag[MAX_GENTITIES];

static qboolean JoltRag_Cvars()
{
	if (!g_joltRag)
	{
		g_joltRag = gi.cvar("g_joltRag", "1", CVAR_ARCHIVE);
		// how much a dying body holds itself as it goes down (0 - 1; it fades over g_joltRagDying's tenth of seconds)
		g_joltRagDying = gi.cvar("g_joltRagDying", "0.4", CVAR_ARCHIVE);
		// how much one knocked down, alive, holds himself as he falls - and as he lies, after JRAG_KNOCK_FADE ms (a living
		// body is not a dead one: it keeps some tone, the limbs do not fold as a corpse's)
		g_joltRagKnock = gi.cvar("g_joltRagKnock", "0.35", CVAR_ARCHIVE);
		g_joltRagKnockRest = gi.cvar("g_joltRagKnockRest", "0.12", CVAR_ARCHIVE);
	}
	return g_joltRag->integer ? qtrue : qfalse;
}
#else
	int pose; // its pose entity (0: none)
	float shownYaw; // the yaw the server's model was turned against last (JoltRag_Show)
	qboolean body; // a player's body left behind (G_JoltRagToBody): an entity without client and without a model on the server
	qboolean shown; // (a body: its pose was sent)
	int gone; // the parts cut off (bits): they meet nothing any more (JoltRag_GoneParts)
} joltRag_t;

static joltRag_t s_jrag[MAX_GENTITIES];
static const char* const jragPoseClass = "joltrag_pose";

static qboolean JoltRag_Cvars(void)
{
	return g_joltRag.integer ? qtrue : qfalse;
}
#endif

// ---------------------------------------------------------------------------------------------------------------------
// turns (x y z w)

static void JR_Rotate(const float q[4], const float v[3], float out[3])
{
	const float x = q[0], y = q[1], z = q[2], w = q[3];
	const float tx = 2.0f * (y * v[2] - z * v[1]), ty = 2.0f * (z * v[0] - x * v[2]), tz = 2.0f * (x * v[1] - y * v[0]);
	out[0] = v[0] + w * tx + (y * tz - z * ty);
	out[1] = v[1] + w * ty + (z * tx - x * tz);
	out[2] = v[2] + w * tz + (x * ty - y * tx);
}

#ifdef SP_GAME
static void JR_Between(const float a[4], const float b[4], const float f, float out[4])
{
	float d = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
	const float sign = d < 0.0f ? -1.0f : 1.0f;
	float len = 0.0f;
	for (int i = 0; i < 4; i++)
	{
		out[i] = a[i] * (1.0f - f) + b[i] * sign * f;
		len += out[i] * out[i];
	}
	len = sqrtf(len);
	if (len < 1.0e-6f)
	{
		out[0] = out[1] = out[2] = 0.0f;
		out[3] = 1.0f;
		return;
	}
	for (int i = 0; i < 4; i++)
	{
		out[i] /= len;
	}
}

// ---------------------------------------------------------------------------------------------------------------------

static void JoltRag_Centre(const mdPhysRagPart_t& p, float out[3])
{
	for (int i = 0; i < 3; i++)
	{
		out[i] = p.shape == MDP_RAG_CAPSULE ? 0.5f * (p.a[i] + p.b[i]) : p.a[i];
	}
}

// the bones as they stand at 'time' (drawn at 'origin', turned by 'angles')
static qboolean JoltRag_Read(gentity_t* ent, const joltRag_t& r, const vec3_t angles, const vec3_t origin, const int time, mdrPose_t& pose)
{
	for (int b = 0; b < MDR_BONES; b++)
	{
		mdxaBone_t m = {};
		if (r.bolt[b] < 0 || !gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, r.bolt[b], &m, angles, origin, time, nullptr,
			ent->s.modelScale))
		{
			return qfalse;
		}
		for (int i = 0; i < 3; i++)
		{
			pose.at[b][i] = m.matrix[i][3];
		}
		for (int k = 0; k < 3; k++)
		{
			vec3_t axis = { m.matrix[0][k], m.matrix[1][k], m.matrix[2][k] };
			if (VectorNormalize(axis) < 0.5f)
			{
				return qfalse;
			}
			VectorCopy(axis, pose.axes[b][k]);
		}
	}
	const float* s = ent->s.modelScale;
	pose.scale = s[0] > 0.0f && s[1] > 0.0f && s[2] > 0.0f ? (s[0] + s[1] + s[2]) / 3.0f : 1.0f;
	return qtrue;
}

// is it the _humanoid's skeleton, as md_ragbody.h knows it? Each bone's way to the next one along its own x, the hips' x
// up the spine, their y to the left - else its joints would be made turned the wrong way (another skeleton: the engine's
// ragdoll takes it). Not to the degree: an animation moves a bone off that line (jp_jr16: a death bent the neck 38 degrees
// from the chest's x) - a skeleton of other axes is 90 or 180 degrees off. Not the parts cut off ('gone'): their bones
// are where the engine put them (JoltRag_MendCut).
constexpr float JRAG_HUMAN_ALONG = 0.5f; // the least cosine of a bone's way to the next one against its x (60 degrees)
constexpr float JRAG_HUMAN_ACROSS = 0.8f; // ... of the way across the hips against the pelvis' y

static qboolean JoltRag_LooksHuman(const mdrPose_t& p, const int gone)
{
#else
static void JoltRag_Centre(const mdPhysRagPart_t* p, float out[3])
{
	int i;
	for (i = 0; i < 3; i++)
	{
		out[i] = p->shape == MDP_RAG_CAPSULE ? 0.5f * (p->a[i] + p->b[i]) : p->a[i];
	}
}

// the model's size (1: as made) and how much higher it is drawn for it (cgame CG_Player: 24 units for each 1 more)
static float JoltRag_Scale(const gentity_t* ent)
{
	const float* s = ent->modelScale;
	return s[0] > 0.0f && s[1] > 0.0f && s[2] > 0.0f ? (s[0] + s[1] + s[2]) / 3.0f : 1.0f;
}

static float JoltRag_Lift(const gentity_t* ent)
{
	return ent->modelScale[2] > 0.0f && ent->modelScale[2] != 1.0f ? 24.0f * (ent->modelScale[2] - 1.0f) : 0.0f;
}

// the bones as they stand at 'time' (drawn at 'origin', turned by 'angles'). MP's G2API_GetBoltMatrix gives a bolt's axes
// turned by 90 degrees (its first column is the bone's y turned round, its second the bone's x - "lots of game code is
// written to assume this 90 degree offset thing", rd-vanilla G2_API.cpp): taken back here, they are the bone's own axes as
// in single player, which md_ragbody.h knows
static qboolean JoltRag_Read(gentity_t* ent, const joltRag_t* r, const vec3_t angles, const vec3_t origin, const int time,
	mdrPose_t* pose)
{
	int b, i, k;
	for (b = 0; b < MDR_BONES; b++)
	{
		mdxaBone_t m;
		memset(&m, 0, sizeof m);
		if (r->bolt[b] < 0 || !trap->G2API_GetBoltMatrix(ent->ghoul2, 0, r->bolt[b], &m, angles, origin, time, NULL, ent->modelScale))
		{
			return qfalse;
		}
		for (i = 0; i < 3; i++)
		{
			pose->at[b][i] = m.matrix[i][3];
		}
		for (k = 0; k < 3; k++)
		{
			vec3_t axis;
			if (k == 0)
			{
				VectorSet(axis, m.matrix[0][1], m.matrix[1][1], m.matrix[2][1]); // (x: the bolt's second column)
			}
			else if (k == 1)
			{
				VectorSet(axis, -m.matrix[0][0], -m.matrix[1][0], -m.matrix[2][0]); // (y: its first, turned round)
			}
			else
			{
				VectorSet(axis, m.matrix[0][2], m.matrix[1][2], m.matrix[2][2]);
			}
			if (VectorNormalize(axis) < 0.5f)
			{
				return qfalse;
			}
			VectorCopy(axis, pose->axes[b][k]);
		}
	}
	pose->scale = JoltRag_Scale(ent);
	return qtrue;
}

// is it the _humanoid's skeleton, as md_ragbody.h knows it? (As single player JoltRag_LooksHuman.) Not the parts cut off
// ('gone'): their bones are not looked at (JoltRag_MendCut)
#define JRAG_HUMAN_ALONG 0.5f
#define JRAG_HUMAN_ACROSS 0.8f

static qboolean JoltRag_LooksHuman(const mdrPose_t* p, const int gone)
{
#endif
	// the two bones; the parts they go with (either cut off: not looked at)
	static const int along[][4] = {
		{ MDR_B_PELVIS, MDR_B_LOWER_LUMBAR, MDR_PELVIS, MDR_BELLY },{ MDR_B_THORACIC, MDR_B_CERVICAL, MDR_CHEST, MDR_HEAD },
		{ MDR_B_RHUMERUS, MDR_B_RRADIUS, MDR_UPPERARM_R, MDR_FOREARM_R },{ MDR_B_RRADIUS, MDR_B_RHAND, MDR_FOREARM_R, MDR_FOREARM_R },
		{ MDR_B_LHUMERUS, MDR_B_LRADIUS, MDR_UPPERARM_L, MDR_FOREARM_L },{ MDR_B_LRADIUS, MDR_B_LHAND, MDR_FOREARM_L, MDR_FOREARM_L },
		{ MDR_B_RFEMUR, MDR_B_RTIBIA, MDR_THIGH_R, MDR_SHIN_R },{ MDR_B_RTIBIA, MDR_B_RTALUS, MDR_SHIN_R, MDR_FOOT_R },
		{ MDR_B_LFEMUR, MDR_B_LTIBIA, MDR_THIGH_L, MDR_SHIN_L },{ MDR_B_LTIBIA, MDR_B_LTALUS, MDR_SHIN_L, MDR_FOOT_L } };
#ifdef SP_GAME
	for (const auto& pair : along)
	{
		if (gone & (1 << pair[2] | 1 << pair[3]))
		{
			continue;
		}
		vec3_t way = {};
		VectorSubtract(p.at[pair[1]], p.at[pair[0]], way);
		if (VectorNormalize(way) < 0.5f || DotProduct(way, p.axes[pair[0]][0]) < JRAG_HUMAN_ALONG)
		{
			return qfalse;
		}
	}
	vec3_t across = {};
	VectorSubtract(p.at[MDR_B_LFEMUR], p.at[MDR_B_RFEMUR], across);
	return VectorNormalize(across) > 0.5f && DotProduct(across, p.axes[MDR_B_PELVIS][1]) > JRAG_HUMAN_ACROSS ? qtrue : qfalse;
}

// The bones of a part cut off are not on the body any more (jp_jr17: a dismembered arm's elbow and hand 40 units over
// it - the engine took them along with the limb). The part is a ghost (JoltRag_GoneParts), but the part it hangs on is
// built to its first bone and joined to it there: a stump as a pole into the air. Each such bone is put back in line
// with the bone it hangs on, as far from it as on the other side (that side cut too: as far as on the _humanoid).
static void JoltRag_MendCut(mdrPose_t& p, const int gone)
{
	if (!gone)
	{
		return;
	}
	// the bone, the one it hangs on, the part it goes with, the same bone on the other side, its length on the _humanoid
	// (measured on a stormtrooper, jp_jr18)
	struct mend_t
	{
#else
	vec3_t way, across;
	int i;
	for (i = 0; i < (int)(sizeof along / sizeof along[0]); i++)
	{
		if (gone & (1 << along[i][2] | 1 << along[i][3]))
		{
			continue;
		}
		VectorSubtract(p->at[along[i][1]], p->at[along[i][0]], way);
		if (VectorNormalize(way) < 0.5f || DotProduct(way, p->axes[along[i][0]][0]) < JRAG_HUMAN_ALONG)
		{
			return qfalse;
		}
	}
	VectorSubtract(p->at[MDR_B_LFEMUR], p->at[MDR_B_RFEMUR], across);
	return VectorNormalize(across) > 0.5f && DotProduct(across, p->axes[MDR_B_PELVIS][1]) > JRAG_HUMAN_ACROSS ? qtrue : qfalse;
}

// The bones of a part cut off (as single player JoltRag_MendCut): the part is a ghost, but the part it hangs on is built
// to its first bone - wherever the animation or the cut left that bone, the stump would stand out to it as a pole. Each
// such bone is put back in line with the bone it hangs on, as far from it as on the other side (that side cut too: as
// far as on the _humanoid).
static void JoltRag_MendCut(mdrPose_t* p, const int gone)
{
	// the bone, the one it hangs on, the part it goes with, the same bone on the other side and the one it hangs on, its
	// length on the _humanoid (measured on a stormtrooper, single player jp_jr18)
	static const struct
	{
#endif
		int bone, from, part, mirror, mirrorFrom;
		float length;
#ifdef SP_GAME
	};
	static const mend_t chain[] = {
#else
	} chain[] = {
#endif
		{ MDR_B_UPPER_LUMBAR, MDR_B_LOWER_LUMBAR, MDR_CHEST, -1, -1, 5.1f },
		{ MDR_B_THORACIC, MDR_B_UPPER_LUMBAR, MDR_CHEST, -1, -1, 5.1f },
		{ MDR_B_CERVICAL, MDR_B_THORACIC, MDR_HEAD, -1, -1, 5.1f },
		{ MDR_B_CRANIUM, MDR_B_CERVICAL, MDR_HEAD, -1, -1, 2.9f },
		{ MDR_B_CEYEBROW, MDR_B_CRANIUM, MDR_HEAD, -1, -1, 5.3f },
		{ MDR_B_RRADIUS, MDR_B_RHUMERUS, MDR_FOREARM_R, MDR_B_LRADIUS, MDR_B_LHUMERUS, 10.9f },
		{ MDR_B_RHAND, MDR_B_RRADIUS, MDR_FOREARM_R, MDR_B_LHAND, MDR_B_LRADIUS, 8.7f },
		{ MDR_B_LRADIUS, MDR_B_LHUMERUS, MDR_FOREARM_L, MDR_B_RRADIUS, MDR_B_RHUMERUS, 10.9f },
		{ MDR_B_LHAND, MDR_B_LRADIUS, MDR_FOREARM_L, MDR_B_RHAND, MDR_B_RRADIUS, 8.7f },
		{ MDR_B_RTIBIA, MDR_B_RFEMUR, MDR_SHIN_R, MDR_B_LTIBIA, MDR_B_LFEMUR, 14.7f },
		{ MDR_B_RTALUS, MDR_B_RTIBIA, MDR_FOOT_R, MDR_B_LTALUS, MDR_B_LTIBIA, 14.5f },
		{ MDR_B_LTIBIA, MDR_B_LFEMUR, MDR_SHIN_L, MDR_B_RTIBIA, MDR_B_RFEMUR, 14.7f },
		{ MDR_B_LTALUS, MDR_B_LTIBIA, MDR_FOOT_L, MDR_B_RTALUS, MDR_B_RTIBIA, 14.5f } };
#ifdef SP_GAME
	const int part_of_bone[MDR_BONES] = { MDR_PELVIS, MDR_BELLY, MDR_CHEST, MDR_CHEST, MDR_HEAD, MDR_HEAD, MDR_UPPERARM_R, MDR_FOREARM_R,
		MDR_UPPERARM_L, MDR_FOREARM_L, MDR_THIGH_R, MDR_SHIN_R, MDR_FOOT_R, MDR_THIGH_L, MDR_SHIN_L, MDR_FOOT_L, MDR_HEAD, MDR_FOREARM_R,
		MDR_FOREARM_L };
	for (const mend_t& m : chain) // (in the order a limb hangs: a bone put back, the next one hangs on it)
	{
		if (!(gone & 1 << m.part))
		{
			continue;
		}
		float length = m.length * p.scale;
		if (m.mirror >= 0 && !(gone & 1 << part_of_bone[m.mirror]))
		{
			length = Distance(p.at[m.mirror], p.at[m.mirrorFrom]);
		}
		for (int i = 0; i < 3; i++)
		{
			p.at[m.bone][i] = p.at[m.from][i] + p.axes[m.from][0][i] * length;
		}
		memcpy(p.axes[m.bone], p.axes[m.from], sizeof p.axes[m.bone]);
	}
}

// the bones are the animation's again
static void JoltRag_Undraw(gentity_t* ent, joltRag_t& r)
{
	if (r.drawn && ent->playerModel >= 0 && ent->playerModel < ent->ghoul2.size())
	{
		for (int b = 0; b < MDR_TURNED; b++)
		{
			gi.G2API_StopBoneAngles(&ent->ghoul2[ent->playerModel], mdrBoneName[b]);
		}
	}
	r.drawn = qfalse;
#else
	static const int part_of_bone[MDR_BONES] = { MDR_PELVIS, MDR_BELLY, MDR_CHEST, MDR_CHEST, MDR_HEAD, MDR_HEAD, MDR_UPPERARM_R,
		MDR_FOREARM_R, MDR_UPPERARM_L, MDR_FOREARM_L, MDR_THIGH_R, MDR_SHIN_R, MDR_FOOT_R, MDR_THIGH_L, MDR_SHIN_L, MDR_FOOT_L, MDR_HEAD,
		MDR_FOREARM_R, MDR_FOREARM_L };
	int c, i;
	if (!gone)
	{
		return;
	}
	for (c = 0; c < (int)(sizeof chain / sizeof chain[0]); c++) // (in the order a limb hangs: a bone put back, the next one hangs on it)
	{
		float length;
		if (!(gone & 1 << chain[c].part))
		{
			continue;
		}
		length = chain[c].length * p->scale;
		if (chain[c].mirror >= 0 && !(gone & 1 << part_of_bone[chain[c].mirror]))
		{
			length = Distance(p->at[chain[c].mirror], p->at[chain[c].mirrorFrom]);
		}
		for (i = 0; i < 3; i++)
		{
			p->at[chain[c].bone][i] = p->at[chain[c].from][i] + p->axes[chain[c].from][0][i] * length;
		}
		memcpy(p->axes[chain[c].bone], p->axes[chain[c].from], sizeof p->axes[chain[c].bone]);
	}
}

// The limbs the old dismemberment took off a body (G_Dismember, g_combat.c: G_JoltRagLimbCut) - the server turns their
// surfaces off, it keeps no other mark of them. Bits 1 << (G2_MODELPART_* - G2_MODELPART_HEAD), for the life they were
// cut in.
static struct
{
	int stamp; // the entity's 'freetime' ...
	int spawn; // ... and its ps.persistant[PERS_SPAWN_COUNT] (a player: the same entity, life after life)
	int bits;
} s_jragLimbs[MAX_GENTITIES];

void G_JoltRagLimbCut(const gentity_t* ent, const int limb_type)
{
	const int n = ent ? ent->s.number : -1;
	const int spawn = ent && ent->client ? ent->client->ps.persistant[PERS_SPAWN_COUNT] : 0;
	if (n < 0 || n >= MAX_GENTITIES || limb_type < G2_MODELPART_HEAD || limb_type > G2_MODELPART_LHAND)
	{
		return;
	}
	if (s_jragLimbs[n].stamp != ent->freetime || s_jragLimbs[n].spawn != spawn)
	{
		s_jragLimbs[n].stamp = ent->freetime;
		s_jragLimbs[n].spawn = spawn;
		s_jragLimbs[n].bits = 0;
	}
	s_jragLimbs[n].bits |= 1 << (limb_type - G2_MODELPART_HEAD);
}

// The parts of the body that are cut off (as single player JoltRag_GoneParts from G_RagGoneEffectors, and as the clients
// judge the engine's ragdoll's points, cgame CG_RagGoneEffectors): by the slot of each saber slice - the far side of the
// cut is gone -, set right by the cut's owners where the server decided them (a bone that went with the piece is gone,
// one that stayed is there), and by the old dismemberment's limbs. First the bones' marks, as the clients have them ...
#define JRAG_CUT_BONES 18
static const char* const jragCutBone[JRAG_CUT_BONES] = { "cranium", "ceyebrow", "thoracic", "upper_lumbar", "rhumerus", "lhumerus",
	"rradius", "lradius", "rradiusX", "lradiusX", "rhand", "lhand", "rtibia", "ltibia", "rtalus", "ltalus", "rtarsal", "ltarsal" };
#define JC_CRANIUM (1 << 0)
#define JC_CEYEBROW (1 << 1)
#define JC_THORACIC (1 << 2)
#define JC_UPPER_LUMBAR (1 << 3)
#define JC_RHUMERUS (1 << 4)
#define JC_LHUMERUS (1 << 5)
#define JC_RRADIUS (1 << 6)
#define JC_LRADIUS (1 << 7)
#define JC_RRADIUSX (1 << 8)
#define JC_LRADIUSX (1 << 9)
#define JC_RHAND (1 << 10)
#define JC_LHAND (1 << 11)
#define JC_RTIBIA (1 << 12)
#define JC_LTIBIA (1 << 13)
#define JC_RTALUS (1 << 14)
#define JC_LTALUS (1 << 15)
#define JC_RTARSAL (1 << 16)
#define JC_LTARSAL (1 << 17)
#define JC_RFEMUR (1 << 18)
#define JC_LFEMUR (1 << 19)

static int JoltRag_CutMarks(const gentity_t* ent)
{
	const int head = JC_CRANIUM | JC_CEYEBROW;
	const int arm_r = JC_RRADIUS | JC_RHAND | JC_RRADIUSX;
	const int arm_l = JC_LRADIUS | JC_LHAND | JC_LRADIUSX;
	const int leg_r = JC_RTIBIA | JC_RTALUS | JC_RTARSAL;
	const int leg_l = JC_LTIBIA | JC_LTALUS | JC_LTARSAL;
	const int chest = JC_THORACIC | JC_RHUMERUS | JC_LHUMERUS | arm_r | arm_l | head;
	const int n = ent->s.number;
	int gone = 0, cut, k, limbs = 0;
	if (ent->client && ent->saberSliceCount > 0 && ent->saberSliceSpawn == ent->client->ps.persistant[PERS_SPAWN_COUNT])
	{
		for (cut = 0; cut < ent->saberSliceCount && cut < MAX_SABER_SLICES; cut++)
		{
			signed char modes[JRAG_CUT_BONES];
			int by_slot = 0;
			switch (ent->saberSliceGoneSlot[cut])
			{
			case SABERSLICE_BONE_RHUMERUS: by_slot |= arm_r; break; // through the upper arm: the elbow and what hangs on it
			case SABERSLICE_BONE_LHUMERUS: by_slot |= arm_l; break;
			case SABERSLICE_BONE_RRADIUS: by_slot |= JC_RHAND; break; // through the forearm: the hand
			case SABERSLICE_BONE_LRADIUS: by_slot |= JC_LHAND; break;
			case SABERSLICE_BONE_RFEMUR: by_slot |= leg_r; break; // through the thigh: the knee and what hangs on it
			case SABERSLICE_BONE_LFEMUR: by_slot |= leg_l; break;
			case SABERSLICE_BONE_RTIBIA: by_slot |= JC_RTALUS | JC_RTARSAL; break;
			case SABERSLICE_BONE_LTIBIA: by_slot |= JC_LTALUS | JC_LTARSAL; break;
			case SABERSLICE_BONE_CERVICAL:
			case SABERSLICE_BONE_NECK2:
			case SABERSLICE_BONE_THORACIC: by_slot |= head; break; // through the neck, or between chest and neck
			case SABERSLICE_BONE_UPPER_LUMBAR: by_slot |= chest; break; // through the trunk: the chest with arms and head
			case SABERSLICE_BONE_LOWER_LUMBAR: by_slot |= chest | JC_UPPER_LUMBAR; break;
			default: break;
			}
			memset(modes, -1, sizeof modes);
			if (G_SaberSliceCutModes(ent, cut, jragCutBone, JRAG_CUT_BONES, modes))
			{
				for (k = 0; k < JRAG_CUT_BONES; k++)
				{
					if (modes[k] == BG_SLICEOWNED_GONE)
					{
						by_slot |= 1 << k;
					}
					else if (modes[k] == BG_SLICEOWNED_KEEP)
					{
						by_slot &= ~(1 << k);
					}
				}
			}
			gone |= by_slot;
		}
	}
	if (n >= 0 && n < MAX_GENTITIES && s_jragLimbs[n].stamp == ent->freetime
		&& s_jragLimbs[n].spawn == (ent->client ? ent->client->ps.persistant[PERS_SPAWN_COUNT] : 0))
	{
		limbs = s_jragLimbs[n].bits;
	}
	if (limbs & 1 << (G2_MODELPART_HEAD - G2_MODELPART_HEAD)) gone |= head;
	if (limbs & 1 << (G2_MODELPART_WAIST - G2_MODELPART_HEAD)) gone |= chest | JC_UPPER_LUMBAR;
	if (limbs & 1 << (G2_MODELPART_RARM - G2_MODELPART_HEAD)) gone |= arm_r | JC_RHUMERUS;
	if (limbs & 1 << (G2_MODELPART_LARM - G2_MODELPART_HEAD)) gone |= arm_l | JC_LHUMERUS;
	if (limbs & 1 << (G2_MODELPART_RHAND - G2_MODELPART_HEAD)) gone |= JC_RHAND;
	if (limbs & 1 << (G2_MODELPART_LHAND - G2_MODELPART_HEAD)) gone |= JC_LHAND;
	if (limbs & 1 << (G2_MODELPART_RLEG - G2_MODELPART_HEAD)) gone |= leg_r | JC_RFEMUR;
	if (limbs & 1 << (G2_MODELPART_LLEG - G2_MODELPART_HEAD)) gone |= leg_l | JC_LFEMUR;
	return gone;
}

// the parts cut off since it was told last are ghosts now (and one put back, as after a load: a part again)
static void JoltRag_TakeCuts(const int n, joltRag_t* r, const int gone)
{
	int i;
	if (gone == r->gone)
	{
		return;
	}
	for (i = 0; i < MDR_PARTS; i++)
	{
		if ((gone ^ r->gone) & 1 << i)
		{
			MDP_RagPartOff(n, i, gone & 1 << i ? 1 : 0);
		}
	}
	r->gone = gone;
	MDP_RagWake(n);
}

// a bone of the server's model turned so (the matrix in the model's axes; 'flags' 0: let go - the animation's again)
static void JoltRag_SetBone(gentity_t* ent, const char* bone, const float m[3][3], const int flags)
{
	sharedSetBoneIKStateParams_t params;
	float flat[12];
	int k;
	memset(&params, 0, sizeof params);
	for (k = 0; k < 12; k++)
	{
		flat[k] = m && k % 4 < 3 ? m[k / 4][k % 4] : 0.0f; // (row by row, 3 x 4: no shift)
	}
	for (k = 0; k < 3; k++)
	{
		params.pcjMins[k] = flat[k];
		params.pcjMaxs[k] = flat[3 + k];
		params.origin[k] = flat[6 + k];
		params.angles[k] = flat[9 + k];
	}
	params.pcjOverrides = flags;
	trap->G2API_SetBoneIKState(ent->ghoul2, level.time, bone, IKS_BONE_MATRIX, &params);
}

// the bones of the server's model are the animation's again
static void JoltRag_Unset(gentity_t* ent, joltRag_t* r)
{
	int b;
	if (r->set && ent->ghoul2)
	{
		for (b = 0; b < MDR_TURNED; b++)
		{
			JoltRag_SetBone(ent, mdrBoneName[b], NULL, 0);
		}
	}
	r->set = qfalse;
}

// its pose entity goes (the clients ragdoll the body as before, if they do)
static void JoltRag_FreePose(joltRag_t* r, const int n)
{
	if (r->pose > 0 && r->pose < ENTITYNUM_WORLD)
	{
		gentity_t* p = &g_entities[r->pose];
		if (p->inuse && p->classname == jragPoseClass && p->s.otherEntityNum == n)
		{
			G_FreeEntity(p);
		}
	}
	r->pose = 0;
}

// its pose entity, made if there is none ('mark': JRP_MARK_ON / WAIT). NULL: none can be made (the entities are nearly
// all taken: none is taken for this)
static gentity_t* JoltRag_Pose(joltRag_t* r, gentity_t* body, const int mark)
{
	gentity_t* p = r->pose > 0 && r->pose < ENTITYNUM_WORLD ? &g_entities[r->pose] : NULL;
	if (!p || !p->inuse || p->classname != jragPoseClass || p->s.otherEntityNum != body->s.number)
	{
		if (level.num_entities >= ENTITYNUM_MAX_NORMAL - 64)
		{
			r->pose = 0;
			return NULL;
		}
		p = G_Spawn();
		if (!p)
		{
			r->pose = 0;
			return NULL;
		}
		p->classname = (char*)jragPoseClass;
		p->s.eType = ET_INVISIBLE;
		p->s.otherEntityNum = body->s.number;
		p->r.contents = 0;
		p->r.svFlags = 0;
		r->pose = p->s.number;
	}
	p->s.generic1 = mark;
	return p;
}

// the pose entity where the body is (sent to the clients that see the body)
static void JoltRag_LinkPose(gentity_t* p, const gentity_t* body, const vec3_t at)
{
	int k;
	VectorCopy(at, p->r.currentOrigin);
	for (k = 0; k < 3; k++)
	{
		p->r.mins[k] = body->r.absmin[k] - at[k];
		p->r.maxs[k] = body->r.absmax[k] - at[k];
		if (p->r.mins[k] > -1.0f)
		{
			p->r.mins[k] = -1.0f;
		}
		if (p->r.maxs[k] < 1.0f)
		{
			p->r.maxs[k] = 1.0f;
		}
	}
	trap->LinkEntity((sharedEntity_t*)p);
#endif
}

// it ends (alive again, the world cleared): the bones are the animation's again. 'touch': the entity is still the one
// it was made for (else its number has another body: nothing of it is touched)
static void JoltRag_End(const int n, const qboolean touch)
{
#ifdef SP_GAME
	joltRag_t& r = s_jrag[n];
	if (r.state == JRAG_ON)
	{
#else
	joltRag_t* r = &s_jrag[n];
	if (r->state == JRAG_ON)
	{
#endif
		MDP_RagRemove(n);
		if (touch)
		{
			gentity_t* ent = &g_entities[n];
#ifdef SP_GAME
			JoltRag_Undraw(ent, r);
			// its box is pmove's again (G_JoltRagBox took in the parts; pmove keeps a client's box as it is, but its height:
			// left so, one stood up with the widest box he had as he lay - nobody came near him, DH 2026-12-11)
			VectorCopy(r.baseMins, ent->mins);
			VectorCopy(r.baseMaxs, ent->maxs);
			if (ent->client)
			{
				ent->client->ps.pm_flags &= ~PMF_RAG_LYING;
				if (ent->svFlags & SVF_USE_CURRENT_ORIGIN)
				{
					ent->svFlags &= ~SVF_USE_CURRENT_ORIGIN; // (it was held: G_JoltRagLedPlace)
					VectorCopy(ent->client->ps.origin, ent->currentOrigin);
				}
#else
			JoltRag_Unset(ent, r);
			if (!(n < MAX_CLIENTS && ent->health > 0)) // (a player alive again: the box his spawn gave him)
			{
				VectorCopy(r->baseMins, ent->r.mins);
				VectorCopy(r->baseMaxs, ent->r.maxs);
			}
			if (r->led && ent->client)
			{
				VectorCopy(ent->client->ps.origin, ent->r.currentOrigin); // (it was held: G_JoltRagLedPlace)
#endif
			}
			if (ent->inuse && ent->SHR_linked)
			{
				SHR_LinkEntity(ent);
			}
		}
	}
#ifdef SP_GAME
	memset(&r, 0, sizeof r);
}

// does a body become a ragdoll of the physics (g_joltRag, the physics' world - or the map not read yet)?
qboolean G_JoltRagsOn()
{
	return JoltRag_Cvars() && (G_ThingsJoltOn() || G_ThingsJoltPending()) ? qtrue : qfalse;
}
#else
	JoltRag_FreePose(r, n);
	memset(r, 0, sizeof * r);
}

// does a body become a ragdoll of the physics (g_joltRag, the physics' world)?
qboolean G_JoltRagsOn(void)
{
	return JoltRag_Cvars() && G_ThingsJoltOn() ? qtrue : qfalse;
}
#endif

qboolean G_JoltRagged(const gentity_t* ent)
{
#ifndef SP_GAME
	const joltRag_t* r = NULL;
#endif
	if (!ent || ent->s.number < 0 || ent->s.number >= MAX_GENTITIES)
	{
		return qfalse;
	}
#ifdef SP_GAME
	const joltRag_t& r = s_jrag[ent->s.number];
	return r.state == JRAG_ON && r.stamp == ent->freetime && ent->inuse ? qtrue : qfalse;
#else
	r = &s_jrag[ent->s.number];
	return r->state == JRAG_ON && r->stamp == ent->freetime && ent->inuse ? qtrue : qfalse;
#endif
}

// a Jolt ragdoll the game leaves to pmove (held up, dragged): pmove moves its origin
qboolean G_JoltRagLed(const gentity_t* ent)
{
	return G_JoltRagged(ent) && s_jrag[ent->s.number].led ? qtrue : qfalse;
}

#ifdef SP_GAME
// A held body's place for the grip (wp_saber.cpp: it moves the entity by the way from this to its point): where its head is
// led - the entity's origin and the place the head had from it -, not the head as drawn. That follows the lead at most
// JRAG_GRIP_SPEED; measured from it, the way grew while the head lagged, the grip sent the origin on and on (its speed goes
// with the way's square) and the body flew off from the hand - 1600 over the floor at 10000 units / s, then back (DH
// 2026-12-12: "die Leichen driften ab", seen in the grip log). qfalse: not a body of the physics (its head is the place, as
// for the living). The speed it gets is kept to JRAG_LED_FASTEST: its box is a small one or none (G_JoltRagLeadBox), the
// world does not stop it.
// DH 2026-12-15: a body of the physics the grip has just taken, not led yet (it is from the next step on): the middle of the
// part it will be held by, as the physics has it - not the head as drawn. The grip lets go when its hand cannot see that
// place; the drawn head of a body without one could lie a little under the floor, and such a body was let go in the very
// frame it was taken (4 of 9 tries in a test run).
constexpr float JRAG_LED_FASTEST = 600.0f;

static int JoltRag_LeadPart(const joltRag_t& r);
#endif

// DH 2026-12-15 (as single player G_JoltRagLeadPoint): a held body's place for the grip (w_force.c DoGripCorpse moves the
// entity by the way from this to the hold point) - where its head (or the part it is held by) is led: the entity's origin
// and the place the head had from it when the grip took it. From the origin, the head of a body that lay stayed where it
// lay: the hold point is a little over the origin, the head was held at the origin + the way to the head as it lay.
// qfalse: not led.
qboolean G_JoltRagLeadPoint(const gentity_t* ent, vec3_t point)
{
#ifdef SP_GAME
	if (!ent->client || !G_JoltRagged(ent))
	{
		return qfalse;
	}
	const joltRag_t& r = s_jrag[ent->s.number];
	if (!r.led)
	{
		if (!MDP_RagHas(ent->s.number))
		{
			return qfalse;
		}
		VectorCopy(r.at[1][JoltRag_LeadPart(r)], point);
		return qtrue;
	}
	VectorAdd(ent->client->ps.origin, r.leadHead, point);
	return qtrue;
}

void G_JoltRagLeadSpeed(gentity_t* ent)
{
	if (!ent->client || !G_JoltRagLed(ent))
	{
		return;
	}
	const float speed = VectorLength(ent->client->ps.velocity);
	if (speed > JRAG_LED_FASTEST)
	{
		VectorScale(ent->client->ps.velocity, JRAG_LED_FASTEST / speed, ent->client->ps.velocity);
	}
}

// A body held up by a grip (led) is moved by pmove as the place its head is led to - not with its own box: that takes in
// its limbs as they lie, and once he had lain 5 s (CONTENTS_CORPSE: its height too) it reached 6 units into the floor.
// pmove found it stuck there and never moved it: a body that had lain a while could not be lifted (DH 2026-12-12, jp_body1:
// its box down to 31 under the origin, the origin 25 over the floor). The limbs meet the world themselves; pmove gets a
// small box round the origin (g_active.cpp) - none, if even that is stuck. qfalse: he is not led, his box is pmove's.
constexpr float JRAG_LEAD_BOX = 4.0f;
#else
	if (!ent->client || !G_JoltRagLed(ent))
	{
		return qfalse;
	}
	VectorAdd(ent->client->ps.origin, s_jrag[ent->s.number].leadHead, point);
	return qtrue;
}

// A body held up by a grip (led) is moved by pmove as the place its head is led to - not with its own box (as single
// player G_JoltRagLeadBox): that takes in its limbs as they lie and reached into the floor; pmove found it stuck there and
// never moved it - a body that had lain a while could not be lifted (DH 2026-12-12). The limbs meet the world themselves;
// pmove gets a small box round the origin (g_active.c) - none, if even that is stuck. qfalse: not led.
#define JRAG_LEAD_BOX 4.0f
#endif

qboolean G_JoltRagLeadBox(const gentity_t* ent, vec3_t mins, vec3_t maxs)
{
#ifndef SP_GAME
	trace_t tr;
#endif
	if (!ent->client || !G_JoltRagLed(ent))
	{
		return qfalse;
	}
	VectorSet(mins, -JRAG_LEAD_BOX, -JRAG_LEAD_BOX, -JRAG_LEAD_BOX);
	VectorSet(maxs, JRAG_LEAD_BOX, JRAG_LEAD_BOX, JRAG_LEAD_BOX);
#ifdef SP_GAME
	trace_t tr;
	gi.trace(&tr, ent->client->ps.origin, mins, maxs, ent->client->ps.origin, ent->s.number, ent->clipmask | CONTENTS_FIGUREMOVE,
		static_cast<EG2_Collision>(0), 0);
#else
	trap->Trace(&tr, ent->client->ps.origin, mins, maxs, ent->client->ps.origin, ent->s.number, MASK_PLAYERSOLID & ~CONTENTS_BODY,
		qfalse, 0, 0); // (the world, not the living)
#endif
	if (tr.startsolid || tr.allsolid)
	{
		VectorClear(mins);
		VectorClear(maxs);
	}
	return qtrue;
}

// the place of the model whose pelvis is where the physics has it
#ifdef SP_GAME
static void JoltRag_ModelPlace(const joltRag_t& r, vec3_t place)
{
	vec3_t off = {}, pelvis = {};
	JR_Rotate(r.turn[1][MDR_PELVIS], r.pelvisOff, off);
	VectorAdd(r.at[1][MDR_PELVIS], off, pelvis);
	VectorSubtract(pelvis, r.offset, place);
}
#else
static void JoltRag_ModelPlace(const joltRag_t* r, vec3_t place)
{
	vec3_t off, pelvis;
	JR_Rotate(r->turn[MDR_PELVIS], r->pelvisOff, off);
	VectorAdd(r->at[MDR_PELVIS], off, pelvis);
	VectorSubtract(pelvis, r->offset, place);
}
#endif

// 2026-12-22: a body held up by a grip has two places. ps.origin is where the grip leads it (by its head), currentOrigin
// where it hangs and is drawn - swung left and right up to 80 units behind the first. It was hit and cut at the first: a
// blade, a shot through the body one saw met nothing, a piece cut off it began beside it. SVF_USE_CURRENT_ORIGIN tells
// the engine's trace (sv_world.cpp) to take the second. qfalse: not led, both are one.
// 2026-12-22 (as single player): a body held up by a grip has two places. ps.origin is where the grip leads it (by its
// head), r.currentOrigin - the server's traces go by it - where it hangs and is drawn, swung left and right up to 80 units
// behind the first. It was hit and cut at the first: a blade, a shot through the body one saw met nothing, a piece cut
// off it began beside it. qfalse: not led, both are one.
qboolean G_JoltRagLedPlace(const gentity_t* ent, vec3_t place)
{
#ifdef SP_GAME
	if (!ent->client || !G_JoltRagLed(ent) || !s_jrag[ent->s.number].haveOffset)
	{
		return qfalse;
	}
	JoltRag_ModelPlace(s_jrag[ent->s.number], place);
	return qtrue;
}

// constexpr: how long after his death a body becomes one at the latest (its death animation not known to end)
constexpr int JRAG_DEATH_LONGEST = 4000;
#else
	if (!ent->client || !G_JoltRagLed(ent))
	{
		return qfalse;
	}
	JoltRag_ModelPlace(&s_jrag[ent->s.number], place);
	return qtrue;
}

// can his body be one at all: an NPC or a player (bots too) of the _humanoid's skeleton, not in water, not in a
// creature's hand
static qboolean JoltRag_Fits(const gentity_t* ent)
{
	// (a player: not one who watches - his entity's type is no test, it is ET_INVISIBLE for a frame after a death that took
	// his health under GIB_HEALTH: bg_misc.c BG_PlayerStateToEntityState, before player_die's health is in his state)
	return ent->inuse && ent->client && ent->ghoul2 && (ent->NPC ? ent->s.number >= MAX_CLIENTS : ent->s.number < MAX_CLIENTS
		&& ent->client->sess.sessionTeam != TEAM_SPECTATOR && ent->client->ps.pm_type != PM_SPECTATOR
		&& ent->client->ps.pm_type != PM_INTERMISSION && ent->client->tempSpectate < level.time)
		&& ent->client->NPC_class != CLASS_VEHICLE && BG_AnimSetIsHumanoid(ent->localAnimIndex) && ent->waterlevel < 2
		&& !(ent->client->ps.eFlags2 & EF2_HELD_BY_MONSTER) && !(ent->client->ps.eFlags & EF_DISINTEGRATION) ? qtrue : qfalse;
}
#endif

// has his death animation ended - he lies as it left him? (The animation timer does not run down while dead: pmove keeps
// it. The animation itself is asked: the frame it stands at against its last one. None running: it has.)
static qboolean JoltRag_DeathDone(gentity_t* ent)
{
#ifdef SP_GAME
	if (ent->playerModel < 0 || ent->playerModel >= ent->ghoul2.size())
	{
		return qtrue;
	}
#endif
	float frame = 0.0f, speed = 0.0f;
	int first = 0, last = 0, flags = 0;
#ifdef SP_GAME
	if (!gi.G2API_GetBoneAnim(&ent->ghoul2[ent->playerModel], "model_root", cg.time ? cg.time : level.time, &frame, &first, &last, &flags,
		&speed, nullptr))
	{
#else
	// (2026-12-23) his model takes the death animation a frame after his death (G_UpdateClientAnims). Till then it plays what he
	// did before, and the ready pose of a saber, one frame that does not loop, looked like a death that has ended: his body
	// folded up on the spot where he stood, without his death animation, and stayed crouched
	const int legs = ent->localAnimIndex > 0 ? BG_ResolveOwnSkelAnim(G_EntAnims(ent), ent->client->ps.legsAnim, qtrue)
		: ent->client->ps.legsAnim;
	if (ent->client->legsAnimExecute != legs)
	{
		return qfalse;
	}
	if (!trap->G2API_GetBoneAnim(ent->ghoul2, "model_root", level.time, &frame, &first, &last, &flags, &speed, NULL, 0))
	{
#endif
		return qtrue;
	}
	if (flags & BONE_ANIM_OVERRIDE_LOOP)
	{
		return qfalse; // (a death that loops: the longest wait)
	}
	return last >= first ? frame >= last - 1.01f ? qtrue : qfalse : frame <= last + 1.01f ? qtrue : qfalse;
}

#ifdef SP_GAME
// may a ragdoll of the physics be made for him now - when his death animation has ended (or JRAG_DEATH_LONGEST after his
// death)? (G_RagDoll makes it at once whenever the old ragdoll would have begun: thrown, in the air, held, against a wall.)
qboolean G_JoltRagWanted(gentity_t* ent)
{
	if (!JoltRag_Cvars() || !ent || !ent->client || ent->health > 0 || !G_ThingsJoltOn())
	{
		return qfalse;
	}
	joltRag_t& r = s_jrag[ent->s.number];
	if (r.state != JRAG_NONE && r.stamp == ent->freetime)
	{
		return r.state == JRAG_OLD ? qfalse : qtrue;
	}
	if (r.state != JRAG_NONE || !r.deadSeen || r.stamp != ent->freetime)
	{
		memset(&r, 0, sizeof r); // (another body under the number)
		r.stamp = ent->freetime;
		r.deadSeen = level.time;
	}
	return JoltRag_DeathDone(ent) || level.time - r.deadSeen >= JRAG_DEATH_LONGEST ? qtrue : qfalse;
}

static int JoltRag_GoneParts(const gentity_t* ent);
#endif

// The animation stops where it is when the ragdoll is made: these bones carry it (all the others' places hang on them). An
// animation set after that - he dies as he lies knocked down, a death animation on a body already a ragdoll - would move
// the bones that are not turned with the parts under it again: the model was drawn up to 27 units off its parts (jp_kd4b,
// one killed lying). It is kept stopped each time the body is drawn.
static const char* const jragFrozenBone[3] = { "model_root", "lower_lumbar", "Motion" };

#ifdef SP_GAME
static void JoltRag_KeepFrozen(gentity_t* ent, const joltRag_t& r, const int time)
{
	CGhoul2Info& g2 = ent->ghoul2[ent->playerModel];
	for (int i = 0; i < 3; i++)
	{
		if (r.frozen[i] < 0)
		{
			continue;
		}
		float frame = 0.0f, speed = 0.0f;
		int first = 0, last = 0, flags = 0;
		if (gi.G2API_GetBoneAnim(&g2, jragFrozenBone[i], time, &frame, &first, &last, &flags, &speed, nullptr) && first == r.frozen[i]
			&& last == r.frozen[i] + 1 && flags & BONE_ANIM_OVERRIDE_FREEZE)
		{
			continue;
		}
		gi.G2API_SetBoneAnim(&g2, jragFrozenBone[i], r.frozen[i], r.frozen[i] + 1, BONE_ANIM_OVERRIDE_FREEZE, 1.0f, time,
			static_cast<float>(r.frozen[i]), 0);
	}
}

// G_JoltRag: the share of a knockdown's speed his feet go with, and the most his body takes of it (units / s: as a blow)
constexpr float JRAG_KNOCK_FEET = 0.5f;
constexpr float JRAG_KNOCK_HEAD = 0.8f; // (... and his head)
constexpr float JRAG_KNOCK_CHEST = 0.7f; // (where all of it goes: the height of his chest, 0 his feet .. 1 his head)
constexpr float JRAG_KNOCK_MOST = 600.0f;

/*
G_JoltRag - G_RagDoll: he is (to be) a ragdoll. qtrue: the physics' - made now or before -, the engine's ragdoll is not
to be run for him. 'angles' / 'origin': how he was drawn last (the bones are read as they stood there).
*/
qboolean G_JoltRag(gentity_t* ent, const vec3_t angles, const vec3_t origin)
{
	if (!ent || !ent->client || ent->s.number < 0 || ent->s.number >= MAX_GENTITIES)
	{
		return qfalse;
	}
	const int n = ent->s.number;
	joltRag_t& r = s_jrag[n];
	if (r.state != JRAG_NONE && r.stamp != ent->freetime)
	{
		JoltRag_End(n, qfalse); // (another body under the number)
	}
	if (r.state == JRAG_ON)
	{
		if (MDP_RagHas(n))
		{
			return qtrue;
		}
		JoltRag_End(n, qtrue); // (the world was cleared: a loaded game - made anew from the bones as they are drawn)
	}
	if (r.state == JRAG_OLD)
	{
		return qfalse;
	}
	// in water the old ragdoll floats it (bg_pmove PM_WaterMove); one in a creature's mouth or hand is put where it holds
	// him (cg_players.cpp CG_Player): the old ragdoll, until he is let go. The living: only one knocked down (G_RagFall,
	// g_main.cpp - he gets up again from where it lies)
	if (!JoltRag_Cvars() || ent->health > 0 && !G_RagFalling(ent) || ent->waterlevel >= 2 || ent->playerModel < 0 || ent->playerModel >= ent->ghoul2.size()
		|| ent->client->ps.eFlags & (EF_HELD_BY_RANCOR | EF_HELD_BY_WAMPA | EF_HELD_BY_SAND_CREATURE))
	{
		return qfalse;
	}
	if (!G_ThingsJoltOn())
	{
		// the physics' world is read in its first frame of the map (after a load too): till then he lies as he lay - not
		// the old ragdoll for one frame, and then this one from where that put his bones
		return G_ThingsJoltPending();
	}
	r.stamp = ent->freetime;
	CGhoul2Info& g2 = ent->ghoul2[ent->playerModel];
	for (int b = 0; b < MDR_BONES; b++)
	{
		r.bolt[b] = gi.G2API_AddBolt(&g2, mdrBoneName[b]);
	}
	const int time = cg.time ? cg.time : level.time;
	// the model is drawn a little higher than its origin when it is scaled (CG_Player)
	vec3_t drawn = {};
	VectorCopy(origin, drawn);
	if (ent->s.modelScale[2] && ent->s.modelScale[2] != 1.0f)
	{
		drawn[2] += 24.0f * (ent->s.modelScale[2] - 1.0f);
	}
	mdrPose_t pose = {}, before = {};
	const int gone_now = JoltRag_GoneParts(ent); // (cut off before: its bones are mended, not looked at)
	const qboolean read = JoltRag_Read(ent, r, angles, drawn, time, pose);
	JoltRag_MendCut(pose, gone_now);
	if (!read || !JoltRag_LooksHuman(pose, gone_now))
	{
		r.state = JRAG_OLD;
		return qfalse;
	}
	// how fast each part goes: its animation over the last 50 ms (where it falls in its death), and the body's own speed
	const qboolean have_before = JoltRag_Read(ent, r, angles, drawn, time - 50, before);
	JoltRag_MendCut(before, gone_now);
	mdPhysRagPart_t parts[MDR_PARTS], parts_before[MDR_PARTS];
	if (!MDR_Build(&pose, parts))
	{
		r.state = JRAG_OLD;
		return qfalse;
	}
	const qboolean moved = have_before && MDR_Build(&before, parts_before) ? qtrue : qfalse;
	// one knocked down, alive: what threw him (a push, a kick, a blast) hit his upper body - it goes with all of that speed,
	// his feet with JRAG_KNOCK_FEET of it (the floor holds them): he topples back as he goes, not off as a plank upright
	float low = 0.0f, high = 0.0f;
	for (int i = 0; i < MDR_PARTS; i++)
	{
		float c[3];
		JoltRag_Centre(parts[i], c);
		low = i == 0 || c[2] < low ? c[2] : low;
		high = i == 0 || c[2] > high ? c[2] : high;
	}
	const qboolean knocked = ent->health > 0 ? qtrue : qfalse;
	vec3_t body_vel = {};
	VectorCopy(ent->client->ps.velocity, body_vel);
	if (knocked && VectorLength(body_vel) > JRAG_KNOCK_MOST)
	{
		// (first: the head held back by the limit below and the feet not, he turned too fast - went over, jp_kd2)
		VectorScale(body_vel, JRAG_KNOCK_MOST / VectorLength(body_vel), body_vel);
	}
	float vel[MDR_PARTS][3];
	for (int i = 0; i < MDR_PARTS; i++)
	{
		float now[3], then[3];
		JoltRag_Centre(parts[i], now);
		JoltRag_Centre(parts_before[moved ? i : 0], then);
		float share = 1.0f;
		if (knocked && high - low > 8.0f)
		{
			// (all of it at his chest; less down to his feet, a little less up to his head: he folds round it - a share
			// growing evenly with the height alone only turned him whole, as a plank, jp_kd9)
			float up = (now[2] - low) / (high - low);
			up = up < 0.0f ? 0.0f : up > 1.0f ? 1.0f : up;
			share = up < JRAG_KNOCK_CHEST ? JRAG_KNOCK_FEET + (1.0f - JRAG_KNOCK_FEET) * up / JRAG_KNOCK_CHEST
				: 1.0f - (1.0f - JRAG_KNOCK_HEAD) * (up - JRAG_KNOCK_CHEST) / (1.0f - JRAG_KNOCK_CHEST);
		}
		for (int k = 0; k < 3; k++)
		{
			vel[i][k] = body_vel[k] * share + (moved ? (now[k] - then[k]) / 0.05f : 0.0f);
		}
		const float speed = VectorLength(vel[i]);
		if (speed > 600.0f)
		{
			VectorScale(vel[i], 600.0f / speed, vel[i]);
		}
	}
	if (!MDP_RagAdd(n, parts, MDR_PARTS, vel))
	{
		r.state = JRAG_OLD; // (the physics has its 64: the engine's ragdoll for this one)
		return qfalse;
	}
	r.state = JRAG_ON;
	r.made = level.time;
	for (int b = 0; b < MDR_TURNED; b++)
	{
		memcpy(r.bone0[b], pose.axes[b], sizeof r.bone0[b]);
	}
	float hips[3];
	JoltRag_Centre(parts[MDR_PELVIS], hips);
	VectorSubtract(pose.at[MDR_B_PELVIS], hips, r.pelvisOff);
	VectorCopy(pose.at[MDR_B_RHAND], r.handAt);
	VectorCopy(parts[MDR_HEAD].a, r.headAt);
	for (int i = 0; i < MDR_PARTS; i++)
	{
		JoltRag_Centre(parts[i], r.at[1][i]);
		VectorCopy(r.at[1][i], r.holdAt[i]);
		r.turn[1][i][0] = r.turn[1][i][1] = r.turn[1][i][2] = 0.0f;
		r.turn[1][i][3] = 1.0f;
	}
	memcpy(r.at[0], r.at[1], sizeof r.at[0]);
	memcpy(r.turn[0], r.turn[1], sizeof r.turn[0]);
	r.time[0] = r.time[1] = level.time;
	VectorCopy(ent->client->ps.velocity, r.velSet);
	VectorSubtract(pose.at[MDR_B_PELVIS], origin, r.offset); // (from the entity's origin, as G_JoltRagDraw keeps it)
	r.haveOffset = qtrue;

	// the engine's ragdoll, if it ran (one knocked down who died lying), is ended; the animation stops where it is (what
	// the parts do not turn - hands, fingers, face - stays as it was)
	{
		CRagDollParams end_parms = CRagDollParams();
		end_parms.me = n;
		end_parms.RagPhase = CRagDollParams::RP_END_RAGDOLL;
		gi.G2API_SetRagDoll(ent->ghoul2, &end_parms);
		for (int i = 0; i < 3; i++)
		{
			float frame = 0.0f, speed = 0.0f;
			int first = 0, last = 0, flags = 0;
			r.frozen[i] = -1;
			if (gi.G2API_GetBoneAnim(&g2, jragFrozenBone[i], time, &frame, &first, &last, &flags, &speed, nullptr) && frame >= 0.0f)
			{
				r.frozen[i] = static_cast<int>(frame);
				gi.G2API_SetBoneAnim(&g2, jragFrozenBone[i], r.frozen[i], r.frozen[i] + 1, BONE_ANIM_OVERRIDE_FREEZE, 1.0f, time,
					static_cast<float>(r.frozen[i]), 0);
			}
		}
	}
	ent->client->isRagging = qtrue;
	VectorCopy(ent->mins, r.baseMins);
	VectorCopy(ent->maxs, r.baseMaxs);
	r.living = ent->health > 0 ? qtrue : qfalse;
	if (r.living)
	{
		ent->client->ps.pm_flags |= PMF_RAG_LYING;
	}
	MDP_RagStiffness(n, r.living ? g_joltRagKnock->value : g_joltRagDying->value);
	return qtrue;
}
#else
static void JoltRag_KeepFrozen(gentity_t* ent, const joltRag_t* r)
{
	int i;
	for (i = 0; i < 3; i++)
	{
		float frame = 0.0f, speed = 0.0f;
		int first = 0, last = 0, flags = 0;
		if (r->frozen[i] < 0)
		{
			continue;
		}
		if (trap->G2API_GetBoneAnim(ent->ghoul2, jragFrozenBone[i], level.time, &frame, &first, &last, &flags, &speed, NULL, 0)
			&& first == r->frozen[i] && last == r->frozen[i] + 1 && flags & BONE_ANIM_OVERRIDE_FREEZE)
		{
			continue;
		}
		trap->G2API_SetBoneAnim(ent->ghoul2, 0, jragFrozenBone[i], r->frozen[i], r->frozen[i] + 1, BONE_ANIM_OVERRIDE_FREEZE, 1.0f,
			level.time, (float)r->frozen[i], 0);
	}
}
#endif

// the parts cut off (G_RagGoneEffectors' points) meet nothing any more: the limb is gone
static int JoltRag_GoneParts(const gentity_t* ent)
{
#ifdef SP_GAME
	const int gone = G_RagGoneEffectors(ent);
	if (!gone)
	{
		return 0;
	}
	int parts = 0;
	if (gone & (CRagDollParams::RE_CRANIUM | CRagDollParams::RE_CEYEBROW))
	{
		parts |= 1 << MDR_HEAD;
	}
	if (gone & CRagDollParams::RE_THORACIC)
	{
#else
	const int gone = JoltRag_CutMarks(ent);
	int parts = 0;
	if (!gone)
	{
		return 0;
	}
	if (gone & (JC_CRANIUM | JC_CEYEBROW))
	{
		parts |= 1 << MDR_HEAD;
	}
	if (gone & JC_THORACIC)
	{
#endif
		parts |= 1 << MDR_CHEST | 1 << MDR_HEAD | 1 << MDR_UPPERARM_R | 1 << MDR_FOREARM_R | 1 << MDR_UPPERARM_L | 1 << MDR_FOREARM_L;
	}
#ifdef SP_GAME
	if (gone & CRagDollParams::RE_RHUMEROUS)
	{
#else
	if (gone & JC_RHUMERUS)
	{
#endif
		parts |= 1 << MDR_UPPERARM_R | 1 << MDR_FOREARM_R;
	}
#ifdef SP_GAME
	if (gone & (CRagDollParams::RE_RRADIUS | CRagDollParams::RE_RHAND))
	{
		parts |= 1 << MDR_FOREARM_R;
	}
	if (gone & CRagDollParams::RE_LHUMEROUS)
	{
#else
	if (gone & (JC_RRADIUS | JC_RHAND))
	{
		parts |= 1 << MDR_FOREARM_R;
	}
	if (gone & JC_LHUMERUS)
	{
#endif
		parts |= 1 << MDR_UPPERARM_L | 1 << MDR_FOREARM_L;
	}
#ifdef SP_GAME
	if (gone & (CRagDollParams::RE_LRADIUS | CRagDollParams::RE_LHAND))
	{
		parts |= 1 << MDR_FOREARM_L;
	}
	if (gone & CRagDollParams::RE_RFEMURYZ)
	{
#else
	if (gone & (JC_LRADIUS | JC_LHAND))
	{
		parts |= 1 << MDR_FOREARM_L;
	}
	if (gone & JC_RFEMUR)
	{
#endif
		parts |= 1 << MDR_THIGH_R | 1 << MDR_SHIN_R | 1 << MDR_FOOT_R;
	}
#ifdef SP_GAME
	if (gone & CRagDollParams::RE_RTIBIA)
	{
		parts |= 1 << MDR_SHIN_R | 1 << MDR_FOOT_R;
	}
	if (gone & (CRagDollParams::RE_RTALUS | CRagDollParams::RE_RTARSAL))
	{
		parts |= 1 << MDR_FOOT_R;
	}
	if (gone & CRagDollParams::RE_LFEMURYZ)
	{
#else
	if (gone & JC_RTIBIA)
	{
		parts |= 1 << MDR_SHIN_R | 1 << MDR_FOOT_R;
	}
	if (gone & (JC_RTALUS | JC_RTARSAL))
	{
		parts |= 1 << MDR_FOOT_R;
	}
	if (gone & JC_LFEMUR)
	{
#endif
		parts |= 1 << MDR_THIGH_L | 1 << MDR_SHIN_L | 1 << MDR_FOOT_L;
	}
#ifdef SP_GAME
	if (gone & CRagDollParams::RE_LTIBIA)
	{
		parts |= 1 << MDR_SHIN_L | 1 << MDR_FOOT_L;
	}
	if (gone & (CRagDollParams::RE_LTALUS | CRagDollParams::RE_LTARSAL))
	{
		parts |= 1 << MDR_FOOT_L;
	}
	return parts;
}

// The living who walk through a body that lies on the floor kick its limbs on, as one does, with 0.6 of their speed and a
// little up (Jace 2026-11-04: G_CorpseTouchPush pushed the old ragdoll's body so). In the physics a living figure's box
// starts THING_FEET_FREE (12) over his feet (g_things.cpp Jolt_Obstacles): what lies flat on the floor is under it, it
// would not be touched. What is higher - a body over a crate - his box pushes.
constexpr float JRAG_STEP_SPEED = 60.0f; // (slower: he steps, the limbs are not pushed)
constexpr float JRAG_STEP_ALONG = 0.6f;
constexpr float JRAG_STEP_UP = 40.0f;
constexpr float JRAG_STEP_HIGH = 20.0f; // (over his feet: up to this the feet meet it)

static void JoltRag_Steps(const int n, const joltRag_t& r, const gentity_t* const* walkers, const int count)
{
	qboolean kicked = qfalse;
	for (int w = 0; w < count; w++)
	{
		const gentity_t* who = walkers[w];
		if (who->s.number == n)
		{
			continue;
		}
		const float* v = who->client->ps.velocity;
		const float speed = sqrtf(v[0] * v[0] + v[1] * v[1]);
		const float way[2] = { v[0] / speed, v[1] / speed };
		for (int i = 0; i < MDR_PARTS; i++)
		{
			const float* at = r.at[1][i];
			if (r.gone & 1 << i || at[0] < who->absmin[0] - 4.0f || at[0] > who->absmax[0] + 4.0f || at[1] < who->absmin[1] - 4.0f
				|| at[1] > who->absmax[1] + 4.0f || at[2] < who->absmin[2] - 8.0f || at[2] > who->absmin[2] + JRAG_STEP_HIGH)
			{
				continue;
			}
			float now[3];
			MDP_RagPartVelocity(n, i, now);
			const float along = now[0] * way[0] + now[1] * way[1];
			const float want = speed * JRAG_STEP_ALONG;
			if (along >= want)
			{
				continue; // (going along with him already)
			}
			const float kick[3] = { way[0] * (want - along), way[1] * (want - along), JRAG_STEP_UP };
			MDP_RagKick(n, i, kick, at);
			kicked = qtrue;
		}
	}
	if (kicked)
	{
		MDP_RagWake(n); // (all of it: a body asleep wakes as one)
	}
}

// A blow, a push, a throw - G_Damage's knockback, the Force, an explosion, a death impulse - adds to the entity's speed, as
// it did to the old ragdoll's body: the body takes half of it (the old ragdoll took 0.4 of it in the air, and on the
// floor the box of the body slid about 130 on with it - all of a Force push's 800 slid this one 500 far), all its limbs
// alike, at most as fast as a pushed crate (THING_PUSH_SPEED 600). What only brakes the entity's speed (a think that stops
// it) is not taken: the physics brakes the body.
constexpr float JRAG_BLOW_LEAST = 30.0f; // (units / s more than it had)
constexpr float JRAG_BLOW_TAKEN = 0.5f;
constexpr float JRAG_BLOW_MOST = 600.0f;
#else
	if (gone & JC_LTIBIA)
	{
		parts |= 1 << MDR_SHIN_L | 1 << MDR_FOOT_L;
	}
	if (gone & (JC_LTALUS | JC_LTARSAL))
	{
		parts |= 1 << MDR_FOOT_L;
	}
	return parts;
}

// how one knocked down goes (as single player G_JoltRag)
#define JRAG_KNOCK_FEET 0.5f
#define JRAG_KNOCK_HEAD 0.8f
#define JRAG_KNOCK_CHEST 0.7f
#define JRAG_KNOCK_MOST 600.0f
#define JRAG_DEATH_LONGEST 4000 // ms: how long after his death a body becomes one at the latest

static float JoltRag_Hold(joltRag_t* r, const gentity_t* ent);

/*
JoltRag_Make - his body becomes a ragdoll of the physics now, from his bones as they stand on the server. qfalse: it
cannot (the clients' ragdoll for him)
*/
static qboolean JoltRag_Make(gentity_t* ent)
{
	const int n = ent->s.number;
	joltRag_t* r = &s_jrag[n];
	mdrPose_t pose, before;
	mdPhysRagPart_t parts[MDR_PARTS], parts_before[MDR_PARTS];
	float vel[MDR_PARTS][3];
	float low = 0.0f, high = 0.0f, hips[3];
	vec3_t angles, drawn, body_vel;
	qboolean have_before, moved, knocked, read;
	int b, i, k, pose_ent;
	const int gone_now = JoltRag_GoneParts(ent); // (cut off before: its bones are mended, not looked at)
	pose_ent = r->pose;
	r->pose = 0; // (kept: the waiting one's pose entity goes on)
	memset(r, 0, sizeof * r);
	r->pose = pose_ent;
	r->stamp = ent->freetime;
	for (b = 0; b < MDR_BONES; b++)
	{
		r->bolt[b] = trap->G2API_AddBolt(ent->ghoul2, 0, mdrBoneName[b]);
	}
	VectorSet(angles, 0.0f, ent->client->ps.viewangles[YAW], 0.0f);
	VectorCopy(ent->r.currentOrigin, drawn);
	drawn[2] += JoltRag_Lift(ent);
	memset(&pose, 0, sizeof pose);
	memset(&before, 0, sizeof before);
	read = JoltRag_Read(ent, r, angles, drawn, level.time, &pose);
	JoltRag_MendCut(&pose, gone_now);
	if (!read || !JoltRag_LooksHuman(&pose, gone_now) || !MDR_Build(&pose, parts))
	{
		r->state = JRAG_OLD;
		return qfalse;
	}
	have_before = JoltRag_Read(ent, r, angles, drawn, level.time - 50, &before);
	JoltRag_MendCut(&before, gone_now);
	moved = have_before && MDR_Build(&before, parts_before) ? qtrue : qfalse;
	for (i = 0; i < MDR_PARTS; i++)
	{
		float c[3];
		JoltRag_Centre(&parts[i], c);
		low = i == 0 || c[2] < low ? c[2] : low;
		high = i == 0 || c[2] > high ? c[2] : high;
	}
	knocked = ent->health > 0 ? qtrue : qfalse;
	VectorCopy(ent->client->ps.velocity, body_vel);
	if (knocked && VectorLength(body_vel) > JRAG_KNOCK_MOST)
	{
		VectorScale(body_vel, JRAG_KNOCK_MOST / VectorLength(body_vel), body_vel);
	}
	for (i = 0; i < MDR_PARTS; i++)
	{
		float now[3], then[3], share = 1.0f, speed;
		JoltRag_Centre(&parts[i], now);
		JoltRag_Centre(&parts_before[moved ? i : 0], then);
		if (knocked && high - low > 8.0f)
		{
			float up = (now[2] - low) / (high - low);
			up = up < 0.0f ? 0.0f : up > 1.0f ? 1.0f : up;
			share = up < JRAG_KNOCK_CHEST ? JRAG_KNOCK_FEET + (1.0f - JRAG_KNOCK_FEET) * up / JRAG_KNOCK_CHEST
				: 1.0f - (1.0f - JRAG_KNOCK_HEAD) * (up - JRAG_KNOCK_CHEST) / (1.0f - JRAG_KNOCK_CHEST);
		}
		for (k = 0; k < 3; k++)
		{
			vel[i][k] = body_vel[k] * share + (moved ? (now[k] - then[k]) / 0.05f : 0.0f);
		}
		speed = VectorLength(vel[i]);
		if (speed > 600.0f)
		{
			VectorScale(vel[i], 600.0f / speed, vel[i]);
		}
	}
	if (!MDP_RagAdd(n, parts, MDR_PARTS, (const float(*)[3])vel))
	{
		r->state = JRAG_OLD; // (the physics has its 64)
		return qfalse;
	}
	r->state = JRAG_ON;
	r->made = level.time;
	JoltRag_TakeCuts(n, r, gone_now); // (what is cut off meets nothing from the first step on)
	for (b = 0; b < MDR_TURNED; b++)
	{
		memcpy(r->bone0[b], pose.axes[b], sizeof r->bone0[b]);
	}
	JoltRag_Centre(&parts[MDR_PELVIS], hips);
	VectorSubtract(pose.at[MDR_B_PELVIS], hips, r->pelvisOff);
	VectorCopy(parts[MDR_HEAD].a, r->headAt);
	for (i = 0; i < MDR_PARTS; i++)
	{
		JoltRag_Centre(&parts[i], r->at[i]);
		VectorCopy(r->at[i], r->holdAt[i]);
		r->turn[i][0] = r->turn[i][1] = r->turn[i][2] = 0.0f;
		r->turn[i][3] = 1.0f;
	}
	VectorCopy(ent->client->ps.velocity, r->velSet);
	VectorSubtract(pose.at[MDR_B_PELVIS], ent->r.currentOrigin, r->offset); // (G_JoltRagFrame sets it anew each frame)
	// the animation stops where it is (what the parts do not turn - hands, fingers, face - stays as it was)
	for (i = 0; i < 3; i++)
	{
		float frame = 0.0f, speed = 0.0f;
		int first = 0, last = 0, flags = 0;
		r->frozen[i] = -1;
		if (trap->G2API_GetBoneAnim(ent->ghoul2, jragFrozenBone[i], level.time, &frame, &first, &last, &flags, &speed, NULL, 0)
			&& frame >= 0.0f)
		{
			r->frozen[i] = (int)frame;
		}
	}
	JoltRag_KeepFrozen(ent, r);
	VectorCopy(ent->r.mins, r->baseMins);
	VectorCopy(ent->r.maxs, r->baseMaxs);
	r->living = ent->health > 0 ? qtrue : qfalse;
	MDP_RagStiffness(n, r->living ? g_joltRagKnock.value : g_joltRagDying.value);
	return qtrue;
}

/*
G_JoltRagNow - he is knocked down as a ragdoll (G_RagFallStart, g_combat.c; a thing that knocks him: Jolt_RagNow,
g_things.c): his body is one of the physics now - before the next step. qtrue: it is.
*/
qboolean G_JoltRagNow(gentity_t* ent)
{
	joltRag_t* r = NULL;
	if (!ent || ent->s.number < 0 || ent->s.number >= MAX_GENTITIES || !ent->NPC || !G_JoltRagsOn() || !JoltRag_Fits(ent))
	{
		return qfalse; // (a player is not knocked down as one, as single player)
	}
	r = &s_jrag[ent->s.number];
	if (r->state != JRAG_NONE && r->stamp != ent->freetime)
	{
		JoltRag_End(ent->s.number, qfalse); // (another body under the number)
	}
	if (r->state == JRAG_ON)
	{
		return MDP_RagHas(ent->s.number) ? qtrue : qfalse;
	}
	if (r->state == JRAG_OLD && r->stamp == ent->freetime)
	{
		return qfalse;
	}
	if (!JoltRag_Pose(r, ent, JRP_MARK_WAIT) || !JoltRag_Make(ent))
	{
		JoltRag_FreePose(r, ent->s.number);
		r->state = JRAG_OLD;
		r->stamp = ent->freetime;
		return qfalse;
	}
	return qtrue;
}

// a dead NPC: a ragdoll of the physics when his death animation has ended (or JRAG_DEATH_LONGEST after his death, or he
// flies: thrown), till then his clients make none of their own
// 2026-12-22: and at once when the game wants one (EF_RAG: the clients' own ragdoll begins with it) - held by a grip, thrown
// by the blow that killed him -, as single player's does (G_RagDoll): killed in a grip he hung there as a plank, lying in
// the air in his death animation, for up to two seconds
static void JoltRag_Dead(gentity_t* ent)
{
	const int n = ent->s.number;
	joltRag_t* r = &s_jrag[n];
	const float* v = ent->client->ps.velocity;
	if (r->state != JRAG_NONE && r->stamp != ent->freetime)
	{
		JoltRag_End(n, qfalse);
	}
	if (r->state == JRAG_ON || r->state == JRAG_OLD)
	{
		return;
	}
	if (!JoltRag_Fits(ent))
	{
		JoltRag_FreePose(r, n);
		r->state = ent->waterlevel >= 2 || ent->client->ps.eFlags2 & EF2_HELD_BY_MONSTER ? JRAG_NONE : JRAG_OLD;
		r->stamp = ent->freetime;
		return;
	}
	if (r->state == JRAG_NONE)
	{
		memset(r, 0, sizeof * r);
		r->state = JRAG_WAIT;
		r->stamp = ent->freetime;
		r->deadSeen = level.time;
	}
	if (!JoltRag_Pose(r, ent, JRP_MARK_WAIT))
	{
		r->state = JRAG_OLD;
		return;
	}
	JoltRag_LinkPose(&g_entities[r->pose], ent, ent->r.currentOrigin);
	if (!(ent->client->ps.eFlags & EF_RAG) && !JoltRag_DeathDone(ent) && level.time - r->deadSeen < JRAG_DEATH_LONGEST
		&& !(ent->client->ps.groundEntityNum == ENTITYNUM_NONE && v[0] * v[0] + v[1] * v[1] + v[2] * v[2] > 400.0f * 400.0f))
	{
		return;
	}
	if (!JoltRag_Make(ent))
	{
		JoltRag_FreePose(r, n);
		r->state = JRAG_OLD;
		r->stamp = ent->freetime;
	}
}

/*
G_JoltRagDied - he dies now (g_combat.c player_die): his clients are told in the same snapshot that his body will be one of
the physics (JoltRag_Dead did it a frame later, and one thrown by the blow that killed him was a ragdoll of the client's
own till then: it began and was taken off again, 2026-12-22). What becomes of him is JoltRag_Dead's, as before
*/
void G_JoltRagDied(gentity_t* ent)
{
	joltRag_t* r = NULL;
	if (!ent || !ent->client || ent->s.number < 0 || ent->s.number >= ENTITYNUM_WORLD || !ent->NPC && ent->s.number >= MAX_CLIENTS
		|| !G_JoltRagsOn() || !JoltRag_Fits(ent))
	{
		return;
	}
	r = &s_jrag[ent->s.number];
	if (r->state != JRAG_NONE)
	{
		return; // (one already: he was knocked down as one. Or left over: G_JoltRagBeforeStep's)
	}
	memset(r, 0, sizeof * r);
	if (!JoltRag_Pose(r, ent, JRP_MARK_WAIT))
	{
		return;
	}
	r->state = JRAG_WAIT;
	r->stamp = ent->freetime;
	r->deadSeen = level.time;
	JoltRag_LinkPose(&g_entities[r->pose], ent, ent->r.currentOrigin);
}

// The living who walk through a body that lies on the floor kick its limbs on (as single player JoltRag_Steps)
#define JRAG_STEP_SPEED 60.0f
#define JRAG_STEP_ALONG 0.6f
#define JRAG_STEP_UP 40.0f
#define JRAG_STEP_HIGH 20.0f

static void JoltRag_Steps(const int n, const joltRag_t* r, gentity_t** walkers, const int count)
{
	qboolean kicked = qfalse;
	int w, i;
	for (w = 0; w < count; w++)
	{
		const gentity_t* who = walkers[w];
		const float* v = who->client->ps.velocity;
		const float speed = sqrtf(v[0] * v[0] + v[1] * v[1]);
		float way[2];
		if (who->s.number == n || speed < 1.0f)
		{
			continue;
		}
		way[0] = v[0] / speed;
		way[1] = v[1] / speed;
		for (i = 0; i < MDR_PARTS; i++)
		{
			const float* at = r->at[i];
			float now[3], along, want, kick[3];
			if (r->gone & 1 << i || at[0] < who->r.absmin[0] - 4.0f || at[0] > who->r.absmax[0] + 4.0f || at[1] < who->r.absmin[1] - 4.0f
				|| at[1] > who->r.absmax[1] + 4.0f || at[2] < who->r.absmin[2] - 8.0f || at[2] > who->r.absmin[2] + JRAG_STEP_HIGH)
			{
				continue;
			}
			MDP_RagPartVelocity(n, i, now);
			along = now[0] * way[0] + now[1] * way[1];
			want = speed * JRAG_STEP_ALONG;
			if (along >= want)
			{
				continue;
			}
			kick[0] = way[0] * (want - along);
			kick[1] = way[1] * (want - along);
			kick[2] = JRAG_STEP_UP;
			MDP_RagKick(n, i, kick, at);
			kicked = qtrue;
		}
	}
	if (kicked)
	{
		MDP_RagWake(n);
	}
}

// a blow, a push, a throw adds to the entity's speed: the body takes half of it (as single player JoltRag_Blows)
#define JRAG_BLOW_LEAST 30.0f
#define JRAG_BLOW_TAKEN 0.5f
#define JRAG_BLOW_MOST 600.0f
#endif

// is 'v' only the speed 'was', braked? (some of its three parts gone, the others all by the same share)
static qboolean JoltRag_Braked(const float* v, const float* was)
{
	float share = -1.0f;
#ifdef SP_GAME
	for (int k = 0; k < 3; k++)
	{
		if (fabsf(v[k]) < 1.0f)
		{
			continue;
		}
		const float left = fabsf(was[k]) < 1.0f ? -1.0f : v[k] / was[k];
#else
	int k;
	for (k = 0; k < 3; k++)
	{
		float left;
		if (fabsf(v[k]) < 1.0f)
		{
			continue;
		}
		left = fabsf(was[k]) < 1.0f ? -1.0f : v[k] / was[k];
#endif
		if (left < 0.0f || left > 1.0f || share >= 0.0f && fabsf(left - share) > 0.02f)
		{
			return qfalse;
		}
		share = left;
	}
	return qtrue;
}

#ifdef SP_GAME
static void JoltRag_Blows(const int n, joltRag_t& r, gentity_t* ent)
{
	float* v = ent->client->ps.velocity;
	// 2026-12-22: by what was added, not by how much faster it is now - a push or a pull against the way a body flew made
	// its speed smaller, and was not felt at all
	vec3_t blow = {};
	VectorSubtract(v, r.velSet, blow);
	if (VectorLength(blow) > JRAG_BLOW_LEAST && !JoltRag_Braked(v, r.velSet))
	{
		VectorScale(blow, JRAG_BLOW_TAKEN, blow);
		const float size = VectorLength(blow);
		if (size > JRAG_BLOW_MOST)
		{
			VectorScale(blow, JRAG_BLOW_MOST / size, blow);
		}
		for (int i = 0; i < MDR_PARTS; i++)
		{
			if (!(r.gone & 1 << i))
			{
				MDP_RagKick(n, i, blow, r.at[1][i]);
			}
		}
		MDP_RagWake(n);
	}
	VectorCopy(v, r.velSet);
}

// a body held up by a grip: its head goes where the grip carries it over about this long (s) - the grip yanks it up and
// stops dead, and its legs flew up over its head (md_physics.cpp MDP_RagHold)
constexpr float JRAG_GRIP_LAG = 0.1f;
// ... and up no faster than this (units / s, 7 m/s): stopped from more, the legs swing on up over the head (jp_jr22, at
// 600). To a side and down faster (JRAG_GRIP_SPEED): at 5 m/s and 0.2 s there too, the body hung 30 .. 80 units behind
// the grip of one who ran with it, 177 as he lifted it - a sack (DH 2026-12-12: "ist es normal das die leichen so schwer
// sind", his film 15:37)
constexpr float JRAG_GRIP_RISE = 280.0f;
constexpr float JRAG_GRIP_SPEED = 500.0f;
// a body dragged by the hand: the hand goes to his over about this long (s) - led there in one step it tore the arm
// up off the body (jp_jr19: the forearm at 992 units / s, the elbow 7.7 units apart)
constexpr float JRAG_DRAG_LAG = 0.15f;
constexpr float JRAG_DRAG_SPEED = 300.0f; // (units / s: one runs with a body in his hand no faster)
// ... and he lets go when its hand stays this far (units) behind where he leads it: the body is caught on something
constexpr float JRAG_DRAG_CAUGHT = 24.0f;

// how much it holds itself now (MDP_RagStiffness): a dying body a little, less and less (g_joltRagDying, gone after
// JRAG_DYING_FADE ms); one knocked down, alive, more as he falls (g_joltRagKnock), less as he lies (g_joltRagKnockRest after
// JRAG_KNOCK_FADE ms) - and killed so, his hold fades as a dying one's from what it was
constexpr float JRAG_DYING_FADE = 400.0f;
constexpr float JRAG_KNOCK_FADE = 700.0f;
// one a heavy thing knocks down and goes on into (G_JoltRagStruck) holds nothing so long (ms): his legs fold under the
// weight that comes down on him - holding himself as one who falls, he stood it off as a column, a crate dropped on his head
// stopped dead on it and slid off him as he went over at last (jp_bury5: 219 units / s to 0 in one step)
constexpr int JRAG_STRUCK_LIMP = 500;

// how much one knocked down, alive, holds himself
static float JoltRag_LivingHold(const joltRag_t& r)
{
	const float rest = g_joltRagKnockRest->value;
	if (r.struck)
	{
		return level.time - r.made < JRAG_STRUCK_LIMP ? 0.0f : rest;
	}
	const float t = (level.time - r.made) / JRAG_KNOCK_FADE;
	return t >= 1.0f ? rest : g_joltRagKnock->value + (rest - g_joltRagKnock->value) * (t > 0.0f ? t : 0.0f);
}

static float JoltRag_Hold(joltRag_t& r, const gentity_t* ent)
{
	if (ent->health > 0)
	{
		return JoltRag_LivingHold(r);
	}
	if (r.living && !r.diedAt)
	{
		r.diedAt = level.time;
		r.diedHold = JoltRag_LivingHold(r);
	}
	const float from = r.diedAt ? r.diedHold : g_joltRagDying->value;
	const float hold = from * (1.0f - (level.time - (r.diedAt ? r.diedAt : r.made)) / JRAG_DYING_FADE);
	return hold > 0.0f ? hold : 0.0f;
}

// does a box (a crate: its middle, half its size, its angles as it lies) lie on his ragdoll - on his trunk or his legs, not
// only on an arm, his head, a foot (G_ThingsPinning, g_things.cpp)? On the middle of one of those parts, that is: the middle
// is under the box's underside, at most JRAG_UNDER_GAP below it (a part's thickness: they touch)
constexpr float JRAG_UNDER_GAP = 14.0f;
#else
static void JoltRag_Blows(const int n, joltRag_t* r, gentity_t* ent)
{
	float* v = ent->client->ps.velocity;
	vec3_t blow;
	// 2026-12-22: by what was added, not by how much faster it is now (as single player)
	VectorSubtract(v, r->velSet, blow);
	if (VectorLength(blow) > JRAG_BLOW_LEAST && !JoltRag_Braked(v, r->velSet))
	{
		float size;
		int i;
		VectorScale(blow, JRAG_BLOW_TAKEN, blow);
		size = VectorLength(blow);
		if (size > JRAG_BLOW_MOST)
		{
			VectorScale(blow, JRAG_BLOW_MOST / size, blow);
		}
		for (i = 0; i < MDR_PARTS; i++)
		{
			if (!(r->gone & 1 << i))
			{
				MDP_RagKick(n, i, blow, r->at[i]);
			}
		}
		MDP_RagWake(n);
	}
	VectorCopy(v, r->velSet);
}

// a body held up by a grip: its head goes where the grip carries it (as single player: up slower than to a side)
#define JRAG_GRIP_LAG 0.1f
#define JRAG_GRIP_RISE 280.0f
#define JRAG_GRIP_SPEED 500.0f

// how much it holds itself now (as single player)
#define JRAG_DYING_FADE 400.0f
#define JRAG_KNOCK_FADE 700.0f
#define JRAG_STRUCK_LIMP 500

static float JoltRag_LivingHold(const joltRag_t* r)
{
	const float rest = g_joltRagKnockRest.value;
	float t;
	if (r->struck)
	{
		return level.time - r->made < JRAG_STRUCK_LIMP ? 0.0f : rest;
	}
	t = (level.time - r->made) / JRAG_KNOCK_FADE;
	return t >= 1.0f ? rest : g_joltRagKnock.value + (rest - g_joltRagKnock.value) * (t > 0.0f ? t : 0.0f);
}

static float JoltRag_Hold(joltRag_t* r, const gentity_t* ent)
{
	float from, hold;
	if (ent->health > 0)
	{
		return JoltRag_LivingHold(r);
	}
	if (r->living && !r->diedAt)
	{
		r->diedAt = level.time;
		r->diedHold = JoltRag_LivingHold(r);
	}
	from = r->diedAt ? r->diedHold : g_joltRagDying.value;
	hold = from * (1.0f - (level.time - (r->diedAt ? r->diedAt : r->made)) / JRAG_DYING_FADE);
	return hold > 0.0f ? hold : 0.0f;
}

// does a box (a crate: its middle, half its size, its angles as it lies) lie on his ragdoll's trunk or legs (as single
// player G_JoltRagUnder)?
#define JRAG_UNDER_GAP 14.0f
#endif

qboolean G_JoltRagUnder(const gentity_t* ent, const vec3_t centre, const vec3_t half, const vec3_t angles)
{
#ifdef SP_GAME
	if (!G_JoltRagged(ent))
	{
		return qfalse;
	}
	const joltRag_t& r = s_jrag[ent->s.number];
	vec3_t axis[3] = {};
#else
	static const int pinned_parts[] = { MDR_PELVIS, MDR_BELLY, MDR_CHEST, MDR_THIGH_R, MDR_SHIN_R, MDR_THIGH_L, MDR_SHIN_L };
	const joltRag_t* r = NULL;
	vec3_t axis[3];
	int down = 0, i, p;
	float up;
	if (!G_JoltRagged(ent))
	{
		return qfalse;
	}
	r = &s_jrag[ent->s.number];
#endif
	AngleVectors(angles, axis[0], axis[1], axis[2]);
#ifdef SP_GAME
	int down = 0; // (the axis it lies on: the one most upright)
	for (int i = 1; i < 3; i++)
	{
#else
	for (i = 1; i < 3; i++)
	{
#endif
		if (fabsf(axis[i][2]) > fabsf(axis[down][2]))
		{
			down = i;
		}
	}
	if (fabsf(axis[down][2]) < 0.5f)
	{
		return qfalse; // (on an edge)
	}
#ifdef SP_GAME
	const float up = axis[down][2] > 0.0f ? 1.0f : -1.0f;
	static const int pinned_parts[] = { MDR_PELVIS, MDR_BELLY, MDR_CHEST, MDR_THIGH_R, MDR_SHIN_R, MDR_THIGH_L, MDR_SHIN_L };
	for (const int p : pinned_parts)
	{
		if (r.gone & 1 << p)
		{
#else
	up = axis[down][2] > 0.0f ? 1.0f : -1.0f;
	for (p = 0; p < (int)(sizeof pinned_parts / sizeof pinned_parts[0]); p++)
	{
		vec3_t d;
		qboolean over = qtrue;
		float under;
		if (r->gone & 1 << pinned_parts[p])
		{
#endif
			continue; // (cut off: a crate on it does not hold the body)
		}
#ifdef SP_GAME
		vec3_t d = {};
		VectorSubtract(r.at[1][p], centre, d);
		qboolean over = qtrue;
		for (int i = 0; i < 3; i++)
		{
#else
		VectorSubtract(r->at[pinned_parts[p]], centre, d);
		for (i = 0; i < 3; i++)
		{
#endif
			if (i != down && fabsf(DotProduct(d, axis[i])) > half[i] + 2.0f)
			{
				over = qfalse;
			}
		}
#ifdef SP_GAME
		const float under = -DotProduct(d, axis[down]) * up - half[down]; // (how far the part's middle is under its underside)
#else
		under = -DotProduct(d, axis[down]) * up - half[down];
#endif
		if (over && under > -4.0f && under < JRAG_UNDER_GAP)
		{
			return qtrue;
		}
	}
	return qfalse;
}

// a heavy thing knocked him down and goes on into him (Jolt_Knocked, g_things.cpp): his ragdoll, made just now, is limp
// (JRAG_STRUCK_LIMP) - it folds under the thing and round it - and then holds itself as one who lies
void G_JoltRagStruck(const gentity_t* ent)
{
#ifdef SP_GAME
	if (!G_JoltRagged(ent))
	{
		return;
	}
	joltRag_t& r = s_jrag[ent->s.number];
	r.struck = qtrue;
#else
	joltRag_t* r = NULL;
	if (!G_JoltRagged(ent))
	{
		return;
	}
	r = &s_jrag[ent->s.number];
	r->struck = qtrue;
#endif
	MDP_RagStiffness(ent->s.number, JoltRag_Hold(r, ent));
}

#ifdef SP_GAME
// The head of a held body is led to the entity's origin and the place the head had from it when the grip took it - the
// origin as a ragdoll lies 20 over the head (where the model is drawn from). Held down at the floor (the grip's point in
// it: looking down at him) the place went 16 into the floor: the head was pulled in and stayed there, and the hand's look
// at it met the floor - the grip let go at once and never took him again (DH 2026-12-12, jp_body3). The place is where a
// box of the head's size gets to from where the head is now (else from the origin), short of the world and solid things.
constexpr float JRAG_HEAD_FREE = 4.4f; // (the head ball's radius)

static void JoltRag_HeadFree(const gentity_t* ent, const joltRag_t& r, vec3_t target)
{
#else
// The head of a held body is led to the entity's origin and the place the head had from it when the grip took it (as
// single player JoltRag_HeadFree): the origin lies over the head, and held down at the floor the place went 16 into it - the
// head was pulled in and stayed there (DH 2026-12-12). The place is where a box of the head's size gets to from where the
// head is now (else from the origin), short of the world and solid things.
#define JRAG_HEAD_FREE 4.4f // (the head ball's radius)

static void JoltRag_HeadFree(const gentity_t* ent, const joltRag_t* r, vec3_t target)
{
#endif
	const vec3_t mins = { -JRAG_HEAD_FREE, -JRAG_HEAD_FREE, -JRAG_HEAD_FREE };
	const vec3_t maxs = { JRAG_HEAD_FREE, JRAG_HEAD_FREE, JRAG_HEAD_FREE };
#ifdef SP_GAME
	const float* from[2] = { r.at[1][r.leadPart], ent->client->ps.origin };
	for (const float* start : from)
	{
		if (start == r.at[1][r.leadPart] && !r.time[1])
		{
			continue; // (made this frame: its parts not read yet)
		}
		trace_t tr;
		gi.trace(&tr, start, mins, maxs, target, ent->s.number, MASK_SOLID, static_cast<EG2_Collision>(0), 0);
#else
	const float* from[2];
	int i;
	from[0] = r->haveBox ? r->at[r->leadPart] : NULL; // (made this frame: its parts not read yet)
	from[1] = ent->client->ps.origin;
	for (i = 0; i < 2; i++)
	{
		trace_t tr;
		if (!from[i])
		{
			continue;
		}
		trap->Trace(&tr, from[i], mins, maxs, target, ent->s.number, MASK_SOLID, qfalse, 0, 0);
#endif
		if (!tr.startsolid && !tr.allsolid)
		{
			VectorCopy(tr.endpos, target);
			return;
		}
	}
}

#ifdef SP_GAME
// DH 2026-12-15: the part a grip holds a body up by - its head; without one (cut off) the highest part of the trunk that
// is left: the chest, the belly, the pelvis
static int JoltRag_LeadPart(const joltRag_t& r)
{
	for (const int part : { MDR_HEAD, MDR_CHEST, MDR_BELLY, MDR_PELVIS })
	{
		if (!(r.gone & 1 << part))
		{
			return part;
		}
	}
	return MDR_PELVIS;
}

extern qboolean G_ReleaseEntity(const gentity_t* grabber);
#else
// DH 2026-12-15: the part a grip holds a body up by - its head; without one (cut off) the highest part of the trunk that
// is left: the chest, the belly, the pelvis (as single player)
static int JoltRag_LeadPart(const joltRag_t* r)
{
	static const int order[] = { MDR_HEAD, MDR_CHEST, MDR_BELLY, MDR_PELVIS };
	int i;
	for (i = 0; i < (int)(sizeof order / sizeof order[0]); i++)
	{
		if (!(r->gone & 1 << order[i]))
		{
			return order[i];
		}
	}
	return MDR_PELVIS;
}
#endif

// before the world's step: held ones are led, cut limbs taken out, a dying body's hold fades
void G_JoltRagBeforeStep(const float frame)
{
#ifdef SP_GAME
	// who walks (JoltRag_Steps)
	static const gentity_t* walkers[MAX_GENTITIES]; // (static: too big for the stack)
	int walker_count = 0;
	for (int n = 0; n < globals.num_entities && n < ENTITYNUM_WORLD; n++)
	{
		const gentity_t* e = &g_entities[n];
#else
	static gentity_t* walkers[MAX_GENTITIES]; // (static: too big for the stack)
	int walker_count = 0, n;
	const qboolean on = G_JoltRagsOn();
	for (n = 0; n < level.num_entities && n < ENTITYNUM_WORLD; n++)
	{
		gentity_t* e = &g_entities[n];
#endif
		if (e->inuse && e->client && e->health > 0 && e->SHR_linked && !G_JoltRagged(e) // (one knocked down who falls does not walk)
			&& e->client->ps.velocity[0] * e->client->ps.velocity[0] + e->client->ps.velocity[1] * e->client->ps.velocity[1]
			>= JRAG_STEP_SPEED * JRAG_STEP_SPEED)
		{
			walkers[walker_count++] = e;
		}
	}
#ifdef SP_GAME
	for (int n = 0; n < globals.num_entities && n < MAX_GENTITIES; n++)
	{
		joltRag_t& r = s_jrag[n];
		if (r.state == JRAG_NONE)
		{
			continue;
		}
		gentity_t* ent = &g_entities[n];
		if (!ent->inuse || r.stamp != ent->freetime || !ent->client)
		{
#else
	for (n = 0; n < level.num_entities && n < MAX_GENTITIES; n++)
	{
		joltRag_t* r = &s_jrag[n];
		gentity_t* ent = &g_entities[n];
		int holder_held;
		if (r->state != JRAG_NONE && (!ent->inuse || r->stamp != ent->freetime || !ent->client && !r->body))
		{
#endif
			JoltRag_End(n, qfalse); // gone, or the number has a new body
#ifdef SP_GAME
			continue;
		}
		if (r.state != JRAG_ON)
		{
			continue;
		}
		if (!MDP_RagHas(n) || ent->health > 0 && !G_RagFalling(ent))
		{
#else
		}
		if (r->body && r->state == JRAG_ON)
		{
			// a player's body left behind: it lies on, holds itself less and less, the living kick its limbs - nothing else
			// (no grip leads it, no blow reaches it through a speed of its own: it has no client)
			if (!on || !MDP_RagHas(n))
			{
				JoltRag_End(n, qtrue);
				continue;
			}
			MDP_RagStiffness(n, JoltRag_Hold(r, ent));
			JoltRag_TakeCuts(n, r, r->gone | JoltRag_GoneParts(ent)); // (only more: what was cut off the player stays off)
			JoltRag_Steps(n, r, walkers, walker_count);
			continue;
		}
		if (!ent->inuse || !ent->client || !ent->NPC && n >= MAX_CLIENTS)
		{
			continue;
		}
		if (!on)
		{
			if (r->state != JRAG_NONE)
			{
#endif
			JoltRag_End(n, qtrue); // (the world cleared - made anew when it is drawn -, alive again)
#ifdef SP_GAME
			continue;
		}
		if (ent->health > 0)
		{
			ent->client->ps.pm_flags |= PMF_RAG_LYING; // (walkers go through him, as through the dead - sv_world.cpp)
		}
		MDP_RagStiffness(n, JoltRag_Hold(r, ent));
		// limbs that have been cut off
		const int gone = JoltRag_GoneParts(ent);
		if (gone != r.gone)
		{
			for (int i = 0; i < MDR_PARTS; i++)
			{
				if ((gone ^ r.gone) & 1 << i)
				{
					MDP_RagPartOff(n, i, gone & 1 << i ? 1 : 0);
				}
			}
			r.gone = gone;
			MDP_RagWake(n);
		}
		// held up by a grip: by its head, where the grip carries the entity (wp_saber.cpp moves the entity's origin to its
		// point, as G_RagGripHang hangs the old ragdoll from it). Dragged: by the right hand, at the hand of who drags it - the
		// origin stays the body's own (G_BodyDragUpdate's pull, from the body's middle to his hand, would else move it on and
		// on: the middle is the physics', it does not go with the origin)
		const int holder = ent->client->ps.heldByClient;
		const gentity_t* dragger = holder >= 0 && holder < ENTITYNUM_WORLD && g_entities[holder].inuse && g_entities[holder].client
			? &g_entities[holder] : nullptr;
		// DH 2026-12-15: a body without its head - the legs of one cut through the trunk, taken up by a grip later; one whose
		// neck was cut in the grip - is held by the highest part of its trunk that is left (JoltRag_LeadPart). It was not
		// led at all: the grip held it, and it lay where it lay. (A held body cut through the trunk is let go -
		// g_combat.cpp G_HeldBodyGripToPiece: the piece is what the grip holds then.)
		if (G_RagHeldUp(ent))
		{
			float head[3], turn[4];
			const int part = JoltRag_LeadPart(r);
			if (!r.led || r.leadPart != part)
			{
				MDP_RagPart(n, part, head, turn);
				VectorSubtract(head, ent->client->ps.origin, r.leadHead);
				r.leadPart = part;
				r.led = qtrue;
			}
			vec3_t target = {};
			VectorAdd(ent->client->ps.origin, r.leadHead, target);
			JoltRag_HeadFree(ent, r, target);
			MDP_RagHold(n, part, part == MDR_HEAD ? r.headAt : r.holdAt[part], target, JRAG_GRIP_LAG, JRAG_GRIP_SPEED, JRAG_GRIP_RISE, frame);
			VectorCopy(ent->client->ps.velocity, r.velSet); // (the grip's speed is no blow)
			continue;
		}
		r.led = qfalse;
		if (dragger && !(r.gone & 1 << MDR_FOREARM_R) && MDP_RagHeld(n) == MDR_FOREARM_R && MDP_RagHeldStretch(n) > JRAG_DRAG_CAUGHT)
		{
			// (G_BodyDragUpdate's own rule - his hand more than 64 from the body's middle - is the old ragdoll's, which
			// it pulled to his hand whole: this one hangs on its hand, arm up, the trunk dragged behind)
			G_ReleaseEntity(dragger);
			dragger = nullptr;
		}
		if (dragger && !(r.gone & 1 << MDR_FOREARM_R))
		{
			MDP_RagHold(n, MDR_FOREARM_R, r.handAt, dragger->client->renderInfo.handRPoint, JRAG_DRAG_LAG, JRAG_DRAG_SPEED, 0.0f, frame); // (in his hand)
			VectorCopy(ent->client->ps.velocity, r.velSet); // (G_BodyDragUpdate's pull is no blow)
			continue;
		}
#else
			}
			continue;
		}
		if (ent->health <= 0 && r->state != JRAG_ON && (ent->client->ps.pm_type == PM_DEAD || ent->client->ps.eFlags & EF_DEAD))
		{
			JoltRag_Dead(ent); // (dead: not one just spawned, whose health is not given yet)
			continue;
		}
		if (r->state == JRAG_OLD && !G_RagFalling(ent))
		{
			memset(r, 0, sizeof * r); // (alive and up: the next fall may be one - the physics had its 64 then)
			continue;
		}
		if (r->state != JRAG_ON)
		{
			continue;
		}
		if (!MDP_RagHas(n) || ent->health > 0 && !G_RagFalling(ent) || ent->waterlevel >= 2
			|| ent->client->ps.eFlags2 & EF2_HELD_BY_MONSTER)
		{
			JoltRag_End(n, qtrue); // (the world cleared, alive again, in water, in a creature's hand: the clients' ragdoll)
			continue;
		}
		MDP_RagStiffness(n, JoltRag_Hold(r, ent));
		JoltRag_TakeCuts(n, r, JoltRag_GoneParts(ent)); // (limbs cut off the body as it lies)
		// held up by a grip (w_force.c DoGripCorpse moves the entity's origin to the grip's point): by its head. (A held body
		// cut through the trunk is let go - g_combat.c G_HeldBodyGripToPieceMP: the piece is what the grip holds then.)
		// DH 2026-12-15: a body without its head - the legs of one cut through the trunk, taken up by a grip later; one whose
		// neck was cut in the grip - is held by the highest part of its trunk that is left (JoltRag_LeadPart). It was not
		// led at all: the grip held it, and it lay where it lay.
		holder_held = ent->client->ps.userInt3 & 1 << FLAG_RAGHELD ? qtrue : qfalse;
		if (holder_held)
		{
			float head[3], turn[4];
			vec3_t target;
			const int part = JoltRag_LeadPart(r);
			if (!r->led || r->leadPart != part)
			{
				MDP_RagPart(n, part, head, turn);
				VectorSubtract(head, ent->client->ps.origin, r->leadHead);
				r->leadPart = part;
				r->led = qtrue;
			}
			VectorAdd(ent->client->ps.origin, r->leadHead, target);
			JoltRag_HeadFree(ent, r, target);
			MDP_RagHold(n, part, part == MDR_HEAD ? r->headAt : r->holdAt[part], target, JRAG_GRIP_LAG, JRAG_GRIP_SPEED, JRAG_GRIP_RISE, frame);
			VectorCopy(ent->client->ps.velocity, r->velSet); // (the grip's speed is no blow)
			continue;
		}
		r->led = qfalse;
#endif
		if (MDP_RagHeld(n) >= 0)
		{
			MDP_RagHold(n, -1, NULL, NULL, 0.0f, 0.0f, 0.0f, frame); // let go: it falls on with the speed it was led at
		}
		JoltRag_Blows(n, r, ent);
		JoltRag_Steps(n, r, walkers, walker_count);
	}
}

#ifdef SP_GAME
// A ragdoll's box takes in its parts as they lie now (DH 2026-12-11, jp_jr11: its legs lay outside the corpse's upright box
// - the engine looks for a hit on the model only where a trace meets that box, a blade or a shot at them went through).
// Never smaller than the box pmove gives the body; while it is still solid to walkers (CONTENTS_BODY) no higher either:
// they step over it as before. 'fresh': pmove has just run (g_active.cpp) - its height is kept as the box's (a body's is
// lower); its other sides are the box the body had as it was made: pmove does not set them, it keeps them as they are -
// taken from it, the box only ever grew (one knocked down stood up 79 units wide, jp_box1).
constexpr float JRAG_BOX_SLACK = 8.0f; // units round the parts' middles: the thickest part's half (the chest's 6.8) and a little

void G_JoltRagBox(gentity_t* ent, const qboolean fresh)
{
	if (!ent || !ent->client || !G_JoltRagged(ent))
	{
		return;
	}
	joltRag_t& r = s_jrag[ent->s.number];
	if (fresh && (!r.boxSet || ent->maxs[2] != r.boxTop))
	{
		r.baseMaxs[2] = ent->maxs[2]; // (pmove set a height - a body's is not set again each frame)
	}
	if (!r.haveBox)
	{
		return;
	}
	const int axes = ent->contents & CONTENTS_BODY ? 2 : 3;
	for (int k = 0; k < 3; k++)
	{
		const float lo = r.boxLo[k] - JRAG_BOX_SLACK - ent->currentOrigin[k];
		const float hi = r.boxHi[k] + JRAG_BOX_SLACK - ent->currentOrigin[k];
		ent->mins[k] = k < axes && lo < r.baseMins[k] ? lo : r.baseMins[k];
		ent->maxs[k] = k < axes && hi > r.baseMaxs[k] ? hi : r.baseMaxs[k];
	}
	r.boxTop = ent->maxs[2];
	r.boxSet = qtrue;
}
#else
// A ragdoll's box takes in its parts as they lie now (as single player G_JoltRagBox): never smaller than the box pmove gives
// the body. A living one (CONTENTS_BODY: the living bump into it) keeps pmove's box - walked into, it is a wall; a body takes
// them in every way: a blade, a shot at its limbs meets them.
#define JRAG_BOX_SLACK 8.0f

void G_JoltRagBox(gentity_t* ent, const qboolean fresh)
{
	joltRag_t* r = NULL;
	int axes, k;
	if (!ent || !G_JoltRagged(ent))
	{
		return;
	}
	r = &s_jrag[ent->s.number];
	if (fresh && (!r->boxSet || ent->r.maxs[2] != r->boxTop))
	{
		r->baseMaxs[2] = ent->r.maxs[2];
	}
	if (!r->haveBox)
	{
		return;
	}
	axes = ent->r.contents & CONTENTS_BODY ? 0 : 3;
	for (k = 0; k < 3; k++)
	{
		const float lo = r->boxLo[k] - JRAG_BOX_SLACK - ent->r.currentOrigin[k];
		const float hi = r->boxHi[k] + JRAG_BOX_SLACK - ent->r.currentOrigin[k];
		ent->r.mins[k] = k < axes && lo < r->baseMins[k] ? lo : r->baseMins[k];
		ent->r.maxs[k] = k < axes && hi > r->baseMaxs[k] ? hi : r->baseMaxs[k];
	}
	r->boxTop = ent->r.maxs[2];
	r->boxSet = qtrue;
}
#endif

// How a living one's ragdoll lies (G_RagFallGetUp, g_main.cpp): its hips and chest, and the way the front of its body
// looks (not of length 1) - its spine across the hips from left to right. qfalse: he is no ragdoll of the physics.
qboolean G_JoltRagLies(const gentity_t* ent, vec3_t hips, vec3_t chest, vec3_t front)
{
#ifndef SP_GAME
	const joltRag_t* r = NULL;
	vec3_t spine, left, right;
#endif
	if (!G_JoltRagged(ent) || !MDP_RagHas(ent->s.number))
	{
		return qfalse;
	}
#ifdef SP_GAME
	const joltRag_t& r = s_jrag[ent->s.number];
	VectorCopy(r.at[1][MDR_PELVIS], hips);
	VectorCopy(r.at[1][MDR_CHEST], chest);
	vec3_t spine = {}, left = {}, right = {};
	VectorSubtract(chest, hips, spine);
	JR_Rotate(r.turn[1][MDR_PELVIS], r.bone0[MDR_B_PELVIS][1], left); // (the pelvis' y: to its left)
#else
	r = &s_jrag[ent->s.number];
	VectorCopy(r->at[MDR_PELVIS], hips);
	VectorCopy(r->at[MDR_CHEST], chest);
	VectorSubtract(chest, hips, spine);
	JR_Rotate(r->turn[MDR_PELVIS], r->bone0[MDR_B_PELVIS][1], left); // (the pelvis' y: to its left)
#endif
	VectorScale(left, -1.0f, right);
	CrossProduct(spine, right, front);
	return qtrue;
}

#ifndef SP_GAME
// DH 2026-12-15 (as single player WP_GripFindLimb, g_gripCutBodies): where a body of the physics lies, for Force Grip's and
// Force Grasp's search near the aim (w_force.c WP_GripFindNearMP). Single player looks for a dead body at its pelvis,
// legs, chest and head as they are drawn; here the server knows them as the parts lie: the pelvis, each leg's thigh,
// shin and foot, the chest and the head - not a part that is cut off. 0: not a body of the physics (the clients' own
// ragdoll: the server does not know where its limbs are).
int G_JoltRagPoints(const gentity_t* ent, vec3_t* out, const int most)
{
	static const int parts[] = { MDR_PELVIS, MDR_THIGH_R, MDR_SHIN_R, MDR_FOOT_R, MDR_THIGH_L, MDR_SHIN_L, MDR_FOOT_L, MDR_CHEST, MDR_HEAD };
	const joltRag_t* r = NULL;
	int n = 0, i = 0;
	if (!G_JoltRagged(ent) || !MDP_RagHas(ent->s.number))
	{
		return 0;
	}
	r = &s_jrag[ent->s.number];
	for (i = 0; i < (int)(sizeof parts / sizeof parts[0]) && n < most; i++)
	{
		if (r->gone & 1 << parts[i])
		{
			continue; // (cut off: it is no longer the body - G_JoltRagFrame)
		}
		VectorCopy(r->at[parts[i]], out[n]);
		n++;
	}
	return n;
}
#endif

// Where one who lay there stands up: his box ('mins' / 'maxs', pmove's) over 'hips', on what is under them - by a wall,
// under a crate, where it does not fit: as near to them as it does (a little round about them), else at 'from' (where he
// stood as he fell, if given), else over them all the same (pmove does what it can)
static void JoltRag_StandPlace(const gentity_t* ent, const vec3_t hips, const vec3_t mins, const vec3_t maxs, const float* from,
	vec3_t place)
{
#ifdef SP_GAME
	const int mask = ent->clipmask ? ent->clipmask : MASK_NPCSOLID;
	const float top = hips[2] + 4.0f - mins[2]; // (the box's bottom a little over the hips' middle)
#endif
	static const float round[][2] = { { 0.0f, 0.0f },{ 16.0f, 0.0f },{ -16.0f, 0.0f },{ 0.0f, 16.0f },{ 0.0f, -16.0f },
		{ 32.0f, 0.0f },{ -32.0f, 0.0f },{ 0.0f, 32.0f },{ 0.0f, -32.0f },{ 23.0f, 23.0f },{ -23.0f, 23.0f },
		{ 23.0f, -23.0f },{ -23.0f, -23.0f } };
#ifdef SP_GAME
	for (const auto& d : round)
	{
		const vec3_t start = { hips[0] + d[0], hips[1] + d[1], top };
		const vec3_t end = { start[0], start[1], top - 64.0f };
		trace_t tr = {};
#else
	const int mask = ent->clipmask ? ent->clipmask : MASK_PLAYERSOLID;
	const float top = hips[2] + 4.0f - mins[2];
	trace_t tr;
	int i;
	for (i = 0; i < (int)(sizeof round / sizeof round[0]); i++)
	{
		vec3_t start, end;
		VectorSet(start, hips[0] + round[i][0], hips[1] + round[i][1], top);
		VectorSet(end, start[0], start[1], top - 64.0f);
		memset(&tr, 0, sizeof tr);
#endif
		SHR_Trace(&tr, start, mins, maxs, end, ent->s.number, mask);
		if (!tr.startsolid && !tr.allsolid)
		{
			VectorCopy(tr.endpos, place);
			return;
		}
	}
	if (from)
	{
#ifdef SP_GAME
		trace_t tr = {};
#else
		memset(&tr, 0, sizeof tr);
#endif
		SHR_Trace(&tr, from, mins, maxs, from, ent->s.number, mask);
		if (!tr.startsolid && !tr.allsolid)
		{
			VectorCopy(from, place);
			return;
		}
	}
	VectorSet(place, hips[0], hips[1], top);
}

// where a living one whose ragdoll of the physics lies will stand up (G_RagFallFrame: a crate there he shoves off first),
// and the box he will have (pmove's). qfalse: he is no such ragdoll
qboolean G_JoltRagStandAt(const gentity_t* ent, const float* from, vec3_t place, vec3_t mins, vec3_t maxs)
{
#ifndef SP_GAME
	const joltRag_t* r = NULL;
#endif
	if (!G_JoltRagged(ent) || !MDP_RagHas(ent->s.number))
	{
		return qfalse;
	}
#ifdef SP_GAME
	const joltRag_t& r = s_jrag[ent->s.number];
	VectorCopy(r.baseMins, mins);
	VectorCopy(r.baseMaxs, maxs);
	JoltRag_StandPlace(ent, r.at[1][MDR_PELVIS], mins, maxs, from, place);
	return qtrue;
}

/*
G_JoltRagRise - a living one knocked down gets up, or is got up (G_RagFallEndRag, g_main.cpp): his ragdoll ends, the bones
are the animation's again, and he stands where its hips lie (JoltRag_StandPlace) - his origin as a ragdoll was where the
model was drawn, low in the floor. 'from': where he stood as he fell (or null). 'forget': a living ragdoll nobody leads (a
loaded game: nothing of it was kept) - the bones a ragdoll of the physics turned are let go all the same, and he is put
out of the floor if he is in it.
*/
void G_JoltRagRise(gentity_t* ent, const float* from, const qboolean forget)
{
#else
	r = &s_jrag[ent->s.number];
	VectorCopy(r->baseMins, mins);
	VectorCopy(r->baseMaxs, maxs);
	JoltRag_StandPlace(ent, r->at[MDR_PELVIS], mins, maxs, from, place);
	return qtrue;
}

/*
G_JoltRagRise - a living one knocked down gets up (G_RagFallGetUp, g_combat.c): his ragdoll ends, the bones are the
animation's again, and he stands where its hips lie. 'from': where he stood as he fell (or null).
*/
void G_JoltRagRise(gentity_t* ent, const float* from)
{
	joltRag_t* r = NULL;
	vec3_t mins, maxs, hips, place;
#endif
	if (!ent || !ent->client || ent->s.number < 0 || ent->s.number >= MAX_GENTITIES)
	{
		return;
	}
#ifdef SP_GAME
	const int n = ent->s.number;
	joltRag_t& r = s_jrag[n];
	vec3_t mins = {}, maxs = {}, hips = {};
	if (G_JoltRagged(ent) && MDP_RagHas(n))
	{
		VectorCopy(r.baseMins, mins);
		VectorCopy(r.baseMaxs, maxs);
		VectorCopy(r.at[1][MDR_PELVIS], hips);
		JoltRag_End(n, qtrue);
	}
	else
	{
		if (G_JoltRagged(ent))
		{
			JoltRag_End(n, qtrue);
		}
		if (!forget)
		{
			return;
		}
		if (ent->playerModel >= 0 && ent->playerModel < ent->ghoul2.size())
		{
			for (int b = 0; b < MDR_TURNED; b++)
			{
				gi.G2API_StopBoneAngles(&ent->ghoul2[ent->playerModel], mdrBoneName[b]);
			}
		}
		trace_t tr = {};
		const int mask = ent->clipmask ? ent->clipmask : MASK_NPCSOLID;
		gi.trace(&tr, ent->client->ps.origin, ent->mins, ent->maxs, ent->client->ps.origin, n, mask, static_cast<EG2_Collision>(0), 0);
		if (!tr.startsolid && !tr.allsolid)
		{
			return;
		}
		VectorCopy(ent->mins, mins);
		VectorCopy(ent->maxs, maxs);
		VectorCopy(ent->client->ps.origin, hips);
		hips[2] += 4.0f; // (his origin is about where his hips lay)
	}
	vec3_t place = {};
#else
	r = &s_jrag[ent->s.number];
	if (!G_JoltRagged(ent))
	{
		if (r->state != JRAG_NONE && r->stamp == ent->freetime)
		{
			JoltRag_End(ent->s.number, qtrue);
		}
		return;
	}
	VectorCopy(r->baseMins, mins);
	VectorCopy(r->baseMaxs, maxs);
	VectorCopy(r->at[MDR_PELVIS], hips);
	JoltRag_End(ent->s.number, qtrue);
#endif
	JoltRag_StandPlace(ent, hips, mins, maxs, from, place);
	VectorCopy(mins, ent->SHR_mins);
	VectorCopy(maxs, ent->SHR_maxs);
	VectorCopy(place, ent->client->ps.origin);
	VectorCopy(place, ent->SHR_currentOrigin);
	VectorCopy(place, ent->s.pos.trBase);
	VectorClear(ent->client->ps.velocity);
	SHR_LinkEntity(ent);
}

#ifdef SP_GAME
// after the world's step: where the parts are now; the entity goes with its hips
void G_JoltRagFrame()
{
	for (int n = 0; n < globals.num_entities && n < MAX_GENTITIES; n++)
	{
		joltRag_t& r = s_jrag[n];
		if (r.state != JRAG_ON)
		{
			continue;
		}
		gentity_t* ent = &g_entities[n];
		if (!ent->inuse || r.stamp != ent->freetime || !ent->client || !MDP_RagHas(n))
		{
			continue; // (G_JoltRagBeforeStep ends it)
		}
		memcpy(r.at[0], r.at[1], sizeof r.at[0]);
		memcpy(r.turn[0], r.turn[1], sizeof r.turn[0]);
		r.time[0] = r.time[1];
		r.time[1] = level.time;
		for (int i = 0; i < MDR_PARTS; i++)
		{
			MDP_RagPart(n, i, r.at[1][i], r.turn[1][i]);
		}
		r.haveBox = qfalse;
		for (int i = 0; i < MDR_PARTS; i++)
		{
			if (r.gone & 1 << i)
			{
				continue; // (cut off: it is no longer the body)
			}
			for (int k = 0; k < 3; k++)
			{
				if (!r.haveBox || r.at[1][i][k] < r.boxLo[k])
				{
					r.boxLo[k] = r.at[1][i][k];
				}
				if (!r.haveBox || r.at[1][i][k] > r.boxHi[k])
				{
					r.boxHi[k] = r.at[1][i][k];
				}
			}
			r.haveBox = qtrue;
		}
		if (r.led || !r.haveOffset)
		{
			if (G_JoltRagLedPlace(ent, ent->currentOrigin))
			{
				ent->svFlags |= SVF_USE_CURRENT_ORIGIN;
			}
			G_JoltRagBox(ent, qfalse);
			gi.linkentity(ent);
			continue; // (its ps.origin is pmove's: the grip, the drag move it)
		}
		ent->svFlags &= ~SVF_USE_CURRENT_ORIGIN;
		vec3_t origin = {};
		JoltRag_ModelPlace(r, origin);
		VectorCopy(origin, ent->client->ps.origin);
		VectorCopy(origin, ent->currentOrigin);
		VectorCopy(origin, ent->s.pos.trBase);
		MDP_RagPartVelocity(n, MDR_PELVIS, ent->client->ps.velocity);
		VectorCopy(ent->client->ps.velocity, r.velSet);
		G_JoltRagBox(ent, qfalse);
		gi.linkentity(ent);
	}
}

// a new map, a loaded game: the physics world is empty
void G_JoltRagReset()
{
	memset(s_jrag, 0, sizeof s_jrag);
}

// The middle of his hips at 'time', between the last two steps as G_JoltRagDraw draws him (the camera at the player's own
// body, cg_view CG_BodyFocus). qfalse: he is no ragdoll of the physics.
qboolean G_JoltRagHips(const gentity_t* ent, const int time, vec3_t hips)
{
	if (!G_JoltRagged(ent) || !MDP_RagHas(ent->s.number))
	{
		return qfalse;
	}
	const joltRag_t& r = s_jrag[ent->s.number];
	float f = 1.0f;
	if (r.time[1] > r.time[0])
	{
		f = (time - r.time[0]) / static_cast<float>(r.time[1] - r.time[0]);
		f = f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f;
	}
	for (int k = 0; k < 3; k++)
	{
		hips[k] = r.at[0][MDR_PELVIS][k] + f * (r.at[1][MDR_PELVIS][k] - r.at[0][MDR_PELVIS][k]);
	}
	return qtrue;
}

/*
G_JoltRagDraw - the cgame, as it draws a body (CG_Player): its bones are turned as its parts lie now - between the last
two steps, as far as the drawn time is between them -, and 'origin' (cent->lerpOrigin) becomes the place the model is
drawn at, its pelvis on the hips part. 'angles': the ones it is drawn turned by.
*/
void G_JoltRagDraw(gentity_t* ent, float* origin, const float* angles)
{
	if (!G_JoltRagged(ent) || !MDP_RagHas(ent->s.number) || ent->playerModel < 0 || ent->playerModel >= ent->ghoul2.size())
	{
		return;
	}
	joltRag_t& r = s_jrag[ent->s.number];
	float f = 1.0f;
	if (r.time[1] > r.time[0])
	{
		f = (cg.time - r.time[0]) / static_cast<float>(r.time[1] - r.time[0]);
		f = f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f;
	}
	float at[MDR_PARTS][3], turn[MDR_PARTS][4];
	for (int i = 0; i < MDR_PARTS; i++)
	{
		for (int k = 0; k < 3; k++)
		{
			at[i][k] = r.at[0][i][k] + f * (r.at[1][i][k] - r.at[0][i][k]);
		}
		JR_Between(r.turn[0][i], r.turn[1][i], f, turn[i]);
	}
	vec3_t axis[3];
	AnglesToAxis(angles, axis);
	CGhoul2Info& g2 = ent->ghoul2[ent->playerModel];
	JoltRag_KeepFrozen(ent, r, cg.time);
	for (int b = 0; b < MDR_TURNED; b++)
	{
		// the bone's axes in the world: as made, turned as its part turned since; into the model's own axes (REPLACE: G2
		// puts the bone at the place its parent gives it, turned so)
		float cols[3][3];
		for (int k = 0; k < 3; k++)
		{
			JR_Rotate(turn[mdrBonePart[b]], r.bone0[b][k], cols[k]);
		}
		mdxaBone_t m = {};
		for (int i = 0; i < 3; i++)
		{
			for (int j = 0; j < 3; j++)
			{
				m.matrix[i][j] = DotProduct(axis[i], cols[j]);
			}
		}
		gi.G2API_SetBoneAnglesMatrix(&g2, mdrBoneName[b], m, BONE_ANGLES_REPLACE, nullptr, 0, cg.time);
	}
	r.drawn = qtrue;
	// where its pelvis is in the model (turned as drawn, from the model's origin): the model goes so that it is on the hips
	mdxaBone_t pm = {};
	const vec3_t none = { 0.0f, 0.0f, 0.0f };
	if (!gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, r.bolt[MDR_B_PELVIS], &pm, angles, none, cg.time, nullptr, ent->s.modelScale))
	{
		return;
	}
	const float lift = ent->s.modelScale[2] && ent->s.modelScale[2] != 1.0f ? 24.0f * (ent->s.modelScale[2] - 1.0f) : 0.0f; // (CG_Player)
	r.offset[0] = pm.matrix[0][3];
	r.offset[1] = pm.matrix[1][3];
	r.offset[2] = pm.matrix[2][3] + lift;
	r.haveOffset = qtrue;
	vec3_t pelvis = {}, off = {};
	JR_Rotate(turn[MDR_PELVIS], r.pelvisOff, off);
	VectorAdd(at[MDR_PELVIS], off, pelvis);
	VectorSubtract(pelvis, r.offset, origin);
}
#else
// the server's model turned as the parts lie, the model's origin from its pelvis bone found, the pose sent
static void JoltRag_Show(gentity_t* ent, joltRag_t* r)
{
	const int n = ent->s.number;
	float cols[MDR_TURNED][3][3];
	vec3_t angles, axis[3], pelvis, off, none;
	mdxaBone_t pm;
	gentity_t* p = NULL;
	int b, i, j, k;
	VectorSet(angles, 0.0f, ent->r.currentAngles[YAW], 0.0f); // (the server's traces turn the model so: sv_world.cpp)
	if (!r->body)
	{
		JoltRag_KeepFrozen(ent, r);
	}
	if ((r->set || r->body && r->shown) && r->shownYaw == angles[YAW] && !MDP_RagAwake(n))
	{
		return; // (it lies still: as it was shown)
	}
	r->shownYaw = angles[YAW];
	AnglesToAxis(angles, axis);
	for (b = 0; b < MDR_TURNED; b++)
	{
		float m[3][3];
		for (k = 0; k < 3; k++)
		{
			JR_Rotate(r->turn[mdrBonePart[b]], r->bone0[b][k], cols[b][k]);
		}
		if (r->body)
		{
			continue; // (a player's body left behind has no model on the server: only its pose is sent)
		}
		for (i = 0; i < 3; i++)
		{
			for (j = 0; j < 3; j++)
			{
				m[i][j] = DotProduct(axis[i], cols[b][j]);
			}
		}
		JoltRag_SetBone(ent, mdrBoneName[b], (const float(*)[3])m, BONE_ANGLES_REPLACE);
	}
	r->set = !r->body;
	r->shown = qtrue;
	VectorClear(none);
	memset(&pm, 0, sizeof pm);
	if (!r->body && trap->G2API_GetBoltMatrix(ent->ghoul2, 0, r->bolt[MDR_B_PELVIS], &pm, angles, none, level.time, NULL, ent->modelScale))
	{
		r->offset[0] = pm.matrix[0][3];
		r->offset[1] = pm.matrix[1][3];
		r->offset[2] = pm.matrix[2][3] + JoltRag_Lift(ent);
	}
	JR_Rotate(r->turn[MDR_PELVIS], r->pelvisOff, off);
	VectorAdd(r->at[MDR_PELVIS], off, pelvis);
	p = JoltRag_Pose(r, ent, JRP_MARK_ON);
	if (!p)
	{
		return;
	}
	if (p->s.pos.trType != TR_INTERPOLATE)
	{
		p->s.pos.trType = TR_INTERPOLATE;
	}
	VectorCopy(pelvis, p->s.pos.trBase);
	JRP_Write(&p->s, (const float(*)[3][3])cols);
	JoltRag_LinkPose(p, ent, pelvis);
}

// after the world's step: where the parts are now; the entity goes with its hips
void G_JoltRagFrame(void)
{
	int n, i, k;
	for (n = 0; n < level.num_entities && n < MAX_GENTITIES; n++)
	{
		joltRag_t* r = &s_jrag[n];
		gentity_t* ent = &g_entities[n];
		vec3_t origin;
		if (r->state != JRAG_ON || !ent->inuse || r->stamp != ent->freetime || !ent->client && !r->body || !MDP_RagHas(n))
		{
			continue; // (G_JoltRagBeforeStep ends it)
		}
		for (i = 0; i < MDR_PARTS; i++)
		{
			MDP_RagPart(n, i, r->at[i], r->turn[i]);
		}
		r->haveBox = qfalse;
		for (i = 0; i < MDR_PARTS; i++)
		{
			if (r->gone & 1 << i)
			{
				continue; // (cut off: it is no longer the body)
			}
			for (k = 0; k < 3; k++)
			{
				if (!r->haveBox || r->at[i][k] < r->boxLo[k])
				{
					r->boxLo[k] = r->at[i][k];
				}
				if (!r->haveBox || r->at[i][k] > r->boxHi[k])
				{
					r->boxHi[k] = r->at[i][k];
				}
			}
			r->haveBox = qtrue;
		}
		JoltRag_Show(ent, r);
		if (r->led)
		{
			G_JoltRagLedPlace(ent, ent->r.currentOrigin);
			G_JoltRagBox(ent, qfalse);
			trap->LinkEntity((sharedEntity_t*)ent);
			continue; // (its ps.origin is the grip's)
		}
		JoltRag_ModelPlace(r, origin);
		if (r->body)
		{
			VectorCopy(origin, ent->r.currentOrigin);
			VectorCopy(origin, ent->s.pos.trBase);
			G_JoltRagBox(ent, qfalse);
			trap->LinkEntity((sharedEntity_t*)ent);
			continue;
		}
		VectorCopy(origin, ent->client->ps.origin);
		VectorCopy(origin, ent->r.currentOrigin);
		VectorCopy(origin, ent->s.pos.trBase);
		MDP_RagPartVelocity(n, MDR_PELVIS, ent->client->ps.velocity);
		VectorCopy(ent->client->ps.velocity, r->velSet);
		G_JoltRagBox(ent, qfalse);
		trap->LinkEntity((sharedEntity_t*)ent);
	}
}

/*
G_JoltRagToBody - a player respawns (g_client.c MaintainBodyQueue): his ragdoll of the physics goes on as the body he
leaves behind ('body', CopyToBodyQue), lying as it lay; none (NULL, or it cannot) - it ends, before he spawns. Back before
his death animation has ended (he waits for no ragdoll in MP): his body becomes one now, from where it is.
*/
void G_JoltRagToBody(gentity_t* ent, gentity_t* body)
{
	const int from = ent ? ent->s.number : -1;
	const int to = body ? body->s.number : -1;
	joltRag_t* r = NULL;
	joltRag_t* t = NULL;
	if (from < 0 || from >= MAX_CLIENTS)
	{
		return;
	}
	r = &s_jrag[from];
	if (r->state == JRAG_NONE || r->stamp != ent->freetime)
	{
		return;
	}
	if (body && r->state == JRAG_WAIT && G_JoltRagsOn() && JoltRag_Fits(ent) && !JoltRag_Make(ent))
	{
		r->state = JRAG_OLD;
	}
	if (to > 0 && to < MAX_GENTITIES && to != from && s_jrag[to].state != JRAG_NONE)
	{
		JoltRag_End(to, qfalse); // (what was left of an entity that number had before)
	}
	if (to <= 0 || to >= MAX_GENTITIES || r->state != JRAG_ON || !MDP_RagHas(from) || !MDP_RagRenumber(from, to))
	{
		JoltRag_End(from, qtrue);
		return;
	}
	JoltRag_Unset(ent, r); // (his model on the server is the animation's again)
	t = &s_jrag[to];
	*t = *r;
	memset(r, 0, sizeof * r);
	t->stamp = body->freetime;
	t->body = qtrue;
	t->set = qfalse;
	t->shown = qfalse;
	t->led = qfalse;
	if (t->pose > 0 && t->pose < ENTITYNUM_WORLD && g_entities[t->pose].inuse && g_entities[t->pose].classname == jragPoseClass)
	{
		g_entities[t->pose].s.otherEntityNum = to; // (its clients draw the body so from now on)
	}
	else
	{
		t->pose = 0;
	}
	body->physicsObject = qfalse; // (it does not fall as a box: its parts lie)
	body->s.pos.trType = TR_INTERPOLATE;
	VectorClear(body->s.pos.trDelta);
}

// a new map, the physics world cleared (g_things.c Jolt_Reset): no ragdoll is left (their pose entities went with the map,
// or are freed here)
void G_JoltRagReset(void)
{
	int n;
	for (n = 0; n < MAX_GENTITIES; n++)
	{
		if (s_jrag[n].pose > 0)
		{
			JoltRag_FreePose(&s_jrag[n], n);
		}
	}
	memset(s_jrag, 0, sizeof s_jrag);
}
#endif
