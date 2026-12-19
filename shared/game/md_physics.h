/*
===========================================================================
Rigid body physics of the things (DH 2026-12-10): Jolt Physics (lib/JoltPhysics, MIT licence) for the crates - they
tip over, roll, lie aslant, stack and fall as in a modern game. One world per game module (SP and MP each have their
own); the game code (g_things) decides what is a body and reads back where it is. This file knows nothing of the
game: what it needs from the engine comes through mdPhysImport_t.

Units are the game's (1 unit = 1 inch); inside it works in metres. Angles are the game's (pitch, yaw, roll in degrees).
An entity has at most one body, found by its entity number. A body's place is the entity's origin: for a box, the
box is given by mins/maxs around that origin (a crate's model stands on its origin, the box above it).
===========================================================================
*/
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

	typedef struct mdPhysImport_s
	{
		void (*Print)(const char* text);
		int (*ReadFile)(const char* path, void** buffer); // the whole file; its length, < 0: not there
		void (*FreeFile)(void* buffer);
	} mdPhysImport_t;

#define MDP_WORLD (-2) // the map itself, in a contact

	typedef struct mdPhysContact_s
	{
		int entA, entB; // the entities that met (MDP_WORLD: the map)
		float speed; // how fast they came together (units / s, along the normal)
		float point[3];
		float normal[3]; // from A towards B
		int lead; // who came at whom: 0 A (it hit B), 1 B
	} mdPhysContact_t;

	// the world: once per module load / at its end
	int MDP_Start(const mdPhysImport_t* imp);
	void MDP_Stop(void);

	// the map's solid brushes and curved surfaces (those with one of 'solid_contents') as the ground and walls; the bodies
	// are kept.
	// The number of brushes taken (< 0: the map could not be read).
	int MDP_LoadMap(const char* bsp_path, int solid_contents);
	void MDP_ClearAll(void); // the map and every body gone (a new level)
	int MDP_MapLoaded(void);
	// The things the map draws by itself (misc_model_static: crates, barrels) stand in clip brushes of their own (system/
	// physics_clip). Those of them that are to be moved one day give a point inside them before the map is read: the small
	// clip brushes of the world each point is in are kept apart from the map then - a static body each, to be taken away
	// when the thing is a body of its own (DH 2026-12-12: "map objekte einbauen"). Taken by the next MDP_LoadMap. 'brushes'
	// (or null): for each one that is a brush of the world itself (a crate of brushes, md_brushcrates.h), that brush; -1 by
	// its point.
	void MDP_MapApartPoints(const float (*points)[3], const int* brushes, int count);
	// after MDP_LoadMap: the brushes point 'index' is in (their number; 0: none) and the box round them (units)
	int MDP_MapApart(int index, int* brushes, int most, float mins[3], float maxs[3]);
	void MDP_MapApartOff(int index); // its brushes are no more (in the physics)

	// bodies. 'dynamic' 0: kinematic - it goes where it is put and pushes the others, nothing moves it (a player, a door,
	// a thing that has not been touched yet); 1: dynamic - gravity, hits, friction move it. Angles are always those the
	// entity is drawn with; a box is made as given (mins/maxs as it stands now, in the world's axes) and drawn turned as
	// 'angles' then - a crate the map turned by its yaw keeps that look while its box starts upright.
	int MDP_AddBox(int ent, const float origin[3], const float angles[3], const float mins[3], const float maxs[3], float mass,
		int dynamic);
	// a box as it lay (a loaded game): 'half' / 'box_angles' its own half size and turn (MDP_GetBox), 'mins' / 'maxs' the
	// bounds round it from the origin (MDP_GetBounds); 'dynamic' 2: a body at rest, asleep until something touches it
	int MDP_AddTurnedBox(int ent, const float origin[3], const float angles[3], const float mins[3], const float maxs[3],
		const float half[3], const float box_angles[3], float mass, int dynamic);
	int MDP_AddBrushModel(int ent, int model, const float origin[3], const float angles[3]); // an inline model *n, kinematic
	int MDP_Has(int ent);
	int MDP_IsDynamic(int ent);
	void MDP_Remove(int ent);
	// what lies on the body of 'ent' or against it is woken - before the body goes for good (MDP_Remove): the physics does
	// not wake a sleeping body when what it lay on is taken away, it hung in the air. (MDP_RagRemove does it itself.)
	void MDP_WakeAt(int ent);
	void MDP_MakeDynamic(int ent, int dynamic);
	void MDP_MoveTo(int ent, const float origin[3], const float angles[3], float dt); // kinematic: there in dt seconds
	void MDP_Teleport(int ent, const float origin[3], const float angles[3]);
	void MDP_Get(int ent, float origin[3], float angles[3], float vel[3]); // (any but origin may be 0)
	void MDP_GetBounds(int ent, float mins[3], float maxs[3]); // the box round it as it lies, around its origin
	void MDP_GetCentre(int ent, float centre[3]);
	// a box's own size and turn: half its length, width, height (units) and its angles as it lies - without the look the map gave
	// it (MDP_Get's angles are how it is drawn). 0: no box. Its middle is the middle of MDP_GetBounds' box.
	int MDP_GetBox(int ent, float half[3], float angles[3]);
	float MDP_Mass(int ent); // what a body the physics moves weighs (kg; 0: none)
	int MDP_Awake(int ent);
	void MDP_Wake(int ent);
	void MDP_SetVelocity(int ent, const float vel[3]);
	void MDP_AddVelocity(int ent, const float vel[3]);
	void MDP_Kick(int ent, const float dv[3], const float point[3]); // a speed change (units / s) as of a blow at 'point'
	// a steady force (kg units / s^2) at 'point' through the next MDP_Step - all its steps, as its own weight - such as a weight
	// standing on it. Asleep, it is woken by it only with 'wake' (else it rests as it is).
	void MDP_Press(int ent, const float force[3], const float point[3], int wake);
	// the same, a shove rather than a blow: it turns faster by it as far as 'most_turn' (degrees / s), no further
	void MDP_Shove(int ent, const float dv[3], const float point[3], float most_turn);
	void MDP_ScaleSpin(int ent, float scale); // its turning slowed (held things)
	void MDP_SetGravityFactor(int ent, float factor);
	void MDP_SetFriction(int ent, float friction); // (a player's box: 0 - he does not drag the crate he walks on)

	// one game frame: dt seconds, the game's gravity (units / s^2)
	void MDP_Step(float dt, float gravity);

	// the contacts that began in the last step (hits), at most 'most' - those a thing can be in: not a ragdoll's part on the
	// world or on another ragdoll. MDP_CONTACTS_MOST: the most one step keeps
#define MDP_CONTACTS_MOST 256
	int MDP_Contacts(mdPhysContact_t* out, int most);

	/*
	A figure that a thing knocks down (DH 2026-12-11: "wenn ich eine Kiste auf den Gegner werfe, soll er darunter begraben werden
	... wie bei GTA, da ist der Mensch unter dem Auto"). As an obstacle the game moves (kinematic) he gives nothing: a crate
	that hit him bounced off as off a wall, and the ragdoll he became came after it was gone. A body (dynamic, not a ragdoll's
	part) at least 'least_kg' heavy that comes at him so fast that it would give one of 'stand_kg' 'knock_speed' (units / s)
	goes on into him - no bounce - and the knock is told (MDP_Knocks): the game makes him a ragdoll before the next step, whose
	limbs the thing then meets with all its speed - and, as a car a man in a game of today, it knocks him over and comes down
	on him. least_kg 0: he is no more knocked so (the game decides each frame).
	*/
	void MDP_SetKnockable(int ent, float least_kg, float stand_kg, float knock_speed);

	typedef struct mdPhysKnock_s
	{
		int ent; // who is knocked
		int by; // the body that came at him
		float speed; // how fast it came at him (units / s, towards his middle)
		float dir[3]; // from its middle towards his
		float vel[3]; // its speed (units / s)
	} mdPhysKnock_t;

	// the knocks of the last step (one each figure), at most 'most'
	int MDP_Knocks(mdPhysKnock_t* out, int most);

	/*
	Ragdolls (DH 2026-12-11: "ich will das das Ragdoll und die Boxen realistisch reagieren aufeinander"): a body of a person
	as its limbs - capsules, boxes, a sphere - joined by joints that bend only as far as a person's do. They lie in the same
	world as the crates: a crate lands on an arm and rests there, pins a body, is slowed by it; a figure that walks into one
	moves the limbs it meets. One ragdoll per entity (its number, as the bodies'); the game reads each part's place and turn
	and turns the model's bones to them. A contact with a part is reported as one with the entity.
	*/
#define MDP_RAG_PARTS 16

	enum
	{
		MDP_RAG_CAPSULE, // from 'a' to 'b', 'radius' thick
		MDP_RAG_BOX, // its middle 'a', its own axes 'axes' (x y z, in the world), half its size along them 'half'
		MDP_RAG_SPHERE // its middle 'a', 'radius'
	};

	enum
	{
		MDP_JOINT_NONE, // the root (the first part)
		MDP_JOINT_CONE, // turns every way inside a cone round 'axis' (fixed to the parent), twists about its own line by 'twist'
		MDP_JOINT_HINGE // bends about 'axis' only, from 'bendMin' to 'bendMax' (an elbow, a knee)
	};

	typedef struct mdPhysRagPart_s
	{
		int parent; // the part it hangs on (the root: -1)
		int shape;
		float a[3], b[3]; // units, in the world
		float radius;
		float axes[3][3];
		float half[3];
		float mass; // kg
		int joint;
		float pivot[3]; // where it hangs on its parent (units, world)
		float axis[3]; // cone: its middle; hinge: the axis (bending turns 'from' towards 'to' about it, the right hand)
		float from[3]; // cone: the part's own line as it lies now (its twist axis); hinge: the parent's line
		float to[3]; // hinge: the part's own line
		float plane[3]; // cone: across its middle - 'cone' is how far it turns about this, 'cone2' about the third axis (0 0 0:
		// any, and 'cone' both ways)
		float cone, cone2; // degrees: half the cone's angle each way
		float twist; // degrees each way
		float bendMin, bendMax; // degrees (0: straight)
		float friction; // the joint's friction (N m): limbs that do not flop like a rag
		int apart; // a bit for each part it does not collide with (they overlap where they join; never with its parent)
	} mdPhysRagPart_t;

	// made as the parts lie now, each with its speed (units / s; 'vel' may be 0). 0: could not be made.
	int MDP_RagAdd(int ent, const mdPhysRagPart_t* parts, int count, const float (*vel)[3]);
	void MDP_RagRemove(int ent);
	int MDP_RagRenumber(int from, int to); // the ragdoll of entity 'from' is entity 'to's now (a player's body left behind); 0: it cannot
	int MDP_RagHas(int ent);
	int MDP_RagCount(int ent);
	// a part's middle (units) and turn (x y z w; the part as made is unturned: its turn is how far it turned since)
	int MDP_RagPart(int ent, int part, float origin[3], float turn[4]);
	void MDP_RagPartVelocity(int ent, int part, float vel[3]); // (units / s)
	int MDP_RagAwake(int ent);
	float MDP_RagMotion(int ent); // how fast its fastest part went in the last step (units / s; a part's turn as the speed 6 units out)
	void MDP_RagWake(int ent);
	void MDP_RagKick(int ent, int part, const float dv[3], const float point[3]); // a speed change of that part (units / s) at 'point'
	// led towards 'target' (units) as if held there: its speed is set to get there in 'dt', at most 'most' units / s
	void MDP_RagPull(int ent, int part, const float target[3], float most, float dt);
	// every joint held to the pose the ragdoll was made in by motors: 0 limp .. 1 a person's strength (one who dies loses it)
	void MDP_RagStiffness(int ent, float strength);
	// a part that meets nothing any more (off 1: a limb that has been cut off) or again (0)
	void MDP_RagPartOff(int ent, int part, int off);
	// a part held by the game (a Force grip by the head, a hand that drags the body): 'point' (on it, as it lay when the
	// ragdoll was made) hangs on a pin the game leads to 'target' - over about 'lag' seconds (0: at once; at most 40 units a
	// step), no faster than 'speed' (units / s) to a side or down and 'rise' up (0: 'speed'); the part turns about it freely,
	// the rest hangs on it. Once a frame ('dt') while held; part -1: let go (it falls on with the speed it was led at).
	void MDP_RagHold(int ent, int part, const float point[3], const float target[3], float lag, float speed, float rise, float dt);
	int MDP_RagHeld(int ent); // the part that is held, -1 none
	float MDP_RagHeldStretch(int ent); // how far (units) the held point hangs behind where it is led: caught on something

#ifdef __cplusplus
}
#endif
