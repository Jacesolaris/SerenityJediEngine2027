/*
===========================================================================
A body the server's physics moves (DH 2026-12-12: "mach mit MP weiter bis es in beiden geht"): the game's g_ragphys.c
makes a ragdoll of the physics for a dead or knocked down NPC and sends its pose with a pose entity (bg_joltpose.h). It is
drawn here as the server has it - where a crate lies on it on the server, it lies on it here. No ragdoll of the client's
own is made for such a body (CG_RagDoll asks first): it would fall elsewhere on each client.

The pose: the turn of each of the 16 turned bones (md_ragbody.h MDR_TURNED) in the world and where the pelvis bone is.
The bones are set in the model's own axes (the renderer's IKS_BONE_MATRIX, BONE_ANGLES_REPLACE); the model is drawn
where its pelvis bone, so turned, comes to lie where the server has it. Between two snapshots the turns and the pelvis
are blended.
===========================================================================
*/
#include "cg_local.h"
#include "ghoul2/G2.h"
#include "../game/bg_joltpose.h"
#include "../../shared/game/md_ragbody.h"

typedef struct cgJoltRag_s
{
	const void* g2; // the model instance its bones were set on (another one in this slot: nothing of it is set)
	qboolean drawn;
	int frozen; // the frame its animation stands at
	float m[JRP_BONES][3][3]; // the bones as set last (in the model's axes)
	vec3_t pelvisAt; // its pelvis bone with the model at 0 0 0, turned by 'yaw'
	float yaw;
	vec3_t origin; // where the model is drawn
	int drawnAt; // cg.time it was set up
	int pelvisBolt;
} cgJoltRag_t;

extern void CG_RagDollStop(centity_t* cent); // cg_players.c

static cgJoltRag_t cg_jrag[MAX_GENTITIES];
static short cg_jragPose[MAX_GENTITIES]; // a body's pose entity (0: none)
typedef char cg_jragBonesMatch[JRP_BONES == MDR_TURNED ? 1 : -1]; // (the pose's bones are md_ragbody.h's turned ones)
static const snapshot_t* cg_jragSnap = NULL;
static int cg_jragSnapTime = -1;

// which body has a pose entity in this snapshot
static void CG_JoltRagMap(void)
{
	int i;
	if (!cg.snap)
	{
		if (cg_jragSnap)
		{
			memset(cg_jragPose, 0, sizeof cg_jragPose);
			cg_jragSnap = NULL;
		}
		return;
	}
	if (cg.snap == cg_jragSnap && cg.snap->serverTime == cg_jragSnapTime)
	{
		return;
	}
	cg_jragSnap = cg.snap;
	cg_jragSnapTime = cg.snap->serverTime;
	memset(cg_jragPose, 0, sizeof cg_jragPose);
	for (i = 0; i < cg.snap->numEntities; i++)
	{
		const entityState_t* s = &cg.snap->entities[i];
		if (s->eType == ET_INVISIBLE && (s->generic1 == JRP_MARK_ON || s->generic1 == JRP_MARK_WAIT) && s->number > 0
			&& s->number < ENTITYNUM_WORLD && s->otherEntityNum >= 0 && s->otherEntityNum < ENTITYNUM_WORLD)
		{
			cg_jragPose[s->otherEntityNum] = (short)s->number;
		}
	}
}

// the state of its pose entity: 0 none, 1 on (JRP_MARK_ON: drawn as it says), 2 wait (JRP_MARK_WAIT)
int CG_JoltRagState(const centity_t* cent)
{
	const int n = cent->currentState.number;
	const centity_t* p = NULL;
	if (n < 0 || n >= ENTITYNUM_WORLD)
	{
		return 0;
	}
	CG_JoltRagMap();
	if (!cg_jragPose[n])
	{
		return 0;
	}
	p = &cg_entities[cg_jragPose[n]];
	if (!p->currentValid || p->currentState.eType != ET_INVISIBLE || p->currentState.otherEntityNum != n)
	{
		return 0;
	}
	return p->currentState.generic1 == JRP_MARK_ON ? 1 : p->currentState.generic1 == JRP_MARK_WAIT ? 2 : 0;
}

// where the hips of a body set up by its pose entity are now (the camera at the player's own body, cg_view CG_BodyFocus).
// qfalse: it is none
qboolean CG_JoltRagHips(const centity_t* cent, vec3_t hips)
{
	const centity_t* p = NULL;
	int k;
	if (CG_JoltRagState(cent) != 1)
	{
		return qfalse;
	}
	p = &cg_entities[cg_jragPose[cent->currentState.number]];
	VectorCopy(p->currentState.pos.trBase, hips);
	if (p->interpolate && cg.nextSnap && p->nextState.number == p->currentState.number && p->nextState.eType == ET_INVISIBLE
		&& p->nextState.generic1 == JRP_MARK_ON && p->nextState.otherEntityNum == cent->currentState.number)
	{
		const float f = cg.frameInterpolation < 0.0f ? 0.0f : cg.frameInterpolation > 1.0f ? 1.0f : cg.frameInterpolation;
		for (k = 0; k < 3; k++)
		{
			hips[k] += (p->nextState.pos.trBase[k] - hips[k]) * f;
		}
	}
	return qtrue;
}

static void CG_JoltRagSetBone(void* ghoul2, const char* bone, const float m[3][3], const int flags)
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
	trap->G2API_SetBoneIKState(ghoul2, cg.time, bone, IKS_BONE_MATRIX, &params);
}

// its animation stands still where it was when it began to be drawn so (the hands, the fingers, the face)
static const char* const cg_jragFrozenBone[3] = { "model_root", "lower_lumbar", "Motion" };

static void CG_JoltRagKeepFrozen(centity_t* cent, const cgJoltRag_t* j)
{
	int i;
	for (i = 0; i < 3; i++)
	{
		float frame = 0.0f, speed = 0.0f;
		int first = 0, last = 0, flags = 0;
		if (trap->G2API_GetBoneAnim(cent->ghoul2, cg_jragFrozenBone[i], cg.time, &frame, &first, &last, &flags, &speed,
			cgs.game_models, 0) && first == j->frozen && last == j->frozen + 1 && flags & BONE_ANIM_OVERRIDE_FREEZE)
		{
			continue;
		}
		trap->G2API_SetBoneAnim(cent->ghoul2, 0, cg_jragFrozenBone[i], j->frozen, j->frozen + 1, BONE_ANIM_OVERRIDE_FREEZE,
			1.0f, cg.time, (float)j->frozen, 0);
	}
}

// it begins to be drawn so: no ragdoll of the client's own, no IK, the animation stops where it is
static void CG_JoltRagBegin(centity_t* cent, cgJoltRag_t* j)
{
	float frame = 0.0f, speed = 0.0f;
	int first = 0, last = 0, flags = 0;
	memset(j, 0, sizeof * j);
	j->g2 = cent->ghoul2;
	if (cent->currentState.eType == ET_BODY)
	{
		trap->G2API_SetRagDoll(cent->ghoul2, NULL); // (one of its own that ran: its bones are let go)
	}
	else
	{
		CG_RagDollStop(cent); // (... and they have his animation again: without it the frame below was 0, the T pose)
	}
	if (cent->ikStatus)
	{
		trap->G2API_SetBoneIKState(cent->ghoul2, cg.time, NULL, IKS_NONE, NULL);
		cent->ikStatus = qfalse;
	}
	j->frozen = 0;
	if (trap->G2API_GetBoneAnim(cent->ghoul2, "model_root", cg.time, &frame, &first, &last, &flags, &speed, cgs.game_models, 0))
	{
		j->frozen = (int)frame;
		if (last > first && j->frozen >= last - 1)
		{
			j->frozen = last - 2 >= first ? last - 2 : first;
		}
	}
	j->pelvisBolt = trap->G2API_AddBolt(cent->ghoul2, 0, mdrBoneName[MDR_B_PELVIS]);
	j->drawn = qtrue;
}

// blends two turns (the shorter way)
static void CG_JoltRagBlend(const float a[4], const float b[4], const float f, float out[4])
{
	const float sign = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3] < 0.0f ? -1.0f : 1.0f;
	float len = 0.0f;
	int i;
	for (i = 0; i < 4; i++)
	{
		out[i] = a[i] + (b[i] * sign - a[i]) * f;
		len += out[i] * out[i];
	}
	len = sqrtf(len);
	if (len < 1.0e-6f)
	{
		memcpy(out, a, sizeof(float) * 4);
		return;
	}
	for (i = 0; i < 4; i++)
	{
		out[i] /= len;
	}
}

/*
CG_JoltRagDraw - the body is set up as its pose entity has it (state JRP_MARK_ON). 'forced_angles': the yaw it is drawn
with (pitch and roll 0). qfalse: the pose cannot be read (the body as before)
*/
qboolean CG_JoltRagDraw(centity_t* cent, vec3_t forced_angles)
{
	const int n = cent->currentState.number;
	cgJoltRag_t* j = NULL;
	const centity_t* p = NULL;
	float turn[JRP_BONES][4], next[JRP_BONES][4];
	qboolean mirrored[JRP_BONES], mirroredNext[JRP_BONES];
	vec3_t pelvis, angles, axis[3];
	qboolean changed = qfalse;
	int b, i, k;
	if (n < 0 || n >= ENTITYNUM_WORLD || !cent->ghoul2 || !cg_jragPose[n])
	{
		return qfalse;
	}
	j = &cg_jrag[n];
	p = &cg_entities[cg_jragPose[n]];
	if (!JRP_Read(&p->currentState, turn, mirrored))
	{
		return qfalse;
	}
	VectorCopy(p->currentState.pos.trBase, pelvis);
	if (p->interpolate && cg.nextSnap && p->nextState.number == p->currentState.number && p->nextState.eType == ET_INVISIBLE
		&& p->nextState.generic1 == JRP_MARK_ON && p->nextState.otherEntityNum == n && JRP_Read(&p->nextState, next, mirroredNext))
	{
		const float f = cg.frameInterpolation < 0.0f ? 0.0f : cg.frameInterpolation > 1.0f ? 1.0f : cg.frameInterpolation;
		for (b = 0; b < JRP_BONES; b++)
		{
			if (mirrored[b] == mirroredNext[b])
			{
				CG_JoltRagBlend(turn[b], next[b], f, turn[b]);
			}
		}
		for (k = 0; k < 3; k++)
		{
			pelvis[k] += (p->nextState.pos.trBase[k] - pelvis[k]) * f;
		}
	}
	if (!j->drawn || j->g2 != cent->ghoul2)
	{
		CG_JoltRagBegin(cent, j);
		changed = qtrue;
	}
	CG_JoltRagKeepFrozen(cent, j);
	forced_angles[PITCH] = forced_angles[ROLL] = 0.0f;
	VectorSet(angles, 0.0f, forced_angles[YAW], 0.0f);
	if (j->yaw != angles[YAW])
	{
		j->yaw = angles[YAW];
		changed = qtrue;
	}
	AnglesToAxis(angles, axis);
	for (b = 0; b < JRP_BONES; b++)
	{
		float cols[3][3], m[3][3];
		JRP_TurnAxes(turn[b], cols);
		if (mirrored[b])
		{
			VectorScale(cols[2], -1.0f, cols[2]);
		}
		for (i = 0; i < 3; i++)
		{
			for (k = 0; k < 3; k++)
			{
				m[i][k] = DotProduct(axis[i], cols[k]);
			}
		}
		memcpy(j->m[b], m, sizeof m);
		// (every frame: other code sets some of these bones too - the foot IK when he falls)
		CG_JoltRagSetBone(cent->ghoul2, mdrBoneName[b], (const float(*)[3])m, BONE_ANGLES_REPLACE);
	}
	if (changed || j->drawnAt != cg.time)
	{
		mdxaBone_t pm;
		memset(&pm, 0, sizeof pm);
		if (j->pelvisBolt >= 0 && trap->G2API_GetBoltMatrix(cent->ghoul2, 0, j->pelvisBolt, &pm, angles, vec3_origin, cg.time,
			cgs.game_models, cent->modelScale))
		{
			VectorSet(j->pelvisAt, pm.matrix[0][3], pm.matrix[1][3], pm.matrix[2][3]);
		}
	}
	VectorSubtract(pelvis, j->pelvisAt, j->origin);
	j->drawnAt = cg.time;
	cent->isRagging = qtrue;
	cent->turAngles[YAW] = cent->lerpAngles[YAW] = cent->pe.torso.yawAngle = cent->pe.legs.yawAngle = forced_angles[YAW];
	return qtrue;
}

// where the model of a body drawn so goes this frame (qfalse: it is not)
qboolean CG_JoltRagPlace(const centity_t* cent, vec3_t origin)
{
	const int n = cent->currentState.number;
	const cgJoltRag_t* j = n >= 0 && n < ENTITYNUM_WORLD ? &cg_jrag[n] : NULL;
	if (!j || !j->drawn || j->g2 != cent->ghoul2 || j->drawnAt != cg.time)
	{
		return qfalse;
	}
	VectorCopy(j->origin, origin);
	return qtrue;
}

// is it drawn so this frame (its bones are the pose's: nothing else is to set them - cg_ents.c CG_General, a body)
qboolean CG_JoltRagDrawn(const centity_t* cent)
{
	vec3_t unused;
	return CG_JoltRagPlace(cent, unused);
}

// after the foot IK (it lets go of the pelvis and the ankles when he falls - CG_FootIKOff): those bones again as the pose
void CG_JoltRagAfterFootIK(centity_t* cent)
{
	static const int again[3] = { MDR_B_PELVIS, MDR_B_RTALUS, MDR_B_LTALUS };
	const int n = cent->currentState.number;
	const cgJoltRag_t* j = n >= 0 && n < ENTITYNUM_WORLD ? &cg_jrag[n] : NULL;
	int i;
	if (!j || !j->drawn || j->g2 != cent->ghoul2 || j->drawnAt != cg.time)
	{
		return;
	}
	for (i = 0; i < 3; i++)
	{
		CG_JoltRagSetBone(cent->ghoul2, mdrBoneName[again[i]], (const float(*)[3])j->m[again[i]], BONE_ANGLES_REPLACE);
	}
}

// it is no longer drawn so (alive again, the pose gone): its bones are the animation's again
void CG_JoltRagUndraw(centity_t* cent)
{
	const int n = cent->currentState.number;
	cgJoltRag_t* j = n >= 0 && n < ENTITYNUM_WORLD ? &cg_jrag[n] : NULL;
	int b;
	if (!j || !j->drawn)
	{
		return;
	}
	if (cent->ghoul2 && j->g2 == cent->ghoul2)
	{
		for (b = 0; b < JRP_BONES; b++)
		{
			CG_JoltRagSetBone(cent->ghoul2, mdrBoneName[b], NULL, 0);
		}
		cent->isRagging = qfalse;
	}
	memset(j, 0, sizeof * j);
}