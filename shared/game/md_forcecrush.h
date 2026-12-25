/*
===========================================================================
Force Crush (2026-12-23)

Force Grip on a droid does not choke it, it crushes it, in single player and multiplayer alike: the droid hangs there limp,
one limb after the other gives way with a flash, sparks and the sound of bending metal, and with the last one it is a wreck
and drops. Here is what the two games and the multiplayer cgame share: which joints, in which order, how far, how fast. The
joints are those of the cut table (rd-common/tr_types.h SaberSlice_Seg): it knows the skeleton of every droid.

In multiplayer the clients bend the joints themselves: the game sends them how many gave way in the angles of a bone that no
skeleton has (FORCECRUSH_BONE, one of the entity's four networked bones).
===========================================================================
*/
#pragma once

#define FORCECRUSH_BONE		"md_forcecrush"
#define FORCECRUSH_BLEND	110		// ms a joint takes to give way
#define FORCECRUSH_LIFT		600		// ms until the first one does
#define FORCECRUSH_STRONG	300		// a droid with more health than this takes more than the usual number of them
#define FORCECRUSH_LIMBS	4		// after so many every limb is bent

typedef struct
{
	int slot;		// the cut table's slot
	int when;		// bends as number 'when' (1..FORCECRUSH_LIMBS), 0: a little further each time (droids without limbs)
	vec3_t bend;	// after the anim's own turn, about the bone's axes
} forceCrushJoint_t;

static const forceCrushJoint_t forceCrushJoints[] = {
	{ SABERSLICE_BONE_LHUMERUS, 1, { -75.0f, 20.0f, 40.0f } },
	{ SABERSLICE_BONE_LRADIUS, 1, { -70.0f, 0.0f, 35.0f } },
	{ SABERSLICE_BONE_RFEMUR, 2, { 70.0f, 0.0f, 25.0f } },
	{ SABERSLICE_BONE_RTIBIA, 2, { -95.0f, 0.0f, 15.0f } },
	{ SABERSLICE_BONE_RHUMERUS, 3, { 60.0f, -25.0f, -45.0f } },
	{ SABERSLICE_BONE_RRADIUS, 3, { 85.0f, 0.0f, 20.0f } },
	{ SABERSLICE_BONE_LFEMUR, 4, { 50.0f, 0.0f, -35.0f } },
	{ SABERSLICE_BONE_LTIBIA, 4, { -110.0f, 0.0f, -10.0f } },
	{ SABERSLICE_BONE_EXTRA1, 1, { 55.0f, 0.0f, 30.0f } },
	{ SABERSLICE_BONE_EXTRA2, 2, { -60.0f, 0.0f, 25.0f } },
	{ SABERSLICE_BONE_EXTRA3, 3, { 50.0f, 0.0f, -40.0f } },
	{ SABERSLICE_BONE_EXTRA4, 4, { -55.0f, 0.0f, -30.0f } },
	{ SABERSLICE_BONE_LOWER_LUMBAR, 0, { 5.0f, 0.0f, 6.0f } },
};
#define FORCECRUSH_JOINTS	((int)(sizeof(forceCrushJoints) / sizeof(forceCrushJoints[0])))

// The back of a droid that has one folds over backwards, further with every limb, and its head drops: the turns of the lower
// and the upper back and of the head. 'since': ms since the last one gave way. (Not in the table: the cgames set these bones
// every frame, for where he looks.)
static inline void ForceCrush_Back(const int snaps, const int since, vec3_t back, vec3_t head)
{
	float by = (float)(snaps - 1) + (since >= FORCECRUSH_BLEND ? 1.0f : since > 0 ? (float)since / FORCECRUSH_BLEND : 0.0f);
	by = by > FORCECRUSH_LIMBS ? 1.0f : by > 0.0f ? by / FORCECRUSH_LIMBS : 0.0f;
	back[0] = -34.0f * by;
	back[1] = 9.0f * by;
	back[2] = 11.0f * by;
	head[0] = -28.0f * by;
	head[1] = -18.0f * by;
	head[2] = 24.0f * by;
}

// The droids that are one box or ball, on short legs or none: no limb to break. The whole body is dented and pulled out of
// line, further each time, and as a wreck it falls onto its side. How far it is from the middle of the body to its side; 0:
// not one of them.
static inline float ForceCrush_BoxSide(const int npc_class)
{
	switch (npc_class)
	{
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_GONK:
		return 11.0f;
	case CLASS_MOUSE:
		return 7.0f;
	case CLASS_PROBE:
	case CLASS_SENTRY:
		return 15.0f;
	case CLASS_INTERROGATOR:
		return 10.0f;
	case CLASS_REMOTE:
	case CLASS_SEEKER:
		return 6.0f;
	default:
		return 0.0f;
	}
}

// how far the middle of its body is below its origin: it leans over about that
static inline float ForceCrush_BoxMiddle(const int npc_class)
{
	return npc_class == CLASS_MOUSE ? 17.0f : npc_class == CLASS_GONK ? 8.0f
		: npc_class == CLASS_R2D2 || npc_class == CLASS_R5D2 ? 4.0f : 0.0f;
}

// How such a one is drawn: 'from' of its dents are blended to 'snaps' of them ('since': ms since then), 'dead': ms since it
// died, -1 while it lives. 'angles': added to its own, 'scale': of its three axes. Returns how much higher it is drawn, for
// the edge it lies on to be on the floor.
static inline float ForceCrush_Box(const int npc_class, const int from, const int snaps, const int since, const int dead,
	vec3_t angles, vec3_t scale)
{
	// pitch, roll, length, width, height
	static const float dents[FORCECRUSH_LIMBS + 1][5] = {
		{ 0.0f, 0.0f, 1.0f, 1.0f, 1.0f },
		{ 9.0f, 14.0f, 1.0f, 0.9f, 1.0f },
		{ -12.0f, 21.0f, 1.04f, 0.88f, 0.86f },
		{ 14.0f, 17.0f, 0.86f, 0.9f, 0.82f },
		{ -8.0f, 32.0f, 0.88f, 0.84f, 0.7f },
	};
	const float* const a = dents[from < 0 ? 0 : from > FORCECRUSH_LIMBS ? FORCECRUSH_LIMBS : from];
	const float* const b = dents[snaps < 0 ? 0 : snaps > FORCECRUSH_LIMBS ? FORCECRUSH_LIMBS : snaps];
	const float by = since >= FORCECRUSH_BLEND ? 1.0f : since > 0 ? (float)since / FORCECRUSH_BLEND : 0.0f;
	const float side = ForceCrush_BoxSide(npc_class);
	float fall = dead >= 500 ? 1.0f : dead > 0 ? (float)dead / 500.0f : 0.0f;
	float pitch = a[0] + (b[0] - a[0]) * by, roll = a[1] + (b[1] - a[1]) * by;

	for (int i = 0; i < 3; i++)
	{
		scale[i] = a[2 + i] + (b[2 + i] - a[2 + i]) * by;
	}
	fall *= fall;
	pitch += (-5.0f - pitch) * fall;
	roll += (84.0f - roll) * fall;
	VectorSet(angles, pitch, 0.0f, roll);

	// (its origin is 24 above its feet)
	pitch = DEG2RAD(pitch);
	roll = DEG2RAD(roll);
	return fall * ((24.0f * scale[2] * cosf(roll) + side * scale[1] * sinf(roll)) * cosf(pitch)
		+ side * scale[0] * fabsf(sinf(pitch)) - 24.0f);
}

// The droids that are people to the game (their class is a guard's, a reborn's, Lando's...): known by the folder of their
// model. 'model' is "models/players/hk47/model.glm" or "hk47/default".
static inline qboolean ForceCrush_DroidModel(const char* model)
{
	static const char* const droids[] = { "magnaguard", "bxdroid", "hk47", "k2so", "jhd", "darktrooper_tv",
		"sabertraining_droid", "nrsd" };
	const char* const folder = "models/players/";
	const int skip = (int)strlen(folder);
	if (!model)
	{
		return qfalse;
	}
	if (!Q_stricmpn(model, folder, skip))
	{
		model += skip;
	}
	for (int i = 0; i < (int)(sizeof(droids) / sizeof(droids[0])); i++)
	{
		const int len = (int)strlen(droids[i]);
		if (!Q_stricmpn(model, droids[i], len) && (!model[len] || model[len] == '/' || model[len] == '_'))
		{
			return qtrue;
		}
	}
	return qfalse;
}

// how many times something gives way until it is a wreck, and the time from one to the next
static inline int ForceCrush_Snaps(const int grip_level)
{
	return grip_level > 2 ? 5 : 6;
}

static inline int ForceCrush_Time(const int grip_level)
{
	return grip_level > 2 ? 400 : grip_level > 1 ? 500 : 900;
}

// the damage of each: the droid's health in even parts (level 1 only holds it: a third of that). At most as much as takes
// FORCECRUSH_STRONG health in the usual number.
static inline int ForceCrush_Damage(const int health, const int grip_level)
{
	const int snaps = ForceCrush_Snaps(grip_level);
	int damage = ((health < FORCECRUSH_STRONG ? health : FORCECRUSH_STRONG) + snaps - 1) / snaps;
	if (grip_level < 2)
	{
		damage /= 3;
	}
	return damage > 1 ? damage : 1;
}

// the turn of joint i once 'snaps' gave way; qfalse: it still holds
static inline qboolean ForceCrush_Bend(const int i, const int snaps, vec3_t bend)
{
	const forceCrushJoint_t* joint = &forceCrushJoints[i];
	const float by = joint->when ? 1.0f : snaps > FORCECRUSH_LIMBS ? (float)FORCECRUSH_LIMBS : (float)snaps;
	bend[0] = joint->bend[0] * by;
	bend[1] = joint->bend[1] * by;
	bend[2] = joint->bend[2] * by;
	return snaps > 0 && snaps >= joint->when ? qtrue : qfalse;
}

// --- The guns (2026-12-23): the turrets on a ceiling, a wall or the floor and the portable sentries. They hang or stand where
// they are; the grip wrenches them around in their mount, further each time, and with the last one they blow up as if shot. ---
#define FORCECRUSH_GUN_DIST	512.0f	// as far as single player's grip
#define FORCECRUSH_GUN_AIM	0.985f	// taken this near the aim (cosine), when nobody is straight ahead

typedef struct
{
	qboolean sentry;	// the portable one's skeleton, or the turret's
	const char* bone;
	vec3_t bend[FORCECRUSH_LIMBS];	// after so many times, about the axes their aim uses
} forceCrushGun_t;

static const forceCrushGun_t forceCrushGuns[] = {
	{ qfalse, "Bone_body", { { 18.0f, 9.0f, -14.0f }, { -16.0f, -14.0f, 22.0f }, { 28.0f, 16.0f, 30.0f }, { 44.0f, -12.0f, -38.0f } } },
	{ qfalse, "Bone_barrel", { { 0.0f, 0.0f, 0.0f }, { 14.0f, 12.0f, 0.0f }, { 24.0f, -20.0f, 10.0f }, { 38.0f, 26.0f, -14.0f } } },
	{ qtrue, "bone_hinge", { { 12.0f, -8.0f, 14.0f }, { -10.0f, 16.0f, -20.0f }, { 20.0f, 20.0f, 34.0f }, { 28.0f, -26.0f, -42.0f } } },
	{ qtrue, "Bone_barrel", { { 0.0f, 0.0f, 0.0f }, { 22.0f, 10.0f, 0.0f }, { 30.0f, -24.0f, 0.0f }, { 48.0f, 30.0f, 0.0f } } },
	{ qtrue, "Bone_foot", { { 16.0f, 0.0f, 0.0f }, { 16.0f, 0.0f, 12.0f }, { 30.0f, 0.0f, 12.0f }, { 38.0f, 10.0f, 20.0f } } },
	{ qtrue, "Bone_foot3", { { 0.0f, 0.0f, 0.0f }, { -18.0f, 0.0f, 14.0f }, { -18.0f, 12.0f, 14.0f }, { -34.0f, 12.0f, 24.0f } } },
};
#define FORCECRUSH_GUN_BONES	((int)(sizeof(forceCrushGuns) / sizeof(forceCrushGuns[0])))

// how far bone i of a gun is wrenched out of line once 'snaps' times (0: not at all)
static inline void ForceCrush_GunBend(const int i, const int snaps, vec3_t bend)
{
	if (snaps < 1)
	{
		VectorClear(bend);
		return;
	}
	VectorCopy(forceCrushGuns[i].bend[(snaps > FORCECRUSH_LIMBS ? FORCECRUSH_LIMBS : snaps) - 1], bend);
}
