/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2013 - 2015, OpenJK contributors

This file is part of the OpenJK source code.

OpenJK is free software; you can redistribute it and/or modify it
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

#ifdef SP_GAME
// cl.input.c  -- builds an intended movement command to send to the server

#include "server/exe_headers.h"
#endif
// cl.input.c  -- builds an intended movement command to send to the server

#include "client/client.h"
#ifdef SP_GAME
#include "client/client_ui.h"
#else
#include "client/cl_cgameapi.h"
#include "client/cl_uiapi.h"
#include "client/cl_voip.h"
#endif

#ifndef _WIN32
#include <cmath>
#endif
#ifndef SP_GAME
#include <memory>
#endif

unsigned frame_msec;
int old_com_frameTime;
float cl_mPitchOverride = 0.0f;
float cl_mYawOverride = 0.0f;
#ifdef SP_GAME
// How fast the look keys (and a stick bound to them) turn the view, as a fraction of cl_pitchspeed / cl_yawspeed.
// Set by the cgame next to the mouse overrides above; 0 = not set, the keys then turn at five times the mouse
// override, as they always did.
float cl_keyPitchScale = 0.0f;
float cl_keyYawScale = 0.0f;
#else
float cl_mSensitivityOverride = 0.0f;
qboolean cl_bUseFighterPitch = qfalse;
qboolean cl_crazyShipControls = qfalse;

#ifdef VEH_CONTROL_SCHEME_4
#define	OVERRIDE_MOUSE_SENSITIVITY 5.0f//20.0f = 180 degree turn in one mouse swipe across keyboard
#else// VEH_CONTROL_SCHEME_4
constexpr auto OVERRIDE_MOUSE_SENSITIVITY = 10.0f; //20.0f = 180 degree turn in one mouse swipe across keyboard;
#endif// VEH_CONTROL_SCHEME_4
#endif

/*
===============================================================================

KEY BUTTONS

Continuous button event tracking is complicated by the fact that two different
input sources (say, mouse button 1 and the control key) can both press the
same button, but the button should only be released when both of the
pressing key have been released.

When a key event issues a button command (+forward, +attack, etc), it appends
its key number as argv(1) so it can be matched up with the release.

argv(2) will be set to the time the event happened, which allows exact
control even at low framerates when the down and up events may both get qued
at the same time.

===============================================================================
*/

kbutton_t in_left, in_right, in_forward, in_back;
kbutton_t in_lookup, in_lookdown, in_moveleft, in_moveright;
kbutton_t in_strafe, in_speed;
kbutton_t in_up, in_down;

#ifdef SP_GAME
kbutton_t in_buttons[32];

qboolean in_mlooking;

extern cvar_t* in_joystick;

extern cvar_t* j_pitch;
extern cvar_t* j_yaw;
extern cvar_t* j_forward;
extern cvar_t* j_side;
extern cvar_t* j_up;
extern cvar_t* j_pitch_axis;
extern cvar_t* j_yaw_axis;
extern cvar_t* j_forward_axis;
extern cvar_t* j_side_axis;
extern cvar_t* j_up_axis;
extern cvar_t* j_sensitivity;

static void IN_UseGivenForce()
{
#else
constexpr auto MAX_KBUTTONS = 32;

kbutton_t in_buttons[MAX_KBUTTONS];

qboolean in_mlooking;

void IN_Button11Down(void);
void IN_Button11Up(void);
void IN_Button10Down(void);
void IN_Button10Up(void);
void IN_Button6Down(void);
void IN_Button6Up(void);

static void IN_UseGivenForce(void)
{
#endif
	const char* c = Cmd_Argv(1);
	int force_num = 0;
	int genCmdNum = 0;

	if (c)
	{
		force_num = atoi(c);
	}
	else
	{
		return;
	}

	switch (force_num)
	{
#ifdef SP_GAME
#ifndef JK2_MODE
	case FP_DRAIN:
		genCmdNum = GENCMD_FORCE_DRAIN;
		break;
#endif // !JK2_MODE
#else
	case FP_DRAIN:
		IN_Button11Down();
		IN_Button11Up();
		break;
#endif

	case FP_PUSH:
		genCmdNum = GENCMD_FORCE_THROW;
		break;
	case FP_SPEED:
		genCmdNum = GENCMD_FORCE_SPEED;
		break;
	case FP_PULL:
		genCmdNum = GENCMD_FORCE_PULL;
		break;
	case FP_TELEPATHY:
		genCmdNum = GENCMD_FORCE_DISTRACT;
		break;
	case FP_GRIP:
#ifdef SP_GAME
		genCmdNum = GENCMD_FORCE_GRIP;
		break;
	case FP_LIGHTNING:
		genCmdNum = GENCMD_FORCE_LIGHTNING;
		break;

#ifndef JK2_MODE
	case FP_RAGE:
		genCmdNum = GENCMD_FORCE_RAGE;
		break;
	case FP_PROTECT:
		genCmdNum = GENCMD_FORCE_PROTECT;
		break;
	case FP_ABSORB:
		genCmdNum = GENCMD_FORCE_ABSORB;
		break;
	case FP_SEE:
		genCmdNum = GENCMD_FORCE_SEEING;
		break;
	case FP_DESTRUCTION:
		genCmdNum = GENCMD_FORCE_DESTRUCTION;
		break;
	case FP_STASIS:
		genCmdNum = GENCMD_FORCE_STASIS;
		break;
	case FP_GRASP:
		genCmdNum = GENCMD_FORCE_GRASP;
		break;
	case FP_REPULSE:
		genCmdNum = GENCMD_FORCE_REPULSE;
		break;
	case FP_LIGHTNING_STRIKE:
		genCmdNum = GENCMD_FORCE_LIGHTNING_STRIKE;
		break;
	case FP_DARK_STASIS:
		genCmdNum = GENCMD_FORCE_DARK_STASIS;
		break;
	case FP_BLAST:
		genCmdNum = GENCMD_FORCE_BLAST;
		break;
	case FP_FEAR:
		genCmdNum = GENCMD_FORCE_FEAR;
		break;
	case FP_DEADLYSIGHT:
		genCmdNum = GENCMD_FORCE_DEADLYSIGHT;
		break;
	case FP_PROJECTION:
		genCmdNum = GENCMD_FORCE_PROJECTION;
		break;
#endif // !JK2_MODE

	case FP_HEAL:
		genCmdNum = GENCMD_FORCE_HEAL;
		break;
	default:
		assert(0);
		break;
	}

	if (genCmdNum)
	{
#else
		IN_Button6Down();
		IN_Button6Up();
		break;
	case FP_LIGHTNING:
		IN_Button10Down();
		IN_Button10Up();
		break;
	case FP_RAGE:
		genCmdNum = GENCMD_FORCE_RAGE;
		break;
	case FP_PROTECT:
		genCmdNum = GENCMD_FORCE_PROTECT;
		break;
	case FP_ABSORB:
		genCmdNum = GENCMD_FORCE_ABSORB;
		break;
	case FP_SEE:
		genCmdNum = GENCMD_FORCE_SEEING;
		break;
	case FP_HEAL:
		genCmdNum = GENCMD_FORCE_HEAL;
		break;
	case FP_TEAM_HEAL:
		genCmdNum = GENCMD_FORCE_HEALOTHER;
		break;
	case FP_TEAM_FORCE:
		genCmdNum = GENCMD_FORCE_FORCEPOWEROTHER;
		break;
	case FP_DARK_STASIS:
		genCmdNum = GENCMD_FORCE_DARK_STASIS;
		break;
	case FP_PROJECTION:
		genCmdNum = GENCMD_FORCE_PROJECTION;
		break;
	default:
		assert(0);
		break;
	}

	if (genCmdNum != 0)
	{
#endif
		cl.gcmdSendValue = qtrue;
		cl.gcmdValue = genCmdNum;
	}
}

#ifdef SP_GAME
static void IN_MLookDown()
{
	in_mlooking = qtrue;
}

void IN_CenterView();

static void IN_MLookUp()
{
#else
static void IN_MLookDown(void)
{
	in_mlooking = qtrue;
}

void IN_CenterView(void);

static void IN_MLookUp(void)
{
#endif
	in_mlooking = qfalse;
	if (!cl_freelook->integer)
	{
		IN_CenterView();
	}
}

#ifndef SP_GAME
static void IN_GenCMD1(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_SABERSWITCH;
}

static void IN_GenCMD2(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_ENGAGE_DUEL;
}

static void IN_GenCMD3(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_FORCE_HEAL;
}

static void IN_GenCMD4(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_FORCE_SPEED;
}

static void IN_GenCMD5(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_FORCE_THROW;
}

static void IN_GenCMD6(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_FORCE_PULL;
}

static void IN_GenCMD7(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_FORCE_DISTRACT;
}

static void IN_GenCMD8(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_FORCE_RAGE;
}

static void IN_GenCMD9(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_FORCE_PROTECT;
}

static void IN_GenCMD10(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_FORCE_ABSORB;
}

static void IN_GenCMD11(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_FORCE_HEALOTHER;
}

static void IN_GenCMD12(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_FORCE_FORCEPOWEROTHER;
}

static void IN_GenCMD13(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_FORCE_SEEING;
}

static void IN_GenCMD14(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_USE_SEEKER;
}

static void IN_GenCMD15(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_USE_SHIELD;
}

static void IN_GenCMD16(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_USE_MEDPAC;
}

static void IN_GenCMD17(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_USE_MEDPAC_BIG;
}

static void IN_GenCMD18(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_USE_ELECTROBINOCULARS;
}

static void IN_GenCMD19(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_USE_SENTRY;
}

static void IN_GenCMD20(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_USE_JETPACK;
}

static void IN_GenCMD21(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_USE_HEALTHDISP;
}

static void IN_GenCMD22(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_USE_AMMODISP;
}

static void IN_GenCMD23(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_USE_EWEB;
}

static void IN_GenCMD24(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_USE_CLOAK;
}

static void IN_GenCMD25(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_FLAMETHROWER;
}

static void IN_GenCMD26(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_USE_SWOOP;
}

static void IN_GenCMD27(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_USE_DECCA;
}

static void IN_GenCMD28(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_USE_SPHERESHIELD;
}

static void IN_GenCMD29(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_USE_GRAPPLE;
}

static void IN_GenCMD30(void)
{
	if (Cvar_VariableIntegerValue("d_saberStanceDebug"))
	{
		Com_Printf("SABERSTANCEDEBUG: Gencmd on client set successfully.\n");
	}
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_SABERATTACKCYCLE;
}

static void IN_GenCMD31(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_TAUNT;
}

static void IN_GenCMD32(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_BOW;
}

static void IN_GenCMD33(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_MEDITATE;
}

static void IN_GenCMD34(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_FLOURISH;
}

static void IN_GenCMD35(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_GLOAT;
}

static void IN_GenCMD36(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_SURRENDER;
}

static void IN_GenCMD37(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_FORCE_DARK_STASIS;
}

static void IN_GenCMD38(void)
{
	cl.gcmdSendValue = qtrue;
	cl.gcmdValue = GENCMD_FORCE_PROJECTION;
}

//toggle automap view mode
static bool g_clAutoMapMode = false;

static void IN_AutoMapButton(void)
{
	g_clAutoMapMode = !g_clAutoMapMode;
}

//toggle between automap, radar, nothing
extern cvar_t* r_autoMap;

static void IN_AutoMapToggle(void)
{
	Cvar_User_SetValue("cg_drawRadar", !Cvar_VariableValue("cg_drawRadar"));
}

static void IN_VoiceChatButton(void)
{
	if (!cls.uiStarted)
	{
		//ui not loaded so this command is useless
		return;
	}
	UIVM_SetActiveMenu(UIMENU_VOICECHAT);
}
#endif

static void IN_KeyDown(kbutton_t* b)
{
	int k = 0;

	const char* c = Cmd_Argv(1);
	if (c[0])
	{
		k = atoi(c);
	}
	else
	{
		k = -1; // typed manually at the console for continuous down
	}

	if (k == b->down[0] || k == b->down[1])
	{
		return; // repeating key
	}

	if (!b->down[0])
	{
		b->down[0] = k;
	}
	else if (!b->down[1])
	{
		b->down[1] = k;
	}
	else
	{
		Com_Printf("Three keys down for a button!\n");
		return;
	}

	if (b->active)
	{
		return; // still down
	}

	// save timestamp for partial frame summing
	c = Cmd_Argv(2);
	b->downtime = atoi(c);

	b->active = qtrue;
	b->wasPressed = qtrue;
}

static void IN_KeyUp(kbutton_t* b)
{
	int k = 0;

	const char* c = Cmd_Argv(1);
	if (c[0])
	{
		k = atoi(c);
	}
	else
	{
		// typed manually at the console, assume for unsticking, so clear all
		b->down[0] = b->down[1] = 0;
		b->active = qfalse;
		return;
	}

	if (b->down[0] == k)
	{
		b->down[0] = 0;
	}
	else if (b->down[1] == k)
	{
		b->down[1] = 0;
	}
	else
	{
		return; // key up without coresponding down (menu pass through)
	}
	if (b->down[0] || b->down[1])
	{
		return; // some other key is still holding it down
	}

	b->active = qfalse;

	// save timestamp for partial frame summing
	c = Cmd_Argv(2);
	const unsigned uptime = atoi(c);
	if (uptime)
	{
		b->msec += uptime - b->downtime;
	}
	else
	{
		b->msec += frame_msec / 2;
	}

	b->active = qfalse;
}

/*
===============
CL_KeyState

Returns the fraction of the frame that the key was down
===============
*/
float CL_KeyState(kbutton_t* key)
{
	float val = 0.0f;

	int msec = key->msec;
	key->msec = 0;

	if (key->active)
	{
		// still down
		if (!key->downtime)
		{
			msec = com_frameTime;
		}
		else
		{
			msec += com_frameTime - key->downtime;
		}
		key->downtime = com_frameTime;
	}

#if 0
	if (msec) {
		Com_Printf("%i ", msec);
	}
#endif

	val = static_cast<float>(msec) / frame_msec;
	if (val < 0)
	{
		val = 0;
	}
	if (val > 1)
	{
		val = 1;
	}

	return val;
}

#ifdef SP_GAME
static void IN_UpDown() { IN_KeyDown(&in_up); }
static void IN_UpUp() { IN_KeyUp(&in_up); }
static void IN_DownDown() { IN_KeyDown(&in_down); }
static void IN_DownUp() { IN_KeyUp(&in_down); }
static void IN_LeftDown() { IN_KeyDown(&in_left); }
static void IN_LeftUp() { IN_KeyUp(&in_left); }
static void IN_RightDown() { IN_KeyDown(&in_right); }
static void IN_RightUp() { IN_KeyUp(&in_right); }
static void IN_ForwardDown() { IN_KeyDown(&in_forward); }
static void IN_ForwardUp() { IN_KeyUp(&in_forward); }
static void IN_BackDown() { IN_KeyDown(&in_back); }
static void IN_BackUp() { IN_KeyUp(&in_back); }
static void IN_LookupDown() { IN_KeyDown(&in_lookup); }
static void IN_LookupUp() { IN_KeyUp(&in_lookup); }
static void IN_LookdownDown() { IN_KeyDown(&in_lookdown); }
static void IN_LookdownUp() { IN_KeyUp(&in_lookdown); }
static void IN_MoveleftDown() { IN_KeyDown(&in_moveleft); }
static void IN_MoveleftUp() { IN_KeyUp(&in_moveleft); }
static void IN_MoverightDown() { IN_KeyDown(&in_moveright); }
static void IN_MoverightUp() { IN_KeyUp(&in_moveright); }
static void IN_SpeedDown() { IN_KeyDown(&in_speed); }
static void IN_SpeedUp() { IN_KeyUp(&in_speed); }
static void IN_StrafeDown() { IN_KeyDown(&in_strafe); }
static void IN_StrafeUp() { IN_KeyUp(&in_strafe); }

// (Bug 71, DH 2026-12-01) Force Fear, Deadly Sight, Blast and Projection have no button that a key can send: buttons
// 12 - 15 are grapple, kick, block and dash (q_shared.h), and BUTTON_PROJECTION is bit 16 - the usercmd carries 16
// button bits. Their key commands (+force_fear ...) used to set those four buttons. Now a press runs the power's own
// command once (force_fear ... - what the controls menu binds); the key's auto-repeat does nothing.
static qboolean in_forceOnceDown[4];

static void IN_ForceOnceDown(const int slot, const char* command)
{
	if (in_forceOnceDown[slot])
	{
		return; // still held: the key repeats
	}
	in_forceOnceDown[slot] = qtrue;
	// (at once, not appended: behind a "wait" in a config or a script the power would come late or never)
	Cbuf_ExecuteText(EXEC_NOW, command);
}

static void IN_ForceFearDown() { IN_ForceOnceDown(0, "force_fear\n"); }
static void IN_ForceFearUp() { in_forceOnceDown[0] = qfalse; }
static void IN_ForceDeadlySightDown() { IN_ForceOnceDown(1, "force_deadlysight\n"); }
static void IN_ForceDeadlySightUp() { in_forceOnceDown[1] = qfalse; }
static void IN_ForceBlastDown() { IN_ForceOnceDown(2, "force_blast\n"); }
static void IN_ForceBlastUp() { in_forceOnceDown[2] = qfalse; }
static void IN_ForceProjectionDown() { IN_ForceOnceDown(3, "force_projection\n"); }
static void IN_ForceProjectionUp() { in_forceOnceDown[3] = qfalse; }

static void IN_Button0Down() { IN_KeyDown(&in_buttons[0]); }
static void IN_Button0Up() { IN_KeyUp(&in_buttons[0]); }
static void IN_Button1Down() { IN_KeyDown(&in_buttons[1]); }
static void IN_Button1Up() { IN_KeyUp(&in_buttons[1]); }
static void IN_Button2Down() { IN_KeyDown(&in_buttons[2]); }
static void IN_Button2Up() { IN_KeyUp(&in_buttons[2]); }
static void IN_Button3Down() { IN_KeyDown(&in_buttons[3]); }
static void IN_Button3Up() { IN_KeyUp(&in_buttons[3]); }
static void IN_Button4Down() { IN_KeyDown(&in_buttons[4]); }
static void IN_Button4Up() { IN_KeyUp(&in_buttons[4]); }
static void IN_Button5Down() { IN_KeyDown(&in_buttons[5]); }
static void IN_Button5Up() { IN_KeyUp(&in_buttons[5]); }
static void IN_Button6Down() { IN_KeyDown(&in_buttons[6]); }
static void IN_Button6Up() { IN_KeyUp(&in_buttons[6]); }
static void IN_Button7Down() { IN_KeyDown(&in_buttons[7]); }
static void IN_Button7Up() { IN_KeyUp(&in_buttons[7]); }
static void IN_Button8Down() { IN_KeyDown(&in_buttons[8]); }
static void IN_Button8Up() { IN_KeyUp(&in_buttons[8]); }
static void IN_Button9Down() { IN_KeyDown(&in_buttons[9]); }
static void IN_Button9Up() { IN_KeyUp(&in_buttons[9]); }
static void IN_Button10Down() { IN_KeyDown(&in_buttons[10]); }
static void IN_Button10Up() { IN_KeyUp(&in_buttons[10]); }
static void IN_Button11Down() { IN_KeyDown(&in_buttons[11]); }
static void IN_Button11Up() { IN_KeyUp(&in_buttons[11]); }
static void IN_Button12Down() { IN_KeyDown(&in_buttons[12]); }
static void IN_Button12Up() { IN_KeyUp(&in_buttons[12]); }
static void IN_Button13Down() { IN_KeyDown(&in_buttons[13]); }
static void IN_Button13Up() { IN_KeyUp(&in_buttons[13]); }
static void IN_Button14Down() { IN_KeyDown(&in_buttons[14]); }
static void IN_Button14Up() { IN_KeyUp(&in_buttons[14]); }
static void IN_Button15Down() { IN_KeyDown(&in_buttons[15]); }
static void IN_Button15Up() { IN_KeyUp(&in_buttons[15]); }
static void IN_Button16Down() { IN_KeyDown(&in_buttons[16]); }
static void IN_Button16Up() { IN_KeyUp(&in_buttons[16]); }
static void IN_Button17Down() { IN_KeyDown(&in_buttons[17]); }
static void IN_Button17Up() { IN_KeyUp(&in_buttons[17]); }
static void IN_Button18Down() { IN_KeyDown(&in_buttons[18]); }
static void IN_Button18Up() { IN_KeyUp(&in_buttons[18]); }
static void IN_Button19Down() { IN_KeyDown(&in_buttons[19]); }
static void IN_Button19Up() { IN_KeyUp(&in_buttons[19]); }
static void IN_Button20Down() { IN_KeyDown(&in_buttons[20]); }
static void IN_Button20Up() { IN_KeyUp(&in_buttons[20]); }

void IN_CenterView()
{
	cl.viewangles[PITCH] = -SHORT2ANGLE(cl.frame.ps.delta_angles[PITCH]);
}
#else
constexpr auto AUTOMAP_KEY_FORWARD = 1;
constexpr auto AUTOMAP_KEY_BACK = 2;
constexpr auto AUTOMAP_KEY_YAWLEFT = 3;
constexpr auto AUTOMAP_KEY_YAWRIGHT = 4;
constexpr auto AUTOMAP_KEY_PITCHUP = 5;
constexpr auto AUTOMAP_KEY_PITCHDOWN = 6;
constexpr auto AUTOMAP_KEY_DEFAULTVIEW = 7;

static autoMapInput_t g_clAutoMapInput;
//intercept certain keys during automap mode
static void CL_AutoMapKey(const int autoMapKey, const qboolean up)
{
	const auto data = reinterpret_cast<autoMapInput_t*>(cl.mSharedMemory);

	switch (autoMapKey)
	{
	case AUTOMAP_KEY_FORWARD:
		if (up)
		{
			g_clAutoMapInput.up = 0.0f;
		}
		else
		{
			g_clAutoMapInput.up = 16.0f;
		}
		break;
	case AUTOMAP_KEY_BACK:
		if (up)
		{
			g_clAutoMapInput.down = 0.0f;
		}
		else
		{
			g_clAutoMapInput.down = 16.0f;
		}
		break;
	case AUTOMAP_KEY_YAWLEFT:
		if (up)
		{
			g_clAutoMapInput.yaw = 0.0f;
		}
		else
		{
			g_clAutoMapInput.yaw = -4.0f;
		}
		break;
	case AUTOMAP_KEY_YAWRIGHT:
		if (up)
		{
			g_clAutoMapInput.yaw = 0.0f;
		}
		else
		{
			g_clAutoMapInput.yaw = 4.0f;
		}
		break;
	case AUTOMAP_KEY_PITCHUP:
		if (up)
		{
			g_clAutoMapInput.pitch = 0.0f;
		}
		else
		{
			g_clAutoMapInput.pitch = -4.0f;
		}
		break;
	case AUTOMAP_KEY_PITCHDOWN:
		if (up)
		{
			g_clAutoMapInput.pitch = 0.0f;
		}
		else
		{
			g_clAutoMapInput.pitch = 4.0f;
		}
		break;
	case AUTOMAP_KEY_DEFAULTVIEW:
		memset(&g_clAutoMapInput, 0, sizeof(autoMapInput_t));
		g_clAutoMapInput.goToDefaults = qtrue;
		break;
	default:
		break;
	}

	memcpy(data, &g_clAutoMapInput, sizeof(autoMapInput_t));

	if (cls.cgameStarted)
	{
		CGVM_AutomapInput();
	}

	g_clAutoMapInput.goToDefaults = qfalse;
}

static void IN_UpDown(void)
{
	if (g_clAutoMapMode)
	{
		CL_AutoMapKey(AUTOMAP_KEY_PITCHUP, qfalse);
	}
	else
	{
		IN_KeyDown(&in_up);
	}
}

static void IN_UpUp(void)
{
	if (g_clAutoMapMode)
	{
		CL_AutoMapKey(AUTOMAP_KEY_PITCHUP, qtrue);
	}
	else
	{
		IN_KeyUp(&in_up);
	}
}

static void IN_DownDown(void)
{
	if (g_clAutoMapMode)
	{
		CL_AutoMapKey(AUTOMAP_KEY_PITCHDOWN, qfalse);
	}
	else
	{
		IN_KeyDown(&in_down);
	}
}

static void IN_DownUp(void)
{
	if (g_clAutoMapMode)
	{
		CL_AutoMapKey(AUTOMAP_KEY_PITCHDOWN, qtrue);
	}
	else
	{
		IN_KeyUp(&in_down);
	}
}

static void IN_LeftDown(void) { IN_KeyDown(&in_left); }
static void IN_LeftUp(void) { IN_KeyUp(&in_left); }
static void IN_RightDown(void) { IN_KeyDown(&in_right); }
static void IN_RightUp(void) { IN_KeyUp(&in_right); }

static void IN_ForwardDown(void)
{
	if (g_clAutoMapMode)
	{
		CL_AutoMapKey(AUTOMAP_KEY_FORWARD, qfalse);
	}
	else
	{
		IN_KeyDown(&in_forward);
	}
}

static void IN_ForwardUp(void)
{
	if (g_clAutoMapMode)
	{
		CL_AutoMapKey(AUTOMAP_KEY_FORWARD, qtrue);
	}
	else
	{
		IN_KeyUp(&in_forward);
	}
}

static void IN_BackDown(void)
{
	if (g_clAutoMapMode)
	{
		CL_AutoMapKey(AUTOMAP_KEY_BACK, qfalse);
	}
	else
	{
		IN_KeyDown(&in_back);
	}
}

static void IN_BackUp(void)
{
	if (g_clAutoMapMode)
	{
		CL_AutoMapKey(AUTOMAP_KEY_BACK, qtrue);
	}
	else
	{
		IN_KeyUp(&in_back);
	}
}

static void IN_LookupDown(void) { IN_KeyDown(&in_lookup); }
static void IN_LookupUp(void) { IN_KeyUp(&in_lookup); }
static void IN_LookdownDown(void) { IN_KeyDown(&in_lookdown); }
static void IN_LookdownUp(void) { IN_KeyUp(&in_lookdown); }

static void IN_MoveleftDown(void)
{
	if (g_clAutoMapMode)
	{
		CL_AutoMapKey(AUTOMAP_KEY_YAWLEFT, qfalse);
	}
	else
	{
		IN_KeyDown(&in_moveleft);
	}
}

static void IN_MoveleftUp(void)
{
	if (g_clAutoMapMode)
	{
		CL_AutoMapKey(AUTOMAP_KEY_YAWLEFT, qtrue);
	}
	else
	{
		IN_KeyUp(&in_moveleft);
	}
}

static void IN_MoverightDown(void)
{
	if (g_clAutoMapMode)
	{
		CL_AutoMapKey(AUTOMAP_KEY_YAWRIGHT, qfalse);
	}
	else
	{
		IN_KeyDown(&in_moveright);
	}
}

static void IN_MoverightUp(void)
{
	if (g_clAutoMapMode)
	{
		CL_AutoMapKey(AUTOMAP_KEY_YAWRIGHT, qtrue);
	}
	else
	{
		IN_KeyUp(&in_moveright);
	}
}

static void IN_SpeedDown(void) { IN_KeyDown(&in_speed); }
static void IN_SpeedUp(void) { IN_KeyUp(&in_speed); }
static void IN_StrafeDown(void) { IN_KeyDown(&in_strafe); }
static void IN_StrafeUp(void) { IN_KeyUp(&in_strafe); }

static void IN_Button0Down(void) { IN_KeyDown(&in_buttons[0]); }
static void IN_Button0Up(void) { IN_KeyUp(&in_buttons[0]); }
static void IN_Button1Down(void) { IN_KeyDown(&in_buttons[1]); }
static void IN_Button1Up(void) { IN_KeyUp(&in_buttons[1]); }
static void IN_Button2Down(void) { IN_KeyDown(&in_buttons[2]); }
static void IN_Button2Up(void) { IN_KeyUp(&in_buttons[2]); }
static void IN_Button3Down(void) { IN_KeyDown(&in_buttons[3]); }
static void IN_Button3Up(void) { IN_KeyUp(&in_buttons[3]); }
static void IN_Button4Down(void) { IN_KeyDown(&in_buttons[4]); }
static void IN_Button4Up(void) { IN_KeyUp(&in_buttons[4]); }

static void IN_Button5Down(void) //use key
{
	if (g_clAutoMapMode)
	{
		CL_AutoMapKey(AUTOMAP_KEY_DEFAULTVIEW, qfalse);
	}
	else
	{
		IN_KeyDown(&in_buttons[5]);
	}
}

static void IN_Button5Up(void) { IN_KeyUp(&in_buttons[5]); }
void IN_Button6Down(void) { IN_KeyDown(&in_buttons[6]); }
void IN_Button6Up(void) { IN_KeyUp(&in_buttons[6]); }
static void IN_Button7Down(void) { IN_KeyDown(&in_buttons[7]); }
static void IN_Button7Up(void) { IN_KeyUp(&in_buttons[7]); }
static void IN_Button8Down(void) { IN_KeyDown(&in_buttons[8]); }
static void IN_Button8Up(void) { IN_KeyUp(&in_buttons[8]); }
static void IN_Button9Down(void) { IN_KeyDown(&in_buttons[9]); }
static void IN_Button9Up(void) { IN_KeyUp(&in_buttons[9]); }
void IN_Button10Down(void) { IN_KeyDown(&in_buttons[10]); }
void IN_Button10Up(void) { IN_KeyUp(&in_buttons[10]); }
void IN_Button11Down(void) { IN_KeyDown(&in_buttons[11]); }
void IN_Button11Up(void) { IN_KeyUp(&in_buttons[11]); }
static void IN_Button12Down(void) { IN_KeyDown(&in_buttons[12]); }
static void IN_Button12Up(void) { IN_KeyUp(&in_buttons[12]); }
static void IN_Button13Down(void) { IN_KeyDown(&in_buttons[13]); }
static void IN_Button13Up(void) { IN_KeyUp(&in_buttons[13]); }
static void IN_Button14Down(void) { IN_KeyDown(&in_buttons[14]); }
static void IN_Button14Up(void) { IN_KeyUp(&in_buttons[14]); }
static void IN_Button15Down(void) { IN_KeyDown(&in_buttons[15]); }
static void IN_Button15Up(void) { IN_KeyUp(&in_buttons[15]); }
static void IN_Button16Down(void) { IN_KeyDown(&in_buttons[16]); }
static void IN_Button16Up(void) { IN_KeyUp(&in_buttons[16]); }
static void IN_Button17Down(void) { IN_KeyDown(&in_buttons[17]); }
static void IN_Button17Up(void) { IN_KeyUp(&in_buttons[17]); }
static void IN_Button18Down(void) { IN_KeyDown(&in_buttons[18]); }
static void IN_Button18Up(void) { IN_KeyUp(&in_buttons[18]); }
static void IN_Button19Down(void) { IN_KeyDown(&in_buttons[19]); }
static void IN_Button19Up(void) { IN_KeyUp(&in_buttons[19]); }
static void IN_Button20Down(void) { IN_KeyDown(&in_buttons[20]); }
static void IN_Button20Up(void) { IN_KeyUp(&in_buttons[20]); }

void IN_CenterView(void)
{
	cl.viewangles[PITCH] = -SHORT2ANGLE(cl.snap.ps.delta_angles[PITCH]);
}
#endif

//==========================================================================

cvar_t* cl_upspeed;
cvar_t* cl_forwardspeed;
cvar_t* cl_sidespeed;

cvar_t* cl_yawspeed;
cvar_t* cl_pitchspeed;

cvar_t* cl_run;

cvar_t* cl_anglespeedkey;

#ifdef SP_GAME
static qboolean CL_VehicleKeyYaw(); // (2026-12-12) below

/*
================
CL_AdjustAngles

Moves the local angle positions
================
*/
static void CL_AdjustAngles()
{
#else
/*
================
CL_AdjustAngles

Moves the local angle positions
================
*/
/*
================
CL_VehicleStickLook

Piloting a vehicle with a controller: how fast the stick turns the view, as a part of its speed on foot
(cg_vehicleStickPitch / cg_vehicleStickYaw), the way singleplayer does it (cg_view.cpp CG_VehicleStickLook).
The vehicle's mouse speeds are not made for a stick: they turned it far too fast. A stick is bound to the look
keys, so it is either at rest or turning at full speed: to make small corrections possible, a turn starts at a
part of its speed and comes up to all of it over cg_vehicleStickEaseIn milliseconds.
qfalse: not piloting a vehicle with a controller (the look keys keep their normal speeds)
================
*/
extern cvar_t* in_joystick;
static cvar_t* cl_vehicleStickYaw;
static cvar_t* cl_vehicleStickPitch;
static cvar_t* cl_vehicleStickEaseIn;
static constexpr float STICK_EASE_START = 0.35f; // the part of its speed a turn starts at
static constexpr int STICK_TURN_GAP = 120; // msec without turning after which the next turn is a new one

static qboolean CL_VehicleKeyYaw(void); // (2026-12-12) below

static qboolean CL_VehicleStickLook(float* pitchScale, float* yawScale)
{
	static int turnStart[2] = { 0, 0 };
	static int turnTime[2] = { 0, 0 };

	if (!in_joystick || !in_joystick->integer || !cl_vehicleStickYaw || !cl.snap.valid
		|| !cl.snap.ps.m_iVehicleNum || cl.snap.ps.generic1) // in a vehicle, not as a passenger
	{
		return qfalse;
	}

	const qboolean turning[2] = {
		static_cast<qboolean>(in_lookup.active || in_lookdown.active),
		static_cast<qboolean>(in_left.active || in_right.active) };
	const float fullSpeed[2] = { cl_vehicleStickPitch->value, cl_vehicleStickYaw->value };
	float* const scale[2] = { pitchScale, yawScale };

	for (int axis = PITCH; axis <= YAW; axis++)
	{
		if (cls.realtime < turnTime[axis])
		{
			turnTime[axis] = turnStart[axis] = 0;
		}
		if (turning[axis])
		{
			if (cls.realtime - turnTime[axis] > STICK_TURN_GAP)
			{
				turnStart[axis] = cls.realtime;
			}
			turnTime[axis] = cls.realtime;
		}

		float frac = 1.0f;
		if (cl_vehicleStickEaseIn->value > 0.0f)
		{
			float eased = static_cast<float>(cls.realtime - turnStart[axis]) / cl_vehicleStickEaseIn->value;
			if (eased > 1.0f)
			{
				eased = 1.0f;
			}
			frac = STICK_EASE_START + (1.0f - STICK_EASE_START) * eased;
		}
		*scale[axis] = Com_Clamp(0.02f, 2.0f, fullSpeed[axis]) * frac;
	}
	return qtrue;
}

static void CL_AdjustAngles(void)
{
#endif
	float speed = 0.0f;

	if (in_speed.active)
	{
		speed = 0.001 * cls.frametime * cl_anglespeedkey->value;
	}
	else
	{
		speed = 0.001 * cls.frametime;
	}

#ifndef SP_GAME
	// a controller in a vehicle has a speed of its own
	float keyPitchScale = 0.0f;
	float keyYawScale = 0.0f;
	const qboolean stickLook = CL_VehicleStickLook(&keyPitchScale, &keyYawScale);
#endif

	// (2026-12-12) a modern vehicle: the turn keys turn at its own turn rate (CL_VehicleKeyYaw), as MP
	if (!in_strafe.active && !CL_VehicleKeyYaw())
	{
#ifdef SP_GAME
		if (cl_keyYawScale > 0.0f)
		{
			//the cgame gave the keys a speed of their own (a vehicle: the mouse override is far too slow for a stick)
			cl.viewangles[YAW] -= cl_keyYawScale * speed * cl_yawspeed->value * CL_KeyState(&in_right);
			cl.viewangles[YAW] += cl_keyYawScale * speed * cl_yawspeed->value * CL_KeyState(&in_left);
		}
		else if (cl_mYawOverride)
		{
			cl.viewangles[YAW] -= cl_mYawOverride * 5.0f * speed * cl_yawspeed->value * CL_KeyState(&in_right);
			cl.viewangles[YAW] += cl_mYawOverride * 5.0f * speed * cl_yawspeed->value * CL_KeyState(&in_left);
#else
		if (stickLook)
		{
			cl.viewangles[YAW] -= keyYawScale * speed * cl_yawspeed->value * CL_KeyState(&in_right);
			cl.viewangles[YAW] += keyYawScale * speed * cl_yawspeed->value * CL_KeyState(&in_left);
		}
		else if (cl_mYawOverride)
		{
			if (cl_mSensitivityOverride)
			{
				cl.viewangles[YAW] -= cl_mYawOverride * cl_mSensitivityOverride * speed * cl_yawspeed->value *
					CL_KeyState(&in_right);
				cl.viewangles[YAW] += cl_mYawOverride * cl_mSensitivityOverride * speed * cl_yawspeed->value *
					CL_KeyState(&in_left);
			}
			else
			{
				cl.viewangles[YAW] -= cl_mYawOverride * OVERRIDE_MOUSE_SENSITIVITY * speed * cl_yawspeed->value *
					CL_KeyState(&in_right);
				cl.viewangles[YAW] += cl_mYawOverride * OVERRIDE_MOUSE_SENSITIVITY * speed * cl_yawspeed->value *
					CL_KeyState(&in_left);
			}
#endif
		}
		else
		{
			cl.viewangles[YAW] -= speed * cl_yawspeed->value * CL_KeyState(&in_right);
			cl.viewangles[YAW] += speed * cl_yawspeed->value * CL_KeyState(&in_left);
		}
	}

#ifdef SP_GAME
	if (cl_keyPitchScale > 0.0f)
	{
		cl.viewangles[PITCH] -= cl_keyPitchScale * speed * cl_pitchspeed->value * CL_KeyState(&in_lookup);
		cl.viewangles[PITCH] += cl_keyPitchScale * speed * cl_pitchspeed->value * CL_KeyState(&in_lookdown);
	}
	else if (cl_mPitchOverride)
	{
		cl.viewangles[PITCH] -= cl_mPitchOverride * 5.0f * speed * cl_pitchspeed->value * CL_KeyState(&in_lookup);
		cl.viewangles[PITCH] += cl_mPitchOverride * 5.0f * speed * cl_pitchspeed->value * CL_KeyState(&in_lookdown);
#else
	if (stickLook)
	{
		cl.viewangles[PITCH] -= keyPitchScale * speed * cl_pitchspeed->value * CL_KeyState(&in_lookup);
		cl.viewangles[PITCH] += keyPitchScale * speed * cl_pitchspeed->value * CL_KeyState(&in_lookdown);
	}
	else if (cl_mPitchOverride)
	{
		if (cl_mSensitivityOverride)
		{
			cl.viewangles[PITCH] -= cl_mPitchOverride * cl_mSensitivityOverride * speed * cl_pitchspeed->value *
				CL_KeyState(&in_lookup);
			cl.viewangles[PITCH] += cl_mPitchOverride * cl_mSensitivityOverride * speed * cl_pitchspeed->value *
				CL_KeyState(&in_lookdown);
		}
		else
		{
			cl.viewangles[PITCH] -= cl_mPitchOverride * OVERRIDE_MOUSE_SENSITIVITY * speed * cl_pitchspeed->value *
				CL_KeyState(&in_lookup);
			cl.viewangles[PITCH] += cl_mPitchOverride * OVERRIDE_MOUSE_SENSITIVITY * speed * cl_pitchspeed->value *
				CL_KeyState(&in_lookdown);
		}
#endif
	}
	else
	{
		cl.viewangles[PITCH] -= speed * cl_pitchspeed->value * CL_KeyState(&in_lookup);
		cl.viewangles[PITCH] += speed * cl_pitchspeed->value * CL_KeyState(&in_lookdown);
	}
}

/*
================
CL_KeyMove

Sets the usercmd_t based on key states
================
*/
static void CL_KeyMove(usercmd_t* cmd)
{
	int movespeed = 0;

	//
	// adjust for speed key / running
	// the walking flag is to keep animations consistant
	// even during acceleration and develeration
	//
	if (in_speed.active ^ cl_run->integer)
	{
		movespeed = 127;
		cmd->buttons &= ~BUTTON_WALKING;
	}
	else
	{
		cmd->buttons |= BUTTON_WALKING;
		movespeed = 64;
	}

	int forward = 0;
	int side = 0;
	int up = 0;
	if (in_strafe.active)
	{
		side += movespeed * CL_KeyState(&in_right);
		side -= movespeed * CL_KeyState(&in_left);
	}

	side += movespeed * CL_KeyState(&in_moveright);
	side -= movespeed * CL_KeyState(&in_moveleft);

	up += movespeed * CL_KeyState(&in_up);
	up -= movespeed * CL_KeyState(&in_down);

	forward += movespeed * CL_KeyState(&in_forward);
	forward -= movespeed * CL_KeyState(&in_back);

	cmd->forwardmove = ClampChar(forward);
	cmd->rightmove = ClampChar(side);
	cmd->upmove = ClampChar(up);
}

#ifdef SP_GAME
void _UI_MouseEvent(int dx, int dy);
#endif

/*
=================
CL_MouseEvent
=================
*/
void CL_MouseEvent(const int dx, const int dy, int time)
{
#ifdef SP_GAME
	if (Key_GetCatcher() & KEYCATCH_UI)
	{
		_UI_MouseEvent(dx, dy);
#else
	if (g_clAutoMapMode && cls.cgameStarted)
	{
		//automap input
		const auto data = reinterpret_cast<autoMapInput_t*>(cl.mSharedMemory);

		g_clAutoMapInput.yaw = dx;
		g_clAutoMapInput.pitch = dy;
		memcpy(data, &g_clAutoMapInput, sizeof(autoMapInput_t));
		CGVM_AutomapInput();

		g_clAutoMapInput.yaw = 0.0f;
		g_clAutoMapInput.pitch = 0.0f;
	}
	else if (Key_GetCatcher() & KEYCATCH_UI)
	{
		UIVM_MouseEvent(dx, dy);
	}
	else if (Key_GetCatcher() & KEYCATCH_CGAME)
	{
		CGVM_MouseEvent(dx, dy);
#endif
	}
	else
	{
		cl.mouseDx[cl.mouseIndex] += dx;
		cl.mouseDy[cl.mouseIndex] += dy;
	}
}

/*
=================
CL_JoystickEvent

Joystick values stay set until changed
=================
*/
void CL_JoystickEvent(const int axis, const int value, int time)
{
	if (axis < 0 || axis >= MAX_JOYSTICK_AXIS)
	{
		Com_Error(ERR_DROP, "CL_JoystickEvent: bad axis %i", axis);
	}

	if (Key_GetCatcher() & (KEYCATCH_UI))
	{
		return;
	}
	cl.joystickAxis[axis] = value;
}

#ifndef SP_GAME
/*
=================
CL_JoystickMove
=================
*/
extern cvar_t* in_joystick;

extern cvar_t* j_pitch;
extern cvar_t* j_yaw;
extern cvar_t* j_forward;
extern cvar_t* j_side;
extern cvar_t* j_up;
extern cvar_t* j_pitch_axis;
extern cvar_t* j_yaw_axis;
extern cvar_t* j_forward_axis;
extern cvar_t* j_side_axis;
extern cvar_t* j_up_axis;
extern cvar_t* j_sensitivity;
#endif

/*
=================
CL_JoystickMove
=================
*/
static void CL_JoystickMove(usercmd_t* cmd)
{
	float	anglespeed = 0.0f;

	if (!in_joystick->integer)
	{
		return;
	}

	float yaw = j_yaw->value * cl.joystickAxis[j_yaw_axis->integer];
	float right = j_side->value * cl.joystickAxis[j_side_axis->integer];
	float forward = j_forward->value * cl.joystickAxis[j_forward_axis->integer];
	float pitch = j_pitch->value * cl.joystickAxis[j_pitch_axis->integer];
	float up = j_up->value * cl.joystickAxis[j_up_axis->integer];

	if (!(in_speed.active ^ cl_run->integer))
	{
		cmd->buttons |= BUTTON_WALKING;
	}
	else if (pitch <= 180 && pitch >= -180 && pitch != 0)
	{
		cmd->buttons |= BUTTON_WALKING;
	}

	if (in_speed.active)
	{
		anglespeed = 0.001 * cls.frametime * cl_anglespeedkey->value;
	}
	else
	{
		anglespeed = 0.001 * cls.frametime;
	}

	if (!in_strafe.active)
	{
		if (cl_mYawOverride)
		{
#ifdef SP_GAME
			cl.viewangles[YAW] += 5.0f * cl_mYawOverride * yaw;
#else
			if (cl_mSensitivityOverride)
			{
				cl.viewangles[YAW] += cl_mYawOverride * cl_mSensitivityOverride * yaw / 2.0f;
			}
			else
			{
				cl.viewangles[YAW] += cl_mYawOverride * OVERRIDE_MOUSE_SENSITIVITY * yaw / 2.0f;
			}
#endif
		}
		else
		{
			cl.viewangles[YAW] += anglespeed * (yaw * j_sensitivity->value);
		}
		cmd->rightmove = ClampCharMove(cmd->rightmove + (int)right);
	}
	else
	{
		cl.viewangles[YAW] += anglespeed * right;
		cmd->rightmove = ClampCharMove(cmd->rightmove + (int)yaw);
	}

	if (in_mlooking || cl_freelook->integer)
	{
		if (cl_mPitchOverride)
		{
#ifdef SP_GAME
			cl.viewangles[PITCH] += 5.0f * cl_mPitchOverride * forward;
#else
			if (cl_mSensitivityOverride)
			{
				cl.viewangles[PITCH] += cl_mPitchOverride * cl_mSensitivityOverride * forward / 2.0f;
			}
			else
			{
				cl.viewangles[PITCH] += cl_mPitchOverride * OVERRIDE_MOUSE_SENSITIVITY * forward / 2.0f;
			}
#endif
		}
		else
		{
			cl.viewangles[PITCH] -= anglespeed * ((forward / 11.38) * j_sensitivity->value);
		}
#ifdef SP_GAME
		cmd->forwardmove = ClampCharMove(cmd->forwardmove - (int)pitch);
#else
		cmd->forwardmove = ClampCharMove(cmd->forwardmove + (int)pitch);
#endif
	}
	else
	{
		cl.viewangles[PITCH] += anglespeed * pitch;
		cmd->forwardmove = ClampCharMove(cmd->forwardmove + (int)forward);
	}

	cmd->upmove = ClampCharMove(cmd->upmove + (int)up);

#if 0
	if (!in_strafe.active)
	{
		if (cl_mYawOverride)
		{
#ifdef SP_GAME
			cl.viewangles[YAW] += 5.0f * cl_mYawOverride * cl.joystickAxis[AXIS_SIDE];
#else
			if (cl_mSensitivityOverride)
			{
				cl.viewangles[YAW] += cl_mYawOverride * cl_mSensitivityOverride * cl.joystickAxis[AXIS_SIDE] / 2.0f;
			}
			else
			{
				cl.viewangles[YAW] += cl_mYawOverride * OVERRIDE_MOUSE_SENSITIVITY * cl.joystickAxis[AXIS_SIDE] / 2.0f;
			}
#endif
		}
		else
		{
			cl.viewangles[YAW] += anglespeed * (cl_yawspeed->value / 100.0f) * cl.joystickAxis[AXIS_SIDE];
		}
	}
	else
	{
		cmd->rightmove = ClampChar(cmd->rightmove + cl.joystickAxis[AXIS_SIDE]);
	}

#ifdef SP_GAME
	if (in_mlooking)
	{
		if (cl_mPitchOverride)
		{
			cl.viewangles[PITCH] += 5.0f * cl_mPitchOverride * cl.joystickAxis[AXIS_FORWARD];
#else
	if (in_mlooking || cl_freelook->integer)
	{
		if (cl_mPitchOverride)
		{
			if (cl_mSensitivityOverride)
			{
				cl.viewangles[PITCH] += cl_mPitchOverride * cl_mSensitivityOverride * cl.joystickAxis[AXIS_FORWARD] / 2.0f;
			}
			else
			{
				cl.viewangles[PITCH] += cl_mPitchOverride * OVERRIDE_MOUSE_SENSITIVITY * cl.joystickAxis[AXIS_FORWARD] / 2.0f;
			}
#endif
		}
		else
		{
			cl.viewangles[PITCH] += anglespeed * (cl_pitchspeed->value / 100.0f) * cl.joystickAxis[AXIS_FORWARD];
		}
	}
	else
	{
		cmd->forwardmove = ClampChar(cmd->forwardmove + cl.joystickAxis[AXIS_FORWARD]);
	}

	cmd->upmove = ClampChar(cmd->upmove + cl.joystickAxis[AXIS_UP]);
#endif
}

/*
=================
CL_FighterPadMove

(2026-10-13) Battlefront II (2017) like controller flying while piloting a fighter (cl_fighterPad 1 and
g_fighterArcade 1), as MP: right stick = turn rate (the deflection sets how fast the aim turns, deg/s, with a small
round dead zone and a curve for fine aiming; the ship follows the aim at its own turn rate), left stick up / down =
throttle (the speed holds when the stick is centred), left stick left / right = roll (the fighter code rolls with the
strafe move and levels out on release), boost = the fighter's turbo (the jump button, or +speed: the left trigger),
fire as before. Meanwhile the sticks press no keys (in_padStickKeysOff). cl_fighterPadSim "lx ly rx ry" (cheat
protected) stands in for the sticks, for a scripted test without a controller.
=================
*/
/*
=================
CL_FighterPadMove

(2026-10-13) Battlefront II (2017) like controller flying while piloting a fighter (cl_fighterPad 1 and the server's
g_fighterArcade 1): right stick = turn rate (the deflection sets how fast the aim turns, deg/s, with a small round
dead zone and a curve for fine aiming; the ship follows the aim at its own turn rate), left stick up / down = throttle
(the speed holds when the stick is centred), left stick left / right = roll (the fighter code rolls with the strafe
move and levels out on release), boost = the fighter's turbo (the jump button, or +speed: the left trigger), fire as before.
Meanwhile the sticks press no keys (in_padStickKeysOff). cl_fighterPadSim "lx ly rx ry" (cheat protected) stands in
for the sticks, for a scripted test without a controller.
=================
*/
extern float IN_GamepadStick(int axis);
static cvar_t* cl_fighterPad;
static cvar_t* cl_fighterPadYawRate;
static cvar_t* cl_fighterPadPitchRate;
static cvar_t* cl_fighterPadDeadzone;
static cvar_t* cl_fighterPadExpo;
static cvar_t* cl_fighterPadInvert;
static cvar_t* cl_fighterPadSim;
static cvar_t* cl_fighterPilot;
static cvar_t* in_padStickKeysOff;
static constexpr float FIGHTER_PAD_THROTTLE = 0.25f; // left stick part up / down that works the throttle

#ifdef SP_GAME
static qboolean CL_FighterPadActive()
{
	return static_cast<qboolean>(cl_fighterPad && cl_fighterPad->integer
		&& Cvar_VariableIntegerValue("g_fighterArcade")
		&& cl_fighterPilot->integer
		&& cls.state == CA_ACTIVE
		&& !(Key_GetCatcher() & (KEYCATCH_UI | KEYCATCH_CONSOLE)));
}

static qboolean CL_VehiclePadActive(); // (2026-12-12) below

// while a controller flies a fighter (or pilots a modern vehicle) its sticks press no keys (sdl_input.cpp); every
// frame, also when not connected
static void CL_FighterPadKeys()
{
#else
static qboolean CL_FighterPadActive(void)
{
	return static_cast<qboolean>(cl_fighterPad && cl_fighterPad->integer
		&& Cvar_VariableIntegerValue("g_fighterArcade")
		&& cl_fighterPilot->integer
		&& cls.state == CA_ACTIVE && cl.snap.valid && cl.snap.ps.m_iVehicleNum && !cl.snap.ps.generic1
		&& !(Key_GetCatcher() & (KEYCATCH_UI | KEYCATCH_CONSOLE)));
}

static qboolean CL_VehiclePadActive(void); // (2026-12-12) below

// while a controller flies a fighter (or pilots a modern vehicle) its sticks press no keys (sdl_input.cpp); every
// frame, also when not connected
static void CL_FighterPadKeys(void)
{
#endif
	const int off = CL_FighterPadActive() || CL_VehiclePadActive() ? 1 : 0;

	if (in_padStickKeysOff && in_padStickKeysOff->integer != off)
	{
		Cvar_Set("in_padStickKeysOff", off ? "1" : "0");
	}
}

// a stick with a round dead zone and the response curve: -1 .. 1 per axis
static void CL_FighterPadStick(const float x, const float y, float* outX, float* outY)
{
	const float dead = Com_Clamp(0.0f, 0.9f, cl_fighterPadDeadzone->value);
	const float mag = sqrtf(x * x + y * y);

	if (mag <= dead)
	{
		*outX = *outY = 0.0f;
		return;
	}
	float m = ((mag > 1.0f ? 1.0f : mag) - dead) / (1.0f - dead);
	m = powf(m, Com_Clamp(1.0f, 4.0f, cl_fighterPadExpo->value));
	*outX = x / mag * m;
	*outY = y / mag * m;
}

static void CL_FighterPadMove(usercmd_t* cmd)
{
	float stick[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	float sx = 0.0f, sy = 0.0f;

	if (!CL_FighterPadActive())
	{
		return;
	}

	if (cl_fighterPadSim->string[0])
	{
		//test: fixed stick deflections
		if (sscanf(cl_fighterPadSim->string, "%f %f %f %f", &stick[0], &stick[1], &stick[2], &stick[3]) < 1)
		{
			return;
		}
	}
	else
	{
		for (int i = 0; i < 4; i++)
		{
			stick[i] = IN_GamepadStick(i);
		}
	}

	//right stick: turn rate
	const float dt = 0.001f * cls.frametime;
	CL_FighterPadStick(stick[2], stick[3], &sx, &sy);
	cl.viewangles[YAW] -= sx * cl_fighterPadYawRate->value * dt;
	cl.viewangles[PITCH] += (cl_fighterPadInvert->integer ? -sy : sy) * cl_fighterPadPitchRate->value * dt;

	//left stick: throttle (up = faster) and roll
	CL_FighterPadStick(stick[0], stick[1], &sx, &sy);
	if (sy < -FIGHTER_PAD_THROTTLE)
	{
		cmd->forwardmove = 127;
	}
	else if (sy > FIGHTER_PAD_THROTTLE)
	{
		cmd->forwardmove = -127;
	}
	if (sx != 0.0f)
	{
		cmd->rightmove = ClampCharMove(static_cast<int>(sx * 127.0f));
	}

	//the sprint button (+speed, the left trigger) boosts too, as the jump button: the fighter's turbo
	if (in_speed.active)
	{
		cmd->upmove = 127;
	}
}

/*
=================
CL_VehicleModernMove

(2026-12-12) g_vehicleModernControls, as MP (codemp/client/cl_input.cpp): the pilot of a modern swoop / speeder,
animal or walker steers the same way with every input. The cgame tells the vehicle's top turn rate at its speed now
(cl_vehiclePilot "<deg/s> <1: has a boost, 2: a fighter>", "0": none); the vehicle turns toward the view at that rate
(SpeederNPC.cpp, AnimalNPC.cpp, WalkerNPC.cpp), so:
- mouse: as before, the view
- keys: +left / +right turn the view at the vehicle's turn rate (cl_vehicleKeyTurn 1; 0: as before), a turn starting
  at 35 % and coming up to all of it over cl_vehicleKeyEaseIn msec, so a tap corrects a little; forward / back /
  strafe always at full (the walk key does not halve the throttle; an animal or a walker still walks with it, as
  before); fighters: the keys only (a controller there is the fighter pad above)
- controller (cl_vehiclePad 1): the right stick turns the view at a rate - full deflection = the vehicle's turn rate x
  cl_vehiclePadYawScale, pitch at cl_fighterPadPitchRate, the fighter pad's round dead zone (cl_fighterPadDeadzone)
  and a curve of its own (cl_vehiclePadExpo) for fine steering; the left stick up / down = throttle / brake in
  proportion, left / right = strafe and lean in proportion (dead zone, then straight; a diagonal gives both in full);
  the left trigger (+speed) = the boost (the vehicle's own boost button, +altattack, with its own rules). Meanwhile the
  sticks press no keys. cl_fighterPadSim "lx ly rx ry" (cheat protected) stands in for the sticks, for a scripted test
  without a controller.
Old handling (g_vehicleModernControls 0, cl_vehiclePilot "0"): nothing here changes anything.
=================
*/
/*
=================
CL_VehicleModernMove

(2026-12-12) g_vehicleModernControls: the pilot of a modern swoop / speeder, animal or walker steers the same way with
every input. The cgame tells the vehicle's top turn rate at its speed now (cl_vehiclePilot "<deg/s> <1: has a boost,
2: a fighter>", "0": none); the vehicle turns toward the view at that rate (SpeederNPC.c, AnimalNPC.c, WalkerNPC.c), so:
- mouse: as before, the view
- keys: +left / +right turn the view at the vehicle's turn rate (cl_vehicleKeyTurn 1; 0: cl_yawspeed, as on foot), a
  turn starting at 35 % and coming up to all of it over cl_vehicleKeyEaseIn msec, so a tap corrects a little; forward /
  back / strafe always at full (the walk key does not halve the throttle; an animal or a walker still walks with it, as
  before); fighters: the keys only (a controller there is the fighter pad above)
- controller (cl_vehiclePad 1): the right stick turns the view at a rate - full deflection = the vehicle's turn rate x
  cl_vehiclePadYawScale, pitch at cl_fighterPadPitchRate, the fighter pad's round dead zone (cl_fighterPadDeadzone)
  and a curve of its own (cl_vehiclePadExpo) for fine steering; the left stick up / down = throttle / brake in
  proportion, left / right = strafe and lean in proportion (dead zone, then straight; a diagonal gives both in full);
  the left trigger (+speed) = the boost (the vehicle's own boost button, +altattack, with its own rules). Meanwhile the
  sticks press no keys. cl_fighterPadSim "lx ly rx ry" (cheat protected) stands in for the sticks, for a scripted test
  without a controller.
Old handling (g_vehicleModernControls 0, cl_vehiclePilot "0"): nothing here changes anything.
=================
*/
static cvar_t* cl_vehiclePilot;
static cvar_t* cl_vehicleKeyTurn;
static cvar_t* cl_vehicleKeyEaseIn;
static cvar_t* cl_vehiclePad;
static cvar_t* cl_vehiclePadYawScale;
static cvar_t* cl_vehiclePadExpo;
static constexpr int VEHICLE_PAD_BOOST = 1;
static constexpr int VEHICLE_PAD_FIGHTER = 2;
#ifdef SP_GAME
static constexpr float VEHICLE_KEY_EASE_START = 0.35f; // the part of its rate a key turn starts at
static constexpr int VEHICLE_KEY_TURN_GAP = 120; // msec without turning after which the next turn is a new one
#endif

// the turn rate (deg/s) of the modern vehicle the player pilots, 0: none; *flags: VEHICLE_PAD_*
static float CL_VehicleModernRate(int* flags)
{
	float rate = 0.0f;
	int f = 0;

	if (flags)
	{
		*flags = 0;
	}
#ifdef SP_GAME
	if (!cl_vehiclePilot || cls.state != CA_ACTIVE || !cl.frame.valid || !cl.frame.ps.m_iVehicleNum
		|| sscanf(cl_vehiclePilot->string, "%f %d", &rate, &f) < 1 || rate <= 0.0f)
	{
#else
	if (!cl_vehiclePilot || cls.state != CA_ACTIVE || !cl.snap.valid || !cl.snap.ps.m_iVehicleNum
		|| cl.snap.ps.generic1 // in a vehicle, not as a passenger
		|| sscanf(cl_vehiclePilot->string, "%f %d", &rate, &f) < 1 || rate <= 0.0f)
	{
#endif
		return 0.0f;
	}
	if (flags)
	{
		*flags = f;
	}
	return rate;
}

// the turn keys in a modern vehicle: qtrue when they turned the view here (CL_AdjustAngles skips its own yaw then)
#ifdef SP_GAME
static qboolean CL_VehicleKeyYaw()
{
#else
static qboolean CL_VehicleKeyYaw(void)
{
#endif
	static int turnStart = 0;
	static int turnTime = 0;
	const float rate = CL_VehicleModernRate(NULL);

	if (rate <= 0.0f || !cl_vehicleKeyTurn->integer || in_strafe.active)
	{
		return qfalse;
	}
	if (cls.realtime < turnTime)
	{
		turnTime = turnStart = 0;
	}
	if (in_left.active || in_right.active)
	{
#ifdef SP_GAME
		if (cls.realtime - turnTime > VEHICLE_KEY_TURN_GAP)
		{
#else
		if (cls.realtime - turnTime > STICK_TURN_GAP)
		{
#endif
			turnStart = cls.realtime;
		}
		turnTime = cls.realtime;
	}
	float frac = 1.0f;
	if (cl_vehicleKeyEaseIn->value > 0.0f)
	{
		float eased = static_cast<float>(cls.realtime - turnStart) / cl_vehicleKeyEaseIn->value;
		if (eased > 1.0f)
		{
			eased = 1.0f;
		}
#ifdef SP_GAME
		frac = VEHICLE_KEY_EASE_START + (1.0f - VEHICLE_KEY_EASE_START) * eased;
#else
		frac = STICK_EASE_START + (1.0f - STICK_EASE_START) * eased;
#endif
	}
	const float step = frac * rate * 0.001f * cls.frametime;
	cl.viewangles[YAW] -= step * CL_KeyState(&in_right);
	cl.viewangles[YAW] += step * CL_KeyState(&in_left);
	return qtrue;
}

#ifdef SP_GAME
static qboolean CL_VehiclePadActive()
{
#else
static qboolean CL_VehiclePadActive(void)
{
#endif
	int flags = 0;

	return static_cast<qboolean>(cl_vehiclePad && cl_vehiclePad->integer && CL_VehicleModernRate(&flags) > 0.0f
		&& !(flags & VEHICLE_PAD_FIGHTER) && !(Key_GetCatcher() & (KEYCATCH_UI | KEYCATCH_CONSOLE)));
}

// the left stick: the round dead zone, then straight (no curve), stretched from the round gate to a square one, so the
// stick pushed all the way to a diagonal gives the full throttle and the full strafe (not 71 % of each): -1 .. 1 per axis
static void CL_VehiclePadStickSquare(const float x, const float y, float* outX, float* outY)
{
	const float dead = Com_Clamp(0.0f, 0.9f, cl_fighterPadDeadzone->value);
	const float mag = sqrtf(x * x + y * y);

	if (mag <= dead)
	{
		*outX = *outY = 0.0f;
		return;
	}
	const float m = ((mag > 1.0f ? 1.0f : mag) - dead) / (1.0f - dead);
	const float ux = x / mag;
	const float uy = y / mag;
	const float edge = fabsf(ux) > fabsf(uy) ? fabsf(ux) : fabsf(uy); // 1 along an axis, 0.71 on a diagonal
	*outX = ux / edge * m;
	*outY = uy / edge * m;
}

// the right stick (steering): the round dead zone and its own response curve (cl_vehiclePadExpo): -1 .. 1 per axis
static void CL_VehiclePadStickCurve(const float x, const float y, float* outX, float* outY)
{
	const float dead = Com_Clamp(0.0f, 0.9f, cl_fighterPadDeadzone->value);
	const float mag = sqrtf(x * x + y * y);

	if (mag <= dead)
	{
		*outX = *outY = 0.0f;
		return;
	}
	float m = ((mag > 1.0f ? 1.0f : mag) - dead) / (1.0f - dead);
	m = powf(m, Com_Clamp(1.0f, 4.0f, cl_vehiclePadExpo->value));
	*outX = x / mag * m;
	*outY = y / mag * m;
}

static void CL_VehicleModernMove(usercmd_t* cmd)
{
	int flags = 0;
	const float rate = CL_VehicleModernRate(&flags);

	if (rate <= 0.0f)
	{
		return;
	}

	//keys: the throttle and the strafe at full (walking gave half)
	if (!(in_speed.active ^ cl_run->integer))
	{
		cmd->forwardmove = ClampChar(cmd->forwardmove * 2);
		cmd->rightmove = ClampChar(cmd->rightmove * 2);
	}

	if (!CL_VehiclePadActive())
	{
		return;
	}
	float stick[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	if (cl_fighterPadSim->string[0])
	{
		//test: fixed stick deflections
		if (sscanf(cl_fighterPadSim->string, "%f %f %f %f", &stick[0], &stick[1], &stick[2], &stick[3]) < 1)
		{
			return;
		}
	}
	else
	{
		for (int i = 0; i < 4; i++)
		{
			stick[i] = IN_GamepadStick(i);
		}
	}

	//right stick: turn rate (curve for fine steering), full = the vehicle's own
	float sx = 0.0f, sy = 0.0f;
	const float dt = 0.001f * cls.frametime;
	CL_VehiclePadStickCurve(stick[2], stick[3], &sx, &sy);
	cl.viewangles[YAW] -= sx * rate * Com_Clamp(0.1f, 2.0f, cl_vehiclePadYawScale->value) * dt;
	cl.viewangles[PITCH] += (cl_fighterPadInvert->integer ? -sy : sy) * cl_fighterPadPitchRate->value * dt;

	//left stick: throttle / brake and strafe, in proportion
	CL_VehiclePadStickSquare(stick[0], stick[1], &sx, &sy);
	if (sy != 0.0f)
	{
		cmd->forwardmove = ClampChar(static_cast<int>(-sy * 127.0f));
	}
	if (sx != 0.0f)
	{
		cmd->rightmove = ClampChar(static_cast<int>(sx * 127.0f));
	}

	//the left trigger (+speed): the vehicle's boost (with a controller only: on the keyboard +speed stays the walk key),
	//not the walk button (an animal held at a walk once the boost ran out)
	if (in_speed.active && flags & VEHICLE_PAD_BOOST && in_joystick && in_joystick->integer)
	{
		cmd->buttons |= BUTTON_ALT_ATTACK;
		cmd->buttons &= ~BUTTON_WALKING;
	}
}

/*
=================
CL_MouseMove
=================
*/
static void CL_MouseMove(usercmd_t* cmd)
{
	float mx = 0.0f, my = 0.0f;
	const float speed = static_cast<float>(frame_msec);
#ifdef SP_GAME
	const float pitch = m_pitch->value;
#endif

	// allow mouse smoothing
	if (m_filter->integer)
	{
		mx = (static_cast<double>(cl.mouseDx[0]) + cl.mouseDx[1]) * 0.5;
		my = (static_cast<double>(cl.mouseDy[0]) + cl.mouseDy[1]) * 0.5;
	}
	else
	{
		mx = cl.mouseDx[cl.mouseIndex];
		my = cl.mouseDy[cl.mouseIndex];
	}

	cl.mouseIndex ^= 1;
	cl.mouseDx[cl.mouseIndex] = 0;
	cl.mouseDy[cl.mouseIndex] = 0;

#ifndef SP_GAME
	if (mx == 0.0f && my == 0.0f)
		return;

	if (cl_mouseAccel->value != 0.0f)
	{
		if (cl_mouseAccelStyle->integer == 0)
		{
			float accelSensitivity = 0.0f;
#endif

	const float rate = SQRTFAST(mx * mx + my * my) / speed;

#ifdef SP_GAME
	float accelSensitivity = cl_sensitivity->value + rate * cl_mouseAccel->value;

	// scale by FOV
	accelSensitivity *= cl.cgameSensitivity;

	if (rate && cl_showMouseRate->integer)
	{
		Com_Printf("%f : %f\n", rate, accelSensitivity);
#else
			if (cl_mYawOverride || cl_mPitchOverride)
			{
				//FIXME: different people have different speed mouses,
				if (cl_mSensitivityOverride)
				{
					//this will fuck things up for them, need to clamp
					//max input?
					accelSensitivity = cl_mSensitivityOverride;
				}
				else
				{
					accelSensitivity = cl_sensitivity->value + rate * cl_mouseAccel->value;
				}
			}
			else
			{
				accelSensitivity = cl_sensitivity->value + rate * cl_mouseAccel->value;
#endif
	}

	mx *= accelSensitivity;
	my *= accelSensitivity;

#ifdef SP_GAME
	if (!mx && !my)
	{
		return;
	}

	// add mouse X/Y movement to cmd
	if (in_strafe.active)
	{
		cmd->rightmove = ClampChar(cmd->rightmove + m_side->value * mx);
	}
	else
	{
		if (cl_mYawOverride)
		{
			cl.viewangles[YAW] -= cl_mYawOverride * mx;
		}
		else
		{
			cl.viewangles[YAW] -= m_yaw->value * mx;
		}
	}

	if ((in_mlooking || cl_freelook->integer) && !in_strafe.active)
	{
		// VVFIXME - This is supposed to be a CVAR
		constexpr float cl_pitchSensitivity = 1.0f;
		if (cl_mPitchOverride)
		{
			if (pitch > 0)
			{
				cl.viewangles[PITCH] += cl_mPitchOverride * my * cl_pitchSensitivity;
			}
			else
			{
				cl.viewangles[PITCH] -= cl_mPitchOverride * my * cl_pitchSensitivity;
			}
		}
		else
		{
			cl.viewangles[PITCH] += pitch * my * cl_pitchSensitivity;
		}
	}
	else
	{
		cmd->forwardmove = ClampChar(cmd->forwardmove - m_forward->value * my);
	}
}

/*
==============
CL_CmdButtons
==============
*/
static void CL_CmdButtons(usercmd_t* cmd)
{
	//
	// figure button bits
	// send a button bit even if the key was pressed and released in
	// less than a frame
	//
	for (int i = 0; i < 32; i++)
	{
#else
			if (cl_showMouseRate->integer)
				Com_Printf("rate: %f, accelSensitivity: %f\n", rate, accelSensitivity);
		}
		else
		{
			float rate[2]{};
			float power[2]{};

			// sensitivity remains pretty much unchanged at low speeds
			// cl_mouseAccel is a power value to how the acceleration is shaped
			// cl_mouseAccelOffset is the rate for which the acceleration will have doubled the non accelerated amplification
			// NOTE: decouple the config cvars for independent acceleration setup along X and Y?

			rate[0] = fabs(mx) / speed;
			rate[1] = fabs(my) / speed;
			power[0] = powf(rate[0] / cl_mouseAccelOffset->value, cl_mouseAccel->value);
			power[1] = powf(rate[1] / cl_mouseAccelOffset->value, cl_mouseAccel->value);

			if (cl_mYawOverride || cl_mPitchOverride)
			{
				//FIXME: different people have different speed mouses,
				if (cl_mSensitivityOverride)
				{
					//this will fuck things up for them, need to clamp
					//max input?
					mx = cl_mSensitivityOverride * (mx + (mx < 0 ? -power[0] : power[0]) * cl_mouseAccelOffset->
						value);
					my = cl_mSensitivityOverride * (my + (my < 0 ? -power[1] : power[1]) * cl_mouseAccelOffset->
						value);
				}
				else
				{
					mx = cl_sensitivity->value * (mx + (mx < 0 ? -power[0] : power[0]) * cl_mouseAccelOffset->value);
					my = cl_sensitivity->value * (my + (my < 0 ? -power[1] : power[1]) * cl_mouseAccelOffset->value);
				}
			}
			else
			{
				mx = cl_sensitivity->value * (mx + (mx < 0 ? -power[0] : power[0]) * cl_mouseAccelOffset->value);
				my = cl_sensitivity->value * (my + (my < 0 ? -power[1] : power[1]) * cl_mouseAccelOffset->value);
			}

			if (cl_showMouseRate->integer)
				Com_Printf("ratex: %f, ratey: %f, powx: %f, powy: %f\n", rate[0], rate[1], power[0], power[1]);
		}
	}
	else
	{
		if (cl_mYawOverride || cl_mPitchOverride)
		{
			//FIXME: different people have different speed mouses,
			if (cl_mSensitivityOverride)
			{
				//this will fuck things up for them, need to clamp
				//max input?
				mx *= cl_mSensitivityOverride;
				my *= cl_mSensitivityOverride;
			}
			else
			{
				mx *= cl_sensitivity->value;
				my *= cl_sensitivity->value;
			}
		}
		else
		{
			mx *= cl_sensitivity->value;
			my *= cl_sensitivity->value;
		}
	}

	// ingame FOV
	mx *= cl.cgameSensitivity;
	my *= cl.cgameSensitivity;

	// add mouse X/Y movement to cmd
	if (in_strafe.active)
		cmd->rightmove = ClampChar(cmd->rightmove + m_side->value * mx);
	else
	{
		if (cl_mYawOverride)
			cl.viewangles[YAW] -= cl_mYawOverride * mx;
		else
			cl.viewangles[YAW] -= m_yaw->value * mx;
	}

	if ((in_mlooking || cl_freelook->integer) && !in_strafe.active)
	{
		// VVFIXME - This is supposed to be a CVAR
		constexpr float cl_pitchSensitivity = 1.0f;
		const float pitch = cl_bUseFighterPitch ? m_pitchVeh->value : m_pitch->value;
		if (cl_mPitchOverride)
		{
			if (pitch > 0)
				cl.viewangles[PITCH] += cl_mPitchOverride * my * cl_pitchSensitivity;
			else
				cl.viewangles[PITCH] -= cl_mPitchOverride * my * cl_pitchSensitivity;
		}
		else
			cl.viewangles[PITCH] += pitch * my * cl_pitchSensitivity;
	}
	else
		cmd->forwardmove = ClampChar(cmd->forwardmove - m_forward->value * my);
}

static qboolean CL_NoUseableForce(void)
{
	if (!cls.cgameStarted)
	{
		//ahh, no cgame loaded
		return qfalse;
	}

	return CGVM_NoUseableForce();
}

/*
==============
CL_CmdButtons
==============
*/
static void CL_CmdButtons(usercmd_t* cmd)
{
	//
	// figure button bits
	// send a button bit even if the key was pressed and released in
	// less than a frame
	//
	for (int i = 0; i < MAX_KBUTTONS; i++)
	{
#endif
		if (in_buttons[i].active || in_buttons[i].wasPressed)
		{
			cmd->buttons |= 1 << i;
		}
		in_buttons[i].wasPressed = qfalse;
	}

#ifdef SP_GAME
	if (Key_GetCatcher())
	{
		//cmd->buttons |= BUTTON_TALK;
	}

	// allow the game to know if any key at all is
	// currently pressed, even if it isn't bound to anything
	/*
	if ( kg.anykeydown && Key_GetCatcher( ) == 0 ) {
		cmd->buttons |= BUTTON_ANY;
	}
	*/
}

/*
==============
CL_FinishMove
==============
*/
static void CL_FinishMove(usercmd_t* cmd)
{
	// copy the state that the cgame is currently sending
	cmd->weapon = cl.cgameUserCmdValue;
#else
	if (cmd->buttons & BUTTON_FORCEPOWER)
	{
		//check for transferring a use force to a use inventory...
		if (cmd->buttons & BUTTON_USE || CL_NoUseableForce())
		{
			//it's pushed, remap it!
			cmd->buttons &= ~BUTTON_FORCEPOWER;
			cmd->buttons |= BUTTON_USE_HOLDABLE;
		}
	}

	if (Key_GetCatcher())
	{
		cmd->buttons |= BUTTON_TALK;
	}

	// allow the game to know if any key at all is
	// currently pressed, even if it isn't bound to anything
	if (kg.anykeydown && Key_GetCatcher() == 0)
	{
		cmd->buttons |= BUTTON_ANY;
	}
}

/*
==============
CL_FinishMove
==============
*/
vec3_t cl_sendAngles = { 0 };
vec3_t cl_lastViewAngles = { 0 };

static void CL_FinishMove(usercmd_t* cmd)
{
	int i = 0;

	// copy the state that the cgame is currently sending
	cmd->weapon = cl.cgameUserCmdValue;
	cmd->forcesel = cl.cgameForceSelection;
	cmd->invensel = cl.cgameInvenSelection;
#endif

	if (cl.gcmdSendValue)
	{
		cmd->generic_cmd = cl.gcmdValue;
#ifdef SP_GAME
		cl.gcmdSendValue = qfalse;
#else
		//cl.gcmdSendValue = qfalse;
		cl.gcmdSentValue = qtrue;
#endif
	}
	else
	{
		cmd->generic_cmd = 0;
	}

	// send the current server time so the amount of movement
	// can be determined without allowing cheating
	cmd->serverTime = cl.serverTime;

#ifdef SP_GAME
	for (int i = 0; i < 3; i++)
	{
#else
	if (cl.cgameViewAngleForceTime > cl.serverTime)
	{
		// keep this frame's own mouse / stick yaw on top of the forced yaw: the saber block target lock (cgame
		// g_saberTargetLock) turns the view every frame without eating the player's turning (2026-11-15)
		const float yaw_input = AngleSubtract(cl.viewangles[YAW], cl_lastViewAngles[YAW]);

		cl.cgameViewAngleForce[YAW] -= SHORT2ANGLE(cl.snap.ps.delta_angles[YAW]);

		cl.viewangles[YAW] = cl.cgameViewAngleForce[YAW] + yaw_input;
		cl.cgameViewAngleForceTime = 0;
	}

	if (cl_crazyShipControls)
	{
		const float yawDelta = AngleSubtract(cl.viewangles[YAW], cl_lastViewAngles[YAW]);
		//yawDelta *= (4.0f*p_veh->m_fTimeModifier);
		cl_sendAngles[ROLL] -= yawDelta;

		float nRoll = fabs(cl_sendAngles[ROLL]);

		const float pitchDelta = AngleSubtract(cl.viewangles[PITCH], cl_lastViewAngles[PITCH]);
		//pitchDelta *= (2.0f*p_veh->m_fTimeModifier);
		float pitchSubtract = pitchDelta * (nRoll / 90.0f);
		cl_sendAngles[PITCH] += pitchDelta - pitchSubtract;

		//yaw-roll calc should be different
		if (nRoll > 90.0f)
		{
			nRoll -= 180.0f;
		}
		if (nRoll < 0.0f)
		{
			nRoll = -nRoll;
		}
		pitchSubtract = pitchDelta * (nRoll / 90.0f);
		if (cl_sendAngles[ROLL] > 0.0f)
		{
			cl_sendAngles[YAW] += pitchSubtract;
		}
		else
		{
			cl_sendAngles[YAW] -= pitchSubtract;
		}

		cl_sendAngles[PITCH] = AngleNormalize180(cl_sendAngles[PITCH]);
		cl_sendAngles[YAW] = AngleNormalize360(cl_sendAngles[YAW]);
		cl_sendAngles[ROLL] = AngleNormalize180(cl_sendAngles[ROLL]);

		for (i = 0; i < 3; i++)
		{
			cmd->angles[i] = ANGLE2SHORT(cl_sendAngles[i]);
		}
	}
	else
	{
		for (i = 0; i < 3; i++)
		{
#endif
		cmd->angles[i] = ANGLE2SHORT(cl.viewangles[i]);
	}
#ifdef SP_GAME
}

/*
=================
CL_CreateCmd
=================
*/
vec3_t cl_overriddenAngles = { 0, 0, 0 };
qboolean cl_overrideAngles = qfalse;

static usercmd_t CL_CreateCmd()
{
#else
		//in case we switch to the cl_crazyShipControls
		VectorCopy(cl.viewangles, cl_sendAngles);
	}
	//always needed in for the cl_crazyShipControls
	VectorCopy(cl.viewangles, cl_lastViewAngles);
}

/*
=================
CL_CreateCmd
=================
*/
static usercmd_t CL_CreateCmd(void)
{
#endif
	usercmd_t cmd;
	vec3_t oldAngles;

	VectorCopy(cl.viewangles, oldAngles);

	// keyboard angle adjustment
	CL_AdjustAngles();

#ifdef SP_GAME
	memset(&cmd, 0, sizeof cmd);
#else
	Com_Memset(&cmd, 0, sizeof cmd);
#endif

	CL_CmdButtons(&cmd);

	// get basic movement from keyboard
	CL_KeyMove(&cmd);

	// get basic movement from mouse
	CL_MouseMove(&cmd);

	// get basic movement from joystick
	CL_JoystickMove(&cmd);

	// (2026-10-13) a controller flying a fighter
	CL_FighterPadMove(&cmd);

	// (2026-12-12) keys and a controller piloting a modern vehicle
	CL_VehicleModernMove(&cmd);

	// check to make sure the angles haven't wrapped
	if (cl.viewangles[PITCH] - oldAngles[PITCH] > 90)
	{
		cl.viewangles[PITCH] = oldAngles[PITCH] + 90;
	}
	else if (oldAngles[PITCH] - cl.viewangles[PITCH] > 90)
	{
		cl.viewangles[PITCH] = oldAngles[PITCH] - 90;
	}

#ifdef SP_GAME
	if (cl_overrideAngles)
	{
		VectorCopy(cl_overriddenAngles, cl.viewangles);
		cl_overrideAngles = qfalse;
	}
#endif
	// store out the final values
	CL_FinishMove(&cmd);

	// draw debug graphs of turning for mouse testing
	if (cl_debugMove->integer)
	{
		if (cl_debugMove->integer == 1)
		{
#ifdef SP_GAME
			SCR_DebugGraph(fabs(cl.viewangles[YAW] - oldAngles[YAW]), 0);
		}
		if (cl_debugMove->integer == 2)
		{
			SCR_DebugGraph(fabs(cl.viewangles[PITCH] - oldAngles[PITCH]), 0);
		}
	}

	return cmd;
}

/*
=================
CL_CreateNewCommands

Create a new usercmd_t structure for this frame
=================
*/
static void CL_CreateNewCommands()
{
#else
			SCR_DebugGraph(abs(cl.viewangles[YAW] - oldAngles[YAW]), 0);
		}
		if (cl_debugMove->integer == 2)
		{
			SCR_DebugGraph(abs(cl.viewangles[PITCH] - oldAngles[PITCH]), 0);
		}
	}

	return cmd;
}

/*
=================
CL_CreateNewCommands

Create a new usercmd_t structure for this frame
=================
*/
static void CL_CreateNewCommands(void)
{
	// no need to create usercmds until we have a gamestate
	if (cls.state < CA_PRIMED)
		return;
#endif
	// no need to create usercmds until we have a gamestate
	//	if ( cls.state < CA_PRIMED )
	//		return;

	frame_msec = com_frameTime - old_com_frameTime;

	// if running over 1000fps, act as if each frame is 1ms
	// prevents divisions by zero
	if (frame_msec < 1)
		frame_msec = 1;

	// if running less than 5fps, truncate the extra time to prevent
	// unexpected moves after a hitch
	if (frame_msec > 200)
		frame_msec = 200;

	old_com_frameTime = com_frameTime;

	// generate a command for this frame
	cl.cmdNumber++;
	const int cmdNum = cl.cmdNumber & CMD_MASK;
	cl.cmds[cmdNum] = CL_CreateCmd();
}

/*
=================
CL_ReadyToSendPacket

Returns qfalse if we are over the maxpackets limit
and should choke back the bandwidth a bit by not sending
a packet this frame.  All the commands will still get
delivered in the next packet, but saving a header and
getting more delta compression will reduce total bandwidth.
=================
*/
#ifdef SP_GAME
static qboolean CL_ReadyToSendPacket()
{
	// don't send anything if playing back a demo
	//	if ( cls.state == CA_CINEMATIC )
	if (cls.state == CA_CINEMATIC || CL_IsRunningInGameCinematic())
	{
		return qfalse;
	}

	// if we don't have a valid gamestate yet, only send
	// one packet a second
	if (cls.state != CA_ACTIVE && cls.state != CA_PRIMED
		&& cls.realtime - clc.lastPacketSentTime < 1000)
	{
		return qfalse;
	}

	// send every frame for loopbacks
	return qtrue;
}

/*
===================
CL_WritePacket

Create and send the command packet to the server
Including both the reliable commands and the usercmds

During normal gameplay, a client packet will contain something like:

4	sequence number
2	qport
4	serverid
4	acknowledged sequence number
4	clc.serverCommandSequence
<optional reliable commands>
1	clc_move or clc_moveNoDelta
1	command count
<count * usercmds>

===================
*/
void CL_WritePacket()
{
	msg_t buf;
	static byte data[MAX_MSGLEN];
	int i = 0;
	usercmd_t nullcmd;

	// don't send anything if playing back a demo
	//	if ( cls.state == CA_CINEMATIC )
	if (cls.state == CA_CINEMATIC || CL_IsRunningInGameCinematic())
	{
		return;
	}

	MSG_Init(&buf, data, sizeof data);
#else
static qboolean CL_ReadyToSendPacket(void)
{
	// don't send anything if playing back a demo
	if (clc.demoplaying || cls.state == CA_CINEMATIC)
	{
		return qfalse;
	}

	// If we are downloading, we send no less than 50ms between packets
	if (*clc.downloadTempName &&
		cls.realtime - clc.lastPacketSentTime < 50)
	{
		return qfalse;
	}

	// if we don't have a valid gamestate yet, only send
	// one packet a second
	if (cls.state != CA_ACTIVE &&
		cls.state != CA_PRIMED &&
		!*clc.downloadTempName &&
		cls.realtime - clc.lastPacketSentTime < 1000)
	{
		return qfalse;
	}

	// send every frame for loopbacks
	if (clc.netchan.remoteAddress.type == NA_LOOPBACK)
	{
		return qtrue;
	}

	// send every frame for LAN
	if (cl_lanForcePackets->integer && Sys_IsLANAddress(clc.netchan.remoteAddress))
	{
		return qtrue;
	}

	// check for exceeding cl_maxpackets
	if (cl_maxpackets->integer < 20)
	{
		Cvar_Set("cl_maxpackets", "20");
	}
	else if (cl_maxpackets->integer > 1000)
	{
		Cvar_Set("cl_maxpackets", "1000");
	}
	const int oldPacketNum = clc.netchan.outgoingSequence - 1 & PACKET_MASK;
	const int delta = cls.realtime - cl.outPackets[oldPacketNum].p_realtime;
	if (delta < 1000 / cl_maxpackets->integer)
	{
		// the accumulated commands will go out in the next packet
		return qfalse;
	}

	return qtrue;
}

/*
===================
CL_WritePacket

Create and send the command packet to the server
Including both the reliable commands and the usercmds

During normal gameplay, a client packet will contain something like:

4	sequence number
2	qport
4	serverid
4	acknowledged sequence number
4	clc.serverCommandSequence
<optional reliable commands>
1	clc_move or clc_moveNoDelta
1	command count
<count * usercmds>

===================
*/
void CL_WritePacket(void)
{
	msg_t buf;
	// heap, not stack (C6262); one buffer per call, as this may be re-entered (CL_Disconnect sends
	// through here, also while shutting down from an error). Not zeroed, as on the stack.
	const std::unique_ptr<byte[]> data(new byte[MAX_MSGLEN]);
	int i = 0;
	usercmd_t nullcmd;

	// don't send anything if playing back a demo
	if (clc.demoplaying || cls.state == CA_CINEMATIC)
	{
		return;
	}

	Com_Memset(&nullcmd, 0, sizeof nullcmd);
	usercmd_t* oldcmd = &nullcmd;

	MSG_Init(&buf, data.get(), MAX_MSGLEN);

	MSG_Bitstream(&buf);
	// write the current serverId so the server
	// can tell if this is from the current gameState
	MSG_WriteLong(&buf, cl.serverId);

	// write the last message we received, which can
	// be used for delta compression, and is also used
	// to tell if we dropped a gamestate
	MSG_WriteLong(&buf, clc.serverMessageSequence);

	// write the last reliable message we received
	MSG_WriteLong(&buf, clc.serverCommandSequence);
#endif

	// write any unacknowledged clientCommands
	for (i = clc.reliableAcknowledge + 1; i <= clc.reliableSequence; i++)
	{
		MSG_WriteByte(&buf, clc_clientCommand);
		MSG_WriteLong(&buf, i);
		MSG_WriteString(&buf, clc.reliableCommands[i & MAX_RELIABLE_COMMANDS - 1]);
	}

#ifndef SP_GAME
	// (DH 2026-12-07) voice chat: the recorded frames since the last packet (only to a server that takes them)
	CL_VoipWritePacket(&buf);
#endif

	// we want to send all the usercmds that were generated in the last
	// few packet, so even if a couple packets are dropped in a row,
	// all the cmds will make it to the server
	if (cl_packetdup->integer < 0)
	{
		Cvar_Set("cl_packetdup", "0");
	}
	else if (cl_packetdup->integer > 5)
	{
		Cvar_Set("cl_packetdup", "5");
	}
	const int oldPacketNum = clc.netchan.outgoingSequence - 1 - cl_packetdup->integer & PACKET_MASK;
#ifdef SP_GAME
	int count = cl.cmdNumber - cl.packetCmdNumber[oldPacketNum];
#else
	int count = cl.cmdNumber - cl.outPackets[oldPacketNum].p_CmdNumber;
#endif
	if (count > MAX_PACKET_USERCMDS)
	{
		count = MAX_PACKET_USERCMDS;
		Com_Printf("MAX_PACKET_USERCMDS\n");
	}
	if (count >= 1)
	{
#ifdef SP_GAME
		// begin a client move command
		MSG_WriteByte(&buf, clc_move);

		// write the last reliable message we received
		MSG_WriteLong(&buf, clc.serverCommandSequence);

		// write the current serverId so the server
		// can tell if this is from the current gameState
		MSG_WriteLong(&buf, cl.serverId);

		// write the current time
		MSG_WriteLong(&buf, cls.realtime);

		// let the server know what the last messagenum we
		// got was, so the next message can be delta compressed
		// FIXME: this could just be a bit flag, with the message implicit
		// from the unreliable ack of the netchan
		if (cl_nodelta->integer || !cl.frame.valid)
		{
			MSG_WriteLong(&buf, -1); // no compression
		}
		else
		{
			MSG_WriteLong(&buf, cl.frame.messageNum);
		}

		// write the cmdNumber so the server can determine which ones it
		// has already received
		MSG_WriteLong(&buf, cl.cmdNumber);

		// write the command count
		MSG_WriteByte(&buf, count);

		// write all the commands, including the predicted command
		memset(&nullcmd, 0, sizeof nullcmd);
		const usercmd_t* oldcmd = &nullcmd;
#else
		if (cl_showSend->integer)
		{
			Com_Printf("(%i)", count);
		}

		// begin a client move command
		if (cl_nodelta->integer || !cl.snap.valid
			|| clc.demowaiting
			|| clc.serverMessageSequence != cl.snap.messageNum)
		{
			MSG_WriteByte(&buf, clc_moveNoDelta);
		}
		else
		{
			MSG_WriteByte(&buf, clc_move);
		}

		// write the command count
		MSG_WriteByte(&buf, count);

		// use the checksum feed in the key
		int key = clc.checksumFeed;
		// also use the message acknowledge
		key ^= clc.serverMessageSequence;
		// also use the last acknowledged server command in the key
		key ^= Com_HashKey(clc.serverCommands[clc.serverCommandSequence & MAX_RELIABLE_COMMANDS - 1], 32);
#endif

		// write all the commands, including the predicted command
		for (i = 0; i < count; i++)
		{
			const int j = cl.cmdNumber - count + i + 1 & CMD_MASK;
#ifdef SP_GAME
			const usercmd_t* cmd = &cl.cmds[j];
			MSG_WriteDeltaUsercmd(&buf, oldcmd, cmd);
			oldcmd = cmd;
		}
#else
			usercmd_t* cmd = &cl.cmds[j];
			MSG_WriteDeltaUsercmdKey(&buf, key, oldcmd, cmd);
			oldcmd = cmd;
		}

		if (cl.gcmdSentValue)
		{
			//hmm, just clear here, I guess.. hoping it will resolve issues with gencmd values sometimes not going through.
			cl.gcmdSendValue = qfalse;
			cl.gcmdSentValue = qfalse;
			cl.gcmdValue = 0;
		}
#endif
	}

	//
	// deliver the message
	//
	const int packet_num = clc.netchan.outgoingSequence & PACKET_MASK;
#ifdef SP_GAME
	cl.packetTime[packet_num] = cls.realtime;
	cl.packetCmdNumber[packet_num] = cl.cmdNumber;
	clc.lastPacketSentTime = cls.realtime;
	Netchan_Transmit(&clc.netchan, buf.cursize, buf.data);
}

/*
=================
CL_SendCmd

Called every frame to builds and sends a command packet to the server.
=================
*/
void CL_SendCmd()
{
#else
	cl.outPackets[packet_num].p_realtime = cls.realtime;
	cl.outPackets[packet_num].p_serverTime = oldcmd->serverTime;
	cl.outPackets[packet_num].p_CmdNumber = cl.cmdNumber;
	clc.lastPacketSentTime = cls.realtime;

	if (cl_showSend->integer)
	{
		Com_Printf("%i ", buf.cursize);
	}

	CL_Netchan_Transmit(&clc.netchan, &buf);

	// clients never really should have messages large enough
	// to fragment, but in case they do, fire them all off
	// at once
	while (clc.netchan.unsentFragments)
	{
		CL_Netchan_TransmitNextFragment(&clc.netchan);
	}
}

/*
=================
CL_SendCmd

Called every frame to builds and sends a command packet to the server.
=================
*/
void CL_SendCmd(void)
{
#endif
	CL_FighterPadKeys(); // (2026-10-13)

	// don't send any message if not connected
	if (cls.state < CA_CONNECTED)
	{
		return;
	}

	// don't send commands if paused
	if (com_sv_running->integer && sv_paused->integer && cl_paused->integer)
	{
		return;
	}

	// we create commands even if a demo is playing,
	CL_CreateNewCommands();

	// don't send a packet if the last packet was sent too recently
	if (!CL_ReadyToSendPacket())
	{
#ifdef SP_GAME
		return;
	}

	CL_WritePacket();
}

/*
============
CL_InitInput
============
*/
void CL_InitInput()
{
	Cmd_AddCommand("centerview", IN_CenterView);

	Cmd_AddCommand("+moveup", IN_UpDown);
	Cmd_AddCommand("-moveup", IN_UpUp);
	Cmd_AddCommand("+movedown", IN_DownDown);
	Cmd_AddCommand("-movedown", IN_DownUp);
	Cmd_AddCommand("+left", IN_LeftDown);
	Cmd_AddCommand("-left", IN_LeftUp);
	Cmd_AddCommand("+right", IN_RightDown);
	Cmd_AddCommand("-right", IN_RightUp);
	Cmd_AddCommand("+forward", IN_ForwardDown);
	Cmd_AddCommand("-forward", IN_ForwardUp);
	Cmd_AddCommand("+back", IN_BackDown);
	Cmd_AddCommand("-back", IN_BackUp);
	Cmd_AddCommand("+lookup", IN_LookupDown);
	Cmd_AddCommand("-lookup", IN_LookupUp);
	Cmd_AddCommand("+lookdown", IN_LookdownDown);
	Cmd_AddCommand("-lookdown", IN_LookdownUp);
	Cmd_AddCommand("+strafe", IN_StrafeDown);
	Cmd_AddCommand("-strafe", IN_StrafeUp);
	Cmd_AddCommand("+moveleft", IN_MoveleftDown);
	Cmd_AddCommand("-moveleft", IN_MoveleftUp);
	Cmd_AddCommand("+moveright", IN_MoverightDown);
	Cmd_AddCommand("-moveright", IN_MoverightUp);
	Cmd_AddCommand("+speed", IN_SpeedDown);
	Cmd_AddCommand("-speed", IN_SpeedUp);
	Cmd_AddCommand("useGivenForce", IN_UseGivenForce);
	//buttons
	Cmd_AddCommand("+attack", IN_Button0Down); //attack
	Cmd_AddCommand("-attack", IN_Button0Up);
	Cmd_AddCommand("+force_lightning", IN_Button1Down); //force lightning
	Cmd_AddCommand("-force_lightning", IN_Button1Up);
	Cmd_AddCommand("+useforce", IN_Button2Down); //use current force power
	Cmd_AddCommand("-useforce", IN_Button2Up);
#ifdef JK2_MODE
	Cmd_AddCommand("+block", IN_Button3Down);//manual blocking
	Cmd_AddCommand("-block", IN_Button3Up);
#else
	Cmd_AddCommand("+force_drain", IN_Button3Down); //force drain
	Cmd_AddCommand("-force_drain", IN_Button3Up);
#endif
	Cmd_AddCommand("+walk", IN_Button4Down); //walking
	Cmd_AddCommand("-walk", IN_Button4Up);
	Cmd_AddCommand("+use", IN_Button5Down); //use object
	Cmd_AddCommand("-use", IN_Button5Up);
	Cmd_AddCommand("+force_grip", IN_Button6Down); //force jump
	Cmd_AddCommand("-force_grip", IN_Button6Up);
	Cmd_AddCommand("+altattack", IN_Button7Down); //altattack
	Cmd_AddCommand("-altattack", IN_Button7Up);
#ifndef JK2_MODE
	Cmd_AddCommand("+forcefocus", IN_Button8Down); //special saber attacks
	Cmd_AddCommand("-forcefocus", IN_Button8Up);
	Cmd_AddCommand("+block", IN_Button8Down); //manual blocking
	Cmd_AddCommand("-block", IN_Button8Up);
#endif
	// (Bug 71, DH 2026-12-01: these two were the wrong way round - BUTTON_REPULSE is button 9, BUTTON_FORCEGRASP is
	// button 10 in q_shared.h, so +force_grasp did a repulse and +force_repulse a grasp)
	Cmd_AddCommand("+force_grasp", IN_Button10Down);
	Cmd_AddCommand("-force_grasp", IN_Button10Up);

	Cmd_AddCommand("+force_repulse", IN_Button9Down);
	Cmd_AddCommand("-force_repulse", IN_Button9Up);

	Cmd_AddCommand("+force_strike", IN_Button11Down);
	Cmd_AddCommand("-force_strike", IN_Button11Up);

	// (Bug 71, DH 2026-12-01: these four were on buttons 12 - 15 = grapple, kick, block, dash - see IN_ForceOnceDown)
	Cmd_AddCommand("+force_fear", IN_ForceFearDown);
	Cmd_AddCommand("-force_fear", IN_ForceFearUp);

	Cmd_AddCommand("+force_deadlysight", IN_ForceDeadlySightDown);
	Cmd_AddCommand("-force_deadlysight", IN_ForceDeadlySightUp);

	Cmd_AddCommand("+force_blast", IN_ForceBlastDown);
	Cmd_AddCommand("-force_blast", IN_ForceBlastUp);

	Cmd_AddCommand("+force_projection", IN_ForceProjectionDown);
	Cmd_AddCommand("-force_projection", IN_ForceProjectionUp);

	Cmd_AddCommand("+button0", IN_Button0Down);
	Cmd_AddCommand("-button0", IN_Button0Up);
	Cmd_AddCommand("+button1", IN_Button1Down);
	Cmd_AddCommand("-button1", IN_Button1Up);
	Cmd_AddCommand("+button2", IN_Button2Down);
	Cmd_AddCommand("-button2", IN_Button2Up);
	Cmd_AddCommand("+button3", IN_Button3Down);
	Cmd_AddCommand("-button3", IN_Button3Up);
	Cmd_AddCommand("+button4", IN_Button4Down);
	Cmd_AddCommand("-button4", IN_Button4Up);
	Cmd_AddCommand("+button5", IN_Button5Down);
	Cmd_AddCommand("-button5", IN_Button5Up);
	Cmd_AddCommand("+button6", IN_Button6Down);
	Cmd_AddCommand("-button6", IN_Button6Up);
	Cmd_AddCommand("+button7", IN_Button7Down);
	Cmd_AddCommand("-button7", IN_Button7Up);
	Cmd_AddCommand("+button8", IN_Button8Down);
	Cmd_AddCommand("-button8", IN_Button8Up);
	Cmd_AddCommand("+button9", IN_Button9Down);
	Cmd_AddCommand("-button9", IN_Button9Up);
	Cmd_AddCommand("+button10", IN_Button10Down);
	Cmd_AddCommand("-button10", IN_Button10Up);
	Cmd_AddCommand("+button11", IN_Button11Down);
	Cmd_AddCommand("-button11", IN_Button11Up);
	Cmd_AddCommand("+button12", IN_Button12Down);
	Cmd_AddCommand("-button12", IN_Button12Up);
	Cmd_AddCommand("+button13", IN_Button13Down);
	Cmd_AddCommand("-button13", IN_Button13Up);
	Cmd_AddCommand("+button14", IN_Button14Down);
	Cmd_AddCommand("-button14", IN_Button14Up);
	Cmd_AddCommand("+button15", IN_Button15Down);
	Cmd_AddCommand("-button15", IN_Button15Up);
	Cmd_AddCommand("+button16", IN_Button16Down);
	Cmd_AddCommand("-button16", IN_Button16Up);
	Cmd_AddCommand("+button17", IN_Button17Down);
	Cmd_AddCommand("-button17", IN_Button17Up);
	Cmd_AddCommand("+button18", IN_Button18Down);
	Cmd_AddCommand("-button18", IN_Button18Up);
	Cmd_AddCommand("+button19", IN_Button19Down);
	Cmd_AddCommand("-button19", IN_Button19Up);
	Cmd_AddCommand("+button20", IN_Button20Down);
	Cmd_AddCommand("-button20", IN_Button20Up);

	// can add up to button31 this just brings the number of available binds up to par with MP

	//end buttons
	Cmd_AddCommand("+mlook", IN_MLookDown);
	Cmd_AddCommand("-mlook", IN_MLookUp);
#else
		if (cl_showSend->integer)
		{
			Com_Printf(". ");
		}
		return;
	}

	CL_WritePacket();
}

static constexpr cmdList_t inputCmds[] =
{
	{ "centerview", "Centers view on screen", IN_CenterView, nullptr },
	{ "+moveup", "Jump", IN_UpDown, nullptr },
	{ "-moveup", nullptr, IN_UpUp, nullptr },
	{ "+movedown", "Crouch", IN_DownDown, nullptr },
	{ "-movedown", nullptr, IN_DownUp, nullptr },
	{ "+left", "Rotate camera left", IN_LeftDown, nullptr },
	{ "-left", nullptr, IN_LeftUp, nullptr },
	{ "+right", "Rotate camera right", IN_RightDown, nullptr },
	{ "-right", nullptr, IN_RightUp, nullptr },
	{ "+forward", "Move forward", IN_ForwardDown, nullptr },
	{ "-forward", nullptr, IN_ForwardUp, nullptr },
	{ "+back", "Move backward", IN_BackDown, nullptr },
	{ "-back", nullptr, IN_BackUp, nullptr },
	{ "+lookup", "Tilt camera up", IN_LookupDown, nullptr },
	{ "-lookup", nullptr, IN_LookupUp, nullptr },
	{ "+lookdown", "Tilt camera down", IN_LookdownDown, nullptr },
	{ "-lookdown", nullptr, IN_LookdownUp, nullptr },
	{ "+strafe", "Hold to strafe", IN_StrafeDown, nullptr },
	{ "-strafe", nullptr, IN_StrafeUp, nullptr },
	{ "+moveleft", "Strafe left", IN_MoveleftDown, nullptr },
	{ "-moveleft", nullptr, IN_MoveleftUp, nullptr },
	{ "+moveright", "Strafe right", IN_MoverightDown, nullptr },
	{ "-moveright", nullptr, IN_MoverightUp, nullptr },
	{ "+speed", "Walk or run", IN_SpeedDown, nullptr },
	{ "-speed", nullptr, IN_SpeedUp, nullptr },
	{ "+attack", "Primary Attack", IN_Button0Down, nullptr },
	{ "-attack", nullptr, IN_Button0Up, nullptr },
	{ "+use", "Use item", IN_Button5Down, nullptr },
	{ "-use", nullptr, IN_Button5Up, nullptr },
	{ "+force_grip", "Hold to use grip force power", IN_Button6Down, nullptr },
	{ "-force_grip", nullptr, IN_Button6Up, nullptr },
	{ "+altattack", "Alternate Attack", IN_Button7Down, nullptr },
	{ "-altattack", nullptr, IN_Button7Up, nullptr },
	{ "+useforce", "Use selected force power", IN_Button9Down, nullptr },
	{ "-useforce", nullptr, IN_Button9Up, nullptr },
	{ "+force_lightning", "Hold to use lightning force power", IN_Button10Down, nullptr },
	{ "-force_lightning", nullptr, IN_Button10Up, nullptr },
	{ "+force_drain", "Hold to use drain force power", IN_Button11Down, nullptr },
	{ "-force_drain", nullptr, IN_Button11Up, nullptr },
	{ "+button0", "Button 0", IN_Button0Down, nullptr },
	{ "-button0", nullptr, IN_Button0Up, nullptr },
	{ "+button1", "Button 1", IN_Button1Down, nullptr },
	{ "-button1", nullptr, IN_Button1Up, nullptr },
	{ "+button2", "Button 2", IN_Button2Down, nullptr },
	{ "-button2", nullptr, IN_Button2Up, nullptr },
	{ "+button3", "Button 3", IN_Button3Down, nullptr },
	{ "-button3", nullptr, IN_Button3Up, nullptr },
	{ "+button4", "Button 4", IN_Button4Down, nullptr },
	{ "-button4", nullptr, IN_Button4Up, nullptr },
	{ "+button5", "Button 5", IN_Button5Down, nullptr },
	{ "-button5", nullptr, IN_Button5Up, nullptr },
	{ "+button6", "Button 6", IN_Button6Down, nullptr },
	{ "-button6", nullptr, IN_Button6Up, nullptr },
	{ "+button7", "Button 7", IN_Button7Down, nullptr },
	{ "-button7", nullptr, IN_Button7Up, nullptr },
	{ "+button8", "Button 8", IN_Button8Down, nullptr },
	{ "-button8", nullptr, IN_Button8Up, nullptr },
	{ "+button9", "Button 9", IN_Button9Down, nullptr },
	{ "-button9", nullptr, IN_Button9Up, nullptr },
	{ "+button10", "Button 10", IN_Button10Down, nullptr },
	{ "-button10", nullptr, IN_Button10Up, nullptr },
	{ "+button11", "Button 11", IN_Button11Down, nullptr },
	{ "-button11", nullptr, IN_Button11Up, nullptr },
	{ "+button12", "Button 12", IN_Button12Down, nullptr },
	{ "-button12", nullptr, IN_Button12Up, nullptr },
	{ "+button13", "Button 13", IN_Button13Down, nullptr },
	{ "-button13", nullptr, IN_Button13Up, nullptr },
	{ "+button14", "Button 14", IN_Button14Down, nullptr },
	{ "-button14", nullptr, IN_Button14Up, nullptr },
	{ "+button15", "Button 15", IN_Button15Down, nullptr },
	{ "-button15", nullptr, IN_Button15Up, nullptr },

	{ "+button16", "Button 16", IN_Button16Down, nullptr },
	{ "-button16", nullptr, IN_Button16Up, nullptr },
	{ "+button17", "Button 17", IN_Button17Down, nullptr },
	{ "-button17", nullptr, IN_Button17Up, nullptr },
	{ "+button18", "Button 18", IN_Button18Down, nullptr },
	{ "-button18", nullptr, IN_Button18Up, nullptr },
	{ "+button19", "Button 19", IN_Button19Down, nullptr },
	{ "-button19", nullptr, IN_Button19Up, nullptr },
	{ "+button20", "Button 20", IN_Button20Down, nullptr },
	{ "-button20", nullptr, IN_Button20Up, nullptr },

	{ "+mlook", "Hold to use mouse look", IN_MLookDown, nullptr },
	{ "-mlook", nullptr, IN_MLookUp, nullptr },

	{ "sv_saberswitch", "Holster/activate lightsaber", IN_GenCMD1, nullptr },                   //GENCMD_SABERSWITCH
	{ "engage_duel", "Engage private duel", IN_GenCMD2, nullptr },                              //GENCMD_ENGAGE_DUEL

	{ "force_heal", "Use heal force power", IN_GenCMD3, nullptr },                              //GENCMD_FORCE_HEAL
	{ "force_speed", "Activate speed force power", IN_GenCMD4, nullptr },                       //GENCMD_FORCE_SPEED
	{ "force_throw", "Use push force power", IN_GenCMD5, nullptr },                             //GENCMD_FORCE_THROW
	{ "force_pull", "Use pull force power", IN_GenCMD6, nullptr },                              //GENCMD_FORCE_PULL
	{ "force_distract", "Activate mind trick force power", IN_GenCMD7, nullptr },               //GENCMD_FORCE_DISTRACT
	{ "force_rage", "Activate rage force power",  IN_GenCMD8, nullptr },                        //GENCMD_FORCE_RAGE
	{ "force_protect", "Activate protect force power", IN_GenCMD9, nullptr },                   //GENCMD_FORCE_PROTECT
	{ "force_absorb", "Activate absorb force power", IN_GenCMD10, nullptr },                    //GENCMD_FORCE_ABSORB
	{ "force_healother", "Use team heal force power", IN_GenCMD11, nullptr },                   //GENCMD_FORCE_HEALOTHER
	{ "force_forcepowerother", "Use team energize force power", IN_GenCMD12, nullptr },         //GENCMD_FORCE_FORCEPOWEROTHER
	{ "force_seeing", "Activate seeing force power", IN_GenCMD13, nullptr },                    //GENCMD_FORCE_SEEING

	{ "use_seeker", "Use seeker drone item", IN_GenCMD14, nullptr },                            //GENCMD_USE_SEEKER
	{ "use_field", "Use forcefield item",  IN_GenCMD15, nullptr },                              //GENCMD_USE_SHIELD
	{ "use_bacta", "Use bacta item", IN_GenCMD16, nullptr },                                    //GENCMD_USE_MEDPAC
	{ "use_bactabig", "Use big bacta item", IN_GenCMD17, nullptr },                             //GENCMD_USE_MEDPAC_BIG
	{ "zoom", "Use binoculars item", IN_GenCMD18, nullptr },                                    //GENCMD_USE_ELECTROBINOCULARS
	{ "use_sentry", "Use sentry gun item", IN_GenCMD19, nullptr },                              //GENCMD_USE_SENTRY
	{ "use_jetpack", "Use jetpack item", IN_GenCMD20, nullptr },                                //GENCMD_USE_JETPACK

	{ "use_healthdisp", "Use health dispenser item", IN_GenCMD21, nullptr },                    //GENCMD_USE_HEALTHDISP
	{ "use_ammodisp", "Use ammo dispenser item", IN_GenCMD22, nullptr },                        //GENCMD_USE_AMMODISP
	{ "use_eweb", "Use e-web item", IN_GenCMD23, nullptr },                                     //GENCMD_USE_EWEB
	{ "use_cloak", "Use cloaking item",  IN_GenCMD24, nullptr },                                //GENCMD_USE_CLOAK

	{ "flamethrower", "Use flamethrower item", IN_GenCMD25, nullptr },                          //GENCMD_FLAMETHROWER
	{ "swoop", "Use swoop item", IN_GenCMD26, nullptr },                                        //GENCMD_USE_SWOOP
	{ "decca", "decca", IN_GenCMD27, nullptr },                                                 //GENCMD_USE_DECCA
	{ "Sphereshield", "Sphereshield", IN_GenCMD28, nullptr },                                  //GENCMD_USE_SPHERESHIELD

	{ "grapple", "grapple", IN_GenCMD29, nullptr },                                             //GENCMD_USE_GRAPPLE

	{ "saberAttackCycle", "Switch lightsaber attack styles", IN_GenCMD30, nullptr },           //GENCMD_SABERATTACKCYCLE

	{ "taunt", "Taunt",IN_GenCMD31, nullptr },                                                  //GENCMD_TAUNT
	{ "bow", "Bow",IN_GenCMD32, nullptr },                                                      //GENCMD_BOW
	{ "meditate", "Meditate", IN_GenCMD33, nullptr },                                          //GENCMD_MEDITATE
	{ "flourish", "Flourish", IN_GenCMD34, nullptr },                                          //GENCMD_FLOURISH
	{ "gloat", "Gloat", IN_GenCMD35, nullptr },                                                 //GENCMD_GLOAT
	{ "surrender", "Surrender", IN_GenCMD36, nullptr },                                         //GENCMD_SURRENDER
	{ "force_darkstasis", "Use dark stasis force power", IN_GenCMD37, nullptr },         //GENCMD_FORCE_DARK_STASIS
	{ "force_projection", "Use force projection power", IN_GenCMD38, nullptr },         //GENCMD_FORCE_PROJECTION

	{ "useGivenForce", "Use specified force power", IN_UseGivenForce, nullptr },
	{ "automap_button", "Show/hide automap", IN_AutoMapButton, nullptr },
	{ "automap_toggle", "Show/hide radar", IN_AutoMapToggle, nullptr },
	{ "voicechat", "Open voice chat menu", IN_VoiceChatButton, nullptr },
	{ nullptr, nullptr, nullptr, nullptr }
};

/*
============
CL_InitInput
============
*/
void CL_InitInput(void)
{
	Cmd_AddCommandList(inputCmds);
#endif

	cl_nodelta = Cvar_Get("cl_nodelta", "0", 0);
	cl_debugMove = Cvar_Get("cl_debugMove", "0", 0);

#ifndef SP_GAME
	// a controller in a vehicle (CL_VehicleStickLook): the same cvars and defaults as singleplayer
	cl_vehicleStickYaw = Cvar_Get("cg_vehicleStickYaw", "0.3", CVAR_ARCHIVE);
	cl_vehicleStickPitch = Cvar_Get("cg_vehicleStickPitch", "0.22", CVAR_ARCHIVE);
	cl_vehicleStickEaseIn = Cvar_Get("cg_vehicleStickEaseIn", "400", CVAR_ARCHIVE);
#endif

	// (2026-10-13) a controller flying a fighter (CL_FighterPadMove), as MP
	cl_fighterPad = Cvar_Get("cl_fighterPad", "1", CVAR_ARCHIVE);
	cl_fighterPadYawRate = Cvar_Get("cl_fighterPadYawRate", "110", CVAR_ARCHIVE); // deg/s at full deflection
	cl_fighterPadPitchRate = Cvar_Get("cl_fighterPadPitchRate", "95", CVAR_ARCHIVE); // deg/s at full deflection
	cl_fighterPadDeadzone = Cvar_Get("cl_fighterPadDeadzone", "0.12", CVAR_ARCHIVE);
	cl_fighterPadExpo = Cvar_Get("cl_fighterPadExpo", "1.8", CVAR_ARCHIVE); // 1 = linear, more = finer aim near the centre
	cl_fighterPadInvert = Cvar_Get("cl_fighterPadInvert", "0", CVAR_ARCHIVE); // 1 = stick up pitches down
	cl_fighterPadSim = Cvar_Get("cl_fighterPadSim", "", CVAR_CHEAT | CVAR_TEMP); // test: "lx ly rx ry", -1 .. 1, y down
	cl_fighterPilot = Cvar_Get("cl_fighterPilot", "0", CVAR_ROM | CVAR_TEMP); // set by the cgame
	in_padStickKeysOff = Cvar_Get("in_padStickKeysOff", "0", CVAR_ROM | CVAR_TEMP);

	// (2026-12-12) keys and a controller piloting a modern vehicle (CL_VehicleModernMove), as MP
	cl_vehiclePilot = Cvar_Get("cl_vehiclePilot", "0", CVAR_ROM | CVAR_TEMP); // set by the cgame: "<deg/s> <flags>"
	cl_vehicleKeyTurn = Cvar_Get("cl_vehicleKeyTurn", "1", CVAR_ARCHIVE); // 1 = the turn keys turn at the vehicle's rate
	cl_vehicleKeyEaseIn = Cvar_Get("cl_vehicleKeyEaseIn", "250", CVAR_ARCHIVE); // msec from 35 % to the full key turn
	cl_vehiclePad = Cvar_Get("cl_vehiclePad", "1", CVAR_ARCHIVE); // 1 = analog sticks in a modern vehicle
	cl_vehiclePadYawScale = Cvar_Get("cl_vehiclePadYawScale", "1", CVAR_ARCHIVE); // right stick full = this x the turn rate
	cl_vehiclePadExpo = Cvar_Get("cl_vehiclePadExpo", "1.5", CVAR_ARCHIVE); // right stick curve: 1 = linear, more = finer
}

#ifndef SP_GAME
/*
============
CL_ShutdownInput
============
*/
void CL_ShutdownInput(void)
{
	Cmd_RemoveCommandList(inputCmds);
}
#endif
