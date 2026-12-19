/*
===========================================================================
The map's models made closed (DH 2026-12-12: "die anderen map objekte sind unten auch ohne texturen kannst du das fixen?").

A model the map stands somewhere (misc_model_static) was made to be seen where it stands: the side it stands on - and any
other its maker knew nobody would look at from below - has no surface. Lifted, a crate shows that hole: one looks into
it from below and through it (its other sides are drawn from outside only). The game draws the map's models it makes
things of with a model of the same name under MDM_CLOSED_DIR: the client makes it in memory from the model (MDM_Close)
before the renderer reads it - each hole that looks down (its edge level) gets a surface, with the texture of the
model's top where that lies over all of it, else in the colour of the side at its edge. A model with no such hole is
the same model under the other name.

C, for both single player (C++) and multiplayer (C). No engine headers: the model is given as its file's bytes.
===========================================================================
*/
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#define MDM_CLOSED_DIR "models/md_closed/" // "models/x/y.md3" is drawn closed as "models/md_closed/x/y.md3"

	// the closed one's name of 'model' in 'out' (1), or 0: it is none of the models this makes closed (not an .md3 under
	// models/, or the name would be too long for 'size')
	int MDM_ClosedName(const char* model, char* out, int size);
	// is 'name' a closed one's? Then 1, the model it is made of in 'out'
	int MDM_OpenName(const char* name, char* out, int size);
	// the closed model of the md3 file 'in' ('len' bytes): its bytes in '*out' (until the next call), how many in the
	// return value; 'caps' the holes closed (0: the same model - also one that is no md3 this reads)
	int MDM_Close(const unsigned char* in, int len, const unsigned char** out, int* caps);

#ifdef __cplusplus
}
#endif
