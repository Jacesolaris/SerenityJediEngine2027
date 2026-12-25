/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2005 - 2015, ioquake3 contributors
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

/*****************************************************************************
 * name:		files.cpp
 *
 * desc:		file code
 *
 *****************************************************************************/

#ifdef SP_GAME
#include "qcommon/q_shared.h"
#else
#include "qcommon/qcommon.h"
#endif
#include "q_profile.h"
#include <cerrno>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#if defined(_WIN32)
#include <io.h>
#else
#include <dirent.h>
#endif

#ifdef SP_GAME
#include "qcommon/qcommon.h"

#ifndef FINAL_BUILD
#include "client/client.h"
#endif
#else
#ifndef DEDICATED
#ifndef FINAL_BUILD
#include "client/client.h"
#endif
#endif
#endif
#include <minizip/unzip.h>

#ifndef SP_GAME
#if defined(_WIN32)
#include <windows.h>
#endif
#endif

 // for rmdir
#if defined (_MSC_VER)
#include <direct.h>
#else
#include <unistd.h>
#endif

#ifdef SP_GAME
#if defined(_WIN32)
#include <windows.h>
#endif
#endif
#include <sys\sys_public.h>
#include <qcommon\q_string.h>

#ifdef SP_GAME
/*
=============================================================================

QUAKE3 FILESYSTEM

All of Quake's data access is through a hierarchical file system, but the contents of
the file system can be transparently merged from several sources.

A "qpath" is a reference to game file data.  MAX_ZPATH is 256 characters, which must include
a terminating zero. "..", "\\", and ":" are explicitly illegal in qpaths to prevent any
references outside the quake directory system.

The "base path" is the path to the directory holding all the game directories and usually
the executable.  It defaults to ".", but can be overridden with a "+set fs_basepath c:\quake3"
command line to allow code debugging in a different directory.  Basepath cannot
be modified at all after startup.  Any files that are created (demos, screenshots,
etc) will be created relative to the base path, so base path should usually be writable.

The "home path" is the path used for all write access. On win32 systems we have "base path"
== "home path", but on *nix systems the base installation is usually readonly, and
"home path" points to ~/.q3a or similar

The user can also install custom mods and content in "home path", so it should be searched
along with "home path" and "cd path" for game content.

The "base game" is the directory under the paths where data comes from by default, and
can be either "baseq3" or "demoq3".

The "current game" may be the same as the base game, or it may be the name of another
directory under the paths that should be searched for files before looking in the base game.
This is the basis for addons.

Clients automatically set the game directory after receiving a gamestate from a server,
so only servers need to worry about +set fs_game.

No other directories outside of the base game and current game will ever be referenced by
filesystem functions.

To save disk space and speed loading, directory trees can be collapsed into zip files.
The files use a ".pk3" extension to prevent users from unzipping them accidentally, but
otherwise the are simply normal uncompressed zip files.  A game directory can have multiple
zip files of the form "pak0.pk3", "pak1.pk3", etc.  Zip files are searched in decending order
from the highest number to the lowest, and will always take precedence over the filesystem.
This allows a pk3 distributed as a patch to override all existing data.

Because we will have updated executables freely available online, there is no point to
trying to restrict demo / oem versions of the game with code changes.  Demo / oem versions
should be exactly the same executables as release versions, but with different data that
automatically restricts where game media can come from to prevent add-ons from working.

File search order: when FS_FOpenFileRead gets called it will go through the fs_searchpaths
structure and stop on the first successful hit. fs_searchpaths is built with successive
calls to FS_AddGameDirectory

Additionaly, we search in several subdirectories:
current game is the current mode
base game is a variable to allow mods based on other mods
(such as baseq3 + missionpack content combination in a mod for instance)
BASEGAME is the hardcoded base game ("baseq3")

e.g. the qpath "sound/newstuff/test.wav" would be searched for in the following places:

home path + current game's zip files
home path + current game's directory
base path + current game's zip files
base path + current game's directory
cd path + current game's zip files
cd path + current game's directory

home path + base game's zip file
home path + base game's directory
base path + base game's zip file
base path + base game's directory
cd path + base game's zip file
cd path + base game's directory

home path + BASEGAME's zip file
home path + BASEGAME's directory
base path + BASEGAME's zip file
base path + BASEGAME's directory
cd path + BASEGAME's zip file
cd path + BASEGAME's directory

server download, to be written to home path + current game's directory

The filesystem can be safely shutdown and reinitialized with different
basedir / cddir / game combinations, but all other subsystems that rely on it
(sound, video) must also be forced to restart.

Because the same files are loaded by both the clip model (CM_) and renderer (TR_)
subsystems, a simple single-file caching scheme is used.  The CM_ subsystems will
load the file with a request to cache.  Only one file will be kept cached at a time,
so any models that are going to be referenced by both subsystems should alternate
between the CM_ load function and the ref load function.

TODO: A qpath that starts with a leading slash will always refer to the base game, even if another
game is currently active.  This allows character models, skins, and sounds to be downloaded
to a common directory no matter which game is active.

How to prevent downloading zip files?
Pass pk3 file names in systeminfo, and download before FS_Restart()?

Aborting a download disconnects the client from the server.

How to mark files as downloadable?  Commercial add-ons won't be downloadable.

Non-commercial downloads will want to download the entire zip file.
the game would have to be reset to actually read the zip in

Auto-update information

Path separators

Casing

  separate server gamedir and client gamedir, so if the user starts
  a local game after having connected to a network game, it won't stick
  with the network game.

  allow menu options for game selection?

Read / write config to floppy option.

Different version coexistance?

When building a pak file, make sure a q3config.cfg isn't present in it,
or configs will never get loaded from disk!

  todo:

  downloading (outside fs?)
  game directory passing and restarting

=============================================================================

*/

/*static const uint32_t pak_checksums[] = {
	0u,
};

static const uint32_t bonuspak_checksum = 0u;*/

constexpr auto MAX_ZPATH = 256;
constexpr auto MAX_SEARCH_PATHS = 4096;
constexpr auto MAX_FILEHASH_SIZE = 1024;

using fileInPack_t = struct fileInPack_s {
#else
/*
=============================================================================

QUAKE3 FILESYSTEM

All of Quake's data access is through a hierarchical file system, but the contents of
the file system can be transparently merged from several sources.

A "qpath" is a reference to game file data.  MAX_ZPATH is 256 characters, which must include
a terminating zero. "..", "\\", and ":" are explicitly illegal in qpaths to prevent any
references outside the quake directory system.

The "base path" is the path to the directory holding all the game directories and usually
the executable.  It defaults to ".", but can be overridden with a "+set fs_basepath c:\quake3"
command line to allow code debugging in a different directory.  Basepath cannot
be modified at all after startup.  Any files that are created (demos, screenshots,
etc) will be created relative to the base path, so base path should usually be writable.

The "home path" is the path used for all write access. On win32 systems we have "base path"
== "home path", but on *nix systems the base installation is usually readonly, and
"home path" points to ~/.q3a or similar

The user can also install custom mods and content in "home path", so it should be searched
along with "home path" and "cd path" for game content.

The "base game" is the directory under the paths where data comes from by default, and
can be either "baseq3" or "demoq3".

The "current game" may be the same as the base game, or it may be the name of another
directory under the paths that should be searched for files before looking in the base game.
This is the basis for addons.

Clients automatically set the game directory after receiving a gamestate from a server,
so only servers need to worry about +set fs_game.

No other directories outside of the base game and current game will ever be referenced by
filesystem functions.

To save disk space and speed loading, directory trees can be collapsed into zip files.
The files use a ".pk3" extension to prevent users from unzipping them accidentally, but
otherwise the are simply normal uncompressed zip files.  A game directory can have multiple
zip files of the form "pak0.pk3", "pak1.pk3", etc.  Zip files are searched in decending order
from the highest number to the lowest, and will always take precedence over the filesystem.
This allows a pk3 distributed as a patch to override all existing data.

Because we will have updated executables freely available online, there is no point to
trying to restrict demo / oem versions of the game with code changes.  Demo / oem versions
should be exactly the same executables as release versions, but with different data that
automatically restricts where game media can come from to prevent add-ons from working.

File search order: when FS_FOpenFileRead gets called it will go through the fs_searchpaths
structure and stop on the first successful hit. fs_searchpaths is built with successive
calls to FS_AddGameDirectory

Additionaly, we search in several subdirectories:
current game is the current mode
base game is a variable to allow mods based on other mods
(such as baseq3 + missionpack content combination in a mod for instance)
BASEGAME is the hardcoded base game ("baseq3")

e.g. the qpath "sound/newstuff/test.wav" would be searched for in the following places:

home path + current game's zip files
home path + current game's directory
base path + current game's zip files
base path + current game's directory
cd path + current game's zip files
cd path + current game's directory

home path + base game's zip file
home path + base game's directory
base path + base game's zip file
base path + base game's directory
cd path + base game's zip file
cd path + base game's directory

home path + BASEGAME's zip file
home path + BASEGAME's directory
base path + BASEGAME's zip file
base path + BASEGAME's directory
cd path + BASEGAME's zip file
cd path + BASEGAME's directory

server download, to be written to home path + current game's directory

The filesystem can be safely shutdown and reinitialized with different
basedir / cddir / game combinations, but all other subsystems that rely on it
(sound, video) must also be forced to restart.

Because the same files are loaded by both the clip model (CM_) and renderer (TR_)
subsystems, a simple single-file caching scheme is used.  The CM_ subsystems will
load the file with a request to cache.  Only one file will be kept cached at a time,
so any models that are going to be referenced by both subsystems should alternate
between the CM_ load function and the ref load function.

TODO: A qpath that starts with a leading slash will always refer to the base game, even if another
game is currently active.  This allows character models, skins, and sounds to be downloaded
to a common directory no matter which game is active.

How to prevent downloading zip files?
Pass pk3 file names in systeminfo, and download before FS_Restart()?

Aborting a download disconnects the client from the server.

How to mark files as downloadable?  Commercial add-ons won't be downloadable.

Non-commercial downloads will want to download the entire zip file.
the game would have to be reset to actually read the zip in

Auto-update information

Path separators

Casing

  separate server gamedir and client gamedir, so if the user starts
  a local game after having connected to a network game, it won't stick
  with the network game.

  allow menu options for game selection?

Read / write config to floppy option.

Different version coexistance?

When building a pak file, make sure a q3config.cfg isn't present in it,
or configs will never get loaded from disk!

  todo:

  downloading (outside fs?)
  game directory passing and restarting

=============================================================================

*/

#define MAX_ZPATH			256
#define	MAX_SEARCH_PATHS	4096
#define MAX_FILEHASH_SIZE	1024

typedef struct fileInPack_s {
#endif
	char* name;		// name of the file
	unsigned long			pos;		// file info position in zip
	unsigned long			len;		// uncompress file size
	fileInPack_s* next;		// next file in the hash
#ifdef SP_GAME
};

using pack_t = struct pack_s {
#else
} fileInPack_t;

typedef struct pack_s {
#endif
	char			pakPathname[MAX_OSPATH];	// c:\jediacademy\gamedata\base
	char			pakFilename[MAX_OSPATH];	// c:\jediacademy\gamedata\base\assets0.pk3
	char			pakBasename[MAX_OSPATH];	// assets0
	char			pakGamename[MAX_OSPATH];	// base
	unzFile			handle;						// handle to zip file
	int				checksum;					// regular checksum
#ifdef SP_GAME
	int				numfiles;					// number of files in pk3
#else
	int				pure_checksum;				// checksum for pure
	int				numfiles;					// number of files in pk3
	int				referenced;					// referenced file flags
#endif
	int				hashSize;					// hash table size (power of 2)
	fileInPack_t** hashTable;					// hash table
	fileInPack_t* buildBuffer;				// buffer with the filenames etc.
	int				gameData;					// FS_DATA_JKA / FS_DATA_JKO: one game's own data (fs_jkaPaks / fs_jkoPaks), 0 = neither
#ifdef SP_GAME
};
#else
} pack_t;
#endif

// (2026-12-11, MD9 3295c91) the original data of the two games (FS_OtherGameSound)
// (2026-12-11) the original data of the two games (FS_OtherGameSound)
#define FS_DATA_JKA		1
#define FS_DATA_JKO		2

#ifdef SP_GAME
using directory_t = struct directory_s {
#else
typedef struct directory_s {
#endif
	char		path[MAX_OSPATH];		// c:\jediacademy\gamedata
	char		fullpath[MAX_OSPATH];	// c:\jediacademy\gamedata\base
	char		gamedir[MAX_OSPATH];	// base
#ifdef SP_GAME
};

using searchpath_t = struct searchpath_s {
#else
} directory_t;

typedef struct searchpath_s {
#endif
	searchpath_s* next;

	pack_t* pack;		// only one of pack / dir will be non NULL
	directory_t* dir;
#ifdef SP_GAME
};
#else
} searchpath_t;
#endif

static char		fs_gamedir[MAX_OSPATH];	// this will be a single file name with no separators
static cvar_t* fs_debug;
static cvar_t* fs_homepath;

#ifdef MACOS_X
// Also search the .app bundle for .pk3 files
static cvar_t* fs_apppath;
#endif

static cvar_t* fs_basepath;
static cvar_t* fs_basegame;
static cvar_t* fs_cdpath;
static cvar_t* fs_copyfiles;
static cvar_t* fs_gamedirvar;
static cvar_t* fs_dirbeforepak; //rww - when building search path, keep directories at top and insert pk3's under them
static cvar_t* fs_jkaPaks;		// (2026-12-11) the pk3s with Jedi Academy's own data (names without .pk3)
static cvar_t* fs_jkoPaks;		// (2026-12-11) the pk3s with Jedi Outcast's own data
#ifndef SP_GAME
static cvar_t* fs_comOutcast;	// com_outcast: set by the game module from the map name (G_InitGame)
static cvar_t* fs_svOutcast;	// sv_outcast: the server's com_outcast, sent to the clients in the systeminfo
#endif
static qboolean fs_gameDataSet;	// the paks' gameData follows the two lists
static searchpath_t* fs_searchpaths;
static int			fs_readCount;			// total bytes read
static int			fs_loadCount;			// total files read
static int			fs_packFiles = 0;		// total number of files in packs

#ifdef SP_GAME
using qfile_gut = union qfile_gus {
	FILE* o;
	unzFile		z;
};

using qfile_ut = struct qfile_us {
	qfile_gut	file;
	qboolean	unique;
};

using fileHandleData_t = struct fileHandleData_s {
#else
static int			fs_fakeChkSum;
static int			fs_checksumFeed;

typedef union qfile_gus {
	FILE* o;
	unzFile		z;
} qfile_gut;

typedef struct qfile_us {
	qfile_gut	file;
	qboolean	unique;
} qfile_ut;

typedef struct fileHandleData_s {
#endif
	qfile_ut	handleFiles;
	qboolean	handleSync;
	int			fileSize;
	int			zipFilePos;
	int			zipFileLen;
	qboolean	zipFile;
	char		name[MAX_ZPATH];
#ifdef SP_GAME
};
#else
} fileHandleData_t;
#endif

static fileHandleData_t	fsh[MAX_FILE_HANDLES];

#ifndef SP_GAME
// TTimo - https://zerowing.idsoftware.com/bugzilla/show_bug.cgi?id=540
// wether we did a reorder on the current search path when joining the server
static qboolean fs_reordered = qfalse;

// never load anything from pk3 files that are not present at the server when pure
static int		fs_numServerPaks = 0;
static int		fs_serverPaks[MAX_SEARCH_PATHS];				// checksums
static char* fs_serverPakNames[MAX_SEARCH_PATHS];			// pk3 names

// only used for autodownload, to make sure the client has at least
// all the pk3 files that are referenced at the server side
static int		fs_numServerReferencedPaks;
static int		fs_serverReferencedPaks[MAX_SEARCH_PATHS];			// checksums
static char* fs_serverReferencedPakNames[MAX_SEARCH_PATHS];		// pk3 names

#if defined(_WIN32)
// temporary files - store them in a circular buffer. We're pretty
// much guaranteed to not need more than 8 temp files at a time.
static int		fs_temporaryFileWriteIdx = 0;
static char		fs_temporaryFileNames[8][MAX_OSPATH];
#endif
#endif

// last valid game folder used
char lastValidBase[MAX_OSPATH];
char lastValidGame[MAX_OSPATH];

#ifndef SP_GAME
#ifdef FS_MISSING
FILE* missingFiles = NULL;
#endif
#endif

/* C99 defines __func__ */
#if __STDC_VERSION__ < 199901L
#  if __GNUC__ >= 2 || _MSC_VER >= 1300
#    define __func__ __FUNCTION__
#  else
#    define __func__ "(unknown)"
#  endif
#endif

/*
==============
FS_Initialized
==============
*/

#ifdef SP_GAME
qboolean FS_Initialized() {
#else
qboolean FS_Initialized(void) {
#endif
	return static_cast<qboolean>(fs_searchpaths != nullptr);
}

#ifdef SP_GAME
static void FS_AssertInitialised() {
#else
static void FS_AssertInitialised(void) {
#endif
	if (!fs_searchpaths) {
		Com_Error(ERR_FATAL, "Filesystem call made without initialization\n");
	}
}

#ifndef SP_GAME
/*
=================
FS_PakIsPure
=================
*/
static qboolean FS_PakIsPure(pack_t* pack)
{
	if (fs_numServerPaks) {
		// NOTE TTimo we are matching checksums without checking the pak names
		//   this means you can have the same pk3 as the server under a different name, you will still get through sv_pure validation
		//   (what happens when two pk3's have the same checkums? is it a likely situation?)
		//   also, if there's a wrong checksumed pk3 and autodownload is enabled, the checksum will be appended to the downloaded pk3 name
		for (int i = 0; i < fs_numServerPaks; i++) {
			// FIXME: also use hashed file names
			if (pack->checksum == fs_serverPaks[i]) {
				return qtrue;		// on the aproved list
			}
		}
		return qfalse;	// not on the pure server pak list
	}
	return qtrue;
}
#endif

/*
================
return a hash value for the filename
================
*/
static long FS_HashFileName(const char* fname, int hashSize) {
	long hash = 0;
	int i = 0;
	while (fname[i] != '\0') {
		char letter = tolower(fname[i]);
		if (letter == '.') break;				// don't include extension
		if (letter == '\\') letter = '/';		// damn path names
		if (letter == PATH_SEP) letter = '/';		// damn path names
		hash += static_cast<long>(letter) * (i + 119);
		i++;
	}
	hash = hash ^ hash >> 10 ^ hash >> 20;
	hash &= hashSize - 1;
	return hash;
}

#ifdef SP_GAME
static fileHandle_t FS_HandleForFile() {
	int		i = 0;

	for (i = 1; i < MAX_FILE_HANDLES; i++) {
#else
static fileHandle_t FS_HandleForFile(void) {
	for (int i = 1; i < MAX_FILE_HANDLES; i++) {
#endif
		if (fsh[i].handleFiles.file.o == nullptr) {
			return i;
		}
	}

#ifdef SP_GAME
	Com_Printf("FS_HandleForFile: all handles taken:\n");
	for (i = 1; i < MAX_FILE_HANDLES; i++) {
		Com_Printf("%d. %s\n", i, fsh[i].name);
	}
#endif
	Com_Error(ERR_DROP, "FS_HandleForFile: none free");
}

static FILE* FS_FileForHandle(fileHandle_t f) {
	if (f < 1 || f >= MAX_FILE_HANDLES) {
		Com_Error(ERR_DROP, "FS_FileForHandle: out of range");
	}
	if (fsh[f].zipFile == qtrue) {
		Com_Error(ERR_DROP, "FS_FileForHandle: can't get FILE on zip file");
	}
	if (!fsh[f].handleFiles.file.o) {
		Com_Error(ERR_DROP, "FS_FileForHandle: NULL");
	}

	return fsh[f].handleFiles.file.o;
}

void	FS_ForceFlush(fileHandle_t f) {
	FILE* file = FS_FileForHandle(f);
	setvbuf(file, nullptr, _IONBF, 0);
}

/*
================
FS_fplength
================
*/

static long FS_fplength(FILE* h)
{
	const long pos = ftell(h);
	if (pos == EOF)
		return EOF;

	fseek(h, 0, SEEK_END);
	const long end = ftell(h);
	fseek(h, pos, SEEK_SET);

	return end;
}

/*
================
FS_filelength

If this is called on a non-unique FILE (from a pak file),
it will return the size of the pak file, not the expected
size of the file.
================
*/
int FS_filelength(fileHandle_t f) {
	FILE* h = FS_FileForHandle(f);

	if (h == nullptr)
		return EOF;
	return FS_fplength(h);
}

/*
====================
FS_ReplaceSeparators

Fix things up differently for win/unix/mac
====================
*/
static void FS_ReplaceSeparators(char* path) {
	qboolean lastCharWasSep = qfalse;

	for (char* s = path; *s; s++) {
		if (*s == '/' || *s == '\\') {
			if (!lastCharWasSep) {
				*s = PATH_SEP;
				lastCharWasSep = qtrue;
			}
			else {
				memmove(s, s + 1, strlen(s));
			}
		}
		else {
			lastCharWasSep = qfalse;
		}
	}
}

/*
===================
FS_BuildOSPath

Qpath may have either forward or backwards slashes
===================
*/
static char* FS_BuildOSPath(const char* qpath) {
	char	temp[MAX_OSPATH];
	static char ospath[4][MAX_OSPATH];
	static int toggle;

	const int nextToggle = toggle + 1 & 3;	// allows four returns without clash (increased from 2 during fs_copyfiles 2 enhancement)
	toggle = nextToggle;

	// Fix for filenames that are given to FS with a leading "/" (/botfiles/Foo)
	if (qpath[0] == '\\' || qpath[0] == '/')
		qpath++;

	Com_sprintf(temp, sizeof temp, "/base/%s", qpath); // FIXME SP used fs_gamedir here as well (not sure if this func is even used)
	FS_ReplaceSeparators(temp);
	Com_sprintf(ospath[toggle], sizeof ospath[0], "%s%s", fs_basepath->string, temp);

	return ospath[toggle];
}

char* FS_BuildOSPath(const char* base, const char* game, const char* qpath) {
	char	temp[MAX_OSPATH];
	static char ospath[4][MAX_OSPATH];
	static int toggle;

	const int nextToggle = toggle + 1 & 3;	// allows four returns without clash (increased from 2 during fs_copyfiles 2 enhancement)
	toggle = nextToggle;

	if (!game || !game[0]) {
		game = fs_gamedir;
	}

	Com_sprintf(temp, sizeof temp, "/%s/%s", game, qpath);
	FS_ReplaceSeparators(temp);
	Com_sprintf(ospath[toggle], sizeof ospath[0], "%s%s", base, temp);

	return ospath[toggle];
}

/*
=================================================================================
 Missing-file lookups during a map load (23/10/2026)

 FS_FOpenFileRead tries every game folder (homepath / basepath, base / mod) with fopen for a name no pk3 before
 that folder holds. A map load asks for thousands of names that exist nowhere (rend2's _n / _nh / _specGloss
 versions of every texture, the .jpg / .png / .tga tries, sound and model variants) - an fopen per folder each.
 While a load runs (FS_LookupCacheBegin .. FS_LookupCacheEnd, at most FS_LOOKUP_MAX_MS), each folder a file is
 looked for in is listed once, and a name that is not in that listing (in any case) is not opened. A name that is
 in it is opened exactly as before, so a file that is there is never missed; a folder that cannot be listed is
 always opened as before. Any write, removal, rename or new folder through the file system clears the listings.
 fs_lookupCache 0 = off.
=================================================================================
*/
namespace {
	constexpr int FS_LOOKUP_MAX_MS = 120000;	// a load longer than this just stops using the listings

	struct fsFolderListing_t
	{
		bool							complete = false;	// false: could not be listed - open as before
		std::unordered_set<std::string>	names;				// lower case, files and folders
	};

	bool												fs_lookupActive = false;
	int													fs_lookupStartMs = 0;
	std::unordered_map<std::string, fsFolderListing_t>	fs_lookupFolders;	// lower-case OS folder path -> its listing
	int													fs_lookupSkipped = 0;

	std::string FS_LookupLower(const char* s, const size_t len)
	{
		std::string out(s, len);
		for (char& c : out)
		{
			c = (c == '\\') ? '/' : static_cast<char>(tolower(static_cast<unsigned char>(c)));
		}
		return out;
	}

	fsFolderListing_t FS_LookupListFolder(const std::string& folder)
	{
		PROFILE_ZONE("Load: file system folder listing");
		PROFILE_TEXT(folder.c_str());
		fsFolderListing_t listing;
#if defined(_WIN32)
		_finddata_t info;
		const std::string pattern = folder + "\\*";
		errno = 0;
		const intptr_t handle = _findfirst(pattern.c_str(), &info);
		if (handle == -1)
		{
			listing.complete = (errno == ENOENT);	// the folder is not there: nothing can be opened in it
			return listing;
		}
		do
		{
			listing.names.insert(FS_LookupLower(info.name, strlen(info.name)));
			errno = 0;
		} while (_findnext(handle, &info) == 0);
		listing.complete = (errno == ENOENT);	// ENOENT = the end of the folder; anything else = not sure, open as before
		_findclose(handle);
#else
		errno = 0;
		DIR* dir = opendir(folder.c_str());
		if (!dir)
		{
			listing.complete = (errno == ENOENT || errno == ENOTDIR);
			return listing;
		}
		for (;;)
		{
			errno = 0;
			const dirent* entry = readdir(dir);
			if (!entry)
			{
				listing.complete = (errno == 0);
				break;
			}
			listing.names.insert(FS_LookupLower(entry->d_name, strlen(entry->d_name)));
		}
		closedir(dir);
#endif
		return listing;
	}

	// FS_FOpenFileRead, before opening 'ospath' in a game folder: false = it is certainly not there
	bool FS_LookupMayExist(const char* ospath)
	{
		if (!fs_lookupActive)
		{
			return true;
		}
		if (Sys_Milliseconds() - fs_lookupStartMs > FS_LOOKUP_MAX_MS)
		{
			FS_LookupCacheEnd();
			return true;
		}
		const char* slash = strrchr(ospath, '/');
		const char* backslash = strrchr(ospath, '\\');
		if (!slash || (backslash && backslash > slash))
		{
			slash = backslash;
		}
		if (!slash || !slash[1])
		{
			return true;
		}
		const std::string folder(ospath, static_cast<size_t>(slash - ospath));
		const std::string key = FS_LookupLower(folder.c_str(), folder.size());
		auto it = fs_lookupFolders.find(key);
		if (it == fs_lookupFolders.end())
		{
			it = fs_lookupFolders.emplace(key, FS_LookupListFolder(folder)).first;
		}
		if (!it->second.complete || it->second.names.count(FS_LookupLower(slash + 1, strlen(slash + 1))))
		{
			return true;
		}
		fs_lookupSkipped++;
		return false;
	}
} // namespace

// the start of a map load (SV_SpawnServer; MP clients also CL_InitCGame): fresh listings
void FS_LookupCacheBegin()
{
	static cvar_t* fs_lookupCache = nullptr;
	if (!fs_lookupCache)
	{
		fs_lookupCache = Cvar_Get("fs_lookupCache", "1", CVAR_ARCHIVE);
	}
	fs_lookupFolders.clear();
	fs_lookupSkipped = 0;
	fs_lookupActive = fs_lookupCache->integer != 0;
	fs_lookupStartMs = Sys_Milliseconds();
}

// the end of a map load (CL_InitCGame, before RE_EndRegistration), or the file system restarting
void FS_LookupCacheEnd()
{
	if (fs_lookupActive)
	{
		Com_DPrintf("File system: %d folders listed, %d opens of missing files skipped this load\n",
			static_cast<int>(fs_lookupFolders.size()), fs_lookupSkipped);
	}
	fs_lookupActive = false;
	fs_lookupFolders.clear();
}

// something was written, removed, renamed or created: list the folders again when next needed
void FS_LookupCacheFlush()
{
	fs_lookupFolders.clear();
}

/*
============
FS_CreatePath

Creates any directories needed to store the given filename
============
*/
static qboolean FS_CreatePath(char* OSPath) {
	FS_LookupCacheFlush();	// the folder listings may be out of date now
	char	path[MAX_OSPATH];

	// make absolutely sure that it can't back up the path
	// FIXME: is c: allowed???
	if (strstr(OSPath, "..") || strstr(OSPath, "::")) {
		Com_Printf("WARNING: refusing to create relative path \"%s\"\n", OSPath);
		return qtrue;
	}

	Q_strncpyz(path, OSPath, sizeof path);
	FS_ReplaceSeparators(path);

	// Skip creation of the root directory as it will always be there
	char* ofs = strchr(path, PATH_SEP);
	if (ofs) {
		ofs++;
	}

	for (; ofs != nullptr && *ofs; ofs++) {
		if (*ofs == PATH_SEP) {
			// create the directory
			*ofs = 0;
			if (!Sys_Mkdir(path)) {
				Com_Error(ERR_FATAL, "FS_CreatePath: failed to create path \"%s\"",
					path);
			}
			*ofs = PATH_SEP;
		}
	}
	return qfalse;
}

/*
=================
FS_CheckFilenameIsMutable

ERR_FATAL if trying to maniuplate a file with the platform library, or pk3 extension
=================
*/
static void FS_CheckFilenameIsMutable(const char* filename, const char* function)
{
	// Check if the filename ends with the library, or pk3 extension
	if (COM_CompareExtension(filename, DLL_EXT)
		|| COM_CompareExtension(filename, ".pk3"))
	{
		Com_Error(ERR_FATAL, "%s: Not allowed to manipulate '%s' due "
			"to %s extension", function, filename, COM_GetExtension(filename));
	}
}

#ifdef SP_GAME
/*
=================
FS_CopyFile

Copy a fully specified file from one place to another
=================
*/
// added extra param so behind-the-scenes copying in savegames doesn't clutter up the screen -slc
void FS_CopyFile(char* fromOSPath, char* toOSPath, qboolean qbSilent = qfalse);
void FS_CopyFile(char* fromOSPath, char* toOSPath, qboolean qbSilent) {
#else
/*
=================
FS_CopyFile

Copy a fully specified file from one place to another
=================
*/
static void FS_CopyFile(char* fromOSPath, char* toOSPath) {
#endif
	FS_LookupCacheFlush();	// the folder listings may be out of date now
	FS_CheckFilenameIsMutable(fromOSPath, __func__);

#ifdef SP_GAME
	if (!qbSilent)
		Com_Printf("copy %s to %s\n", fromOSPath, toOSPath);
#else
	Com_Printf("copy %s to %s\n", fromOSPath, toOSPath);

	if (strstr(fromOSPath, "journal.dat") || strstr(fromOSPath, "journaldata.dat")) {
		Com_Printf("Ignoring journal files\n");
		return;
	}
#endif

	FILE* f = fopen(fromOSPath, "rb");
	if (!f) {
		return;
	}
	fseek(f, 0, SEEK_END);
	const int len = ftell(f);
	fseek(f, 0, SEEK_SET);

	if (len == EOF)
	{
		fclose(f);
#ifdef SP_GAME
		if (qbSilent)
			return;
#endif
		Com_Error(ERR_FATAL, "Bad file length in FS_CopyFile()");
	}

	// we are using direct malloc instead of Z_Malloc here, so it
	// probably won't work on a mac... Its only for developers anyway...
	byte* buf = static_cast<unsigned char*>(malloc(len));
	if (buf == nullptr)
	{
		fclose(f);
#ifdef SP_GAME
		if (qbSilent)
			return;
#endif
		Com_Error(ERR_FATAL, "FS_CopyFile: out of memory (%d bytes)\n", len);
	}
#ifdef SP_GAME
	if (fread(buf, 1, len, f) != static_cast<size_t>(len))
	{
		fclose(f);
		free(buf);
		if (qbSilent)
			return;
#else
	if (fread(buf, 1, len, f) != static_cast<unsigned>(len))
	{
		fclose(f);
		free(buf);
#endif
		Com_Error(ERR_FATAL, "Short read in FS_Copyfiles()\n");
	}
	fclose(f);

	if (FS_CreatePath(toOSPath)) {
		free(buf);
		return;
	}

	f = fopen(toOSPath, "wb");
	if (!f) {
		free(buf);
		return;
	}
#ifdef SP_GAME
	if (fwrite(buf, 1, len, f) != static_cast<size_t>(len))
	{
		fclose(f);
		free(buf);
		if (qbSilent)
			return;
#else
	if (fwrite(buf, 1, len, f) != static_cast<unsigned>(len))
	{
		fclose(f);
		free(buf);
#endif
		Com_Error(ERR_FATAL, "Short write in FS_Copyfiles()\n");
	}
	fclose(f);
	free(buf);
}

/*
===========
FS_Remove

===========
*/
void FS_Remove(const char* osPath) {
	FS_LookupCacheFlush();	// the folder listings may be out of date now
	FS_CheckFilenameIsMutable(osPath, __func__);

	remove(osPath);
}

/*
===========
FS_HomeRemove

===========
*/
void FS_HomeRemove(const char* homePath) {
	FS_LookupCacheFlush();	// the folder listings may be out of date now
	FS_CheckFilenameIsMutable(homePath, __func__);

	remove(FS_BuildOSPath(fs_homepath->string,
		fs_gamedir, homePath));
}

#ifdef SP_GAME
// The following functions with "UserGen" in them were added for savegame handling,
//	since outside functions aren't supposed to know about full paths/dirs

// "filename" is local to the current gamedir (eg "saves/blah.sav")
//
void FS_DeleteUserGenFile(const char* filename) {
	FS_HomeRemove(filename);
}

// filenames are local (eg "saves/blah.sav")
//
// return: qtrue = OK
//
qboolean FS_MoveUserGenFile(const char* filename_src, const char* filename_dst) {
	FS_LookupCacheFlush();	// the folder listings may be out of date now
	FS_AssertInitialised();

	// don't let sound stutter
	S_ClearSoundBuffer();

	char* from_ospath = FS_BuildOSPath(fs_homepath->string, fs_gamedir, filename_src);
	char* to_ospath = FS_BuildOSPath(fs_homepath->string, fs_gamedir, filename_dst);

	if (fs_debug->integer) {
		Com_Printf("FS_MoveUserGenFile: %s --> %s\n", from_ospath, to_ospath);
	}

	FS_CheckFilenameIsMutable(to_ospath, __func__);

	remove(to_ospath);
	return static_cast<qboolean>(!rename(from_ospath, to_ospath));
}
#endif

/*
===========
FS_Rmdir

Removes a directory, optionally deleting all files under it
===========
*/
void FS_Rmdir(const char* osPath, qboolean recursive) {
	FS_CheckFilenameIsMutable(osPath, __func__);

	if (recursive) {
		int numfiles = 0;
		int i = 0;
		char** filesToRemove = Sys_ListFiles(osPath, "", nullptr, &numfiles, qfalse);
		for (i = 0; i < numfiles; i++) {
			char fileOsPath[MAX_OSPATH];
			Com_sprintf(fileOsPath, sizeof fileOsPath, "%s/%s", osPath, filesToRemove[i]);
			FS_Remove(fileOsPath);
		}
		FS_FreeFileList(filesToRemove);

		char** directoriesToRemove = Sys_ListFiles(osPath, "/", nullptr, &numfiles, qfalse);
		for (i = 0; i < numfiles; i++) {
			if (!Q_stricmp(directoriesToRemove[i], ".") || !Q_stricmp(directoriesToRemove[i], "..")) {
				continue;
			}
			char directoryOsPath[MAX_OSPATH];
			Com_sprintf(directoryOsPath, sizeof directoryOsPath, "%s/%s", osPath, directoriesToRemove[i]);
			FS_Rmdir(directoryOsPath, qtrue);
		}
		FS_FreeFileList(directoriesToRemove);
	}

	if (rmdir(osPath) != 0) { // (C6031)
		Com_DPrintf("FS_Rmdir: %s is still there\n", osPath);
	}
}

/*
===========
FS_HomeRmdir

Removes a directory, optionally deleting all files under it
===========
*/
void FS_HomeRmdir(const char* homePath, qboolean recursive) {
	FS_CheckFilenameIsMutable(homePath, __func__);

	FS_Rmdir(FS_BuildOSPath(fs_homepath->string,
		fs_gamedir, homePath), recursive);
}

/*
================
FS_FileInPathExists

Tests if path and file exists
================
*/
static qboolean FS_FileInPathExists(const char* testpath)
{
	FILE* filep = fopen(testpath, "rb");

	if (filep)
	{
		fclose(filep);
		return qtrue;
	}

	return qfalse;
}

/*
================
FS_FileExists

Tests if the file exists in the current gamedir, this DOES NOT
search the paths.  This is to determine if opening a file to write
(which always goes into the current gamedir) will cause any overwrites.
NOTE TTimo: this goes with FS_FOpenFileWrite for opening the file afterwards
================
*/
qboolean FS_FileExists(const char* file)
{
	return FS_FileInPathExists(FS_BuildOSPath(fs_homepath->string, fs_gamedir, file));
}

/*
================
FS_SV_FileExists

Tests if the file exists
================
*/
static qboolean FS_SV_FileExists(const char* file)
{
	char* testpath = FS_BuildOSPath(fs_homepath->string, file, "");
	testpath[strlen(testpath) - 1] = '\0';

	return FS_FileInPathExists(testpath);
}

/*
===========
FS_SV_FOpenFileWrite

===========
*/
fileHandle_t FS_SV_FOpenFileWrite(const char* filename) {
	FS_LookupCacheFlush();	// the folder listings may be out of date now
	FS_AssertInitialised();

	char* ospath = FS_BuildOSPath(fs_homepath->string, filename, "");
	ospath[strlen(ospath) - 1] = '\0';

	fileHandle_t f = FS_HandleForFile();
	fsh[f].zipFile = qfalse;

	if (fs_debug->integer) {
		Com_Printf("FS_SV_FOpenFileWrite: %s\n", ospath);
	}

	FS_CheckFilenameIsMutable(ospath, __func__);

	if (FS_CreatePath(ospath)) {
		return 0;
	}

	Com_DPrintf("writing to: %s\n", ospath);
	fsh[f].handleFiles.file.o = fopen(ospath, "wb");

	Q_strncpyz(fsh[f].name, filename, sizeof fsh[f].name);

	fsh[f].handleSync = qfalse;
	if (!fsh[f].handleFiles.file.o) {
		f = 0;
	}
	return f;
}

/*
===========
FS_SV_FOpenFileRead
search for a file somewhere below the home path, base path or cd path
we search in that order, matching FS_SV_FOpenFileRead order
===========
*/
int FS_SV_FOpenFileRead(const char* filename, fileHandle_t* fp) {
	FS_AssertInitialised();

	fileHandle_t f = FS_HandleForFile();
	fsh[f].zipFile = qfalse;

	Q_strncpyz(fsh[f].name, filename, sizeof fsh[f].name);

	// don't let sound stutter
	S_ClearSoundBuffer();

	// search homepath
	char* ospath = FS_BuildOSPath(fs_homepath->string, filename, "");
	// remove trailing slash
	ospath[strlen(ospath) - 1] = '\0';

	if (fs_debug->integer) {
		Com_Printf("FS_SV_FOpenFileRead (fs_homepath): %s\n", ospath);
	}

	fsh[f].handleFiles.file.o = fopen(ospath, "rb");
	fsh[f].handleSync = qfalse;
	if (!fsh[f].handleFiles.file.o)
	{
		// NOTE TTimo on non *nix systems, fs_homepath == fs_basepath, might want to avoid
		if (Q_stricmp(fs_homepath->string, fs_basepath->string))
		{
			// search basepath
			ospath = FS_BuildOSPath(fs_basepath->string, filename, "");
			ospath[strlen(ospath) - 1] = '\0';

			if (fs_debug->integer)
			{
				Com_Printf("FS_SV_FOpenFileRead (fs_basepath): %s\n", ospath);
			}

			fsh[f].handleFiles.file.o = fopen(ospath, "rb");
			fsh[f].handleSync = qfalse;
		}

		if (!fsh[f].handleFiles.file.o)
		{
			f = 0;
		}
	}

	if (!fsh[f].handleFiles.file.o)
	{
		// search cd path
		ospath = FS_BuildOSPath(fs_cdpath->string, filename, "");
		ospath[strlen(ospath) - 1] = '\0';

		if (fs_debug->integer)
		{
			Com_Printf("FS_SV_FOpenFileRead (fs_cdpath) : %s\n", ospath);
		}

		fsh[f].handleFiles.file.o = fopen(ospath, "rb");
		fsh[f].handleSync = qfalse;

		if (!fsh[f].handleFiles.file.o)
		{
			f = 0;
		}
	}

	*fp = f;
	if (f) {
		return FS_filelength(f);
	}
	return 0;
}

/*
===========
FS_SV_Rename

===========
*/
void FS_SV_Rename(const char* from, const char* to, qboolean safe) {
	FS_LookupCacheFlush();	// the folder listings may be out of date now
	FS_AssertInitialised();

	// don't let sound stutter
	S_ClearSoundBuffer();

	char* from_ospath = FS_BuildOSPath(fs_homepath->string, from, "");
	char* to_ospath = FS_BuildOSPath(fs_homepath->string, to, "");
	from_ospath[strlen(from_ospath) - 1] = '\0';
	to_ospath[strlen(to_ospath) - 1] = '\0';

	if (fs_debug->integer) {
		Com_Printf("FS_SV_Rename: %s --> %s\n", from_ospath, to_ospath);
	}

	if (safe) {
		FS_CheckFilenameIsMutable(to_ospath, __func__);
	}

	if (rename(from_ospath, to_ospath)) {
		// Failed, try copying it and deleting the original
		FS_CopyFile(from_ospath, to_ospath);
		FS_Remove(from_ospath);
	}
}

/*
===========
FS_Rename

===========
*/
void FS_Rename(const char* from, const char* to) {
	FS_LookupCacheFlush();	// the folder listings may be out of date now
	FS_AssertInitialised();

	// don't let sound stutter
	S_ClearSoundBuffer();

	char* from_ospath = FS_BuildOSPath(fs_homepath->string, fs_gamedir, from);
	char* to_ospath = FS_BuildOSPath(fs_homepath->string, fs_gamedir, to);

	if (fs_debug->integer) {
		Com_Printf("FS_Rename: %s --> %s\n", from_ospath, to_ospath);
	}

	FS_CheckFilenameIsMutable(to_ospath, __func__);

	if (rename(from_ospath, to_ospath)) {
		// Failed, try copying it and deleting the original
		FS_CopyFile(from_ospath, to_ospath);
		FS_Remove(from_ospath);
	}
}

/*
===========
FS_FCloseFile

Close a file.

There are three cases handled:

  * normal file: closed with fclose.

  * file in pak3 archive: subfile is closed with unzCloseCurrentFile, but the
	minizip handle to the pak3 remains open.

  * file in pak3 archive, opened with "unique" flag: This file did not use
	the system minizip handle to the pak3 file, but its own dedicated one.
	The dedicated handle is closed with unzClose.

===========
*/
void FS_FCloseFile(fileHandle_t f) {
	FS_AssertInitialised();

	if (fsh[f].zipFile == qtrue) {
		unzCloseCurrentFile(fsh[f].handleFiles.file.z);
		if (fsh[f].handleFiles.unique) {
			unzClose(fsh[f].handleFiles.file.z);
		}
		Com_Memset(&fsh[f], 0, sizeof fsh[f]);
		return;
	}

	// we didn't find it as a pak, so close it as a unique file
	if (fsh[f].handleFiles.file.o) {
		fclose(fsh[f].handleFiles.file.o);
	}
	Com_Memset(&fsh[f], 0, sizeof fsh[f]);
}

/*
===========
FS_FOpenFileWrite

===========
*/
fileHandle_t FS_FOpenFileWrite(const char* filename, qboolean safe) {
	FS_LookupCacheFlush();	// the folder listings may be out of date now
	FS_AssertInitialised();

	fileHandle_t f = FS_HandleForFile();
	fsh[f].zipFile = qfalse;

	char* ospath = FS_BuildOSPath(fs_homepath->string, fs_gamedir, filename);

	if (fs_debug->integer) {
		Com_Printf("FS_FOpenFileWrite: %s\n", ospath);
	}

	if (safe) {
		FS_CheckFilenameIsMutable(ospath, __func__);
	}

	if (FS_CreatePath(ospath)) {
		return 0;
	}

	// enabling the following line causes a recursive function call loop
	// when running with +set logfile 1 +set developer 1
	//Com_DPrintf( "writing to: %s\n", ospath );
	fsh[f].handleFiles.file.o = fopen(ospath, "wb");

	Q_strncpyz(fsh[f].name, filename, sizeof fsh[f].name);

	fsh[f].handleSync = qfalse;
	if (!fsh[f].handleFiles.file.o) {
		f = 0;
	}
	return f;
}

/*
===========
FS_FOpenFileAppend

===========
*/
fileHandle_t FS_FOpenFileAppend(const char* filename) {
	FS_LookupCacheFlush();	// the folder listings may be out of date now
	FS_AssertInitialised();

	fileHandle_t f = FS_HandleForFile();
	fsh[f].zipFile = qfalse;

	Q_strncpyz(fsh[f].name, filename, sizeof fsh[f].name);

	// don't let sound stutter
	S_ClearSoundBuffer();

	char* ospath = FS_BuildOSPath(fs_homepath->string, fs_gamedir, filename);

	if (fs_debug->integer) {
		Com_Printf("FS_FOpenFileAppend: %s\n", ospath);
	}

	FS_CheckFilenameIsMutable(ospath, __func__);

	if (FS_CreatePath(ospath)) {
		return 0;
	}

	fsh[f].handleFiles.file.o = fopen(ospath, "ab");
	fsh[f].handleSync = qfalse;
	if (!fsh[f].handleFiles.file.o) {
		f = 0;
	}
	return f;
}

/*
===========
FS_FilenameCompare

Ignore case and separator char distinctions
===========
*/
qboolean FS_FilenameCompare(const char* s1, const char* s2) {
	int		c1 = 0;

	do {
		c1 = *s1++;
		int c2 = *s2++;

		if (c1 >= 'a' && c1 <= 'z') {
			c1 -= 'a' - 'A';
		}
		if (c2 >= 'a' && c2 <= 'z') {
			c2 -= 'a' - 'A';
		}

		if (c1 == '\\' || c1 == ':') {
			c1 = '/';
		}
		if (c2 == '\\' || c2 == ':') {
			c2 = '/';
		}

		if (c1 != c2) {
			return qtrue;		// strings not equal
		}
	} while (c1);

	return qfalse;		// strings are equal
}

/*
===========
FS_IsExt

Return qtrue if ext matches file extension filename
===========
*/

static qboolean FS_IsExt(const char* filename, const char* ext, int namelen)
{
	const int extlen = strlen(ext);

	if (extlen > namelen)
		return qfalse;

	filename += namelen - extlen;

	return static_cast<qboolean>(!Q_stricmp(filename, ext));
}

/*
===========
FS_IsDemoExt

Return qtrue if filename has a demo extension
===========
*/

#define DEMO_EXTENSION "dm_"
static qboolean FS_IsDemoExt(const char* filename, int namelen)
{
	const char* ext_test = strrchr(filename, '.');
	if (ext_test && !Q_stricmpn(ext_test + 1, DEMO_EXTENSION, ARRAY_LEN(DEMO_EXTENSION) - 1))
	{
		const int protocol = atoi(ext_test + ARRAY_LEN(DEMO_EXTENSION));

		if (protocol == PROTOCOL_VERSION)
			return qtrue;
	}

	return qfalse;
}

#ifdef _WIN32

static bool Sys_GetFileTime(LPCSTR psFileName, FILETIME& ft)
{
	bool bSuccess = false;

	const HANDLE hFile = CreateFile(psFileName, // LPCTSTR lpFileName,          // pointer to name of the file
		GENERIC_READ, // DWORD dwDesiredAccess,       // access (read-write) mode
		FILE_SHARE_READ, // DWORD dwShareMode,           // share mode
		nullptr, // LPSECURITY_ATTRIBUTES lpSecurityAttributes,	// pointer to security attributes
		OPEN_EXISTING, // DWORD dwCreationDisposition,  // how to create
		FILE_FLAG_NO_BUFFERING, // DWORD dwFlagsAndAttributes,   // file attributes
		nullptr // HANDLE hTemplateFile          // handle to file with attributes to
	);

	if (hFile != INVALID_HANDLE_VALUE)
	{
		if (GetFileTime(hFile,	// handle to file
			nullptr,	// LPFILETIME lpCreationTime
			nullptr,	// LPFILETIME lpLastAccessTime
			&ft		// LPFILETIME lpLastWriteTime
		)
			)
		{
			bSuccess = true;
		}

		CloseHandle(hFile);
	}

	return bSuccess;
}

static bool Sys_FileOutOfDate(LPCSTR psFinalFileName /* dest */, LPCSTR psDataFileName /* src */)
{
	FILETIME ftFinalFile, ftDataFile;

	if (Sys_GetFileTime(psFinalFileName, ftFinalFile) && Sys_GetFileTime(psDataFileName, ftDataFile))
	{
		// timer res only accurate to within 2 seconds on FAT, so can't do exact compare...
		//
		//LONG l = CompareFileTime( &ftFinalFile, &ftDataFile );
#ifdef SP_GAME
		if (abs(static_cast<double>(ftFinalFile.dwLowDateTime - ftDataFile.dwLowDateTime)) <= 20000000 &&
			ftFinalFile.dwHighDateTime == ftDataFile.dwHighDateTime
			)
		{
#else
		if (fabs(ftFinalFile.dwLowDateTime - ftDataFile.dwLowDateTime) <= 20000000 &&
			ftFinalFile.dwHighDateTime == ftDataFile.dwHighDateTime
			)
		{
#endif
			return false;	// file not out of date, ie use it.
		}
		return true;	// flag return code to copy over a replacement version of this file
	}

	// extra error check, report as suspicious if you find a file locally but not out on the net.,.
	//
	if (com_developer->integer)
	{
		if (!Sys_GetFileTime(psDataFileName, ftDataFile))
		{
			Com_Printf("Sys_FileOutOfDate: reading %s but it's not on the net!\n", psFinalFileName);
		}
	}

	return false;
}

#endif // _WIN32

static bool FS_FileCacheable(const char* const filename)
{
	extern	cvar_t* com_buildScript;
	if (com_buildScript && com_buildScript->integer)
	{
		return true;
	}
	return strchr(filename, '/') != nullptr;
}

#ifdef SP_GAME
/*
===========
Jedi Academy and Jedi Outcast sounds (2026-12-11)

MD has the original data of both games in base: Jedi Academy's assets*.pk3 and Jedi Outcast's 0-assets*.pk3 (and
MD/r_outcastaddon.pk3). Many sounds have the same path in both games and a different recording
(sound/chars/kyle/misc/death1.mp3 ...), and the plain search order gave every such name to one of the two games -
Kyle spoke Jedi Academy's lines in the Jedi Outcast missions, and so on.
For sound/ and music/ only: when the copy found first is the OTHER game's own and a pk3 further down has the same
name, that later copy is used: the running game's own, or one of a pk3 of neither game. So the pk3s of neither
game (MD's) keep winning in both games, as before. fs_jkaPaks / fs_jkoPaks name the two games' pk3s.
===========
*/

// the running game is Jedi Outcast: com_outcast 1 (set from the map name when a map starts, SV_Map_; saves keep it)
qboolean FS_OutcastData()
{
	return com_outcast && com_outcast->integer == 1 ? qtrue : qfalse;
}
#else
/*
===========
Jedi Academy and Jedi Outcast sounds (2026-12-11, as SP)

MD has the original data of both games in base: Jedi Academy's assets*.pk3 and Jedi Outcast's 0-assets*.pk3 (and
MD/r_outcastaddon.pk3). Many sounds have the same path in both games and a different recording
(sound/chars/kyle/misc/death1.mp3 ...), and the plain search order gave every such name to one of the two games.
For sound/ and music/ only: when the copy found first is the OTHER game's own and a pk3 further down has the same
name, that later copy is used: the running game's own, or one of a pk3 of neither game. So the pk3s of neither
game (MD's) keep winning in both games, as before. fs_jkaPaks / fs_jkoPaks name the two games' pk3s.
===========
*/

// the running game is Jedi Outcast: com_outcast 1. The game module sets it from the map name (G_InitGame), so a
// program with the server in it (a local game, a dedicated server) reads it there; a client of a remote server has
// the server's value from the systeminfo (sv_outcast, set in SV_SpawnServer) - its own com_outcast is its last
// local game's
qboolean FS_OutcastData(void)
{
	const cvar_t* mode = com_sv_running && com_sv_running->integer ? fs_comOutcast : fs_svOutcast;

	return mode && mode->integer == 1 ? qtrue : qfalse;
}
#endif

// does the list (names split by spaces, commas or semicolons; ".pk3" may be left out) name this pk3?
static qboolean FS_PakNamedIn(const char* list, const char* pakBasename)
{
	const size_t nameLen = strlen(pakBasename);
	const char* p = list;

	while (*p)
	{
		while (*p == ' ' || *p == ',' || *p == ';')
		{
			p++;
		}
		const char* word = p;
		while (*p && *p != ' ' && *p != ',' && *p != ';')
		{
			p++;
		}
		size_t wordLen = p - word;
		if (wordLen > 4 && !Q_stricmpn(p - 4, ".pk3", 4))
		{
			wordLen -= 4;
		}
		if (wordLen && wordLen == nameLen && !Q_stricmpn(word, pakBasename, static_cast<int>(nameLen)))
		{
			return qtrue;
		}
	}
	return qfalse;
}

#ifdef SP_GAME
static void FS_SetGameData()
{
#else
static void FS_SetGameData(void)
{
#endif
	for (const searchpath_t* search = fs_searchpaths; search; search = search->next)
	{
		if (search->pack)
		{
			pack_t* pak = search->pack;
			pak->gameData = FS_PakNamedIn(fs_jkoPaks->string, pak->pakBasename) ? FS_DATA_JKO
				: FS_PakNamedIn(fs_jkaPaks->string, pak->pakBasename) ? FS_DATA_JKA : 0;
		}
	}
	fs_jkaPaks->modified = qfalse;
	fs_jkoPaks->modified = qfalse;
	fs_gameDataSet = qtrue;
}

static qboolean FS_PakHasFile(const pack_t* pak, const char* filename)
{
	const long hash = FS_HashFileName(filename, pak->hashSize);

	for (const fileInPack_t* pakFile = pak->hashTable[hash]; pakFile; pakFile = pakFile->next)
	{
		if (!FS_FilenameCompare(pakFile->name, filename))
		{
			return qtrue;
		}
	}
	return qfalse;
}

static qboolean FS_IsSoundPath(const char* filename)
{
	return (!Q_stricmpn(filename, "sound", 5) || !Q_stricmpn(filename, "music", 5))
		&& (filename[5] == '/' || filename[5] == '\\') ? qtrue : qfalse;
}

// qtrue: don't take this copy of a sound from the pk3 in 'hit' - it is the other game's own, and a pk3 further down
// (of the running game or of neither game) has the same name
static qboolean FS_OtherGameSound(const searchpath_t* hit, const char* filename)
{
	if (!hit->pack || !FS_IsSoundPath(filename))
	{
		return qfalse;
	}
	if (!fs_gameDataSet || fs_jkaPaks->modified || fs_jkoPaks->modified)
	{
		FS_SetGameData();
	}
	const int hitData = hit->pack->gameData;
	if (!hitData || hitData == (FS_OutcastData() ? FS_DATA_JKO : FS_DATA_JKA))
	{
		return qfalse;
	}
	for (const searchpath_t* later = hit->next; later; later = later->next)
	{
#ifdef SP_GAME
		if (later->pack && later->pack->gameData != hitData && FS_PakHasFile(later->pack, filename))
		{
#else
		if (later->pack && later->pack->gameData != hitData && FS_PakIsPure(later->pack)
			&& FS_PakHasFile(later->pack, filename))
		{
#endif
			return qtrue;
		}
	}
	return qfalse;
}

/*
===========
FS_FOpenFileRead

Finds the file in the search path.
Returns filesize and an open FILE pointer.
Used for streaming data out of either a
separate file or a ZIP file.
===========
*/
extern qboolean		com_fullyInitialized;

long FS_FOpenFileRead(const char* filename, fileHandle_t* file, qboolean uniqueFILE) {
#ifndef SP_GAME
	//unz_s			*zfi;
	//void			*temp;
	int				l = 0;
#endif
	long hash = 0;

	FS_AssertInitialised();

	if (file == nullptr) {
		Com_Error(ERR_FATAL, "FS_FOpenFileRead: NULL 'file' parameter passed\n");
	}

	if (!filename) {
		Com_Error(ERR_FATAL, "FS_FOpenFileRead: NULL 'filename' parameter passed\n");
	}

	// qpaths are not supposed to have a leading slash
	if (filename[0] == '/' || filename[0] == '\\') {
		filename++;
	}

	// make absolutely sure that it can't back up the path.
	// The searchpaths do guarantee that something will always
	// be prepended, so we don't need to worry about "c:" or "//limbo"
	if (strstr(filename, "..") || strstr(filename, "::")) {
		*file = 0;
		return -1;
	}

	// make sure the q3key file is only readable by the quake3.exe at initialization
	// any other time the key should only be accessed in memory using the provided functions
	if (com_fullyInitialized && strstr(filename, "q3key")) {
		*file = 0;
		return -1;
	}

#ifdef SP_GAME
	const bool isUserConfig = !Q_stricmp(filename, "autoexec_sp.cfg") || !Q_stricmp(filename, Q3CONFIG_NAME);
#else
	const bool isUserConfig = !Q_stricmp(filename, "autoexec_mp.cfg") || !Q_stricmp(filename, Q3CONFIG_CFG);
#endif

	//
	// search through the path, one element at a time
	//

	*file = FS_HandleForFile();
	fsh[*file].handleFiles.unique = uniqueFILE;

	// this new bool is in for an optimisation, if you (eg) opened a BSP file under fs_copyfiles==2,
	//	then it triggered a copy operation to update your local HD version, then this will re-open the
	//	file handle on your local version, not the net build. This uses a bit more CPU to re-do the loop
	//	logic, but should read faster than accessing the net version a second time.
	//
	qboolean b_faster_to_re_open_using_new_local_file;

	do
	{
		b_faster_to_re_open_using_new_local_file = qfalse;

		for (const searchpath_t* search = fs_searchpaths; search; search = search->next) {
			//
			if (search->pack) {
				hash = FS_HashFileName(filename, search->pack->hashSize);
			}
			// is the element a pak file?
			if (search->pack && search->pack->hashTable[hash]) {
#ifndef SP_GAME
				// disregard if it doesn't match one of the allowed pure pak files
				if (!FS_PakIsPure(search->pack)) {
					continue;
				}
#endif
				// autoexec_sp.cfg and SerenityJediEngine2027-SP-default.cfg can only be loaded outside of pk3 files.
				if (isUserConfig) {
					continue;
				}

				// look through all the pak file elements
				pack_t* pak = search->pack;
				fileInPack_t* pakFile = pak->hashTable[hash];
				do {
					// case and separator insensitive comparisons
					if (!FS_FilenameCompare(pakFile->name, filename)) {
						// the other game's copy of a sound: a pk3 further down has the running game's (or MD's)
						if (FS_OtherGameSound(search, filename)) {
							break;
						}
#ifndef SP_GAME
						// found it!

						// mark the pak as having been referenced and mark specifics on cgame and ui
						// shaders, txt, arena files  by themselves do not count as a reference as
						// these are loaded from all pk3s
						// from every pk3 file..

						// The x86.dll suffixes are needed in order for sv_pure to continue to
						// work on non-x86/windows systems...

						l = strlen(filename);
						if (!(pak->referenced & FS_GENERAL_REF)) {
							if (!FS_IsExt(filename, ".shader", l) &&
								!FS_IsExt(filename, ".txt", l) &&
								!FS_IsExt(filename, ".str", l) &&
								!FS_IsExt(filename, ".cfg", l) &&
								!FS_IsExt(filename, ".config", l) &&
								!FS_IsExt(filename, ".bot", l) &&
								!FS_IsExt(filename, ".arena", l) &&
								!FS_IsExt(filename, ".menu", l) &&
								!FS_IsExt(filename, ".fcf", l) &&
								Q_stricmp(filename, "SerenityJediEngine2027-mpgamex86.dll") != 0 &&
								!strstr(filename, "levelshots"))
							{
								pak->referenced |= FS_GENERAL_REF;
							}
						}

						if (!(pak->referenced & FS_CGAME_REF))
						{
							if (Q_stricmp(filename, "cgame.qvm") == 0 ||
								Q_stricmp(filename, "cgamex86.dll") == 0)
							{
								pak->referenced |= FS_CGAME_REF;
							}
						}

						if (!(pak->referenced & FS_UI_REF))
						{
							if (Q_stricmp(filename, "ui.qvm") == 0 ||
								Q_stricmp(filename, "uix86.dll") == 0)
							{
								pak->referenced |= FS_UI_REF;
							}
						}
#endif
						// found it!

						if (uniqueFILE) {
							// open a new file on the pakfile
							fsh[*file].handleFiles.file.z = unzOpen(pak->pakFilename);
							if (fsh[*file].handleFiles.file.z == nullptr) {
								Com_Error(ERR_FATAL, "Couldn't open %s", pak->pakFilename);
							}
						}
						else {
							fsh[*file].handleFiles.file.z = pak->handle;
						}
						Q_strncpyz(fsh[*file].name, filename, sizeof fsh[*file].name);
						fsh[*file].zipFile = qtrue;

						// set the file position in the zip file (also sets the current file info)
						unzSetOffset(fsh[*file].handleFiles.file.z, pakFile->pos);

						// open the file in the zip
						unzOpenCurrentFile(fsh[*file].handleFiles.file.z);

#if 0
						zfi = (unz_s*)fsh[*file].handleFiles.file.z;
						// in case the file was new
						temp = zfi->filestream;
						// set the file position in the zip file (also sets the current file info)
						unzSetOffset(pak->handle, pakFile->pos);
						// copy the file info into the unzip structure
						Com_Memcpy(zfi, pak->handle, sizeof(unz_s));
						// we copy this back into the structure
						zfi->filestream = temp;
						// open the file in the zip
						unzOpenCurrentFile(fsh[*file].handleFiles.file.z);
#endif
						fsh[*file].zipFilePos = pakFile->pos;
						fsh[*file].zipFileLen = pakFile->len;

						if (fs_debug->integer) {
							Com_Printf("FS_FOpenFileRead: %s (found in '%s')\n",
								filename, pak->pakFilename);
						}
#ifndef SP_GAME
#ifndef DEDICATED
#ifndef FINAL_BUILD
						// Check for unprecached files when in game but not in the menus
						if ((cls.state == CA_ACTIVE) && !(Key_GetCatcher() & KEYCATCH_UI))
						{
							Com_Printf(S_COLOR_YELLOW "WARNING: File %s not precached\n", filename);
						}
#endif
#endif // DEDICATED
#endif
						return pakFile->len;
					}
					pakFile = pakFile->next;
				} while (pakFile != nullptr);
			}
			else if (search->dir) {
#ifndef SP_GAME
				// check a file in the directory tree

				// if we are running restricted, the only files we
				// will allow to come from the directory are .cfg files
				l = strlen(filename);
				// FIXME TTimo I'm not sure about the fs_numServerPaks test
				// if you are using FS_ReadFile to find out if a file exists,
				//   this test can make the search fail although the file is in the directory
				// I had the problem on https://zerowing.idsoftware.com/bugzilla/show_bug.cgi?id=8
				// turned out I used FS_FileExists instead
				if (fs_numServerPaks) {
					if (!FS_IsExt(filename, ".cfg", l) &&		// for config files
						!FS_IsExt(filename, ".fcf", l) &&		// force configuration files
						!FS_IsExt(filename, ".menu", l) &&		// menu files
						!FS_IsExt(filename, ".game", l) &&		// menu files
						!FS_IsExt(filename, ".dat", l) &&		// for journal files
						!FS_IsDemoExt(filename, l)) {			// demos
						continue;
					}
				}
#endif
				// check a file in the directory tree

				directory_t* dir = search->dir;

				char* netpath = FS_BuildOSPath(dir->path, dir->gamedir, filename);
				if (!FS_LookupMayExist(netpath)) {
					continue;	// not in this folder's listing (map load): fopen would fail too
				}
				fsh[*file].handleFiles.file.o = fopen(netpath, "rb");
				if (!fsh[*file].handleFiles.file.o) {
					continue;
				}

#ifndef SP_GAME
				if (!FS_IsExt(filename, ".cfg", l) &&		// for config files
					!FS_IsExt(filename, ".fcf", l) &&		// force configuration files
					!FS_IsExt(filename, ".menu", l) &&		// menu files
					!FS_IsExt(filename, ".game", l) &&		// menu files
					!FS_IsExt(filename, ".dat", l) &&		// for journal files
					!FS_IsDemoExt(filename, l)) {			// demos
					fs_fakeChkSum = Q_flrand(0.0f, 1.0f);
				}
#endif

#ifdef _WIN32
				// if running with fs_copyfiles 2, and search path == local, then we need to fail to open
				//	if the time/date stamp != the network version (so it'll loop round again and use the network path,
				//	which comes later in the search order)
				//
				if (fs_copyfiles->integer == 2 && fs_cdpath->string[0] && !Q_stricmp(dir->path, fs_basepath->string)
					&& FS_FileCacheable(filename))
				{
					if (Sys_FileOutOfDate(netpath, FS_BuildOSPath(fs_cdpath->string, dir->gamedir, filename)))
					{
						fclose(fsh[*file].handleFiles.file.o);
						fsh[*file].handleFiles.file.o = nullptr;
						continue;	//carry on to find the cdpath version.
					}
				}
#endif
				Q_strncpyz(fsh[*file].name, filename, sizeof fsh[*file].name);
				fsh[*file].zipFile = qfalse;
				if (fs_debug->integer) {
					Com_Printf("FS_FOpenFileRead: %s (found in '%s%c%s')\n", filename,
						dir->path, PATH_SEP, dir->gamedir);
				}

#ifdef _WIN32
				// if we are getting it from the cdpath, optionally copy it
				//  to the basepath
				if (fs_copyfiles->integer && !Q_stricmp(dir->path, fs_cdpath->string)) {
					char* copypath = FS_BuildOSPath(fs_basepath->string, dir->gamedir, filename);
					switch (fs_copyfiles->integer)
					{
					default:
					case 1:
					{
						FS_CopyFile(netpath, copypath);
					}
					break;

					case 2:
					{
						if (FS_FileCacheable(filename))
						{
							// maybe change this to Com_DPrintf?   On the other hand...
							//
							Com_Printf("fs_copyfiles(2), Copying: %s to %s\n", netpath, copypath);

							FS_CreatePath(copypath);

							bool bOk = true;
							if (!CopyFile(netpath, copypath, FALSE))
							{
								const DWORD dwAttrs = GetFileAttributes(copypath);
								SetFileAttributes(copypath, dwAttrs & ~FILE_ATTRIBUTE_READONLY);
								bOk = !!CopyFile(netpath, copypath, FALSE);
							}

							if (bOk)
							{
								// clear this handle and setup for re-opening of the new local copy...
								//
								b_faster_to_re_open_using_new_local_file = qtrue;
								fclose(fsh[*file].handleFiles.file.o);
								fsh[*file].handleFiles.file.o = nullptr;
							}
						}
					}
					break;
					}
				}
#endif
				if (b_faster_to_re_open_using_new_local_file)
				{
					break;	// and re-read the local copy, not the net version
				}

#ifndef SP_GAME
#ifndef DEDICATED
#ifndef FINAL_BUILD
				// Check for unprecached files when in game but not in the menus
				if ((cls.state == CA_ACTIVE) && !(Key_GetCatcher() & KEYCATCH_UI))
				{
					Com_Printf(S_COLOR_YELLOW "WARNING: File %s not precached\n", filename);
				}
#endif
#endif // dedicated
#endif

				return FS_fplength(fsh[*file].handleFiles.file.o);
			}
		}
	} while (b_faster_to_re_open_using_new_local_file);

	Com_DPrintf("Can't find %s\n", filename);
#ifdef SP_GAME
	*file = 0;
	return -1;
}
#else
#ifdef FS_MISSING
	if (missingFiles) {
		fprintf(missingFiles, "%s\n", filename);
	}
#endif
	* file = 0;
	return -1;
}

// This is a bit of a hack but it is used for other OS'/arch to still be acceptable with pure servers.
// Intentionally looking for x86.dll because this is all that exists in pk3s.
qboolean FS_FindPureDLL(const char* name)
{
	char dllName[MAX_OSPATH];
	fileHandle_t h = 0;

	if (!fs_searchpaths)
		Com_Error(ERR_FATAL, "Filesystem call made without initialization");

	if (!Cvar_VariableValue("sv_pure"))
		return qtrue;

	Com_sprintf(dllName, sizeof dllName, "%sx86.dll", name);

	if (FS_FOpenFileRead(dllName, &h, qtrue) > 0)
	{
		FS_FCloseFile(h);
		return qtrue;
	}
	return qfalse;
}
#endif

/*
=================
FS_Read

Properly handles partial reads
=================
*/
int FS_Read(void* buffer, int len, fileHandle_t f) {
	FS_AssertInitialised();

	if (!f) {
		return 0;
	}

	byte* buf = static_cast<byte*>(buffer);
	fs_readCount += len;

	if (fsh[f].zipFile == qfalse) {
		int remaining = len;
		int tries = 0;
		while (remaining) {
			const int block = remaining;
			const int read = fread(buf, 1, block, fsh[f].handleFiles.file.o);
			if (read == 0) {
				// we might have been trying to read from a CD, which
				// sometimes returns a 0 read on windows
				if (!tries) {
					tries = 1;
				}
				else {
					return len - remaining;	//Com_Error (ERR_FATAL, "FS_Read: 0 bytes read");
				}
			}

			if (read == -1) {
				Com_Error(ERR_FATAL, "FS_Read: -1 bytes read");
			}

			remaining -= read;
			buf += read;
		}
		return len;
	}
	return unzReadCurrentFile(fsh[f].handleFiles.file.z, buffer, len);
}

/*
=================
FS_Write

Properly handles partial writes
=================
*/
#ifdef SP_GAME
int FS_Write(const void* buffer, int len, fileHandle_t h) {
#else
int FS_Write(const void* buffer, int len, const fileHandle_t h) {
#endif
	FS_AssertInitialised();

	if (!h) {
		return 0;
	}

	FILE* f = FS_FileForHandle(h);
	byte* buf = (byte*)buffer;

	int remaining = len;
	int tries = 0;
	while (remaining) {
		const int block = remaining;
		const int written = fwrite(buf, 1, block, f);
		if (written == 0) {
			if (!tries) {
				tries = 1;
			}
			else {
				Com_Printf("FS_Write: 0 bytes written\n");
				return 0;
			}
		}

		if (written == -1) {
			Com_Printf("FS_Write: -1 bytes written\n");
			return 0;
		}

		remaining -= written;
		buf += written;
	}
	if (fsh[h].handleSync) {
		fflush(f);
	}
	return len;
}

#ifdef SP_GAME
void QDECL FS_Printf(fileHandle_t h, const char* fmt, ...) {
#else
void QDECL FS_Printf(const fileHandle_t h, const char* fmt, ...) {
#endif
	va_list		argptr;
	char		msg[MAXPRINTMSG];

	va_start(argptr, fmt);
	Q_vsnprintf(msg, sizeof msg, fmt, argptr);
	va_end(argptr);

	FS_Write(msg, strlen(msg), h);
}

#ifdef SP_GAME
constexpr auto PK3_SEEK_BUFFER_SIZE = 65536;
#else
#define PK3_SEEK_BUFFER_SIZE 65536
#endif
/*
=================
FS_Seek

=================
*/
int FS_Seek(fileHandle_t f, long offset, int origin) {
	int		_origin = 0;

	FS_AssertInitialised();

	if (fsh[f].zipFile == qtrue) {
		//FIXME: this is really, really crappy
		//(but better than what was here before)
		std::vector<byte> buffer(PK3_SEEK_BUFFER_SIZE); // 64 KB: heap, not stack (C6262)
		int		remainder = 0;
		const int		currentPosition = FS_FTell(f);

		// change negative offsets into FS_SEEK_SET
		if (offset < 0) {
			switch (origin) {
			case FS_SEEK_END:
				remainder = fsh[f].zipFileLen + offset;
				break;

			case FS_SEEK_CUR:
				remainder = currentPosition + offset;
				break;

			case FS_SEEK_SET:
			default:
				remainder = 0;
				break;
			}

			if (remainder < 0) {
				remainder = 0;
			}

			origin = FS_SEEK_SET;
		}
		else {
			if (origin == FS_SEEK_END) {
				remainder = fsh[f].zipFileLen - currentPosition + offset;
			}
			else {
				remainder = offset;
			}
		}

		switch (origin) {
		case FS_SEEK_SET:
			if (remainder == currentPosition) {
				return offset;
			}
			unzSetOffset(fsh[f].handleFiles.file.z, fsh[f].zipFilePos);
			unzOpenCurrentFile(fsh[f].handleFiles.file.z);
			[[fallthrough]];

		case FS_SEEK_END:
		case FS_SEEK_CUR:
			while (remainder > PK3_SEEK_BUFFER_SIZE) {
				FS_Read(buffer.data(), PK3_SEEK_BUFFER_SIZE, f);
				remainder -= PK3_SEEK_BUFFER_SIZE;
			}
			FS_Read(buffer.data(), remainder, f);
			return offset;

		default:
			Com_Error(ERR_FATAL, "Bad origin in FS_Seek");
		}
	}
	FILE* file = FS_FileForHandle(f);
	switch (origin) {
	case FS_SEEK_CUR:
		_origin = SEEK_CUR;
		break;
	case FS_SEEK_END:
		_origin = SEEK_END;
		break;
	case FS_SEEK_SET:
		_origin = SEEK_SET;
		break;
	default:
		_origin = SEEK_CUR;
		Com_Error(ERR_FATAL, "Bad origin in FS_Seek\n");
	}

	return fseek(file, offset, _origin);
}

/*
======================================================================================

CONVENIENCE FUNCTIONS FOR ENTIRE FILES

======================================================================================
*/

#ifdef SP_GAME
int	FS_FileIsInPAK(const char* filename) {
#else
int	FS_FileIsInPAK(const char* filename, int* pChecksum) {
#endif
	long			hash = 0;

	FS_AssertInitialised();

	if (!filename) {
		Com_Error(ERR_FATAL, "FS_FOpenFileRead: NULL 'filename' parameter passed\n");
	}

	// qpaths are not supposed to have a leading slash
	if (filename[0] == '/' || filename[0] == '\\') {
		filename++;
	}

	// make absolutely sure that it can't back up the path.
	// The searchpaths do guarantee that something will always
	// be prepended, so we don't need to worry about "c:" or "//limbo"
	if (strstr(filename, "..") || strstr(filename, "::")) {
		return -1;
	}

	//
	// search through the path, one element at a time
	//

	for (const searchpath_t* search = fs_searchpaths; search; search = search->next) {
		//
		if (search->pack) {
			hash = FS_HashFileName(filename, search->pack->hashSize);
		}
		// is the element a pak file?
		if (search->pack && search->pack->hashTable[hash]) {
#ifndef SP_GAME
			// disregard if it doesn't match one of the allowed pure pak files
			if (!FS_PakIsPure(search->pack)) {
				continue;
			}
#endif
			// look through all the pak file elements
			const pack_t* pak = search->pack;
			const fileInPack_t* pakFile = pak->hashTable[hash];
			do {
				// case and separator insensitive comparisons
				if (!FS_FilenameCompare(pakFile->name, filename)) {
#ifndef SP_GAME
					if (pChecksum) {
						*pChecksum = pak->pure_checksum;
					}
#endif
					return 1;
				}
				pakFile = pakFile->next;
			} while (pakFile != nullptr);
		}
	}
	return -1;
}

/*
============
FS_ReadFile

Filename are relative to the quake search path
a null buffer will just return the file length without loading
============
*/
static std::unordered_map<std::string, std::string> fs_virtualFiles; // FS_VirtualFile: name (lower case, '/') -> its bytes

static std::string FS_VirtualName(const char* qpath)
{
	std::string name(qpath);
	for (char& c : name)
	{
		c = c == '\\' ? '/' : static_cast<char>(tolower(static_cast<unsigned char>(c)));
	}
	return name;
}

// a file made in memory, read as one of the disk's from now on (the models the client game makes of the map's big crates
// of brushes, cg_mapcrates.c - DH 2026-12-12); 'data' NULL: that one is gone; 'qpath' NULL: all are
void FS_VirtualFile(const char* qpath, const void* data, const int len)
{
	if (!qpath)
	{
		fs_virtualFiles.clear();
		return;
	}
	if (!data || len < 0)
	{
		fs_virtualFiles.erase(FS_VirtualName(qpath));
		return;
	}
	fs_virtualFiles[FS_VirtualName(qpath)].assign(static_cast<const char*>(data), len);
}

long FS_ReadFile(const char* qpath, void** buffer) {
	PROFILE_ZONE("Load: file read (FS_ReadFile)");
	fileHandle_t	h = 0;
#ifndef SP_GAME
	qboolean		isConfig;
	long				len = 0;
#endif

	FS_AssertInitialised();

	if (!qpath || !qpath[0]) {
		Com_Error(ERR_FATAL, "FS_ReadFile with empty name\n");
	}

	// one made in memory (no disk read: the sound buffer is left as it is)
	if (!fs_virtualFiles.empty()) {
		const auto it = fs_virtualFiles.find(FS_VirtualName(qpath));
		if (it != fs_virtualFiles.end()) {
#ifdef SP_GAME
			const long len = static_cast<long>(it->second.size());
			if (buffer) {
				const auto buf = static_cast<byte*>(Z_Malloc(len + 1, TAG_FILESYS, qfalse));
				memcpy(buf, it->second.data(), len);
				buf[len] = '\0';
				*buffer = buf;
			}
			return len;
		}
	}

	// (2026-12-17, MD9 2615d6d) no S_ClearSoundBuffer here any more: it ran before every file read and cut the sound
	// already mixed ahead - a gap in all sound for each file loaded during play or in the menus. Old sound no longer
	// repeats in a long stall anyway: the sound device plays each mixed sample once (sdl_sound.cpp SNDDMA_AudioCallback).

	// look for it in the filesystem or pack files
	const long len = FS_FOpenFileRead(qpath, &h, qfalse);
	if (h == 0) {
		if (buffer) {
			*buffer = nullptr;
		}
		return -1;
	}

	if (!buffer) {
#else
			len = static_cast<long>(it->second.size());
			if (buffer) {
				const auto virtual_buf = static_cast<byte*>(Z_Malloc(len + 1, TAG_FILESYS, qfalse));
				memcpy(virtual_buf, it->second.data(), len);
				virtual_buf[len] = '\0';
				*buffer = virtual_buf;
			}
			return len;
		}
	}

	byte* buf = nullptr;	// quiet compiler warning

	// if this is a .cfg file and we are playing back a journal, read
	// it from the journal file
	if (strstr(qpath, ".cfg")) {
		isConfig = qtrue;
		if (com_journal && com_journal->integer == 2) {
			Com_DPrintf("Loading %s from journal file.\n", qpath);
			int r = FS_Read(&len, sizeof len, com_journalDataFile);
			if (r != sizeof len) {
				if (buffer != nullptr) *buffer = nullptr;
				return -1;
			}
			// if the file didn't exist when the journal was created
			if (!len) {
				if (buffer == nullptr) {
					return 1;			// hack for old journal files
				}
				*buffer = nullptr;
				return -1;
			}
			if (buffer == nullptr) {
				return len;
			}

			buf = static_cast<unsigned char*>(Hunk_AllocateTempMemory(len + 1));
			*buffer = buf;

			r = FS_Read(buf, len, com_journalDataFile);
			if (r != len) {
				Com_Error(ERR_FATAL, "Read from journalDataFile failed");
			}

			fs_loadCount++;

			// guarantee that it will have a trailing 0 for string operations
			buf[len] = 0;

			return len;
		}
	}
	else {
		isConfig = qfalse;
	}

	// look for it in the filesystem or pack files
	len = FS_FOpenFileRead(qpath, &h, qfalse);
	if (h == 0) {
		if (buffer) {
			*buffer = nullptr;
		}
		// if we are journalling and it is a config file, write a zero to the journal file
		if (isConfig && com_journal && com_journal->integer == 1) {
			Com_DPrintf("Writing zero for %s to journal file.\n", qpath);
			len = 0;
			FS_Write(&len, sizeof len, com_journalDataFile);
			FS_Flush(com_journalDataFile);
		}
		return -1;
	}

	if (!buffer) {
		if (isConfig && com_journal && com_journal->integer == 1) {
			Com_DPrintf("Writing len for %s to journal file.\n", qpath);
			FS_Write(&len, sizeof len, com_journalDataFile);
			FS_Flush(com_journalDataFile);
		}
#endif
		FS_FCloseFile(h);
		return len;
	}

	fs_loadCount++;

#ifdef SP_GAME
	byte* buf = static_cast<byte*>(Z_Malloc(len + 1, TAG_FILESYS, qfalse));
#else
	buf = static_cast<byte*>(Z_Malloc(len + 1, TAG_FILESYS, qfalse));
#endif
	buf[len] = '\0';	// because we're not calling Z_Malloc with optional trailing 'bZeroIt' bool
	*buffer = buf;

#ifdef SP_GAME
	Z_Label(buf, qpath);

	// PRECACE CHECKER!
#ifndef FINAL_BUILD
	if (com_sv_running && com_sv_running->integer && cls.state >= CA_ACTIVE) {	//com_cl_running
		if (strncmp(qpath, "menu/", 5)) {
			Com_DPrintf(S_COLOR_MAGENTA"FS_ReadFile: %s NOT PRECACHED!\n", qpath);
		}
	}
#endif
#endif

	//	Z_Label(buf, qpath);

	FS_Read(buf, len, h);

	// guarantee that it will have a trailing 0 for string operations
	buf[len] = 0;
	FS_FCloseFile(h);

#ifndef SP_GAME
	// if we are journalling and it is a config file, write it to the journal file
	if (isConfig && com_journal && com_journal->integer == 1) {
		Com_DPrintf("Writing %s to journal file.\n", qpath);
		FS_Write(&len, sizeof len, com_journalDataFile);
		FS_Write(buf, len, com_journalDataFile);
		FS_Flush(com_journalDataFile);
	}
#endif
	return len;
}

/*
=============
FS_FreeFile
=============
*/
void FS_FreeFile(void* buffer) {
	FS_AssertInitialised();
	if (!buffer) {
		Com_Error(ERR_FATAL, "FS_FreeFile( NULL )");
	}

	Z_Free(buffer);
}

/*
============
FS_WriteFile

Filename are reletive to the quake search path
============
*/
void FS_WriteFile(const char* qpath, const void* buffer, int size) {
	FS_AssertInitialised();

	if (!qpath || !buffer) {
		Com_Error(ERR_FATAL, "FS_WriteFile: NULL parameter");
	}

	const fileHandle_t f = FS_FOpenFileWrite(qpath);
	if (!f) {
		Com_Printf("Failed to open %s\n", qpath);
		return;
	}

	FS_Write(buffer, size, f);

	FS_FCloseFile(f);
}

/*
==========================================================================

ZIP FILE LOADING

==========================================================================
*/

/*
=================
FS_LoadZipFile

Creates a new pak_t in the search chain for the contents
of a zip file.
=================
*/
static pack_t* FS_LoadZipFile(const char* zipfile, const char* basename)
{
	unz_global_info gi;
	char			filename_inzip[MAX_ZPATH];
	unz_file_info	file_info;
	size_t			i = 0;

	int fs_numHeaderLongs = 0;

	const unzFile uf = unzOpen(zipfile);
	int err = unzGetGlobalInfo(uf, &gi);

	if (err != UNZ_OK)
		return nullptr;

	int len = 0;
	unzGoToFirstFile(uf);
	for (i = 0; i < gi.number_entry; i++)
	{
		err = unzGetCurrentFileInfo(uf, &file_info, filename_inzip, sizeof filename_inzip, nullptr, 0, nullptr, 0);
		if (err != UNZ_OK) {
			break;
		}
		len += strlen(filename_inzip) + 1;
		unzGoToNextFile(uf);
	}

	fileInPack_t* buildBuffer = static_cast<fileInPack_s*>(Z_Malloc(gi.number_entry * sizeof(fileInPack_t) + len,
		TAG_FILESYS, qtrue));
#ifdef SP_GAME
	char* namePtr = (char*)buildBuffer + gi.number_entry * sizeof(fileInPack_t);
	int* fs_headerLongs = static_cast<int*>(Z_Malloc(gi.number_entry * sizeof(int), TAG_FILESYS, qtrue));
#else
	char* namePtr = reinterpret_cast<char*>(buildBuffer) + gi.number_entry * sizeof(fileInPack_t);
	int* fs_headerLongs = static_cast<int*>(Z_Malloc((gi.number_entry + 1) * sizeof(int), TAG_FILESYS, qtrue));
	fs_headerLongs[fs_numHeaderLongs++] = LittleLong fs_checksumFeed;
#endif

	// get the hash table size from the number of files in the zip
	// because lots of custom pk3 files have less than 32 or 64 files
	for (i = 1; i <= MAX_FILEHASH_SIZE; i <<= 1) {
		if (i > gi.number_entry) {
			break;
		}
	}

#ifdef SP_GAME
	pack_t* pack = static_cast<pack_t*>(Z_Malloc(sizeof(pack_t) + i * sizeof(fileInPack_t*), TAG_FILESYS, qtrue));
	pack->hashSize = i;
	pack->hashTable = (fileInPack_t**)((char*)pack + sizeof(pack_t));
#else
	const auto pack = static_cast<pack_t*>(Z_Malloc(sizeof(pack_t) + i * sizeof(fileInPack_t*), TAG_FILESYS, qtrue));
	pack->hashSize = i;
	pack->hashTable = reinterpret_cast<fileInPack_t**>(reinterpret_cast<char*>(pack) + sizeof(pack_t));
#endif
	for (int j = 0; j < pack->hashSize; j++) {
		pack->hashTable[j] = nullptr;
	}

	Q_strncpyz(pack->pakFilename, zipfile, sizeof pack->pakFilename);
	Q_strncpyz(pack->pakBasename, basename, sizeof pack->pakBasename);

	// strip .pk3 if needed
	if (strlen(pack->pakBasename) > 4 && !Q_stricmp(pack->pakBasename + strlen(pack->pakBasename) - 4, ".pk3")) {
		pack->pakBasename[strlen(pack->pakBasename) - 4] = 0;
	}

	pack->handle = uf;
	pack->numfiles = gi.number_entry;
	unzGoToFirstFile(uf);

	for (i = 0; i < gi.number_entry; i++)
	{
		err = unzGetCurrentFileInfo(uf, &file_info, filename_inzip, sizeof filename_inzip, nullptr, 0, nullptr, 0);
		if (err != UNZ_OK) {
			break;
		}
		if (file_info.uncompressed_size > 0) {
			fs_headerLongs[fs_numHeaderLongs++] = LittleLong file_info.crc;
		}
		Q_strlwr(filename_inzip);
		const long hash = FS_HashFileName(filename_inzip, pack->hashSize);
		buildBuffer[i].name = namePtr;
		strcpy(buildBuffer[i].name, filename_inzip);
		namePtr += strlen(filename_inzip) + 1;
		// store the file position in the zip
		buildBuffer[i].pos = unzGetOffset(uf);
		buildBuffer[i].len = file_info.uncompressed_size;
		buildBuffer[i].next = pack->hashTable[hash];
		pack->hashTable[hash] = &buildBuffer[i];
		unzGoToNextFile(uf);
	}

#ifdef SP_GAME
	pack->checksum = Com_BlockChecksum(fs_headerLongs, sizeof * fs_headerLongs * fs_numHeaderLongs);
#else
	pack->checksum = Com_BlockChecksum(&fs_headerLongs[1], sizeof * fs_headerLongs * (static_cast<size_t>(fs_numHeaderLongs) - 1));
	pack->pure_checksum = Com_BlockChecksum(fs_headerLongs, sizeof * fs_headerLongs * fs_numHeaderLongs);
#endif
	pack->checksum = LittleLong pack->checksum;
#ifndef SP_GAME
	pack->pure_checksum = LittleLong pack->pure_checksum;
#endif

	Z_Free(fs_headerLongs);

	pack->buildBuffer = buildBuffer;
	return pack;
}

/*
=================
FS_FreePak

Frees a pak structure and releases all associated resources
=================
*/

static void FS_FreePak(pack_t* thepak)
{
	unzClose(thepak->handle);
	Z_Free(thepak->buildBuffer);
	Z_Free(thepak);
}

#ifdef SP_GAME
/*
=================================================================================

DIRECTORY SCANNING FUNCTIONS

=================================================================================
*/

constexpr auto MAX_FOUND_FILES = 0x1000;
#else
/*
=================
FS_GetZipChecksum

Compares whether the given pak file matches a referenced checksum
=================
*/
qboolean FS_CompareZipChecksum(const char* zipfile)
{
	pack_t* thepak = FS_LoadZipFile(zipfile, "");

	if (!thepak)
		return qfalse;

	const int checksum = thepak->checksum;
	FS_FreePak(thepak);

	for (int index = 0; index < fs_numServerReferencedPaks; index++)
	{
		if (checksum == fs_serverReferencedPaks[index])
			return qtrue;
	}

	return qfalse;
}

/*
=================================================================================

DIRECTORY SCANNING FUNCTIONS

=================================================================================
*/

#define	MAX_FOUND_FILES	0x1000
#endif

static int FS_ReturnPath(const char* zname, char* zpath, int* depth) {
	int newdep = 0;
	zpath[0] = 0;
	int len = 0;
	int at = 0;

	while (zname[at] != 0)
	{
		if (zname[at] == '/' || zname[at] == '\\') {
			len = at;
			newdep++;
		}
		at++;
	}
	strcpy(zpath, zname);
	zpath[len] = 0;
	*depth = newdep;

	return len;
}

/*
==================
FS_AddFileToList
==================
*/
static int FS_AddFileToList(char* name, char* list[MAX_FOUND_FILES], int nfiles) {
	if (nfiles == MAX_FOUND_FILES - 1) {
		return nfiles;
	}
	for (int i = 0; i < nfiles; i++) {
		if (!Q_stricmp(name, list[i])) {
			return nfiles;		// allready in list
		}
	}
	list[nfiles] = CopyString(name);
	nfiles++;

	return nfiles;
}

/*
===============
FS_ListFilteredFiles

Returns a uniqued list of files that match the given criteria
from all search paths
===============
*/
#ifdef SP_GAME
static char** FS_ListFilteredFiles(const char* path, const char* extension, char* filter, int* numfiles) {
#else
char** FS_ListFilteredFiles(const char* path, const char* extension, char* filter, int* numfiles) {
#endif
	std::vector<char*> list(MAX_FOUND_FILES); // 32 KB: heap, not stack (C6262)
	int				i = 0;
	int pathDepth = 0;
	char			zpath[MAX_ZPATH];
	qboolean		stripTrailingSlash = qfalse;
	char			strippedPath[MAX_ZPATH];

#ifdef SP_GAME
	FS_AssertInitialised();
#else
	if (!fs_searchpaths) {
		Com_Error(ERR_FATAL, "Filesystem call made without initialization\n");
	}
#endif

	if (!path) {
		*numfiles = 0;
		return nullptr;
	}
	if (!extension) {
		extension = "";
	}
	// passing a slash as extension will find directories
	if (extension[0] == '/' && extension[1] == 0) {
		stripTrailingSlash = qtrue; //strip slash when adding to file list
	}

	int pathLength = strlen(path);
	if (path[pathLength - 1] == '\\' || path[pathLength - 1] == '/') {
		pathLength--;
	}
	const int extensionLength = strlen(extension);
	int nfiles = 0;
	FS_ReturnPath(path, zpath, &pathDepth);

	//
	// search through the path, one element at a time, adding to list
	//
	for (const searchpath_t* search = fs_searchpaths; search; search = search->next) {
		// is the element a pak file?
		if (search->pack) {
#ifndef SP_GAME
			//ZOID:  If we are pure, don't search for files on paks that
			// aren't on the pure list
			if (!FS_PakIsPure(search->pack)) {
				continue;
			}
#endif
			// look through all the pak file elements
			const pack_t* pak = search->pack;
			const fileInPack_t* buildBuffer = pak->buildBuffer;
			for (i = 0; i < pak->numfiles; i++) {
				int depth = 0;

				// check for directory match
				char* name = buildBuffer[i].name;
				//
				if (filter) {
					// case insensitive
					if (!Com_FilterPath(filter, name, qfalse))
						continue;
					// unique the match
					nfiles = FS_AddFileToList(name, list.data(), nfiles);
				}
				else {
					const int zpathLen = FS_ReturnPath(name, zpath, &depth);

					if (depth - pathDepth > 2 || pathLength > zpathLen || Q_stricmpn(name, path, pathLength)) {
						continue;
					}

					// check for extension match
					const int length = strlen(name);
					if (length < extensionLength) {
						continue;
					}

					if (Q_stricmp(name + length - extensionLength, extension)) {
						continue;
					}
					// unique the match

					int temp = pathLength;
					if (pathLength) {
						temp++;		// include the '/'
					}

					if (stripTrailingSlash) {
						Q_strncpyz(strippedPath, name, sizeof strippedPath);
						strippedPath[length - extensionLength] = '\0';
						name = strippedPath;
					}
					nfiles = FS_AddFileToList(name + temp, list.data(), nfiles);
				}
			}
		}
		else if (search->dir) { // scan for files in the filesystem
			int		numSysFiles = 0;

#ifndef SP_GAME
			// don't scan directories for files if we are pure or restricted
			if (fs_numServerPaks &&
				(!extension || Q_stricmp(extension, "fcf")))
			{
				//rww - allow scanning for fcf files outside of pak even if pure
				continue;
			}
#endif

			const char* netpath = FS_BuildOSPath(search->dir->path, search->dir->gamedir, path);
			char** sysFiles = Sys_ListFiles(netpath, extension, filter, &numSysFiles, qfalse);
			for (i = 0; i < numSysFiles; i++) {
				// unique the match
				char* name = sysFiles[i];
				nfiles = FS_AddFileToList(name, list.data(), nfiles);
			}
			Sys_FreeFileList(sysFiles);
		}
	}

	// return a copy of the list
	*numfiles = nfiles;

	if (!nfiles) {
		return nullptr;
	}

#ifdef SP_GAME
	char** listCopy = static_cast<char**>(Z_Malloc((static_cast<size_t>(nfiles) + 1) * sizeof * listCopy, TAG_FILESYS, qfalse));
#else
	char** listCopy = static_cast<char**>(Z_Malloc((static_cast<size_t>(nfiles) + 1) * sizeof * listCopy, TAG_FILESYS));
#endif
	for (i = 0; i < nfiles; i++) {
		listCopy[i] = list[i];
	}
	listCopy[i] = nullptr;

	return listCopy;
}

/*
=================
FS_ListFiles
=================
*/
char** FS_ListFiles(const char* path, const char* extension, int* numfiles) {
	return FS_ListFilteredFiles(path, extension, nullptr, numfiles);
}

/*
=================
FS_FreeFileList
=================
*/
void FS_FreeFileList(char** file_list) {
#ifdef SP_GAME
	FS_AssertInitialised();
#else
	if (!fs_searchpaths) {
		Com_Error(ERR_FATAL, "Filesystem call made without initialization\n");
	}
#endif

	if (!file_list) {
		return;
	}

	for (int i = 0; file_list[i]; i++) {
		Z_Free(file_list[i]);
	}

	Z_Free(file_list);
}

/*
================
FS_GetFileList
================
*/
int	FS_GetFileList(const char* path, const char* extension, char* listbuf, int bufsize) {
	int		nFiles = 0;

	*listbuf = 0;
	nFiles = 0;
	int nTotal = 0;

	if (Q_stricmp(path, "$modlist") == 0) {
		return FS_GetModList(listbuf, bufsize);
	}

	char** pFiles = FS_ListFiles(path, extension, &nFiles);

	for (int i = 0; i < nFiles; i++) {
		const int nLen = strlen(pFiles[i]) + 1;
		if (nTotal + nLen + 1 < bufsize) {
			strcpy(listbuf, pFiles[i]);
			listbuf += nLen;
			nTotal += nLen;
		}
		else {
			nFiles = i;
			break;
		}
	}

	FS_FreeFileList(pFiles);

	return nFiles;
}

/*
=======================
Sys_ConcatenateFileLists

mkv: Naive implementation. Concatenates three lists into a
	 new list, and frees the old lists from the heap.
bk001129 - from cvs1.17 (mkv)

FIXME TTimo those two should move to common.c next to Sys_ListFiles
=======================
 */
static unsigned int Sys_CountFileList(char** fileList)
{
	int i = 0;

	if (fileList)
	{
		while (*fileList)
		{
			fileList++;
			i++;
		}
	}
	return i;
}

static char** Sys_ConcatenateFileLists(char** list0, char** list1, char** list2)
{
	int totalLength = 0;
	char** cat = nullptr, ** src = nullptr;

	totalLength += Sys_CountFileList(list0);
	totalLength += Sys_CountFileList(list1);
	totalLength += Sys_CountFileList(list2);

	/* Create new list. */
	char** dst = cat = static_cast<char**>(Z_Malloc((static_cast<size_t>(totalLength) + 1) * sizeof(char*), TAG_FILESYS, qtrue));

	/* Copy over lists. */
	if (list0) {
		for (src = list0; *src; src++, dst++)
			*dst = *src;
	}
	if (list1) {
		for (src = list1; *src; src++, dst++)
			*dst = *src;
	}
	if (list2) {
		for (src = list2; *src; src++, dst++)
			*dst = *src;
	}

	// Terminate the list
	*dst = nullptr;

	// Free our old lists.
	// NOTE: not freeing their content, it's been merged in dst and still being used
	if (list0) Z_Free(list0);
	if (list1) Z_Free(list1);
	if (list2) Z_Free(list2);

	return cat;
}
//#endif

// For base game mod listing
const char* SE_GetString(const char* psPackageAndStringReference);

/*
================
FS_GetModList

Returns a list of mod directory names
A mod directory is a peer to base with a pk3 in it
The directories are searched in base path, cd path and home path
================
*/
int	FS_GetModList(char* listbuf, int bufsize) {
	int nTotal = 0, nPaks = 0, nPotential = 0;
	char descPath[MAX_OSPATH]{};
	fileHandle_t descHandle = 0;

	int dummy = 0;
	qboolean bDrop = qfalse;

	*listbuf = 0;
	int nMods = nPotential = nTotal = 0;

	char** pFiles0 = Sys_ListFiles(fs_homepath->string, nullptr, nullptr, &dummy, qtrue);
	char** pFiles1 = Sys_ListFiles(fs_basepath->string, nullptr, nullptr, &dummy, qtrue);
	char** pFiles2 = Sys_ListFiles(fs_cdpath->string, nullptr, nullptr, &dummy, qtrue);
	// we searched for mods in the three paths
	// it is likely that we have duplicate names now, which we will cleanup below
	char** pFiles = Sys_ConcatenateFileLists(pFiles0, pFiles1, pFiles2);
	nPotential = Sys_CountFileList(pFiles);

	for (int i = 0; i < nPotential; i++) {
		const char* name = pFiles[i];
		// NOTE: cleaner would involve more changes
		// ignore duplicate mod directories
		if (i != 0) {
			bDrop = qfalse;
			for (int j = 0; j < i; j++)
			{
				if (Q_stricmp(pFiles[j], name) == 0) {
					// this one can be dropped
					bDrop = qtrue;
					break;
				}
			}
		}
		if (bDrop) {
			continue;
		}
		// we drop "." and ".."
		if (Q_stricmpn(name, ".", 1)) {
			// now we need to find some .pk3 files to validate the mod
			// NOTE TTimo: (actually I'm not sure why .. what if it's a mod under developement with no .pk3?)
			// we didn't keep the information when we merged the directory names, as to what OS Path it was found under
			//   so it could be in base path, cd path or home path
			//   we will try each three of them here (yes, it's a bit messy)
			const char* path = FS_BuildOSPath(fs_basepath->string, name, "");
			nPaks = 0;
			char** pPaks = Sys_ListFiles(path, ".pk3", nullptr, &nPaks, qfalse);
			Sys_FreeFileList(pPaks); // we only use Sys_ListFiles to check wether .pk3 files are present

			/* Try on cd path */
			if (nPaks <= 0) {
				path = FS_BuildOSPath(fs_cdpath->string, name, "");
				nPaks = 0;
				pPaks = Sys_ListFiles(path, ".pk3", nullptr, &nPaks, qfalse);
				Sys_FreeFileList(pPaks);
			}

			/* try on home path */
			if (nPaks <= 0)
			{
				path = FS_BuildOSPath(fs_homepath->string, name, "");
				nPaks = 0;
				pPaks = Sys_ListFiles(path, ".pk3", nullptr, &nPaks, qfalse);
				Sys_FreeFileList(pPaks);
			}

			if (nPaks > 0) {
				const bool isBase = !Q_stricmp(name, BASEGAME);
				const int nLen = isBase ? 1 : strlen(name) + 1;
				// nLen is the length of the mod path
				// we need to see if there is a description available
				descPath[0] = '\0';
				strcpy(descPath, name);
				strcat(descPath, "/description.txt");
				int nDescLen = FS_SV_FOpenFileRead(descPath, &descHandle);
				if (nDescLen > 0 && descHandle) {
					FILE* file = FS_FileForHandle(descHandle);
					Com_Memset(descPath, 0, sizeof descPath);
					nDescLen = fread(descPath, 1, 48, file);
					if (nDescLen >= 0) {
						descPath[nDescLen] = '\0';
					}
					FS_FCloseFile(descHandle);
				}
				else if (isBase) {
					strcpy(descPath, SE_GetString("MENUS_JEDI_ACADEMY"));
				}
				else {
					strcpy(descPath, name);
				}
				nDescLen = strlen(descPath) + 1;

				if (nTotal + nLen + 1 + nDescLen + 1 < bufsize) {
					if (isBase)
						strcpy(listbuf, "");
					else
						strcpy(listbuf, name);
					listbuf += nLen;
					strcpy(listbuf, descPath);
					listbuf += nDescLen;
					nTotal += nLen + nDescLen;
					nMods++;
				}
				else {
					break;
				}
			}
		}
	}
	Sys_FreeFileList(pFiles);

	return nMods;
}

//============================================================================

/*
================
FS_Dir_f
================
*/
#ifdef SP_GAME
static void FS_Dir_f() {
#else
static void FS_Dir_f(void) {
#endif
	char* path = nullptr;
	char* extension = nullptr;
	int		ndirs = 0;

	if (Cmd_Argc() < 2 || Cmd_Argc() > 3) {
		Com_Printf("usage: dir <directory> [extension]\n");
		return;
	}

	if (Cmd_Argc() == 2) {
		path = Cmd_Argv(1);
		extension = "";
	}
	else {
		path = Cmd_Argv(1);
		extension = Cmd_Argv(2);
	}

	Com_Printf("Directory of %s %s\n", path, extension);
	Com_Printf("---------------\n");

	char** dirnames = FS_ListFiles(path, extension, &ndirs);

	for (int i = 0; i < ndirs; i++) {
		Com_Printf("%s\n", dirnames[i]);
	}
	FS_FreeFileList(dirnames);
}

/*
===========
FS_ConvertPath
===========
*/
static void FS_ConvertPath(char* s) {
	while (*s) {
		if (*s == '\\' || *s == ':') {
			*s = '/';
		}
		s++;
	}
}

/*
===========
FS_PathCmp

Ignore case and separator char distinctions
===========
*/
static int FS_PathCmp(const char* s1, const char* s2) {
	int		c1 = 0;

	do {
		c1 = *s1++;
		int c2 = *s2++;

		if (c1 >= 'a' && c1 <= 'z') {
			c1 -= 'a' - 'A';
		}
		if (c2 >= 'a' && c2 <= 'z') {
			c2 -= 'a' - 'A';
		}

		if (c1 == '\\' || c1 == ':') {
			c1 = '/';
		}
		if (c2 == '\\' || c2 == ':') {
			c2 = '/';
		}

		if (c1 < c2) {
			return -1;		// strings not equal
		}
		if (c1 > c2) {
			return 1;
		}
	} while (c1);

	return 0;		// strings are equal
}

/*
================
FS_SortFileList
================
*/
static void FS_SortFileList(char** filelist, int numfiles) {
	int j = 0;

	char** sortedlist = static_cast<char**>(Z_Malloc((static_cast<size_t>(numfiles) + 1) * sizeof * sortedlist, TAG_FILESYS, qtrue));
	sortedlist[0] = nullptr;
	int numsortedfiles = 0;
	for (int i = 0; i < numfiles; i++) {
		for (j = 0; j < numsortedfiles; j++) {
			if (FS_PathCmp(filelist[i], sortedlist[j]) < 0) {
				break;
			}
		}
		for (int k = numsortedfiles; k > j; k--) {
			sortedlist[k] = sortedlist[k - 1];
		}
		sortedlist[j] = filelist[i];
		numsortedfiles++;
	}
	Com_Memcpy(filelist, sortedlist, numfiles * sizeof * filelist);
	Z_Free(sortedlist);
}

/*
================
FS_NewDir_f
================
*/
#ifdef SP_GAME
static void FS_NewDir_f() {
#else
static void FS_NewDir_f(void) {
#endif
	int		ndirs = 0;

	if (Cmd_Argc() < 2) {
		Com_Printf("usage: fdir <filter>\n");
#ifdef SP_GAME
		Com_Printf("example: fdir *t1*.bsp\n");
#else
		Com_Printf("example: fdir *ffa*.bsp\n");
#endif
		return;
	}

	char* filter = Cmd_Argv(1);

	Com_Printf("---------------\n");

	char** dirnames = FS_ListFilteredFiles("", "", filter, &ndirs);

	FS_SortFileList(dirnames, ndirs);

	for (int i = 0; i < ndirs; i++) {
		FS_ConvertPath(dirnames[i]);
		Com_Printf("%s\n", dirnames[i]);
	}
	Com_Printf("%d files listed\n", ndirs);
	FS_FreeFileList(dirnames);
}

/*
============
FS_Path_f

============
*/
#ifdef SP_GAME
static void FS_Path_f() {
#else
static void FS_Path_f(void) {
#endif
	Com_Printf("Current search path:\n");
	for (const searchpath_t* s = fs_searchpaths; s; s = s->next) {
		if (s->pack) {
			Com_Printf("%s (%i files)\n", s->pack->pakFilename, s->pack->numfiles);
#ifndef SP_GAME
			if (fs_numServerPaks) {
				if (!FS_PakIsPure(s->pack)) {
					Com_Printf("    not on the pure list\n");
				}
				else {
					Com_Printf("    on the pure list\n");
				}
			}
#endif
		}
		else {
			Com_Printf("%s%c%s\n", s->dir->path, PATH_SEP, s->dir->gamedir);
		}
	}

	Com_Printf("\n");
	for (int i = 1; i < MAX_FILE_HANDLES; i++) {
		if (fsh[i].handleFiles.file.o) {
			Com_Printf("handle %i: %s\n", i, fsh[i].name);
		}
	}
}

/*
============
FS_TouchFile_f

The only purpose of this function is to allow game script files to copy
arbitrary files furing an "fs_copyfiles 1" run.
============
*/
#ifdef SP_GAME
static void FS_TouchFile_f() {
#else
static void FS_TouchFile_f(void) {
#endif
	fileHandle_t	f = 0;

	if (Cmd_Argc() != 2) {
		Com_Printf("Usage: touchFile <file>\n");
		return;
	}

	FS_FOpenFileRead(Cmd_Argv(1), &f, qfalse);
	if (f) {
		FS_FCloseFile(f);
	}
}

/*
============
FS_Which_f
============
*/
#ifdef SP_GAME
static void FS_Which_f() {
#else
static void FS_Which_f(void) {
#endif
	char* filename = Cmd_Argv(1);

	if (!filename[0]) {
		Com_Printf("Usage: which <file>\n");
		return;
	}

	// qpaths are not supposed to have a leading slash
	if (filename[0] == '/' || filename[0] == '\\') {
		filename++;
	}

	// make absolutely sure that it can't back up the path.
	// The searchpaths do guarantee that something will always
	// be prepended, so we don't need to worry about "c:" or "//limbo"
	if (strstr(filename, "..") || strstr(filename, "::")) {
		return;
	}

	// just wants to see if file is there
	for (const searchpath_t* search = fs_searchpaths; search; search = search->next) {
		if (search->pack) {
			const long hash = FS_HashFileName(filename, search->pack->hashSize);

			// is the element a pak file?
			if (search->pack->hashTable[hash]) {
				// look through all the pak file elements
				pack_t* pak = search->pack;
				const fileInPack_t* pakFile = pak->hashTable[hash];

				do {
					// case and separator insensitive comparisons
					if (!FS_FilenameCompare(pakFile->name, filename)) {
						// same rule as FS_FOpenFileRead
						if (FS_OtherGameSound(search, filename)) {
							Com_Printf("File \"%s\": the copy in \"%s\" is the other game's, skipped\n", filename, pak->pakFilename);
							break;
						}
						// found it!
						Com_Printf("File \"%s\" found in \"%s\"\n", filename, pak->pakFilename);
						return;
					}

					pakFile = pakFile->next;
				} while (pakFile != nullptr);
			}
		}
		else if (search->dir) {
			directory_t* dir = search->dir;

			const char* netpath = FS_BuildOSPath(dir->path, dir->gamedir, filename);
			FILE* filep = fopen(netpath, "rb");

			if (filep) {
				fclose(filep);

				char buf[MAX_OSPATH];
				Com_sprintf(buf, sizeof buf, "%s%c%s", dir->path, PATH_SEP, dir->gamedir);
				FS_ReplaceSeparators(buf);
				Com_Printf("File \"%s\" found at \"%s\"\n", filename, buf);
				return;
			}
		}
	}

	Com_Printf("File not found: \"%s\"\n", filename);
}

//===========================================================================

static int QDECL paksort(const void* a, const void* b) {
	const char* aa = *(char**)a;
	const char* bb = *(char**)b;

	return FS_PathCmp(aa, bb);
}

/*
================
FS_AddGameDirectory

Sets fs_gamedir, adds the directory to the head of the path,
then loads the zip headers
================
*/
#ifdef SP_GAME
constexpr auto MAX_PAKFILES = 1024;
#else
#define	MAX_PAKFILES	1024
#endif
static void FS_AddGameDirectory(const char* path, const char* dir) {
	int				i = 0;
	pack_t* pak = nullptr;
	char			curpath[MAX_OSPATH + 1];
	int				numfiles = 0;
	char* sorted[MAX_PAKFILES]{};

	// this fixes the case where fs_basepath is the same as fs_cdpath
	// which happens on full installs
	for (const searchpath_t* sp = fs_searchpaths; sp; sp = sp->next) {
#ifdef SP_GAME
		// TODO Sys_PathCmp SDL-Port will contain this for SP as well
		// Should be Sys_PathCmp(sp->dir->path, path)
		if (sp->dir && !Q_stricmp(sp->dir->path, path) && !Q_stricmp(sp->dir->gamedir, dir)) {
#else
		if (sp->dir && Sys_PathCmp(sp->dir->path, path) && !Q_stricmp(sp->dir->gamedir, dir)) {
#endif
			return;			// we've already got this one
		}
	}

	Q_strncpyz(fs_gamedir, dir, sizeof fs_gamedir);

	// find all pak files in this directory
	Q_strncpyz(curpath, FS_BuildOSPath(path, dir, ""), sizeof curpath);
	curpath[strlen(curpath) - 1] = '\0';	// strip the trailing slash

	//
	// add the directory to the search path
	//
	searchpath_t* search = static_cast<searchpath_s*>(Z_Malloc(sizeof(searchpath_t), TAG_FILESYS, qtrue));
	search->dir = static_cast<directory_t*>(Z_Malloc(sizeof * search->dir, TAG_FILESYS, qtrue));

	Q_strncpyz(search->dir->path, path, sizeof search->dir->path);
	Q_strncpyz(search->dir->fullpath, curpath, sizeof search->dir->fullpath);
	Q_strncpyz(search->dir->gamedir, dir, sizeof search->dir->gamedir);
	search->next = fs_searchpaths;
	fs_searchpaths = search;

	searchpath_t* thedir = search;

	char** pakfiles = Sys_ListFiles(curpath, ".pk3", nullptr, &numfiles, qfalse);

	// sort them so that later alphabetic matches override
	// earlier ones.  This makes pak1.pk3 override pak0.pk3
	if (numfiles > MAX_PAKFILES) {
		numfiles = MAX_PAKFILES;
	}
	for (i = 0; i < numfiles; i++) {
		sorted[i] = pakfiles[i];
	}

	qsort(sorted, numfiles, sizeof(char*), paksort);

	for (i = 0; i < numfiles; i++) {
		const char* pakfile = FS_BuildOSPath(path, dir, sorted[i]);
		if ((pak = FS_LoadZipFile(pakfile, sorted[i])) == nullptr)
			continue;
		Q_strncpyz(pak->pakPathname, curpath, sizeof pak->pakPathname);
		// store the game name for downloading
		Q_strncpyz(pak->pakGamename, dir, sizeof pak->pakGamename);

		fs_packFiles += pak->numfiles;

		search = static_cast<searchpath_s*>(Z_Malloc(sizeof(searchpath_t), TAG_FILESYS, qtrue));
		search->pack = pak;

		if (fs_dirbeforepak && fs_dirbeforepak->integer && thedir)
		{
			searchpath_t* oldnext = thedir->next;
			thedir->next = search;

			while (oldnext)
			{
				search->next = oldnext;
				search = search->next;
				oldnext = oldnext->next;
			}
		}
		else
		{
			search->next = fs_searchpaths;
			fs_searchpaths = search;
		}
	}

	// done
	Sys_FreeFileList(pakfiles);
}

#ifndef SP_GAME
/*
================
FS_idPak
================
*/
qboolean FS_idPak(char* pak, char* base) {
	int i = 0;

	for (i = 0; i < NUM_ID_PAKS; i++) {
		if (!FS_FilenameCompare(pak, va("%s/assets%d", base, i))) {
			break;
		}
	}
	if (i < NUM_ID_PAKS) {
		return qtrue;
	}
	return qfalse;
}
#endif

/*
================
FS_CheckDirTraversal

Check whether the string contains stuff like "../" to prevent directory traversal bugs
and return qtrue if it does.
================
*/

qboolean FS_CheckDirTraversal(const char* checkdir)
{
	if (strstr(checkdir, "../") || strstr(checkdir, "..\\"))
		return qtrue;

	return qfalse;
}

#ifdef SP_GAME
/*
================
FS_Shutdown

Frees all resources and closes all files
================
*/
void FS_Shutdown()
{
#else
/*
================
FS_ComparePaks

if dlstring == qtrue

Returns a list of pak files that we should download from the server. They all get stored
in the current gamedir and an FS_Restart will be fired up after we download them all.

The string is the format:

@remotename@localname [repeat]

static int		fs_numServerReferencedPaks;
static int		fs_serverReferencedPaks[MAX_SEARCH_PATHS];
static char		*fs_serverReferencedPakNames[MAX_SEARCH_PATHS];

----------------
dlstring == qfalse

we are not interested in a download string format, we want something human-readable
(this is used for diagnostics while connecting to a pure server)
================
*/
qboolean FS_ComparePaks(char* neededpaks, int len, qboolean dlstring) {
	char* origpos = neededpaks;

	if (!fs_numServerReferencedPaks) {
		return qfalse; // Server didn't send any pack information along
	}

	*neededpaks = 0;

	for (int i = 0; i < fs_numServerReferencedPaks; i++) {
		// Ok, see if we have this pak file
		qboolean havepak = qfalse;

		// never autodownload any of the id paks
		if (FS_idPak(fs_serverReferencedPakNames[i], "base") || FS_idPak(fs_serverReferencedPakNames[i], "missionpack")) {
			continue;
		}

		// Make sure the server cannot make us write to non-quake3 directories.
		if (FS_CheckDirTraversal(fs_serverReferencedPakNames[i]))
		{
			Com_Printf("WARNING: Invalid download name %s\n", fs_serverReferencedPakNames[i]);
			continue;
		}

		for (const searchpath_t* sp = fs_searchpaths; sp; sp = sp->next) {
			if (sp->pack && sp->pack->checksum == fs_serverReferencedPaks[i]) {
				havepak = qtrue; // This is it!
				break;
			}
		}

		if (!havepak && fs_serverReferencedPakNames[i] && *fs_serverReferencedPakNames[i]) {
			// Don't got it

			if (dlstring)
			{
				// We need this to make sure we won't hit the end of the buffer or the server could
				// overwrite non-pk3 files on clients by writing so much crap into neededpaks that
				// Q_strcat cuts off the .pk3 extension.

				origpos += strlen(origpos);

				// Remote name
				Q_strcat(neededpaks, len, "@");
				Q_strcat(neededpaks, len, fs_serverReferencedPakNames[i]);
				Q_strcat(neededpaks, len, ".pk3");

				// Local name
				Q_strcat(neededpaks, len, "@");
				// Do we have one with the same name?
				if (FS_SV_FileExists(va("%s.pk3", fs_serverReferencedPakNames[i]))) {
					char st[MAX_ZPATH];
					// We already have one called this, we need to download it to another name
					// Make something up with the checksum in it
					Com_sprintf(st, sizeof st, "%s.%08x.pk3", fs_serverReferencedPakNames[i], fs_serverReferencedPaks[i]);
					Q_strcat(neededpaks, len, st);
				}
				else {
					Q_strcat(neededpaks, len, fs_serverReferencedPakNames[i]);
					Q_strcat(neededpaks, len, ".pk3");
				}

				// Find out whether it might have overflowed the buffer and don't add this file to the
				// list if that is the case.
				if (strlen(origpos) + (origpos - neededpaks) >= static_cast<unsigned>(len - 1))
				{
					*origpos = '\0';
					break;
				}
			}
			else
			{
				Q_strcat(neededpaks, len, fs_serverReferencedPakNames[i]);
				Q_strcat(neededpaks, len, ".pk3");
				// Do we have one with the same name?
				if (FS_SV_FileExists(va("%s.pk3", fs_serverReferencedPakNames[i])))
				{
					Q_strcat(neededpaks, len, " (local file exists with wrong checksum)");
				}
				Q_strcat(neededpaks, len, "\n");
			}
		}
	}
	if (*neededpaks) {
		return qtrue;
	}

	return qfalse; // We have them all
}

/*
================
FS_Shutdown

Frees all resources and closes all files
================
*/
void FS_Shutdown(qboolean closemfp) {
#endif
	FS_LookupCacheEnd();
	searchpath_t* next = nullptr;

#ifndef SP_GAME
#if defined(_WIN32)
	// Delete temporary files
	fs_temporaryFileWriteIdx = 0;
	for (size_t i = 0; i < ARRAY_LEN(fs_temporaryFileNames); i++)
	{
		if (fs_temporaryFileNames[i][0] != '\0')
		{
			if (!DeleteFile(fs_temporaryFileNames[i]))
			{
				const DWORD error = GetLastError();
				Com_DPrintf("FS_Shutdown: failed to delete '%s'. "
					"Win32 error code: 0x08x",
					fs_temporaryFileNames[i],
					error);
			}

			fs_temporaryFileNames[i][0] = '\0';
		}
	}
#endif
#endif

	for (int i = 0; i < MAX_FILE_HANDLES; i++) {
		if (fsh[i].fileSize) {
			FS_FCloseFile(i);
		}
	}

	// free everything
	for (searchpath_t* p = fs_searchpaths; p; p = next) {
		next = p->next;

		if (p->pack) {
			FS_FreePak(p->pack);
		}
		if (p->dir) {
			Z_Free(p->dir);
		}
		Z_Free(p);
	}

	// any FS_ calls will now be an error until reinitialized
	fs_searchpaths = nullptr;

	Cmd_RemoveCommand("path");
	Cmd_RemoveCommand("dir");
	Cmd_RemoveCommand("fdir");
	Cmd_RemoveCommand("touchFile");
	Cmd_RemoveCommand("which");

#ifdef SP_GAME
}
#else
#ifdef FS_MISSING
	if (closemfp) {
		fclose(missingFiles);
	}
#endif
}

//rww - add search paths in for received svc_setgame
//Ensiform - this is so wrong rww
void FS_UpdateGamedir(void)
{
	if (fs_gamedirvar->string[0] && Q_stricmp(fs_gamedirvar->string, BASEGAME))
	{
		if (fs_cdpath->string[0])
		{
			FS_AddGameDirectory(fs_cdpath->string, fs_gamedirvar->string);
		}
		if (fs_basepath->string[0])
		{
			FS_AddGameDirectory(fs_basepath->string, fs_gamedirvar->string);
		}
		if (fs_homepath->string[0] && !Sys_PathCmp(fs_homepath->string, fs_basepath->string))
		{
			FS_AddGameDirectory(fs_homepath->string, fs_gamedirvar->string);
		}
	}
}

/*
================
FS_ReorderPurePaks
NOTE TTimo: the reordering that happens here is not reflected in the cvars (\cvarlist *pak*)
  this can lead to misleading situations, see https://zerowing.idsoftware.com/bugzilla/show_bug.cgi?id=540
================
*/
static void FS_ReorderPurePaks()
{
	// only relevant when connected to pure server
	if (!fs_numServerPaks)
		return;

	fs_reordered = qfalse;

	searchpath_t** p_insert_index = &fs_searchpaths; // we insert in order at the beginning of the list
	for (int i = 0; i < fs_numServerPaks; i++) {
		searchpath_t** p_previous = p_insert_index; // track the pointer-to-current-item
		for (searchpath_t* s = *p_insert_index; s; s = s->next) {
			// the part of the list before p_insert_index has been sorted already
			if (s->pack && fs_serverPaks[i] == s->pack->checksum) {
				fs_reordered = qtrue;
				// move this element to the insert list
				*p_previous = s->next;
				s->next = *p_insert_index;
				*p_insert_index = s;
				// increment insert list
				p_insert_index = &s->next;
				break; // iterate to next server pack
			}
			p_previous = &s->next;
		}
	}
}
#endif

/*
================
FS_Startup
================
*/
static void FS_Startup(const char* gameName)
{
	Com_Printf("----- FS_Startup -----\n");

	fs_packFiles = 0;

	fs_debug = Cvar_Get("fs_debug", "0", 0);
	fs_copyfiles = Cvar_Get("fs_copyfiles", "0", CVAR_INIT);
#ifdef SP_GAME
	fs_cdpath = Cvar_Get("fs_cdpath", "", CVAR_INIT | CVAR_PROTECTED);
	fs_basepath = Cvar_Get("fs_basepath", Sys_DefaultInstallPath(), CVAR_INIT | CVAR_PROTECTED);
#else
	fs_cdpath = Cvar_Get("fs_cdpath", "", CVAR_INIT | CVAR_PROTECTED, "(Read Only) Location for development files");
	fs_basepath = Cvar_Get("fs_basepath", Sys_DefaultInstallPath(), CVAR_INIT | CVAR_PROTECTED, "(Read Only) Location for game files");
#endif
	fs_basegame = Cvar_Get("fs_basegame", "", CVAR_INIT);

#ifndef SP_GAME
	Cvar_Get("com_rend2", "1", CVAR_ARCHIVE);
#endif
	const char* homePath = Sys_DefaultHomePath();
	if (!homePath || !homePath[0]) {
		homePath = fs_basepath->string;
	}
#ifdef SP_GAME
	fs_homepath = Cvar_Get("fs_homepath", homePath, CVAR_INIT | CVAR_PROTECTED);
	fs_gamedirvar = Cvar_Get("fs_game", "SerenityJediEngine2027", CVAR_INIT | CVAR_SYSTEMINFO);

	fs_dirbeforepak = Cvar_Get("fs_dirbeforepak", "0", CVAR_INIT | CVAR_PROTECTED);

	Cvar_Get("com_outcast", "0", CVAR_ARCHIVE | CVAR_SAVEGAME);

	// (2026-12-11, MD9 3295c91) which pk3s hold each original game's own data: for a sound in both games the running game's copy is used
	fs_jkaPaks = Cvar_Get("fs_jkaPaks", "assets0 assets1 assets2 assets3", 0);
	fs_jkoPaks = Cvar_Get("fs_jkoPaks", "0-assets0 0-assets1 0-assets2 0-assets5 r_outcastaddon", 0);
	fs_gameDataSet = qfalse;

	Cvar_Get("g_newgameplusJKA", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

	Cvar_Get("g_newgameplusJKO", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

	Cvar_Get("r_weather", "0", CVAR_ARCHIVE);

	Cvar_Get("com_rend2", "1", CVAR_ARCHIVE | CVAR_SAVEGAME);
#else
	fs_homepath = Cvar_Get("fs_homepath", homePath, CVAR_INIT | CVAR_PROTECTED, "(Read/Write) Location for user generated files");
	fs_gamedirvar = Cvar_Get("fs_game", "SerenityJediEngine2027", CVAR_INIT | CVAR_SYSTEMINFO, "Mod directory");

	fs_dirbeforepak = Cvar_Get("fs_dirbeforepak", "0", CVAR_INIT | CVAR_PROTECTED, "Prioritize directories before paks if not pure");
	// (2026-12-11) which pk3s hold each original game's own data: for a sound in both games the running game's copy is used
	fs_jkaPaks = Cvar_Get("fs_jkaPaks", "assets0 assets1 assets2 assets3", 0, "Pk3s with Jedi Academy's own data (sounds)");
	fs_jkoPaks = Cvar_Get("fs_jkoPaks", "0-assets0 0-assets1 0-assets2 0-assets5 r_outcastaddon", 0, "Pk3s with Jedi Outcast's own data (sounds)");
	fs_comOutcast = Cvar_Get("com_outcast", "0", CVAR_ARCHIVE);
	fs_svOutcast = Cvar_Get("sv_outcast", "0", CVAR_SYSTEMINFO | CVAR_ROM, "The server's com_outcast (1: a Jedi Outcast map), sent to the clients");
	fs_gameDataSet = qfalse;
#endif

	// add search path elements in reverse priority order
	if (fs_cdpath->string[0]) {
		FS_AddGameDirectory(fs_cdpath->string, gameName);
	}
	if (fs_basepath->string[0]) {
		FS_AddGameDirectory(fs_basepath->string, gameName);
	}

#ifdef MACOS_X
#ifdef SP_GAME
	fs_apppath = Cvar_Get("fs_apppath", Sys_DefaultAppPath(), CVAR_INIT | CVAR_PROTECTED);
#else
	fs_apppath = Cvar_Get("fs_apppath", Sys_DefaultAppPath(), CVAR_INIT | CVAR_PROTECTED, "(Read Only) Location of OSX .app bundle");
#endif
	// Make MacOSX also include the base path included with the .app bundle
	if (fs_apppath->string[0]) {
		FS_AddGameDirectory(fs_apppath->string, gameName);
	}
#endif

#ifdef SP_GAME
	// fs_homepath is somewhat particular to *nix systems, only add if relevant
	// NOTE: same filtering below for mods and basegame
	// TODO Sys_PathCmp see previous comment for why
	// !Sys_PathCmp(fs_homepath->string, fs_basepath->string)
	if (fs_homepath->string[0] && Q_stricmp(fs_homepath->string, fs_basepath->string)) {
#else
	// fs_homepath is somewhat particular to *nix systems, only add if relevant
	// NOTE: same filtering below for mods and basegame
	if (fs_homepath->string[0] && !Sys_PathCmp(fs_homepath->string, fs_basepath->string)) {
#endif
		FS_CreatePath(fs_homepath->string);
		FS_AddGameDirectory(fs_homepath->string, gameName);
	}

	// check for additional base game so mods can be based upon other mods
	if (fs_basegame->string[0] && Q_stricmp(fs_basegame->string, gameName)) {
		if (fs_cdpath->string[0]) {
			FS_AddGameDirectory(fs_cdpath->string, fs_basegame->string);
		}
		if (fs_basepath->string[0]) {
			FS_AddGameDirectory(fs_basepath->string, fs_basegame->string);
		}
#ifdef SP_GAME
		if (fs_homepath->string[0] && Q_stricmp(fs_homepath->string, fs_basepath->string)) {
#else
		if (fs_homepath->string[0] && !Sys_PathCmp(fs_homepath->string, fs_basepath->string)) {
#endif
			FS_AddGameDirectory(fs_homepath->string, fs_basegame->string);
		}
	}

	// check for additional game folder for mods
	if (fs_gamedirvar->string[0] && Q_stricmp(fs_gamedirvar->string, gameName)) {
		if (fs_cdpath->string[0]) {
			FS_AddGameDirectory(fs_cdpath->string, fs_gamedirvar->string);
		}
		if (fs_basepath->string[0]) {
			FS_AddGameDirectory(fs_basepath->string, fs_gamedirvar->string);
		}
#ifdef SP_GAME
		if (fs_homepath->string[0] && Q_stricmp(fs_homepath->string, fs_basepath->string)) {
#else
		if (fs_homepath->string[0] && !Sys_PathCmp(fs_homepath->string, fs_basepath->string)) {
#endif
			FS_AddGameDirectory(fs_homepath->string, fs_gamedirvar->string);
		}
	}

	// add our commands
#ifdef SP_GAME
	Cmd_AddCommand("path", FS_Path_f);
	Cmd_AddCommand("dir", FS_Dir_f);
	Cmd_AddCommand("fdir", FS_NewDir_f);
	Cmd_AddCommand("touchFile", FS_TouchFile_f);
	Cmd_AddCommand("which", FS_Which_f);
#else
	Cmd_AddCommand("path", FS_Path_f, "Lists search paths");
	Cmd_AddCommand("dir", FS_Dir_f, "Lists a folder");
	Cmd_AddCommand("fdir", FS_NewDir_f, "Lists a folder with filters");
	Cmd_AddCommand("touchFile", FS_TouchFile_f, "Touches a file");
	Cmd_AddCommand("which", FS_Which_f, "Determines which search path a file was loaded from");

	// https://zerowing.idsoftware.com/bugzilla/show_bug.cgi?id=506
	// reorder the pure pk3 files according to server order
	FS_ReorderPurePaks();
#endif

	// print the current search paths
	FS_Path_f();

	fs_gamedirvar->modified = qfalse; // We just loaded, it's not modified

	Com_Printf("----------------------\n");

#ifndef SP_GAME
#ifdef FS_MISSING
	if (missingFiles == NULL) {
		missingFiles = fopen("\\missing.txt", "ab");
	}
#endif
#endif
	Com_Printf("%d files in pk3 files\n", fs_packFiles);
}

#ifdef SP_GAME
/*
================
FS_InitFilesystem

Called only at inital startup, not when the filesystem
is resetting due to a game change
================
*/
void FS_InitFilesystem() {
#else
/*
=====================
FS_LoadedPakChecksums

Returns a space separated string containing the checksums of all loaded pk3 files.
Servers with sv_pure set will get this string and pass it to clients.
=====================
*/
const char* FS_LoadedPakChecksums(void) {
	static char	info[BIG_INFO_STRING];

	info[0] = 0;

	for (const searchpath_t* search = fs_searchpaths; search; search = search->next) {
		// is the element a pak file?
		if (!search->pack) {
			continue;
		}

		Q_strcat(info, sizeof info, va("%i ", search->pack->checksum));
	}

	return info;
}

/*
=====================
FS_LoadedPakNames

Returns a space separated string containing the names of all loaded pk3 files.
Servers with sv_pure set will get this string and pass it to clients.
=====================
*/
const char* FS_LoadedPakNames(void) {
	static char	info[BIG_INFO_STRING];

	info[0] = 0;

	for (const searchpath_t* search = fs_searchpaths; search; search = search->next) {
		// is the element a pak file?
		if (!search->pack) {
			continue;
		}

		if (*info) {
			Q_strcat(info, sizeof info, " ");
		}
		Q_strcat(info, sizeof info, search->pack->pakBasename);
	}

	return info;
}

/*
=====================
FS_LoadedPakPureChecksums

Returns a space separated string containing the pure checksums of all loaded pk3 files.
Servers with sv_pure use these checksums to compare with the checksums the clients send
back to the server.
=====================
*/
const char* FS_LoadedPakPureChecksums(void) {
	static char	info[BIG_INFO_STRING];

	info[0] = 0;

	for (const searchpath_t* search = fs_searchpaths; search; search = search->next) {
		// is the element a pak file?
		if (!search->pack) {
			continue;
		}

		Q_strcat(info, sizeof info, va("%i ", search->pack->pure_checksum));
	}

	return info;
}

/*
=====================
FS_ReferencedPakChecksums

Returns a space separated string containing the checksums of all referenced pk3 files.
The server will send this to the clients so they can check which files should be auto-downloaded.
=====================
*/
const char* FS_ReferencedPakChecksums(void) {
	static char	info[BIG_INFO_STRING];

	info[0] = 0;

	for (const searchpath_t* search = fs_searchpaths; search; search = search->next) {
		// is the element a pak file?
		if (search->pack) {
			if (search->pack->referenced || Q_stricmpn(search->pack->pakGamename, BASEGAME, strlen(BASEGAME))) {
				Q_strcat(info, sizeof info, va("%i ", search->pack->checksum));
			}
		}
	}

	return info;
}

/*
=====================
FS_ReferencedPakPureChecksums

Returns a space separated string containing the pure checksums of all referenced pk3 files.
Servers with sv_pure set will get this string back from clients for pure validation

The string has a specific order, "cgame ui @ ref1 ref2 ref3 ..."
=====================
*/
const char* FS_ReferencedPakPureChecksums(void) {
	static char	info[BIG_INFO_STRING];

	info[0] = 0;

	int checksum = fs_checksumFeed;
	int numPaks = 0;
	for (int nFlags = FS_CGAME_REF; nFlags; nFlags = nFlags >> 1) {
		if (nFlags & FS_GENERAL_REF) {
			// add a delimter between must haves and general refs
			//Q_strcat(info, sizeof(info), "@ ");
			info[strlen(info) + 1] = '\0';
			info[strlen(info) + 2] = '\0';
			info[strlen(info)] = '@';
			info[strlen(info)] = ' ';
		}
		for (const searchpath_t* search = fs_searchpaths; search; search = search->next) {
			// is the element a pak file and has it been referenced based on flag?
			if (search->pack && search->pack->referenced & nFlags) {
				Q_strcat(info, sizeof info, va("%i ", search->pack->pure_checksum));
				if (nFlags & (FS_CGAME_REF | FS_UI_REF)) {
					break;
				}
				checksum ^= search->pack->pure_checksum;
				numPaks++;
			}
		}
		if (fs_fakeChkSum != 0) {
			// only added if a non-pure file is referenced
			Q_strcat(info, sizeof info, va("%i ", fs_fakeChkSum));
		}
	}
	// last checksum is the encoded number of referenced pk3s
	checksum ^= numPaks;
	Q_strcat(info, sizeof info, va("%i ", checksum));

	return info;
}

/*
=====================
FS_ReferencedPakNames

Returns a space separated string containing the names of all referenced pk3 files.
The server will send this to the clients so they can check which files should be auto-downloaded.
=====================
*/
const char* FS_ReferencedPakNames(void) {
	static char	info[BIG_INFO_STRING];

	info[0] = 0;

	// we want to return ALL pk3's from the fs_game path
	// and referenced one's from base
	for (const searchpath_t* search = fs_searchpaths; search; search = search->next) {
		// is the element a pak file?
		if (search->pack) {
			if (search->pack->referenced || Q_stricmpn(search->pack->pakGamename, BASEGAME, strlen(BASEGAME))) {
				if (*info) {
					Q_strcat(info, sizeof info, " ");
				}
				Q_strcat(info, sizeof info, search->pack->pakGamename);
				Q_strcat(info, sizeof info, "/");
				Q_strcat(info, sizeof info, search->pack->pakBasename);
			}
		}
	}

	return info;
}

/*
=====================
FS_ClearPakReferences
=====================
*/
void FS_ClearPakReferences(int flags) {
	if (!flags) {
		flags = -1;
	}
	for (const searchpath_t* search = fs_searchpaths; search; search = search->next) {
		// is the element a pak file and has it been referenced?
		if (search->pack) {
			search->pack->referenced &= ~flags;
		}
	}
}

/*
=====================
FS_PureServerSetLoadedPaks

If the string is empty, all data sources will be allowed.
If not empty, only pk3 files that match one of the space
separated checksums will be checked for files, with the
exception of .cfg and .dat files.
=====================
*/
void FS_PureServerSetLoadedPaks(const char* pakSums, const char* pakNames) {
	int		i = 0;

	Cmd_TokenizeString(pakSums);

	int c = Cmd_Argc();
	if (c > MAX_SEARCH_PATHS) {
		c = MAX_SEARCH_PATHS;
	}

	fs_numServerPaks = c;

	for (i = 0; i < c; i++) {
		fs_serverPaks[i] = atoi(Cmd_Argv(i));
	}

	if (fs_numServerPaks) {
		Com_DPrintf("Connected to a pure server.\n");
	}
	else
	{
		if (fs_reordered)
		{
			// https://zerowing.idsoftware.com/bugzilla/show_bug.cgi?id=540
			// force a restart to make sure the search order will be correct
			Com_DPrintf("FS search reorder is required\n");
			FS_Restart(fs_checksumFeed);
			return;
		}
	}

	for (i = 0; i < c; i++) {
		if (fs_serverPakNames[i]) {
			Z_Free(fs_serverPakNames[i]);
		}
		fs_serverPakNames[i] = nullptr;
	}
	if (pakNames && *pakNames) {
		Cmd_TokenizeString(pakNames);

		int d = Cmd_Argc();
		if (d > MAX_SEARCH_PATHS) {
			d = MAX_SEARCH_PATHS;
		}

		for (i = 0; i < d; i++) {
			fs_serverPakNames[i] = CopyString(Cmd_Argv(i));
		}
	}
}

/*
=====================
FS_NextPakName

(2026-12-23) The next name of a list as FS_ReferencedPakNames makes it: "<game>/<name>", one space between two of them.
A word without a '/' belongs to the name before it, so a pk3 may have spaces in its name. Split at each space,
"my edits.pk3" was asked for as "MD/my.pk3", and the names after it no longer stood at their checksums.
Returns the rest of the list, nullptr = no more names.
=====================
*/
const char* FS_NextPakName(const char* list, char* name, const int size) {
	if (*list == ' ') {
		list++; // (the one between two names)
	}
	if (!*list) {
		return nullptr;
	}

	const char* end = list + strcspn(list, " ");

	while (*end) {
		const char* word = end + strspn(end, " ");
		const char* stop = word + strcspn(word, " /");

		if (*stop == '/') {
			end = word - 1; // the next name starts there
			break;
		}
		end = stop;
	}

	Q_strncpyz(name, list, Q_min(size, static_cast<int>(end - list) + 1));
	return end;
}

/*
=====================
FS_PureServerSetReferencedPaks

The checksums and names of the pk3 files referenced at the server
are sent to the client and stored here. The client will use these
checksums to see if any pk3 files need to be auto-downloaded.
=====================
*/
void FS_PureServerSetReferencedPaks(const char* pakSums, const char* pakNames) {
	int		i = 0, d = 0;

	Cmd_TokenizeString(pakSums);

	int c = Cmd_Argc();
	if (c > MAX_SEARCH_PATHS) {
		c = MAX_SEARCH_PATHS;
	}

	for (i = 0; i < c; i++) {
		fs_serverReferencedPaks[i] = atoi(Cmd_Argv(i));
	}

	for (i = 0; i < static_cast<int>(ARRAY_LEN(fs_serverReferencedPakNames)); i++)
	{
		if (fs_serverReferencedPakNames[i])
			Z_Free(fs_serverReferencedPakNames[i]);

		fs_serverReferencedPakNames[i] = nullptr;
	}

	if (pakNames) {
		char name[MAX_OSPATH];

		while (d < c && (pakNames = FS_NextPakName(pakNames, name, sizeof name)) != nullptr) {
			fs_serverReferencedPakNames[d++] = CopyString(name);
		}
	}

	// ensure that there are as many checksums as there are pak names.
	if (d < c)
		c = d;

	fs_numServerReferencedPaks = c;
}

/*
================
FS_InitFilesystem

Called only at inital startup, not when the filesystem
is resetting due to a game change
================
*/
void FS_InitFilesystem(void) {
#endif
	// allow command line parms to override our defaults
	// we have to specially handle this, because normal command
	// line variable sets don't happen until after the filesystem
	// has already been initialized
	Com_StartupVariable("fs_cdpath");
	Com_StartupVariable("fs_basepath");
	Com_StartupVariable("fs_homepath");
	Com_StartupVariable("fs_game");
	Com_StartupVariable("fs_copyfiles");
	Com_StartupVariable("fs_dirbeforepak");
#ifdef MACOS_X
	Com_StartupVariable("fs_apppath");
#endif

#ifdef SP_GAME
	const char* gamedir = Cvar_VariableString("fs_game");
	bool requestbase = false;
	if (!FS_FilenameCompare(gamedir, BASEGAME))
		requestbase = true;

	if (requestbase)
		Cvar_Set2("fs_game", "", qtrue);

	// try to start up normally
	FS_Startup(BASEGAME);

	// if we can't find SerenityJediEngine2027-SP-default.cfg, assume that the paths are
	// busted and error out now, rather than getting an unreadable
	// graphics screen when the font fails to load
	if (FS_ReadFile("SerenityJediEngine2027-SP-default.cfg", nullptr) <= 0)
	{
		Com_Error(ERR_FATAL, "Couldn't load SerenityJediEngine2027-SP-default.cfg");
#else
	if (!FS_FilenameCompare(Cvar_VariableString("fs_game"), BASEGAME))
		Cvar_Set("fs_game", "");

	// try to start up normally
	FS_Startup(BASEGAME);

	// if we can't find SerenityJediEngine2027-MP-default.cfg, assume that the paths are
	// busted and error out now, rather than getting an unreadable
	// graphics screen when the font fails to load
	if (FS_ReadFile("SerenityJediEngine2027-MP-default.cfg", nullptr) <= 0) {
		Com_Error(ERR_FATAL, "Couldn't load SerenityJediEngine2027-MP-default.cfg");
#endif
		// bk001208 - SafeMode see below, FIXME?
	}

	Q_strncpyz(lastValidBase, fs_basepath->string, sizeof lastValidBase);
	Q_strncpyz(lastValidGame, fs_gamedirvar->string, sizeof lastValidGame);

#ifdef SP_GAME
	// bk001208 - SafeMode see below, FIXME?
}

/*
================
FS_Restart
================
*/
void FS_Restart()
{
	FS_LookupCacheEnd();
	// free anything we currently have loaded
	FS_Shutdown();

	// try to start up normally
	FS_Startup(BASEGAME);

	// if we can't find SerenityJediEngine2027-SP-default.cfg, assume that the paths are
	// busted and error out now, rather than getting an unreadable
	// graphics screen when the font fails to load
	if (FS_ReadFile("SerenityJediEngine2027-SP-default.cfg", nullptr) <= 0) {
		// this might happen when connecting to a pure server not using BASEGAME/pak0.pk3
		// (for instance a TA demo server)
		if (lastValidBase[0]) {
#else
#if defined(_WIN32)
	Com_Memset(fs_temporaryFileNames, 0, sizeof fs_temporaryFileNames);
#endif

	// bk001208 - SafeMode see below, FIXME?
}

/*
================
FS_Restart
================
*/
void FS_Restart(int checksumFeed) {
	FS_LookupCacheEnd();
	// free anything we currently have loaded
	FS_Shutdown(qfalse);

	// set the checksum feed
	fs_checksumFeed = checksumFeed;

	// clear pak references
	FS_ClearPakReferences(0);

	// try to start up normally
	FS_Startup(BASEGAME);

	// if we can't find SerenityJediEngine2027-MP-default.cfg, assume that the paths are
	// busted and error out now, rather than getting an unreadable
	// graphics screen when the font fails to load
	if (FS_ReadFile("SerenityJediEngine2027-MP-default.cfg", nullptr) <= 0) {
		// this might happen when connecting to a pure server not using BASEGAME/pak0.pk3
		// (for instance a TA demo server)
		if (lastValidBase[0]) {
			FS_PureServerSetLoadedPaks("", "");
#endif
			Cvar_Set("fs_basepath", lastValidBase);
			Cvar_Set("fs_game", lastValidGame);
			lastValidBase[0] = '\0';
			lastValidGame[0] = '\0';
#ifdef SP_GAME
			FS_Restart();
			Com_Error(ERR_DROP, "Invalid game folder");
		}
		Com_Error(ERR_FATAL, "Couldn't load SerenityJediEngine2027-SP-default.cfg");
#else
			FS_Restart(checksumFeed);
			Com_Error(ERR_DROP, "Invalid game folder\n");
		}
		Com_Error(ERR_FATAL, "Couldn't load SerenityJediEngine2027-MP-default.cfg");
#endif
	}

	if (Q_stricmp(fs_gamedirvar->string, lastValidGame)) {
		// skip the jaconfig.cfg if "safe" is on the command line
		if (!Com_SafeMode()) {
#ifdef SP_GAME
			Cbuf_AddText("exec " Q3CONFIG_NAME "\n");
#else
			Cbuf_AddText("exec " Q3CONFIG_CFG "\n");
#endif
		}
	}

	Q_strncpyz(lastValidBase, fs_basepath->string, sizeof lastValidBase);
	Q_strncpyz(lastValidGame, fs_gamedirvar->string, sizeof lastValidGame);
}

#ifdef SP_GAME
/*
=================
FS_ConditionalRestart

Restart if necessary
=================
*/
qboolean FS_ConditionalRestart()
{
	if (fs_gamedirvar->modified) {
		FS_Restart();
		return qtrue;
	}
#else
/*
=================
FS_ConditionalRestart
restart if necessary
=================
*/
qboolean FS_ConditionalRestart(int checksumFeed) {
	if (fs_gamedirvar->modified || checksumFeed != fs_checksumFeed) {
		FS_Restart(checksumFeed);
		return qtrue;
	}
#if 0
	if (fs_gamedirvar->modified)
	{
		if (FS_FilenameCompare(lastValidGame, fs_gamedirvar->string) &&
			(*lastValidGame || FS_FilenameCompare(fs_gamedirvar->string, BASEGAME)) &&
			(*fs_gamedirvar->string || FS_FilenameCompare(lastValidGame, BASEGAME)))
		{
			FS_Restart(checksumFeed);
			//Cvar_Restart(qtrue);
			return qtrue;
		}
		else
			fs_gamedirvar->modified = qfalse;
	}

	if (checksumFeed != fs_checksumFeed)
		FS_Restart(checksumFeed);
	else if (fs_numServerPaks && !fs_reordered)
		FS_ReorderPurePaks();
#endif
#endif
	return qfalse;
}

/*
========================================================================================

Handle based file calls for virtual machines

========================================================================================
*/

int		FS_FOpenFileByMode(const char* qpath, fileHandle_t* f, fsMode_t mode) {
	int		r = 0;

	qboolean sync = qfalse;

	switch (mode) {
	case FS_READ:
		r = FS_FOpenFileRead(qpath, f, qtrue);
		break;
	case FS_WRITE:
		*f = FS_FOpenFileWrite(qpath);
		r = 0;
		if (*f == 0) {
			r = -1;
		}
		break;
	case FS_APPEND_SYNC:
		sync = qtrue;
		[[fallthrough]];
	case FS_APPEND:
		*f = FS_FOpenFileAppend(qpath);
		r = 0;
		if (*f == 0) {
			r = -1;
		}
		break;
	default:
		Com_Error(ERR_FATAL, "FSH_FOpenFile: bad mode");
	}

	if (!f) {
		return r;
	}

	if (*f) {
		fsh[*f].fileSize = r;
	}
	fsh[*f].handleSync = sync;

	return r;
}

int		FS_FTell(fileHandle_t f) {
	int pos = 0;
	if (fsh[f].zipFile == qtrue) {
		pos = unztell(fsh[f].handleFiles.file.z);
	}
	else {
		pos = ftell(fsh[f].handleFiles.file.o);
	}
	return pos;
}

void	FS_Flush(fileHandle_t f) {
	fflush(fsh[f].handleFiles.file.o);
}

void FS_FilenameCompletion(const char* dir, const char* ext, qboolean stripExt, callbackFunc_t callback, qboolean allowNonPureFilesOnDisk) {
	int nfiles = 0;

	char** filenames = FS_ListFilteredFiles(dir, ext, nullptr, &nfiles);

	FS_SortFileList(filenames, nfiles);

	// pass all the files to callback (FindMatches)
	for (int i = 0; i < nfiles; i++) {
		char filename[MAX_STRING_CHARS];
		FS_ConvertPath(filenames[i]);
		Q_strncpyz(filename, filenames[i], MAX_STRING_CHARS);

		if (stripExt)
			COM_StripExtension(filename, filename, sizeof filename);

		callback(filename);
	}
	FS_FreeFileList(filenames);
}

const char* FS_GetCurrentGameDir(bool emptybase)
{
	if (fs_gamedirvar->string[0])
		return fs_gamedirvar->string;

	return emptybase ? "" : BASEGAME;
}

#ifndef SP_GAME
#ifdef MACOS_X
bool FS_LoadMachOBundle(const char* name)
{
	int     len;
	void* data;
	fileHandle_t    f;
	char* fn;
	unzFile dll;
	byte* buf;
	char    dllName[MAX_QPATH];
	char* tempName;
	unz_file_info   zfi;

	//read zipped bundle from pk3
	len = FS_ReadFile(name, &data);

	if (len < 1) {
		return false;
	}

	//write temporary file of zipped bundle to e.g. uixxxxxx
	//unique filename to avoid any clashes
	Com_sprintf(dllName, sizeof(dllName), "%sXXXXXX", name);

	tempName = mktemp(dllName);

	f = FS_FOpenFileWrite(dllName);

	if (!f)
	{
		FS_FreeFile(data);
		return false;
	}

	if (FS_Write(data, len, f) < len)
	{
		FS_FreeFile(data);
		return false;
	}

	FS_FCloseFile(f);
	FS_FreeFile(data);

	//unzOpen zipped bundle, find the dylib, and try to write it
	fn = FS_BuildOSPath(fs_homepath->string, fs_gamedir, dllName);

	dll = unzOpen(fn);

	Com_sprintf(dllName, sizeof(dllName), "%s.bundle/Contents/MacOS/%s", name, name);

	if (unzLocateFile(dll, dllName, 0) != UNZ_OK)
	{
		unzClose(dll);
		remove(fn);
		return false;
	}

	unzOpenCurrentFile(dll);

	Com_sprintf(dllName, sizeof(dllName), "%s_pk3" DLL_EXT, name);

	f = FS_FOpenFileWrite(dllName, qfalse);

	if (!f)
	{
		unzCloseCurrentFile(dll);
		unzClose(dll);
		remove(fn);
		return false;
	}

	unzGetCurrentFileInfo(dll, &zfi, NULL, 0, NULL, 0, NULL, 0);

	len = zfi.uncompressed_size;

	buf = (byte*)Z_Malloc(len + 1, TAG_FILESYS, qfalse);

	if (unzReadCurrentFile(dll, buf, len) < len)
	{
		FS_FCloseFile(f);
		unzCloseCurrentFile(dll);
		unzClose(dll);
		return false;
	}

	if (FS_Write(buf, len, f) < len)
	{
		FS_FCloseFile(f);
		unzCloseCurrentFile(dll);
		unzClose(dll);
		return false;
	}

	FS_FCloseFile(f);
	unzCloseCurrentFile(dll);
	unzClose(dll);
	Z_Free(buf);

	//remove temporary zipped bundle
	remove(fn);

	return true;
}
#endif
#endif

qboolean FS_WriteToTemporaryFile(const void* data, size_t dataLength, char** temp_file_path)
{
#ifdef SP_GAME
	// SP doesn't need to do this.
	return qfalse;
}
#else
#if defined(_WIN32)
	DWORD error;
	TCHAR tempPath[MAX_PATH];
	const DWORD tempPathResult = GetTempPath(MAX_PATH, tempPath);
	if (tempPathResult)
	{
		TCHAR tempFileName[MAX_PATH];
		const UINT tempFileNameResult = GetTempFileName(tempPath, "OJK", 0, tempFileName);
		if (tempFileNameResult)
		{
			const HANDLE file = CreateFile(
				tempFileName, GENERIC_WRITE, 0, nullptr,
				CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
			if (file != INVALID_HANDLE_VALUE)
			{
				DWORD bytesWritten = 0;
				if (WriteFile(file, data, dataLength, &bytesWritten, nullptr))
				{
					int deletesRemaining = ARRAY_LEN(fs_temporaryFileNames);

					CloseHandle(file);

					while (deletesRemaining > 0 &&
						fs_temporaryFileNames[fs_temporaryFileWriteIdx][0] != '\0')
					{
						// Delete old temporary file as we need to
						if (DeleteFile(fs_temporaryFileNames[fs_temporaryFileWriteIdx]))
						{
							break;
						}

						error = GetLastError();
						Com_DPrintf("FS_WriteToTemporaryFile failed for '%s'. "
							"Win32 error code: 0x%08x\n",
							fs_temporaryFileNames[fs_temporaryFileWriteIdx],
							error);

						// Failed to delete, possibly because DLL was still in use. This can
						// happen when running a listen server and you continually restart
						// the map. The game DLL is reloaded, but cgame and ui DLLs are not.
						fs_temporaryFileWriteIdx =
							(fs_temporaryFileWriteIdx + 1) % ARRAY_LEN(fs_temporaryFileNames);
						deletesRemaining--;
					}

					// If this happened, then all slots are used and we some how have 8 DLLs
					// loaded at once?!
					assert(deletesRemaining > 0);

					Q_strncpyz(fs_temporaryFileNames[fs_temporaryFileWriteIdx],
						tempFileName, sizeof fs_temporaryFileNames[0]);
					fs_temporaryFileWriteIdx =
						(fs_temporaryFileWriteIdx + 1) % ARRAY_LEN(fs_temporaryFileNames);

					if (temp_file_path)
					{
						const size_t fileNameLen = strlen(tempFileName);
						*temp_file_path = static_cast<char*>(Z_Malloc(fileNameLen + 1, TAG_FILESYS));
						Q_strncpyz(*temp_file_path, tempFileName, fileNameLen + 1);
					}

					return qtrue;
				}
				error = GetLastError();
				Com_DPrintf("FS_WriteToTemporaryFile failed to write '%s'. "
					"Win32 error code: 0x%08x\n",
					tempFileName, error);
			}
			else
			{
				error = GetLastError();
				Com_DPrintf("FS_WriteToTemporaryFile failed to create '%s'. "
					"Win32 error code: 0x%08x\n",
					tempFileName, error);
			}
		}
		else
		{
			error = GetLastError();
			Com_DPrintf("FS_WriteToTemporaryFile failed to generate temporary file name. "
				"Win32 error code: 0x%08x\n", error);
		}
	}
	else
	{
		error = GetLastError();
		Com_DPrintf("FS_WriteToTemporaryFile failed to get temporary file folder. "
			"Win32 error code: 0x%08x\n", error);
	}
#endif

	return qfalse;
}
#endif
