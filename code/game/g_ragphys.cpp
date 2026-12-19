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
#include "g_local.h"
#include "g_functions.h"
#include "../cgame/cg_local.h"
#include "../ghoul2/ghoul2_gore.h"
#include "../../shared/game/md_physics.h"
#include "../../shared/game/md_ragbody.h"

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
	joltRagState_t state;
	int stamp; // the entity's 'freetime' when it was made: the same through one life of the entity number
	int made; // level.time
	int bolt[MDR_BONES];
	float bone0[MDR_TURNED][3][3]; // each turned bone's axes in the world as it was made
	float pelvisOff[3]; // the pelvis bone from the hips' middle, as made
	float handAt[3]; // the right hand, as made (a dragged body is led by it)
	float headAt[3]; // the middle of the head, as made
	// the parts after the last two steps: [0] the older
	int time[2];
	float at[2][MDR_PARTS][3];
	float turn[2][MDR_PARTS][4];
	float offset[3]; // the model is drawn at the pelvis bone - offset (as it was drawn last)
	qboolean haveOffset;
	qboolean drawn; // its bones carry the parts' turns (taken off when it ends)
	qboolean led; // held up by a grip: its origin is the grip's (pmove moves it there), the head is held at it
	float leadHead[3]; // ... the head from the entity's origin when the grip took it
	int leadPart; // ... the part it is held by: the head, or the highest part of the trunk that is left (JoltRag_LeadPart)
	float holdAt[MDR_PARTS][3]; // the middle of each part, as made (the point a grip holds it by)
	int gone; // the parts cut off (bits)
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
	// the two bones; the parts they go with (either cut off: not looked at)
	static const int along[][4] = {
		{ MDR_B_PELVIS, MDR_B_LOWER_LUMBAR, MDR_PELVIS, MDR_BELLY },{ MDR_B_THORACIC, MDR_B_CERVICAL, MDR_CHEST, MDR_HEAD },
		{ MDR_B_RHUMERUS, MDR_B_RRADIUS, MDR_UPPERARM_R, MDR_FOREARM_R },{ MDR_B_RRADIUS, MDR_B_RHAND, MDR_FOREARM_R, MDR_FOREARM_R },
		{ MDR_B_LHUMERUS, MDR_B_LRADIUS, MDR_UPPERARM_L, MDR_FOREARM_L },{ MDR_B_LRADIUS, MDR_B_LHAND, MDR_FOREARM_L, MDR_FOREARM_L },
		{ MDR_B_RFEMUR, MDR_B_RTIBIA, MDR_THIGH_R, MDR_SHIN_R },{ MDR_B_RTIBIA, MDR_B_RTALUS, MDR_SHIN_R, MDR_FOOT_R },
		{ MDR_B_LFEMUR, MDR_B_LTIBIA, MDR_THIGH_L, MDR_SHIN_L },{ MDR_B_LTIBIA, MDR_B_LTALUS, MDR_SHIN_L, MDR_FOOT_L } };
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
		int bone, from, part, mirror, mirrorFrom;
		float length;
	};
	static const mend_t chain[] = {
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
}

// it ends (alive again, the world cleared): the bones are the animation's again. 'touch': the entity is still the one
// it was made for (else its number has another body: nothing of it is touched)
static void JoltRag_End(const int n, const qboolean touch)
{
	joltRag_t& r = s_jrag[n];
	if (r.state == JRAG_ON)
	{
		MDP_RagRemove(n);
		if (touch)
		{
			gentity_t* ent = &g_entities[n];
			JoltRag_Undraw(ent, r);
			// its box is pmove's again (G_JoltRagBox took in the parts; pmove keeps a client's box as it is, but its height:
			// left so, one stood up with the widest box he had as he lay - nobody came near him, DH 2026-12-11)
			VectorCopy(r.baseMins, ent->mins);
			VectorCopy(r.baseMaxs, ent->maxs);
			if (ent->client)
			{
				ent->client->ps.pm_flags &= ~PMF_RAG_LYING;
			}
			if (ent->inuse && ent->linked)
			{
				gi.linkentity(ent);
			}
		}
	}
	memset(&r, 0, sizeof r);
}

// does a body become a ragdoll of the physics (g_joltRag, the physics' world - or the map not read yet)?
qboolean G_JoltRagsOn()
{
	return JoltRag_Cvars() && (G_ThingsJoltOn() || G_ThingsJoltPending()) ? qtrue : qfalse;
}

qboolean G_JoltRagged(const gentity_t* ent)
{
	if (!ent || ent->s.number < 0 || ent->s.number >= MAX_GENTITIES)
	{
		return qfalse;
	}
	const joltRag_t& r = s_jrag[ent->s.number];
	return r.state == JRAG_ON && r.stamp == ent->freetime && ent->inuse ? qtrue : qfalse;
}

// a Jolt ragdoll the game leaves to pmove (held up, dragged): pmove moves its origin
qboolean G_JoltRagLed(const gentity_t* ent)
{
	return G_JoltRagged(ent) && s_jrag[ent->s.number].led ? qtrue : qfalse;
}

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

qboolean G_JoltRagLeadPoint(const gentity_t* ent, vec3_t point)
{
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

qboolean G_JoltRagLeadBox(const gentity_t* ent, vec3_t mins, vec3_t maxs)
{
	if (!ent->client || !G_JoltRagLed(ent))
	{
		return qfalse;
	}
	VectorSet(mins, -JRAG_LEAD_BOX, -JRAG_LEAD_BOX, -JRAG_LEAD_BOX);
	VectorSet(maxs, JRAG_LEAD_BOX, JRAG_LEAD_BOX, JRAG_LEAD_BOX);
	trace_t tr;
	gi.trace(&tr, ent->client->ps.origin, mins, maxs, ent->client->ps.origin, ent->s.number, ent->clipmask | CONTENTS_FIGUREMOVE,
		static_cast<EG2_Collision>(0), 0);
	if (tr.startsolid || tr.allsolid)
	{
		VectorClear(mins);
		VectorClear(maxs);
	}
	return qtrue;
}

// constexpr: how long after his death a body becomes one at the latest (its death animation not known to end)
constexpr int JRAG_DEATH_LONGEST = 4000;

// has his death animation ended - he lies as it left him? (The animation timer does not run down while dead: pmove keeps
// it. The animation itself is asked: the frame it stands at against its last one. None running: it has.)
static qboolean JoltRag_DeathDone(gentity_t* ent)
{
	if (ent->playerModel < 0 || ent->playerModel >= ent->ghoul2.size())
	{
		return qtrue;
	}
	float frame = 0.0f, speed = 0.0f;
	int first = 0, last = 0, flags = 0;
	if (!gi.G2API_GetBoneAnim(&ent->ghoul2[ent->playerModel], "model_root", cg.time ? cg.time : level.time, &frame, &first, &last, &flags,
		&speed, nullptr))
	{
		return qtrue;
	}
	if (flags & BONE_ANIM_OVERRIDE_LOOP)
	{
		return qfalse; // (a death that loops: the longest wait)
	}
	return last >= first ? frame >= last - 1.01f ? qtrue : qfalse : frame <= last + 1.01f ? qtrue : qfalse;
}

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

// The animation stops where it is when the ragdoll is made: these bones carry it (all the others' places hang on them). An
// animation set after that - he dies as he lies knocked down, a death animation on a body already a ragdoll - would move
// the bones that are not turned with the parts under it again: the model was drawn up to 27 units off its parts (jp_kd4b,
// one killed lying). It is kept stopped each time the body is drawn.
static const char* const jragFrozenBone[3] = { "model_root", "lower_lumbar", "Motion" };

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

// the parts cut off (G_RagGoneEffectors' points) meet nothing any more: the limb is gone
static int JoltRag_GoneParts(const gentity_t* ent)
{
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
		parts |= 1 << MDR_CHEST | 1 << MDR_HEAD | 1 << MDR_UPPERARM_R | 1 << MDR_FOREARM_R | 1 << MDR_UPPERARM_L | 1 << MDR_FOREARM_L;
	}
	if (gone & CRagDollParams::RE_RHUMEROUS)
	{
		parts |= 1 << MDR_UPPERARM_R | 1 << MDR_FOREARM_R;
	}
	if (gone & (CRagDollParams::RE_RRADIUS | CRagDollParams::RE_RHAND))
	{
		parts |= 1 << MDR_FOREARM_R;
	}
	if (gone & CRagDollParams::RE_LHUMEROUS)
	{
		parts |= 1 << MDR_UPPERARM_L | 1 << MDR_FOREARM_L;
	}
	if (gone & (CRagDollParams::RE_LRADIUS | CRagDollParams::RE_LHAND))
	{
		parts |= 1 << MDR_FOREARM_L;
	}
	if (gone & CRagDollParams::RE_RFEMURYZ)
	{
		parts |= 1 << MDR_THIGH_R | 1 << MDR_SHIN_R | 1 << MDR_FOOT_R;
	}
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
		parts |= 1 << MDR_THIGH_L | 1 << MDR_SHIN_L | 1 << MDR_FOOT_L;
	}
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

static void JoltRag_Blows(const int n, joltRag_t& r, gentity_t* ent)
{
	float* v = ent->client->ps.velocity;
	if (VectorLength(v) > VectorLength(r.velSet) + JRAG_BLOW_LEAST)
	{
		vec3_t blow = {};
		VectorSubtract(v, r.velSet, blow);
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

qboolean G_JoltRagUnder(const gentity_t* ent, const vec3_t centre, const vec3_t half, const vec3_t angles)
{
	if (!G_JoltRagged(ent))
	{
		return qfalse;
	}
	const joltRag_t& r = s_jrag[ent->s.number];
	vec3_t axis[3] = {};
	AngleVectors(angles, axis[0], axis[1], axis[2]);
	int down = 0; // (the axis it lies on: the one most upright)
	for (int i = 1; i < 3; i++)
	{
		if (fabsf(axis[i][2]) > fabsf(axis[down][2]))
		{
			down = i;
		}
	}
	if (fabsf(axis[down][2]) < 0.5f)
	{
		return qfalse; // (on an edge)
	}
	const float up = axis[down][2] > 0.0f ? 1.0f : -1.0f;
	static const int pinned_parts[] = { MDR_PELVIS, MDR_BELLY, MDR_CHEST, MDR_THIGH_R, MDR_SHIN_R, MDR_THIGH_L, MDR_SHIN_L };
	for (const int p : pinned_parts)
	{
		if (r.gone & 1 << p)
		{
			continue;
		}
		vec3_t d = {};
		VectorSubtract(r.at[1][p], centre, d);
		qboolean over = qtrue;
		for (int i = 0; i < 3; i++)
		{
			if (i != down && fabsf(DotProduct(d, axis[i])) > half[i] + 2.0f)
			{
				over = qfalse;
			}
		}
		const float under = -DotProduct(d, axis[down]) * up - half[down]; // (how far the part's middle is under its underside)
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
	if (!G_JoltRagged(ent))
	{
		return;
	}
	joltRag_t& r = s_jrag[ent->s.number];
	r.struck = qtrue;
	MDP_RagStiffness(ent->s.number, JoltRag_Hold(r, ent));
}

// The head of a held body is led to the entity's origin and the place the head had from it when the grip took it - the
// origin as a ragdoll lies 20 over the head (where the model is drawn from). Held down at the floor (the grip's point in
// it: looking down at him) the place went 16 into the floor: the head was pulled in and stayed there, and the hand's look
// at it met the floor - the grip let go at once and never took him again (DH 2026-12-12, jp_body3). The place is where a
// box of the head's size gets to from where the head is now (else from the origin), short of the world and solid things.
constexpr float JRAG_HEAD_FREE = 4.4f; // (the head ball's radius)

static void JoltRag_HeadFree(const gentity_t* ent, const joltRag_t& r, vec3_t target)
{
	const vec3_t mins = { -JRAG_HEAD_FREE, -JRAG_HEAD_FREE, -JRAG_HEAD_FREE };
	const vec3_t maxs = { JRAG_HEAD_FREE, JRAG_HEAD_FREE, JRAG_HEAD_FREE };
	const float* from[2] = { r.at[1][r.leadPart], ent->client->ps.origin };
	for (const float* start : from)
	{
		if (start == r.at[1][r.leadPart] && !r.time[1])
		{
			continue; // (made this frame: its parts not read yet)
		}
		trace_t tr;
		gi.trace(&tr, start, mins, maxs, target, ent->s.number, MASK_SOLID, static_cast<EG2_Collision>(0), 0);
		if (!tr.startsolid && !tr.allsolid)
		{
			VectorCopy(tr.endpos, target);
			return;
		}
	}
}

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

extern qboolean G_ReleaseEntity(const gentity_t * grabber);

// before the world's step: held ones are led, cut limbs taken out, a dying body's hold fades
void G_JoltRagBeforeStep(const float frame)
{
	// who walks (JoltRag_Steps)
	static const gentity_t* walkers[MAX_GENTITIES]; // (static: too big for the stack)
	int walker_count = 0;
	for (int n = 0; n < globals.num_entities && n < ENTITYNUM_WORLD; n++)
	{
		const gentity_t* e = &g_entities[n];
		if (e->inuse && e->client && e->health > 0 && e->linked && !G_JoltRagged(e) // (one knocked down who falls does not walk)
			&& e->client->ps.velocity[0] * e->client->ps.velocity[0] + e->client->ps.velocity[1] * e->client->ps.velocity[1]
			>= JRAG_STEP_SPEED * JRAG_STEP_SPEED)
		{
			walkers[walker_count++] = e;
		}
	}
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
			JoltRag_End(n, qfalse); // gone, or the number has a new body
			continue;
		}
		if (r.state != JRAG_ON)
		{
			continue;
		}
		if (!MDP_RagHas(n) || ent->health > 0 && !G_RagFalling(ent))
		{
			JoltRag_End(n, qtrue); // (the world cleared - made anew when it is drawn -, alive again)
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
		if (MDP_RagHeld(n) >= 0)
		{
			MDP_RagHold(n, -1, nullptr, nullptr, 0.0f, 0.0f, 0.0f, frame); // let go: it falls on with the speed it was led at
		}
		JoltRag_Blows(n, r, ent);
		JoltRag_Steps(n, r, walkers, walker_count);
	}
}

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

// How a living one's ragdoll lies (G_RagFallGetUp, g_main.cpp): its hips and chest, and the way the front of its body
// looks (not of length 1) - its spine across the hips from left to right. qfalse: he is no ragdoll of the physics.
qboolean G_JoltRagLies(const gentity_t* ent, vec3_t hips, vec3_t chest, vec3_t front)
{
	if (!G_JoltRagged(ent) || !MDP_RagHas(ent->s.number))
	{
		return qfalse;
	}
	const joltRag_t& r = s_jrag[ent->s.number];
	VectorCopy(r.at[1][MDR_PELVIS], hips);
	VectorCopy(r.at[1][MDR_CHEST], chest);
	vec3_t spine = {}, left = {}, right = {};
	VectorSubtract(chest, hips, spine);
	JR_Rotate(r.turn[1][MDR_PELVIS], r.bone0[MDR_B_PELVIS][1], left); // (the pelvis' y: to its left)
	VectorScale(left, -1.0f, right);
	CrossProduct(spine, right, front);
	return qtrue;
}

// Where one who lay there stands up: his box ('mins' / 'maxs', pmove's) over 'hips', on what is under them - by a wall,
// under a crate, where it does not fit: as near to them as it does (a little round about them), else at 'from' (where he
// stood as he fell, if given), else over them all the same (pmove does what it can)
static void JoltRag_StandPlace(const gentity_t* ent, const vec3_t hips, const vec3_t mins, const vec3_t maxs, const float* from,
	vec3_t place)
{
	const int mask = ent->clipmask ? ent->clipmask : MASK_NPCSOLID;
	const float top = hips[2] + 4.0f - mins[2]; // (the box's bottom a little over the hips' middle)
	static const float round[][2] = { { 0.0f, 0.0f },{ 16.0f, 0.0f },{ -16.0f, 0.0f },{ 0.0f, 16.0f },{ 0.0f, -16.0f },
		{ 32.0f, 0.0f },{ -32.0f, 0.0f },{ 0.0f, 32.0f },{ 0.0f, -32.0f },{ 23.0f, 23.0f },{ -23.0f, 23.0f },
		{ 23.0f, -23.0f },{ -23.0f, -23.0f } };
	for (const auto& d : round)
	{
		const vec3_t start = { hips[0] + d[0], hips[1] + d[1], top };
		const vec3_t end = { start[0], start[1], top - 64.0f };
		trace_t tr = {};
		gi.trace(&tr, start, mins, maxs, end, ent->s.number, mask, static_cast<EG2_Collision>(0), 0);
		if (!tr.startsolid && !tr.allsolid)
		{
			VectorCopy(tr.endpos, place);
			return;
		}
	}
	if (from)
	{
		trace_t tr = {};
		gi.trace(&tr, from, mins, maxs, from, ent->s.number, mask, static_cast<EG2_Collision>(0), 0);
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
	if (!G_JoltRagged(ent) || !MDP_RagHas(ent->s.number))
	{
		return qfalse;
	}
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
	if (!ent || !ent->client || ent->s.number < 0 || ent->s.number >= MAX_GENTITIES)
	{
		return;
	}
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
	JoltRag_StandPlace(ent, hips, mins, maxs, from, place);
	VectorCopy(mins, ent->mins);
	VectorCopy(maxs, ent->maxs);
	VectorCopy(place, ent->client->ps.origin);
	VectorCopy(place, ent->currentOrigin);
	VectorCopy(place, ent->s.pos.trBase);
	VectorClear(ent->client->ps.velocity);
	gi.linkentity(ent);
}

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
			G_JoltRagBox(ent, qfalse);
			gi.linkentity(ent);
			continue; // (its origin is pmove's: the grip, the drag move it)
		}
		vec3_t pelvis = {}, off = {}, origin = {};
		JR_Rotate(r.turn[1][MDR_PELVIS], r.pelvisOff, off);
		VectorAdd(r.at[1][MDR_PELVIS], off, pelvis);
		VectorSubtract(pelvis, r.offset, origin);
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