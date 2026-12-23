/*
===========================================================================
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2013 - 2015, SerenityJediEngine2027 contributors

This file is part of the SerenityJediEngine2027 source code.

SerenityJediEngine2027 is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License version 2 as
published by the Free Software Foundation.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, see <http://www.gnu.org/licenses/>.
===========================================================================
*/

// tr_image.c
#include "rd-vanilla/tr_local.h"

#ifdef SP_GAME
#include <map>

#include "qcommon/sstring.h"

/*
============================================================================

SKINS

============================================================================
*/

/*
==================
CommaParse

This is unfortunate, but the skin files aren't
compatible with our normal parsing rules.
==================
*/
static char* CommaParse(char** data_p)
{
	int c = 0;
	static	char	com_token[MAX_TOKEN_CHARS];

	char* data = *data_p;
	int len = 0;
	com_token[0] = 0;

	// make sure incoming data is valid
	if (!data) {
		*data_p = nullptr;
		return com_token;
	}

	while (true) {
		// skip whitespace
		while ((c = *reinterpret_cast<const unsigned char*>(data)) <= ' ') {
			if (!c) {
				break;
			}
			data++;
		}

		c = *data;

		// skip double slash comments
		if (c == '/' && data[1] == '/')
		{
			while (*data && *data != '\n')
				data++;
		}
		// skip /* */ comments
		else if (c == '/' && data[1] == '*')
		{
			while (*data && (*data != '*' || data[1] != '/'))
			{
				data++;
			}
			if (*data)
			{
				data += 2;
			}
		}
		else
		{
			break;
		}
	}

	if (c == 0) {
		return "";
	}

	// handle quoted strings
	if (c == '\"')
	{
		data++;
		while (true)
		{
			c = *data++;
			if (c == '\"' || !c)
			{
				com_token[len] = 0;
				*data_p = data;
				return com_token;
			}
			if (len < MAX_TOKEN_CHARS - 1)
			{
				com_token[len] = c;
				len++;
			}
		}
	}

	// parse a regular word
	do
	{
		if (len < MAX_TOKEN_CHARS - 1)
		{
			com_token[len] = c;
			len++;
		}
		data++;
		c = *data;
	} while (c > 32 && c != ',');

	com_token[len] = 0;

	*data_p = data;
	return com_token;
}

/*
class CStringComparator
{
public:
	bool operator()(const char *s1, const char *s2) const { return(stricmp(s1, s2) < 0); }
};
*/
using AnimationCFGs_t = std::map<sstring_t, char* >;
AnimationCFGs_t AnimationCFGs;

// I added this function for development purposes (and it's VM-safe) so we don't have problems
//	with our use of cached models but uncached animation.cfg files (so frame sequences are out of sync
//	if someone rebuild the model while you're ingame and you change levels)...
//
// Usage:  call with psDest == NULL for a size enquire (for malloc),
//				then with NZ ptr for it to copy to your supplied buffer...
//
int RE_GetAnimationCFG(const char* psCFGFilename, char* psDest, const int iDestSize)
{
	char* psText = nullptr;

	const auto it = AnimationCFGs.find(psCFGFilename);
	if (it != AnimationCFGs.end())
	{
		psText = (*it).second;
	}
	else
	{
		// not found, so load it...
		//
		fileHandle_t f = 0;
		const int i_len = ri.FS_FOpenFileRead(psCFGFilename, &f, qfalse);
		if (i_len <= 0)
		{
			return 0;
		}

		psText = static_cast<char*>(R_Malloc(i_len + 1, TAG_ANIMATION_CFG, qfalse));

		ri.FS_Read(psText, i_len, f);
		psText[i_len] = '\0';
		ri.FS_FCloseFile(f);

		AnimationCFGs[psCFGFilename] = psText;
	}

	if (psText)	// sanity, but should always be NZ
	{
		if (psDest)
		{
			Q_strncpyz(psDest, psText, iDestSize);
		}

		return strlen(psText);
	}

	return 0;
}

// only called from devmapbsp, devmapall, or ...
//
void RE_AnimationCFGs_DeleteAll()
{
	for (const auto& AnimationCFG : AnimationCFGs)
	{
		char* psText = AnimationCFG.second;
		R_Free(psText);
	}

	AnimationCFGs.clear();
}
#else
#ifndef DEDICATED
/*
============================================================================

SKINS

============================================================================
*/

static char* CommaParse(char** data_p);
#else
#include <map>
#endif
//can't be dec'd here since we need it for non-dedicated builds now as well.

/*
===============
RE_RegisterSkin

===============
*/

bool gServerSkinHack = false;

shader_t* R_FindServerShader(const char* name, const int* lightmapIndexes, const byte* styles);
static char* CommaParse(char** data_p);
#define MAX_SKINNAME_LONG 256 // a multi-part skin name may be this long (2026-11-16)
#endif

/*
===============
RE_SplitSkins
input = skinname, possibly being a macro for three skins
return= true if three part skins found
output= qualified names to three skins if return is true, undefined if false
===============
*/
static bool RE_SplitSkins(const char* INname, char* skinhead, char* skintorso, char* skinlower)
{	//INname= "models/players/jedi_tf/|head01_skin1|torso01|lower01";
	//INname= "models/players/jedi_tf/|head01_skin1|torso01|lower01";
	if (strchr(INname, '|'))
	{
#ifdef SP_GAME
		char name[MAX_QPATH];
		strcpy(name, INname);
#else
		char name[MAX_SKINNAME_LONG];
		Q_strncpyz(name, INname, sizeof name);
#endif
		char* p = strchr(name, '|');
		*p = 0;
		p++;
		//fill in the base path
		Q_strncpyz(skinhead, name, MAX_QPATH); // callers' buffers are MAX_QPATH: a long skin name overflowed them
		Q_strncpyz(skintorso, name, MAX_QPATH); // callers' buffers are MAX_QPATH: a long skin name overflowed them
		Q_strncpyz(skinlower, name, MAX_QPATH); // callers' buffers are MAX_QPATH: a long skin name overflowed them

		//now get the the individual files

		//advance to second
		char* p2 = strchr(p, '|');
#ifndef SP_GAME
#ifdef DEDICATED
		assert(p2);
#endif
#endif
		if (!p2)
		{
			return false;
		}
		*p2 = 0;
		p2++;
		Q_strcat(skinhead, MAX_QPATH, p);
		Q_strcat(skinhead, MAX_QPATH, ".skin");

		//advance to third
		p = strchr(p2, '|');
#ifndef SP_GAME
#ifdef DEDICATED
		assert(p);
#endif
#endif
		if (!p)
		{
			return false;
		}
		*p = 0;
		p++;
		Q_strcat(skintorso, MAX_QPATH, p2);
		Q_strcat(skintorso, MAX_QPATH, ".skin");

		Q_strcat(skinlower, MAX_QPATH, p);
		Q_strcat(skinlower, MAX_QPATH, ".skin");

		return true;
	}
	return false;
}

#ifdef SP_GAME
/*
===============
RE_SplitSkins5
input = skinname, possibly being a macro for up to five skins (the saber builder, from JA Enhanced)
return= true if it is one: "models/weapons2/saber/|_|skin1|skin2|skin3|skin4|skin5" (1 to 5 parts)
output= qualified names of the parts found (the others stay empty)
===============
*/
static bool RE_SplitSkins5(const char* INname, char parts[5][MAX_QPATH], int* numParts)
{
	const char* sep = strstr(INname, "|_|");
	*numParts = 0;
	if (!sep)
	{
		return false;
	}
	char base[MAX_QPATH];
	const int baseLen = static_cast<int>(sep - INname);
	if (baseLen <= 0 || baseLen >= MAX_QPATH)
	{
		return false;
	}
	memcpy(base, INname, baseLen);
	base[baseLen] = 0;

	const char* p = sep + 3;
	while (*p && *numParts < 5)
	{
		const char* end = strchr(p, '|');
		const int len = end ? static_cast<int>(end - p) : static_cast<int>(strlen(p));
		if (len > 0)
		{
			char part[MAX_QPATH];
			Q_strncpyz(part, p, len + 1 < MAX_QPATH ? len + 1 : MAX_QPATH);
			Com_sprintf(parts[*numParts], MAX_QPATH, "%s%s.skin", base, part);
			(*numParts)++;
		}
		if (!end)
		{
			break;
		}
		p = end + 1;
	}
	return *numParts > 0;
}
#else
#ifndef DEDICATED
/*
===============
RE_SplitSkins5
input = skinname, possibly being a macro for up to five skins (the saber builder, from JA Enhanced)
return= true if it is one: "models/weapons2/saber/|_|skin1|skin2|skin3|skin4|skin5" (1 to 5 parts)
output= qualified names of the parts found (the others stay empty)
===============
*/
static bool RE_SplitSkins5(const char* INname, char parts[5][MAX_QPATH], int* numParts)
{
	const char* sep = strstr(INname, "|_|");
	*numParts = 0;
	if (!sep)
	{
		return false;
	}
	char base[MAX_QPATH];
	const int baseLen = static_cast<int>(sep - INname);
	if (baseLen <= 0 || baseLen >= MAX_QPATH)
	{
		return false;
	}
	memcpy(base, INname, baseLen);
	base[baseLen] = 0;

	const char* p = sep + 3;
	while (*p && *numParts < 5)
	{
		const char* end = strchr(p, '|');
		const int len = end ? static_cast<int>(end - p) : static_cast<int>(strlen(p));
		if (len > 0)
		{
			char part[MAX_QPATH];
			Q_strncpyz(part, p, len + 1 < MAX_QPATH ? len + 1 : MAX_QPATH);
			Com_sprintf(parts[*numParts], MAX_QPATH, "%s%s.skin", base, part);
			(*numParts)++;
		}
		if (!end)
		{
			break;
		}
		p = end + 1;
	}
	return *numParts > 0;
}
#endif
#endif

// given a name, go get the skin we want and return
static qhandle_t RE_RegisterIndividualSkin(const char* name, const qhandle_t hSkin)
{
#ifdef SP_GAME
	skinSurface_t* surf = nullptr;
#endif
	char* text = nullptr, * text_p = nullptr;
	char		surfName[MAX_QPATH];

	// load and parse the skin file
#ifdef SP_GAME
	ri.FS_ReadFile(name, (void**)&text);
	if (!text) {
		ri.Printf(PRINT_WARNING, "WARNING: RE_RegisterSkin( '%s' ) failed to load!\n", name);
#else
#ifndef DEDICATED
	ri.FS_ReadFile(name, (void**)&text);
#else
	ri.FS_ReadFile(name, reinterpret_cast<void**>(&text));
#endif
	if (!text) {
#ifndef FINAL_BUILD
#ifndef DEDICATED
		ri.Printf(PRINT_ALL, "WARNING: RE_RegisterSkin( '%s' ) failed to load!\n", name);
#else
		Com_Printf("WARNING: RE_RegisterSkin( '%s' ) failed to load!\n", name);
#endif
#endif
#endif
		return 0;
	}

	assert(tr.skins[hSkin]);	//should already be setup, but might be an 3part append

	skin_t* skin = tr.skins[hSkin];

	text_p = text;
	while (text_p && *text_p) {
		// get surface name
		const char* token = CommaParse(&text_p);
		Q_strncpyz(surfName, token, sizeof surfName);

		if (!token[0]) {
			break;
		}
		// lowercase the surface name so skin compares are faster
		Q_strlwr(surfName);

		if (*text_p == ',') {
			text_p++;
		}

		if (strncmp(token, "tag_", 4) == 0) {	//these aren't in there, but just in case you load an id style one...
			//these aren't in there, but just in case you load an id style one...
			continue;
		}

		// parse the shader name
		token = CommaParse(&text_p);

#ifdef SP_GAME
#ifndef JK2_MODE
		if (strlen(surfName) >= 4 && strcmp(&surfName[strlen(surfName) - 4], "_off") == 0)
		{
			if (strcmp(token, "*off") == 0)
			{
				continue;	//don't need these double offs
			}
			surfName[strlen(surfName) - 4] = 0;	//remove the "_off"
		}
#endif
		// skip a surface this skin already has (3-part skins made of full copies list each surface three times;
		// the renderer uses the first match anyway) so they don't run into the surface limit; "*off" entries are always kept
		bool skinDupSurface = false;
		for (int existing = 0; existing < skin->numSurfaces; existing++)
		{
			if (!strcmp(skin->surfaces[existing]->name, surfName))
			{
				skinDupSurface = true;
				break;
			}
		}
		if (skinDupSurface && strcmp(token, "*off") != 0) // an "*off" entry still turns its surface off
		{
			continue;
		}
		if (static_cast<unsigned>(skin->numSurfaces) >= std::size(skin->surfaces))
		{
			assert(ARRAY_LEN(skin->surfaces) > static_cast<unsigned>(skin->numSurfaces));
			ri.Printf(PRINT_WARNING, "WARNING: RE_RegisterSkin( '%s' ) more than %u surfaces!\n", name, std::size(skin->surfaces));
			break;
		}
		surf = skin->surfaces[skin->numSurfaces] = static_cast<skinSurface_t*>(R_Hunk_Alloc(sizeof * skin->surfaces[0], qtrue));
#else
		if (strlen(surfName) >= 4 && strcmp(&surfName[strlen(surfName) - 4], "_off") == 0)
		{
			if (strcmp(token, "*off") == 0)
			{
				continue;	//don't need these double offs
			}
			surfName[strlen(surfName) - 4] = 0;	//remove the "_off"
		}
#ifndef DEDICATED
		// skip a surface this skin already has (3-part skins made of full copies list each surface three times;
		// the renderer uses the first match anyway) so they don't run into the surface limit; "*off" entries are always kept
		bool skinDupSurface = false;
		for (int existing = 0; existing < skin->numSurfaces; existing++)
		{
			if (!strcmp(skin->surfaces[existing]->name, surfName))
			{
				skinDupSurface = true;
				break;
			}
		}
		if (skinDupSurface && strcmp(token, "*off") != 0) // an "*off" entry still turns its surface off
		{
			continue;
		}
		if (static_cast<unsigned>(skin->numSurfaces) >= std::size(skin->surfaces))
		{
			assert(ARRAY_LEN(skin->surfaces) > static_cast<unsigned>(skin->numSurfaces));
			ri.Printf(PRINT_ALL, "WARNING: RE_RegisterSkin( '%s' ) more than %u surfaces!\n", name, std::size(skin->surfaces));
#else
		if (static_cast<int>(std::size(skin->surfaces)) <= skin->numSurfaces)
		{
			assert(static_cast<int>(sizeof skin->surfaces / sizeof skin->surfaces[0]) > skin->numSurfaces);
			Com_Printf("WARNING: RE_RegisterSkin( '%s' ) more than %u surfaces!\n", name, std::size(skin->surfaces));
#endif
			break;
		}
		const auto surf = static_cast<skinSurface_t*>(Hunk_Alloc(sizeof * skin->surfaces[0], h_low));
#ifndef DEDICATED
		skin->surfaces[skin->numSurfaces] = (_skinSurface_t*)surf;
#else
		skin->surfaces[skin->numSurfaces] = reinterpret_cast<_skinSurface_t*>(surf);
#endif
#endif
		Q_strncpyz(surf->name, surfName, sizeof surf->name);

#ifdef SP_GAME
		surf->shader = R_FindShader(token, lightmapsNone, stylesDefault, qtrue);
#else
		if (gServerSkinHack)	surf->shader = R_FindServerShader(token, lightmapsNone, stylesDefault);
		else					surf->shader = R_FindShader(token, lightmapsNone, stylesDefault, qtrue);
#endif
		skin->numSurfaces++;
	}

	ri.FS_FreeFile(text);

	// never let a skin have 0 shaders
	if (skin->numSurfaces == 0) {
		return 0;		// use default skin
	}

	return hSkin;
}

#ifdef SP_GAME
/*
===============
RE_RegisterSkin

===============
*/
qhandle_t RE_RegisterSkin(const char* name)
{
	qhandle_t hSkin = 0;
	skin_t* skin = nullptr;

	if (!tr.numSkins)
	{
		R_InitSkins(); //make sure we have numSkins set to at least one.
	}

	if (!name || !name[0]) {
		Com_Printf("Empty name passed to RE_RegisterSkin\n");
		return 0;
	}

	if (strlen(name) >= MAX_QPATH)
	{
		Com_Printf("Skin name exceeds MAX_SKINNAME_PATH\n");
		return 0;
	}

	// see if the skin is already loaded
	for (hSkin = 1; hSkin < tr.numSkins; hSkin++)
	{
		skin = tr.skins[hSkin];
		if (!Q_stricmp(skin->name, name))
		{
			if (skin->numSurfaces == 0)
			{
				return 0;		// default skin
			}
			return hSkin;
		}
	}

	if (tr.numSkins == MAX_SKINS)
	{
		ri.Printf(PRINT_WARNING, "WARNING: RE_RegisterSkin( '%s' ) MAX_SKINS hit\n", name);
		return 0;
	}
	// allocate a new skin
	tr.numSkins++;
	skin = static_cast<skin_t*>(R_Hunk_Alloc(sizeof(skin_t), qtrue));
	tr.skins[hSkin] = skin;
	Q_strncpyz(skin->name, name, sizeof skin->name);	//always make one so it won't search for it again

	// If not a .skin file, load as a single shader	- then return
	if (strcmp(name + strlen(name) - 5, ".skin") != 0)
	{
#ifdef JK2_MODE
		skin->numSurfaces = 1;
		skin->surfaces[0] = (skinSurface_t*)R_Hunk_Alloc(sizeof(skin->surfaces[0]), qtrue);
		skin->surfaces[0]->shader = R_FindShader(name, lightmapsNone, stylesDefault, qtrue);
		return hSkin;
#endif
	}

	char skinhead[MAX_QPATH] = { 0 };
	char skintorso[MAX_QPATH] = { 0 };
	char skinlower[MAX_QPATH] = { 0 };
	char skinParts[5][MAX_QPATH] = {};
	int numSkinParts = 0;
	if (RE_SplitSkins5(name, skinParts, &numSkinParts))
	{//up to five parts (the saber builder): each part appends its surfaces
		for (int i = 0; i < numSkinParts && hSkin; i++)
		{
			hSkin = RE_RegisterIndividualSkin(skinParts[i], hSkin);
		}
	}
	else if (RE_SplitSkins(name, reinterpret_cast<char*>(&skinhead), reinterpret_cast<char*>(&skintorso), reinterpret_cast<char*>(&skinlower)))
	{//three part
		hSkin = RE_RegisterIndividualSkin(skinhead, hSkin);
		if (hSkin && strcmp(skinhead, skintorso) != 0)
		{
			hSkin = RE_RegisterIndividualSkin(skintorso, hSkin);
		}

		if (hSkin && strcmp(skinhead, skinlower) != 0 && strcmp(skintorso, skinlower) != 0)
		{
			// Very ugly way of doing this, need to stop the game from registering the last listed "model_" skin in the menu as the lower skin can get cut off.
			// If using a model_ skin, we'll register the head (which shouldn't be cut off). Otherwise, keep the original behavior for the custom skins.
			char* skin = nullptr;
			skin = strrchr(skinhead, '/');
			if (!strncmp(skin, "/model_", 7))
			{
				hSkin = RE_RegisterIndividualSkin(skinhead, hSkin);
			}
			else
			{
				hSkin = RE_RegisterIndividualSkin(skinlower, hSkin);
			}
		}
	}
	else
	{//single skin
		hSkin = RE_RegisterIndividualSkin(name, hSkin);
	}
	return hSkin;
}

/*
===============
R_InitSkins
===============
*/
void R_InitSkins(void)
{
	tr.numSkins = 1;

	// make the default skin have all default shaders
	skin_t* skin = tr.skins[0] = static_cast<skin_t*>(R_Hunk_Alloc(sizeof(skin_t), qtrue));
	Q_strncpyz(skin->name, "<default skin>", sizeof skin->name);
	skin->numSurfaces = 1;
	skin->surfaces[0] = static_cast<skinSurface_t*>(R_Hunk_Alloc(sizeof * skin->surfaces[0], qtrue));
	skin->surfaces[0]->shader = tr.defaultShader;
}

/*
===============
R_GetSkinByHandle
===============
*/
skin_t* R_GetSkinByHandle(const qhandle_t hSkin) {
	if (hSkin < 1 || hSkin >= tr.numSkins) {
		return tr.skins[0];
	}
	return tr.skins[hSkin];
}

/*
===============
R_SkinList_f
===============
*/
void R_SkinList_f(void)
{
	ri.Printf(PRINT_ALL, "------------------\n");

	for (int i = 0; i < tr.numSkins; i++) {
		skin_t* skin = tr.skins[i];
		ri.Printf(PRINT_ALL, "%3i:%s\n", i, skin->name);
		for (int j = 0; j < skin->numSurfaces; j++) {
			ri.Printf(PRINT_ALL, "       %s = %s\n",
				skin->surfaces[j]->name, skin->surfaces[j]->shader->name);
		}
	}
	ri.Printf(PRINT_ALL, "------------------\n");
}
#else
// (2026-11-16, DH) a multi-part skin name ("models/players/<folder>/|head|torso|lower") may be longer than MAX_QPATH
// when the character's folder name is long (omicron_iridonian_nohood): each part file must still fit in MAX_QPATH,
// and the skin table keeps a short key for the long name (its start plus a hash)
static qboolean RE_LongSkinNameOk(const char* name)
{
	const char* bar = strchr(name, '|');
	if (!bar)
	{
		return qtrue;
	}
	const int base = static_cast<int>(bar - name);
	const char* p = bar + 1;
	while (*p)
	{
		const char* end = strchr(p, '|');
		const int len = end ? static_cast<int>(end - p) : static_cast<int>(strlen(p));
		if (base + len + 5 >= MAX_QPATH)
		{
			return qfalse;
		}
		if (!end)
		{
			break;
		}
		p = end + 1;
	}
	return qtrue;
}

static const char* RE_SkinKey(const char* name)
{
	static char key[MAX_QPATH];
	const size_t len = strlen(name);
	if (len < MAX_QPATH)
	{
		return name;
	}
	unsigned int h = 2166136261u;
	for (size_t i = 0; i < len; i++)
	{
		h ^= static_cast<unsigned char>(tolower(static_cast<unsigned char>(name[i])));
		h *= 16777619u;
	}
	Com_sprintf(key, sizeof key, "%.48s#%08x", name, h);
	return key;
}

qhandle_t RE_RegisterSkin(const char* name)
{
	qhandle_t hSkin = 0;
	skin_t* skin = nullptr;

	if (!name || !name[0]) {
#ifndef DEDICATED
		ri.Printf(PRINT_ALL, "Empty name passed to RE_RegisterSkin\n");
#else
		Com_Printf("Empty name passed to RE_RegisterSkin\n");
#endif
		return 0;
	}

	if (strlen(name) >= (strchr(name, '|') ? MAX_SKINNAME_LONG : MAX_QPATH) || !RE_LongSkinNameOk(name))
	{
#ifndef DEDICATED
		ri.Printf(PRINT_ALL, "Skin name exceeds MAX_QPATH\n");
#else
		Com_Printf("Skin name exceeds MAX_QPATH\n");
#endif
		return 0;
	}

	// see if the skin is already loaded
	for (hSkin = 1; hSkin < tr.numSkins; hSkin++)
	{
		skin = tr.skins[hSkin];
		if (!Q_stricmp(skin->name, RE_SkinKey(name)))
		{
			if (skin->numSurfaces == 0)
			{
				return 0;		// default skin
			}
			return hSkin;
		}
	}

	// allocate a new skin
	if (tr.numSkins == MAX_SKINS)
	{
#ifndef DEDICATED
		ri.Printf(PRINT_ALL, "WARNING: RE_RegisterSkin( '%s' ) MAX_SKINS hit\n", name);
#else
		Com_Printf("WARNING: RE_RegisterSkin( '%s' ) MAX_SKINS hit\n", name);
#endif
		return 0;
	}
	tr.numSkins++;
	skin = static_cast<skin_s*>(Hunk_Alloc(sizeof(skin_t), h_low));
	tr.skins[hSkin] = skin;
	Q_strncpyz(skin->name, RE_SkinKey(name), sizeof skin->name);
	skin->numSurfaces = 0;

	// make sure the render thread is stopped
	R_IssuePendingRenderCommands();

	// If not a .skin file, load as a single shader
	if (strcmp(name + strlen(name) - 5, ".skin") != 0)
	{
	}

	char skinhead[MAX_QPATH] = { 0 };
	char skintorso[MAX_QPATH] = { 0 };
	char skinlower[MAX_QPATH] = { 0 };
#ifndef DEDICATED
	char skinParts[5][MAX_QPATH] = {};
	int numSkinParts = 0;
	if (RE_SplitSkins5(name, skinParts, &numSkinParts))
	{//up to five parts (the saber builder): each part appends its surfaces
		for (int i = 0; i < numSkinParts && hSkin; i++)
		{
			hSkin = RE_RegisterIndividualSkin(skinParts[i], hSkin);
		}
	}
	else if (RE_SplitSkins(name, (char*)&skinhead, (char*)&skintorso, (char*)&skinlower))
	{//three part
#else
	if (RE_SplitSkins(name, (char*)&skinhead, (char*)&skintorso, (char*)&skinlower))
	{//three part
#endif
		hSkin = RE_RegisterIndividualSkin(skinhead, hSkin);
		if (hSkin && strcmp(skinhead, skintorso) != 0)
		{
			hSkin = RE_RegisterIndividualSkin(skintorso, hSkin);
		}

		if (hSkin && strcmp(skinhead, skinlower) != 0 && strcmp(skintorso, skinlower) != 0)
		{
			// Very ugly way of doing this, need to stop the game from registering the last listed "model_" skin in the menu as the lower skin can get cut off.
			// If using a model_ skin, we'll register the head (which shouldn't be cut off). Otherwise, keep the original behavior for the custom skins.
			char* skin = nullptr;
			skin = strrchr(skinhead, '/');
			if (!strncmp(skin, "/model_", 7))
			{
				hSkin = RE_RegisterIndividualSkin(skinhead, hSkin);
			}
			else
			{
				hSkin = RE_RegisterIndividualSkin(skinlower, hSkin);
			}
		}
	}
	else
	{//single skin
		hSkin = RE_RegisterIndividualSkin(name, hSkin);
	}
	return hSkin;
}

/*
==================
CommaParse

This is unfortunate, but the skin files aren't
compatible with our normal parsing rules.
==================
*/
static char* CommaParse(char** data_p) {
	int c = 0;
	static	char	com_token[MAX_TOKEN_CHARS];

	char* data = *data_p;
	int len = 0;
	com_token[0] = 0;

	// make sure incoming data is valid
	if (!data) {
		*data_p = nullptr;
		return com_token;
	}

	while (true) {
		// skip whitespace
#ifndef DEDICATED
		while ((c = *(const unsigned char* /*eurofix*/)data) <= ' ') {
#else
		while ((c = *reinterpret_cast<const unsigned char*>(data)) <= ' ')
		{
#endif
			if (!c) {
				break;
			}
			data++;
		}

		c = *data;

		// skip double slash comments
		if (c == '/' && data[1] == '/')
		{
			while (*data && *data != '\n')
				data++;
		}
		// skip /* */ comments
		else if (c == '/' && data[1] == '*')
		{
			while (*data && (*data != '*' || data[1] != '/'))
			{
				data++;
			}
			if (*data)
			{
				data += 2;
			}
		}
		else
		{
			break;
		}
	}

	if (c == 0) {
		return "";
	}

	// handle quoted strings
	if (c == '\"')
	{
		data++;
		while (true)
		{
			c = *data++;
			if (c == '\"' || !c)
			{
				com_token[len] = 0;
				*data_p = data;
				return com_token;
			}
			if (len < MAX_TOKEN_CHARS - 1)
			{
				com_token[len] = c;
				len++;
			}
		}
	}

	// parse a regular word
	do
	{
		if (len < MAX_TOKEN_CHARS - 1)
		{
			com_token[len] = c;
			len++;
		}
		data++;
		c = *data;
	} while (c > 32 && c != ',');

	com_token[len] = 0;

	*data_p = data;
	return com_token;
}

/*
===============
RE_RegisterServerSkin

Mangled version of the above function to load .skin files on the server.
===============
*/
qhandle_t RE_RegisterServerSkin(const char* name) {
	if (ri.Cvar_VariableIntegerValue("cl_running") &&
		ri.Com_TheHunkMarkHasBeenMade() &&
		ShaderHashTableExists())
	{ //If the client is running then we can go straight into the normal registerskin func
		//If the client is running then we can go straight into the normal registerskin func
		return RE_RegisterSkin(name);
	}

	gServerSkinHack = true;
	const qhandle_t r = RE_RegisterSkin(name);
	gServerSkinHack = false;

	return r;
}

/*
===============
R_InitSkins
===============
*/
void	R_InitSkins(void) {
	tr.numSkins = 1;

	// make the default skin have all default shaders
	skin_t* skin = tr.skins[0] = static_cast<skin_s*>(ri.Hunk_Alloc(sizeof(skin_t), h_low));
	Q_strncpyz(skin->name, "<default skin>", sizeof skin->name);
	skin->numSurfaces = 1;
	skin->surfaces[0] = static_cast<_skinSurface_t*>(ri.Hunk_Alloc(sizeof(skinSurface_t), h_low));
	skin->surfaces[0]->shader = tr.defaultShader;
}

/*
===============
R_GetSkinByHandle
===============
*/
skin_t* R_GetSkinByHandle(const qhandle_t hSkin) {
	if (hSkin < 1 || hSkin >= tr.numSkins) {
		return tr.skins[0];
	}
	return tr.skins[hSkin];
}

#ifndef DEDICATED
/*
===============
R_SkinList_f
===============
*/
void R_SkinList_f(void)
{
	ri.Printf(PRINT_ALL, "------------------\n");

	for (int i = 0; i < tr.numSkins; i++) {
		skin_t* skin = tr.skins[i];

		ri.Printf(PRINT_ALL, "%3i:%s\n", i, skin->name);
		for (int j = 0; j < skin->numSurfaces; j++) {
			ri.Printf(PRINT_ALL, "       %s = %s\n",
				skin->surfaces[j]->name, static_cast<shader_t*>(skin->surfaces[j]->shader)->name);
		}
	}
	ri.Printf(PRINT_ALL, "------------------\n");
}
#endif
#endif
