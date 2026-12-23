/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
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

#pragma once

// client.h -- primary header for client

#include "qcommon/q_shared.h"
#include "qcommon/qcommon.h"
#include "rd-common/tr_public.h"
#include "client/keys.h"
#include "client/snd_public.h"
#ifndef SP_GAME
#include "game/bg_public.h"
#endif
#include "cgame/cg_public.h"
#ifdef SP_GAME
#include <rd-common/tr_types.h>

// snapshots are a view of the server at a given time
using clSnapshot_t = struct
{
#else
#include "ui/ui_public.h"

#define	RETRANSMIT_TIMEOUT	3000	// time between connection packet retransmits

// file full of random crap that gets used to create ja_guid
#define QKEY_FILE "jakey"
#define QKEY_SIZE 2048

// snapshots are a view of the server at a given time
using clSnapshot_t = struct clSnapshot_s
{
#endif
	qboolean valid; // cleared if delta parsing was invalid
	int snapFlags; // rate delayed and dropped commands

	int serverTime; // server time the message is valid for (in msec)

	int messageNum; // copied from netchan->incoming_sequence
	int deltaNum; // messageNum the delta is from
	int ping; // time from when cmdNum-1 was sent to time packet was reeceived
	byte areamask[MAX_MAP_AREA_BYTES]; // portalarea visibility bits

	int cmdNum; // the next cmdNum the server is expecting
	playerState_t ps; // complete information about the current player at this time
#ifndef SP_GAME
	playerState_t vps; //vehicle I'm riding's playerstate (if applicable) -rww
#endif

	int numEntities; // all of the entities that need to be presented
	int parseEntitiesNum; // at the time of this snapshot

	int serverCommandNum; // execute all commands up to this before
	// making the snapshot current
};

#ifdef SP_GAME
/*
=============================================================================

the clientActive_t structure is wiped completely at every
new gamestate_t, potentially several times during an established connection

=============================================================================
*/

// the parseEntities array must be large enough to hold PACKET_BACKUP frames of
// entities, so that when a delta compressed message arives from the server
// it can be un-deltad from the original
constexpr auto MAX_PARSE_ENTITIES = 1024;

extern int g_console_field_width;

using clientActive_t = struct
{
#else
/*
=============================================================================

the clientActive_t structure is wiped completely at every
new gamestate_t, potentially several times during an established connection

=============================================================================
*/

using outPacket_t = struct outPacket_s
{
	int p_CmdNumber; // cl.cmdNumber when packet was sent
	int p_serverTime; // usercmd->serverTime when packet was sent
	int p_realtime; // cls.realtime when packet was sent
};

// the parseEntities array must be large enough to hold PACKET_BACKUP frames of
// entities, so that when a delta compressed message arives from the server
// it can be un-deltad from the original
#define MAX_PARSE_ENTITIES	1024

extern int g_console_field_width;

using clientActive_t = struct clientActive_s
{
#endif
	int timeoutcount; // it requres several frames in a timeout condition

#ifdef SP_GAME
	clSnapshot_t frame; // latest received from server
#else
	// to disconnect, preventing debugging breaks from
	// causing immediate disconnects on continue
	clSnapshot_t snap; // latest received from server
#endif

	int serverTime; // may be paused during play
	int oldServerTime; // to prevent time from flowing bakcwards
	int oldFrameServerTime; // to check tournament restarts
	int serverTimeDelta; // cl.serverTime = cls.realtime + cl.serverTimeDelta
	// this value changes as net lag varies
	qboolean extrapolatedSnapshot; // set if any cgame frame has been forced to extrapolate
	// cleared when CL_AdjustTimeDelta looks at it
	qboolean newSnapshots; // set on parse, cleared when CL_AdjustTimeDelta looks at it

	gameState_t gameState; // configstrings
	char mapname[MAX_QPATH]; // extracted from CS_SERVERINFO

	int parseEntitiesNum; // index (not anded off) into cl_parse_entities[]

	int mouseDx[2], mouseDy[2]; // added to by mouse events
	int mouseIndex;
	int joystickAxis[MAX_JOYSTICK_AXIS]; // set by joystick events

	// cgame communicates a few values to the client system
	int cgameUserCmdValue; // current weapon to add to usercmd_t
#ifdef SP_GAME
	float cgameSensitivity;
#else
	vec3_t cgameViewAngleForce;
	int cgameViewAngleForceTime;
	float cgameSensitivity;

	int cgameForceSelection;
	int cgameInvenSelection;

	qboolean gcmdSendValue;
	qboolean gcmdSentValue;
	byte gcmdValue;
#endif

	// cmds[cmdNumber] is the predicted command, [cmdNumber-1] is the last
	// properly generated command
	usercmd_t cmds[CMD_BACKUP]; // each mesage will send several old cmds
	int cmdNumber; // incremented each frame, because multiple
	// frames may need to be packed into a single packet

#ifdef SP_GAME
	int packetTime[PACKET_BACKUP]; // cls.realtime sent, for calculating pings
	int packetCmdNumber[PACKET_BACKUP]; // cmdNumber when packet was sent
#else
	outPacket_t outPackets[PACKET_BACKUP]; // information about each packet we have sent out
#endif

	// the client maintains its own idea of view angles, which are
	// sent to the server each frame.  It is cleared to 0 upon entering each level.
	// the server sends a delta each frame which is added to the locally
	// tracked view angles to account for standing on rotating objects,
	// and teleport direction changes
	vec3_t viewangles;

	// these are just parsed out of the configstrings for convenience
	int serverId; // included in each client message so the server

#ifdef SP_GAME
	// non-gameserver infornamtion
	int cinematictime;
	// cls.realtime for first cinematic frame (FIXME: NO LONGER USED!, but I wasn't sure if I could remove it because of struct sizes assumed elsewhere? -Ste)

	// big stuff at end of structure so most offsets are 15 bits or less
	clSnapshot_t frames[PACKET_BACKUP];
#else
	// can tell if it is for a prior map_restart
	// big stuff at end of structure so most offsets are 15 bits or less
	clSnapshot_t snapshots[PACKET_BACKUP];

	entityState_t entityBaselines[MAX_GENTITIES]; // for delta compression when not in previous frame
#endif

	entityState_t parseEntities[MAX_PARSE_ENTITIES];

#ifdef SP_GAME
	//DJC added - making force powers in single player work like those in
	//multiplayer.  This makes hot swapping code more portable.
	qboolean gcmdSendValue;
	byte gcmdValue;
};

extern clientActive_t cl;

/*
=============================================================================

the clientConnection_t structure is wiped when disconnecting from a server,
either to go to a full screen console, or connect to a different server

A connection can be to either a server through the network layer,
or just a streaming cinematic.

=============================================================================
*/

using clientConnection_t = struct
{
#else
	char* mSharedMemory;
};

extern clientActive_t cl;

#define MAX_HEIGHTMAP_SIZE	16000

using rmAutomapSymbol_t = struct
{
	int mType;
	int mSide;
	vec3_t mOrigin;
};

#define	MAX_AUTOMAP_SYMBOLS	512

/*
=============================================================================

the clientConnection_t structure is wiped when disconnecting from a server,
either to go to a full screen console, play a demo, or connect to a different server

A connection can be to either a server through the network layer or a
demo through a file.

=============================================================================
*/

using clientConnection_t = struct clientConnection_s
{
	int clientNum;
#endif
	int lastPacketSentTime; // for retransmits
	int lastPacketTime; // for timeouts
#ifdef SP_GAME
	char servername[MAX_OSPATH]; // name of server from original connect
#endif
	netadr_t serverAddress;
	int connectTime; // for connection retransmits
	int connectPacketCount; // for display on connection dialog
#ifndef SP_GAME
	char serverMessage[MAX_STRING_TOKENS]; // for display on connection dialog
#endif

	int challenge; // from the server to use for connecting
#ifndef SP_GAME
	int checksumFeed; // from the server for checksum calculations
#endif

	// these are our reliable messages that go to the server
	int reliableSequence;
	int reliableAcknowledge; // the last one the server has executed
#ifdef SP_GAME
	char* reliableCommands[MAX_RELIABLE_COMMANDS];

	// reliable messages received from server
	int serverCommandSequence;
	char* serverCommands[MAX_RELIABLE_COMMANDS];
#else
	char reliableCommands[MAX_RELIABLE_COMMANDS][MAX_STRING_CHARS];

	// server message (unreliable) and command (reliable) sequence
	// numbers are NOT cleared at level changes, but continue to
	// increase as long as the connection is valid

	// message sequence is used by both the network layer and the
	// delta compression layer
	int serverMessageSequence;

	// reliable messages received from server
	int serverCommandSequence;
	int lastExecutedServerCommand; // last server command grabbed or executed with CL_GetServerCommand
	char serverCommands[MAX_RELIABLE_COMMANDS][MAX_STRING_CHARS];

	// file transfer from server
	fileHandle_t download;
	char downloadTempName[MAX_OSPATH];
	char downloadName[MAX_OSPATH];
	int downloadNumber;
	int downloadBlock; // block we are waiting for
	int downloadCount; // how many bytes we got
	int downloadSize; // how many bytes we got
	char downloadList[MAX_INFO_STRING]; // list of paks we need to download
	qboolean downloadRestart; // if true, we need to do another FS_Restart because we downloaded a pak

	// demo information
	char demoName[MAX_QPATH];
	qboolean spDemoRecording;
	qboolean demorecording;
	qboolean demoplaying;
	qboolean demowaiting; // don't record until a non-delta message is received
	qboolean firstDemoFrameSkipped;
	fileHandle_t demofile;

	int timeDemoFrames; // counter of rendered frames
	int timeDemoStart; // cls.realtime before first frame
	int timeDemoBaseTime; // each frame will be at this time + frameNum * 50

	float aviVideoFrameRemainder;
	float aviSoundFrameRemainder;
#endif

	// big stuff at end of structure so most offsets are 15 bits or less
	netchan_t netchan;
};

extern clientConnection_t clc;

/*
==================================================================

the clientStatic_t structure is never wiped, and is used even when
no client connection is active at all

==================================================================
*/

#ifdef SP_GAME
using clientStatic_t = struct
{
#else
using ping_t = struct ping_s
{
	netadr_t adr;
	int start;
	int time;
	char info[MAX_INFO_STRING];
};

using serverInfo_t = struct serverInfo_s
{
	netadr_t adr;
	char hostName[MAX_NAME_LENGTH];
	char mapName[MAX_NAME_LENGTH];
	char game[MAX_NAME_LENGTH];
	int netType;
	int gameType;
	int clients;
	int maxClients;
	int minPing;
	int maxPing;
	int ping;
	qboolean visible;
	qboolean needPassword;
	int trueJedi;
	int weaponDisable;
	int forceDisable;
	int humans, bots;
};

using clientStatic_t = struct clientStatic_s
{
#endif
	connstate_t state; // connection status

	char servername[MAX_OSPATH]; // name of server from original connect (used by reconnect)

	// when the server clears the hunk, all of these must be restarted
	qboolean rendererStarted;
	qboolean soundStarted;
	qboolean soundRegistered;
	qboolean uiStarted;
	qboolean cgameStarted;

	int framecount;
	int frametime; // msec since last frame

#ifdef SP_GAME
	float frametimeFraction; // fraction of a msec since last frame

	int realtime; // ignores pause
	float realtimeFraction; // fraction of a msec accumulated
#else
	int realtime; // ignores pause
#endif
	int realFrametime; // ignoring pause, so console always works

#ifdef SP_GAME
	// update server info
	char updateInfoString[MAX_INFO_STRING];
#else
	int numlocalservers;
	serverInfo_t localServers[MAX_OTHER_SERVERS];

	int numglobalservers;
	serverInfo_t globalServers[MAX_GLOBAL_SERVERS];
	// additional global servers
	int numGlobalServerAddresses;
	netadr_t globalServerAddresses[MAX_GLOBAL_SERVERS];

	int numfavoriteservers;
	serverInfo_t favoriteServers[MAX_OTHER_SERVERS];

	int pingUpdateSource; // source currently pinging or updating

	// update server info
	netadr_t updateServer;
	char updateChallenge[MAX_TOKEN_CHARS];
	char updateInfoString[MAX_INFO_STRING];

	netadr_t authorizeServer;
#endif

	// rendering info
	glconfig_t glconfig;
	qhandle_t charSetShader;
	qhandle_t whiteShader;
	qhandle_t consoleShader;
};

#ifdef SP_GAME
constexpr auto CON_TEXTSIZE = 0x30000; //was 32768;
constexpr auto NUM_CON_TIMES = 4;

using console_t = struct
{
#else
#define	CON_TEXTSIZE	0x30000 //was 32768
#define	NUM_CON_TIMES	4

using console_t = struct console_s
{
#endif
	qboolean initialized;

	short text[CON_TEXTSIZE];
	int current; // line where next message will be printed
	int x; // offset in current line for next print
	int display; // bottom of console displays this line

	int linewidth; // characters across screen
	int totallines; // total lines in console scrollback

	float xadjust; // for wide aspect screens
	float yadjust; // for wide aspect screens

	float displayFrac; // aproaches finalFrac at scr_conspeed
	float finalFrac; // 0.0 to 1.0 lines of console to display

	int vislines; // in scanlines

	int times[NUM_CON_TIMES]; // cls.realtime time the line was generated
	// for transparent notify lines
	vec4_t color;
};

extern clientStatic_t cls;

#ifdef SP_GAME
//=============================================================================

extern refexport_t re; // interface to refresh .dll
#else
extern refexport_t* re; // interface to refresh .dll
#endif

//
// cvars
//
extern cvar_t* cl_nodelta;
extern cvar_t* cl_debugMove;
extern cvar_t* cl_noprint;
extern cvar_t* cl_timegraph;
#ifndef SP_GAME
extern cvar_t* cl_maxpackets;
#endif
extern cvar_t* cl_packetdup;
extern cvar_t* cl_shownet;
#ifndef SP_GAME
extern cvar_t* cl_showSend;
#endif
extern cvar_t* cl_timeNudge;
extern cvar_t* cl_showTimeDelta;
#ifndef SP_GAME
extern cvar_t* cl_freezeDemo;
#endif

extern cvar_t* cl_yawspeed;
extern cvar_t* cl_pitchspeed;
extern cvar_t* cl_run;
extern cvar_t* cl_anglespeedkey;

extern cvar_t* cl_sensitivity;
extern cvar_t* cl_freelook;

extern cvar_t* cl_mouseAccel;
#ifdef SP_GAME
extern cvar_t* cl_showMouseRate;

extern cvar_t* cl_allowAltEnter;

extern cvar_t* cl_inGameVideo;
#else
extern cvar_t* cl_mouseAccelOffset;
extern cvar_t* cl_mouseAccelStyle;
extern cvar_t* cl_showMouseRate;

extern cvar_t* m_pitchVeh;
#endif

extern cvar_t* m_pitch;
extern cvar_t* m_yaw;
extern cvar_t* m_forward;
extern cvar_t* m_side;
extern cvar_t* m_filter;

#ifdef SP_GAME
extern cvar_t* cl_activeAction;
#else
extern cvar_t* cl_timedemo;
extern cvar_t* cl_aviFrameRate;
extern cvar_t* cl_aviMotionJpeg;
extern cvar_t* cl_avi2GBLimit;

extern cvar_t* cl_forceavidemo;

extern cvar_t* cl_activeAction;

extern cvar_t* cl_allowDownload;
extern cvar_t* cl_allowAltEnter;
extern cvar_t* cl_conXOffset;
extern cvar_t* cl_inGameVideo;
#endif

extern cvar_t* cl_consoleKeys;
extern cvar_t* cl_consoleUseScanCode;

#ifdef SP_GAME
extern cvar_t* cl_com_outcast;

//=================================================

//
// cl_main
//

void CL_Init();

void CL_AddReliableCommand(const char* cmd);

void CL_Disconnect_f();
void CL_Vid_Restart_f();
void CL_Snd_Restart_f();

qboolean CL_CheckPaused();

//
// cl_input
//
using kbutton_t = struct
{
#else
extern cvar_t* cl_lanForcePackets;

extern cvar_t* cl_drawRecording;
//=================================================

//
// cl_main
//

void CL_Init(void);
void CL_FlushMemory(void);
void CL_ShutdownAll(qboolean shutdownRef);
void CL_AddReliableCommand(const char* cmd, qboolean isDisconnectCmd);

void CL_StartHunkUsers(void);

qboolean CL_GetSnapshot(int snapshotNumber, snapshot_t* snapshot);
qboolean CL_GetDefaultState(int index, entityState_t* state);
qboolean CL_GetServerCommand(int serverCommandNumber);
qboolean CL_GetUserCmd(int cmdNumber, usercmd_t* ucmd);
void CL_SetUserCmdValue(int userCmdValue, float sensitivityScale, float mPitchOverride, float mYawOverride,
	float mSensitivityOverride, int fpSel, int invenSel);

void CL_Disconnect_f(void);
void CL_Vid_Restart_f(void);
void CL_Snd_Restart_f(void);
void CL_StartDemoLoop(void);
void CL_NextDemo(void);
void CL_ReadDemoMessage(void);

void CL_InitDownloads(void);
void CL_NextDownload(void);

void CL_GetPing(int n, char* buf, int buflen, int* pingtime);
void CL_GetPingInfo(int n, char* buf, int buflen);
void CL_ClearPing(int n);
int CL_GetPingQueueCount(void);

void CL_InitRef(void);

int CL_ServerStatus(const char* serverAddress, char* serverStatusString, int maxLen);

qboolean CL_CheckPaused(void);

//
// cl_input
//
using kbutton_t = struct kbutton_s
{
#endif
	int down[2]; // key nums holding it down
	unsigned downtime; // msec timestamp
	unsigned msec; // msec down this frame if both a down and up happened
	qboolean active; // current state
	qboolean wasPressed; // set when down, not cleared when up
};

#ifdef SP_GAME
extern kbutton_t in_mlook, in_klook;
extern kbutton_t in_strafe;
extern kbutton_t in_speed;

void CL_InitInput();
void CL_SendCmd();
void CL_ClearState();

void CL_WritePacket();
void IN_CenterView();
#else
void CL_InitInput(void);
void CL_ShutdownInput(void);
void CL_SendCmd(void);
void CL_ClearState(void);

void CL_WritePacket(void);
#endif

float CL_KeyState(kbutton_t* key);
const char* Key_KeynumToString(int keynum/*, qboolean bTranslate*/);
//note: translate is only called for menu display not configs

//
// cl_parse.c
//
#ifdef SP_GAME
extern int cl_connectedToCheatServer;

void CL_SystemInfoChanged();
void CL_ParseServerMessage(msg_t* msg);

//====================================================================

//
// console
//;

void Con_CheckResize();
void Con_Init();
void Con_Clear_f();
void Con_ToggleConsole_f();
void Con_DrawNotify();
void Con_ClearNotify();
void Con_RunConsole();
void Con_DrawConsole();
void Con_PageUp();
void Con_PageDown();
void Con_Top();
void Con_Bottom();
void Con_Close();

//
// cl_scrn.c
//
void SCR_Init();
void SCR_UpdateScreen();
#else
extern int cl_connectedToPureServer;
extern int cl_connectedToCheatServer;

void CL_SystemInfoChanged(void);
void CL_ParseServerMessage(msg_t* msg);

//====================================================================

void CL_ServerInfoPacket(netadr_t from, msg_t* msg);
void CL_LocalServers_f(void);
void CL_GlobalServers_f(void);
void CL_Ping_f(void);
qboolean CL_UpdateVisiblePings_f(int source);

//
// console
//

void Con_CheckResize(void);
void Con_Init(void);
void Con_Shutdown(void);
void Con_Clear_f(void);
void Con_ToggleConsole_f(void);
void Con_DrawNotify(void);
void Con_ClearNotify(void);
void Con_RunConsole(void);
void Con_DrawConsole(void);
void Con_PageUp(void);
void Con_PageDown(void);
void Con_Top(void);
void Con_Bottom(void);
void Con_Close(void);

//
// cl_scrn.c
//
void SCR_Init(void);
void SCR_UpdateScreen(void);
#endif

void SCR_DebugGraph(float value, int color);

int SCR_GetBigStringWidth(const char* str); // returns in virtual 640x480 coordinates

void SCR_FillRect(float x, float y, float width, float height,
	const float* color);
void SCR_DrawPic(float x, float y, float width, float height, qhandle_t hShader);
void SCR_DrawNamedPic(const float x, const float y, const float width, const float height, const char* picname);

void SCR_DrawBigString(int x, int y, const char* s, float alpha, qboolean noColorEscape);
// draws a string with embedded color control characters with fade
void SCR_DrawBigStringColor(int x, int y, const char* s, vec4_t color, qboolean noColorEscape);
// ignores embedded color control characters
void SCR_DrawSmallStringExt(int x, int y, const char* string, const float* setColor, qboolean forceColor,
	qboolean noColorEscape);
#ifdef SP_GAME
void SCR_DrawBigChar(int x, int y, int ch);
void SCR_DrawSmallChar(int x, int y, int ch);

//
// cl_avi.cpp (video recording, as MP)
//
extern cvar_t* cl_aviFrameRate;
extern cvar_t* cl_aviMotionJpeg;
extern cvar_t* cl_avi2GBLimit;
qboolean CL_OpenAVIForWriting(const char* fileName);
void CL_TakeVideoFrame(void);
void CL_WriteAVIVideoFrame(const byte* imageBuffer, int size);
void CL_WriteAVIAudioFrame(const byte* pcmBuffer, int size);
qboolean CL_CloseAVI(void);
qboolean CL_VideoRecording(void);
void CL_VideoRecordingFrame(void);
void CL_DrawVideoRecordingStatus(void);
void CL_InitVideoRecording(void);
void CL_ShutdownVideoRecording(void);

void	SCR_PrecacheScreenshot(); // JKO save game screenshots (com_outcast 1)

//
// cl_cin.c
//
void CL_PlayCinematic_f();
void CL_PlayInGameCinematic_f();
qboolean CL_CheckPendingCinematic();
qboolean CL_IsRunningInGameCinematic();
qboolean CL_InGameCinematicOnStandBy();
void SCR_DrawCinematic();
void SCR_RunCinematic();
void SCR_StopCinematic(qboolean bAllowRefusal = qfalse);

int CIN_PlayCinematic(const char* arg, int x, int y, int w, int h, int system_bits,
	const char* psAudioFile /* = NULL */);
#else
void SCR_DrawSmallChar(int x, int y, int ch);

//
// cl_cin.c
//

void CL_PlayCinematic_f(void);
void SCR_DrawCinematic(void);
void SCR_RunCinematic(void);
void SCR_StopCinematic(void);
int CIN_PlayCinematic(const char* arg, int x, int y, int w, int h, int system_bits);
#endif
e_status CIN_StopCinematic(int handle);
e_status CIN_RunCinematic(int handle);
void CIN_DrawCinematic(int handle);
void CIN_SetExtents(int handle, int x, int y, int w, int h);
void CIN_SetLooping(int handle, qboolean loop);
void CIN_UploadCinematic(int handle);
#ifdef SP_GAME
void CIN_CloseAllVideos();

//
// cl_cgame.c
//
qboolean CL_InitCGameVM(void* gameLibrary);
void CL_InitCGame();
void CL_ShutdownCGame();
qboolean CL_GameCommand();
#else
void CIN_CloseAllVideos(void);

//
// cl_cgame.c
//
void CL_InitCGame(void);
void CL_ShutdownCGame(void);
qboolean CL_GameCommand(void);
#endif
void CL_CGameRendering(stereoFrame_t stereo);
#ifdef SP_GAME
void CL_SetCGameTime();
void CL_FirstSnapshot();

//
// cl_ui.c
//
void CL_InitUI();
void CL_ShutdownUI();
void CL_GenericMenu_f();
void CL_DataPad_f();
void CL_EndScreenDissolve_f();
int Key_GetCatcher();
void Key_SetCatcher(int catcher);
#else
void CL_SetCGameTime(void);
void CL_FirstSnapshot(void);

//
// cl_ui.c
//
void CL_InitUI(void);
void CL_ShutdownUI(void);
int Key_GetCatcher(void);
void Key_SetCatcher(int catcher);
void LAN_LoadCachedServers();
void LAN_SaveServersToCache();

//
// cl_net_chan.c
//
void CL_Netchan_Transmit(netchan_t* chan, msg_t* msg); //int length, const byte *data );
void CL_Netchan_TransmitNextFragment(netchan_t* chan);
qboolean CL_Netchan_Process(netchan_t* chan, msg_t* msg);

//
// cl_avi.c
//
qboolean CL_OpenAVIForWriting(const char* fileName);
void CL_TakeVideoFrame(void);
void CL_WriteAVIVideoFrame(const byte* imageBuffer, int size);
void CL_WriteAVIAudioFrame(const byte* pcmBuffer, int size);
qboolean CL_CloseAVI(void);
qboolean CL_VideoRecording(void);
#endif
