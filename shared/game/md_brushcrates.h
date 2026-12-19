/*
===========================================================================
The map's own crates of brushes (DH 2026-12-12: "dann lass uns den karten geometry bauen bitte. das auch bei uns die
grossen kisten gehen / kann man was machen das die eine Unterseite haben? so das es nicht leer ist? und durchsichtig?").

The big crates of a map (t1_sour's grey ones) are no models: they are brushes of the world, drawn as its surfaces, with
crate textures on their sides. Each brush that is a box (upright: two sides level, the other four upright, maybe turned
about the up axis) with crate textures (a name with "crate" or "cargo" in it) is one here. What the map compiler left of
it is not a whole box: the side it stands on, and the sides against another crate, have no surface. A model of it is
made here - a closed box, every side with its texture as the map has it (the side without one takes the one opposite) -
for the client to draw it as a thing (MDC_Model). The game reads the same list (the same numbers on both sides).

A brush that shows several crates (a stack of two 128 high, the texture of one crate twice on each side; two side by
side) is as many crates here (DH 2026-12-12: "2 kisten"): each its part of the box, its sides' textures where they lie
on the whole one's. They have the same brush and the same draw surfaces, and go together: the brush goes with the first.

The map's draw surfaces of a crate are hidden when it becomes a thing (the renderer's HideWorldSurface). Some of them
take in the sides of two crates (the map compiler joined them): those crates are one 'group' - all of them are drawn as
models then. A surface with anything else in it, or one another brush of the world names too: its crates are none.

C, for both single player (C++) and multiplayer (C). No engine headers: the map file is read from a buffer.
===========================================================================
*/
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#define MDC_MOST 1024 // crates of one map at most
#define MDC_MOST_SURFACES 8 // draw surfaces of one crate at most

	typedef struct mdCrate_s
	{
		int brush; // the world's brush
		float origin[3]; // its middle
		float half[3]; // half its size along its own sides: x and y turned by 'yaw' about the up axis, z up
		float yaw; // (degrees, -45 .. 45)
		float mins[3], maxs[3]; // the box round it in the world
		int group; // the first crate (number here) of those that share a draw surface with it; itself if none
		int surfaces[MDC_MOST_SURFACES]; // its draw surfaces in the map
		int numSurfaces;
	} mdCrate_t;

	typedef long (*mdcReadFile_t)(const char* name, void** buffer);
	typedef void (*mdcFreeFile_t)(void* buffer);

	// the crates of "maps/<map>.bsp" (read again only for another map): how many
	int MDC_Load(const char* map, mdcReadFile_t read_file, mdcFreeFile_t free_file);
	void MDC_Clear(void);
	int MDC_Count(void);
	const char* MDC_Map(void); // the map they are of ("" none)
	const mdCrate_t* MDC_Crate(int crate);
	// do two crates touch (their boxes in the world meet: a side of one may have lost its surface to the other)?
	int MDC_Touch(int a, int b);
	// the name its model has (MDC_Model: in the client's files under it)
	void MDC_ModelName(int crate, char* name, int size);
	// its model, an md3 file: its middle at 0, its own sides along x, y, z (drawn turned by its yaw). The bytes written (0:
	// 'most' too few - MDC_MODEL_MOST is always enough)
#define MDC_MODEL_MOST 4096
	int MDC_Model(int crate, unsigned char* out, int most);

#ifdef __cplusplus
}
#endif
