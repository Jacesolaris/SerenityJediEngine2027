/*
===========================================================================
The body of a person as a ragdoll of the physics (md_physics.h; DH 2026-12-11: "ich will das das Ragdoll und die Boxen
realistisch reagieren aufeinander", "ich wuerde gerne auf das neue und moderne umstellen"): fourteen limbs - a box for the
hips, the chest and each foot, a ball for the head, capsules for the belly and the limbs - made where the bones of the
_humanoid skeleton stand, joined where they join and bending only as far as a person's joints do. The game reads the
bones (their bolts), this file makes the parts; the game turns the bones with the parts again when it draws the body.
Plain C: the SP game, the MP game and the MP cgame use it alike.

The _humanoid.gla's bones (read from the file, base pose): an arm's and a leg's bones lie along their own x (towards the
next joint), an elbow and a knee bend about their bone's own +y; the spine's bones (pelvis, lumbar, thoracic, cervical,
cranium) have x up, y to the left, z to the back. The base pose: arms down and out, the elbows and knees straight, the feet
flat - the numbers below that are the directions of the foot and the shin in their bones were read from it.
===========================================================================
*/
#pragma once

#include <math.h>
#include <string.h>
#include "md_physics.h"

#ifdef __cplusplus
extern "C" {
#endif

	enum
	{
		MDR_PELVIS, MDR_BELLY, MDR_CHEST, MDR_HEAD,
		MDR_UPPERARM_R, MDR_FOREARM_R, MDR_UPPERARM_L, MDR_FOREARM_L,
		MDR_THIGH_R, MDR_SHIN_R, MDR_FOOT_R, MDR_THIGH_L, MDR_SHIN_L, MDR_FOOT_L,
		MDR_PARTS
	};

	// the bones: the first MDR_TURNED are turned with the parts when the body is drawn; the rest are only read
	enum
	{
		MDR_B_PELVIS, MDR_B_LOWER_LUMBAR, MDR_B_UPPER_LUMBAR, MDR_B_THORACIC, MDR_B_CERVICAL, MDR_B_CRANIUM,
		MDR_B_RHUMERUS, MDR_B_RRADIUS, MDR_B_LHUMERUS, MDR_B_LRADIUS,
		MDR_B_RFEMUR, MDR_B_RTIBIA, MDR_B_RTALUS, MDR_B_LFEMUR, MDR_B_LTIBIA, MDR_B_LTALUS,
		MDR_TURNED,
		MDR_B_CEYEBROW = MDR_TURNED, MDR_B_RHAND, MDR_B_LHAND,
		MDR_BONES
	};

	static const char* const mdrBoneName[MDR_BONES] = {
		"pelvis", "lower_lumbar", "upper_lumbar", "thoracic", "cervical", "cranium",
		"rhumerus", "rradius", "lhumerus", "lradius",
		"rfemurYZ", "rtibia", "rtalus", "lfemurYZ", "ltibia", "ltalus",
		"ceyebrow", "rhand", "lhand"
	};

	// the part each turned bone goes with (a bone at a joint moves the limb below it: upper_lumbar the chest's lower half)
	static const int mdrBonePart[MDR_TURNED] = {
		MDR_PELVIS, MDR_BELLY, MDR_CHEST, MDR_CHEST, MDR_HEAD, MDR_HEAD,
		MDR_UPPERARM_R, MDR_FOREARM_R, MDR_UPPERARM_L, MDR_FOREARM_L,
		MDR_THIGH_R, MDR_SHIN_R, MDR_FOOT_R, MDR_THIGH_L, MDR_SHIN_L, MDR_FOOT_L
	};

	// the bones as they stand (the bolts: in the world)
	typedef struct mdrPose_s
	{
		float at[MDR_BONES][3];
		float axes[MDR_BONES][3][3]; // [b][k]: the bone's own axis k in the world (the bolt matrix's column k, of length 1)
		float scale; // the model's size (1: as made)
	} mdrPose_t;

	static float MDR_Dot(const float* a, const float* b)
	{
		return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
	}

	static void MDR_Cross(const float* a, const float* b, float* out)
	{
		const float x = a[1] * b[2] - a[2] * b[1], y = a[2] * b[0] - a[0] * b[2], z = a[0] * b[1] - a[1] * b[0];
		out[0] = x;
		out[1] = y;
		out[2] = z;
	}

	// of length 1 ('fallback' if it has none)
	static void MDR_Unit(float* v, const float* fallback)
	{
		const float len = sqrtf(MDR_Dot(v, v));
		if (len < 1.0e-6f)
		{
			v[0] = fallback[0];
			v[1] = fallback[1];
			v[2] = fallback[2];
			return;
		}
		v[0] /= len;
		v[1] /= len;
		v[2] /= len;
	}

	static void MDR_Line(const float* from, const float* to, float* out) // the way from one to the other, of length 1
	{
		static const float up[3] = { 0.0f, 0.0f, 1.0f };
		out[0] = to[0] - from[0];
		out[1] = to[1] - from[1];
		out[2] = to[2] - from[2];
		MDR_Unit(out, up);
	}

	static void MDR_Along(const float* at, const float s, const float* dir, float* out) // at + s * dir
	{
		out[0] = at[0] + s * dir[0];
		out[1] = at[1] + s * dir[1];
		out[2] = at[2] + s * dir[2];
	}

	static void MDR_InBone(const float axes[3][3], const float x, const float y, const float z, float* out) // a bone's own direction
	{
		int i;
		for (i = 0; i < 3; i++)
		{
			out[i] = x * axes[0][i] + y * axes[1][i] + z * axes[2][i];
		}
	}

	static void MDR_Across(float* v, const float* n) // v without its part along n, of length 1
	{
		const float d = MDR_Dot(v, n);
		float other[3];
		v[0] -= d * n[0];
		v[1] -= d * n[1];
		v[2] -= d * n[2];
		other[0] = n[1] - n[2];
		other[1] = n[2] - n[0];
		other[2] = n[0] - n[1];
		if (MDR_Dot(other, other) < 1.0e-6f)
		{
			other[0] = 1.0f;
			other[1] = other[2] = 0.0f;
		}
		MDR_Unit(other, n);
		MDR_Unit(v, other);
	}

	static float MDR_AngleOf(const float* a, const float* b) // degrees between two directions of length 1
	{
		float c = MDR_Dot(a, b);
		c = c > 1.0f ? 1.0f : c < -1.0f ? -1.0f : c;
		return acosf(c) * 57.2957795f;
	}

	// the nearest two points of two lines a0-a1, b0-b1: how far apart
	static float MDR_LinesApart(const float* a0, const float* a1, const float* b0, const float* b1)
	{
		float d1[3], d2[3], r[3], pa[3], pb[3], diff[3];
		int i;
		for (i = 0; i < 3; i++)
		{
			d1[i] = a1[i] - a0[i];
			d2[i] = b1[i] - b0[i];
			r[i] = a0[i] - b0[i];
		}
		const float a = MDR_Dot(d1, d1), e = MDR_Dot(d2, d2), f = MDR_Dot(d2, r);
		float s = 0.0f, t = 0.0f;
		if (a <= 1.0e-6f && e <= 1.0e-6f)
		{
			s = t = 0.0f;
		}
		else if (a <= 1.0e-6f)
		{
			t = f / e;
			t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
		}
		else
		{
			const float c = MDR_Dot(d1, r);
			if (e <= 1.0e-6f)
			{
				s = -c / a;
				s = s < 0.0f ? 0.0f : s > 1.0f ? 1.0f : s;
			}
			else
			{
				const float b = MDR_Dot(d1, d2), denom = a * e - b * b;
				s = denom > 1.0e-6f ? (b * f - c * e) / denom : 0.0f;
				s = s < 0.0f ? 0.0f : s > 1.0f ? 1.0f : s;
				t = (b * s + f) / e;
				if (t < 0.0f)
				{
					t = 0.0f;
					s = -c / a;
					s = s < 0.0f ? 0.0f : s > 1.0f ? 1.0f : s;
				}
				else if (t > 1.0f)
				{
					t = 1.0f;
					s = (b - c) / a;
					s = s < 0.0f ? 0.0f : s > 1.0f ? 1.0f : s;
				}
			}
		}
		for (i = 0; i < 3; i++)
		{
			pa[i] = a0[i] + d1[i] * s;
			pb[i] = b0[i] + d2[i] * t;
			diff[i] = pa[i] - pb[i];
		}
		return sqrtf(MDR_Dot(diff, diff));
	}

	// a part as a line and a thickness (for whether two overlap)
	static void MDR_Core(const mdPhysRagPart_t* p, float* a, float* b, float* radius)
	{
		int i;
		if (p->shape == MDP_RAG_CAPSULE)
		{
			for (i = 0; i < 3; i++)
			{
				a[i] = p->a[i];
				b[i] = p->b[i];
			}
			*radius = p->radius;
		}
		else if (p->shape == MDP_RAG_BOX)
		{
			// along its longest side, as thick as the other two on the mean
			int longest = 0;
			float z[3];
			const float* axis[3];
			MDR_Cross(p->axes[0], p->axes[1], z);
			axis[0] = p->axes[0];
			axis[1] = p->axes[1];
			axis[2] = z;
			for (i = 1; i < 3; i++)
			{
				if (p->half[i] > p->half[longest])
				{
					longest = i;
				}
			}
			const float r = 0.5f * (p->half[(longest + 1) % 3] + p->half[(longest + 2) % 3]);
			const float reach = p->half[longest] - r > 0.0f ? p->half[longest] - r : 0.0f;
			MDR_Along(p->a, -reach, axis[longest], a);
			MDR_Along(p->a, reach, axis[longest], b);
			*radius = r;
		}
		else
		{
			for (i = 0; i < 3; i++)
			{
				a[i] = b[i] = p->a[i];
			}
			*radius = p->radius;
		}
	}

	static void MDR_Cone(mdPhysRagPart_t* p, const int parent, const float* pivot, const float* middle, const float* own,
		const float* plane, const float bend, const float side, const float twist)
	{
		int i;
		p->parent = parent;
		p->joint = MDP_JOINT_CONE;
		for (i = 0; i < 3; i++)
		{
			p->pivot[i] = pivot[i];
			p->axis[i] = middle[i];
			p->from[i] = own[i];
			p->plane[i] = plane[i];
		}
		MDR_Across(p->plane, p->axis);
		p->cone = bend;
		p->cone2 = side;
		p->twist = twist;
		// a limb that lies further out than its joint lets it (a death animation's pose) is let lie: its cone is opened so far.
		// (How far it is out each way: the turn from the middle to it, about the plane axis and about the third.)
		{
			float turn_axis[3], normal[3];
			const float now = MDR_AngleOf(middle, own);
			MDR_Cross(middle, own, turn_axis);
			MDR_Cross(p->axis, p->plane, normal);
			if (MDR_Dot(turn_axis, turn_axis) > 1.0e-8f && now > 0.5f)
			{
				MDR_Unit(turn_axis, normal);
				const float about_plane = now * MDR_Dot(turn_axis, p->plane), about_normal = now * MDR_Dot(turn_axis, normal);
				const float out = sqrtf(about_plane * about_plane / (p->cone * p->cone) + about_normal * about_normal / (p->cone2 * p->cone2));
				if (out > 0.85f)
				{
					p->cone *= out / 0.85f;
					p->cone2 *= out / 0.85f;
				}
			}
		}
		p->cone = p->cone > 170.0f ? 170.0f : p->cone;
		p->cone2 = p->cone2 > 170.0f ? 170.0f : p->cone2;
	}

	static void MDR_Hinge(mdPhysRagPart_t* p, const int parent, const float* pivot, const float* axis, const float* from,
		const float* to, const float most)
	{
		int i;
		float n1[3], n2[3], c[3];
		p->parent = parent;
		p->joint = MDP_JOINT_HINGE;
		for (i = 0; i < 3; i++)
		{
			p->pivot[i] = pivot[i];
			p->axis[i] = axis[i];
			p->from[i] = n1[i] = from[i];
			p->to[i] = n2[i] = to[i];
		}
		// how far it is bent now (md_physics: from 'from' towards 'to' about the axis): one bent back a little (a straight leg
		// in the animation) is let lie as it is
		MDR_Across(n1, axis);
		MDR_Across(n2, axis);
		MDR_Cross(n1, n2, c);
		const float now = atan2f(MDR_Dot(c, axis), MDR_Dot(n1, n2)) * 57.2957795f;
		p->bendMin = now - 3.0f < 0.0f ? now - 3.0f : 0.0f;
		p->bendMax = now + 3.0f > most ? now + 3.0f : most;
		p->bendMin = p->bendMin < -170.0f ? -170.0f : p->bendMin;
		p->bendMax = p->bendMax > 175.0f ? 175.0f : p->bendMax;
	}

	// the parts of the body as it stands in 'pose'. MDR_PARTS of them, in the order of the enum above; 0: none (the bones are
	// not those of a person)
	static int MDR_Build(const mdrPose_t* pose, mdPhysRagPart_t* parts)
	{
		const float s = pose->scale > 0.1f ? pose->scale : 1.0f;
		const float weight = s * s * s;
		const float(*at)[3] = pose->at;
		float up[3], left[3], back[3], fwd[3], tup[3], tleft[3], tback[3], tfwd[3], middle[3], own[3], plane[3];
		float centre[3];
		int i, j, side;
		memset(parts, 0, sizeof(mdPhysRagPart_t) * MDR_PARTS);

		// the hips: x up, y left, z back
		for (i = 0; i < 3; i++)
		{
			up[i] = pose->axes[MDR_B_PELVIS][0][i];
			left[i] = pose->axes[MDR_B_PELVIS][1][i];
			back[i] = pose->axes[MDR_B_PELVIS][2][i];
			fwd[i] = -back[i];
			tup[i] = pose->axes[MDR_B_THORACIC][0][i];
			tleft[i] = pose->axes[MDR_B_THORACIC][1][i];
			tback[i] = pose->axes[MDR_B_THORACIC][2][i];
			tfwd[i] = -tback[i];
		}
		if (MDR_Dot(up, up) < 0.5f || MDR_Dot(tup, tup) < 0.5f)
		{
			return 0;
		}

		mdPhysRagPart_t* p = &parts[MDR_PELVIS];
		p->parent = -1;
		p->shape = MDP_RAG_BOX;
		MDR_Along(at[MDR_B_PELVIS], 1.0f * s, up, p->a);
		for (i = 0; i < 3; i++)
		{
			p->axes[0][i] = left[i];
			p->axes[1][i] = back[i];
		}
		p->half[0] = 6.2f * s;
		p->half[1] = 3.8f * s;
		p->half[2] = 4.6f * s;
		p->mass = 11.0f * weight;
		p->joint = MDP_JOINT_NONE;

		p = &parts[MDR_BELLY];
		p->shape = MDP_RAG_CAPSULE;
		for (i = 0; i < 3; i++)
		{
			p->a[i] = at[MDR_B_LOWER_LUMBAR][i];
			p->b[i] = at[MDR_B_UPPER_LUMBAR][i];
		}
		p->radius = 5.0f * s;
		p->mass = 9.0f * weight;
		MDR_Line(at[MDR_B_LOWER_LUMBAR], at[MDR_B_UPPER_LUMBAR], own);
		MDR_Cone(p, MDR_PELVIS, at[MDR_B_LOWER_LUMBAR], up, own, left, 35.0f, 25.0f, 25.0f);

		p = &parts[MDR_CHEST];
		p->shape = MDP_RAG_BOX;
		for (i = 0; i < 3; i++)
		{
			p->a[i] = at[MDR_B_THORACIC][i];
			p->axes[0][i] = tleft[i];
			p->axes[1][i] = tback[i];
		}
		p->half[0] = 6.8f * s;
		p->half[1] = 4.0f * s;
		p->half[2] = 5.0f * s;
		p->mass = 16.0f * weight;
		MDR_Line(at[MDR_B_LOWER_LUMBAR], at[MDR_B_UPPER_LUMBAR], middle);
		MDR_Line(at[MDR_B_UPPER_LUMBAR], at[MDR_B_CERVICAL], own);
		MDR_Cone(p, MDR_BELLY, at[MDR_B_UPPER_LUMBAR], middle, own, tleft, 30.0f, 20.0f, 25.0f);

		p = &parts[MDR_HEAD];
		p->shape = MDP_RAG_SPHERE;
		for (i = 0; i < 3; i++)
		{
			centre[i] = 0.5f * (at[MDR_B_CRANIUM][i] + at[MDR_B_CEYEBROW][i]);
		}
		MDR_Along(centre, 0.8f * s, pose->axes[MDR_B_CRANIUM][0], p->a);
		p->radius = 4.4f * s;
		p->mass = 5.0f * weight;
		for (i = 0; i < 3; i++)
		{
			middle[i] = tup[i] + 0.364f * tfwd[i]; // (a head held up looks a little forwards from the neck: 20 degrees)
		}
		MDR_Unit(middle, tup);
		MDR_Line(at[MDR_B_CERVICAL], p->a, own);
		MDR_Cone(p, MDR_CHEST, at[MDR_B_CERVICAL], middle, own, tleft, 50.0f, 35.0f, 60.0f);

		for (side = 0; side < 2; side++)
		{
			const int upper = side ? MDR_UPPERARM_L : MDR_UPPERARM_R, fore = upper + 1;
			const int humerus = side ? MDR_B_LHUMERUS : MDR_B_RHUMERUS, radius = humerus + 1, hand = side ? MDR_B_LHAND : MDR_B_RHAND;
			const float out = side ? 1.0f : -1.0f; // (left: along the chest's y)
			float hand_line[3];

			p = &parts[upper];
			p->shape = MDP_RAG_CAPSULE;
			for (i = 0; i < 3; i++)
			{
				p->a[i] = at[humerus][i];
				p->b[i] = at[radius][i];
				middle[i] = 0.75f * out * tleft[i] - 0.45f * tup[i] + 0.45f * tfwd[i]; // (the middle of where an arm can go)
			}
			MDR_Unit(middle, tup);
			p->radius = 1.9f * s;
			p->mass = 2.5f * weight;
			MDR_Line(at[humerus], at[radius], own);
			for (i = 0; i < 3; i++)
			{
				plane[i] = tup[i];
			}
			MDR_Cone(p, MDR_CHEST, at[humerus], middle, own, plane, 105.0f, 105.0f, 70.0f);

			p = &parts[fore];
			p->shape = MDP_RAG_CAPSULE;
			MDR_Line(at[radius], at[hand], hand_line);
			const float to_hand = sqrtf((at[hand][0] - at[radius][0]) * (at[hand][0] - at[radius][0])
				+ (at[hand][1] - at[radius][1]) * (at[hand][1] - at[radius][1]) + (at[hand][2] - at[radius][2]) * (at[hand][2] - at[radius][2]));
			for (i = 0; i < 3; i++)
			{
				p->a[i] = at[radius][i];
			}
			MDR_Along(at[hand], 0.4f * to_hand, hand_line, p->b); // (with the hand)
			p->radius = 1.6f * s;
			p->mass = 2.0f * weight;
			MDR_Hinge(p, upper, at[radius], pose->axes[humerus][1], own, hand_line, 145.0f);
		}

		for (side = 0; side < 2; side++)
		{
			const int thigh = side ? MDR_THIGH_L : MDR_THIGH_R, shin = thigh + 1, foot = thigh + 2;
			const int femur = side ? MDR_B_LFEMUR : MDR_B_RFEMUR, tibia = femur + 1, talus = femur + 2;
			const float mirror = side ? -1.0f : 1.0f;
			float thigh_line[3], shin_line[3], foot_fwd[3], foot_up[3], foot_left[3];

			p = &parts[thigh];
			p->shape = MDP_RAG_CAPSULE;
			for (i = 0; i < 3; i++)
			{
				p->a[i] = at[femur][i];
				p->b[i] = at[tibia][i];
				middle[i] = -up[i] + 0.84f * fwd[i]; // (the middle of where a leg can go: 40 degrees forwards)
			}
			MDR_Unit(middle, up);
			p->radius = 3.1f * s;
			p->mass = 8.0f * weight;
			MDR_Line(at[femur], at[tibia], thigh_line);
			MDR_Cone(p, MDR_PELVIS, at[femur], middle, thigh_line, left, 75.0f, 40.0f, 35.0f);

			p = &parts[shin];
			p->shape = MDP_RAG_CAPSULE;
			for (i = 0; i < 3; i++)
			{
				p->a[i] = at[tibia][i];
				p->b[i] = at[talus][i];
			}
			p->radius = 2.3f * s;
			p->mass = 3.8f * weight;
			MDR_Line(at[tibia], at[talus], shin_line);
			MDR_Hinge(p, thigh, at[tibia], pose->axes[femur][1], thigh_line, shin_line, 140.0f);

			p = &parts[foot];
			p->shape = MDP_RAG_BOX;
			MDR_InBone(pose->axes[talus], 0.7955f, -0.003f * mirror, 0.6059f, foot_fwd);
			MDR_InBone(pose->axes[talus], -0.586f, -0.2587f * mirror, 0.768f, foot_up);
			MDR_Unit(foot_fwd, fwd);
			MDR_Across(foot_up, foot_fwd);
			MDR_Cross(foot_up, foot_fwd, foot_left);
			MDR_Along(at[talus], 2.6f * s, foot_fwd, centre);
			MDR_Along(centre, -3.6f * s, foot_up, p->a);
			for (i = 0; i < 3; i++)
			{
				p->axes[0][i] = foot_fwd[i];
				p->axes[1][i] = foot_left[i];
				own[i] = -foot_up[i];
			}
			p->half[0] = 4.6f * s;
			p->half[1] = 1.9f * s;
			p->half[2] = 3.6f * s;
			p->mass = 1.0f * weight;
			MDR_InBone(pose->axes[tibia], 0.9635f, 0.2587f * mirror, 0.068f, middle); // (the foot's down as it stands)
			MDR_Unit(middle, shin_line);
			for (i = 0; i < 3; i++)
			{
				plane[i] = pose->axes[tibia][1][i];
			}
			MDR_Cone(p, shin, at[talus], middle, own, plane, 35.0f, 22.0f, 12.0f);
		}

		// the joints hold with a little friction, as a body's do (not a rag's); none for the hips, which lie free
		for (i = 1; i < MDR_PARTS; i++)
		{
			parts[i].friction = 0.2f * parts[i].mass;
		}

		// a foot does not meet its own thigh (a knee bent as far as it goes: the two pressed together and shook)
		parts[MDR_FOOT_R].apart |= 1 << MDR_THIGH_R;
		parts[MDR_THIGH_R].apart |= 1 << MDR_FOOT_R;
		parts[MDR_FOOT_L].apart |= 1 << MDR_THIGH_L;
		parts[MDR_THIGH_L].apart |= 1 << MDR_FOOT_L;

		// parts that overlap as they are made do not meet each other (they would burst apart); their parents never do
		for (i = 0; i < MDR_PARTS; i++)
		{
			float a0[3], a1[3], ra;
			MDR_Core(&parts[i], a0, a1, &ra);
			for (j = i + 1; j < MDR_PARTS; j++)
			{
				float b0[3], b1[3], rb;
				if (parts[j].parent == i || parts[i].parent == j)
				{
					continue;
				}
				MDR_Core(&parts[j], b0, b1, &rb);
				if (MDR_LinesApart(a0, a1, b0, b1) < ra + rb + 0.3f * s)
				{
					parts[i].apart |= 1 << j;
					parts[j].apart |= 1 << i;
				}
			}
		}
		return MDR_PARTS;
	}

#ifdef __cplusplus
}
#endif
