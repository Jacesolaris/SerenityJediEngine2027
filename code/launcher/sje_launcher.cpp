/*
===========================================================================
SerenityJediEngine2027 launcher
===========================================================================

A window like the Jedi Academy launcher, in the SerenityJediEngine blue: SINGLEPLAYER, MULTIPLAYER, SETTINGS and EXIT,
with UPDATES / MODDB / YOUTUBE below the version at the bottom left.
- MULTIPLAYER opens its own list: START MULTIPLAYER, SET UP A SERVER and BACK. SET UP A SERVER (2026-12-05) is a
  panel like SETTINGS: the game type (a preset per game type, Launcher-<type>-Server.cfg in the mod's pk3s), the
  server's name, message, passwords, LAN / internet, players, bots and limits. Its START SERVER writes
  Launcher-Host.cfg (the preset, then the host's choices, then the first map) into the Documents mod folder and runs
  "Launcher-Server.bat" in its own console window. The bat is built into the launcher (texts/Launcher-Server.bat,
  written to %TEMP% and run from the game folder), so players do not see it. The launcher stays open (so the game can
  be started next, to join the server).
- SETTINGS: graphic mode, display, resolution and controller (written into the game's configs and passed as "+set"
  values on the command line), the launcher's music and its update check, and the installation check.
- UPDATES: this build's date against the newest download on the SerenityJediEngine ModDB page (read in the background
  when the launcher starts, if switched on in SETTINGS); opens the downloads page. A dot on UPDATES when ModDB has a
  newer download that hasn't been looked at yet.
- INSTALLATION CHECK: the SerenityJediEngine2027 mod folder against texts/AllowedFiles.txt (built into the exe): every
  file and folder listed there must be there, and nothing else may be (Windows' desktop.ini / Thumbs.db are ignored,
  and z_zzzz_zz_Claude_Edits.pk3 may be there or not).
  In a RELEASE build of the launcher (NDEBUG, as the game's Sys_RequireLauncher) SINGLEPLAYER, START MULTIPLAYER and
  START SERVER only start when the check passes: otherwise the INSTALLATION CHECK page shows what is extra or missing
  and the player must fix the folder first. Debug builds show the check but always start.
It starts SerenityJediEngine2027-SP.x86_64.exe or SerenityJediEngine2027-MP.x86_64.exe from its own folder and then
closes. The options are remembered in SerenityJediEngine2027-Launcher.ini in
Documents\STARWARS SerenityJediEngine\SerenityJediEngine2027, next to the game's own configs and saves.

The background (the SP main menu art), the menu sound and the main menu music are built into the exe, see
sje_launcher.rc. The music loops while the launcher is open; the speaker button next to minimise (or SETTINGS) switches
it off (remembered in the ini).
*/

#include <algorithm> // before gdiplus.h: with NOMINMAX its headers use std::min / std::max
#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <mmsystem.h>
#include <winhttp.h>

#include <array>
#include <cstdio>
#include <cstring>
#include <cwctype>
#include <ctime>
#include <memory>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "resource.h"
#include "../../shared/rd-rend2/rend_name.h"
#include "win32/AutoVersion.h"

namespace
{
	constexpr int kWidth = 1088;
	constexpr int kHeight = 607;

	constexpr int kButtonCount = 4;
	constexpr int kButtonW = 320;
	constexpr int kButtonH = 36;
	constexpr int kButtonGap = 8;
	constexpr int kButtonTop = 398;

	// what is under the mouse: the menu list's buttons are 0.., the rest these
	constexpr int kHitNone = -1;
	constexpr int kHitMinimise = 100;
	constexpr int kHitClose = 101;
	constexpr int kHitMusic = 102;
	constexpr int kHitUpdates = 110;     // the links at the bottom left
	constexpr int kHitModdb = 111;
	constexpr int kHitYoutube = 112;
	constexpr int kHitBack = 120;        // the panels' buttons
	constexpr int kHitRendPerf = 130;    // SETTINGS
	constexpr int kHitRendQuality = 131;
	constexpr int kHitRendCinematic = 140;
	constexpr int kHitFullscreen = 132;
	constexpr int kHitWindowed = 133;
	constexpr int kHitResPrev = 134;
	constexpr int kHitResNext = 135;
	constexpr int kHitController = 136;
	constexpr int kHitMusicSwitch = 137;
	constexpr int kHitUpdateSwitch = 138;
	constexpr int kHitOpenCheck = 139;
	constexpr int kHitDownloads = 150;   // UPDATES
	constexpr int kHitCheckModdb = 151;
	constexpr int kHitCheckAgain = 160;  // INSTALLATION CHECK
	constexpr int kHitOpenFolder = 161;
	constexpr int kHitStartPending = 162;
	constexpr int kHitList = 163;        // the list (wheel)
	constexpr int kHitSrvField = 170;    // SET UP A SERVER: the text fields are 170..174 (ServerField)
	constexpr int kHitSrvLan = 180;
	constexpr int kHitSrvNet = 181;
	constexpr int kHitSrvMaxPrev = 182;  // the < of an arrow pair; its > is the next number
	constexpr int kHitSrvTypePrev = 184;
	constexpr int kHitSrvBotsPrev = 186;
	constexpr int kHitSrvTimePrev = 188;
	constexpr int kHitSrvScorePrev = 190;
	constexpr int kHitSrvFfPrev = 192;
	constexpr int kHitSrvDefaults = 194;
	constexpr int kHitSrvStart = 195;
	constexpr int kHitSrvNpcOff = 196;   // MISSIONS: ALLOW NPCS
	constexpr int kHitSrvNpcOn = 197;
	constexpr int kHitSrvStoryGearOff = 202; // MISSIONS: automatic JKO story gear
	constexpr int kHitSrvStoryGearOn = 203;
	constexpr int kHitSrvMapPrev = 198;  // FIRST MAP: < >, the name (opens the list), anywhere else closes the list
	constexpr int kHitSrvMapOpen = 200;
	constexpr int kHitSrvMapClose = 201;
	constexpr int kHitSrvMapRow = 400;   // a row of the open list: 400 + its index (0 = the preset's map cycle)

	// background music: MCI plays the MP3 (from a temp file), PlaySound the menu sound alongside
	const wchar_t* const kMusicAlias = L"sje_launcher_music";
	constexpr int kMusicVolume = 600; // 0..1000

	const wchar_t* const kSPExe = L"SerenityJediEngine2027-SP.x86_64.exe";
	const wchar_t* const kMPExe = L"SerenityJediEngine2027-MP.x86_64.exe";
	const wchar_t* const kDedExe = L"SerenityJediEngine2027-DED.x86_64.exe";
	const wchar_t* const kIniName = L"SerenityJediEngine2027-Launcher.ini";
	// the mod folder (fs_game) next to the exes
	const wchar_t* const kModFolder = L"SerenityJediEngine2027";
	// the dedicated server batch file: built into the launcher (IDR_SERVER_BAT), written to %TEMP% under this name and
	// run from the game folder
	const wchar_t* const kServerBat = L"Launcher-Server.bat";
	// Release builds of the game only start when this is set on their process (shared/sys/sys_main.cpp
	// Sys_RequireLauncher: SJE_LAUNCHER_ENV / SJE_LAUNCHER_TOKEN); keep the two the same.
	const wchar_t* const kLauncherEnv = L"SJE_LAUNCHER";
	const wchar_t* const kLauncherToken = L"sje-launcher-4b8e2d6a";
	// the game's home folder in Documents, with its configs and saves (Sys_DefaultHomePath: "STARWARS SerenityJediEngine\"
	// + HOMEPATH_NAME_WIN)
	const wchar_t* const kHomeParent = L"STARWARS SerenityJediEngine";
	const wchar_t* const kHomeFolder = L"SerenityJediEngine2027";

	// the links
	const wchar_t* const kModdbHost = L"www.moddb.com";
	const wchar_t* const kModdbDownloadsPath = L"/mods/serenityjediengine-20/downloads";
	const wchar_t* const kModdbUrl = L"https://www.moddb.com/mods/serenityjediengine-20";
	const wchar_t* const kDownloadsUrl = L"https://www.moddb.com/mods/serenityjediengine-20/downloads";
	const wchar_t* const kYoutubeUrl = L"https://www.youtube.com/@jacesoloaris3404/videos";

	// the installation check is enforced by release builds only (as the game's Sys_RequireLauncher)
#if defined(NDEBUG) && !defined(_DEBUG)
	constexpr bool kEnforceCheck = true;
#else
	constexpr bool kEnforceCheck = false;
#endif

	// worker threads post these to the window
	constexpr UINT kMsgModdbDone = WM_APP + 1; // lparam: ModdbResult* (the window deletes it)

	// SJE colours: the blue of the menu art and the icons
	const Gdiplus::Color kTextColor(255, 177, 194, 220);  // the main menu's button text (.695 .760 .861)
	const Gdiplus::Color kTextLit(255, 235, 245, 255);
	const Gdiplus::Color kEdgeColor(150, 70, 130, 200);
	const Gdiplus::Color kEdgeLit(235, 120, 200, 255);
	const Gdiplus::Color kGlow(45, 80, 170, 255);
	const Gdiplus::Color kBodyText(255, 200, 212, 230);   // the panels' text
	const Gdiplus::Color kDimText(255, 128, 146, 172);
	const Gdiplus::Color kBlue(255, 70, 150, 235);        // on, chosen, OK
	const Gdiplus::Color kAmber(255, 235, 170, 70);       // missing, a newer update
	const Gdiplus::Color kRed(255, 235, 85, 75);          // extra, can't start

	enum class Page { Main, Settings, Multiplayer, Updates, Install, Server };

	// the game's config files (in the mod folder of the Documents home, else of the install folder)
	const wchar_t* const kSPConfig = L"SerenityJediEngine2027-SP.cfg";
	const wchar_t* const kMPConfig = L"SerenityJediEngine2027-MP.cfg";

	// resolutions SETTINGS steps through (0 x 0 = the desktop resolution, r_mode -2)
	struct Resolution
	{
		int width;
		int height;
	};
	const Resolution kResolutions[] = { { 0, 0 },{ 1280, 720 },{ 1366, 768 },{ 1600, 900 },{ 1920, 1080 },{ 2560, 1440 },
		{ 3840, 2160 } };
	// the engine's fixed r_mode list (shared/sdl/sdl_window.cpp r_vidModes, r_mode 0..20)
	const Resolution kRModes[] = { { 320, 240 },{ 400, 300 },{ 512, 384 },{ 640, 480 },{ 800, 600 },{ 856, 480 },
		{ 960, 720 },{ 1024, 768 },{ 1152, 864 },{ 1280, 720 },{ 1280, 1024 },{ 1366, 768 },{ 1440, 900 },
		{ 1600, 900 },{ 1600, 1200 },{ 1680, 1050 },{ 1920, 1080 },{ 2048, 1536 },{ 2400, 600 },{ 2560, 1440 },
		{ 3840, 2160 } };

	struct Settings
	{
		int renderer = 1; // 0 Performance (vanilla), 1 Quality (rend2, the default, DH 2026-11-15), 2 Cinematic (rend_name.h)
		bool windowed = true; // (2026-12-23, Jace) the desktop's size in a window
		bool controller = true;     // in_joystick: gamepad / joystick input (the game default is on)
		bool music = true;          // launcher background music (speaker button)
		bool check_updates = true;  // read the ModDB downloads page when the launcher starts
		Resolution resolution = { 0, 0 }; // { 0, 0 } = desktop
	};

	// SET UP A SERVER's choices (the ini's [Server]); -1: what the game type's preset says
	struct ServerOptions
	{
		std::wstring hostname = L"SerenityJediEngine2027";
		std::wstring motd;           // empty = the preset's
		std::wstring password;       // g_password: empty = anyone can join
		std::wstring admin_password; // g_adminpassword: empty = no admin login
		std::wstring map;            // empty = the preset's map cycle
		int gametype = 0;            // which of kServerGametypes (its preset sets g_gametype)
		bool internet = true;        // dedicated 2 (listed on the master servers), else 1 (LAN)
		int max_players = 16;
		int bots = -1;
		int time_limit = -1;
		int score_limit = -1;
		int friendly_fire = -1;      // -1 preset, 0 off, 1 on
		bool allow_npc = true;       // Missions: g_allowNPC 1 every NPC of the level, 0 only the NPCs the mission needs
		bool story_gear_auto = false; // Missions: g_missionStoryGearAuto
	};

	// the installation check
	enum class Problem { Extra, Missing };
	struct CheckItem
	{
		Problem problem;
		std::wstring path;   // relative to the mod folder; a folder ends with "\"
	};
	struct CheckResult
	{
		bool done = false;
		bool no_folder = false;    // no SerenityJediEngine2027 folder next to the launcher
		bool no_list = false;      // the list is missing from the exe (a broken build)
		int allowed = 0;           // files on the list
		std::vector<CheckItem> items;
		bool Ok() const { return done && !no_folder && !no_list && items.empty(); }
	};

	// the newest download on ModDB
	struct ModdbResult
	{
		bool ok = false;
		std::wstring title;
		std::wstring date;  // YYYY-MM-DD
	};

	// a clickable region of the last frame
	struct HotRegion
	{
		RECT rect;
		int id;
	};

	struct Launcher
	{
		HINSTANCE instance = nullptr;
		HWND hwnd = nullptr;
		std::wstring folder; // where the launcher (and the game exes) are
		Settings settings;
		ServerOptions server;  // SET UP A SERVER
		int server_focus = -1; // its text field being typed in (ServerField), -1 none
		Page page = Page::Main;
		int hover = kHitNone;
		int pressed = kHitNone;
		bool tracking_mouse = false;
		std::vector<HotRegion> hot;

		std::wstring music_file; // the music written to %TEMP% for MCI
		bool music_open = false;

		std::unique_ptr<Gdiplus::Bitmap> background;

		// the installation check, and what to start once it passes (0 none, 1 SP, 2 MP, 3 the server)
		CheckResult check;
		int pending_start = 0;
		int list_scroll = 0;
		bool map_open = false; // SET UP A SERVER: the First map list is open
		int map_scroll = 0;

		// updates
		bool moddb_running = false;
		bool moddb_done = false;
		ModdbResult moddb;
		std::wstring seen_update; // the ModDB date looked at on UPDATES (no dot for it any more)
	};

	Launcher g_launcher;

	// ------------------------------------------------------------------------------------------
	// Resources
	// ------------------------------------------------------------------------------------------

	// The bytes of an RCDATA resource of the exe (valid while the program runs).
	bool GetResourceBytes(const int id, const void** bytes, DWORD* size)
	{
		const HRSRC res = FindResourceW(g_launcher.instance, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10)); // RT_RCDATA
		const HGLOBAL data = res ? LoadResource(g_launcher.instance, res) : nullptr;
		*bytes = data ? LockResource(data) : nullptr;
		*size = res ? SizeofResource(g_launcher.instance, res) : 0;
		return *bytes && *size;
	}

	// MCI can only play music from a file: writes the resource to %TEMP%\<name>. Empty string on failure.
	std::wstring WriteResourceToTemp(const int id, const wchar_t* name)
	{
		const void* bytes;
		DWORD size;
		wchar_t temp[MAX_PATH] = {};
		if (!GetResourceBytes(id, &bytes, &size) || !GetTempPathW(MAX_PATH, temp))
		{
			return {};
		}
		const std::wstring file = std::wstring(temp) + name;
		const HANDLE h = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, nullptr);
		if (h == INVALID_HANDLE_VALUE)
		{
			return {};
		}
		DWORD written = 0;
		const bool ok = WriteFile(h, bytes, size, &written, nullptr) && written == size;
		CloseHandle(h);
		if (!ok)
		{
			DeleteFileW(file.c_str());
			return {};
		}
		return file;
	}

	bool OpenMp3(const std::wstring& file, const wchar_t* alias)
	{
		const std::wstring open = L"open \"" + file + L"\" type mpegvideo alias " + alias;
		return mciSendStringW(open.c_str(), nullptr, 0, nullptr) == 0;
	}

	void CloseMp3(const wchar_t* alias)
	{
		const std::wstring close = std::wstring(L"close ") + alias;
		mciSendStringW(close.c_str(), nullptr, 0, nullptr);
	}

	void DeleteTempFile(std::wstring& file)
	{
		if (!file.empty())
		{
			DeleteFileW(file.c_str());
			file.clear();
		}
	}

	// ------------------------------------------------------------------------------------------
	// Sound
	// ------------------------------------------------------------------------------------------

	// The menu sound (hover, click and back, like the game's menus): a new one cuts off the one still
	// playing. wait: play it to the end first (for a click right before the launcher closes).
	void PlaySfx(const bool wait = false)
	{
		const void* bytes;
		DWORD size;
		if (GetResourceBytes(IDR_SND_MENU, &bytes, &size))
		{
			PlaySoundW(static_cast<LPCWSTR>(bytes), nullptr, SND_MEMORY | SND_NODEFAULT | (wait ? SND_SYNC : SND_ASYNC));
		}
	}

	// The music loops: when a play finishes, MCI sends MM_MCINOTIFY to the window, which starts it
	// again (see WndProc).
	void PlayMusicFromStart(const HWND hwnd)
	{
		const std::wstring cmd = std::wstring(L"play ") + kMusicAlias + L" from 0 notify";
		mciSendStringW(cmd.c_str(), nullptr, 0, hwnd);
	}

	void StartMusic(const HWND hwnd)
	{
		if (g_launcher.music_open || !g_launcher.settings.music)
		{
			return;
		}
		if (g_launcher.music_file.empty())
		{
			g_launcher.music_file = WriteResourceToTemp(IDR_MUSIC, L"SerenityJediEngine2027-Launcher-music.mp3");
		}
		if (g_launcher.music_file.empty() || !OpenMp3(g_launcher.music_file, kMusicAlias))
		{
			return; // no MP3 playback on this PC: just no music
		}
		g_launcher.music_open = true;
		const std::wstring volume = std::wstring(L"setaudio ") + kMusicAlias + L" volume to " + std::to_wstring(kMusicVolume);
		mciSendStringW(volume.c_str(), nullptr, 0, nullptr);
		PlayMusicFromStart(hwnd);
	}

	void StopMusic()
	{
		if (g_launcher.music_open)
		{
			CloseMp3(kMusicAlias);
			g_launcher.music_open = false;
		}
	}

	// ------------------------------------------------------------------------------------------
	// Art
	// ------------------------------------------------------------------------------------------

	// Loads a PNG from the exe's RCDATA resources.
	std::unique_ptr<Gdiplus::Bitmap> LoadPng(const int id)
	{
		const void* bytes;
		DWORD size;
		if (!GetResourceBytes(id, &bytes, &size))
		{
			return nullptr;
		}
		IStream* stream = SHCreateMemStream(static_cast<const BYTE*>(bytes), size);
		if (!stream)
		{
			return nullptr;
		}
		// the bitmap reads from the stream while it lives: copy it so the stream can go
		std::unique_ptr<Gdiplus::Bitmap> from_stream(Gdiplus::Bitmap::FromStream(stream));
		std::unique_ptr<Gdiplus::Bitmap> copy;
		if (from_stream && from_stream->GetLastStatus() == Gdiplus::Ok)
		{
			copy.reset(from_stream->Clone(0, 0, from_stream->GetWidth(), from_stream->GetHeight(), PixelFormat32bppARGB));
		}
		from_stream.reset();
		stream->Release();
		return copy;
	}

	// The background at the window's size: scaled once here, as every redraw (each button the mouse passes) starts with it.
	std::unique_ptr<Gdiplus::Bitmap> LoadBackground()
	{
		const std::unique_ptr<Gdiplus::Bitmap> image = LoadPng(IDR_BG);
		if (!image)
		{
			return nullptr;
		}
		auto scaled = std::make_unique<Gdiplus::Bitmap>(kWidth, kHeight, PixelFormat32bppARGB);
		Gdiplus::Graphics g(scaled.get());
		g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
		g.DrawImage(image.get(), 0, 0, kWidth, kHeight);
		return scaled;
	}

	// ------------------------------------------------------------------------------------------
	// Settings (SerenityJediEngine2027-Launcher.ini in Documents\STARWARS SerenityJediEngine\SerenityJediEngine2027,
	// with the game's configs and saves: a game installed under Program Files can't write next to its exe)
	// ------------------------------------------------------------------------------------------

	std::wstring IniPath()
	{
		static std::wstring path;
		if (path.empty())
		{
			wchar_t docs[MAX_PATH] = {};
			if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_PERSONAL, nullptr, 0, docs)))
			{
				std::wstring dir = std::wstring(docs) + L"\\" + kHomeParent;
				CreateDirectoryW(dir.c_str(), nullptr);
				dir += L"\\" + std::wstring(kHomeFolder);
				CreateDirectoryW(dir.c_str(), nullptr);
				path = dir + L"\\" + kIniName;

				// the first time, take over the options from where older launchers kept them: My Games, or next to
				// the launcher
				const std::wstring old_inis[] = {
					std::wstring(docs) + L"\\My Games\\" + kHomeFolder + L"\\" + kIniName,
					g_launcher.folder + L"\\" + kIniName };
				for (const std::wstring& old_ini : old_inis)
				{
					if (!PathFileExistsW(path.c_str()) && PathFileExistsW(old_ini.c_str()))
					{
						CopyFileW(old_ini.c_str(), path.c_str(), TRUE);
					}
				}
			}
			else
			{
				path = g_launcher.folder + L"\\" + kIniName; // no Documents folder: next to the launcher
			}
		}
		return path;
	}

	void LoadGameConfig(); // below, with the other game config code

	void LoadServerOptions(); // with SET UP A SERVER

	void LoadSettings()
	{
		const std::wstring ini = IniPath();
		g_launcher.settings.renderer = std::clamp(static_cast<int>(GetPrivateProfileIntW(L"Options", L"Rend2", 1, ini.c_str())), 0, 2); // 0 and 1 as in older versions
		g_launcher.settings.windowed = GetPrivateProfileIntW(L"Options", L"Windowed", 1, ini.c_str()) != 0;
		g_launcher.settings.controller = GetPrivateProfileIntW(L"Options", L"Controller", 1, ini.c_str()) != 0;
		g_launcher.settings.music = GetPrivateProfileIntW(L"Options", L"Music", 1, ini.c_str()) != 0;
		g_launcher.settings.check_updates = GetPrivateProfileIntW(L"Options", L"CheckUpdates", 1, ini.c_str()) != 0;
		wchar_t seen[64] = {};
		GetPrivateProfileStringW(L"Updates", L"Seen", L"", seen, 64, ini.c_str());
		g_launcher.seen_update = seen;
		LoadGameConfig(); // renderer, display, resolution: what the game's config says
		LoadServerOptions();
	}

	void SaveSettings()
	{
		const std::wstring ini = IniPath();
		WritePrivateProfileStringW(L"Options", L"Rend2", std::to_wstring(g_launcher.settings.renderer).c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Options", L"Windowed", g_launcher.settings.windowed ? L"1" : L"0", ini.c_str());
		WritePrivateProfileStringW(L"Options", L"Controller", g_launcher.settings.controller ? L"1" : L"0", ini.c_str());
		WritePrivateProfileStringW(L"Options", L"Music", g_launcher.settings.music ? L"1" : L"0", ini.c_str());
		WritePrivateProfileStringW(L"Options", L"CheckUpdates", g_launcher.settings.check_updates ? L"1" : L"0", ini.c_str());
		WritePrivateProfileStringW(L"Updates", L"Seen", g_launcher.seen_update.c_str(), ini.c_str());
	}

	// ------------------------------------------------------------------------------------------
	// The game's own configs: renderer, display and resolution are read from the config the game uses (the one in
	// Documents\STARWARS SerenityJediEngine\SerenityJediEngine2027\SerenityJediEngine2027 when it exists, else the one in
	// the install's SerenityJediEngine2027 folder) and written back into both the SP and the MP config: only those
	// "seta" lines are replaced (or added), every other line stays as it was.
	// ------------------------------------------------------------------------------------------

	std::wstring HomeModFolder()
	{
		wchar_t docs[MAX_PATH] = {};
		if (FAILED(SHGetFolderPathW(nullptr, CSIDL_PERSONAL, nullptr, 0, docs)))
		{
			return L"";
		}
		return std::wstring(docs) + L"\\" + kHomeParent + L"\\" + kHomeFolder + L"\\" + kModFolder;
	}

	// the config file of SP or MP: Documents first, then the install folder; when neither exists, the Documents one
	// (written on save; the game reads it when it starts)
	std::wstring ConfigPath(const bool multiplayer)
	{
		const wchar_t* const name = multiplayer ? kMPConfig : kSPConfig;
		const std::wstring home_dir = HomeModFolder();
		const std::wstring home = home_dir.empty() ? L"" : home_dir + L"\\" + name;
		const std::wstring install = g_launcher.folder + L"\\" + kModFolder + L"\\" + name;
		if (!home.empty() && PathFileExistsW(home.c_str()))
		{
			return home;
		}
		if (PathFileExistsW(install.c_str()))
		{
			return install;
		}
		return home.empty() ? install : home;
	}

	std::vector<std::string> ReadLines(const std::wstring& path)
	{
		std::vector<std::string> lines;
		FILE* f = nullptr;
		if (_wfopen_s(&f, path.c_str(), L"rb") != 0 || !f)
		{
			return lines;
		}
		std::string text;
		char buf[4096];
		size_t n;
		while ((n = fread(buf, 1, sizeof buf, f)) > 0)
		{
			text.append(buf, n);
		}
		fclose(f);
		size_t start = 0;
		while (start < text.size())
		{
			size_t end = text.find('\n', start);
			if (end == std::string::npos)
			{
				end = text.size();
			}
			std::string line = text.substr(start, end - start);
			if (!line.empty() && line.back() == '\r')
			{
				line.pop_back();
			}
			lines.push_back(line);
			start = end + 1;
		}
		return lines;
	}

	// the cvar name of a "seta name value" / "set name value" line, else ""
	std::string CfgLineCvar(const std::string& line, std::string* value)
	{
		size_t i = line.find_first_not_of(" \t");
		if (i == std::string::npos)
		{
			return "";
		}
		size_t word_end = line.find_first_of(" \t", i);
		if (word_end == std::string::npos)
		{
			return "";
		}
		const std::string cmd = line.substr(i, word_end - i);
		if (_stricmp(cmd.c_str(), "seta") && _stricmp(cmd.c_str(), "set"))
		{
			return "";
		}
		i = line.find_first_not_of(" \t", word_end);
		if (i == std::string::npos)
		{
			return "";
		}
		word_end = line.find_first_of(" \t", i);
		const std::string name = line.substr(i, word_end == std::string::npos ? std::string::npos : word_end - i);
		if (value)
		{
			value->clear();
			if (word_end != std::string::npos)
			{
				std::string v = line.substr(line.find_first_not_of(" \t", word_end) == std::string::npos ? line.size()
					: line.find_first_not_of(" \t", word_end));
				if (v.size() >= 2 && v.front() == '"')
				{
					const size_t close = v.find('"', 1);
					v = v.substr(1, close == std::string::npos ? std::string::npos : close - 1);
				}
				*value = v;
			}
		}
		return name;
	}

	bool ReadCfgValue(const std::vector<std::string>& lines, const char* cvar, std::string& value)
	{
		bool found = false;
		for (const std::string& line : lines)
		{
			std::string v;
			if (!_stricmp(CfgLineCvar(line, &v).c_str(), cvar))
			{
				value = v; // the last one wins, as when the game execs it
				found = true;
			}
		}
		return found;
	}

	// replaces the lines of these cvars (or adds them at the end); the rest of the file is kept as it was
	void WriteCfgValues(const std::wstring& path, const std::vector<std::pair<std::string, std::string>>& values)
	{
		std::vector<std::string> lines = ReadLines(path);
		for (const auto& kv : values)
		{
			const std::string line = "seta " + kv.first + " \"" + kv.second + "\"";
			bool replaced = false;
			for (std::string& l : lines)
			{
				if (!_stricmp(CfgLineCvar(l, nullptr).c_str(), kv.first.c_str()))
				{
					l = line;
					replaced = true;
				}
			}
			if (!replaced)
			{
				// keep a last empty line (the file's final newline) last
				if (!lines.empty() && lines.back().empty())
				{
					lines.insert(lines.end() - 1, line);
				}
				else
				{
					lines.push_back(line);
				}
			}
		}
		const size_t slash = path.find_last_of(L"\\/");
		if (slash != std::wstring::npos)
		{
			SHCreateDirectoryExW(nullptr, path.substr(0, slash).c_str(), nullptr);
		}
		FILE* f = nullptr;
		if (_wfopen_s(&f, path.c_str(), L"wb") != 0 || !f)
		{
			return;
		}
		for (size_t i = 0; i < lines.size(); i++)
		{
			fputs(lines[i].c_str(), f);
			if (i + 1 < lines.size() || !lines[i].empty())
			{
				fputs("\r\n", f);
			}
		}
		fclose(f);
	}

	// renderer, display and resolution from the game's config (MP's, else SP's); keeps the launcher's values when
	// there is no config yet
	void LoadGameConfig()
	{
		Settings& s = g_launcher.settings;
		std::vector<std::string> lines = ReadLines(ConfigPath(true));
		if (lines.empty())
		{
			lines = ReadLines(ConfigPath(false));
		}
		if (lines.empty())
		{
			return;
		}
		std::string v;
		if (ReadCfgValue(lines, "cl_renderer", v))
		{
			s.renderer = v.find(REND_LOOK_NAME) != std::string::npos ? 2 : v.find("rend2") != std::string::npos ? 1 : 0;
		}
		if (ReadCfgValue(lines, "r_fullscreen", v))
		{
			s.windowed = atoi(v.c_str()) == 0;
		}
		if (ReadCfgValue(lines, "r_mode", v))
		{
			const int mode = atoi(v.c_str());
			if (mode == -1)
			{
				std::string w, h;
				ReadCfgValue(lines, "r_customwidth", w);
				ReadCfgValue(lines, "r_customheight", h);
				s.resolution = { atoi(w.c_str()), atoi(h.c_str()) };
			}
			else if (mode >= 0 && mode < static_cast<int>(sizeof kRModes / sizeof kRModes[0]))
			{
				s.resolution = kRModes[mode];
			}
			else
			{
				s.resolution = { 0, 0 };
			}
			if (s.resolution.width <= 0 || s.resolution.height <= 0)
			{
				s.resolution = { 0, 0 };
			}
		}
	}

	const char* RendererName(const int renderer, const bool multiplayer)
	{
		static const char* const names[2][3] = {
			{ "SerenityJediEngine2027-rdsp", "SerenityJediEngine2027-rdsp-rend2", "SerenityJediEngine2027-rdsp-" REND_LOOK_NAME },
			{ "SerenityJediEngine2027-rdmp", "SerenityJediEngine2027-rdmp-rend2", "SerenityJediEngine2027-rdmp-" REND_LOOK_NAME } };
		return names[multiplayer ? 1 : 0][renderer];
	}

	// the cvars the OPTIONS page sets, for the SP or the MP config / command line
	std::vector<std::pair<std::string, std::string>> GameConfigValues(const bool multiplayer)
	{
		const Settings& s = g_launcher.settings;
		std::vector<std::pair<std::string, std::string>> values = {
			{ "cl_renderer", RendererName(s.renderer, multiplayer) },
			{ "com_rend2", s.renderer ? "1" : "0" },
			{ "r_fullscreen", s.windowed ? "0" : "1" } };
		if (s.resolution.width > 0)
		{
			values.push_back({ "r_mode", "-1" });
			values.push_back({ "r_customwidth", std::to_string(s.resolution.width) });
			values.push_back({ "r_customheight", std::to_string(s.resolution.height) });
		}
		else
		{
			values.push_back({ "r_mode", "-2" });
		}
		return values;
	}

	void SaveGameConfig()
	{
		WriteCfgValues(ConfigPath(false), GameConfigValues(false));
		WriteCfgValues(ConfigPath(true), GameConfigValues(true));
	}

	// the next resolution of the list (from a resolution that is not in it: the first)
	void NextResolution()
	{
		Settings& s = g_launcher.settings;
		const int count = static_cast<int>(sizeof kResolutions / sizeof kResolutions[0]);
		int next = 0;
		for (int i = 0; i < count; i++)
		{
			if (kResolutions[i].width == s.resolution.width && kResolutions[i].height == s.resolution.height)
			{
				next = (i + 1) % count;
				break;
			}
		}
		s.resolution = kResolutions[next];
	}

	// the one before (from a resolution that is not in the list: the last)
	void PreviousResolution()
	{
		Settings& s = g_launcher.settings;
		const int count = static_cast<int>(sizeof kResolutions / sizeof kResolutions[0]);
		int previous = count - 1;
		for (int i = 0; i < count; i++)
		{
			if (kResolutions[i].width == s.resolution.width && kResolutions[i].height == s.resolution.height)
			{
				previous = (i + count - 1) % count;
				break;
			}
		}
		s.resolution = kResolutions[previous];
	}

	// ------------------------------------------------------------------------------------------
	// Text helpers
	// ------------------------------------------------------------------------------------------

	std::wstring FromUtf8(const std::string& text)
	{
		if (text.empty())
		{
			return {};
		}
		const int n = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
		std::wstring out(n, L'\0');
		MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), &out[0], n);
		return out;
	}

	std::wstring Lower(std::wstring text)
	{
		for (wchar_t& c : text)
		{
			c = static_cast<wchar_t>(towlower(c));
		}
		return text;
	}

	std::wstring Trim(const std::wstring& text)
	{
		const size_t a = text.find_first_not_of(L" \t\r\n");
		if (a == std::wstring::npos)
		{
			return {};
		}
		const size_t b = text.find_last_not_of(L" \t\r\n");
		return text.substr(a, b - a + 1);
	}

	// days since 1970-01-01 of a date (proleptic Gregorian)
	long long DaysFromCivil(int y, const int m, const int d)
	{
		y -= m <= 2;
		const long long era = (y >= 0 ? y : static_cast<long long>(y) - 399) / 400;
		const unsigned yoe = static_cast<unsigned>(y - era * 400);
		const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
		const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
		return era * 146097 + static_cast<long long>(doe) - 719468;
	}

	// "YYYY-MM-DD" -> days, -1 when it isn't one
	long long DateDays(const std::wstring& date)
	{
		int y = 0, m = 0, d = 0;
		if (swscanf_s(date.c_str(), L"%d-%d-%d", &y, &m, &d) != 3 || m < 1 || m > 12 || d < 1 || d > 31)
		{
			return -1;
		}
		return DaysFromCivil(y, m, d);
	}

	// "5 November 2026"
	std::wstring DateText(const std::wstring& date)
	{
		static const wchar_t* const months[] = { L"January", L"February", L"March", L"April", L"May", L"June", L"July",
			L"August", L"September", L"October", L"November", L"December" };
		int y = 0, m = 0, d = 0;
		if (swscanf_s(date.c_str(), L"%d-%d-%d", &y, &m, &d) != 3 || m < 1 || m > 12)
		{
			return date;
		}
		return std::to_wstring(d) + L" " + months[m - 1] + L" " + std::to_wstring(y);
	}

	// the build's date (win32/AutoVersion.h VERSION_STRING "Day-05,Month-11,Year-26,BuildNum-05") as YYYY-MM-DD, and
	// its build number
	std::wstring BuildDate(int* build = nullptr)
	{
		int d = 0, m = 0, y = 0, b = 0;
		if (sscanf_s(VERSION_STRING, "Day-%d,Month-%d,Year-%d,BuildNum-%d", &d, &m, &y, &b) < 3)
		{
			return {};
		}
		if (build)
		{
			*build = b;
		}
		wchar_t text[16];
		swprintf_s(text, L"%04d-%02d-%02d", y < 100 ? 2000 + y : y, m, d);
		return text;
	}

	// ------------------------------------------------------------------------------------------
	// The installation check: the mod folder against texts/AllowedFiles.txt
	// ------------------------------------------------------------------------------------------

	std::wstring ModFolderPath()
	{
		return g_launcher.folder + L"\\" + kModFolder;
	}

	// the list built into the exe: lower-case key -> the path as written
	bool LoadAllowedList(std::vector<std::pair<std::wstring, std::wstring>>& list)
	{
		const void* bytes;
		DWORD size;
		if (!GetResourceBytes(IDR_ALLOWED_FILES, &bytes, &size))
		{
			return false;
		}
		std::string text(static_cast<const char*>(bytes), size);
		if (text.size() >= 3 && text.compare(0, 3, "\xEF\xBB\xBF") == 0)
		{
			text.erase(0, 3); // UTF-8 BOM
		}
		const std::wstring all = FromUtf8(text);
		size_t start = 0;
		while (start <= all.size())
		{
			size_t end = all.find(L'\n', start);
			if (end == std::wstring::npos)
			{
				end = all.size();
			}
			std::wstring line = Trim(all.substr(start, end - start));
			start = end + 1;
			if (line.empty() || line[0] == L'#')
			{
				continue;
			}
			std::replace(line.begin(), line.end(), L'/', L'\\');
			while (!line.empty() && line[0] == L'\\')
			{
				line.erase(0, 1);
			}
			list.emplace_back(Lower(line), line);
		}
		return !list.empty();
	}

	// files Windows puts in folders by itself
	bool IgnoredFile(const std::wstring& name)
	{
		const std::wstring lower = Lower(name);
		return lower == L"desktop.ini" || lower == L"thumbs.db";
	}

	// files the mod folder may have but doesn't need (top level only, never reported as extra or missing):
	// z_zzzz_zz_Claude_Edits.pk3 (Jace 2026-11-17)
	bool OptionalModFile(const std::wstring& rel, const std::wstring& name)
	{
		return rel.empty() && Lower(name) == L"z_zzzz_zz_claude_edits.pk3";
	}

	void WalkModFolder(const std::wstring& root, const std::wstring& rel, const std::set<std::wstring>& allowed,
		std::set<std::wstring>& seen, std::vector<CheckItem>& extra)
	{
		WIN32_FIND_DATAW fd;
		const HANDLE find = FindFirstFileW((root + L"\\" + rel + L"*").c_str(), &fd);
		if (find == INVALID_HANDLE_VALUE)
		{
			return;
		}
		do
		{
			const std::wstring name = fd.cFileName;
			if (name == L"." || name == L"..")
			{
				continue;
			}
			if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			{
				const std::wstring path = rel + name + L"\\";
				if (allowed.count(Lower(path)))
				{
					seen.insert(Lower(path));
					WalkModFolder(root, path, allowed, seen, extra);
				}
				else
				{
					extra.push_back({ Problem::Extra, path }); // a whole folder that isn't SJE's
				}
			}
			else if (!IgnoredFile(name) && !OptionalModFile(rel, name))
			{
				const std::wstring path = rel + name;
				if (allowed.count(Lower(path)))
				{
					seen.insert(Lower(path));
				}
				else
				{
					extra.push_back({ Problem::Extra, path });
				}
			}
		} while (FindNextFileW(find, &fd));
		FindClose(find);
	}

	void RunCheck()
	{
		CheckResult& r = g_launcher.check;
		r = CheckResult();
		r.done = true;
		g_launcher.list_scroll = 0;

		std::vector<std::pair<std::wstring, std::wstring>> list;
		if (!LoadAllowedList(list))
		{
			r.no_list = true;
			return;
		}
		std::set<std::wstring> allowed;
		for (const auto& entry : list)
		{
			allowed.insert(entry.first);
			if (entry.first.back() != L'\\')
			{
				r.allowed++;
			}
		}
		const std::wstring root = ModFolderPath();
		const DWORD attributes = GetFileAttributesW(root.c_str());
		if (attributes == INVALID_FILE_ATTRIBUTES || !(attributes & FILE_ATTRIBUTE_DIRECTORY))
		{
			r.no_folder = true;
			return;
		}
		std::set<std::wstring> seen;
		std::vector<CheckItem> extra;
		WalkModFolder(root, L"", allowed, seen, extra);
		std::sort(extra.begin(), extra.end(), [](const CheckItem& a, const CheckItem& b)
			{
				return CompareStringOrdinal(a.path.c_str(), -1, b.path.c_str(), -1, TRUE) == CSTR_LESS_THAN;
			});
		r.items = extra;

		// missing: a missing folder is reported once, not each file in it
		std::vector<std::wstring> missing_folders;
		for (const auto& entry : list)
		{
			if (seen.count(entry.first))
			{
				continue;
			}
			bool inside_missing = false;
			for (const std::wstring& folder : missing_folders)
			{
				if (entry.first.compare(0, folder.size(), folder) == 0)
				{
					inside_missing = true;
					break;
				}
			}
			if (inside_missing)
			{
				continue;
			}
			if (entry.first.back() == L'\\')
			{
				missing_folders.push_back(entry.first);
			}
			r.items.push_back({ Problem::Missing, entry.second });
		}
	}

	int CountProblems(const Problem problem)
	{
		int n = 0;
		for (const CheckItem& item : g_launcher.check.items)
		{
			n += item.problem == problem;
		}
		return n;
	}

	// ------------------------------------------------------------------------------------------
	// Updates: the newest download on the ModDB downloads page
	// ------------------------------------------------------------------------------------------

	std::string HttpGet(const wchar_t* host, const wchar_t* path)
	{
		std::string body;
		const HINTERNET session = WinHttpOpen(L"Mozilla/5.0 (Windows NT 10.0; Win64; x64) SerenityJediEngine2027-Launcher",
			WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
		if (!session)
		{
			return body;
		}
		WinHttpSetTimeouts(session, 8000, 8000, 10000, 15000);
		const HINTERNET connect = WinHttpConnect(session, host, INTERNET_DEFAULT_HTTPS_PORT, 0);
		const HINTERNET request = connect ? WinHttpOpenRequest(connect, L"GET", path, nullptr, WINHTTP_NO_REFERER,
			WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE) : nullptr;
		if (request)
		{
			DWORD decompress = 3; // WINHTTP_DECOMPRESSION_FLAG_ALL (Windows 8.1+; ignored before)
			WinHttpSetOption(request, 118 /* WINHTTP_OPTION_DECOMPRESSION */, &decompress, sizeof decompress);
			DWORD status = 0, status_size = sizeof status;
			if (WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
				WinHttpReceiveResponse(request, nullptr) &&
				WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
					&status, &status_size, WINHTTP_NO_HEADER_INDEX) && status == 200)
			{
				DWORD available = 0;
				while (WinHttpQueryDataAvailable(request, &available) && available > 0 && body.size() < 8 * 1024 * 1024)
				{
					std::string chunk(available, '\0');
					DWORD read = 0;
					if (!WinHttpReadData(request, &chunk[0], available, &read) || read == 0)
					{
						break;
					}
					body.append(chunk, 0, read);
				}
			}
			WinHttpCloseHandle(request);
		}
		if (connect)
		{
			WinHttpCloseHandle(connect);
		}
		WinHttpCloseHandle(session);
		return body;
	}

	// the text of an HTML snippet: no tags, the common entities, spaces folded
	std::wstring HtmlText(const std::string& html)
	{
		std::string text;
		bool in_tag = false;
		for (const char c : html)
		{
			if (c == '<')
			{
				in_tag = true;
			}
			else if (c == '>')
			{
				in_tag = false;
			}
			else if (!in_tag)
			{
				text += c;
			}
		}
		const std::pair<const char*, const char*> entities[] = { { "&amp;", "&" },{ "&quot;", "\"" },{ "&#039;", "'" },
			{ "&#39;", "'" },{ "&lt;", "<" },{ "&gt;", ">" },{ "&nbsp;", " " } };
		for (const auto& e : entities)
		{
			size_t at;
			while ((at = text.find(e.first)) != std::string::npos)
			{
				text.replace(at, strlen(e.first), e.second);
			}
		}
		std::wstring out;
		for (const wchar_t c : FromUtf8(text))
		{
			if (iswspace(c))
			{
				if (!out.empty() && out.back() != L' ')
				{
					out += L' ';
				}
			}
			else
			{
				out += c;
			}
		}
		return Trim(out);
	}

	// Each download on the page links to /mods/serenityjediengine-20/downloads/<name> and has the date it was added as
	// datetime="YYYY-MM-DD...". The newest date wins; its title is the text of the download link before it.
	ModdbResult ParseModdbDownloads(const std::string& html)
	{
		ModdbResult result;
		const std::string link = "/mods/serenityjediengine-20/downloads/";
		size_t at = 0;
		while ((at = html.find("datetime=\"", at)) != std::string::npos)
		{
			at += 10;
			const std::wstring date = FromUtf8(html.substr(at, 10));
			if (DateDays(date) < 0 || (result.ok && date <= result.date))
			{
				continue;
			}
			// the nearest download link before this date
			const size_t from = at > 6000 ? at - 6000 : 0;
			const size_t href = html.rfind(link, at);
			if (href == std::string::npos || href < from)
			{
				continue;
			}
			const size_t open_end = html.find('>', href);
			const size_t close = open_end == std::string::npos ? std::string::npos : html.find("</a>", open_end);
			if (close == std::string::npos || close > at)
			{
				continue;
			}
			const std::wstring title = HtmlText(html.substr(open_end + 1, close - open_end - 1));
			if (title.empty())
			{
				continue;
			}
			result.ok = true;
			result.date = date;
			result.title = title;
		}
		return result;
	}

	void StartModdbCheck()
	{
		if (g_launcher.moddb_running)
		{
			return;
		}
		g_launcher.moddb_running = true;
		const HWND hwnd = g_launcher.hwnd;
		std::thread([hwnd]()
			{
				auto* result = new ModdbResult(ParseModdbDownloads(HttpGet(kModdbHost, kModdbDownloadsPath)));
				if (!PostMessageW(hwnd, kMsgModdbDone, 0, reinterpret_cast<LPARAM>(result)))
				{
					delete result;
				}
			}).detach();
	}

	// ModDB has a download added after this build (two days' grace: a release goes up a little after it is built)
	bool NewerOnModdb()
	{
		const ModdbResult& m = g_launcher.moddb;
		const long long build = DateDays(BuildDate());
		return g_launcher.moddb_done && m.ok && build >= 0 && DateDays(m.date) > build + 2;
	}

	bool UpdateDot()
	{
		return NewerOnModdb() && g_launcher.moddb.date != g_launcher.seen_update;
	}

	void OpenUrl(const wchar_t* url)
	{
		ShellExecuteW(g_launcher.hwnd, L"open", url, nullptr, nullptr, SW_SHOWNORMAL);
	}

	// ------------------------------------------------------------------------------------------
	// Layout
	// ------------------------------------------------------------------------------------------

	// the menu list on the main and multiplayer pages
	int ButtonCount()
	{
		return g_launcher.page == Page::Multiplayer ? 3 : kButtonCount;
	}

	RECT ButtonRect(const int index)
	{
		const int x = (kWidth - kButtonW) / 2;
		const int y = kButtonTop + index * (kButtonH + kButtonGap);
		return RECT{ x, y, x + kButtonW, y + kButtonH };
	}

	RECT MusicRect() { return RECT{ kWidth - 84, 8, kWidth - 64, 28 }; }
	RECT MinimiseRect() { return RECT{ kWidth - 58, 8, kWidth - 38, 28 }; }
	RECT CloseRect() { return RECT{ kWidth - 32, 8, kWidth - 12, 28 }; }

	// the panel of SETTINGS / UPDATES / INSTALLATION CHECK
	const RECT kPanel = { 84, 40, 1004, 584 };
	constexpr int kColumnLeft = 128;
	constexpr int kColumnRight = 568;
	constexpr int kColumnWidth = 392;

	RECT MakeRect(const int x, const int y, const int w, const int h)
	{
		return RECT{ x, y, x + w, y + h };
	}

	void AddHot(const RECT& r, const int id)
	{
		g_launcher.hot.push_back({ r, id });
	}

	int HitTest(const POINT pt)
	{
		// the last drawn is on top
		for (auto it = g_launcher.hot.rbegin(); it != g_launcher.hot.rend(); ++it)
		{
			if (PtInRect(&it->rect, pt))
			{
				return it->id;
			}
		}
		return kHitNone;
	}

	std::wstring ButtonLabel(const int index)
	{
		if (g_launcher.page == Page::Multiplayer)
		{
			static const wchar_t* const mp_labels[3] = { L"START MULTIPLAYER", L"SET UP A SERVER", L"BACK" };
			return mp_labels[index];
		}
		static const wchar_t* const labels[kButtonCount] = { L"SINGLEPLAYER", L"MULTIPLAYER", L"SETTINGS", L"EXIT" };
		return labels[index];
	}

	// the build date, the same as the game's (win32/AutoVersion.h)
	const wchar_t* VersionText()
	{
		return L"" VERSION_STRING;
	}

	// ------------------------------------------------------------------------------------------
	// Drawing
	// ------------------------------------------------------------------------------------------

	Gdiplus::RectF ToRectF(const RECT& r)
	{
		return Gdiplus::RectF(static_cast<Gdiplus::REAL>(r.left), static_cast<Gdiplus::REAL>(r.top),
			static_cast<Gdiplus::REAL>(r.right - r.left), static_cast<Gdiplus::REAL>(r.bottom - r.top));
	}

	void AddRoundRect(Gdiplus::GraphicsPath& path, const Gdiplus::RectF& r, Gdiplus::REAL radius)
	{
		radius = (std::min)(radius, (std::min)(r.Width, r.Height) / 2.0f);
		const Gdiplus::REAL d = radius * 2;
		path.AddArc(r.X, r.Y, d, d, 180, 90);
		path.AddArc(r.X + r.Width - d, r.Y, d, d, 270, 90);
		path.AddArc(r.X + r.Width - d, r.Y + r.Height - d, d, d, 0, 90);
		path.AddArc(r.X, r.Y + r.Height - d, d, d, 90, 90);
		path.CloseFigure();
	}

	// the fonts: a Trajan-like serif as on the SJE icon lettering (Palatino Linotype ships with Windows) for the buttons
	// and headings, Segoe UI for the panels' text
	struct Fonts
	{
		std::unique_ptr<Gdiplus::FontFamily> serif, ui;
		const Gdiplus::FontFamily* Serif() const { return serif->IsAvailable() ? serif.get() : Gdiplus::FontFamily::GenericSerif(); }
		const Gdiplus::FontFamily* Ui() const { return ui->IsAvailable() ? ui.get() : Gdiplus::FontFamily::GenericSansSerif(); }
	};

	Fonts& GetFonts()
	{
		static Fonts fonts;
		if (!fonts.serif)
		{
			fonts.serif = std::make_unique<Gdiplus::FontFamily>(L"Palatino Linotype");
			fonts.ui = std::make_unique<Gdiplus::FontFamily>(L"Segoe UI");
		}
		return fonts;
	}

	// text in a box; wraps unless single_line, ellipsis at the end when it doesn't fit
	void Text(Gdiplus::Graphics& g, const std::wstring& text, const Gdiplus::Font& font, const Gdiplus::Color& color,
		const Gdiplus::RectF& box, const Gdiplus::StringAlignment align = Gdiplus::StringAlignmentNear,
		const Gdiplus::StringAlignment valign = Gdiplus::StringAlignmentNear, const bool single_line = false)
	{
		Gdiplus::StringFormat fmt;
		fmt.SetAlignment(align);
		fmt.SetLineAlignment(valign);
		fmt.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
		if (single_line)
		{
			fmt.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
		}
		const Gdiplus::SolidBrush brush(color);
		g.DrawString(text.c_str(), -1, &font, box, &fmt, &brush);
	}

	// a button in the style of the main menu: dark glass, blue edge, a blue saber glow on hover
	void DrawBarButton(Gdiplus::Graphics& g, const RECT& r, const std::wstring& label, const int id,
		const Gdiplus::REAL points = 14.0f, const bool accent = false)
	{
		AddHot(r, id);
		const bool lit = g_launcher.hover == id;
		const bool down = lit && g_launcher.pressed == id;
		const int shift = down ? 1 : 0;
		const Gdiplus::RectF box(static_cast<Gdiplus::REAL>(r.left) + 0.5f, static_cast<Gdiplus::REAL>(r.top + shift) + 0.5f,
			static_cast<Gdiplus::REAL>(r.right - r.left) - 1.0f, static_cast<Gdiplus::REAL>(r.bottom - r.top) - 1.0f);
		Gdiplus::GraphicsPath path;
		AddRoundRect(path, box, 7.0f);

		if (lit || accent)
		{
			for (const Gdiplus::REAL width : { 9.0f, 5.0f, 2.5f })
			{
				Gdiplus::Pen glow(lit ? kGlow : Gdiplus::Color(28, 80, 170, 255), width);
				g.DrawPath(&glow, &path);
			}
		}
		const Gdiplus::LinearGradientBrush fill(Gdiplus::RectF(box.X, box.Y - 1, box.Width, box.Height + 2),
			lit ? Gdiplus::Color(225, 22, 62, 122) : accent ? Gdiplus::Color(215, 14, 40, 84) : Gdiplus::Color(200, 10, 18, 34),
			lit ? Gdiplus::Color(225, 6, 20, 48) : Gdiplus::Color(200, 2, 6, 14),
			Gdiplus::LinearGradientModeVertical);
		g.FillPath(&fill, &path);
		Gdiplus::Pen edge(lit || accent ? kEdgeLit : kEdgeColor, lit ? 1.5f : 1.0f);
		g.DrawPath(&edge, &path);

		// long labels shrink to stay inside the bar
		Gdiplus::Font font(GetFonts().Serif(), points, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
		const Gdiplus::REAL max_width = box.Width - 30.0f;
		Gdiplus::RectF bounds;
		g.MeasureString(label.c_str(), -1, &font, Gdiplus::PointF(0, 0), &bounds);
		std::unique_ptr<Gdiplus::Font> fitted;
		const Gdiplus::Font* use_font = &font;
		if (bounds.Width > max_width)
		{
			fitted = std::make_unique<Gdiplus::Font>(GetFonts().Serif(), points * max_width / bounds.Width, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
			use_font = fitted.get();
		}
		const Gdiplus::RectF shadow_rect(box.X + 1, box.Y + 2, box.Width, box.Height);
		Text(g, label, *use_font, Gdiplus::Color(200, 0, 0, 0), shadow_rect, Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter, true);
		Text(g, label, *use_font, lit ? kTextLit : kTextColor, box, Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter, true);
	}

	// a small rounded link at the bottom left (UPDATES / MODDB / YOUTUBE), with a dot when there is something new
	int DrawPill(Gdiplus::Graphics& g, const int x, const int y, const std::wstring& label, const int id, const bool dot = false)
	{
		const Gdiplus::Font font(GetFonts().Serif(), 9.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
		Gdiplus::RectF bounds;
		g.MeasureString(label.c_str(), -1, &font, Gdiplus::PointF(0, 0), &bounds);
		const int w = static_cast<int>(bounds.Width) + 22 + (dot ? 12 : 0);
		const RECT r = MakeRect(x, y, w, 24);
		AddHot(r, id);
		const bool lit = g_launcher.hover == id;
		Gdiplus::GraphicsPath path;
		const Gdiplus::RectF box(static_cast<Gdiplus::REAL>(x) + 0.5f, static_cast<Gdiplus::REAL>(y) + 0.5f,
			static_cast<Gdiplus::REAL>(w) - 1.0f, 23.0f);
		AddRoundRect(path, box, 12.0f);
		if (lit)
		{
			for (const Gdiplus::REAL width : { 7.0f, 3.5f })
			{
				Gdiplus::Pen glow(kGlow, width);
				g.DrawPath(&glow, &path);
			}
		}
		const Gdiplus::SolidBrush fill(lit ? Gdiplus::Color(220, 20, 52, 104) : Gdiplus::Color(190, 6, 12, 26));
		g.FillPath(&fill, &path);
		Gdiplus::Pen edge(lit ? kEdgeLit : kEdgeColor, 1.0f);
		g.DrawPath(&edge, &path);
		Text(g, label, font, lit ? kTextLit : kTextColor, Gdiplus::RectF(box.X + 11, box.Y, box.Width, box.Height),
			Gdiplus::StringAlignmentNear, Gdiplus::StringAlignmentCenter, true);
		if (dot)
		{
			const Gdiplus::SolidBrush amber(kAmber);
			const Gdiplus::REAL dx = box.X + box.Width - 16.0f;
			const Gdiplus::REAL dy = box.Y + box.Height / 2 - 4.0f;
			const Gdiplus::SolidBrush halo(Gdiplus::Color(70, 235, 170, 70));
			g.FillEllipse(&halo, dx - 3, dy - 3, 14.0f, 14.0f);
			g.FillEllipse(&amber, dx, dy, 8.0f, 8.0f);
		}
		return w;
	}

	// two choices side by side; the chosen one is lit blue
	void DrawChoice(Gdiplus::Graphics& g, const RECT& r, const wchar_t* left, const wchar_t* right, const bool right_on,
		const int left_id, const int right_id)
	{
		const int half = (r.right - r.left) / 2;
		const Gdiplus::Font font(GetFonts().Serif(), 9.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
		for (int side = 0; side < 2; side++)
		{
			const RECT part = side ? RECT{ r.left + half, r.top, r.right, r.bottom } : RECT{ r.left, r.top, r.left + half, r.bottom };
			const int id = side ? right_id : left_id;
			AddHot(part, id);
			const bool on = side ? right_on : !right_on;
			const bool lit = g_launcher.hover == id;
			const Gdiplus::RectF box = ToRectF(part);
			const Gdiplus::SolidBrush fill(on ? Gdiplus::Color(235, 24, 74, 140) : lit ? Gdiplus::Color(200, 16, 34, 64) : Gdiplus::Color(170, 4, 10, 22));
			g.FillRectangle(&fill, box);
			Text(g, side ? right : left, font, on ? kTextLit : lit ? kTextColor : kDimText, box,
				Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter, true);
		}
		Gdiplus::GraphicsPath path;
		AddRoundRect(path, Gdiplus::RectF(static_cast<Gdiplus::REAL>(r.left) + 0.5f, static_cast<Gdiplus::REAL>(r.top) + 0.5f,
			static_cast<Gdiplus::REAL>(r.right - r.left) - 1.0f, static_cast<Gdiplus::REAL>(r.bottom - r.top) - 1.0f), 4.0f);
		Gdiplus::Pen edge(kEdgeColor, 1.0f);
		g.DrawPath(&edge, &path);
		Gdiplus::Pen split(kEdgeColor, 1.0f);
		g.DrawLine(&split, static_cast<INT>(r.left + half), static_cast<INT>(r.top + 1), static_cast<INT>(r.left + half), static_cast<INT>(r.bottom - 1));
	}

	// the same with three sides (the graphic mode)
	void DrawChoice3(Gdiplus::Graphics& g, const RECT& r, const std::array<const wchar_t*, 3>& names, const int chosen, const std::array<int, 3>& ids)
	{
		const int width = r.right - r.left;
		const Gdiplus::Font font(GetFonts().Serif(), 8.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
		Gdiplus::Pen edge(kEdgeColor, 1.0f);
		for (int side = 0; side < 3; side++)
		{
			const RECT part = { r.left + width * side / 3, r.top, r.left + width * (side + 1) / 3, r.bottom };
			AddHot(part, ids[side]);
			const bool on = side == chosen;
			const bool lit = g_launcher.hover == ids[side];
			const Gdiplus::RectF box = ToRectF(part);
			const Gdiplus::SolidBrush fill(on ? Gdiplus::Color(235, 24, 74, 140) : lit ? Gdiplus::Color(200, 16, 34, 64) : Gdiplus::Color(170, 4, 10, 22));
			g.FillRectangle(&fill, box);
			Text(g, names[side], font, on ? kTextLit : lit ? kTextColor : kDimText, box,
				Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter, true);
			if (side)
			{
				g.DrawLine(&edge, static_cast<INT>(part.left), static_cast<INT>(r.top + 1), static_cast<INT>(part.left), static_cast<INT>(r.bottom - 1));
			}
		}
		Gdiplus::GraphicsPath path;
		AddRoundRect(path, Gdiplus::RectF(static_cast<Gdiplus::REAL>(r.left) + 0.5f, static_cast<Gdiplus::REAL>(r.top) + 0.5f,
			static_cast<Gdiplus::REAL>(width) - 1.0f, static_cast<Gdiplus::REAL>(r.bottom - r.top) - 1.0f), 4.0f);
		g.DrawPath(&edge, &path);
	}

	// an on / off switch
	void DrawSwitch(Gdiplus::Graphics& g, const int x, const int y, const bool on, const int id)
	{
		const RECT r = MakeRect(x, y, 48, 24);
		AddHot(MakeRect(x - 6, y - 4, 60, 32), id);
		const bool lit = g_launcher.hover == id;
		Gdiplus::GraphicsPath path;
		const Gdiplus::RectF box(static_cast<Gdiplus::REAL>(r.left) + 0.5f, static_cast<Gdiplus::REAL>(r.top) + 0.5f, 47.0f, 23.0f);
		AddRoundRect(path, box, 12.0f);
		if (lit)
		{
			Gdiplus::Pen glow(kGlow, 6.0f);
			g.DrawPath(&glow, &path);
		}
		const Gdiplus::SolidBrush fill(on ? Gdiplus::Color(240, 30, 96, 176) : Gdiplus::Color(200, 8, 14, 28));
		g.FillPath(&fill, &path);
		Gdiplus::Pen edge(on || lit ? kEdgeLit : kEdgeColor, 1.0f);
		g.DrawPath(&edge, &path);
		const Gdiplus::SolidBrush knob(on ? kTextLit : kDimText);
		g.FillEllipse(&knob, on ? box.X + 27.0f : box.X + 4.0f, box.Y + 4.0f, 16.0f, 16.0f);
	}

	// a small arrow button (resolution < >)
	void DrawArrow(Gdiplus::Graphics& g, const RECT& r, const bool right, const int id)
	{
		AddHot(r, id);
		const bool lit = g_launcher.hover == id;
		const Gdiplus::RectF box = ToRectF(r);
		const Gdiplus::SolidBrush fill(lit ? Gdiplus::Color(220, 22, 62, 122) : Gdiplus::Color(170, 4, 10, 22));
		g.FillRectangle(&fill, box);
		Gdiplus::Pen pen(lit ? kTextLit : kTextColor, 2.0f);
		const Gdiplus::REAL cx = box.X + box.Width / 2, cy = box.Y + box.Height / 2;
		const Gdiplus::REAL d = right ? 3.0f : -3.0f;
		g.DrawLine(&pen, cx - d, cy - 6.0f, cx + d, cy);
		g.DrawLine(&pen, cx + d, cy, cx - d, cy + 6.0f);
	}

	// a tick (OK) or a cross (a problem), drawn: a font may not have the marks
	void DrawMark(Gdiplus::Graphics& g, const Gdiplus::REAL x, const Gdiplus::REAL y, const bool ok, const Gdiplus::Color& color)
	{
		const Gdiplus::SolidBrush ring(Gdiplus::Color(50, color.GetR(), color.GetG(), color.GetB()));
		g.FillEllipse(&ring, x, y, 22.0f, 22.0f);
		Gdiplus::Pen pen(color, 2.4f);
		pen.SetStartCap(Gdiplus::LineCapRound);
		pen.SetEndCap(Gdiplus::LineCapRound);
		if (ok)
		{
			const Gdiplus::PointF tick[] = { { x + 6.0f, y + 11.5f },{ x + 9.5f, y + 15.0f },{ x + 16.0f, y + 7.5f } };
			g.DrawLines(&pen, tick, 3);
		}
		else
		{
			g.DrawLine(&pen, x + 7.0f, y + 7.0f, x + 15.0f, y + 15.0f);
			g.DrawLine(&pen, x + 15.0f, y + 7.0f, x + 7.0f, y + 15.0f);
		}
	}

	// a panel heading: the SJE serif, a thin saber-blue rule under it
	void Heading(Gdiplus::Graphics& g, const std::wstring& text, const int x, const int y, const int w, const Gdiplus::REAL points = 11.0f)
	{
		const Gdiplus::Font font(GetFonts().Serif(), points, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
		Text(g, text, font, kTextColor, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x), static_cast<Gdiplus::REAL>(y),
			static_cast<Gdiplus::REAL>(w), 24.0f), Gdiplus::StringAlignmentNear, Gdiplus::StringAlignmentNear, true);
		const Gdiplus::LinearGradientBrush rule(Gdiplus::RectF(static_cast<Gdiplus::REAL>(x), 0, static_cast<Gdiplus::REAL>(w), 1),
			Gdiplus::Color(200, 90, 160, 240), Gdiplus::Color(0, 90, 160, 240), Gdiplus::LinearGradientModeHorizontal);
		g.FillRectangle(&rule, static_cast<Gdiplus::REAL>(x), static_cast<Gdiplus::REAL>(y + 26), static_cast<Gdiplus::REAL>(w), 1.0f);
	}

	// the art dims, and a dark glass panel with a title takes the middle (SETTINGS / UPDATES / INSTALLATION CHECK)
	void DrawPanel(Gdiplus::Graphics& g, const std::wstring& title)
	{
		const Gdiplus::SolidBrush dim(Gdiplus::Color(150, 0, 2, 8));
		g.FillRectangle(&dim, 0, 0, kWidth, kHeight);
		const Gdiplus::RectF box = ToRectF(kPanel);
		Gdiplus::GraphicsPath path;
		AddRoundRect(path, box, 12.0f);
		for (const Gdiplus::REAL width : { 12.0f, 6.0f })
		{
			Gdiplus::Pen glow(Gdiplus::Color(22, 80, 170, 255), width);
			g.DrawPath(&glow, &path);
		}
		const Gdiplus::LinearGradientBrush fill(Gdiplus::RectF(box.X, box.Y - 1, box.Width, box.Height + 2),
			Gdiplus::Color(236, 8, 18, 38), Gdiplus::Color(242, 2, 5, 12), Gdiplus::LinearGradientModeVertical);
		g.FillPath(&fill, &path);
		Gdiplus::Pen edge(kEdgeColor, 1.0f);
		g.DrawPath(&edge, &path);

		const Gdiplus::Font font(GetFonts().Serif(), 19.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
		const Gdiplus::RectF title_box(box.X, box.Y + 16.0f, box.Width, 36.0f);
		Text(g, title, font, Gdiplus::Color(200, 0, 0, 0), Gdiplus::RectF(title_box.X + 1, title_box.Y + 2, title_box.Width, title_box.Height),
			Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter, true);
		Text(g, title, font, kTextColor, title_box, Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter, true);
		const Gdiplus::REAL mid = box.X + box.Width / 2;
		const Gdiplus::LinearGradientBrush left_rule(Gdiplus::RectF(mid - 220, 0, 220, 1), Gdiplus::Color(0, 90, 160, 240),
			Gdiplus::Color(220, 110, 180, 255), Gdiplus::LinearGradientModeHorizontal);
		const Gdiplus::LinearGradientBrush right_rule(Gdiplus::RectF(mid, 0, 220, 1), Gdiplus::Color(220, 110, 180, 255),
			Gdiplus::Color(0, 90, 160, 240), Gdiplus::LinearGradientModeHorizontal);
		g.FillRectangle(&left_rule, mid - 220, box.Y + 56.0f, 220.0f, 1.0f);
		g.FillRectangle(&right_rule, mid, box.Y + 56.0f, 220.0f, 1.0f);
	}

	void DrawBack(Gdiplus::Graphics& g)
	{
		DrawBarButton(g, MakeRect((kWidth - 220) / 2, kPanel.bottom - 54, 220, 34), L"BACK", kHitBack);
	}

	// a label on the left of a settings row
	void RowLabel(Gdiplus::Graphics& g, const std::wstring& text, const int x, const int y, const int w, const int h = 30)
	{
		const Gdiplus::Font font(GetFonts().Ui(), 10.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
		Text(g, text, font, kBodyText, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x), static_cast<Gdiplus::REAL>(y),
			static_cast<Gdiplus::REAL>(w), static_cast<Gdiplus::REAL>(h)), Gdiplus::StringAlignmentNear, Gdiplus::StringAlignmentCenter);
	}

	void DrawSettings(Gdiplus::Graphics& g)
	{
		const Settings& s = g_launcher.settings;
		DrawPanel(g, L"SETTINGS");
		const int y0 = kPanel.top + 82;

		// the game: written into the game's configs and passed on the command line
		Heading(g, L"GAME", kColumnLeft, y0, kColumnWidth);
		constexpr int control_x = kColumnLeft + 150;
		constexpr int control_w = kColumnWidth - 150;
		RowLabel(g, L"Graphic mode", kColumnLeft, y0 + 44, 110);
		DrawChoice3(g, MakeRect(control_x - 40, y0 + 44, control_w + 40, 30), { L"PERFORMANCE", L"QUALITY", L"CINEMATIC" }, s.renderer,
			{ kHitRendPerf, kHitRendQuality, kHitRendCinematic });
		RowLabel(g, L"Display", kColumnLeft, y0 + 92, 150);
		DrawChoice(g, MakeRect(control_x, y0 + 92, control_w, 30), L"FULLSCREEN", L"WINDOWED", s.windowed, kHitFullscreen, kHitWindowed);
		RowLabel(g, L"Resolution", kColumnLeft, y0 + 140, 150);
		DrawArrow(g, MakeRect(control_x, y0 + 140, 32, 30), false, kHitResPrev);
		DrawArrow(g, MakeRect(control_x + control_w - 32, y0 + 140, 32, 30), true, kHitResNext);
		{
			const RECT mid = MakeRect(control_x + 32, y0 + 140, control_w - 64, 30);
			const Gdiplus::SolidBrush fill(Gdiplus::Color(170, 4, 10, 22));
			g.FillRectangle(&fill, ToRectF(mid));
			Gdiplus::Pen edge(kEdgeColor, 1.0f);
			g.DrawRectangle(&edge, ToRectF(MakeRect(control_x, y0 + 140, control_w - 1, 29)));
			const Gdiplus::Font font(GetFonts().Serif(), 10.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
			const std::wstring text = s.resolution.width > 0
				? std::to_wstring(s.resolution.width) + L" x " + std::to_wstring(s.resolution.height) : std::wstring(L"DESKTOP");
			Text(g, text, font, kTextLit, ToRectF(mid), Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter, true);
		}
		RowLabel(g, L"Controller (gamepad / joystick)", kColumnLeft, y0 + 188, 300);
		DrawSwitch(g, kColumnLeft + kColumnWidth - 48, y0 + 191, s.controller, kHitController);
		{
			const Gdiplus::Font note(GetFonts().Ui(), 9.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
			Text(g, L"Saved into the game's SP and MP configs. Quality uses the Rend2 renderer, Cinematic adds film-like light.", note, kDimText,
				Gdiplus::RectF(static_cast<Gdiplus::REAL>(kColumnLeft), static_cast<Gdiplus::REAL>(y0 + 236),
					static_cast<Gdiplus::REAL>(kColumnWidth), 40.0f));
		}

		// the launcher
		Heading(g, L"LAUNCHER", kColumnRight, y0, kColumnWidth);
		RowLabel(g, L"Music in the launcher", kColumnRight, y0 + 44, 300);
		DrawSwitch(g, kColumnRight + kColumnWidth - 48, y0 + 47, s.music, kHitMusicSwitch);
		RowLabel(g, L"Look for updates on ModDB when the launcher starts", kColumnRight, y0 + 86, 300, 44);
		DrawSwitch(g, kColumnRight + kColumnWidth - 48, y0 + 96, s.check_updates, kHitUpdateSwitch);

		// the installation
		Heading(g, L"INSTALLATION", kColumnRight, y0 + 150, kColumnWidth);
		const CheckResult& c = g_launcher.check;
		const bool ok = c.Ok();
		std::wstring status;
		if (!c.done)
		{
			status = L"Not checked yet.";
		}
		else if (c.no_folder)
		{
			status = L"The SerenityJediEngine2027 folder is not next to the launcher.";
		}
		else if (ok)
		{
			status = L"All the mod's files are in place, nothing extra.";
		}
		else
		{
			const int extra = CountProblems(Problem::Extra), missing = CountProblems(Problem::Missing);
			status = (extra ? std::to_wstring(extra) + (extra == 1 ? L" extra file" : L" extra files") : L"") +
				(extra && missing ? L", " : L"") +
				(missing ? std::to_wstring(missing) + (missing == 1 ? L" missing file" : L" missing files") : L"") +
				L" in the mod folder.";
		}
		DrawMark(g, static_cast<Gdiplus::REAL>(kColumnRight), static_cast<Gdiplus::REAL>(y0 + 194), ok,
			ok ? kBlue : (kEnforceCheck ? kRed : kAmber));
		RowLabel(g, status, kColumnRight + 32, y0 + 186, kColumnWidth - 32, 38);
		DrawBarButton(g, MakeRect(kColumnRight, y0 + 236, 250, 32), L"INSTALLATION CHECK", kHitOpenCheck, 11.0f);
		{
			const Gdiplus::Font note(GetFonts().Ui(), 9.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
			Text(g, kEnforceCheck
				? L"The game only starts when the SerenityJediEngine2027 folder holds exactly the mod's files."
				: L"Debug build: the check is shown, the game starts anyway.",
				note, kDimText, Gdiplus::RectF(static_cast<Gdiplus::REAL>(kColumnRight), static_cast<Gdiplus::REAL>(y0 + 280),
					static_cast<Gdiplus::REAL>(kColumnWidth), 40.0f));
		}
		DrawBack(g);
	}

	// ------------------------------------------------------------------------------------------
	// SET UP A SERVER (2026-12-05): MULTIPLAYER > SET UP A SERVER. The host picks a game type (a preset: one server
	// config per game type, Launcher-<type>-Server.cfg in the mod folder's pk3s, each with its game type, limits, bots
	// and map cycle, each a whole server config) and the server's own settings. START SERVER writes
	// Launcher-Host.cfg (into the Documents mod folder, where the server reads configs too): it execs the preset, sets
	// what the host chose, then starts the first map (the preset's cycle, or the map the host typed). The preset only
	// defines its cycle (d1, d2, ...) and does not start it, so nothing it sets comes after the host's choices. The
	// choices are kept in the ini's [Server].
	// ------------------------------------------------------------------------------------------

	const wchar_t* const kHostConfig = L"Launcher-Host.cfg";

	struct ServerGametype
	{
		const wchar_t* name;
		const wchar_t* config; // the preset
		const wchar_t* about;
		const wchar_t* score;  // the cvar of its score limit ("" none)
	};

	// the game types SerenityJediEngine2027 plays in MP (ui/SJE_MP/gameinfo.txt), in the menu's order
	const ServerGametype kServerGametypes[] = {
		{ L"FREE FOR ALL", L"Launcher-FFA-Server.cfg", L"Everyone against everyone.", L"fraglimit" },
		{ L"TEAM FFA", L"Launcher-TFFA-Server.cfg", L"Two teams, the most kills wins.", L"fraglimit" },
		{ L"CAPTURE THE FLAG", L"Launcher-CTF-Server.cfg", L"Take the other team's flag to your base.", L"capturelimit" },
		{ L"MISSIONS", L"Launcher-SP-Server.cfg", L"The single player missions, together against the NPCs.", L"" },
	};
	constexpr int kServerGametypeCount = static_cast<int>(sizeof(kServerGametypes) / sizeof(kServerGametypes[0]));

	// the maps of each game type (the .arena files of scriptsmp, generated 2026-12-10; game.arena / missions.arena 2026-12-19): map, the name the menu shows
	struct ServerMap
	{
		const wchar_t* map;
		const wchar_t* name;
	};
	const ServerMap kMapsFFA[] = {
		{ L"PeragusFightWithHK50Multiplayer", L"Peragus II Observation Deck" },
		{ L"TelosCitadelStationDocks126Multiplayer", L"Telos Citadel Station Hangar" },
		{ L"NarShaddaaZezKaiEllDuelMultiplayer", L"Nar Shaddaa Zez Kai Ell Duel" },
		{ L"DantooineMasterVrookMultiplayer", L"Dantooine Master Vrook Last Stand" },
		{ L"KorribanMalakVisionMultiplayer", L"Korriban Tombs Part 1" },
		{ L"KorribanKreiaVisionMultiplayer", L"Korriban Tombs Part 2" },
		{ L"KorribanRevanVisionMultiplayer", L"Korriban Tombs Part 3" },
		{ L"KorribanSithAcademyDuelMultiplayer", L"Korriban Sith Academy" },
		{ L"DxunMandalorianOutpostMultiplayer", L"Dxun Mandalorian Outpost" },
		{ L"DxunSithTombsDuelMultiplayer", L"Dxun Tomb of Freedon Nadd" },
		{ L"OnderonPalaceDuelMultiplayer", L"Onderon Palace Throne Room" },
		{ L"EbonHawkVisasDuelMultiplayer", L"Ebon Hawk Side Dormitory" },
		{ L"TelosAtrisDuelMultiplayer", L"Telos Polar Academy Duel" },
		{ L"TelosNihilusDuelMultiplayer", L"The Ravager Observation Deck" },
		{ L"MalachorDarthSionDuelMultiplayer", L"Malachor V Darth Sion's Duel" },
		{ L"MalachorTrayusCoreDuelMultiplayer", L"Malachor V Trayus Core" },
		{ L"MalachorOutsideSmallMultiplayer", L"Malachor V Hanharr Trap" },
		{ L"NarShaddaaCantinaMultiplayer", L"Nar Shaddaa Cantina" },
		{ L"KreiaVsSionPeragusMultiplayer", L"Peragus II Kreia Vs Sion Duel" },
		{ L"mp/ctf1", L"Imperial Drop Zone" },
		{ L"mp/ctf2", L"Hoth Wasteland" },
		{ L"mp/ctf3", L"Yavin Hilltops" },
		{ L"mp/ctf4", L"Coruscant Streets" },
		{ L"mp/ctf5", L"Factory" },
		{ L"ctf_bespin", L"Bespin Exhaust Shafts" },
		{ L"ctf_imperial", L"Garrison 27-D" },
		{ L"ctf_ns_streets", L"Warring Factions" },
		{ L"ctf_yavin", L"Temple Tournament" },
		{ L"mp/ctf_bonus1", L"Rift of Shadows" },
		{ L"mp/duel1", L"Bespin Courtyard" },
		{ L"mp/duel2", L"Generator Room" },
		{ L"mp/duel3", L"Imperial Shaft" },
		{ L"mp/duel4", L"Imperial Control Room" },
		{ L"mp/duel5", L"Taspir Landing" },
		{ L"mp/duel6", L"Yavin Training Area" },
		{ L"mp/duel7", L"Rancor Pit" },
		{ L"mp/duel8", L"Abandoned City" },
		{ L"mp/duel9", L"Hoth Canyon" },
		{ L"mp/duel10", L"Vjun Fuel Processing" },
		{ L"duel_bespin", L"Bespin Air Vanes" },
		{ L"duel_hangar", L"Hangar Bay 72" },
		{ L"duel_temple", L"Ceremonial Hall" },
		{ L"duel_training", L"Lightsaber Training" },
		{ L"duel_bay", L"Imperial Shuttle Bay" },
		{ L"duel_carbon", L"Carbon Chamber" },
		{ L"duel_jedi", L"Battleground Jedi 2.0" },
		{ L"duel_pit", L"Trial Pit" },
		{ L"mp/duel_bonus1", L"Coruscant" },
		{ L"mp/ffa1", L"Vjun Sentinel" },
		{ L"mp/ffa2", L"Korriban Tombs" },
		{ L"mp/ffa3", L"Tatooine City" },
		{ L"mp/ffa4", L"Rift Sanctuary" },
		{ L"mp/ffa5", L"Taspir" },
		{ L"ffa_bespin", L"Bespin Streets" },
		{ L"ffa_deathstar", L"Death Star" },
		{ L"ffa_imperial", L"Star Destroyer" },
		{ L"ffa_ns_hideout", L"Garbage Facility" },
		{ L"ffa_ns_streets", L"Nar Shaddaa Streets" },
		{ L"ffa_yavin", L"Massassi Temple" },
		{ L"ffa_raven", L"Imperial Labs: Raven" },
		{ L"mp/ffa_bonus1", L"Gas Mine" },
		{ L"mp/ffa_bonus2", L"The Fortress" },
		{ L"mp/ffa_bonus3", L"Conquest of Byss" },
		{ L"mp/ffa_bonus4", L"Ord Mantell Canyon" },
		{ L"deathstar_trench_v1", L"Death Star Trench" },
		{ L"deathstar_trench_v2", L"Death Star Trench 2" },
		{ L"mp/siege_destroyer2", L"Star Destroyer" },
		{ L"mp/ffa_rog1", L"Coruscant City Heights" },
		{ L"mp/hoth1", L"The Planet Hoth" },
		{ L"mp/hoth2", L"Echo Base on Hoth" },
		{ L"mp/ffa_sou1", L"Tatooine Space Port" },
		{ L"mp/taspir1", L"Taspir Landing Zone" },
		{ L"mp/taspir2", L"Taspir Refinery Plant" },
		{ L"mp/korriban1", L"Korriban Tombs" },
		{ L"artus_topside", L"Artus Topside" },
		{ L"yavin_temple", L"Yavin Temple" },
		{ L"bespin_streets", L"Bespin Streets" },
		{ L"Bespin_Platform", L"Bespin Platform" },
		{ L"doom_shields", L"Doomgiver Shields" },
		{ L"yavin_courtyard", L"Yavin Courtyard" },
		{ L"yavin_final", L"Yavin Final" },
		{ L"valley", L"Valley of the Jedi" },
	};
	const ServerMap kMapsTFFA[] = {
		{ L"PeragusFightWithHK50Multiplayer", L"Peragus II Observation Deck" },
		{ L"TelosCitadelStationDocks126Multiplayer", L"Telos Citadel Station Hangar" },
		{ L"NarShaddaaZezKaiEllDuelMultiplayer", L"Nar Shaddaa Zez Kai Ell Duel" },
		{ L"DantooineMasterVrookMultiplayer", L"Dantooine Master Vrook Last Stand" },
		{ L"KorribanMalakVisionMultiplayer", L"Korriban Tombs Part 1" },
		{ L"KorribanKreiaVisionMultiplayer", L"Korriban Tombs Part 2" },
		{ L"KorribanRevanVisionMultiplayer", L"Korriban Tombs Part 3" },
		{ L"KorribanSithAcademyDuelMultiplayer", L"Korriban Sith Academy" },
		{ L"DxunMandalorianOutpostMultiplayer", L"Dxun Mandalorian Outpost" },
		{ L"DxunSithTombsDuelMultiplayer", L"Dxun Tomb of Freedon Nadd" },
		{ L"OnderonPalaceDuelMultiplayer", L"Onderon Palace Throne Room" },
		{ L"EbonHawkVisasDuelMultiplayer", L"Ebon Hawk Side Dormitory" },
		{ L"TelosAtrisDuelMultiplayer", L"Telos Polar Academy Duel" },
		{ L"TelosNihilusDuelMultiplayer", L"The Ravager Observation Deck" },
		{ L"MalachorDarthSionDuelMultiplayer", L"Malachor V Darth Sion's Duel" },
		{ L"MalachorTrayusCoreDuelMultiplayer", L"Malachor V Trayus Core" },
		{ L"MalachorOutsideSmallMultiplayer", L"Malachor V Hanharr Trap" },
		{ L"NarShaddaaCantinaMultiplayer", L"Nar Shaddaa Cantina" },
		{ L"KreiaVsSionPeragusMultiplayer", L"Peragus II Kreia Vs Sion Duel" },
		{ L"mp/ctf1", L"Imperial Drop Zone" },
		{ L"mp/ctf2", L"Hoth Wasteland" },
		{ L"mp/ctf3", L"Yavin Hilltops" },
		{ L"mp/ctf4", L"Coruscant Streets" },
		{ L"mp/ctf5", L"Factory" },
		{ L"ctf_bespin", L"Bespin Exhaust Shafts" },
		{ L"ctf_imperial", L"Garrison 27-D" },
		{ L"ctf_ns_streets", L"Warring Factions" },
		{ L"ctf_yavin", L"Temple Tournament" },
		{ L"mp/ctf_bonus1", L"Rift of Shadows" },
		{ L"mp/duel1", L"Bespin Courtyard" },
		{ L"mp/duel2", L"Generator Room" },
		{ L"mp/duel3", L"Imperial Shaft" },
		{ L"mp/duel4", L"Imperial Control Room" },
		{ L"mp/duel5", L"Taspir Landing" },
		{ L"mp/duel6", L"Yavin Training Area" },
		{ L"mp/duel7", L"Rancor Pit" },
		{ L"mp/duel8", L"Abandoned City" },
		{ L"mp/duel9", L"Hoth Canyon" },
		{ L"mp/duel10", L"Vjun Fuel Processing" },
		{ L"duel_bespin", L"Bespin Air Vanes" },
		{ L"duel_hangar", L"Hangar Bay 72" },
		{ L"duel_temple", L"Ceremonial Hall" },
		{ L"duel_training", L"Lightsaber Training" },
		{ L"duel_bay", L"Imperial Shuttle Bay" },
		{ L"duel_carbon", L"Carbon Chamber" },
		{ L"duel_jedi", L"Battleground Jedi 2.0" },
		{ L"duel_pit", L"Trial Pit" },
		{ L"mp/duel_bonus1", L"Coruscant" },
		{ L"mp/ffa1", L"Vjun Sentinel" },
		{ L"mp/ffa2", L"Korriban Tombs" },
		{ L"mp/ffa3", L"Tatooine City" },
		{ L"mp/ffa4", L"Rift Sanctuary" },
		{ L"mp/ffa5", L"Taspir" },
		{ L"ffa_bespin", L"Bespin Streets" },
		{ L"ffa_deathstar", L"Death Star" },
		{ L"ffa_imperial", L"Star Destroyer" },
		{ L"ffa_ns_hideout", L"Garbage Facility" },
		{ L"ffa_ns_streets", L"Nar Shaddaa Streets" },
		{ L"ffa_yavin", L"Massassi Temple" },
		{ L"ffa_raven", L"Imperial Labs: Raven" },
		{ L"mp/ffa_bonus1", L"Gas Mine" },
		{ L"mp/ffa_bonus2", L"The Fortress" },
		{ L"mp/ffa_bonus3", L"Conquest of Byss" },
		{ L"mp/ffa_bonus4", L"Ord Mantell Canyon" },
		{ L"deathstar_trench_v1", L"Death Star Trench" },
		{ L"deathstar_trench_v2", L"Death Star Trench 2" },
		{ L"mp/siege_destroyer2", L"Star Destroyer" },
		{ L"mp/ffa_rog1", L"Coruscant City Heights" },
		{ L"mp/hoth1", L"The Planet Hoth" },
		{ L"mp/hoth2", L"Echo Base on Hoth" },
		{ L"mp/ffa_sou1", L"Tatooine Space Port" },
		{ L"mp/taspir1", L"Taspir Landing Zone" },
		{ L"mp/taspir2", L"Taspir Refinery Plant" },
		{ L"mp/korriban1", L"Korriban Tombs" },
		{ L"artus_topside", L"Artus Topside" },
		{ L"yavin_temple", L"Yavin Temple" },
		{ L"bespin_streets", L"Bespin Streets" },
		{ L"Bespin_Platform", L"Bespin Platform" },
		{ L"doom_shields", L"Doomgiver Shields" },
		{ L"yavin_courtyard", L"Yavin Courtyard" },
		{ L"yavin_final", L"Yavin Final" },
		{ L"valley", L"Valley of the Jedi" },
		{ L"mp/siege_hoth", L"Hoth Attack" },
		{ L"mp/siege_desert", L"Desert Rescue" },
		{ L"mp/siege_korriban", L"Korriban Valley" },
		{ L"mp/siege_destroyer", L"Star Destroyer Assault" },
	};
	const ServerMap kMapsCTF[] = {
		{ L"mp/ctf1", L"Imperial Drop Zone" },
		{ L"mp/ctf2", L"Hoth Wasteland" },
		{ L"mp/ctf3", L"Yavin Hilltops" },
		{ L"mp/ctf4", L"Coruscant Streets" },
		{ L"mp/ctf5", L"Factory" },
		{ L"ctf_bespin", L"Bespin Exhaust Shafts" },
		{ L"ctf_imperial", L"Garrison 27-D" },
		{ L"ctf_ns_streets", L"Warring Factions" },
		{ L"ctf_yavin", L"Temple Tournament" },
		{ L"mp/ctf_bonus1", L"Rift of Shadows" },
	};
	const ServerMap kMapsMissions[] = {
		{ L"deathstar_trench_v1", L"Death Star Trench" },
		{ L"deathstar_trench_v2", L"Death Star Trench 2" },
		{ L"mp/siege_destroyer2", L"Star Destroyer" },
		{ L"pit", L"Saber Training Pit" },
		{ L"t1_danger", L"JA - Danger" },
		{ L"t1_fatal", L"JA - Fatal" },
		{ L"t1_rail", L"JA - Rail" },
		{ L"t1_sour", L"JA - Sour" },
		{ L"t1_surprise", L"JA - Surprise" },
		{ L"hoth2", L"JA - Hoth Part 1" },
		{ L"hoth3", L"JA - Hoth Part 2" },
		{ L"t2_dpred", L"JA - Dpredicament" },
		{ L"t2_rancor", L"JA - Rancor" },
		{ L"t2_rogue", L"JA - Coruscant" },
		{ L"t2_trip", L"JA - Zonju V" },
		{ L"t2_wedge", L"JA - Wedge" },
		{ L"vjun1", L"JA - Vjun 1" },
		{ L"vjun2", L"JA - Vjun 2" },
		{ L"vjun3", L"JA - Vjun 3" },
		{ L"t3_bounty", L"JA - Bounty" },
		{ L"t3_byss", L"JA - Byss" },
		{ L"t3_hevil", L"JA - Hevil" },
		{ L"t3_rift", L"JA - Rift" },
		{ L"t3_stamp", L"JA - Stamp" },
		{ L"taspir1", L"JA - Taspir Part 1" },
		{ L"taspir2", L"JA - Taspir Part 2" },
		{ L"kor1", L"JA - Korriban 1" },
		{ L"kor2", L"JA - Korriban 2" },
		{ L"jodemo", L"JO - Alzoc III" },
		{ L"kejim_post", L"JO - Kejim Post" },
		{ L"kejim_base", L"JO - Kejim Base" },
		{ L"artus_mine", L"JO - Artus Mine" },
		{ L"artus_detention", L"JO - Artus Detention" },
		{ L"artus_topside", L"JO - Artus Topside" },
		{ L"yavin_temple", L"JO - Yavin Temple" },
		{ L"yavin_trial", L"JO - Yavin Trial" },
		{ L"ns_streets", L"JO - Nar Shaddaa Streets" },
		{ L"ns_hideout", L"JO - Nar Shaddaa Hideout" },
		{ L"ns_starpad", L"JO - Nar Shaddaa Starpad" },
		{ L"bespin_undercity", L"JO - Bespin Undercity" },
		{ L"bespin_streets", L"JO - Bespin Streets" },
		{ L"Bespin_Platform", L"JO - Bespin Platform" },
		{ L"cairn_bay", L"JO - Cairn Bay" },
		{ L"cairn_assembly", L"JO - Cairn Assembly" },
		{ L"cairn_reactor", L"JO - Cairn Reactor" },
		{ L"cairn_dock1", L"JO - Cairn Dock" },
		{ L"doom_comm", L"JO - Doomgiver Comms" },
		{ L"doom_detention", L"JO - Doomgiver Detention" },
		{ L"doom_shields", L"JO - Doomgiver Shields" },
		{ L"yavin_swamp", L"JO - Yavin Swamp" },
		{ L"yavin_canyon", L"JO - Yavin Canyon" },
		{ L"yavin_courtyard", L"JO - Yavin Courtyard" },
		{ L"yavin_final", L"JO - Yavin Final" },
		{ L"valley", L"JO - Valley of the Jedi" },
	};

	// the maps of each of kServerGametypes, in its order
	struct ServerMapList
	{
		const ServerMap* maps;
		int count;
	};
	const ServerMapList kServerMapLists[] = {
		{ kMapsFFA, static_cast<int>(sizeof(kMapsFFA) / sizeof(kMapsFFA[0])) },
		{ kMapsTFFA, static_cast<int>(sizeof(kMapsTFFA) / sizeof(kMapsTFFA[0])) },
		{ kMapsCTF, static_cast<int>(sizeof(kMapsCTF) / sizeof(kMapsCTF[0])) },
		{ kMapsMissions, static_cast<int>(sizeof(kMapsMissions) / sizeof(kMapsMissions[0])) },
	};
	static_assert(sizeof(kServerMapLists) / sizeof(kServerMapLists[0]) == sizeof(kServerGametypes) / sizeof(kServerGametypes[0]),
		"a map list for each game type");

	// where the map is in the list of the game type, -1 not in it
	int ServerMapIndex(const int gametype, const std::wstring& map)
	{
		const ServerMapList& list = kServerMapLists[gametype];
		for (int i = 0; i < list.count; i++)
		{
			if (_wcsicmp(list.maps[i].map, map.c_str()) == 0)
			{
				return i;
			}
		}
		return -1;
	}

	// what FIRST MAP shows
	std::wstring ServerMapName(const int gametype, const std::wstring& map)
	{
		const int i = map.empty() ? -1 : ServerMapIndex(gametype, map);
		return i < 0 ? L"PRESET MAP CYCLE" : std::wstring(kServerMapLists[gametype].maps[i].name);
	}

	// the most players the chosen game type allows: MISSIONS (GT_SINGLE_PLAYER, Launcher-SP-Server.cfg) is for up to
	// 4 players together
	int ServerMaxPlayersLimit()
	{
		return std::wstring(kServerGametypes[g_launcher.server.gametype].config) == L"Launcher-SP-Server.cfg" ? 4 : 32;
	}

	// Missions (GT_SINGLE_PLAYER): no bots, the level's NPCs instead (Allow NPCs)
	bool ServerIsMissions()
	{
		return ServerMaxPlayersLimit() == 4;
	}

	int ServerMaxPlayers()
	{
		return (std::min)(g_launcher.server.max_players, ServerMaxPlayersLimit());
	}

	// the choices of the arrows; -1 = what the preset says
	const int kServerBots[] = { -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 14 };
	const int kServerTimes[] = { -1, 0, 5, 10, 15, 20, 25, 30, 40, 45, 60, 90, 120 };
	const int kServerScores[] = { -1, 0, 1, 2, 3, 5, 8, 10, 15, 20, 25, 30, 40, 50, 75, 100 };

	enum ServerField { kFieldName, kFieldMotd, kFieldPassword, kFieldAdmin, kFieldCount };

	std::wstring& ServerText(const int field)
	{
		ServerOptions& o = g_launcher.server;
		switch (field)
		{
		case kFieldName: return o.hostname;
		case kFieldMotd: return o.motd;
		case kFieldPassword: return o.password;
		default: return o.admin_password;
		}
	}

	size_t ServerTextMax(const int field)
	{
		return field == kFieldMotd ? 100 : 48;
	}

	// what may go into a field: the config writes it between quotes, so no quotes or ; (a new command), no control
	// characters
	bool ServerTextChar(const wchar_t c)
	{
		return c >= 32 && c != L'"' && c != L';' && c != 127;
	}

	void LoadServerOptions()
	{
		const std::wstring ini = IniPath();
		ServerOptions& o = g_launcher.server;
		wchar_t buf[256] = {};
		GetPrivateProfileStringW(L"Server", L"Name", L"SerenityJediEngine2027", buf, 256, ini.c_str());
		o.hostname = buf;
		GetPrivateProfileStringW(L"Server", L"Motd", L"", buf, 256, ini.c_str());
		o.motd = buf;
		GetPrivateProfileStringW(L"Server", L"Password", L"", buf, 256, ini.c_str());
		o.password = buf;
		GetPrivateProfileStringW(L"Server", L"AdminPassword", L"", buf, 256, ini.c_str());
		o.admin_password = buf;
		GetPrivateProfileStringW(L"Server", L"Map", L"", buf, 256, ini.c_str());
		o.map = buf;
		o.gametype = (std::max)(0, (std::min)(kServerGametypeCount - 1, static_cast<int>(GetPrivateProfileIntW(L"Server", L"GameType", 0, ini.c_str()))));
		if (ServerMapIndex(o.gametype, o.map) < 0)
		{
			o.map.clear(); // only a map of the game type's list (the .arena files); else the preset's map cycle
		}
		o.internet = GetPrivateProfileIntW(L"Server", L"Internet", 1, ini.c_str()) != 0;
		o.max_players = (std::max)(2, (std::min)(32, static_cast<int>(GetPrivateProfileIntW(L"Server", L"MaxPlayers", 16, ini.c_str()))));
		o.bots = static_cast<int>(GetPrivateProfileIntW(L"Server", L"Bots", -1, ini.c_str()));
		o.time_limit = static_cast<int>(GetPrivateProfileIntW(L"Server", L"TimeLimit", -1, ini.c_str()));
		o.score_limit = static_cast<int>(GetPrivateProfileIntW(L"Server", L"ScoreLimit", -1, ini.c_str()));
		o.friendly_fire = (std::max)(-1, (std::min)(1, static_cast<int>(GetPrivateProfileIntW(L"Server", L"FriendlyFire", -1, ini.c_str()))));
		o.allow_npc = GetPrivateProfileIntW(L"Server", L"AllowNPC", 1, ini.c_str()) != 0;
		o.story_gear_auto = GetPrivateProfileIntW(L"Server", L"StoryGearAuto", 0, ini.c_str()) != 0;
		for (int field = 0; field < kFieldCount; field++)
		{
			std::wstring& s = ServerText(field);
			s.erase(std::remove_if(s.begin(), s.end(), [](const wchar_t c) { return !ServerTextChar(c); }), s.end());
			if (s.size() > ServerTextMax(field))
			{
				s.resize(ServerTextMax(field));
			}
		}
	}

	void SaveServerOptions()
	{
		const std::wstring ini = IniPath();
		const ServerOptions& o = g_launcher.server;
		WritePrivateProfileStringW(L"Server", L"Name", o.hostname.c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Server", L"Motd", o.motd.c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Server", L"Password", o.password.c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Server", L"AdminPassword", o.admin_password.c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Server", L"Map", o.map.c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Server", L"GameType", std::to_wstring(o.gametype).c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Server", L"Internet", o.internet ? L"1" : L"0", ini.c_str());
		WritePrivateProfileStringW(L"Server", L"MaxPlayers", std::to_wstring(o.max_players).c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Server", L"Bots", std::to_wstring(o.bots).c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Server", L"TimeLimit", std::to_wstring(o.time_limit).c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Server", L"ScoreLimit", std::to_wstring(o.score_limit).c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Server", L"FriendlyFire", std::to_wstring(o.friendly_fire).c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Server", L"AllowNPC", o.allow_npc ? L"1" : L"0", ini.c_str());
		WritePrivateProfileStringW(L"Server", L"StoryGearAuto", o.story_gear_auto ? L"1" : L"0", ini.c_str());
	}

	// a cfg value: UTF-8, between quotes (the characters that would break it never get in: ServerTextChar)
	std::string CfgValue(const std::wstring& s)
	{
		std::wstring clean;
		for (const wchar_t c : s)
		{
			if (ServerTextChar(c))
			{
				clean += c;
			}
		}
		if (clean.empty())
		{
			return "\"\"";
		}
		const int n = WideCharToMultiByte(CP_UTF8, 0, clean.c_str(), -1, nullptr, 0, nullptr, nullptr);
		std::string out(n > 0 ? n - 1 : 0, '\0');
		if (n > 1)
		{
			WideCharToMultiByte(CP_UTF8, 0, clean.c_str(), -1, &out[0], n, nullptr, nullptr);
		}
		return "\"" + out + "\"";
	}

	std::string NarrowAscii(const wchar_t* s)
	{
		std::string out;
		for (; *s; s++)
		{
			out += static_cast<char>(*s < 128 ? *s : '?');
		}
		return out;
	}

	// Writes Launcher-Host.cfg where the server reads configs (the Documents mod folder; the install's mod folder
	// when there is no Documents folder). Empty string on failure, else the file.
	std::wstring WriteHostConfig()
	{
		const ServerOptions& o = g_launcher.server;
		const ServerGametype& type = kServerGametypes[o.gametype];
		std::string cfg;
		cfg += "// Launcher-Host.cfg: written by the launcher (MULTIPLAYER > SET UP A SERVER) every time it starts a server.\n";
		cfg += "// Edits here are lost: the launcher writes it again. The server's settings are in the preset it execs\n";
		cfg += "// (Launcher-" "<type>-Server.cfg in the mod folder's pk3s).\n\n";
		cfg += "exec " + NarrowAscii(type.config) + "\n\n";
		cfg += "// the host's choices\n";
		cfg += "seta sv_hostname " + CfgValue(o.hostname.empty() ? L"SerenityJediEngine2027" : o.hostname) + "\n";
		if (!o.motd.empty())
		{
			cfg += "seta g_motd " + CfgValue(o.motd) + "\n"; // empty: the preset's
		}
		cfg += "seta g_password " + CfgValue(o.password) + "\n";
		cfg += "seta g_needpass " + std::string(o.password.empty() ? "0" : "1") + "\n";
		cfg += "seta g_adminpassword " + CfgValue(o.admin_password) + "\n";
		cfg += "seta sv_maxclients " + std::to_string(ServerMaxPlayers()) + "\n"; // MISSIONS: no more than 4
		if (o.friendly_fire >= 0)
		{
			cfg += "seta g_friendlyfire " + std::to_string(o.friendly_fire) + "\n";
		}
		if (ServerIsMissions())
		{
			cfg += "seta bot_minplayers 0\n"; // no bots on the missions
			cfg += "seta g_missionBots 0\n";  // (nor bots filling the squad)
			cfg += "seta g_missionMaxPlayers " + std::to_string(ServerMaxPlayers()) + "\n"; // the squad: the players
			cfg += "seta g_allowNPC " + std::string(o.allow_npc ? "1" : "0") + "\n";
			cfg += "seta g_missionStoryGearAuto " + std::string(o.story_gear_auto ? "1" : "0") + "\n";
			cfg += "seta g_missionCutscenes 0\n"; // an online / dedicated mission: no cutscenes,
			cfg += "seta g_missionSkipIntro 1\n"; // and the map intros skipped
		}
		else if (o.bots >= 0)
		{
			cfg += "seta bot_minplayers " + std::to_string(o.bots) + "\n";
		}
		if (o.time_limit >= 0)
		{
			cfg += "seta timelimit " + std::to_string(o.time_limit) + "\n";
		}
		if (o.score_limit >= 0 && type.score[0])
		{
			cfg += "seta " + NarrowAscii(type.score) + " " + std::to_string(o.score_limit) + "\n";
		}
		cfg += "\n// start: the map the host chose, else the preset's map cycle\n";
		if (!o.map.empty() && ServerMapIndex(o.gametype, o.map) >= 0)
		{
			std::string map = CfgValue(o.map);
			map = map.substr(1, map.size() - 2); // map takes the name without quotes
			cfg += "map " + map + "\n";
		}
		else
		{
			cfg += "vstr d1\n";
		}

		std::wstring dir = HomeModFolder();
		if (!dir.empty())
		{
			SHCreateDirectoryExW(nullptr, dir.c_str(), nullptr); // the game makes it the first time it runs
		}
		if (dir.empty() || !PathIsDirectoryW(dir.c_str()))
		{
			dir = ModFolderPath();
		}
		const std::wstring file = dir + L"\\" + kHostConfig;
		const HANDLE h = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (h == INVALID_HANDLE_VALUE)
		{
			return {};
		}
		DWORD written = 0;
		const bool ok = WriteFile(h, cfg.data(), static_cast<DWORD>(cfg.size()), &written, nullptr) && written == cfg.size();
		CloseHandle(h);
		return ok ? file : std::wstring();
	}

	// steps through a list of values (wraps around)
	int StepIn(const int* list, const int count, const int value, const int dir)
	{
		int at = 0;
		for (int i = 0; i < count; i++)
		{
			if (list[i] == value)
			{
				at = i;
				break;
			}
		}
		return list[(at + dir + count) % count];
	}

	std::wstring PresetOr(const int value, const wchar_t* none, const wchar_t* unit = L"")
	{
		return value < 0 ? L"PRESET" : value == 0 ? std::wstring(none) : std::to_wstring(value) + unit;
	}

	// a text field: click to type; Tab goes to the next one, Enter, Esc or a click elsewhere ends
	void DrawTextField(Gdiplus::Graphics& g, const RECT& r, const int field, const wchar_t* placeholder, const bool secret)
	{
		const int id = kHitSrvField + field;
		AddHot(r, id);
		const bool focus = g_launcher.server_focus == field;
		const bool lit = g_launcher.hover == id;
		const Gdiplus::RectF box = ToRectF(r);
		const Gdiplus::SolidBrush fill(focus ? Gdiplus::Color(225, 10, 26, 52) : Gdiplus::Color(170, 4, 10, 22));
		g.FillRectangle(&fill, box);
		Gdiplus::Pen edge(focus || lit ? kEdgeLit : kEdgeColor, focus ? 1.5f : 1.0f);
		g.DrawRectangle(&edge, Gdiplus::RectF(box.X, box.Y, box.Width - 1.0f, box.Height - 1.0f));
		const std::wstring& value = ServerText(field);
		std::wstring shown = secret ? std::wstring(value.size(), L'\x2022') : value;
		const Gdiplus::Font font(GetFonts().Ui(), 10.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
		const Gdiplus::RectF text_box(box.X + 8.0f, box.Y, box.Width - 16.0f, box.Height);
		Gdiplus::RectF bounds;
		auto width = [&](const std::wstring& s)
			{
				if (s.empty())
				{
					return 0.0f;
				}
				Gdiplus::StringFormat fmt(Gdiplus::StringFormat::GenericTypographic());
				fmt.SetFormatFlags(fmt.GetFormatFlags() | Gdiplus::StringFormatFlagsMeasureTrailingSpaces);
				g.MeasureString(s.c_str(), -1, &font, Gdiplus::PointF(0, 0), &fmt, &bounds);
				return bounds.Width;
			};
		while (shown.size() > 1 && width(shown) > text_box.Width - 4.0f)
		{
			shown.erase(0, 1); // the end stays in view while typing
		}
		if (value.empty() && !focus)
		{
			Text(g, placeholder, font, kDimText, text_box, Gdiplus::StringAlignmentNear, Gdiplus::StringAlignmentCenter, true);
		}
		else
		{
			Gdiplus::StringFormat fmt(Gdiplus::StringFormat::GenericTypographic());
			fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
			fmt.SetFormatFlags(fmt.GetFormatFlags() | Gdiplus::StringFormatFlagsNoWrap);
			const Gdiplus::SolidBrush brush(kTextLit);
			g.DrawString(shown.c_str(), -1, &font, text_box, &fmt, &brush);
		}
		if (focus)
		{
			const Gdiplus::SolidBrush caret(kTextLit);
			const Gdiplus::REAL cx = text_box.X + (std::min)(text_box.Width, width(shown)) + 1.0f;
			g.FillRectangle(&caret, cx, box.Y + (box.Height - 16.0f) / 2.0f, 1.3f, 16.0f);
		}
	}

	// < value > (as Resolution in SETTINGS)
	void DrawStepper(Gdiplus::Graphics& g, const int x, const int y, const int w, const std::wstring& text, const int prev_id)
	{
		DrawArrow(g, MakeRect(x, y, 32, 30), false, prev_id);
		DrawArrow(g, MakeRect(x + w - 32, y, 32, 30), true, prev_id + 1);
		const RECT mid = MakeRect(x + 32, y, w - 64, 30);
		const Gdiplus::SolidBrush fill(Gdiplus::Color(170, 4, 10, 22));
		g.FillRectangle(&fill, ToRectF(mid));
		Gdiplus::Pen edge(kEdgeColor, 1.0f);
		g.DrawRectangle(&edge, ToRectF(MakeRect(x, y, w - 1, 29)));
		const Gdiplus::Font font(GetFonts().Serif(), 10.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
		Text(g, text, font, kTextLit, ToRectF(mid), Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter, true);
	}

	constexpr int kMapListRows = 12;
	constexpr int kMapListRowH = 24;

	// the open First map list, over the page: the preset's map cycle, then the maps of the game type (the wheel scrolls)
	void DrawServerMapList(Gdiplus::Graphics& g, const int x, const int y, const int w)
	{
		const int gametype = g_launcher.server.gametype;
		const ServerMapList& list = kServerMapLists[gametype];
		const int count = list.count + 1;
		const int rows = (std::min)(kMapListRows, count);
		g_launcher.map_scroll = (std::max)(0, (std::min)(count - rows, g_launcher.map_scroll));
		AddHot(MakeRect(0, 0, kWidth, kHeight), kHitSrvMapClose); // a click anywhere else closes it
		const RECT box = MakeRect(x, y, w, rows * kMapListRowH + 2);
		const Gdiplus::SolidBrush back(Gdiplus::Color(245, 4, 10, 22));
		g.FillRectangle(&back, ToRectF(box));
		const int chosen = g_launcher.server.map.empty() ? 0 : ServerMapIndex(gametype, g_launcher.server.map) + 1;
		const Gdiplus::Font font(GetFonts().Ui(), 9.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
		const Gdiplus::Font file_font(GetFonts().Ui(), 8.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
		const bool scrolls = count > rows;
		const int text_w = w - (scrolls ? 10 : 0);
		for (int r = 0; r < rows; r++)
		{
			const int i = g_launcher.map_scroll + r;
			const RECT row = MakeRect(x + 1, y + 1 + r * kMapListRowH, text_w - 2, kMapListRowH);
			const int id = kHitSrvMapRow + i;
			AddHot(row, id);
			const bool lit = g_launcher.hover == id;
			if (i == chosen || lit)
			{
				const Gdiplus::SolidBrush fill(i == chosen ? Gdiplus::Color(235, 24, 74, 140) : Gdiplus::Color(200, 16, 34, 64));
				g.FillRectangle(&fill, ToRectF(row));
			}
			const Gdiplus::RectF text(static_cast<Gdiplus::REAL>(row.left + 8), static_cast<Gdiplus::REAL>(row.top),
				static_cast<Gdiplus::REAL>(row.right - row.left - 16), static_cast<Gdiplus::REAL>(kMapListRowH));
			if (i == 0)
			{
				Text(g, L"PRESET MAP CYCLE", font, i == chosen || lit ? kTextLit : kTextColor, text,
					Gdiplus::StringAlignmentNear, Gdiplus::StringAlignmentCenter, true);
				continue;
			}
			const ServerMap& map = list.maps[i - 1];
			const Gdiplus::RectF name_box(text.X, text.Y, text.Width * 0.62f, text.Height);
			const Gdiplus::RectF file_box(text.X + text.Width * 0.62f + 6.0f, text.Y, text.Width * 0.38f - 6.0f, text.Height);
			Text(g, map.name, font, i == chosen || lit ? kTextLit : kTextColor, name_box,
				Gdiplus::StringAlignmentNear, Gdiplus::StringAlignmentCenter, true);
			Text(g, map.map, file_font, kDimText, file_box, Gdiplus::StringAlignmentFar, Gdiplus::StringAlignmentCenter, true);
		}
		if (scrolls)
		{
			const int track_h = rows * kMapListRowH;
			const int thumb_h = (std::max)(18, track_h * rows / count);
			const int thumb_y = y + 1 + (track_h - thumb_h) * g_launcher.map_scroll / (count - rows);
			const Gdiplus::SolidBrush thumb(kEdgeLit);
			g.FillRectangle(&thumb, static_cast<Gdiplus::REAL>(x + w - 7), static_cast<Gdiplus::REAL>(thumb_y), 4.0f,
				static_cast<Gdiplus::REAL>(thumb_h));
		}
		Gdiplus::Pen edge(kEdgeLit, 1.0f);
		g.DrawRectangle(&edge, Gdiplus::RectF(static_cast<Gdiplus::REAL>(box.left), static_cast<Gdiplus::REAL>(box.top),
			static_cast<Gdiplus::REAL>(w - 1), static_cast<Gdiplus::REAL>(box.bottom - box.top - 1)));
	}

	// FIRST MAP < >: the previous / next of the game type's list (the preset's map cycle first)
	void StepServerMap(const int dir)
	{
		ServerOptions& o = g_launcher.server;
		const ServerMapList& list = kServerMapLists[o.gametype];
		const int count = list.count + 1;
		const int at = o.map.empty() ? 0 : ServerMapIndex(o.gametype, o.map) + 1;
		const int next = (at + dir + count) % count;
		o.map = next == 0 ? std::wstring() : std::wstring(list.maps[next - 1].map);
	}

	void DrawServer(Gdiplus::Graphics& g)
	{
		const ServerOptions& o = g_launcher.server;
		const ServerGametype& type = kServerGametypes[o.gametype];
		DrawPanel(g, L"SET UP A SERVER");
		const int y0 = kPanel.top + 82;
		constexpr int label_w = 150;
		constexpr int control_w = kColumnWidth - label_w;
		const int lc = kColumnLeft + label_w, rc = kColumnRight + label_w;
		const int step = 46;

		// the server
		Heading(g, L"SERVER", kColumnLeft, y0, kColumnWidth);
		int y = y0 + 44;
		RowLabel(g, L"Server name", kColumnLeft, y, label_w);
		DrawTextField(g, MakeRect(lc, y, control_w, 30), kFieldName, L"SerenityJediEngine2027", false);
		y += step;
		RowLabel(g, L"Message of the day", kColumnLeft, y, label_w);
		DrawTextField(g, MakeRect(lc, y, control_w, 30), kFieldMotd, L"The preset's", false);
		y += step;
		RowLabel(g, L"Server password", kColumnLeft, y, label_w);
		DrawTextField(g, MakeRect(lc, y, control_w, 30), kFieldPassword, L"None: anyone can join", true);
		y += step;
		RowLabel(g, L"Admin password", kColumnLeft, y, label_w);
		DrawTextField(g, MakeRect(lc, y, control_w, 30), kFieldAdmin, L"None: no admin login", true);
		y += step;
		RowLabel(g, L"Visibility", kColumnLeft, y, label_w);
		DrawChoice(g, MakeRect(lc, y, control_w, 30), L"LAN", L"INTERNET", o.internet, kHitSrvLan, kHitSrvNet);
		y += step;
		RowLabel(g, ServerMaxPlayersLimit() < 32 ? L"Max players (4 max)" : L"Max players", kColumnLeft, y, label_w);
		DrawStepper(g, lc, y, control_w, std::to_wstring(ServerMaxPlayers()), kHitSrvMaxPrev);

		// the game
		Heading(g, L"GAME", kColumnRight, y0, kColumnWidth);
		y = y0 + 44;
		RowLabel(g, L"Game type", kColumnRight, y, label_w);
		DrawStepper(g, rc, y, control_w, type.name, kHitSrvTypePrev);
		y += step;
		RowLabel(g, L"First map", kColumnRight, y, label_w);
		DrawStepper(g, rc, y, control_w, ServerMapName(o.gametype, o.map), kHitSrvMapPrev);
		AddHot(MakeRect(rc + 32, y, control_w - 64, 30), kHitSrvMapOpen); // the name opens the list
		const int map_y = y;
		y += step;
		if (ServerIsMissions())
		{
			// no bots on the missions: the level's own NPCs (g_allowNPC; OFF: only the NPCs the mission needs)
			RowLabel(g, L"Allow NPCs", kColumnRight, y, label_w);
			DrawChoice(g, MakeRect(rc, y, control_w, 30), L"OFF", L"ON", o.allow_npc, kHitSrvNpcOff, kHitSrvNpcOn);
		}
		else
		{
			RowLabel(g, L"Bots", kColumnRight, y, label_w);
			DrawStepper(g, rc, y, control_w, PresetOr(o.bots, L"NONE"), kHitSrvBotsPrev);
		}
		y += step;
		RowLabel(g, L"Time limit", kColumnRight, y, label_w);
		DrawStepper(g, rc, y, control_w, PresetOr(o.time_limit, L"NONE", L" MIN"), kHitSrvTimePrev);
		y += step;
		if (ServerIsMissions())
		{
			RowLabel(g, L"Story gear", kColumnRight, y, label_w);
			DrawChoice(g, MakeRect(rc, y, control_w, 30), L"OFF", L"ON", o.story_gear_auto,
				kHitSrvStoryGearOff, kHitSrvStoryGearOn);
		}
		else
		{
			const std::wstring score = type.score;
			RowLabel(g, score == L"capturelimit" ? L"Capture limit" : score == L"duel_fraglimit" ? L"Duel rounds" : L"Score limit",
				kColumnRight, y, label_w);
			if (score.empty())
			{
				const Gdiplus::Font note(GetFonts().Ui(), 9.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
				Text(g, L"None for this game type", note, kDimText, ToRectF(MakeRect(rc, y, control_w, 30)),
					Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter, true);
			}
			else
			{
				DrawStepper(g, rc, y, control_w, PresetOr(o.score_limit, L"NONE"), kHitSrvScorePrev);
			}
		}
		y += step;
		RowLabel(g, L"Friendly fire", kColumnRight, y, label_w);
		DrawStepper(g, rc, y, control_w, o.friendly_fire < 0 ? L"PRESET" : o.friendly_fire ? L"ON" : L"OFF", kHitSrvFfPrev);

		// what the game type is, and its preset
		{
			const Gdiplus::Font note(GetFonts().Ui(), 9.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
			Text(g, std::wstring(type.about) + L"  Preset: " + type.config + L".  PRESET: what the preset sets.", note, kDimText,
				Gdiplus::RectF(static_cast<Gdiplus::REAL>(kColumnLeft), static_cast<Gdiplus::REAL>(y + 40),
					static_cast<Gdiplus::REAL>(kColumnRight + kColumnWidth - kColumnLeft), 20.0f),
				Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentNear, true);
		}

		// DEFAULTS, BACK and START SERVER
		const int by = kPanel.bottom - 54;
		DrawBarButton(g, MakeRect(kColumnLeft, by, 200, 34), L"DEFAULTS", kHitSrvDefaults, 12.0f);
		DrawBack(g);
		DrawBarButton(g, MakeRect(kColumnRight + kColumnWidth - 220, by, 220, 34), L"START SERVER", kHitSrvStart, 13.0f, true);

		if (g_launcher.map_open)
		{
			DrawServerMapList(g, rc, map_y + 30, control_w);
		}
	}

	void DrawUpdates(Gdiplus::Graphics& g)
	{
		DrawPanel(g, L"UPDATES");
		const int x = 184, w = kWidth - 2 * x;
		int y = kPanel.top + 86;
		const Gdiplus::Font label(GetFonts().Serif(), 11.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
		const Gdiplus::Font body(GetFonts().Ui(), 11.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
		const Gdiplus::Font note(GetFonts().Ui(), 9.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);

		int build = 0;
		const std::wstring build_date = BuildDate(&build);
		Text(g, L"THIS BUILD", label, kTextColor, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x), static_cast<Gdiplus::REAL>(y), 200.0f, 26.0f));
		Text(g, build_date.empty() ? std::wstring(VersionText()) : DateText(build_date) + L"   (build " + std::to_wstring(build) + L")",
			body, kBodyText, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x + 210), static_cast<Gdiplus::REAL>(y), static_cast<Gdiplus::REAL>(w - 210), 26.0f));
		y += 40;
		Text(g, L"ON MODDB", label, kTextColor, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x), static_cast<Gdiplus::REAL>(y), 200.0f, 26.0f));
		const ModdbResult& m = g_launcher.moddb;
		std::wstring moddb_text;
		Gdiplus::Color moddb_color = kBodyText;
		if (g_launcher.moddb_running)
		{
			moddb_text = L"Looking at the SerenityJediEngine downloads on ModDB ...";
		}
		else if (!g_launcher.moddb_done)
		{
			moddb_text = L"Not looked at yet: press LOOK AGAIN, or open the downloads page.";
		}
		else if (!m.ok)
		{
			moddb_text = L"Could not read the ModDB downloads page (no connection, or ModDB changed its page). Open it to look for a newer download.";
			moddb_color = kDimText;
		}
		else
		{
			moddb_text = L"Newest download: " + m.title + L", added " + DateText(m.date) + L".";
		}
		Text(g, moddb_text, body, moddb_color, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x + 210), static_cast<Gdiplus::REAL>(y),
			static_cast<Gdiplus::REAL>(w - 210), 52.0f));
		y += 72;

		// the verdict
		const bool newer = NewerOnModdb();
		const bool known = g_launcher.moddb_done && m.ok && !g_launcher.moddb_running;
		if (known)
		{
			const Gdiplus::Color color = newer ? kAmber : kBlue;
			DrawMark(g, static_cast<Gdiplus::REAL>(x), static_cast<Gdiplus::REAL>(y + 2), !newer, color);
			const Gdiplus::Font big(GetFonts().Serif(), 13.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
			Text(g, newer ? L"A NEWER DOWNLOAD IS ON MODDB" : L"YOU HAVE THE NEWEST BUILD", big, color,
				Gdiplus::RectF(static_cast<Gdiplus::REAL>(x + 34), static_cast<Gdiplus::REAL>(y), static_cast<Gdiplus::REAL>(w - 34), 28.0f),
				Gdiplus::StringAlignmentNear, Gdiplus::StringAlignmentCenter, true);
			y += 40;
		}
		Text(g, L"SerenityJediEngine updates are released on ModDB. Download the newest version there and install it "
			L"over this one (the SerenityJediEngine2027 folder must then hold exactly the new release's files).",
			note, kDimText, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x), static_cast<Gdiplus::REAL>(y), static_cast<Gdiplus::REAL>(w), 44.0f));

		const int by = kPanel.bottom - 150;
		DrawBarButton(g, MakeRect(kWidth / 2 - 290, by, 300, 36), L"OPEN THE DOWNLOADS", kHitDownloads, 12.0f, newer);
		DrawBarButton(g, MakeRect(kWidth / 2 + 30, by, 260, 36), g_launcher.moddb_running ? L"LOOKING ..." : L"LOOK AGAIN", kHitCheckModdb, 12.0f);
		int px = kWidth / 2 - 120;
		px += DrawPill(g, px, by + 52, L"MODDB PAGE", kHitModdb) + 12;
		DrawPill(g, px, by + 52, L"YOUTUBE VIDEOS", kHitYoutube);
		DrawBack(g);
	}

	constexpr int kListTop = 200;
	constexpr int kRowH = 26;
	constexpr int kListRows = 9;

	void DrawInstall(Gdiplus::Graphics& g)
	{
		const CheckResult& c = g_launcher.check;
		const bool ok = c.Ok();
		DrawPanel(g, L"INSTALLATION CHECK");
		const int x = 144, w = kWidth - 2 * x;
		const int y = kPanel.top + 76;
		const Gdiplus::Font big(GetFonts().Serif(), 13.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
		const Gdiplus::Font body(GetFonts().Ui(), 10.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
		const Gdiplus::Font small_text(GetFonts().Ui(), 9.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
		const Gdiplus::Color bad = kEnforceCheck ? kRed : kAmber;

		std::wstring headline, explain;
		if (c.no_list)
		{
			headline = L"THE LAUNCHER'S FILE LIST IS MISSING";
			explain = L"This launcher was built without texts/AllowedFiles.txt. Download SerenityJediEngine again from ModDB.";
		}
		else if (c.no_folder)
		{
			headline = L"NO SERENITYJEDIENGINE2027 FOLDER";
			explain = L"The launcher must be in the game folder, next to the SerenityJediEngine2027 folder:\n" + ModFolderPath();
		}
		else if (ok)
		{
			headline = L"ALL THE MOD'S FILES ARE IN PLACE";
			explain = L"The SerenityJediEngine2027 folder holds the " + std::to_wstring(c.allowed) +
				L" files of this release and nothing else.";
		}
		else
		{
			const int extra = CountProblems(Problem::Extra), missing = CountProblems(Problem::Missing);
			headline = kEnforceCheck ? L"SERENITYJEDIENGINE CAN'T START YET" : L"THE MOD FOLDER IS NOT AS RELEASED";
			if (extra)
			{
				explain = L"Only SerenityJediEngine's own files may be in the SerenityJediEngine2027 folder. Remove the "
					L"files and folders marked EXTRA (other mods' .pk3 files included)";
				explain += missing ? L", and install SerenityJediEngine again from ModDB to bring back the ones marked MISSING." : L".";
			}
			else
			{
				explain = L"Files of the mod are missing. Install SerenityJediEngine again from ModDB to bring back the ones marked MISSING.";
			}
			explain += kEnforceCheck ? L" Then press CHECK AGAIN." : L" (Debug build: the game starts anyway.)";
		}
		DrawMark(g, static_cast<Gdiplus::REAL>(x), static_cast<Gdiplus::REAL>(y + 3), ok, ok ? kBlue : bad);
		Text(g, headline, big, ok ? kBlue : bad, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x + 34), static_cast<Gdiplus::REAL>(y),
			static_cast<Gdiplus::REAL>(w - 34), 28.0f), Gdiplus::StringAlignmentNear, Gdiplus::StringAlignmentCenter, true);
		Text(g, explain, body, kBodyText, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x), static_cast<Gdiplus::REAL>(y + 34),
			static_cast<Gdiplus::REAL>(w), 50.0f));

		// the list
		const RECT list = MakeRect(x, kListTop + 8, w, kListRows * kRowH + 8);
		AddHot(list, kHitList);
		const Gdiplus::SolidBrush list_fill(Gdiplus::Color(150, 0, 0, 0));
		g.FillRectangle(&list_fill, ToRectF(list));
		Gdiplus::Pen list_edge(Gdiplus::Color(90, 70, 130, 200), 1.0f);
		g.DrawRectangle(&list_edge, ToRectF(MakeRect(list.left, list.top, w - 1, list.bottom - list.top - 1)));
		const int count = static_cast<int>(c.items.size());
		const int max_scroll = (std::max)(0, count - kListRows);
		g_launcher.list_scroll = (std::max)(0, (std::min)(g_launcher.list_scroll, max_scroll));
		if (count == 0)
		{
			Text(g, ok ? L"Folder: " + ModFolderPath() : std::wstring(), small_text, kDimText, ToRectF(list),
				Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter, true);
		}
		const Gdiplus::Font tag_font(GetFonts().Ui(), 7.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
		for (int i = 0; i < kListRows && g_launcher.list_scroll + i < count; i++)
		{
			const CheckItem& item = c.items[g_launcher.list_scroll + i];
			const Gdiplus::REAL ry = static_cast<Gdiplus::REAL>(list.top + 4 + i * kRowH);
			const Gdiplus::Color color = item.problem == Problem::Extra ? bad : kAmber;
			Gdiplus::GraphicsPath tag;
			AddRoundRect(tag, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x + 10), ry + 4, 64.0f, 18.0f), 4.0f);
			const Gdiplus::SolidBrush tag_fill(Gdiplus::Color(60, color.GetR(), color.GetG(), color.GetB()));
			g.FillPath(&tag_fill, &tag);
			Gdiplus::Pen tag_edge(color, 1.0f);
			g.DrawPath(&tag_edge, &tag);
			Text(g, item.problem == Problem::Extra ? L"EXTRA" : L"MISSING", tag_font, color,
				Gdiplus::RectF(static_cast<Gdiplus::REAL>(x + 10), ry + 4, 64.0f, 18.0f), Gdiplus::StringAlignmentCenter,
				Gdiplus::StringAlignmentCenter, true);
			const std::wstring shown = item.path.back() == L'\\' ? item.path + L"   (folder)" : item.path;
			Text(g, shown, body, kBodyText, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x + 86), ry, static_cast<Gdiplus::REAL>(w - 100),
				static_cast<Gdiplus::REAL>(kRowH)), Gdiplus::StringAlignmentNear, Gdiplus::StringAlignmentCenter, true);
		}
		if (max_scroll > 0)
		{
			// a thin scroll bar on the right
			const Gdiplus::REAL track_h = static_cast<Gdiplus::REAL>(list.bottom - list.top - 8);
			const Gdiplus::REAL thumb_h = (std::max)(24.0f, track_h * kListRows / count);
			const Gdiplus::REAL thumb_y = list.top + 4 + (track_h - thumb_h) * g_launcher.list_scroll / max_scroll;
			const Gdiplus::SolidBrush thumb(Gdiplus::Color(180, 90, 150, 220));
			g.FillRectangle(&thumb, static_cast<Gdiplus::REAL>(list.right - 7), thumb_y, 3.0f, thumb_h);
			Text(g, L"Scroll for all " + std::to_wstring(count) + L".", small_text, kDimText,
				Gdiplus::RectF(static_cast<Gdiplus::REAL>(x), static_cast<Gdiplus::REAL>(list.bottom + 2),
					static_cast<Gdiplus::REAL>(w), 20.0f), Gdiplus::StringAlignmentFar);
		}

		// what to do
		const int by = kPanel.bottom - 104;
		const int pending = g_launcher.pending_start;
		if (pending && ok)
		{
			const wchar_t* const label = pending == 1 ? L"START SINGLEPLAYER" : pending == 2 ? L"START MULTIPLAYER" : L"START SERVER";
			DrawBarButton(g, MakeRect(kWidth / 2 - 330, by, 210, 36), L"CHECK AGAIN", kHitCheckAgain, 12.0f);
			DrawBarButton(g, MakeRect(kWidth / 2 - 105, by, 210, 36), L"OPEN FOLDER", kHitOpenFolder, 12.0f);
			DrawBarButton(g, MakeRect(kWidth / 2 + 120, by, 210, 36), label, kHitStartPending, 12.0f, true);
		}
		else
		{
			DrawBarButton(g, MakeRect(kWidth / 2 - 230, by, 220, 36), L"CHECK AGAIN", kHitCheckAgain, 12.0f, !ok);
			DrawBarButton(g, MakeRect(kWidth / 2 + 10, by, 220, 36), L"OPEN FOLDER", kHitOpenFolder, 12.0f);
		}
		DrawBack(g);
	}

	void DrawWindowButtons(Gdiplus::Graphics& g)
	{
		const Gdiplus::Color blue(220, 90, 150, 220);
		const Gdiplus::Color bright(255, 150, 210, 255);
		AddHot(MusicRect(), kHitMusic);
		AddHot(MinimiseRect(), kHitMinimise);
		AddHot(CloseRect(), kHitClose);

		// speaker: waves when the music is on, a cross when it is off
		const RECT s = MusicRect();
		Gdiplus::Pen music_pen(g_launcher.hover == kHitMusic ? bright : blue, 2);
		const Gdiplus::REAL sx = static_cast<Gdiplus::REAL>(s.left);
		const Gdiplus::REAL sy = static_cast<Gdiplus::REAL>(s.top);
		g.DrawEllipse(&music_pen, sx, sy, 20.0f, 20.0f);
		const Gdiplus::PointF speaker[] = {
			{ sx + 4.5f, sy + 8.0f },{ sx + 7.5f, sy + 8.0f },{ sx + 11.0f, sy + 5.0f },
			{ sx + 11.0f, sy + 15.0f },{ sx + 7.5f, sy + 12.0f },{ sx + 4.5f, sy + 12.0f } };
		Gdiplus::Pen thin_pen(g_launcher.hover == kHitMusic ? bright : blue, 1.5f);
		g.DrawPolygon(&thin_pen, speaker, 6);
		if (g_launcher.settings.music)
		{
			g.DrawArc(&thin_pen, sx + 9.0f, sy + 7.0f, 6.0f, 6.0f, -60.0f, 120.0f);
			g.DrawArc(&thin_pen, sx + 8.0f, sy + 4.5f, 9.5f, 11.0f, -60.0f, 120.0f);
		}
		else
		{
			g.DrawLine(&thin_pen, sx + 13.0f, sy + 8.0f, sx + 17.0f, sy + 12.0f);
			g.DrawLine(&thin_pen, sx + 17.0f, sy + 8.0f, sx + 13.0f, sy + 12.0f);
		}

		const RECT m = MinimiseRect();
		Gdiplus::Pen min_pen(g_launcher.hover == kHitMinimise ? bright : blue, 2);
		g.DrawEllipse(&min_pen, static_cast<INT>(m.left), static_cast<INT>(m.top), 20, 20);
		g.DrawLine(&min_pen, static_cast<INT>(m.left + 5), static_cast<INT>(m.top + 10), static_cast<INT>(m.left + 15), static_cast<INT>(m.top + 10));

		const RECT c = CloseRect();
		Gdiplus::Pen close_pen(g_launcher.hover == kHitClose ? bright : blue, 2);
		g.DrawEllipse(&close_pen, static_cast<INT>(c.left), static_cast<INT>(c.top), 20, 20);
		g.DrawLine(&close_pen, static_cast<INT>(c.left + 5), static_cast<INT>(c.top + 5), static_cast<INT>(c.left + 15), static_cast<INT>(c.top + 15));
		g.DrawLine(&close_pen, static_cast<INT>(c.left + 15), static_cast<INT>(c.top + 5), static_cast<INT>(c.left + 5), static_cast<INT>(c.top + 15));
	}

	void Paint(const HWND hwnd)
	{
		PAINTSTRUCT ps;
		const HDC hdc = BeginPaint(hwnd, &ps);
		g_launcher.hot.clear();

		// draw into a back buffer, then copy it in one go (no flicker)
		// (it starts as a copy of the background)
		std::unique_ptr<Gdiplus::Bitmap> buffer;
		if (g_launcher.background)
		{
			buffer.reset(g_launcher.background->Clone(0, 0, kWidth, kHeight, PixelFormat32bppARGB));
		}
		const bool has_background = buffer != nullptr;
		if (!has_background)
		{
			buffer = std::make_unique<Gdiplus::Bitmap>(kWidth, kHeight, PixelFormat32bppARGB);
		}
		{
			Gdiplus::Graphics g(buffer.get());
			g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
			g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
			g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);

			if (!has_background)
			{
				g.Clear(Gdiplus::Color(255, 0, 0, 0));
			}

			const Page page = g_launcher.page;
			if (page == Page::Main || page == Page::Multiplayer)
			{
				for (int i = 0; i < ButtonCount(); i++)
				{
					DrawBarButton(g, ButtonRect(i), ButtonLabel(i), i);
				}
				// the links, bottom left
				int x = 12;
				x += DrawPill(g, x, kHeight - 34, L"UPDATES", kHitUpdates, UpdateDot()) + 8;
				x += DrawPill(g, x, kHeight - 34, L"MODDB", kHitModdb) + 8;
				DrawPill(g, x, kHeight - 34, L"YOUTUBE", kHitYoutube);
			}
			else if (page == Page::Settings)
			{
				DrawSettings(g);
			}
			else if (page == Page::Updates)
			{
				DrawUpdates(g);
			}
			else if (page == Page::Server)
			{
				DrawServer(g);
			}
			else
			{
				DrawInstall(g);
			}

			DrawWindowButtons(g);

			const Gdiplus::Font version_font(GetFonts().Ui(), 8, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
			Text(g, VersionText(), version_font, Gdiplus::Color(160, 200, 200, 200), Gdiplus::RectF(0, kHeight - 20, kWidth - 10, 20),
				Gdiplus::StringAlignmentFar);
		}

		// copy the finished frame 1:1, no filtering
		Gdiplus::Graphics screen(hdc);
		screen.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
		screen.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
		screen.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
		screen.DrawImage(buffer.get(), 0, 0, kWidth, kHeight);
		EndPaint(hwnd, &ps);
	}

	// ------------------------------------------------------------------------------------------
	// Starting the game
	// ------------------------------------------------------------------------------------------

	bool StartGame(const HWND hwnd, const bool multiplayer)
	{
		const Settings& s = g_launcher.settings;
		const std::wstring exe = g_launcher.folder + L"\\" + (multiplayer ? kMPExe : kSPExe);
		if (!PathFileExistsW(exe.c_str()))
		{
			const std::wstring msg = L"Could not find " + exe + L"\n\nThe launcher must be in the SerenityJediEngine2027 game folder.";
			MessageBoxW(hwnd, msg.c_str(), L"SerenityJediEngine2027", MB_OK | MB_ICONERROR);
			return false;
		}

		// "+set" on the command line overrides the values in the configs (they are the configs' own values unless
		// SETTINGS changed them, and then it wrote them into the configs too)
		std::wstring cmd = L"\"" + exe + L"\"";
		for (const auto& kv : GameConfigValues(multiplayer))
		{
			cmd += L" +set " + std::wstring(kv.first.begin(), kv.first.end()) + L" " + std::wstring(kv.second.begin(), kv.second.end());
		}
		cmd += s.controller ? L" +set in_joystick 1" : L" +set in_joystick 0";

		SetEnvironmentVariableW(kLauncherEnv, kLauncherToken); // the game inherits it: lets a release build start

		STARTUPINFOW si = { sizeof(si) };
		PROCESS_INFORMATION pi = {};
		std::wstring cmd_buffer = cmd; // CreateProcessW may write into it
		if (!CreateProcessW(exe.c_str(), &cmd_buffer[0], nullptr, nullptr, FALSE, 0, nullptr, g_launcher.folder.c_str(), &si, &pi))
		{
			MessageBoxW(hwnd, (L"Could not start " + exe).c_str(), L"SerenityJediEngine2027", MB_OK | MB_ICONERROR);
			return false;
		}
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
		return true;
	}

	// Runs the dedicated server batch file in a console window of its own. The batch file is built into the launcher
	// (IDR_SERVER_BAT, texts/Launcher-Server.bat) so players do not see or edit it: it is written to %TEMP% and run with
	// the game folder as the current folder. It restarts the server when it crashes; closing its window stops it.
	// config: the cfg the server execs (SET UP A SERVER: Launcher-Host.cfg); internet: dedicated 2, else 1 (LAN). The
	// bat reads both from SJE_SERVER_CFG / SJE_SERVER_DED, which the server's cmd inherits.
	bool StartServer(const HWND hwnd, const std::wstring& config, const bool internet)
	{
		const std::wstring dedExe = g_launcher.folder + L"\\" + kDedExe;
		if (!PathFileExistsW(dedExe.c_str()))
		{
			const std::wstring msg = L"Could not find " + dedExe + L"\n\nThe launcher must be in the SerenityJediEngine2027 game folder.";
			MessageBoxW(hwnd, msg.c_str(), L"SerenityJediEngine2027", MB_OK | MB_ICONERROR);
			return false;
		}
		const std::wstring bat = WriteResourceToTemp(IDR_SERVER_BAT, kServerBat);
		if (bat.empty())
		{
			MessageBoxW(hwnd, L"Could not write the server batch file to the temp folder.", L"SerenityJediEngine2027", MB_OK | MB_ICONERROR);
			return false;
		}

		wchar_t comspec[MAX_PATH] = {};
		if (!GetEnvironmentVariableW(L"ComSpec", comspec, MAX_PATH))
		{
			GetSystemDirectoryW(comspec, MAX_PATH);
			wcscat_s(comspec, L"\\cmd.exe");
		}
		// cmd /c ""<bat>"": the outer quotes are cmd's, the inner ones keep the spaces in the path
		std::wstring cmd = L"\"" + std::wstring(comspec) + L"\" /c \"\"" + bat + L"\"\"";

		SetEnvironmentVariableW(kLauncherEnv, kLauncherToken); // the server inherits it, as the game does
		SetEnvironmentVariableW(L"SJE_SERVER_CFG", config.c_str());
		SetEnvironmentVariableW(L"SJE_SERVER_DED", internet ? L"2" : L"1");

		STARTUPINFOW si = { sizeof(si) };
		PROCESS_INFORMATION pi = {};
		if (!CreateProcessW(comspec, &cmd[0], nullptr, nullptr, FALSE, CREATE_NEW_CONSOLE, nullptr, g_launcher.folder.c_str(), &si, &pi))
		{
			MessageBoxW(hwnd, (L"Could not start the server (" + bat + L")").c_str(), L"SerenityJediEngine2027", MB_OK | MB_ICONERROR);
			return false;
		}
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
		return true;
	}

	void RunCheckWithCursor()
	{
		const HCURSOR old = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
		RunCheck();
		SetCursor(old);
	}

	// what: 1 singleplayer, 2 multiplayer, 3 the dedicated server. A release build checks the mod folder first and
	// shows INSTALLATION CHECK instead when it isn't as released.
	void TryStart(const HWND hwnd, const int what)
	{
		if (kEnforceCheck)
		{
			RunCheckWithCursor();
			if (!g_launcher.check.Ok())
			{
				PlaySfx();
				g_launcher.pending_start = what;
				g_launcher.page = Page::Install;
				return;
			}
		}
		if (what == 3)
		{
			PlaySfx();
			g_launcher.server_focus = -1;
			SaveServerOptions();
			if (WriteHostConfig().empty())
			{
				MessageBoxW(hwnd, L"Could not write the server's config (Launcher-Host.cfg) to the Documents mod folder.",
					L"SerenityJediEngine2027", MB_OK | MB_ICONERROR);
				return;
			}
			if (StartServer(hwnd, kHostConfig, g_launcher.server.internet)) // the launcher stays open, to start the game and join
			{
				g_launcher.pending_start = 0;
				g_launcher.page = Page::Multiplayer;
			}
			return;
		}
		PlaySfx(true); // the launcher closes right after
		if (StartGame(hwnd, what == 2))
		{
			DestroyWindow(hwnd);
		}
	}

	void GoBack()
	{
		const Page page = g_launcher.page;
		const int pending = g_launcher.pending_start;
		g_launcher.pending_start = 0;
		g_launcher.server_focus = -1;
		g_launcher.map_open = false;
		if (page == Page::Multiplayer)
		{
			g_launcher.page = Page::Main;
		}
		else if (page == Page::Server)
		{
			SaveServerOptions();
			g_launcher.page = Page::Multiplayer;
		}
		else if (page == Page::Install && pending == 3)
		{
			g_launcher.page = Page::Server; // START SERVER of SET UP A SERVER
		}
		else if (page == Page::Install && !pending)
		{
			g_launcher.page = Page::Settings; // opened from SETTINGS
		}
		else if (page == Page::Install && pending >= 2)
		{
			g_launcher.page = Page::Multiplayer;
		}
		else
		{
			g_launcher.page = Page::Main;
		}
	}

	void SetMusic(const HWND hwnd, const bool on)
	{
		g_launcher.settings.music = on;
		SaveSettings();
		if (on)
		{
			StartMusic(hwnd);
		}
		else
		{
			StopMusic();
		}
	}

	void OpenUpdates()
	{
		g_launcher.page = Page::Updates;
		if (g_launcher.moddb_done && g_launcher.moddb.ok && g_launcher.seen_update != g_launcher.moddb.date)
		{
			g_launcher.seen_update = g_launcher.moddb.date; // looked at: no dot for this one any more
			SaveSettings();
		}
		if (!g_launcher.moddb_done && !g_launcher.moddb_running)
		{
			StartModdbCheck(); // switched off at start: look now
		}
	}

	void OnClick(const HWND hwnd, const int hit)
	{
		Settings& s = g_launcher.settings;
		const Page page = g_launcher.page;
		if (hit >= 0 && hit < 10)
		{
			if (page == Page::Main)
			{
				switch (hit)
				{
				case 0: TryStart(hwnd, 1); return;
				case 1: PlaySfx(); g_launcher.page = Page::Multiplayer; break;
				case 2: PlaySfx(); g_launcher.page = Page::Settings; break;
				default: PlaySfx(true); DestroyWindow(hwnd); return;
				}
			}
			else if (page == Page::Multiplayer)
			{
				switch (hit)
				{
				case 0: TryStart(hwnd, 2); return;
				case 1: PlaySfx(); g_launcher.page = Page::Server; break;
				default: PlaySfx(); g_launcher.page = Page::Main; break;
				}
			}
			InvalidateRect(hwnd, nullptr, FALSE);
			return;
		}

		PlaySfx();
		bool game_config = false;
		switch (hit)
		{
		case kHitMusic: SetMusic(hwnd, !s.music); break;
		case kHitUpdates: OpenUpdates(); break;
		case kHitModdb: OpenUrl(kModdbUrl); break;
		case kHitYoutube: OpenUrl(kYoutubeUrl); break;
		case kHitDownloads: OpenUrl(kDownloadsUrl); break;
		case kHitCheckModdb: StartModdbCheck(); break;
		case kHitBack: GoBack(); break;
		case kHitRendPerf: s.renderer = 0; game_config = true; break;
		case kHitRendQuality: s.renderer = 1; game_config = true; break;
		case kHitRendCinematic: s.renderer = 2; game_config = true; break;
		case kHitFullscreen: s.windowed = false; game_config = true; break;
		case kHitWindowed: s.windowed = true; game_config = true; break;
		case kHitResPrev: PreviousResolution(); game_config = true; break;
		case kHitResNext: NextResolution(); game_config = true; break;
		case kHitController: s.controller = !s.controller; SaveSettings(); break;
		case kHitMusicSwitch: SetMusic(hwnd, !s.music); break;
		case kHitUpdateSwitch:
			s.check_updates = !s.check_updates;
			SaveSettings();
			break;
		case kHitOpenCheck:
			RunCheckWithCursor();
			g_launcher.pending_start = 0;
			g_launcher.page = Page::Install;
			break;
		case kHitCheckAgain: RunCheckWithCursor(); break;
		case kHitOpenFolder:
		{
			const std::wstring folder = PathFileExistsW(ModFolderPath().c_str()) ? ModFolderPath() : g_launcher.folder;
			ShellExecuteW(hwnd, L"open", folder.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
			break;
		}
		case kHitStartPending:
			TryStart(hwnd, g_launcher.pending_start);
			return;
			// SET UP A SERVER
		case kHitSrvLan: g_launcher.server.internet = false; break;
		case kHitSrvNpcOff: g_launcher.server.allow_npc = false; break;
		case kHitSrvNpcOn: g_launcher.server.allow_npc = true; break;
		case kHitSrvStoryGearOff: g_launcher.server.story_gear_auto = false; break;
		case kHitSrvStoryGearOn: g_launcher.server.story_gear_auto = true; break;
		case kHitSrvNet: g_launcher.server.internet = true; break;
		case kHitSrvMaxPrev: { int& m = g_launcher.server.max_players; m = ServerMaxPlayers(); m = m <= 2 ? ServerMaxPlayersLimit() : m - 1; break; }
		case kHitSrvMaxPrev + 1: { int& m = g_launcher.server.max_players; m = ServerMaxPlayers(); m = m >= ServerMaxPlayersLimit() ? 2 : m + 1; break; }
		case kHitSrvTypePrev:
		case kHitSrvTypePrev + 1:
		{
			int& t = g_launcher.server.gametype;
			t = (t + (hit == kHitSrvTypePrev ? kServerGametypeCount - 1 : 1)) % kServerGametypeCount;
			if (ServerMapIndex(t, g_launcher.server.map) < 0)
			{
				g_launcher.server.map.clear(); // not a map of this game type: back to the preset's map cycle
			}
			g_launcher.map_open = false;
			break;
		}
		case kHitSrvMapPrev: StepServerMap(-1); break;
		case kHitSrvMapPrev + 1: StepServerMap(1); break;
		case kHitSrvMapOpen:
		{
			g_launcher.map_open = true;
			const int at = g_launcher.server.map.empty() ? 0 : ServerMapIndex(g_launcher.server.gametype, g_launcher.server.map) + 1;
			g_launcher.map_scroll = at - kMapListRows / 2; // the chosen one in view (DrawServerMapList clamps)
			break;
		}
		case kHitSrvBotsPrev:
		case kHitSrvBotsPrev + 1:
			g_launcher.server.bots = StepIn(kServerBots, sizeof(kServerBots) / sizeof(int), g_launcher.server.bots, hit == kHitSrvBotsPrev ? -1 : 1);
			break;
		case kHitSrvTimePrev:
		case kHitSrvTimePrev + 1:
			g_launcher.server.time_limit = StepIn(kServerTimes, sizeof(kServerTimes) / sizeof(int), g_launcher.server.time_limit, hit == kHitSrvTimePrev ? -1 : 1);
			break;
		case kHitSrvScorePrev:
		case kHitSrvScorePrev + 1:
			g_launcher.server.score_limit = StepIn(kServerScores, sizeof(kServerScores) / sizeof(int), g_launcher.server.score_limit, hit == kHitSrvScorePrev ? -1 : 1);
			break;
		case kHitSrvFfPrev: { int& v = g_launcher.server.friendly_fire; v = v <= -1 ? 1 : v - 1; break; }
		case kHitSrvFfPrev + 1: { int& v = g_launcher.server.friendly_fire; v = v >= 1 ? -1 : v + 1; break; }
		case kHitSrvDefaults:
		{
			const int gametype = g_launcher.server.gametype;
			g_launcher.server = ServerOptions();
			g_launcher.server.gametype = gametype; // the game type stays
			g_launcher.server_focus = -1;
			break;
		}
		case kHitSrvStart:
			TryStart(hwnd, 3);
			InvalidateRect(hwnd, nullptr, FALSE);
			return;
		default:
			if (hit >= kHitSrvField && hit < kHitSrvField + kFieldCount)
			{
				g_launcher.server_focus = hit - kHitSrvField;
			}
			else if (hit >= kHitSrvMapRow && hit <= kHitSrvMapRow + kServerMapLists[g_launcher.server.gametype].count)
			{
				const int i = hit - kHitSrvMapRow;
				g_launcher.server.map = i == 0 ? std::wstring() : std::wstring(kServerMapLists[g_launcher.server.gametype].maps[i - 1].map);
				g_launcher.map_open = false;
			}
			break;
		}
		if (game_config)
		{
			SaveSettings();
			SaveGameConfig(); // renderer, display, resolution: into the game's configs
		}
		InvalidateRect(hwnd, nullptr, FALSE);
	}

	// ------------------------------------------------------------------------------------------
	// Window
	// ------------------------------------------------------------------------------------------

	// moving onto these plays the menu sound, as the game's menu buttons do
	bool SoundsOnHover(const int hit)
	{
		return (hit >= 0 && hit < 10) || hit == kHitBack || hit == kHitDownloads || hit == kHitCheckModdb ||
			hit == kHitOpenCheck || hit == kHitCheckAgain || hit == kHitOpenFolder || hit == kHitStartPending ||
			hit == kHitSrvDefaults || hit == kHitSrvStart;
	}

	bool Clickable(const int hit)
	{
		return hit != kHitNone && hit != kHitList && hit != kHitSrvMapClose;
	}

	void SetHover(const HWND hwnd, const int hit)
	{
		if (hit != g_launcher.hover)
		{
			g_launcher.hover = hit;
			InvalidateRect(hwnd, nullptr, FALSE);
		}
	}

	LRESULT CALLBACK WndProc(const HWND hwnd, const UINT msg, const WPARAM wparam, const LPARAM lparam)
	{
		switch (msg)
		{
		case WM_NCHITTEST:
		{
			// drag the window by anything that is not a button
			POINT pt = { GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam) };
			ScreenToClient(hwnd, &pt);
			return HitTest(pt) == kHitNone ? HTCAPTION : HTCLIENT;
		}
		case WM_SETCURSOR:
			if (LOWORD(lparam) == HTCLIENT)
			{
				POINT pt;
				GetCursorPos(&pt);
				ScreenToClient(hwnd, &pt);
				SetCursor(LoadCursorW(nullptr, Clickable(HitTest(pt)) ? IDC_HAND : IDC_ARROW));
				return TRUE;
			}
			return DefWindowProcW(hwnd, msg, wparam, lparam);
		case WM_MOUSEMOVE:
		{
			if (!g_launcher.tracking_mouse)
			{
				TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
				g_launcher.tracking_mouse = TrackMouseEvent(&tme) != FALSE;
			}
			const int hit = HitTest(POINT{ GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam) });
			if (hit != g_launcher.hover && SoundsOnHover(hit))
			{
				PlaySfx(); // moved onto another button
			}
			SetHover(hwnd, hit);
			return 0;
		}
		case WM_MOUSELEAVE:
		case WM_NCMOUSEMOVE:
			g_launcher.tracking_mouse = false;
			g_launcher.pressed = kHitNone;
			SetHover(hwnd, kHitNone);
			return 0;
		case WM_MOUSEWHEEL:
		{
			if (g_launcher.page == Page::Install)
			{
				g_launcher.list_scroll -= GET_WHEEL_DELTA_WPARAM(wparam) / WHEEL_DELTA * 3;
				InvalidateRect(hwnd, nullptr, FALSE);
			}
			else if (g_launcher.page == Page::Server && g_launcher.map_open)
			{
				g_launcher.map_scroll -= GET_WHEEL_DELTA_WPARAM(wparam) / WHEEL_DELTA * 3;
				InvalidateRect(hwnd, nullptr, FALSE);
			}
			return 0;
		}
		case WM_LBUTTONDOWN:
			g_launcher.pressed = HitTest(POINT{ GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam) });
			if (g_launcher.pressed == kHitSrvMapClose)
			{
				g_launcher.map_open = false; // a click off the open First map list closes it
				g_launcher.pressed = kHitNone;
				InvalidateRect(hwnd, nullptr, FALSE);
				return 0;
			}
			if (g_launcher.pressed < kHitSrvField || g_launcher.pressed >= kHitSrvField + kFieldCount)
			{
				g_launcher.server_focus = -1; // a click anywhere but a text field of SET UP A SERVER ends the typing
			}
			SetCapture(hwnd);
			InvalidateRect(hwnd, nullptr, FALSE);
			return 0;
		case WM_LBUTTONUP:
		{
			ReleaseCapture();
			const int hit = HitTest(POINT{ GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam) });
			const int pressed = g_launcher.pressed;
			g_launcher.pressed = kHitNone;
			InvalidateRect(hwnd, nullptr, FALSE);
			if (hit != pressed || !Clickable(hit))
			{
				return 0; // released somewhere else
			}
			if (hit == kHitClose)
			{
				PlaySfx(true);
				DestroyWindow(hwnd);
			}
			else if (hit == kHitMinimise)
			{
				PlaySfx();
				ShowWindow(hwnd, SW_MINIMIZE);
			}
			else
			{
				OnClick(hwnd, hit);
			}
			return 0;
		}
		case WM_CHAR:
			if (g_launcher.page == Page::Server && g_launcher.server_focus >= 0)
			{
				const wchar_t c = static_cast<wchar_t>(wparam);
				std::wstring& text = ServerText(g_launcher.server_focus);
				const size_t max = ServerTextMax(g_launcher.server_focus);
				if (c == 8)
				{
					if (!text.empty())
					{
						text.pop_back();
					}
				}
				else if (c == 9) // Tab, Shift+Tab: the next / previous field
				{
					g_launcher.server_focus = (g_launcher.server_focus + ((GetKeyState(VK_SHIFT) & 0x8000) ? kFieldCount - 1 : 1)) % kFieldCount;
				}
				else if (c == 13)
				{
					g_launcher.server_focus = -1;
				}
				else if (c == 22 && OpenClipboard(hwnd)) // Ctrl+V
				{
					const HANDLE data = GetClipboardData(CF_UNICODETEXT);
					const wchar_t* pasted = data ? static_cast<const wchar_t*>(GlobalLock(data)) : nullptr;
					if (pasted)
					{
						for (const wchar_t* t = pasted; *t && text.size() < max; t++)
						{
							if (ServerTextChar(*t))
							{
								text += *t;
							}
						}
						GlobalUnlock(data);
					}
					CloseClipboard();
				}
				else if (ServerTextChar(c) && text.size() < max)
				{
					text += c;
				}
				InvalidateRect(hwnd, nullptr, FALSE);
			}
			return 0;
		case WM_KEYDOWN:
			if (wparam == VK_ESCAPE && g_launcher.server_focus >= 0)
			{
				g_launcher.server_focus = -1; // Esc ends the typing first
				InvalidateRect(hwnd, nullptr, FALSE);
			}
			else if (wparam == VK_ESCAPE && g_launcher.map_open)
			{
				g_launcher.map_open = false; // Esc closes the First map list first
				InvalidateRect(hwnd, nullptr, FALSE);
			}
			else if (wparam == VK_ESCAPE)
			{
				if (g_launcher.page != Page::Main)
				{
					PlaySfx();
					GoBack();
					InvalidateRect(hwnd, nullptr, FALSE);
				}
				else
				{
					PlaySfx(true);
					DestroyWindow(hwnd);
				}
			}
			return 0;
		case kMsgModdbDone:
		{
			std::unique_ptr<ModdbResult> result(reinterpret_cast<ModdbResult*>(lparam));
			g_launcher.moddb_running = false;
			g_launcher.moddb_done = true;
			g_launcher.moddb = *result;
			if (g_launcher.page == Page::Updates && g_launcher.moddb.ok)
			{
				g_launcher.seen_update = g_launcher.moddb.date; // on the page right now: seen
				SaveSettings();
			}
			InvalidateRect(hwnd, nullptr, FALSE);
			return 0;
		}
		case MM_MCINOTIFY:
			// the music reached its end: play it again (loop). The menu sound plays without notify.
			if (wparam == MCI_NOTIFY_SUCCESSFUL && g_launcher.music_open)
			{
				PlayMusicFromStart(hwnd);
			}
			return 0;
		case WM_ERASEBKGND:
			return 1; // everything is painted in WM_PAINT
		case WM_PAINT:
			Paint(hwnd);
			return 0;
		case WM_DESTROY:
			StopMusic();
			PostQuitMessage(0);
			return 0;
		default:
			return DefWindowProcW(hwnd, msg, wparam, lparam);
		}
	}
}

int WINAPI wWinMain(_In_ const HINSTANCE instance, _In_opt_ HINSTANCE, _In_ PWSTR, _In_ const int show) // SAL as winbase.h (C28251)
{
	g_launcher.instance = instance;

	wchar_t path[MAX_PATH] = {};
	GetModuleFileNameW(nullptr, path, MAX_PATH);
	PathRemoveFileSpecW(path);
	g_launcher.folder = path;
	LoadSettings();
	RunCheck(); // the folder listing only: quick

	Gdiplus::GdiplusStartupInput gdiplus_input;
	ULONG_PTR gdiplus_token = 0;
	Gdiplus::GdiplusStartup(&gdiplus_token, &gdiplus_input, nullptr);
	g_launcher.background = LoadBackground();

	WNDCLASSEXW wc = { sizeof(wc) };
	wc.lpfnWndProc = WndProc;
	wc.hInstance = instance;
	wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(IDI_LAUNCHER));
	wc.hIconSm = wc.hIcon;
	wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	wc.lpszClassName = L"SerenityJediEngine2027Launcher";
	RegisterClassExW(&wc);

	// centred, borderless (the art has its own frame and window buttons)
	const int x = (GetSystemMetrics(SM_CXSCREEN) - kWidth) / 2;
	const int y = (GetSystemMetrics(SM_CYSCREEN) - kHeight) / 2;
	const HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"SerenityJediEngine2027", WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU,
		x, y, kWidth, kHeight, nullptr, nullptr, instance, nullptr);
	if (!hwnd)
	{
		g_launcher.background.reset();
		Gdiplus::GdiplusShutdown(gdiplus_token);
		return 1;
	}
	g_launcher.hwnd = hwnd;
	ShowWindow(hwnd, show);
	UpdateWindow(hwnd);
	StartMusic(hwnd);
	if (g_launcher.settings.check_updates)
	{
		StartModdbCheck();
	}

	MSG msg;
	while (GetMessageW(&msg, nullptr, 0, 0) > 0)
	{
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}

	DeleteTempFile(g_launcher.music_file);
	g_launcher.background.reset(); // before GDI+ goes
	GetFonts().serif.reset();
	GetFonts().ui.reset();
	Gdiplus::GdiplusShutdown(gdiplus_token);
	return 0;
}