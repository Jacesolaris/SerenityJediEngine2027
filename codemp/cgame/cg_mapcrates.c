/*
===========================================================================
The map's big crates of brushes (g_things.c, shared/game/md_brushcrates.h - DH 2026-12-12: "dann lass uns den karten
geometry bauen bitte. das auch bei uns die grossen kisten gehen / kann man was machen das die eine Unterseite haben? so das
es nicht leer ist? und durchsichtig?"; single player's is cg_main.cpp, the same rules).

They are surfaces of the world, as the map compiler left them: no side under them, none against the next crate. One the
server makes a thing is drawn as its entity, with a model made here of the crate - a closed box, its textures on all six
sides, read by the renderer as a file made in memory (FS_VirtualFile) -, and its surfaces of the world are hidden (the
renderer's HideWorldSurface). So are those of the crates that share a surface with it (the map compiler joined their
sides into one) and of those it touches (their side against it has no surface): those are drawn here as such models,
where they stand. CS_MAP_CRATES: "" off; "+" on, then "<crate>:<entity>;" each the server made a thing of - its brush is
taken out of this client's collision too (its predicted movement would run into it). A crate is so:
  WORLD - drawn by the renderer as the world's surfaces (as the map is)
  MODEL - drawn here as its model, where it stands (its brush is still the world's)
  THING - an entity of the game, drawn as one (from when that entity is drawn)
What the string has no more - a map_restart - comes back, all of it; and the brushes when the client game ends.
===========================================================================
*/
#include "cg_local.h"
#include "../../shared/game/md_brushcrates.h"
#include "../../shared/game/md_closedmodel.h"
#include <stdlib.h>

typedef enum
{
	CRATE_WORLD,
	CRATE_MODEL,
	CRATE_THING
} cgCrateState_t;

typedef struct cgCrate_s
{
	byte state;
	byte listed; // in CS_MAP_CRATES (its brush is out of this client's collision)
	int hideFor; // a thing from when that entity (its number + 1; 0: none) is drawn ...
	int hideBy; // ... or by this time at the latest
	qhandle_t hModel; // (CRATE_MODEL: registered when it becomes one)
} cgCrate_t;

#define CG_CRATE_HIDE_LATEST 500 // ms

static cgCrate_t cg_crates[MDC_MOST];
static qboolean cg_cratesOn = qfalse; // the server makes them things and this client's renderer can hide them
static qboolean cg_cratesWorld = qfalse; // the renderer has the world they are of: its surfaces can be hidden

static long CG_CrateReadFile(const char* path, void** buffer)
{
	fileHandle_t f = 0;
	const int len = trap->FS_Open(path, &f, FS_READ);
	*buffer = NULL;
	if (len <= 0 || !f)
	{
		if (f)
		{
			trap->FS_Close(f);
		}
		return 0;
	}
	*buffer = malloc(len);
	if (*buffer)
	{
		trap->FS_Read(*buffer, len, f);
	}
	trap->FS_Close(f);
	return *buffer ? len : 0;
}

static void CG_CrateFreeFile(void* buffer)
{
	free(buffer);
}

// A model the server draws closed - one of the map's it made a thing of (g_things.c Thing_StaticWake; DH 2026-12-12: "die
// anderen map objekte sind unten auch ohne texturen"): made from the map's model, a file in memory under its own name,
// before the renderer reads it. (Again for each name the server gives: the same bytes.)
void CG_ClosedModelMake(const char* name)
{
	char model[MAX_QPATH];
	void* buffer = NULL;
	const unsigned char* closed = NULL;
	int caps = 0, closed_len = 0;
	long len = 0;
	if (!name || !MDM_OpenName(name, model, sizeof model))
	{
		return;
	}
	len = CG_CrateReadFile(model, &buffer);
	if (len <= 0 || !buffer)
	{
		return;
	}
	closed_len = MDM_Close((const unsigned char*)buffer, (int)len, &closed, &caps);
	if (closed_len > 0 && closed)
	{
		trap->FS_VirtualFile(name, closed, closed_len);
	}
	CG_CrateFreeFile(buffer);
}

static const char* CG_CratesMap(void)
{
	return Info_ValueForKey(CG_ConfigString(CS_SERVERINFO), "mapname");
}

// its surfaces of the world as its state has them
static void CG_CrateSurfaces(const int crate)
{
	const mdCrate_t* c = MDC_Crate(crate);
	int s = 0;
	if (!cg_cratesWorld || !c)
	{
		return; // (CG_CratesAfterWorld)
	}
	for (s = 0; s < c->numSurfaces; s++)
	{
		trap->R_HideWorldSurface(c->surfaces[s], cg_crates[crate].state != CRATE_WORLD ? qtrue : qfalse);
	}
}

// drawn as its model from now on (the world's crate no more), and so are those that share a surface with it
static void CG_CrateModel(const int crate)
{
	const int count = MDC_Count();
	const int group = MDC_Crate(crate)->group;
	int o = 0;
	for (o = 0; o < count; o++)
	{
		char name[MAX_QPATH];
		if (cg_crates[o].state != CRATE_WORLD || MDC_Crate(o)->group != group)
		{
			continue;
		}
		MDC_ModelName(o, name, sizeof name);
		cg_crates[o].hModel = trap->R_RegisterModel(name);
		cg_crates[o].state = CRATE_MODEL;
		CG_CrateSurfaces(o);
	}
}

// it is a thing: the entity of the game draws it; those it touches, and those that share a surface with it, are models now
static void CG_CrateThing(const int crate)
{
	const int count = MDC_Count();
	int o = 0;
	CG_CrateModel(crate);
	cg_crates[crate].state = CRATE_THING;
	cg_crates[crate].hideFor = 0;
	for (o = 0; o < count; o++)
	{
		if (o != crate && cg_crates[o].state == CRATE_WORLD && MDC_Touch(crate, o))
		{
			CG_CrateModel(o);
		}
	}
}

// all as the map has them: drawn as the world's, their brushes back in this client's collision
static void CG_CratesAllBack(void)
{
	const int count = MDC_Count();
	int c = 0;
	for (c = 0; c < count; c++)
	{
		if (cg_crates[c].listed && trap->CM_BrushContents)
		{
			trap->CM_BrushContents(MDC_Crate(c)->brush, -1);
		}
		cg_crates[c].listed = 0;
		cg_crates[c].hideFor = 0;
		if (cg_crates[c].state != CRATE_WORLD)
		{
			cg_crates[c].state = CRATE_WORLD;
			CG_CrateSurfaces(c);
		}
	}
}

// CG_RegisterGraphics, before the renderer reads the world: its surfaces of crates are to be kept apart (rend2 joins
// surfaces of one leaf into one - a crate's could be hidden no more)
void CG_CratesBeforeWorld(void)
{
	static int surfaces[MDC_MOST * MDC_MOST_SURFACES];
	int count = 0, c = 0, s = 0, n = 0;
	memset(cg_crates, 0, sizeof cg_crates);
	cg_cratesWorld = qfalse;
	cg_cratesOn = CG_ConfigString(CS_MAP_CRATES)[0] == '+' && trap->R_HideWorldSurface && trap->R_HideWorldSurface(-1, qfalse)
		? qtrue : qfalse;
	if (!cg_cratesOn)
	{
		return; // (the server does not make them things, or a renderer that cannot hide them: none drawn otherwise here)
	}
	count = MDC_Load(CG_CratesMap(), CG_CrateReadFile, CG_CrateFreeFile);
	for (c = 0; c < count; c++)
	{
		const mdCrate_t* crate = MDC_Crate(c);
		for (s = 0; s < crate->numSurfaces; s++)
		{
			surfaces[n++] = crate->surfaces[s];
		}
	}
	if (n)
	{
		trap->R_WorldSurfacesApart(surfaces, n);
	}
}

// ... and after it: their models to be read as files (for the entities, for here)
void CG_CratesAfterWorld(void)
{
	static unsigned char md3[MDC_MODEL_MOST];
	int count = 0, c = 0;
	if (!cg_cratesOn || Q_stricmp(MDC_Map(), CG_CratesMap()) != 0)
	{
		return;
	}
	count = MDC_Count();
	for (c = 0; c < count; c++)
	{
		char name[MAX_QPATH];
		const int len = MDC_Model(c, md3, sizeof md3);
		MDC_ModelName(c, name, sizeof name);
		if (len > 0)
		{
			trap->FS_VirtualFile(name, md3, len);
		}
	}
	cg_cratesWorld = qtrue;
}

// CS_MAP_CRATES changed (or this client came): which the server made things of
void CG_MapCratesUpdate(void)
{
	static byte now[MDC_MOST];
	static int now_ent[MDC_MOST];
	const char* s = CG_ConfigString(CS_MAP_CRATES);
	const int count = MDC_Count();
	int c = 0;
	if (!cg_cratesWorld)
	{
		return;
	}
	memset(now, 0, sizeof now);
	if (*s == '+')
	{
		s++;
	}
	while (*s)
	{
		char* end = NULL;
		const long crate = strtol(s, &end, 10);
		long entnum = -1;
		if (end == s)
		{
			break; // (not a number: the rest is not read)
		}
		s = end;
		if (*s == ':')
		{
			entnum = strtol(s + 1, &end, 10);
			s = end;
		}
		if (crate >= 0 && crate < count)
		{
			now[crate] = 1;
			now_ent[crate] = entnum >= 0 && entnum < MAX_GENTITIES ? (int)entnum : -1;
		}
		while (*s && *s != ';')
		{
			s++;
		}
		if (*s == ';')
		{
			s++;
		}
	}
	for (c = 0; c < count; c++)
	{
		if (cg_crates[c].listed && !now[c])
		{
			CG_CratesAllBack(); // (a map_restart: all of them as the map has them, those still listed again below)
			break;
		}
	}
	for (c = 0; c < count; c++)
	{
		if (!now[c] || cg_crates[c].listed)
		{
			continue;
		}
		cg_crates[c].listed = 1;
		if (trap->CM_BrushContents)
		{
			trap->CM_BrushContents(MDC_Crate(c)->brush, 0);
		}
		if (now_ent[c] >= 0)
		{
			cg_crates[c].hideFor = now_ent[c] + 1; // (CG_DrawCrates makes it a thing when that is drawn)
			cg_crates[c].hideBy = cg.time + CG_CRATE_HIDE_LATEST;
		}
		else
		{
			CG_CrateThing(c);
		}
	}
}

// the client game ends: the brushes this client took out come back (the collision map can outlive it), and the surfaces
void CG_MapCratesRestore(void)
{
	if (cg_cratesWorld)
	{
		CG_CratesAllBack();
	}
	cg_cratesWorld = qfalse;
}

// each frame (with the map's static models): those to be things once their entity is drawn; those drawn here as models
void CG_DrawCrates(void)
{
	refEntity_t ref;
	const int count = MDC_Count();
	int c = 0;
	if (!cg_cratesWorld)
	{
		return;
	}
	memset(&ref, 0, sizeof ref);
	ref.reType = RT_MODEL;
	ref.renderfx = RF_LIGHTING_ORIGIN;
	for (c = 0; c < count; c++)
	{
		cgCrate_t* crate = &cg_crates[c];
		const mdCrate_t* box = NULL;
		vec3_t angles = { 0 };
		if (crate->hideFor && (cg_entities[crate->hideFor - 1].currentValid || cg.time >= crate->hideBy))
		{
			CG_CrateThing(c); // (the game's entity of it is drawn now)
		}
		if (crate->state != CRATE_MODEL || !crate->hModel)
		{
			continue;
		}
		box = MDC_Crate(c);
		angles[YAW] = box->yaw;
		ref.hModel = crate->hModel;
		AnglesToAxis(angles, ref.axis);
		VectorCopy(box->origin, ref.origin);
		VectorCopy(box->origin, ref.lightingOrigin);
		trap->R_AddRefEntityToScene(&ref);
	}
}