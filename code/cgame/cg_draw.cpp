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

// cg_draw.c -- draw all of the graphical elements during
// active (after loading) game play

#include "cg_headers.h"

#include "cg_media.h"
#include "../game/objectives.h"
#include "../game/g_vehicles.h"
#include "../game/wp_saber.h"

extern vmCvar_t cg_debugHealthBars;
extern vmCvar_t cg_drawblockpointbar;
extern vmCvar_t cg_drawStaminaBar;

extern vmCvar_t cg_newgameplusJKA;
extern vmCvar_t cg_newgameplusJKO;
extern vmCvar_t cg_com_outcast;

extern Vehicle_t* G_IsRidingVehicle(const gentity_t* ent);

void CG_DrawIconBackground();
void cg_draw_inventory_select();
void CG_DrawForceSelect();
qboolean CG_WorldCoordToScreenCoord(vec3_t world_coord, int* x, int* y);
qboolean CG_WorldCoordToScreenCoordFloat(vec3_t world_coord, float* x, float* y);
extern qboolean PM_DeathCinAnim(int anim);

extern float g_crosshairEntDist;
extern int g_crosshairSameEntTime;
extern int g_crosshairEntNum;
extern int g_crosshairEntTime;
qboolean cg_forceCrosshair = qfalse;

// bad cheating
extern int g_rocketLockEntNum;
extern int g_rocketLockTime;
extern int g_rocketSlackTime;

vec3_t vfwd;
vec3_t vright;
vec3_t vup;
vec3_t vfwd_n;
vec3_t vright_n;
vec3_t vup_n;
int infoStringCount;

int cgRageTime = 0;
int cgRageFadeTime = 0;
float cgRageFadeVal = 0;

int cgRageRecTime = 0;
int cgRageRecFadeTime = 0;
float cgRageRecFadeVal = 0;

int cgAbsorbTime = 0;
int cgAbsorbFadeTime = 0;
float cgAbsorbFadeVal = 0;

int cgProtectTime = 0;
int cgProtectFadeTime = 0;
float cgProtectFadeVal = 0;
//===============================================================

//jk2 hud
vec4_t bluehudtint = { 0.5, 0.5, 1.0, 1.0 };
vec4_t redhudtint = { 1.0, 0.5, 0.5, 1.0 };
float* hudTintColor;
/*
================
CG_DrawMessageLit
================
*/
static void CG_DrawMessageLit(const int x, const int y)
{
	cgi_R_SetColor(colorTable[CT_WHITE]);

	if (cg.missionInfoFlashTime > cg.time)
	{
		if (!(cg.time / 600 & 1))
		{
			if (!cg.messageLitActive)
			{
				cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.messageLitSound);
				cg.messageLitActive = qtrue;
			}

			cgi_R_SetColor(colorTable[CT_HUD_RED]);
			CG_DrawPic(x + 33, y + 41, 16, 16, cgs.media.messageLitOn);
		}
		else
		{
			cg.messageLitActive = qfalse;
		}
	}

	cgi_R_SetColor(colorTable[CT_WHITE]);
	CG_DrawPic(x + 33, y + 41, 16, 16, cgs.media.messageLitOff);
}

/*
================
CG_DrawForcePower

Draw the force power graphics (tics) and the force power numeric amount. Any tics that are partial will
be alphaed out.
================
*/

static void CG_Draw_JKA_ForcePower(const centity_t* cent, const float hud_ratio)
{
	qboolean flash = qfalse;
	vec4_t calc_color = {};
	float extra = 0, percent = 0.0f;

	if (!cent->gent->client->ps.forcePowersKnown || G_IsRidingVehicle(cent->gent))
	{
		return;
	}

	// Only draw block points for the real player (SP)
	if (cent->currentState.number != 0)
	{
		return;
	}

	// Make the hud flash by setting forceHUDTotalFlashTime above cg.time
	const qboolean playerFatigued = ((cg.snap->ps.userInt3 & (1 << FLAG_FATIGUED)) ? qtrue : qfalse);
	const qboolean playerFlashActive = (cg.forceHUDTotalFlashTime > cg.time) ? qtrue : qfalse;

	// Make the HUD flash ONLY for the player
	if (playerFlashActive == qtrue || playerFatigued == qtrue)
	{
		flash = qtrue;

		if (cg.forceHUDNextFlashTime < cg.time)
		{
			cg.forceHUDNextFlashTime = cg.time + 400;
			//cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.noforceSound);

			cg.forceHUDActive = (cg.forceHUDActive == qtrue) ? qfalse : qtrue;
		}
	}
	else
	{
		// Reset HUD flash state
		cg.forceHUDNextFlashTime = 0;
		cg.forceHUDActive = qtrue;
	}

	const float inc = static_cast<float>(cent->gent->client->ps.forcePowerMax) / MAX_HUD_TICS;
	float value = cent->gent->client->ps.forcePower;
	if (value > cent->gent->client->ps.forcePowerMax)
	{
		//supercharged with force
		extra = value - cent->gent->client->ps.forcePowerMax;
		value = cent->gent->client->ps.forcePowerMax;
	}

	for (int i = MAX_HUD_TICS - 1; i >= 0; i--)
	{
		if (extra)
		{
			//supercharged
			memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
			percent = 0.75f + sin(cg.time * 0.005f) * (extra / cent->gent->client->ps.forcePowerMax * 0.25f);
			calc_color[0] *= percent;
			calc_color[1] *= percent;
			calc_color[2] *= percent;
		}
		else if (value <= 0) // no more
		{
			break;
		}
		else if (value < inc) // partial tic
		{
			if (flash)
			{
				memcpy(calc_color, colorTable[CT_RED], sizeof(vec4_t));
			}
			else
			{
				memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
			}

			percent = value / inc;
			calc_color[3] = percent;
		}
		else
		{
			if (flash)
			{
				memcpy(calc_color, colorTable[CT_RED], sizeof(vec4_t));
			}
			else
			{
				memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
			}
		}

		cgi_R_SetColor(calc_color);

		CG_DrawPic(SCREEN_WIDTH - (SCREEN_WIDTH - forceTics[i].xPos) + 5 * hud_ratio,
			forceTics[i].yPos + 5,
			forceTics[i].width * hud_ratio,
			forceTics[i].height,
			forceTics[i].background);

		value -= inc;
	}

	if (flash)
	{
		cgi_R_SetColor(colorTable[CT_RED]);
	}
	else
	{
		cgi_R_SetColor(otherHUDBits[OHB_FORCEAMOUNT].color);
	}

	if (cent->currentState.weapon == WP_SABER)
	{
		// Print force numeric amount
		CG_DrawNumField(
			SCREEN_WIDTH - (SCREEN_WIDTH - otherHUDBits[OHB_FORCEAMOUNT].xPos) + 5 * hud_ratio,
			otherHUDBits[OHB_FORCEAMOUNT].yPos + 5,
			3,
			cent->gent->client->ps.forcePower,
			otherHUDBits[OHB_FORCEAMOUNT].width * hud_ratio,
			otherHUDBits[OHB_FORCEAMOUNT].height,
			NUM_FONT_SMALL,
			qfalse);
	}
	else if (cent->currentState.weapon == WP_MELEE && !cent->gent->client->ps.BlasterAttackChainCount)
	{
		// Print force numeric amount
		CG_DrawNumField(
			SCREEN_WIDTH - (SCREEN_WIDTH - otherHUDBits[OHB_FORCEAMOUNT].xPos) + 5 * hud_ratio,
			otherHUDBits[OHB_FORCEAMOUNT].yPos + 5,
			3,
			cent->gent->client->ps.forcePower,
			otherHUDBits[OHB_FORCEAMOUNT].width * hud_ratio,
			otherHUDBits[OHB_FORCEAMOUNT].height,
			NUM_FONT_SMALL,
			qfalse);
	}
}

static void CG_DrawJK2ForcePower(const centity_t* cent, const int x, const int y)
{
	vec4_t calc_color = {};
	float extra = 0, percent = 0.0f;

	if (!cent->gent->client->ps.forcePowersKnown)
	{
		return;
	}
	const float inc = static_cast<float>(cent->gent->client->ps.forcePowerMax) / MAX_DATAPADTICS;
	float value = cent->gent->client->ps.forcePower;
	if (value > cent->gent->client->ps.forcePowerMax)
	{
		//supercharged with force
		extra = value - cent->gent->client->ps.forcePowerMax;
		value = cent->gent->client->ps.forcePowerMax;
	}

	for (int i = MAX_DATAPADTICS - 1; i >= 0; i--)
	{
		if (extra)
		{
			//supercharged
			memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
			percent = 0.75f + sin(cg.time * 0.005f) * (extra / cent->gent->client->ps.forcePowerMax * 0.25f);
			calc_color[0] *= percent;
			calc_color[1] *= percent;
			calc_color[2] *= percent;
		}
		else if (value <= 0) // partial tic
		{
			memcpy(calc_color, colorTable[CT_BLACK], sizeof(vec4_t));
		}
		else if (value < inc) // partial tic
		{
			memcpy(calc_color, colorTable[CT_LTGREY], sizeof(vec4_t));
			percent = value / inc;
			calc_color[0] *= percent;
			calc_color[1] *= percent;
			calc_color[2] *= percent;
		}
		else
		{
			memcpy(calc_color, colorTable[CT_LTGREY], sizeof(vec4_t));
		}

		cgi_R_SetColor(calc_color);

		CG_DrawPic(x + JK2forceTicPos[i].x,
			y + JK2forceTicPos[i].y,
			JK2forceTicPos[i].width,
			JK2forceTicPos[i].height,
			JK2forceTicPos[i].tic);

		value -= inc;
	}

	if ((cg_com_outcast.integer == 2 || cg_com_outcast.integer == 6) && cent->currentState.weapon != WP_SABER) //custom
	{
	}
	else
	{
		if (cent->currentState.weapon == WP_STUN_BATON)
		{
		}
		else if (cent->currentState.weapon == WP_SABER || cent->currentState.weapon == WP_MELEE)
		{
			cgi_R_SetColor(otherHUDBits[OHB_JK2FORCEAMOUNT].color);

			// Print force numeric amount
			CG_DrawNumField(
				SCREEN_WIDTH - (SCREEN_WIDTH - otherHUDBits[OHB_JK2FORCEAMOUNT].xPos),
				otherHUDBits[OHB_JK2FORCEAMOUNT].yPos,
				3,
				cent->gent->client->ps.forcePower,
				otherHUDBits[OHB_JK2FORCEAMOUNT].width,
				otherHUDBits[OHB_JK2FORCEAMOUNT].height,
				NUM_FONT_SMALL,
				qfalse);
		}
		else
		{
			if (!cent->gent->client->ps.BlasterAttackChainCount && (cg_com_outcast.integer == 1 || cg_com_outcast.integer == 2 || cg_com_outcast.integer == 4 || cg_com_outcast.integer == 6))
			{
				cgi_R_SetColor(otherHUDBits[OHB_JK2FORCEAMOUNT].color);

				// Print force numeric amount
				CG_DrawNumField(
					SCREEN_WIDTH - (SCREEN_WIDTH - otherHUDBits[OHB_JK2FORCEAMOUNT].xPos),
					otherHUDBits[OHB_JK2FORCEAMOUNT].yPos,
					3,
					cent->gent->client->ps.forcePower,
					otherHUDBits[OHB_JK2FORCEAMOUNT].width,
					otherHUDBits[OHB_JK2FORCEAMOUNT].height,
					NUM_FONT_SMALL,
					qfalse);
			}
		}
	}
}

/*
================
CG_DrawSaberStyle

If the weapon is a light saber (which needs no ammo) then draw a graphic showing
the saber style (fast, medium, strong)
================
*/

// A breakable saber staff's wear (ps.stats[STAT_SABER_WEAR], wp_saberblocking.cpp) tints the saber style icon:
// white, yellow under 60 left, orange-red under 25, flashing red under 10; a short red flash each time it wears.
static void CG_SaberWearSetColor(const float* base)
{
	static int last_wear = 0;
	static int flash_time = 0;
	const int wear = cg.snap ? cg.snap->ps.stats[STAT_SABER_WEAR] : 0;
	vec4_t color = {};

	if (wear > last_wear)
	{
		flash_time = cg.time + 250;
	}
	last_wear = wear;
	memcpy(color, base, sizeof(vec4_t));
	if (wear > 0)
	{
		const int left = 100 - (wear > 100 ? 100 : wear);
		vec3_t tint = { 1.0f, 1.0f, 1.0f };
		if (flash_time > cg.time || left < 10)
		{
			VectorSet(tint, 1.0f, 0.15f, 0.15f);
			if (left < 10 && flash_time <= cg.time && cg.time / 150 & 1)
			{
				color[3] *= 0.35f;
			}
		}
		else if (left < 25)
		{
			VectorSet(tint, 1.0f, 0.45f, 0.15f);
		}
		else if (left < 60)
		{
			VectorSet(tint, 1.0f, 1.0f, 0.3f);
		}
		color[0] *= tint[0];
		color[1] *= tint[1];
		color[2] *= tint[2];
	}
	cgi_R_SetColor(color);
}

static void CG_DrawCusSaberStyle(const centity_t* cent, const float hud_ratio)
{
	int index = 0;

	if (!cent->currentState.weapon) // We don't have a weapon right now
	{
		return;
	}

	if (cent->currentState.weapon != WP_SABER || !cent->gent)
	{
		return;
	}

	cgi_R_SetColor(colorTable[CT_WHITE]);

	if (!cg.saberAnimLevelPending && cent->gent->client)
	{
		//uninitialized after a loadgame, cheat across and get it
		cg.saberAnimLevelPending = cent->gent->client->ps.saberAnimLevel;
	}

	// don't need to draw ammo, but we will draw the current saber style in this window
	if (cg.saberAnimLevelPending == SS_FAST)
	{
		index = OHB_SABERSTYLE_FAST;
	}
	else if (cg.saberAnimLevelPending == SS_MEDIUM)
	{
		index = OHB_SABERSTYLE_MEDIUM;
	}
	else if (cg.saberAnimLevelPending == SS_TAVION)
	{
		index = OHB_SABERSTYLE_TAVION;
	}
	else if ((cg.saberAnimLevelPending == SS_DESANN || cg.saberAnimLevelPending == SS_BLASTER)) // SS_BLASTER (2026-10-14)
	{
		index = OHB_SABERSTYLE_DESANN;
	}
	else if (cg.saberAnimLevelPending == SS_STAFF)
	{
		index = OHB_SABERSTYLE_STAFF;
	}
	else if (cg.saberAnimLevelPending == SS_DUAL)
	{
		index = OHB_SABERSTYLE_DUAL;
	}
	else
	{
		index = OHB_SABERSTYLE_STRONG;
	}

	// SS_BLASTER (2026-10-14): the Desann icon tinted pink (placeholder until DH decides)
	CG_SaberWearSetColor(cg.saberAnimLevelPending == SS_BLASTER ? colorTable[CT_LTPINK] : otherHUDBits[index].color);

	CG_DrawPic(
		SCREEN_WIDTH - (SCREEN_WIDTH - otherHUDBits[index].xPos) + 5 * hud_ratio,
		otherHUDBits[index].yPos + 5,
		otherHUDBits[index].width * hud_ratio,
		otherHUDBits[index].height,
		otherHUDBits[index].background
	);
}

static void CG_DrawJK2blockingMode(const centity_t* cent)
{
	int blockindex = 0;

	if (!cent->currentState.weapon) // We don't have a weapon right now
	{
		return;
	}

	if (cent->currentState.weapon != WP_SABER || !cent->gent)
	{
		return;
	}

	cgi_R_SetColor(colorTable[CT_WHITE]);

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK)
	{
		blockindex = OHB_JK2MBLOCKINGMODE;
	}
	else if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK)
	{
		blockindex = OHB_JK2BLOCKINGMODE;
	}
	else
	{
		blockindex = OHB_JK2NOTBLOCKING;
	}

	cgi_R_SetColor(otherHUDBits[blockindex].color);

	if (cg_com_outcast.integer == 1 || cg_com_outcast.integer == 4) //jko
	{
		CG_DrawPic(
			SCREEN_WIDTH - (SCREEN_WIDTH - otherHUDBits[blockindex].xPos),
			otherHUDBits[blockindex].yPos - 21,
			otherHUDBits[blockindex].width + 1,
			otherHUDBits[blockindex].height,
			otherHUDBits[blockindex].background
		);
	}
	else
	{
		CG_DrawPic(
			SCREEN_WIDTH - (SCREEN_WIDTH - otherHUDBits[blockindex].xPos),
			otherHUDBits[blockindex].yPos - 18,
			otherHUDBits[blockindex].width + 1,
			otherHUDBits[blockindex].height,
			otherHUDBits[blockindex].background
		);
	}
}

static void CG_DrawCusweapontype(const centity_t* cent, const float hud_ratio)
{
	int wp_index = 0;

	if (!cent->currentState.weapon) // We don't have a weapon right now
	{
		return;
	}

	if (cent->currentState.weapon == WP_SABER || !cent->gent)
	{
		return;
	}

	cgi_R_SetColor(colorTable[CT_WHITE]);

	if (cent->currentState.weapon == WP_SBD_PISTOL)
	{
		wp_index = OHB_SBD_BLASTER;
	}
	else if (cent->currentState.weapon == WP_WRIST_BLASTER)
	{
		wp_index = OHB_WRIST;
	}
	else if (cent->currentState.weapon == WP_STUN_BATON)
	{
		wp_index = OHB_STUN_BATON;
	}
	else if (cent->currentState.weapon == WP_BRYAR_PISTOL)
	{
		wp_index = OHB_BRIAR_PISTOL;
	}
	else if (cent->currentState.weapon == WP_BLASTER_PISTOL)
	{
		wp_index = OHB_BLASTER_PISTOL;
	}
	else if (cent->currentState.weapon == WP_BLASTER)
	{
		if (cent->gent->client->NPC_class == CLASS_DROIDEKA)
		{
			wp_index = OHB_DEKA;
		}
		else
		{
			wp_index = OHB_BLASTER;
		}
	}
	else if (cent->currentState.weapon == WP_BOWCASTER)
	{
		wp_index = OHB_BOWCASTER;
	}
	else if (cent->currentState.weapon == WP_CONCUSSION)
	{
		wp_index = OHB_CONCUSSION;
	}
	else if (cent->currentState.weapon == WP_DEMP2)
	{
		wp_index = OHB_DEMP2;
	}
	else if (cent->currentState.weapon == WP_DET_PACK)
	{
		wp_index = OHB_DETPACK;
	}
	else if (cent->currentState.weapon == WP_DISRUPTOR)
	{
		wp_index = OHB_DISRUPTOR;
	}
	else if (cent->currentState.weapon == WP_FLECHETTE)
	{
		wp_index = OHB_FLACHETTE;
	}
	else if (cent->currentState.weapon == WP_REPEATER)
	{
		wp_index = OHB_REPEATER;
	}
	else if (cent->currentState.weapon == WP_THERMAL)
	{
		wp_index = OHB_THERMAL;
	}
	else if (cent->currentState.weapon == WP_ROCKET_LAUNCHER)
	{
		wp_index = OHB_ROCKET;
	}
	else if (cent->currentState.weapon == WP_TRIP_MINE)
	{
		wp_index = OHB_TRIPMINE;
	}
	else if (cent->currentState.weapon == WP_MELEE)
	{
		wp_index = OHB_MELEE;
	}
	else if (cent->currentState.weapon == WP_DROIDEKA)
	{
		wp_index = OHB_DEKA;
	}
	else if (cent->currentState.weapon == WP_Z6_ROTARY_CANNON)
	{
		wp_index = OHB_Z6_ROTARY_CANNON;
	}
	else
	{
		wp_index = OHB_MELEE;
	}

	cgi_R_SetColor(otherHUDBits[wp_index].color);

	CG_DrawPic(SCREEN_WIDTH - (SCREEN_WIDTH - otherHUDBits[wp_index].xPos) + 5 * hud_ratio,
		otherHUDBits[wp_index].yPos + 5,
		otherHUDBits[wp_index].width * hud_ratio,
		otherHUDBits[wp_index].height,
		otherHUDBits[wp_index].background);
}

/*
================
CG_Drawgunfatigue
================
*/

static void CG_DrawCusgunfatigue(const centity_t* cent, const float hud_ratio)
{
	//render the CG_Drawgunfatigue meter.
	vec4_t calc_color = {};
	constexpr int max_blaster_attack_chain_count = BLASTERMISHAPLEVEL_MAX;
	qboolean flash = qfalse;

	if (cent->gent->health < 1)
	{
		return;
	}

	if (!cent->gent->client->ps.BlasterAttackChainCount)
	{
		return;
	}

	// Make the hud flash by setting forceHUDTotalFlashTime above cg.time
	if (cg.mishapHUDTotalFlashTime > cg.time || cent->gent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_ELEVEN)
	{
		flash = qtrue;
		if (cg.mishapHUDNextFlashTime < cg.time)
		{
			cg.mishapHUDNextFlashTime = cg.time + 400;

			if (cg.mishapHUDActive)
			{
				cg.mishapHUDActive = qfalse;
			}
			else
			{
				cg.mishapHUDActive = qtrue;
			}
		}
	}
	else // turn HUD back on if it had just finished flashing time.
	{
		cg.mishapHUDNextFlashTime = 0;
		cg.mishapHUDActive = qtrue;
	}

	constexpr float inc = static_cast<float>(max_blaster_attack_chain_count) / MAX_HUD_TICS;
	float value = cent->gent->client->ps.BlasterAttackChainCount;

	for (int i = MAX_HUD_TICS - 1; i >= 0; i--)
	{
		if (value <= 0) // no more
		{
			break;
		}
		if (value < inc) // partial tic
		{
			if (flash)
			{
				memcpy(calc_color, colorTable[CT_RED], sizeof(vec4_t));
			}
			else
			{
				memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
			}

			const float percent = value / inc;
			calc_color[3] = percent;
		}
		else
		{
			if (flash)
			{
				memcpy(calc_color, colorTable[CT_RED], sizeof(vec4_t));
			}
			else
			{
				memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
			}
		}

		cgi_R_SetColor(calc_color);

		CG_DrawPic(SCREEN_WIDTH - (SCREEN_WIDTH - mishapTics[i].xPos) + 5 * hud_ratio,
			mishapTics[i].yPos + 5,
			mishapTics[i].width * hud_ratio,
			mishapTics[i].height,
			mishapTics[i].background);

		value -= inc;
	}
}

static void CG_DrawJK2SaberFatigue(const centity_t* cent, const int x, const int y)
{
	if (cent->gent->health < 1)
	{
		return;
	}

	if (!cent->gent->client->ps.saberFatigueChainCount)
	{
		return;
	}

	if (cg_com_outcast.integer == 1 || cg_com_outcast.integer == 4) //jko
	{
		if (cg.mishapHUDTotalFlashTime > cg.time || cent->gent->client->ps.saberFatigueChainCount > MISHAPLEVEL_HUDFLASH)
		{
			if (!(cg.time / 600 & 1))
			{
				if (!cg.messageLitActive)
				{
					cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.messageLitSound);
					cg.messageLitActive = qtrue;
				}

				cgi_R_SetColor(colorTable[CT_HUD_RED]);
				CG_DrawPic(x + 33, y + 41 - 21, 16 + 1, 16, cgs.media.messageLitOn);
			}
			else
			{
				cg.messageLitActive = qfalse;
			}
		}
		else if (cg.mishapHUDTotalFlashTime > cg.time || cent->gent->client->ps.saberFatigueChainCount > MISHAPLEVEL_TEN)
		{
			if (!(cg.time / 600 & 1))
			{
				if (!cg.messageLitActive)
				{
					cg.messageLitActive = qtrue;
				}

				cgi_R_SetColor(colorTable[CT_MAGENTA]);
				CG_DrawPic(x + 33, y + 41 - 21, 16 + 1, 16, cgs.media.messageLitOn);
			}
			else
			{
				cg.messageLitActive = qfalse;
			}
		}
		else if (cg.mishapHUDTotalFlashTime > cg.time || cent->gent->client->ps.saberFatigueChainCount >
			MISHAPLEVEL_SIX)
		{
			if (!(cg.time / 600 & 1))
			{
				if (!cg.messageLitActive)
				{
					cg.messageLitActive = qtrue;
				}

				cgi_R_SetColor(colorTable[CT_BLUE]);
				CG_DrawPic(x + 33, y + 41 - 21, 16 + 1, 16, cgs.media.messageLitOn);
			}
			else
			{
				cg.messageLitActive = qfalse;
			}
		}
		else if (cg.mishapHUDTotalFlashTime > cg.time || cent->gent->client->ps.saberFatigueChainCount >
			MISHAPLEVEL_TWO)
		{
			if (!(cg.time / 600 & 1))
			{
				if (!cg.messageLitActive)
				{
					cg.messageLitActive = qtrue;
				}

				cgi_R_SetColor(colorTable[CT_GREEN]);
				CG_DrawPic(x + 33, y + 41 - 21, 16 + 1, 16, cgs.media.messageLitOn);
			}
			else
			{
				cg.messageLitActive = qfalse;
			}
		}
	}
	else
	{
		if (cg.mishapHUDTotalFlashTime > cg.time || cent->gent->client->ps.saberFatigueChainCount >
			MISHAPLEVEL_HUDFLASH)
		{
			if (!(cg.time / 600 & 1))
			{
				if (!cg.messageLitActive)
				{
					cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.messageLitSound);
					cg.messageLitActive = qtrue;
				}

				cgi_R_SetColor(colorTable[CT_HUD_RED]);
				CG_DrawPic(x + 33, y + 41 - 18, 16 + 1, 16, cgs.media.messageLitOn);
			}
			else
			{
				cg.messageLitActive = qfalse;
			}
		}
		else if (cg.mishapHUDTotalFlashTime > cg.time || cent->gent->client->ps.saberFatigueChainCount >
			MISHAPLEVEL_TEN)
		{
			if (!(cg.time / 600 & 1))
			{
				if (!cg.messageLitActive)
				{
					cg.messageLitActive = qtrue;
				}

				cgi_R_SetColor(colorTable[CT_MAGENTA]);
				CG_DrawPic(x + 33, y + 41 - 18, 16 + 1, 16, cgs.media.messageLitOn);
			}
			else
			{
				cg.messageLitActive = qfalse;
			}
		}
		else if (cg.mishapHUDTotalFlashTime > cg.time || cent->gent->client->ps.saberFatigueChainCount >
			MISHAPLEVEL_SIX)
		{
			if (!(cg.time / 600 & 1))
			{
				if (!cg.messageLitActive)
				{
					cg.messageLitActive = qtrue;
				}

				cgi_R_SetColor(colorTable[CT_BLUE]);
				CG_DrawPic(x + 33, y + 41 - 18, 16 + 1, 16, cgs.media.messageLitOn);
			}
			else
			{
				cg.messageLitActive = qfalse;
			}
		}
		else if (cg.mishapHUDTotalFlashTime > cg.time || cent->gent->client->ps.saberFatigueChainCount >
			MISHAPLEVEL_TWO)
		{
			if (!(cg.time / 600 & 1))
			{
				if (!cg.messageLitActive)
				{
					cg.messageLitActive = qtrue;
				}

				cgi_R_SetColor(colorTable[CT_GREEN]);
				CG_DrawPic(x + 33, y + 41 - 18, 16 + 1, 16, cgs.media.messageLitOn);
			}
			else
			{
				cg.messageLitActive = qfalse;
			}
		}
	}
}

static void CG_DrawJK2GunFatigue(const centity_t* cent, const int x, const int y)
{
	if (cent->gent->health < 1)
	{
		return;
	}

	if (!cent->gent->client->ps.BlasterAttackChainCount)
	{
		return;
	}

	cgi_R_SetColor(colorTable[CT_WHITE]);

	if (cg_com_outcast.integer == 1 || cg_com_outcast.integer == 4) //jko
	{
		if (cg.mishapHUDTotalFlashTime > cg.time || cent->gent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_ELEVEN)
		{
			if (!(cg.time / 600 & 1))
			{
				if (!cg.messageLitActive)
				{
					cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.messageLitSound);
					cg.messageLitActive = qtrue;
				}

				cgi_R_SetColor(colorTable[CT_HUD_RED]);
				CG_DrawPic(x + 33, y + 41, 16, 16, cgs.media.messageLitOn);
			}
			else
			{
				cg.messageLitActive = qfalse;
			}
		}

		if (cent->gent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_LIGHT)
		{
			cgi_R_SetColor(colorTable[CT_WHITE]);
			CG_DrawPic(x + 33, y + 41, 16, 16, cgs.media.messageObjCircle);
		}
		else
		{
			cgi_R_SetColor(colorTable[CT_WHITE]);
			CG_DrawPic(x + 33, y + 41, 16, 16, cgs.media.messageLitOff);
		}
	}
	else
	{
		if (cg.mishapHUDTotalFlashTime > cg.time || cent->gent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_ELEVEN)
		{
			if (!(cg.time / 600 & 1))
			{
				if (!cg.messageLitActive)
				{
					cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.messageLitSound);
					cg.messageLitActive = qtrue;
				}

				cgi_R_SetColor(colorTable[CT_HUD_RED]);
				CG_DrawPic(x + 33, y + 41, 16, 16, cgs.media.messageLitOn);
			}
			else
			{
				cg.messageLitActive = qfalse;
			}
		}

		if (cent->gent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_LIGHT)
		{
			cgi_R_SetColor(colorTable[CT_WHITE]);
			CG_DrawPic(x + 33, y + 41, 16, 16, cgs.media.messageObjCircle);
		}
		else
		{
			cgi_R_SetColor(colorTable[CT_WHITE]);
			CG_DrawPic(x + 33, y + 41, 16, 16, cgs.media.messageLitOff);
		}
	}
}

//draw meter showing blockPoints when it's not full
constexpr auto BPFUELBAR_H = 100.0f;
constexpr auto BPFUELBAR_W = 5.0f;
#define BPFUELBAR_X			(SCREEN_WIDTH-BPFUELBAR_W-4.0f)
constexpr auto BPFUELBAR_Y = 240.0f;

static void CG_DrawoldblockPoints(const centity_t* cent)
{
	vec4_t aColor{};
	vec4_t b_color{};
	vec4_t cColor{};
	float x = BPFUELBAR_X;
	constexpr float y = BPFUELBAR_Y;

	// Only draw block points for the real player (SP)
	if (cent->currentState.number != 0)
	{
		return;
	}

	float percent = static_cast<float>(cg.snap->ps.blockPoints) / 100.0f * BPFUELBAR_H;

	// Make the hud flash by setting forceHUDTotalFlashTime above cg.time
	// Player-only block HUD flashing
	const qboolean playerFlashActive = (cg.blockHUDTotalFlashTime > cg.time) ? qtrue : qfalse;
	const qboolean playerLowBlock = (cg.snap->ps.blockPoints < BLOCKPOINTS_WARNING) ? qtrue : qfalse;

	// Only the player should trigger HUD flashing
	if (playerFlashActive == qtrue || playerLowBlock == qtrue)
	{
		if (cg.blockHUDNextFlashTime < cg.time)
		{
			cg.blockHUDNextFlashTime = cg.time + 400;
			//cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.overload);

			cg.blockHUDActive = (cg.blockHUDActive == qtrue) ? qfalse : qtrue;
		}
	}
	else
	{
		cg.blockHUDNextFlashTime = 0;
		cg.blockHUDActive = qtrue;
	}

	if (cent->gent->health < 1)
	{
		return;
	}

	if (percent > BPFUELBAR_H)
	{
		return;
	}

	if (cg.snap->ps.cloakFuel < 100)
	{
		//if drawing jetpack fuel bar too, then move this over...?
		x -= BPFUELBAR_W + 12.0f;
	}

	if (cent->gent->client->ps.saberFatigueChainCount > MISHAPLEVEL_MIN)
	{
		//if drawing then move this over...?
		x -= BPFUELBAR_W + 6.0f;
	}

	if (percent < 0.1f)
	{
		percent = 0.1f;
	}

	if (cg.snap->ps.blockPoints < 20)
	{
		//color of the bar //red
		aColor[0] = 1.0f;
		aColor[1] = 0.0f;
		aColor[2] = 0.0f;
		aColor[3] = 0.4f;
	}
	else if (cg.snap->ps.blockPoints < 50)
	{
		//color of the bar
		aColor[0] = 0.8f;
		aColor[1] = 0.0f;
		aColor[2] = 0.6f;
		aColor[3] = 0.8f;
	}
	else if (cg.snap->ps.blockPoints < 75)
	{
		//color of the bar
		aColor[0] = 0.4f;
		aColor[1] = 0.0f;
		aColor[2] = 0.6f;
		aColor[3] = 0.8f;
	}
	else
	{
		//color of the bar
		aColor[0] = 85.0f;
		aColor[1] = 0.0f;
		aColor[2] = 85.0f;
		aColor[3] = 0.4f;
	}

	//color of the border
	b_color[0] = 0.0f;
	b_color[1] = 0.0f;
	b_color[2] = 0.0f;
	b_color[3] = 0.3f;

	//color of greyed out "missing fuel"
	cColor[0] = 0.1f;
	cColor[1] = 0.1f;
	cColor[2] = 0.3f;
	cColor[3] = 0.1f;

	//draw the background (black)
	CG_DrawRect(x, y, BPFUELBAR_W, BPFUELBAR_H, 0.5f, colorTable[CT_BLACK]);

	//now draw the part to show how much fuel there is in the color specified
	CG_FillRect(x + 0.5f, y + 0.5f + (BPFUELBAR_H - percent), BPFUELBAR_W - 0.5f,
		BPFUELBAR_H - 0.5f - (BPFUELBAR_H - percent), aColor);

	//then draw the other part greyed out
	CG_FillRect(x + 0.5f, y + 0.5f, BPFUELBAR_W - 0.5f, BPFUELBAR_H - percent, cColor);
}

static void CG_DrawCusblockPoints(const int x, const int y, const float hud_ratio)
{
	vec4_t calc_color = {};

	// Only draw block points for the real player
	if (cg.snap->ps.clientNum != 0)
	{
		return;
	}

	//	Outer block circular
	//==========================================================================================================//

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_PERFECTBLOCKING)
	{
		//blockingflag is on
		memcpy(calc_color, colorTable[CT_GREEN], sizeof(vec4_t));
	}
	else
	{
		memcpy(calc_color, colorTable[CT_MAGENTA], sizeof(vec4_t));
	}

	const float hold = cg.snap->ps.blockPoints - BLOCK_POINTS_MAX / 2.0f;
	float block_percent = static_cast<float>(hold) / (static_cast<float>(BLOCK_POINTS_MAX) / 2);

	// Make the hud flash by setting forceHUDTotalFlashTime above cg.time
	// Player-only block HUD flashing
	const qboolean playerFlashActive = (cg.blockHUDTotalFlashTime > cg.time) ? qtrue : qfalse;
	const qboolean playerLowBlock = (cg.snap->ps.blockPoints < BLOCKPOINTS_WARNING) ? qtrue : qfalse;

	// Only the player should trigger HUD flashing
	if (playerFlashActive == qtrue || playerLowBlock == qtrue)
	{
		if (cg.blockHUDNextFlashTime < cg.time)
		{
			cg.blockHUDNextFlashTime = cg.time + 400;
			//cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.overload);

			cg.blockHUDActive = (cg.blockHUDActive == qtrue) ? qfalse : qtrue;
		}
	}
	else
	{
		cg.blockHUDNextFlashTime = 0;
		cg.blockHUDActive = qtrue;
	}

	if (block_percent < 0)
	{
		block_percent = 0;
	}

	calc_color[0] *= block_percent;
	calc_color[1] *= block_percent;
	calc_color[2] *= block_percent;

	cgi_R_SetColor(calc_color);

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_PERFECTBLOCKING)
	{
		//blockingflag is on
		CG_DrawPic(x - 3.3 * hud_ratio, y + 3.5, 40 * hud_ratio, 40, cgs.media.HUDblockpointMB1);
	}
	else
	{
		CG_DrawPic(x - 3.3 * hud_ratio, y + 3.5, 40 * hud_ratio, 40, cgs.media.HUDblockpoint1);
	}

	// Inner block circular
	//==========================================================================================================//
	if (block_percent > 0)
	{
		block_percent = 1;
	}
	else
	{
		block_percent = static_cast<float>(cg.snap->ps.blockPoints) / (static_cast<float>(BLOCK_POINTS_MAX) / 2);
	}

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_PERFECTBLOCKING)
	{
		//blockingflag is on
		memcpy(calc_color, colorTable[CT_GREEN], sizeof(vec4_t));
	}
	else
	{
		memcpy(calc_color, colorTable[CT_MAGENTA], sizeof(vec4_t));
	}

	calc_color[0] *= block_percent;
	calc_color[1] *= block_percent;
	calc_color[2] *= block_percent;

	cgi_R_SetColor(calc_color);

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_PERFECTBLOCKING)
	{
		//blockingflag is on
		CG_DrawPic(x - 3.3 * hud_ratio, y + 3.5, 40 * hud_ratio, 40, cgs.media.HUDblockpointMB2);
	}
	else
	{
		CG_DrawPic(x - 3.3 * hud_ratio, y + 3.5, 40 * hud_ratio, 40, cgs.media.HUDblockpoint2);
	}

	// Print force health amount
	cgi_R_SetColor(otherHUDBits[OHB_BLOCKAMOUNT].color);

	CG_DrawNumField(
		otherHUDBits[OHB_BLOCKAMOUNT].xPos - 3.3 * hud_ratio,
		otherHUDBits[OHB_BLOCKAMOUNT].yPos + 3.5,
		3,
		cg.snap->ps.blockPoints,
		otherHUDBits[OHB_BLOCKAMOUNT].width * hud_ratio,
		otherHUDBits[OHB_BLOCKAMOUNT].height,
		NUM_FONT_SMALL,
		qfalse);
}

//draw meter showing sprint fuel when it's not full
constexpr auto SPFUELBAR_H = 100.0f;
constexpr auto SPFUELBAR_W = 5.0f;
#define SPFUELBAR_X			(SCREEN_WIDTH-SPFUELBAR_W-4.0f)
constexpr auto SPFUELBAR_Y = 240.0f;

// breath bar (DH 2026-10-25, cg_drawAirBar): while the player uses up air under water, a blue bar above the
// HUD shrinks towards its middle as the air runs out (12 seconds of air; empty = drowning)
#define AIRBAR_W			296.0f
#define AIRBAR_H			8.0f
#define AIRBAR_X			((SCREEN_WIDTH - AIRBAR_W) * 0.5f)
#define AIRBAR_Y			420.0f

static void CG_DrawAirBar(float frac)
{
	vec4_t fill = { 0.15f, 0.4f, 1.0f, 0.9f };
	vec4_t back = { 0.0f, 0.0f, 0.0f, 0.4f };

	if (frac < 0.0f) frac = 0.0f;
	if (frac > 1.0f) frac = 1.0f;
	CG_FillRect(AIRBAR_X, AIRBAR_Y, AIRBAR_W, AIRBAR_H, back);
	CG_FillRect(AIRBAR_X + AIRBAR_W * (1.0f - frac) * 0.5f, AIRBAR_Y, AIRBAR_W * frac, AIRBAR_H, fill);
	CG_DrawRect(AIRBAR_X, AIRBAR_Y, AIRBAR_W, AIRBAR_H, 0.5f, colorTable[CT_BLACK]);
}

static void CG_DrawSprintFuel()
{
	vec4_t aColor{};
	vec4_t b_color{};
	vec4_t cColor{};
	constexpr float x = SPFUELBAR_X;
	constexpr float y = SPFUELBAR_Y;
	float percent = static_cast<float>(cg.snap->ps.sprintFuel) / 100.0f * SPFUELBAR_H;

	if (percent > SPFUELBAR_H)
	{
		return;
	}

	if (percent < 0.1f)
	{
		percent = 0.1f;
	}

	//color of the bar
	aColor[0] = 0.0f;
	aColor[1] = 0.3f;
	aColor[2] = 0.6f;
	aColor[3] = 0.8f;

	//color of the border
	b_color[0] = 0.0f;
	b_color[1] = 0.0f;
	b_color[2] = 0.0f;
	b_color[3] = 0.3f;

	//color of greyed out "missing fuel"
	cColor[0] = 0.5f;
	cColor[1] = 0.5f;
	cColor[2] = 0.5f;
	cColor[3] = 0.1f;

	//draw the background (black)
	CG_DrawRect(x, y, SPFUELBAR_W, SPFUELBAR_H, 0.5f, colorTable[CT_BLACK]);

	//now draw the part to show how much health there is in the color specified
	CG_FillRect(x + 0.5f, y + 0.5f + (SPFUELBAR_H - percent), SPFUELBAR_W - 0.5f,
		SPFUELBAR_H - 0.5f - (SPFUELBAR_H - percent), aColor);

	//then draw the other part greyed out
	CG_FillRect(x + 0.5f, y + 0.5f, SPFUELBAR_W - 0.5f, SPFUELBAR_H - percent, cColor);
}

//draw meter showing jetpack fuel when it's not full

constexpr auto JPFUELBAR_H = 100.0f;
constexpr auto JPFUELBAR_W = 5.0f;
#define JPFUELBAR_X			(SCREEN_WIDTH-JPFUELBAR_W-4.0f)
constexpr auto JPFUELBAR_Y = 240.0f;

static void CG_DrawJetpackFuel()
{
	vec4_t aColor{};
	vec4_t b_color{};
	vec4_t cColor{};
	float x = JPFUELBAR_X;
	constexpr float y = JPFUELBAR_Y;
	float percent = static_cast<float>(cg.snap->ps.jetpackFuel) / 100.0f * JPFUELBAR_H;

	if (percent > JPFUELBAR_H)
	{
		return;
	}

	if (percent < 0.1f)
	{
		percent = 0.1f;
	}

	if (cg.snap->ps.sprintFuel < 100)
	{
		x -= SPFUELBAR_W + 4.0f;
	}

	//color of the bar
	aColor[0] = 0.5f;
	aColor[1] = 0.0f;
	aColor[2] = 0.0f;
	aColor[3] = 0.8f;

	//color of the border
	b_color[0] = 0.0f;
	b_color[1] = 0.0f;
	b_color[2] = 0.0f;
	b_color[3] = 0.3f;

	//color of greyed out "missing fuel"
	cColor[0] = 0.5f;
	cColor[1] = 0.5f;
	cColor[2] = 0.5f;
	cColor[3] = 0.1f;

	//draw the background (black)
	CG_DrawRect(x, y, JPFUELBAR_W, JPFUELBAR_H, 0.5f, colorTable[CT_BLACK]);

	//now draw the part to show how much health there is in the color specified
	CG_FillRect(x + 0.5f, y + 0.5f + (JPFUELBAR_H - percent), JPFUELBAR_W - 0.5f,
		JPFUELBAR_H - 0.5f - (JPFUELBAR_H - percent), aColor);

	//then draw the other part greyed out
	CG_FillRect(x + 0.5f, y + 0.5f, JPFUELBAR_W - 0.5f, JPFUELBAR_H - percent, cColor);
}

//draw meter showing cloak fuel when it's not full
constexpr auto CLFUELBAR_H = 100.0f;
constexpr auto CLFUELBAR_W = 5.0f;
#define CLFUELBAR_X			(SCREEN_WIDTH-CLFUELBAR_W-4.0f)
constexpr auto CLFUELBAR_Y = 240.0f;

static void CG_DrawCloakFuel()
{
	vec4_t aColor{};
	vec4_t b_color{};
	vec4_t cColor{};
	float x = CLFUELBAR_X;
	constexpr float y = CLFUELBAR_Y;

	float percent = static_cast<float>(cg.snap->ps.cloakFuel) / 100.0f * CLFUELBAR_H;
	if (percent > CLFUELBAR_H)
	{
		return;
	}

	if (percent < 0.1f)
	{
		percent = 0.1f;
	}

	if (cg.snap->ps.sprintFuel < 100)
	{
		x -= SPFUELBAR_W + 4.0f;
	}

	if (cg.snap->ps.jetpackFuel < 100)
	{
		x -= JPFUELBAR_W + 8.0f;
	}

	//color of the bar
	aColor[0] = 0.0f;
	aColor[1] = 0.0f;
	aColor[2] = 0.6f;
	aColor[3] = 0.8f;

	//color of the border
	b_color[0] = 0.0f;
	b_color[1] = 0.0f;
	b_color[2] = 0.0f;
	b_color[3] = 0.3f;

	//color of greyed out "missing fuel"
	cColor[0] = 0.1f;
	cColor[1] = 0.1f;
	cColor[2] = 0.3f;
	cColor[3] = 0.1f;

	//draw the background (black)
	CG_DrawRect(x, y, CLFUELBAR_W, CLFUELBAR_H, 0.5f, colorTable[CT_BLACK]);

	//now draw the part to show how much fuel there is in the color specified
	CG_FillRect(x + 0.5f, y + 0.5f + (CLFUELBAR_H - percent), CLFUELBAR_W - 0.5f,
		CLFUELBAR_H - 0.5f - (CLFUELBAR_H - percent), aColor);

	//then draw the other part greyed out
	CG_FillRect(x + 0.5f, y + 0.5f, CLFUELBAR_W - 0.5f, CLFUELBAR_H - percent, cColor);
}

//draw meter showing cloak fuel when it's not full
constexpr auto BFFUELBAR_H = 100.0f;
constexpr auto BFFUELBAR_W = 5.0f;
#define BFFUELBAR_X			(SCREEN_WIDTH-BFFUELBAR_W-4.0f)
constexpr auto BFFUELBAR_Y = 240.0f;

static void CG_DrawBarrierFuel()
{
	vec4_t aColor{};
	vec4_t b_color{};
	vec4_t cColor{};
	float x = BFFUELBAR_X;
	constexpr float y = BFFUELBAR_Y;

	float percent = static_cast<float>(cg.snap->ps.BarrierFuel) / 100.0f * BFFUELBAR_H;
	if (percent > BFFUELBAR_H)
	{
		return;
	}

	if (percent < 0.1f)
	{
		percent = 0.1f;
	}

	if (cg.snap->ps.sprintFuel < 100)
	{
		x -= SPFUELBAR_W + 4.0f;
	}

	if (cg.snap->ps.jetpackFuel < 100)
	{
		x -= JPFUELBAR_W + 8.0f;
	}

	if (cg.snap->ps.cloakFuel < 100)
	{
		x -= CLFUELBAR_W + 8.0f;
	}

	//color of the bar
	aColor[0] = 0.0f;
	aColor[1] = 0.6f;
	aColor[2] = 0.4f;
	aColor[3] = 0.2f;

	//color of the border
	b_color[0] = 0.0f;
	b_color[1] = 0.0f;
	b_color[2] = 0.0f;
	b_color[3] = 0.3f;

	//color of greyed out "missing fuel"
	cColor[0] = 0.1f;
	cColor[1] = 0.1f;
	cColor[2] = 0.3f;
	cColor[3] = 0.1f;

	//draw the background (black)
	CG_DrawRect(x, y, BFFUELBAR_W, BFFUELBAR_H, 0.5f, colorTable[CT_BLACK]);

	//now draw the part to show how much fuel there is in the color specified
	CG_FillRect(x + 0.5f, y + 0.5f + (BFFUELBAR_H - percent), BFFUELBAR_W - 0.5f,
		BFFUELBAR_H - 0.5f - (BFFUELBAR_H - percent), aColor);

	//then draw the other part greyed out
	CG_FillRect(x + 0.5f, y + 0.5f, BFFUELBAR_W - 0.5f, BFFUELBAR_H - percent, cColor);
}

/*
================
CG_DrawAmmo

Draw the ammo graphics (tics) and the ammo numeric amount. Any tics that are partial will
be alphaed out.
================
*/

static void CG_DrawCusAmmo(const centity_t* cent, const float hud_ratio)
{
	vec4_t calc_color = {};

	if (!cent->currentState.weapon) // We don't have a weapon right now
	{
		return;
	}

	if (cent->currentState.weapon == WP_STUN_BATON || cent->currentState.weapon == WP_MELEE)
	{
		return;
	}

	const playerState_t* ps = &cg.snap->ps;

	float curr_value = ps->ammo[weaponData[cent->currentState.weapon].ammoIndex];

	if (curr_value < 0) // No ammo
	{
		return;
	}

	//
	// ammo
	//
	if (cg.oldammo < curr_value)
	{
		cg.oldAmmoTime = cg.time + 200;
	}

	cg.oldammo = curr_value;

	// Determine the color of the numeric field

	// Firing or reloading?
	if (cg.predictedPlayerState.weaponstate == WEAPON_FIRING
		&& cg.predictedPlayerState.weaponTime > 100)
	{
		memcpy(calc_color, colorTable[CT_LTGREY], sizeof(vec4_t));
	}
	else
	{
		if (curr_value > 0)
		{
			if (cg.oldAmmoTime > cg.time)
			{
				memcpy(calc_color, colorTable[CT_YELLOW], sizeof(vec4_t));
			}
			else
			{
				memcpy(calc_color, otherHUDBits[OHB_AMMOAMOUNT].color, sizeof(vec4_t));
			}
		}
		else
		{
			memcpy(calc_color, colorTable[CT_RED], sizeof(vec4_t));
		}
	}

	// Print number amount
	cgi_R_SetColor(calc_color);

	CG_DrawNumField(
		SCREEN_WIDTH - (SCREEN_WIDTH - otherHUDBits[OHB_AMMOAMOUNT].xPos) + 5 * hud_ratio,
		otherHUDBits[OHB_AMMOAMOUNT].yPos + 5,
		3,
		ps->ammo[weaponData[cent->currentState.weapon].ammoIndex],
		otherHUDBits[OHB_AMMOAMOUNT].width * hud_ratio,
		otherHUDBits[OHB_AMMOAMOUNT].height,
		NUM_FONT_SMALL,
		qfalse);

	const float inc = static_cast<float>(ammoData[weaponData[cent->currentState.weapon].ammoIndex].max) / MAX_HUD_TICS;
	curr_value = ps->ammo[weaponData[cent->currentState.weapon].ammoIndex];
	memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));

	for (int i = MAX_HUD_TICS - 1; i >= 0; i--)
	{
		if (curr_value <= 0) // don't show tic
		{
			break;
		}
		if (curr_value < inc) // partial tic (alpha it out)
		{
			memcpy(calc_color, ammoTics[i].color, sizeof(vec4_t));
			const float percent = curr_value / inc;
			calc_color[3] *= percent;
		}

		cgi_R_SetColor(calc_color);

		CG_DrawPic(SCREEN_WIDTH - (SCREEN_WIDTH - ammoTics[i].xPos) + 5 * hud_ratio,
			ammoTics[i].yPos + 5,
			ammoTics[i].width * hud_ratio,
			ammoTics[i].height,
			ammoTics[i].background);

		curr_value -= inc;
	}
}

static void CG_DrawJK2Ammo(const centity_t* cent, const int x, const int y)
{
	int num_color_i = 0;
	vec4_t calc_color = {};

	const playerState_t* ps = &cg.snap->ps;

	if (!cent->currentState.weapon) // We don't have a weapon right now
	{
		return;
	}

	if (cent->currentState.weapon == WP_STUN_BATON)
	{
		return;
	}

	if (cent->currentState.weapon == WP_SABER && cent->gent)
	{
		CG_SaberWearSetColor(colorTable[CT_WHITE]);

		if (!cg.saberAnimLevelPending && cent->gent->client)
		{
			//uninitialized after a loadgame, cheat across and get it
			cg.saberAnimLevelPending = cent->gent->client->ps.saberAnimLevel;
		}
		// don't need to draw ammo, but we will draw the current saber style in this window
		switch (cg.saberAnimLevelPending)
		{
		case 1: //FORCE_LEVEL_1:
			CG_DrawPic(x, y, 80, 40, cgs.media.JK2HUDSaberStyleFast);
			break;
		case 2: //FORCE_LEVEL_2:
			CG_DrawPic(x, y, 80, 40, cgs.media.JK2HUDSaberStyleMed);
			break;
		case 3: //FORCE_LEVEL_3:
			CG_DrawPic(x, y, 80, 40, cgs.media.JK2HUDSaberStyleStrong);
			break;
		case 4: //FORCE_LEVEL_4://Desann
			CG_DrawPic(x, y, 80, 40, cgs.media.JK2HUDSaberStyleDesann);
			break;
		case 5: //FORCE_LEVEL_5://Tavion
			CG_DrawPic(x, y, 80, 40, cgs.media.JK2HUDSaberStyleTavion);
			break;
		case 6: //FORCE_LEVEL_5://STAFF
			CG_DrawPic(x, y, 80, 40, cgs.media.JK2HUDSaberStyleStaff);
			break;
		case 7: //FORCE_LEVEL_5://DUELS
			CG_DrawPic(x, y, 80, 40, cgs.media.JK2HUDSaberStyleDuels);
			break;
		case SS_BLASTER: // SS_BLASTER (2026-10-14): the Desann icon tinted pink (placeholder)
			CG_SaberWearSetColor(colorTable[CT_LTPINK]);
			CG_DrawPic(x, y, 80, 40, cgs.media.JK2HUDSaberStyleDesann);
			break;
		default:;
		}
		return;
	}
	float value = ps->ammo[weaponData[cent->currentState.weapon].ammoIndex];

	if (value < 0) // No ammo
	{
		return;
	}

	//
	// ammo
	//
	if (cg.oldammo < value)
	{
		cg.oldAmmoTime = cg.time + 200;
	}

	cg.oldammo = value;

	// Firing or reloading?
	if (cg.predictedPlayerState.weaponstate == WEAPON_FIRING
		&& cg.predictedPlayerState.weaponTime > 100)
	{
		num_color_i = CT_LTGREY;
	}
	else
	{
		if (value > 0)
		{
			if (cg.oldAmmoTime > cg.time)
			{
				num_color_i = CT_YELLOW;
			}
			else
			{
				num_color_i = CT_HUD_ORANGE;
			}
		}
		else
		{
			num_color_i = CT_RED;
		}
	}

	cgi_R_SetColor(colorTable[num_color_i]);
	CG_DrawNumField(x + 29, y + 26, 3, value, 6, 12, NUM_FONT_SMALL, qfalse);

	const float inc = static_cast<float>(ammoData[weaponData[cent->currentState.weapon].ammoIndex].max) /
		MAX_DATAPADTICS;
	value = ps->ammo[weaponData[cent->currentState.weapon].ammoIndex];

	for (int i = MAX_DATAPADTICS - 1; i >= 0; i--)
	{
		if (value <= 0) // partial tic
		{
			memcpy(calc_color, colorTable[CT_BLACK], sizeof(vec4_t));
		}
		else if (value < inc) // partial tic
		{
			memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
			const float percent = value / inc;
			calc_color[0] *= percent;
			calc_color[1] *= percent;
			calc_color[2] *= percent;
		}
		else
		{
			memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
		}

		cgi_R_SetColor(calc_color);

		CG_DrawPic(x + JK2ammoTicPos[i].x,
			y + JK2ammoTicPos[i].y,
			JK2ammoTicPos[i].width,
			JK2ammoTicPos[i].height,
			JK2ammoTicPos[i].tic);

		value -= inc;
	}
}

/*
================
CG_DrawHealth
================
*/

static void CG_DrawCusHealth(const float hud_ratio)
{
	vec4_t calc_color = {};
	const playerState_t* ps = &cg.snap->ps;

	// Print all the tics of the health graphic
	// Look at the amount of health left and show only as much of the graphic as there is health.
	// Use alpha to fade out partial section of health
	const float inc = static_cast<float>(ps->stats[STAT_MAX_HEALTH]) / MAX_HUD_TICS;
	float curr_value = ps->stats[STAT_HEALTH];
	memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
	for (int i = MAX_HUD_TICS - 1; i >= 0; i--)
	{
		if (curr_value <= 0) // don't show tic
		{
			break;
		}
		if (curr_value < inc) // partial tic (alpha it out)
		{
			memcpy(calc_color, healthTics[i].color, sizeof(vec4_t));
			const float percent = curr_value / inc;
			calc_color[3] *= percent; // Fade it out
		}

		cgi_R_SetColor(calc_color);

		CG_DrawPic(
			healthTics[i].xPos - 3.3 * hud_ratio,
			healthTics[i].yPos + 3.5,
			healthTics[i].width * hud_ratio,
			healthTics[i].height,
			healthTics[i].background
		);

		curr_value -= inc;
	}

	if (cg.snap->ps.weapon == WP_SABER)
	{
		// Print force health amount
		cgi_R_SetColor(otherHUDBits[OHB_HEALTHAMOUNT].color);

		CG_DrawNumField(
			otherHUDBits[OHB_HEALTHAMOUNT].xPos - 3.3 * hud_ratio,
			otherHUDBits[OHB_HEALTHAMOUNT].yPos + 3.5,
			3,
			ps->stats[STAT_HEALTH],
			otherHUDBits[OHB_HEALTHAMOUNT].width * hud_ratio,
			otherHUDBits[OHB_HEALTHAMOUNT].height,
			NUM_FONT_SMALL,
			qfalse);
	}
	else
	{
		// Print force health amount
		cgi_R_SetColor(otherHUDBits[OHB_HEALTHAMOUNTALT].color);

		CG_DrawNumField(
			otherHUDBits[OHB_HEALTHAMOUNTALT].xPos - 3.3 * hud_ratio,
			otherHUDBits[OHB_HEALTHAMOUNTALT].yPos + 3.5,
			3,
			ps->stats[STAT_HEALTH],
			otherHUDBits[OHB_HEALTHAMOUNTALT].width * hud_ratio,
			otherHUDBits[OHB_HEALTHAMOUNTALT].height,
			NUM_FONT_SMALL,
			qfalse);
	}
}

/*
================
CG_DrawArmor

Draw the armor graphics (tics) and the armor numeric amount. Any tics that are partial will
be alphaed out.
================
*/

static void CG_Draw_JKA_Armor(const float hud_ratio)
{
	vec4_t calc_color = {};
	const playerState_t* ps = &cg.snap->ps;

	// Print all the tics of the armor graphic
	// Look at the amount of armor left and show only as much of the graphic as there is armor.
	// Use alpha to fade out partial section of armor
	// MAX_HEALTH is the same thing as max armor
	const float inc = static_cast<float>(ps->stats[STAT_MAX_HEALTH]) / MAX_HUD_TICS;
	float curr_value = ps->stats[STAT_ARMOR];

	memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
	for (int i = MAX_HUD_TICS - 1; i >= 0; i--)
	{
		if (curr_value <= 0) // don't show tic
		{
			break;
		}
		if (curr_value < inc) // partial tic (alpha it out)
		{
			memcpy(calc_color, armorTics[i].color, sizeof(vec4_t));
			const float percent = curr_value / inc;
			calc_color[3] *= percent;
		}

		cgi_R_SetColor(calc_color);

		if (i == MAX_HUD_TICS - 1 && curr_value < inc)
		{
			if (cg.HUDArmorFlag)
			{
				CG_DrawPic(
					armorTics[i].xPos - 3.4 * hud_ratio,
					armorTics[i].yPos + 3.5,
					armorTics[i].width * hud_ratio,
					armorTics[i].height,
					armorTics[i].background
				);
			}
		}
		else
		{
			CG_DrawPic(
				armorTics[i].xPos - 3.4 * hud_ratio,
				armorTics[i].yPos + 3.5,
				armorTics[i].width * hud_ratio,
				armorTics[i].height,
				armorTics[i].background
			);
		}

		curr_value -= inc;
	}

	if (cg.snap->ps.weapon == WP_SABER)
	{
		// Print armor amount
		cgi_R_SetColor(otherHUDBits[OHB_ARMORAMOUNT].color);

		CG_DrawNumField(
			otherHUDBits[OHB_ARMORAMOUNT].xPos - 3.4 * hud_ratio,
			otherHUDBits[OHB_ARMORAMOUNT].yPos + 23,
			3,
			ps->stats[STAT_ARMOR],
			otherHUDBits[OHB_ARMORAMOUNT].width * hud_ratio,
			otherHUDBits[OHB_ARMORAMOUNT].height,
			NUM_FONT_SMALL,
			qfalse);
	}
	else
	{
		// Print armor amount
		cgi_R_SetColor(otherHUDBits[OHB_ARMORAMOUNT].color);

		CG_DrawNumField(
			otherHUDBits[OHB_ARMORAMOUNT].xPos - 3.4 * hud_ratio,
			otherHUDBits[OHB_ARMORAMOUNT].yPos + 3.5,
			3,
			ps->stats[STAT_ARMOR],
			otherHUDBits[OHB_ARMORAMOUNT].width * hud_ratio,
			otherHUDBits[OHB_ARMORAMOUNT].height,
			NUM_FONT_SMALL,
			qfalse);
	}

	// If armor is low, flash a graphic to warn the player
	if (ps->stats[STAT_ARMOR]) // Is there armor? Draw the HUD Armor TIC
	{
		const float quarter_armor = ps->stats[STAT_MAX_HEALTH] / 4.0f;

		// Make tic flash if armor is at 25% of full armor
		if (ps->stats[STAT_ARMOR] < quarter_armor) // Do whatever the flash timer says
		{
			if (cg.HUDTickFlashTime < cg.time) // Flip at the same time
			{
				cg.HUDTickFlashTime = cg.time + 400;
				if (cg.HUDArmorFlag)
				{
					cg.HUDArmorFlag = qfalse;
				}
				else
				{
					cg.HUDArmorFlag = qtrue;
				}
			}
		}
		else
		{
			cg.HUDArmorFlag = qtrue;
		}
	}
	else // No armor? Don't show it.
	{
		cg.HUDArmorFlag = qfalse;
	}
}

static void CG_DrawJK2Armor(const centity_t* cent, const int x, const int y)
{
	vec4_t calc_color = {};

	const playerState_t* ps = &cg.snap->ps;

	//	Outer Armor circular
	memcpy(calc_color, colorTable[CT_HUD_GREEN], sizeof(vec4_t));

	const float hold = ps->stats[STAT_ARMOR] - ps->stats[STAT_MAX_HEALTH] / static_cast<float>(2);
	float armor_percent = static_cast<float>(hold) / (ps->stats[STAT_MAX_HEALTH] / static_cast<float>(2));
	if (armor_percent < 0)
	{
		armor_percent = 0;
	}
	calc_color[0] *= armor_percent;
	calc_color[1] *= armor_percent;
	calc_color[2] *= armor_percent;
	cgi_R_SetColor(calc_color);
	CG_DrawPic(x, y, 80, 80, cgs.media.JK2HUDArmor1);

	// Inner Armor circular
	if (armor_percent > 0)
	{
		armor_percent = 1;
	}
	else
	{
		armor_percent = static_cast<float>(ps->stats[STAT_ARMOR]) / (ps->stats[STAT_MAX_HEALTH] / static_cast<float>(2));
	}
	memcpy(calc_color, colorTable[CT_HUD_GREEN], sizeof(vec4_t));
	calc_color[0] *= armor_percent;
	calc_color[1] *= armor_percent;
	calc_color[2] *= armor_percent;
	cgi_R_SetColor(calc_color);
	CG_DrawPic(x, y, 80, 80, cgs.media.JK2HUDArmor2);

	cgi_R_SetColor(colorTable[CT_HUD_GREEN]);

	if (cent->currentState.weapon == WP_SABER)
	{
		CG_DrawNumField(x + 16 + 14, y + 40 + 16, 3, ps->stats[STAT_ARMOR], 4, 7, NUM_FONT_SMALL, qfalse);
	}
	else
	{
		CG_DrawNumField(x + 16 + 14, y + 40 + 14, 3, ps->stats[STAT_ARMOR], 6, 12, NUM_FONT_SMALL, qfalse);
	}
}

static void CG_DrawCusJK2Armor(const centity_t* cent, const int x, const int y)
{
	vec4_t calc_color = {};

	const playerState_t* ps = &cg.snap->ps;

	//	Outer Armor circular
	memcpy(calc_color, colorTable[CT_HUD_GREEN], sizeof(vec4_t));

	const float hold = ps->stats[STAT_ARMOR] - ps->stats[STAT_MAX_HEALTH] / static_cast<float>(2);
	float armor_percent = static_cast<float>(hold) / (ps->stats[STAT_MAX_HEALTH] / static_cast<float>(2));
	if (armor_percent < 0)
	{
		armor_percent = 0;
	}
	calc_color[0] *= armor_percent;
	calc_color[1] *= armor_percent;
	calc_color[2] *= armor_percent;
	cgi_R_SetColor(calc_color);
	CG_DrawPic(x + 2, y - 2, 80, 80, cgs.media.JK2HUDArmor1);

	// Inner Armor circular
	if (armor_percent > 0)
	{
		armor_percent = 1;
	}
	else
	{
		armor_percent = static_cast<float>(ps->stats[STAT_ARMOR]) / (ps->stats[STAT_MAX_HEALTH] / static_cast<float>(2));
	}
	memcpy(calc_color, colorTable[CT_HUD_GREEN], sizeof(vec4_t));
	calc_color[0] *= armor_percent;
	calc_color[1] *= armor_percent;
	calc_color[2] *= armor_percent;
	cgi_R_SetColor(calc_color);
	CG_DrawPic(x + 2, y - 2, 80, 80, cgs.media.JK2HUDArmor2);

	cgi_R_SetColor(colorTable[CT_HUD_GREEN]);

	if (cent->currentState.weapon == WP_SABER)
	{
		CG_DrawNumField(x + 31, y + 49, 3, ps->stats[STAT_ARMOR], 4, 8, NUM_FONT_SMALL, qfalse);
	}
	else
	{
		CG_DrawNumField(x + 31, y + 30, 3, ps->stats[STAT_ARMOR], 4, 8, NUM_FONT_SMALL, qfalse);
	}
}

static void CG_DrawJK2Health(const int x, const int y)
{
	vec4_t calc_color = {};

	const playerState_t* ps = &cg.snap->ps;

	memcpy(calc_color, colorTable[CT_HUD_RED], sizeof(vec4_t));
	const float health_percent = static_cast<float>(ps->stats[STAT_HEALTH]) / ps->stats[STAT_MAX_HEALTH];
	calc_color[0] *= health_percent;
	calc_color[1] *= health_percent;
	calc_color[2] *= health_percent;
	cgi_R_SetColor(calc_color);
	CG_DrawPic(x, y, 80, 80, cgs.media.JK2HUDHealth);

	// Draw the ticks
	if (cg.HUDHealthFlag)
	{
		cgi_R_SetColor(colorTable[CT_HUD_RED]);
		CG_DrawPic(x, y, 80, 80, cgs.media.JK2HUDHealthTic);
	}

	cgi_R_SetColor(colorTable[CT_HUD_RED]);

	CG_DrawNumField(x + 16, y + 40, 3, ps->stats[STAT_HEALTH], 6, 12, NUM_FONT_SMALL, qtrue);
}

static void CG_DrawJK2HealthSJE(const int x, const int y)
{
	vec4_t calc_color = {};

	const playerState_t* ps = &cg.snap->ps;

	memcpy(calc_color, colorTable[CT_HUD_RED], sizeof(vec4_t));
	const float health_percent = static_cast<float>(ps->stats[STAT_HEALTH]) / ps->stats[STAT_MAX_HEALTH];
	calc_color[0] *= health_percent;
	calc_color[1] *= health_percent;
	calc_color[2] *= health_percent;
	cgi_R_SetColor(calc_color);
	CG_DrawPic(x, y, 40, 40, cgs.media.JK2HUDHealth);

	// Draw the ticks
	if (cg.HUDHealthFlag)
	{
		cgi_R_SetColor(colorTable[CT_HUD_RED]);
		CG_DrawPic(x, y, 40, 40, cgs.media.JK2HUDHealthTic);
	}

	cgi_R_SetColor(colorTable[CT_HUD_RED]);

	CG_DrawNumField(x + 2, y + 26, 3, ps->stats[STAT_HEALTH], 4, 7, NUM_FONT_SMALL, qtrue);
}

static void CG_DrawJK2blockPoints(const int x, const int y)
{
	vec4_t calc_color = {};

	// Only draw block points for the real player
	if (cg.snap->ps.clientNum != 0)
	{
		return;
	}

	//	Outer block circular
	//==========================================================================================================//

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_PERFECTBLOCKING)
	{
		//blockingflag is on
		memcpy(calc_color, colorTable[CT_GREEN], sizeof(vec4_t));
	}
	else
	{
		memcpy(calc_color, colorTable[CT_MAGENTA], sizeof(vec4_t));
	}

	const float hold = cg.snap->ps.blockPoints - BLOCK_POINTS_MAX / 2.0f;
	float block_percent = static_cast<float>(hold) / (static_cast<float>(BLOCK_POINTS_MAX) / 2);

	// Make the hud flash by setting forceHUDTotalFlashTime above cg.time
	// Player-only block HUD flashing
	const qboolean playerFlashActive = (cg.blockHUDTotalFlashTime > cg.time) ? qtrue : qfalse;
	const qboolean playerLowBlock = (cg.snap->ps.blockPoints < BLOCKPOINTS_WARNING) ? qtrue : qfalse;

	// Only the player should trigger HUD flashing
	if (playerFlashActive == qtrue || playerLowBlock == qtrue)
	{
		if (cg.blockHUDNextFlashTime < cg.time)
		{
			cg.blockHUDNextFlashTime = cg.time + 400;
			//cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.overload);

			cg.blockHUDActive = (cg.blockHUDActive == qtrue) ? qfalse : qtrue;
		}
	}
	else
	{
		cg.blockHUDNextFlashTime = 0;
		cg.blockHUDActive = qtrue;
	}

	if (block_percent < 0)
	{
		block_percent = 0;
	}

	calc_color[0] *= block_percent;
	calc_color[1] *= block_percent;
	calc_color[2] *= block_percent;

	cgi_R_SetColor(calc_color);

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_PERFECTBLOCKING)
	{
		//blockingflag is on
		CG_DrawPic(x, y, 35, 35, cgs.media.HUDblockpointMB1);
	}
	else
	{
		CG_DrawPic(x, y, 35, 35, cgs.media.HUDblockpoint1);
	}

	// Inner block circular
	//==========================================================================================================//
	if (block_percent > 0)
	{
		block_percent = 1;
	}
	else
	{
		block_percent = static_cast<float>(cg.snap->ps.blockPoints) / (static_cast<float>(BLOCK_POINTS_MAX) / 2);
	}

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_PERFECTBLOCKING)
	{
		//blockingflag is on
		memcpy(calc_color, colorTable[CT_GREEN], sizeof(vec4_t));
	}
	else
	{
		memcpy(calc_color, colorTable[CT_MAGENTA], sizeof(vec4_t));
	}

	calc_color[0] *= block_percent;
	calc_color[1] *= block_percent;
	calc_color[2] *= block_percent;

	cgi_R_SetColor(calc_color);

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_PERFECTBLOCKING)
	{
		//blockingflag is on
		CG_DrawPic(x, y, 35, 35, cgs.media.HUDblockpointMB2);
	}
	else
	{
		CG_DrawPic(x, y, 35, 35, cgs.media.HUDblockpoint2);
	}

	// Print force health amount
	cgi_R_SetColor(otherHUDBits[OHB_JK2BLOCKAMOUNT].color);

	CG_DrawNumField(
		otherHUDBits[OHB_JK2BLOCKAMOUNT].xPos,
		otherHUDBits[OHB_JK2BLOCKAMOUNT].yPos,
		3,
		cg.snap->ps.blockPoints,
		otherHUDBits[OHB_JK2BLOCKAMOUNT].width,
		otherHUDBits[OHB_JK2BLOCKAMOUNT].height,
		NUM_FONT_SMALL,
		qfalse);
}

constexpr auto MAX_VHUD_SHIELD_TICS = 12;
constexpr auto MAX_VHUD_SPEED_TICS = 5;
constexpr auto MAX_VHUD_ARMOR_TICS = 5;
constexpr auto MAX_VHUD_AMMO_TICS = 5;

static void CG_DrawVehicleSheild(const Vehicle_t* p_veh)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	vec4_t color = {}, calc_color = {};
	qhandle_t background = 0;
	float curr_value = 0.0f, max_health = 0.0f;

	//riding some kind of living creature
	if (p_veh->m_pVehicleInfo->type == VH_ANIMAL || p_veh->m_pVehicleInfo->type == VH_FLIER)
	{
		max_health = 100.0f;
		curr_value = p_veh->m_pParentEntity->health;
	}
	else //normal vehicle
	{
		max_health = p_veh->m_pVehicleInfo->armor;
		curr_value = p_veh->m_iArmor;
	}

	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"shieldbackground",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	// Print all the tics of the shield graphic
	// Look at the amount of health left and show only as much of the graphic as there is health.
	// Use alpha to fade out partial section of health
	const float inc = max_health / MAX_VHUD_SHIELD_TICS;
	for (int i = 1; i <= MAX_VHUD_SHIELD_TICS; i++)
	{
		char item_name[64] = {};
		Com_sprintf(item_name, sizeof item_name, "shield_tic%d", i);

		if (!cgi_UI_GetMenuItemInfo(
			"swoopvehiclehud",
			item_name,
			&x_pos,
			&y_pos,
			&width,
			&height,
			color,
			&background))
		{
			continue;
		}

		memcpy(calc_color, color, sizeof(vec4_t));

		if (curr_value <= 0) // don't show tic
		{
			break;
		}
		if (curr_value < inc) // partial tic (alpha it out)
		{
			const float percent = curr_value / inc;
			calc_color[3] *= percent; // Fade it out
		}

		cgi_R_SetColor(calc_color);

		CG_DrawPic(x_pos, y_pos, width, height, background);

		curr_value -= inc;
	}
}

// The HUD.menu file has the graphic print with a negative height, so it will print from the bottom up.
static void CG_DrawVehicleTurboRecharge(const Vehicle_t* p_veh)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	qhandle_t background = 0;
	vec4_t color = {};

	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"turborecharge",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		float percent = 0.0f;
		const int diff = cg.time - p_veh->m_iTurboTime;

		// Calc max time

		if (diff > p_veh->m_pVehicleInfo->turboRecharge)
		{
			percent = 1.0f;
			cgi_R_SetColor(colorTable[CT_GREEN]);
		}
		else
		{
			percent = static_cast<float>(diff) / p_veh->m_pVehicleInfo->turboRecharge;
			if (percent < 0.0f)
			{
				percent = 0.0f;
			}
			cgi_R_SetColor(colorTable[CT_RED]);
		}

		height *= percent;

		CG_DrawPic(x_pos, y_pos, width, height, cgs.media.whiteShader); // Top
	}
}

static void CG_DrawVehicleSpeed(const Vehicle_t* p_veh, const char* ent_hud)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	qhandle_t background = 0;
	const gentity_t* parent = p_veh->m_pParentEntity;
	const playerState_t* parent_ps = &parent->client->ps;
	vec4_t color = {}, calc_color = {};

	if (cgi_UI_GetMenuItemInfo(
		ent_hud,
		"speedbackground",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	const float max_speed = p_veh->m_pVehicleInfo->speedMax;
	float curr_value = parent_ps->speed;

	// Print all the tics of the shield graphic
	// Look at the amount of health left and show only as much of the graphic as there is health.
	// Use alpha to fade out partial section of health
	const float inc = static_cast<float>(max_speed) / MAX_VHUD_SPEED_TICS;
	for (int i = 1; i <= MAX_VHUD_SPEED_TICS; i++)
	{
		char item_name[64] = {};
		Com_sprintf(item_name, sizeof item_name, "speed_tic%d", i);

		if (!cgi_UI_GetMenuItemInfo(
			ent_hud,
			item_name,
			&x_pos,
			&y_pos,
			&width,
			&height,
			color,
			&background))
		{
			continue;
		}

		if (level.time > p_veh->m_iTurboTime)
		{
			memcpy(calc_color, color, sizeof(vec4_t));
		}
		else // In turbo mode
		{
			if (cg.VHUDFlashTime < cg.time)
			{
				cg.VHUDFlashTime = cg.time + 400;
				if (cg.VHUDTurboFlag)
				{
					cg.VHUDTurboFlag = qfalse;
				}
				else
				{
					cg.VHUDTurboFlag = qtrue;
				}
			}

			if (cg.VHUDTurboFlag)
			{
				memcpy(calc_color, colorTable[CT_LTRED1], sizeof(vec4_t));
			}
			else
			{
				memcpy(calc_color, color, sizeof(vec4_t));
			}
		}

		if (curr_value <= 0) // don't show tic
		{
			break;
		}
		if (curr_value < inc) // partial tic (alpha it out)
		{
			const float percent = curr_value / inc;
			calc_color[3] *= percent; // Fade it out
		}

		cgi_R_SetColor(calc_color);

		CG_DrawPic(x_pos, y_pos, width, height, background);

		curr_value -= inc;
	}
}

static void CG_DrawVehicleArmor(const Vehicle_t* p_veh)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	qhandle_t background = 0;
	vec4_t color = {}, calc_color = {};

	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"armorbackground",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	const float max_armor = p_veh->m_iArmor;
	float curr_value = p_veh->m_pVehicleInfo->armor;

	// Print all the tics of the shield graphic
	// Look at the amount of health left and show only as much of the graphic as there is health.
	// Use alpha to fade out partial section of health
	const float inc = static_cast<float>(max_armor) / MAX_VHUD_ARMOR_TICS;
	for (int i = 1; i <= MAX_VHUD_ARMOR_TICS; i++)
	{
		char item_name[64] = {};
		Com_sprintf(item_name, sizeof item_name, "armor_tic%d", i);

		if (!cgi_UI_GetMenuItemInfo(
			"swoopvehiclehud",
			item_name,
			&x_pos,
			&y_pos,
			&width,
			&height,
			color,
			&background))
		{
			continue;
		}

		memcpy(calc_color, color, sizeof(vec4_t));

		if (curr_value <= 0) // don't show tic
		{
			break;
		}
		if (curr_value < inc) // partial tic (alpha it out)
		{
			const float percent = curr_value / inc;
			calc_color[3] *= percent; // Fade it out
		}

		cgi_R_SetColor(calc_color);

		CG_DrawPic(x_pos, y_pos, width, height, background);

		curr_value -= inc;
	}
}

// A weapon of the vehicle is out of ammo (EV_NOAMMO): its bar flashes red for half a second, as in MP.
int cg_vehicleAmmoWarning = 0;
int cg_vehicleAmmoWarningTime = 0;

// One ammo bar of the vehicle HUD: a background and its tics, for one of the two weapons.
static void CG_DrawVehicleAmmoBar(const Vehicle_t* p_veh, const int weapon_num, const char* background_item,
	const char* tic_item, const int num_tics)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	qhandle_t background = 0;
	vec4_t color = {}, calc_color = {};

	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		background_item,
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	const float max_ammo = p_veh->m_pVehicleInfo->weapon[weapon_num].ammoMax;
	float curr_value = p_veh->weaponStatus[weapon_num].ammo;
	const float inc = static_cast<float>(max_ammo) / MAX_VHUD_AMMO_TICS;
	for (int i = 1; i <= num_tics; i++)
	{
		char item_name[64] = {};
		Com_sprintf(item_name, sizeof item_name, "%s%d", tic_item, i);

		if (!cgi_UI_GetMenuItemInfo(
			"swoopvehiclehud",
			item_name,
			&x_pos,
			&y_pos,
			&width,
			&height,
			color,
			&background))
		{
			continue;
		}

		if (cg_vehicleAmmoWarningTime > cg.time && cg_vehicleAmmoWarning == weapon_num)
		{
			memcpy(calc_color, colorTable[CT_RED], sizeof(vec4_t));
			calc_color[3] = sin(cg.time * 0.005) * 0.5f + 0.5f;
		}
		else
		{
			memcpy(calc_color, color, sizeof(vec4_t));

			if (curr_value <= 0) // don't show tic
			{
				break;
			}
			if (curr_value < inc) // partial tic (alpha it out)
			{
				const float percent = curr_value / inc;
				calc_color[3] *= percent; // Fade it out
			}
		}

		cgi_R_SetColor(calc_color);
		CG_DrawPic(x_pos, y_pos, width, height, background);

		curr_value -= inc;
	}
}

// The ammo of the vehicle, as MP draws it: one bar for a vehicle with one weapon, an upper and a lower one for two.
static void CG_DrawVehicleAmmo(const Vehicle_t* p_veh)
{
	if (p_veh->m_pVehicleInfo->weapon[0].ID && p_veh->m_pVehicleInfo->weapon[1].ID)
	{
		//(MP draws one tic less on these two bars than the menu has; kept, so that both look alike)
		CG_DrawVehicleAmmoBar(p_veh, 0, "ammoupperbackground", "ammoupper_tic", MAX_VHUD_AMMO_TICS - 1);
		CG_DrawVehicleAmmoBar(p_veh, 1, "ammolowerbackground", "ammolower_tic", MAX_VHUD_AMMO_TICS - 1);
	}
	else if (p_veh->m_pVehicleInfo->weapon[0].ID)
	{
		CG_DrawVehicleAmmoBar(p_veh, 0, "ammobackground", "ammo_tic", MAX_VHUD_AMMO_TICS);
	}
}

// The "weapons linked" light of the vehicle HUD.
static void CG_DrawVehicleWeaponsLinked(const Vehicle_t* p_veh)
{
	static qboolean cg_drawLink = qfalse;
	auto draw_link = static_cast<qboolean>(p_veh->m_pVehicleInfo->weapon[0].linkable == 2
		|| p_veh->m_pVehicleInfo->weapon[1].linkable == 2 //weapon is always linked
		|| p_veh->weaponStatus[0].linked || p_veh->weaponStatus[1].linked);

	if (cg_drawLink != draw_link)
	{
		//state changed, play sound
		cg_drawLink = draw_link;
		cgi_S_StartSound(nullptr, cg.snap->ps.clientNum, CHAN_LOCAL,
			cgi_S_RegisterSound("sound/vehicles/common/linkweaps.wav"));
	}

	if (draw_link)
	{
		int x_pos = 0, y_pos = 0, width = 0, height = 0;
		qhandle_t background = 0;
		vec4_t color = {};

		if (cgi_UI_GetMenuItemInfo("swoopvehiclehud", "weaponslinked", &x_pos, &y_pos, &width, &height, color,
			&background))
		{
			cgi_R_SetColor(colorTable[CT_CYAN]);
			CG_DrawPic(x_pos, y_pos, width, height, cgs.media.whiteShader);
		}
	}
}

/*
The ship's damage indicator, as in MP: a ring with the ship in four parts (green, yellow, red, grey as each part is hit)
and its shields over it. One for the ship the player flies ("vehicledamagehud") and one for the ship under his crosshair
("enemyvehicledamagehud").
*/
enum
{
	VEH_DAMAGE_FRONT = 0,
	VEH_DAMAGE_BACK,
	VEH_DAMAGE_LEFT,
	VEH_DAMAGE_RIGHT,
};

struct veh_damage_t
{
	const char* itemName;
	short heavyDamage;
	short lightDamage;
};

static const veh_damage_t vehDamageData[4] =
{
	{ "vehicle_front", SHIPSURF_DAMAGE_FRONT_HEAVY, SHIPSURF_DAMAGE_FRONT_LIGHT },
	{ "vehicle_back", SHIPSURF_DAMAGE_BACK_HEAVY, SHIPSURF_DAMAGE_BACK_LIGHT },
	{ "vehicle_left", SHIPSURF_DAMAGE_LEFT_HEAVY, SHIPSURF_DAMAGE_LEFT_LIGHT },
	{ "vehicle_right", SHIPSURF_DAMAGE_RIGHT_HEAVY, SHIPSURF_DAMAGE_RIGHT_LIGHT },
};

// A HUD image of a vehicle. The game reads the .veh file and cannot register shaders, so it keeps the name.
static qhandle_t CG_VehicleHudShader(const char* shader_name)
{
	if (!shader_name || !shader_name[0])
	{
		return 0;
	}
	return cgi_R_RegisterShaderNoMip(shader_name);
}

// Draw health graphic for given part of vehicle
static void CG_DrawVehicleDamage(const Vehicle_t* p_veh, const int broken_limbs, const char* menu_name, const float alpha,
	const int index)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	vec4_t color = {};
	qhandle_t background = 0;

	if (!cgi_UI_GetMenuItemInfo(menu_name, vehDamageData[index].itemName, &x_pos, &y_pos, &width, &height, color,
		&background))
	{
		return;
	}

	int color_i = 0;
	if (broken_limbs & 1 << vehDamageData[index].heavyDamage)
	{
		color_i = CT_RED;
		if (broken_limbs & 1 << vehDamageData[index].lightDamage)
		{
			color_i = CT_DKGREY;
		}
	}
	else if (broken_limbs & 1 << vehDamageData[index].lightDamage)
	{
		color_i = CT_YELLOW;
	}
	else
	{
		color_i = CT_GREEN;
	}

	VectorCopy4(colorTable[color_i], color);
	color[3] = alpha;
	cgi_R_SetColor(color);

	const char* graphic = nullptr;
	switch (index)
	{
	case VEH_DAMAGE_FRONT:
		graphic = p_veh->m_pVehicleInfo->iconFront;
		break;
	case VEH_DAMAGE_BACK:
		graphic = p_veh->m_pVehicleInfo->iconBack;
		break;
	case VEH_DAMAGE_LEFT:
		graphic = p_veh->m_pVehicleInfo->iconLeft;
		break;
	case VEH_DAMAGE_RIGHT:
		graphic = p_veh->m_pVehicleInfo->iconRight;
		break;
	default:;
	}

	const qhandle_t graphic_handle = CG_VehicleHudShader(graphic);
	if (graphic_handle)
	{
		CG_DrawPic(x_pos, y_pos, width, height, graphic_handle);
	}
}

// Used on both damage indicators :  player vehicle and the vehicle the player is locked on
static void CG_DrawVehicleDamageHUD(const Vehicle_t* p_veh, const float perc_shields, const char* menu_name,
	const float alpha)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	vec4_t item_color = {}, color = { 0.0f, 0.0f, 0.0f, 1.0f };
	qhandle_t background = 0;
	const gentity_t* veh = p_veh->m_pParentEntity;

	if (!veh || !veh->client)
	{
		return;
	}
	const int broken_limbs = veh->client->ps.brokenLimbs;

	qhandle_t shader = CG_VehicleHudShader(p_veh->m_pVehicleInfo->dmgIndicBackground);
	if (shader && cgi_UI_GetMenuItemInfo(menu_name, "background", &x_pos, &y_pos, &width, &height, item_color,
		&background))
	{
		const centity_t* veh_cent = &cg_entities[veh->s.number];
		if (veh_cent->damageTime > cg.time)
		{
			//ship shields currently taking damage
			float perc = 1.0f - (veh_cent->damageTime - cg.time) / 2000.0f/*MIN_SHIELD_TIME*/;
			if (perc < 0.0f)
			{
				perc = 0.0f;
			}
			else if (perc > 1.0f)
			{
				perc = 1.0f;
			}
			color[0] = item_color[0]; //flash red
			color[1] = item_color[1] * perc; //fade other colors back in over time
			color[2] = item_color[2] * perc; //fade other colors back in over time
			color[3] = item_color[3] * alpha;
		}
		else
		{
			VectorCopy4(item_color, color);
			color[3] *= alpha;
		}
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, shader);
	}

	shader = CG_VehicleHudShader(p_veh->m_pVehicleInfo->dmgIndicFrame);
	if (shader && cgi_UI_GetMenuItemInfo(menu_name, "outer_frame", &x_pos, &y_pos, &width, &height, item_color,
		&background))
	{
		item_color[3] *= alpha;
		cgi_R_SetColor(item_color);
		CG_DrawPic(x_pos, y_pos, width, height, shader);
	}

	shader = CG_VehicleHudShader(p_veh->m_pVehicleInfo->dmgIndicShield);
	if (shader && cgi_UI_GetMenuItemInfo(menu_name, "shields", &x_pos, &y_pos, &width, &height, item_color,
		&background))
	{
		VectorCopy4(colorTable[CT_HUD_GREEN], color);
		color[3] = perc_shields * alpha;
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, shader);
	}

	//FIXME: when ship explodes, either stop drawing ship or draw all parts black
	CG_DrawVehicleDamage(p_veh, broken_limbs, menu_name, alpha, VEH_DAMAGE_FRONT);
	CG_DrawVehicleDamage(p_veh, broken_limbs, menu_name, alpha, VEH_DAMAGE_BACK);
	CG_DrawVehicleDamage(p_veh, broken_limbs, menu_name, alpha, VEH_DAMAGE_LEFT);
	CG_DrawVehicleDamage(p_veh, broken_limbs, menu_name, alpha, VEH_DAMAGE_RIGHT);

	cgi_R_SetColor(nullptr);
}

// How full a ship's shields are, 0 to 1.
static float CG_VehicleShieldFraction(const Vehicle_t* p_veh)
{
	if (p_veh->m_pVehicleInfo->shields <= 0)
	{
		return 0.0f;
	}
	const float perc = static_cast<float>(p_veh->m_iShields) / static_cast<float>(p_veh->m_pVehicleInfo->shields);
	return perc < 0.0f ? 0.0f : perc > 1.0f ? 1.0f : perc;
}

static int cg_targVeh = ENTITYNUM_NONE;
static int cg_targVehLastTime = 0;

// The ship the player has targeted: the one his missile is locked on, or the one under (or lately under) his crosshair.
static const Vehicle_t* CG_CheckTargetVehicle(const Vehicle_t* my_veh, float* alpha)
{
	int target_num = ENTITYNUM_NONE;

	*alpha = 1.0f;

	if (g_rocketLockEntNum > 0 && g_rocketLockEntNum < ENTITYNUM_WORLD)
	{
		target_num = g_rocketLockEntNum;
	}
	else if (g_crosshairEntNum > 0 && g_crosshairEntNum < ENTITYNUM_WORLD)
	{
		target_num = g_crosshairEntNum;
	}

	if (target_num < ENTITYNUM_WORLD)
	{
		const gentity_t* target = &g_entities[target_num];
		if (target->inuse && target->client && !target->m_pVehicle && target->s.m_iVehicleNum)
		{
			//someone in a vehicle
			target_num = target->s.m_iVehicleNum;
			target = &g_entities[target_num];
		}
		if (target->inuse && target->client && target->health > 0
			&& target->m_pVehicle && target->m_pVehicle != my_veh
			&& target->m_pVehicle->m_pVehicleInfo
			&& target->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
		{
			//it's a ship
			cg_targVeh = target_num;
			cg_targVehLastTime = cg.time;
			return target->m_pVehicle;
		}
	}

	if (cg_targVehLastTime && cg_targVeh < ENTITYNUM_WORLD
		&& cg.time >= cg_targVehLastTime && cg.time - cg_targVehLastTime < 3000)
	{
		const gentity_t* target = &g_entities[cg_targVeh];
		if (target->inuse && target->client && target->m_pVehicle && target->m_pVehicle != my_veh
			&& target->m_pVehicle->m_pVehicleInfo)
		{
			//stay at full alpha for 1 sec after lose them from crosshair, then fade out over 2 secs
			if (cg.time - cg_targVehLastTime >= 1000)
			{
				*alpha = 1.0f - (cg.time - cg_targVehLastTime - 1000) / 2000.0f;
			}
			return target->m_pVehicle;
		}
	}
	cg_targVeh = ENTITYNUM_NONE;
	cg_targVehLastTime = 0;
	return nullptr;
}

static void CG_DrawVehicleHud(const Vehicle_t* p_veh)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	vec4_t color = {};
	qhandle_t background = 0;

	CG_DrawVehicleTurboRecharge(p_veh);
	CG_DrawVehicleWeaponsLinked(p_veh);

	// Draw frame
	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"leftframe",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"rightframe",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	CG_DrawVehicleSheild(p_veh);

	CG_DrawVehicleSpeed(p_veh, "swoopvehiclehud");

	CG_DrawVehicleArmor(p_veh);

	CG_DrawVehicleAmmo(p_veh);

	// If he's hidden, he must be in a ship
	if (p_veh->m_pVehicleInfo->hideRider)
	{
		float alpha = 0.0f;

		CG_DrawVehicleDamageHUD(p_veh, CG_VehicleShieldFraction(p_veh), "vehicledamagehud", 1.0f);

		// Has he targeted an enemy?
		const Vehicle_t* target_veh = CG_CheckTargetVehicle(p_veh, &alpha);
		if (target_veh)
		{
			CG_DrawVehicleDamageHUD(target_veh, CG_VehicleShieldFraction(target_veh), "enemyvehicledamagehud", alpha);
		}
	}
}

static void CG_DrawTauntaunHud(const Vehicle_t* p_veh)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	vec4_t color = {};
	qhandle_t background = 0;

	CG_DrawVehicleTurboRecharge(p_veh);

	// Draw frame
	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"leftframe",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"rightframe",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	CG_DrawVehicleSheild(p_veh);

	CG_DrawVehicleSpeed(p_veh, "tauntaunhud");
}

static void CG_DrawEmplacedGunHealth(const centity_t* cent)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0, health = 0;
	vec4_t color = {}, calc_color = {};
	qhandle_t background = 0;

	if (cent->gent && cent->gent->owner)
	{
		if (cent->gent->owner->flags & FL_GODMODE)
		{
			// chair is in godmode, so render the health of the player instead
			health = cent->gent->health;
		}
		else
		{
			// render the chair health
			health = cent->gent->owner->health;
		}
	}
	else
	{
		return;
	}
	//riding some kind of living creature
	const float max_health = static_cast<float>(cent->gent->max_health);
	float curr_value = health;

	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"shieldbackground",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	// Print all the tics of the shield graphic
	// Look at the amount of health left and show only as much of the graphic as there is health.
	// Use alpha to fade out partial section of health
	const float inc = static_cast<float>(max_health) / MAX_VHUD_SHIELD_TICS;
	for (int i = 1; i <= MAX_VHUD_SHIELD_TICS; i++)
	{
		char item_name[64] = {};
		Com_sprintf(item_name, sizeof item_name, "shield_tic%d", i);

		if (!cgi_UI_GetMenuItemInfo(
			"swoopvehiclehud",
			item_name,
			&x_pos,
			&y_pos,
			&width,
			&height,
			color,
			&background))
		{
			continue;
		}

		memcpy(calc_color, color, sizeof(vec4_t));

		if (curr_value <= 0) // don't show tic
		{
			break;
		}
		if (curr_value < inc) // partial tic (alpha it out)
		{
			const float percent = curr_value / inc;
			calc_color[3] *= percent; // Fade it out
		}

		cgi_R_SetColor(calc_color);

		CG_DrawPic(x_pos, y_pos, width, height, background);

		curr_value -= inc;
	}
}

static void CG_DrawEmplacedGunHud(const centity_t* cent)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	vec4_t color = {};
	qhandle_t background = 0;

	// Draw frame
	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"leftframe",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"rightframe",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	CG_DrawEmplacedGunHealth(cent);
}

static void CG_DrawItemHealth(float curr_value, const float maxHealth)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	vec4_t color = {}, calc_color = {};
	qhandle_t background = 0;

	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"shieldbackground",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	// Print all the tics of the shield graphic
	// Look at the amount of health left and show only as much of the graphic as there is health.
	// Use alpha to fade out partial section of health
	const float inc = maxHealth / MAX_VHUD_SHIELD_TICS;
	for (int i = 1; i <= MAX_VHUD_SHIELD_TICS; i++)
	{
		char item_name[64] = {};
		Com_sprintf(item_name, sizeof item_name, "shield_tic%d", i);

		if (!cgi_UI_GetMenuItemInfo(
			"swoopvehiclehud",
			item_name,
			&x_pos,
			&y_pos,
			&width,
			&height,
			color,
			&background))
		{
			continue;
		}

		memcpy(calc_color, color, sizeof(vec4_t));

		if (curr_value <= 0) // don't show tic
		{
			break;
		}
		if (curr_value < inc) // partial tic (alpha it out)
		{
			const float percent = curr_value / inc;
			calc_color[3] *= percent; // Fade it out
		}

		cgi_R_SetColor(calc_color);

		CG_DrawPic(x_pos, y_pos, width, height, background);

		curr_value -= inc;
	}
}

static void CG_DrawPanelTurretHud()
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	vec4_t color = {};
	qhandle_t background = 0;

	// Draw frame
	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"leftframe",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"rightframe",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	CG_DrawItemHealth(
		g_entities[cg.snap->ps.viewEntity].health,
		static_cast<float>(g_entities[cg.snap->ps.viewEntity].max_health)
	);
}

static void CG_DrawATSTHud()
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	vec4_t color = {};
	qhandle_t background = 0;
	float health = 0.0f;

	if (!cg.snap
		|| !g_entities[cg.snap->ps.viewEntity].activator)
	{
		return;
	}

	// Draw frame
	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"leftframe",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"rightframe",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	// we just calc the display value from the sum of health and armor
	if (g_entities[cg.snap->ps.viewEntity].activator)
		// ensure we can look back to the atst_drivable to get the max health
	{
		health = g_entities[cg.snap->ps.viewEntity].health + g_entities[cg.snap->ps.viewEntity].client->ps.stats[
			STAT_ARMOR];
	}
	else
	{
		health = g_entities[cg.snap->ps.viewEntity].health + g_entities[cg.snap->ps.viewEntity].client->ps.stats[
			STAT_ARMOR];
	}

	// SJE: activator can be NULL here (the else branch above handles it) - fall back to the view entity's own max
	CG_DrawItemHealth(health, g_entities[cg.snap->ps.viewEntity].activator
		? g_entities[cg.snap->ps.viewEntity].activator->max_health
		: g_entities[cg.snap->ps.viewEntity].max_health);

	if (cgi_UI_GetMenuItemInfo(
		"atsthud",
		"background",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);

		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	if (cgi_UI_GetMenuItemInfo(
		"atsthud",
		"outer_frame",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	if (cgi_UI_GetMenuItemInfo(
		"atsthud",
		"left_pic",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);

		CG_DrawPic(x_pos, y_pos, width, height, background);
	}
}

//-----------------------------------------------------
static qboolean CG_DrawCustomHealthHud(const centity_t* cent)
{
	Vehicle_t* p_veh = nullptr;

	// In a Weapon?
	if (cent->currentState.eFlags & EF_LOCKED_TO_WEAPON)
	{
		CG_DrawEmplacedGunHud(cent);
		return qfalse; // drew this hud, so don't draw the player one
	}
	// In an ATST
	if (cent->currentState.eFlags & EF_IN_ATST)
	{
		CG_DrawATSTHud();
		return qfalse; // drew this hud, so don't draw the player one
	}
	// In a vehicle
	if ((p_veh = G_IsRidingVehicle(cent->gent)) != nullptr)
	{
		//riding some kind of living creature
		if (p_veh->m_pVehicleInfo->type == VH_ANIMAL)
		{
			CG_DrawTauntaunHud(p_veh);
		}
		else
		{
			CG_DrawVehicleHud(p_veh);
		}
		return qtrue; // draw this hud AND the player one
	}
	// Other?
	if (cg.snap->ps.viewEntity && g_entities[cg.snap->ps.viewEntity].dflags & DAMAGE_CUSTOM_HUD)
	{
		CG_DrawPanelTurretHud();
		return qfalse; // drew this hud, so don't draw the player one
	}

	return qtrue;
}

//--------------------------------------
static void CG_DrawBatteryCharge()
{
	if (cg.batteryChargeTime > cg.time)
	{
		vec4_t color{};

		// FIXME: drawing it here will overwrite zoom masks...find a better place
		if (cg.batteryChargeTime < cg.time + 1000)
		{
			// fading out for the last second
			color[0] = color[1] = color[2] = 1.0f;
			color[3] = (cg.batteryChargeTime - cg.time) / 1000.0f;
		}
		else
		{
			// draw full
			color[0] = color[1] = color[2] = color[3] = 1.0f;
		}

		cgi_R_SetColor(color);

		// batteries were just charged
		CG_DrawPic(605, 295, 24, 32, cgs.media.batteryChargeShader);
	}
}

#define SimpleHud_DrawString( x, y, str, color ) cgi_R_Font_DrawString( x, y, str, color, (int)0x80000000 | cgs.media.qhFontSmall, -1, 1.0f )

static void CG_DrawSimpleSaberStyle(const centity_t* cent)
{
	uint32_t calc_color = 0;
	char num[16] = { 0 }; // room for "BLASTER 20" (SS_BLASTER)
	int weap_x = 16;

	if (!cent->currentState.weapon) // We don't have a weapon right now
	{
		return;
	}

	if (cent->currentState.weapon != WP_SABER || !cent->gent)
	{
		return;
	}

	if (!cg.saberAnimLevelPending && cent->gent && cent->gent->client)
	{
		//uninitialized after a loadgame, cheat across and get it
		cg.saberAnimLevelPending = cent->gent->client->ps.saberAnimLevel;
	}

	switch (cg.saberAnimLevelPending)
	{
	default:
	case SS_FAST:
		Com_sprintf(num, sizeof num, "FAST");
		calc_color = CT_ICON_BLUE;
		weap_x = 0;
		break;
	case SS_MEDIUM:
		Com_sprintf(num, sizeof num, "MEDIUM");
		calc_color = CT_YELLOW;
		break;
	case SS_STRONG:
		Com_sprintf(num, sizeof num, "STRONG");
		calc_color = CT_HUD_RED;
		break;
	case SS_DESANN:
		Com_sprintf(num, sizeof num, "DESANN");
		calc_color = CT_HUD_RED;
		break;
	case SS_BLASTER: // SS_BLASTER (2026-10-14): style name + pistol clip, pink placeholder colour
		Com_sprintf(num, sizeof num, "BLASTER %d",
			SABERBLASTER_CLIP_SIZE - cg.snap->ps.ammo[SABERBLASTER_CLIP_SLOT]);
		calc_color = CT_LTPINK;
		weap_x = 60; // the longer text starts further left, or it runs off the screen
		break;
	case SS_TAVION:
		Com_sprintf(num, sizeof num, "TAVION");
		calc_color = CT_ICON_BLUE;
		break;
	case SS_DUAL:
		Com_sprintf(num, sizeof num, "AKIMBO");
		calc_color = CT_HUD_ORANGE;
		break;
	case SS_STAFF:
		Com_sprintf(num, sizeof num, "STAFF");
		calc_color = CT_HUD_ORANGE;
		break;
	}

	SimpleHud_DrawString(SCREEN_WIDTH - cgs.widthRatioCoef * (weap_x + 16 + 32), SCREEN_HEIGHT - 80 + 40, num,
		colorTable[calc_color]);
}

static void CG_DrawSimpleAmmo(const centity_t* cent)
{
	uint32_t calc_color = 0;
	char num[16] = { 0 };

	if (!cent->currentState.weapon) // We don't have a weapon right now
	{
		return;
	}

	const playerState_t* ps = &cg.snap->ps;

	const int curr_value = ps->ammo[weaponData[cent->currentState.weapon].ammoIndex];

	// No ammo
	if (curr_value < 0 || weaponData[cent->currentState.weapon].energyPerShot == 0 && weaponData[cent->currentState.
		weapon].altEnergyPerShot == 0)
	{
		SimpleHud_DrawString(SCREEN_WIDTH - cgs.widthRatioCoef * (16 + 32), SCREEN_HEIGHT - 80 + 40, "--",
			colorTable[CT_HUD_ORANGE]);
		return;
	}

	//
	// ammo
	//
	if (cg.oldammo < curr_value)
	{
		cg.oldAmmoTime = cg.time + 200;
	}

	cg.oldammo = curr_value;

	// Determine the color of the numeric field

	// Firing or reloading?
	if (cg.predictedPlayerState.weaponstate == WEAPON_FIRING
		&& cg.predictedPlayerState.weaponTime > 100)
	{
		calc_color = CT_LTGREY;
	}
	else
	{
		if (curr_value > 0)
		{
			if (cg.oldAmmoTime > cg.time)
			{
				calc_color = CT_YELLOW;
			}
			else
			{
				calc_color = CT_HUD_ORANGE;
			}
		}
		else
		{
			calc_color = CT_RED;
		}
	}

	Com_sprintf(num, sizeof num, "%i", curr_value);

	SimpleHud_DrawString(SCREEN_WIDTH - cgs.widthRatioCoef * (16 + 32), SCREEN_HEIGHT - 80 + 40, num,
		colorTable[calc_color]);
}

static void CG_DrawSimpleForcePower(const centity_t* cent)
{
	char num[16] = { 0 };
	qboolean flash = qfalse;

	if (!cent->gent || !cent->gent->client->ps.forcePowersKnown)
	{
		return;
	}

	// Only draw block points for the real player (SP)
	if (cent->currentState.number != 0)
	{
		return;
	}

	// Make the hud flash by setting forceHUDTotalFlashTime above cg.time
	const qboolean playerFatigued = ((cg.snap->ps.userInt3 & (1 << FLAG_FATIGUED)) ? qtrue : qfalse);
	const qboolean playerFlashActive = (cg.forceHUDTotalFlashTime > cg.time) ? qtrue : qfalse;

	// Make the HUD flash ONLY for the player
	if (playerFlashActive == qtrue || playerFatigued == qtrue)
	{
		flash = qtrue;

		if (cg.forceHUDNextFlashTime < cg.time)
		{
			cg.forceHUDNextFlashTime = cg.time + 400;
			//cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.noforceSound);

			cg.forceHUDActive = (cg.forceHUDActive == qtrue) ? qfalse : qtrue;
		}
	}
	else
	{
		// Reset HUD flash state
		cg.forceHUDNextFlashTime = 0;
		cg.forceHUDActive = qtrue;
	}

	// Determine the color of the numeric field
	const uint32_t calc_color = flash ? CT_RED : CT_ICON_BLUE;

	Com_sprintf(num, sizeof num, "%i", cent->gent->client->ps.forcePower);

	SimpleHud_DrawString(SCREEN_WIDTH - cgs.widthRatioCoef * (16 + 32), SCREEN_HEIGHT - 80 + 40 + 14, num, colorTable[calc_color]);
}

/*
================
CG_DrawHUD
================
*/
extern void WorkshopDrawClientsideInformation();

static void CG_DrawHUDJK2LeftFrame1(const int x, const int y)
{
	// Inner gray wire frame
	cgi_R_SetColor(hudTintColor);
	CG_DrawPic(x, y, 80, 80, cgs.media.JK2HUDInnerLeft);
}

static void CG_DrawHUDJK2LeftFrame2(const int x, const int y)
{
	// Inner gray wire frame
	cgi_R_SetColor(colorTable[CT_WHITE]);
	CG_DrawPic(x, y, 80, 80, cgs.media.JK2HUDLeftFrame); // Metal frame
}

static void CG_DrawHUDJK2RightFrame1(const int x, const int y)
{
	cgi_R_SetColor(hudTintColor);
	// Inner gray wire frame
	CG_DrawPic(x, y, 80, 80, cgs.media.JK2HUDInnerRight);
}

static void CG_DrawHUDJK2RightFrame2(const int x, const int y)
{
	cgi_R_SetColor(colorTable[CT_WHITE]);
	CG_DrawPic(x, y, 80, 80, cgs.media.JK2HUDRightFrame); // Metal frame
}

/*
===============
CG_DrawSaberBlasterClip

SS_BLASTER (Jace 2026-10-29): the blaster style's pistol clip as Jedi Survivor's blaster stance meter - a capsule on the
left of the screen, above the left HUD, ten cells (two shots each: lit, half lit for the last shot of a cell, dark when
spent; the shots left count down from the top) and the bryar icon below them. The frame pulses red with the clip empty
(reload). Only while the style is in use. Art: gfx/hud/saberblaster_frame / _cell (Claude_Edits pk3); without it,
plain boxes.
===============
*/
#define SABERBLASTER_HUD_CELLS	(SABERBLASTER_CLIP_SIZE / 2)
extern qboolean WP_SaberBlasterChargeState(gentity_t* ent, vec3_t muzzle, float* frac, int* cost); // game/wp_saber.cpp
static void CG_DrawSaberBlasterClip(const centity_t* cent)
{
	if (!cent || !cent->gent || !cent->gent->client || cent->currentState.weapon != WP_SABER
		|| cent->gent->client->ps.saberAnimLevel != SS_BLASTER
		|| !cent->gent->client->ps.SaberActive()) // saber off = pistol holstered, no meter (Jace 2026-10-29)
	{
		return;
	}
	int left = SABERBLASTER_CLIP_SIZE - cent->gent->client->ps.ammo[SABERBLASTER_CLIP_SLOT];
	if (left < 0)
	{
		left = 0;
	}
	else if (left > SABERBLASTER_CLIP_SIZE)
	{
		left = SABERBLASTER_CLIP_SIZE;
	}
	const qhandle_t frame = cgi_R_RegisterShaderNoMip("gfx/hud/saberblaster_frame");
	const qhandle_t cell = cgi_R_RegisterShaderNoMip("gfx/hud/saberblaster_cell");
	CG_RegisterWeapon(WP_BRYAR_PISTOL);
	const qhandle_t icon = cg_weapons[WP_BRYAR_PISTOL].weaponIcon;
	const float hr = cg_hudRatio.integer ? cgs.widthRatioCoef : 1.0f;
	const float x = 8.0f * hr, w = 20.0f * hr, y = 254.0f, h = 136.0f;
	const float cellsTop = y + 8.0f, cellsBottom = y + h - 30.0f;
	const float cellH = (cellsBottom - cellsTop) / static_cast<float>(SABERBLASTER_HUD_CELLS);
	vec4_t frameColor = { 1.0f, 1.0f, 1.0f, 0.9f };
	static vec4_t frameBack = { 0.05f, 0.07f, 0.1f, 0.65f };
	static vec4_t lit = { 0.25f, 0.65f, 1.0f, 1.0f };
	static vec4_t half = { 0.25f, 0.65f, 1.0f, 0.45f };
	static vec4_t spent = { 0.35f, 0.35f, 0.38f, 0.55f };
	vec4_t chargeColor = { 1.0f, 0.55f, 0.15f, 1.0f };
	// the charged shot (2026-10-31): while it charges, the shots it will cost (1 + its level) glow orange at the top
	int keep = left, cost = 0;
	float charge = 0.0f;

	if (WP_SaberBlasterChargeState(cent->gent, nullptr, &charge, &cost))
	{
		keep = left - cost;
		chargeColor[3] = charge >= 1.0f ? 1.0f : 0.6f + 0.4f * sinf(static_cast<float>(cg.time) * 0.02f);
	}

	if (left <= 0)
	{
		// empty: reload (the frame pulses red)
		const float pulse = 0.5f + 0.5f * sinf(static_cast<float>(cg.time) * 0.008f);
		frameColor[1] = frameColor[2] = 0.3f + 0.3f * pulse;
		frameColor[3] = 0.95f;
	}
	if (frame)
	{
		cgi_R_SetColor(frameColor);
		CG_DrawPic(x, y, w, h, frame);
	}
	else
	{
		CG_FillRect(x, y, w, h, frameBack);
	}
	for (int i = 0; i < SABERBLASTER_HUD_CELLS; i++)
	{
		// cell 0 at the bottom: the shots left are the lit cells from the bottom up
		const int shots = left - 2 * i;
		const float* color = shots >= 2 ? lit : shots == 1 ? half : spent;
		if (shots >= 1 && 2 * i + 2 > keep)
		{
			color = chargeColor; // a shot of this cell goes into the charged shot
		}
		const float cy = cellsBottom - static_cast<float>(i + 1) * cellH + 1.0f;
		if (cell)
		{
			cgi_R_SetColor(color);
			CG_DrawPic(x + 4.0f * hr, cy, w - 8.0f * hr, cellH - 2.0f, cell);
		}
		else
		{
			CG_FillRect(x + 4.0f * hr, cy, w - 8.0f * hr, cellH - 2.0f, color);
		}
	}
	cgi_R_SetColor(nullptr);
	if (icon)
	{
		CG_DrawPic(x + (w - 14.0f * hr) * 0.5f, y + h - 24.0f, 14.0f * hr, 14.0f, icon);
	}
}

// Personal shields (2026-11-16, JKG; DH: like the SS_BLASTER meter, on the right): the worn shield's charge
static void CG_DrawPersonalShield(void)
{
	const gentity_t* player = &g_entities[0];
	int type = 0, charge = 0;

	if (!player->client || player->health <= 0 || player->shieldType <= 0 || player->shieldType >= bgNumPersonalShields)
	{
		return;
	}
	type = player->shieldType;
	charge = player->shieldCharge;
	{
		// the same capsule as the SS_BLASTER clip meter (CG_DrawSaberBlasterClip), mirrored to the right of the screen:
		// ten cells for the shield's charge (lit, half lit for a part cell, dark when spent; from the bottom up), the
		// shield icon below; the frame pulses red while the shield is down, the top lit cell pulses while it recharges
		const personalShield_t* sh = &bgPersonalShields[type];
		const qhandle_t frame = cgi_R_RegisterShaderNoMip("gfx/hud/saberblaster_frame");
		const qhandle_t cell = cgi_R_RegisterShaderNoMip("gfx/hud/saberblaster_cell");
		const qhandle_t icon = cgi_R_RegisterShaderNoMip("gfx/hud/claude_shield_icon");
		const float hr = cg_hudRatio.integer ? cgs.widthRatioCoef : 1.0f;
		const float w = 20.0f * hr, x = 640.0f - 8.0f * hr - w, y = 254.0f, h = 136.0f;
		const float cellsTop = y + 8.0f, cellsBottom = y + h - 30.0f;
		const int cells = 10;
		const float cellH = (cellsBottom - cellsTop) / (float)cells;
		const float fill = sh->capacity > 0 ? (float)charge * (float)cells / (float)sh->capacity : 0.0f;
		const int recharging = charge > 0 && charge < sh->capacity;
		vec4_t frameColor = { 1.0f, 1.0f, 1.0f, 0.9f };
		static vec4_t frameBack = { 0.05f, 0.07f, 0.1f, 0.65f };
		static vec4_t lit = { 0.25f, 0.65f, 1.0f, 1.0f };
		static vec4_t half = { 0.25f, 0.65f, 1.0f, 0.45f };
		static vec4_t spent = { 0.35f, 0.35f, 0.38f, 0.55f };
		vec4_t top = { 0.25f, 0.65f, 1.0f, 1.0f };
		int i = 0;

		if (charge <= 0)
		{
			const float pulse = 0.5f + 0.5f * sinf((float)cg.time * 0.008f);
			frameColor[1] = frameColor[2] = 0.3f + 0.3f * pulse;
			frameColor[3] = 0.95f;
		}
		top[3] = 0.55f + 0.45f * sinf((float)cg.time * 0.012f);
		if (frame)
		{
			cgi_R_SetColor(frameColor);
			CG_DrawPic(x, y, w, h, frame);
		}
		else
		{
			CG_FillRect(x, y, w, h, frameBack);
		}
		for (i = 0; i < cells; i++)
		{
			const float* color = fill >= (float)(i + 1) ? lit : fill > (float)i ? half : spent;
			const float cy = cellsBottom - (float)(i + 1) * cellH + 1.0f;

			if (recharging && fill > (float)i && fill <= (float)(i + 1))
			{
				color = top; // the cell that is filling up
			}
			if (cell)
			{
				cgi_R_SetColor(color);
				CG_DrawPic(x + 4.0f * hr, cy, w - 8.0f * hr, cellH - 2.0f, cell);
			}
			else
			{
				CG_FillRect(x + 4.0f * hr, cy, w - 8.0f * hr, cellH - 2.0f, color);
			}
		}
		cgi_R_SetColor(nullptr);
		if (icon)
		{
			CG_DrawPic(x + (w - 14.0f * hr) * 0.5f, y + h - 24.0f, 14.0f * hr, 14.0f, icon);
		}
	}
}

extern cvar_t* g_grenadeCook;
// Grenade cooking (2026-11-16, DH; after JKG's "Detonation time" bar): while the player cooks a grenade, a bar under
// the crosshair shows the fuse left: orange, red and pulsing for the last stretch (the warning beep), gone when thrown
static void CG_DrawGrenadeCook(void)
{
	const gentity_t* player = &g_entities[0];
	const int fuse = TD_TIME + 800; // + GRENADE_WARN_TIME (wp_thermal.cpp)
	const int warn = 800;
	int cook = 0;

	if (!g_grenadeCook || !g_grenadeCook->integer || !player->client || player->health <= 0)
	{
		return;
	}
	const playerState_t* ps = &player->client->ps;
	if (ps->weapon != WP_THERMAL || (ps->weaponstate != WEAPON_CHARGING && ps->weaponstate != WEAPON_CHARGING_ALT)
		|| ps->weaponChargeTime <= 0)
	{
		return;
	}
	cook = level.time - ps->weaponChargeTime - TD_VELOCITY; // past a full wind-up the fuse burns (G_GrenadeCookTime)
	if (cook <= 0)
	{
		return;
	}
	{
		const float left = (float)(fuse - cook) / (float)fuse;
		const float w = 110.0f, h = 7.0f, x = 320.0f - w * 0.5f, y = 268.0f;
		vec4_t back = { 0.05f, 0.07f, 0.1f, 0.7f };
		vec4_t edge = { 1.0f, 1.0f, 1.0f, 0.8f };
		vec4_t fill = { 1.0f, 0.6f, 0.15f, 0.95f };

		if (fuse - cook <= warn)
		{
			const float pulse = 0.5f + 0.5f * sinf((float)cg.time * 0.03f);
			fill[0] = 1.0f;
			fill[1] = 0.15f + 0.2f * pulse;
			fill[2] = 0.1f;
			edge[1] = edge[2] = 0.3f + 0.4f * pulse;
		}
		CG_FillRect(x - 1.0f, y - 1.0f, w + 2.0f, h + 2.0f, edge);
		CG_FillRect(x, y, w, h, back);
		if (left > 0.0f)
		{
			CG_FillRect(x + 1.0f, y + 1.0f, (w - 2.0f) * (left > 1.0f ? 1.0f : left), h - 2.0f, fill);
		}
		cgi_R_SetColor(nullptr);
	}
}

static void CG_DrawHUD(const centity_t* cent)
{
	int section_x_pos = 0, section_y_pos = 0, section_width = 0, section_height = 0;
	const float hud_ratio = cg_hudRatio.integer ? cgs.widthRatioCoef : 1.0f;

	WorkshopDrawClientsideInformation();
	const Vehicle_t* p_veh = nullptr;

	if (cent->gent->health < 1)
	{
		return;
	}

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && cg_saberLockCinematicCamera.integer)
	{
		return;
	}

	// Are we in zoom mode or the HUD is turned off?
	if (cg.zoomMode != 0 || !cg_drawHUD.integer)
	{
		return;
	}

	if (cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
	{
		return;
	}

	if ((p_veh = G_IsRidingVehicle(cg_entities[0].gent)) != nullptr)
	{
		return;
	}

	if (cg_hudFiles.integer)
	{
		constexpr int i = 0;
		constexpr int y1 = SCREEN_HEIGHT - 80;

		SimpleHud_DrawString(i + cgs.widthRatioCoef * 16, y1 + 40, va("%i", cg.snap->ps.stats[STAT_HEALTH]),
			colorTable[CT_HUD_RED]);

		SimpleHud_DrawString(i + cgs.widthRatioCoef * (18 + 14), y1 + 40 + 14, va("%i", cg.snap->ps.stats[STAT_ARMOR]),
			colorTable[CT_HUD_GREEN]);

		CG_DrawSimpleForcePower(cent);

		if (cent->currentState.weapon == WP_SABER)
		{
			CG_DrawSimpleSaberStyle(cent);

			if (cg.snap->ps.blockPoints < BLOCK_POINTS_MAX)
			{
				//draw it as long as it isn't full
				CG_DrawoldblockPoints(cent);
			}
		}
		else
		{
			CG_DrawSimpleAmmo(cent);
		}

		// SS_BLASTER: the pistol clip meter, last so the HUD art never covers it
		CG_DrawSaberBlasterClip(cent);
		return;
	}

	if (cg_com_outcast.integer == 1 || cg_com_outcast.integer == 4) //jko
	{
		if (cg.snap->ps.forcePowersActive & 1 << FP_GRIP
			|| cg.snap->ps.forcePowersActive & 1 << FP_DRAIN
			|| cg.snap->ps.forcePowersActive & 1 << FP_LIGHTNING
			|| cg.snap->ps.forcePowersActive & 1 << FP_RAGE)
		{
			hudTintColor = redhudtint;
		}
		else if (cg.snap->ps.forcePowersActive & 1 << FP_ABSORB
			|| cg.snap->ps.forcePowersActive & 1 << FP_HEAL
			|| cg.snap->ps.forcePowersActive & 1 << FP_PROTECT
			|| cg.snap->ps.forcePowersActive & 1 << FP_TELEPATHY
			|| cg.snap->ps.forcePowersActive & 1 << FP_PROJECTION)
		{
			hudTintColor = bluehudtint;
		}
		else
		{
			hudTintColor = colorTable[CT_WHITE];
		}
	}

	// Draw the lower left section of the HUD
	if (cgi_UI_GetMenuInfo("lefthud", &section_x_pos, &section_y_pos, &section_width, &section_height) && !
		G_IsRidingVehicle(cent->gent))
	{
		// Draw all the HUD elements
		cgi_UI_Menu_Paint(cgi_UI_GetMenuByName("lefthud"), qtrue);

		// Draw armor & health values
		if (cg_drawStatus.integer == 2)
		{
			CG_DrawSmallStringColor(section_x_pos + 5, section_y_pos - 60,
				va("Armor:%d", cg.snap->ps.stats[STAT_ARMOR]),
				colorTable[CT_HUD_GREEN]);
			CG_DrawSmallStringColor(section_x_pos + 5, section_y_pos - 40,
				va("Health:%d", cg.snap->ps.stats[STAT_HEALTH]),
				colorTable[CT_HUD_GREEN]);
		}

		// Print frame

		if (cg_com_outcast.integer == 0) //jka
		{
			// Print scanline
			constexpr int y = 400;
			constexpr int x = 0.1;

			CG_DrawHUDJK2LeftFrame2(x, y);

			// Print scanline
			cgi_R_SetColor(otherHUDBits[OHB_SCANLINE_LEFT].color);

			CG_DrawPic(
				otherHUDBits[OHB_SCANLINE_LEFT].xPos - 3.3 * hud_ratio,
				otherHUDBits[OHB_SCANLINE_LEFT].yPos + 3.5,
				otherHUDBits[OHB_SCANLINE_LEFT].width * hud_ratio,
				otherHUDBits[OHB_SCANLINE_LEFT].height,
				otherHUDBits[OHB_SCANLINE_LEFT].background
			);
			cgi_R_SetColor(otherHUDBits[OHB_FRAME_LEFT].color);
			CG_DrawPic(
				otherHUDBits[OHB_FRAME_LEFT].xPos - 3.3 * hud_ratio,
				otherHUDBits[OHB_FRAME_LEFT].yPos + 3.5,
				otherHUDBits[OHB_FRAME_LEFT].width * hud_ratio,
				otherHUDBits[OHB_FRAME_LEFT].height,
				otherHUDBits[OHB_FRAME_LEFT].background
			);

			CG_Draw_JKA_Armor(hud_ratio);

			CG_DrawCusHealth(hud_ratio);

			if (cent->currentState.weapon == WP_SABER)
			{
				CG_DrawCusblockPoints(26, 415, hud_ratio);
			}
		}
		else if (cg_com_outcast.integer == 1 || cg_com_outcast.integer == 4) //jko
		{
			CG_DrawHUDJK2LeftFrame1(0.1, 400);
			CG_DrawHUDJK2LeftFrame2(0.1, 400);

			CG_DrawJK2Armor(cent, 0.1, 400);

			if (cent->currentState.weapon == WP_SABER)
			{
				CG_DrawJK2HealthSJE(21.1, 421);
			}
			else
			{
				CG_DrawJK2Health(0.1, 400);
			}

			if (cent->currentState.weapon == WP_SABER)
			{
				CG_DrawJK2blockPoints(23.7, 424);
			}
		}
		else //custom
		{
			// Print scanline
			CG_DrawHUDJK2LeftFrame2(0.1, 400);

			// Print scanline
			cgi_R_SetColor(otherHUDBits[OHB_SCANLINE_LEFT].color);

			CG_DrawPic(
				otherHUDBits[OHB_SCANLINE_LEFT].xPos - 3.3 * hud_ratio,
				otherHUDBits[OHB_SCANLINE_LEFT].yPos + 3.5,
				otherHUDBits[OHB_SCANLINE_LEFT].width * hud_ratio,
				otherHUDBits[OHB_SCANLINE_LEFT].height,
				otherHUDBits[OHB_SCANLINE_LEFT].background
			);
			cgi_R_SetColor(otherHUDBits[OHB_FRAME_LEFT].color);
			CG_DrawPic(
				otherHUDBits[OHB_FRAME_LEFT].xPos - 3.3 * hud_ratio,
				otherHUDBits[OHB_FRAME_LEFT].yPos + 3.5,
				otherHUDBits[OHB_FRAME_LEFT].width * hud_ratio,
				otherHUDBits[OHB_FRAME_LEFT].height,
				otherHUDBits[OHB_FRAME_LEFT].background
			);

			CG_DrawCusJK2Armor(cent, 0.1, 400);

			CG_DrawCusHealth(hud_ratio);

			if (cent->currentState.weapon == WP_SABER)
			{
				CG_DrawCusblockPoints(26, 415, hud_ratio);
			}
		}
	}

	// Draw the lower right section of the HUD
	if (cgi_UI_GetMenuInfo("righthud", &section_x_pos, &section_y_pos, &section_width, &section_height)
		&& !G_IsRidingVehicle(cent->gent))
	{
		// Draw all the HUD elements
		cgi_UI_Menu_Paint(cgi_UI_GetMenuByName("righthud"), qtrue);

		// Draw armor & health values
		if (cg_drawStatus.integer == 2)
		{
			if (cent->currentState.weapon != WP_SABER &&
				cent->currentState.weapon != WP_STUN_BATON &&
				cent->currentState.weapon != WP_MELEE &&
				cent->gent)
			{
				const int value = cg.snap->ps.ammo[weaponData[cent->currentState.weapon].ammoIndex];
				CG_DrawSmallStringColor(section_x_pos, section_y_pos - 60, va("Ammo:%d", value),
					colorTable[CT_HUD_GREEN]);
			}
			if (cent->gent && cent->gent->client) // SJE: gent is tested just above, so it can be NULL
			{
				CG_DrawSmallStringColor(section_x_pos, section_y_pos - 40,
					va("Force:%d", cent->gent->client->ps.forcePower),
					colorTable[CT_HUD_GREEN]);
			}
		}

		// Print frame

		if (cg_com_outcast.integer == 0) //jka
		{
			CG_DrawHUDJK2RightFrame2(560, 400);

			// Print scanline
			cgi_R_SetColor(otherHUDBits[OHB_SCANLINE_RIGHT].color);

			CG_DrawPic(
				static_cast<double>(SCREEN_WIDTH) - (static_cast<double>(SCREEN_WIDTH) - otherHUDBits[OHB_SCANLINE_RIGHT].xPos) + 4.5 * hud_ratio,
				otherHUDBits[OHB_SCANLINE_RIGHT].yPos + 6,
				otherHUDBits[OHB_SCANLINE_RIGHT].width * hud_ratio,
				otherHUDBits[OHB_SCANLINE_RIGHT].height,
				otherHUDBits[OHB_SCANLINE_RIGHT].background
			);

			cgi_R_SetColor(otherHUDBits[OHB_FRAME_RIGHT].color);
			CG_DrawPic(
				static_cast<double>(SCREEN_WIDTH) - (static_cast<double>(SCREEN_WIDTH) - otherHUDBits[OHB_FRAME_RIGHT].xPos) + 4.5 * hud_ratio,
				otherHUDBits[OHB_FRAME_RIGHT].yPos + 6,
				otherHUDBits[OHB_FRAME_RIGHT].width * hud_ratio,
				otherHUDBits[OHB_FRAME_RIGHT].height,
				otherHUDBits[OHB_FRAME_RIGHT].background
			);

			if (cent->currentState.weapon == WP_SABER)
			{
				CG_DrawCusSaberStyle(cent, hud_ratio);

				CG_DrawJK2blockingMode(cent);
				CG_DrawJK2SaberFatigue(cent, 560, 400);
			}
			else if (cent->currentState.weapon == WP_SABER && !cent->gent->client->ps.SaberActive())
			{
				CG_DrawCusgunfatigue(cent, hud_ratio);
				CG_DrawCusAmmo(cent, hud_ratio);
			}
			else if (cent->currentState.weapon == WP_MELEE)
			{
				CG_DrawCusgunfatigue(cent, hud_ratio);
				CG_DrawCusweapontype(cent, hud_ratio);
			}
			else
			{
				CG_DrawCusgunfatigue(cent, hud_ratio);
				CG_DrawCusAmmo(cent, hud_ratio);
				CG_DrawCusweapontype(cent, hud_ratio);
			}
			CG_Draw_JKA_ForcePower(cent, hud_ratio);
		}
		else if (cg_com_outcast.integer == 1 || cg_com_outcast.integer == 4) //jko
		{
			CG_DrawHUDJK2RightFrame1(560, 400);
			CG_DrawHUDJK2RightFrame2(560, 400);

			CG_DrawJK2ForcePower(cent, 560, 400);

			if (cent->currentState.weapon == WP_STUN_BATON)
			{
				CG_DrawCusweapontype(cent, hud_ratio);
			}
			else
			{
				CG_DrawJK2Ammo(cent, 560, 400);

				if (cent->currentState.weapon == WP_SABER)
				{
					CG_DrawJK2blockingMode(cent);
					CG_DrawJK2SaberFatigue(cent, 560, 400);
				}
				else
				{
					CG_DrawJK2GunFatigue(cent, 560, 400);
				}
			}
		}
		else //custom
		{
			CG_DrawHUDJK2RightFrame2(560, 400);

			// Print scanline
			cgi_R_SetColor(otherHUDBits[OHB_SCANLINE_RIGHT].color);

			CG_DrawPic(
				static_cast<double>(SCREEN_WIDTH) - (static_cast<double>(SCREEN_WIDTH) - otherHUDBits[OHB_SCANLINE_RIGHT].xPos) + 4.5 * hud_ratio,
				otherHUDBits[OHB_SCANLINE_RIGHT].yPos + 6,
				otherHUDBits[OHB_SCANLINE_RIGHT].width * hud_ratio,
				otherHUDBits[OHB_SCANLINE_RIGHT].height,
				otherHUDBits[OHB_SCANLINE_RIGHT].background
			);

			cgi_R_SetColor(otherHUDBits[OHB_FRAME_RIGHT].color);
			CG_DrawPic(
				static_cast<double>(SCREEN_WIDTH) - (static_cast<double>(SCREEN_WIDTH) - otherHUDBits[OHB_FRAME_RIGHT].xPos) + 4.5 * hud_ratio,
				otherHUDBits[OHB_FRAME_RIGHT].yPos + 6,
				otherHUDBits[OHB_FRAME_RIGHT].width * hud_ratio,
				otherHUDBits[OHB_FRAME_RIGHT].height,
				otherHUDBits[OHB_FRAME_RIGHT].background
			);

			if (cent->currentState.weapon == WP_SABER)
			{
				CG_DrawCusSaberStyle(cent, hud_ratio);

				CG_DrawJK2blockingMode(cent);
				CG_DrawJK2SaberFatigue(cent, 560, 400);
			}
			else if (cent->currentState.weapon == WP_SABER && !cent->gent->client->ps.SaberActive())
			{
				CG_DrawCusgunfatigue(cent, hud_ratio);
				CG_DrawCusAmmo(cent, hud_ratio);
			}
			else if (cent->currentState.weapon == WP_MELEE)
			{
				CG_DrawCusgunfatigue(cent, hud_ratio);
				CG_DrawCusweapontype(cent, hud_ratio);
			}
			else
			{
				CG_DrawCusgunfatigue(cent, hud_ratio);
				CG_DrawCusAmmo(cent, hud_ratio);
				CG_DrawCusweapontype(cent, hud_ratio);
			}
			CG_DrawJK2ForcePower(cent, 560, 400);
		}

		if (cg.snap->ps.cloakFuel < 100)
		{
			//draw it as long as it isn't full
			CG_DrawCloakFuel();
		}
		if (cg.snap->ps.BarrierFuel < 100)
		{
			//draw it as long as it isn't full
			CG_DrawBarrierFuel();
		}

		if (cg.snap->ps.jetpackFuel < 100)
		{
			//draw it as long as it isn't full
			CG_DrawJetpackFuel();
		}

		if (cg.snap->ps.sprintFuel < 100)
		{
			//draw it as long as it isn't full
			CG_DrawSprintFuel();
		}
	}

	// SS_BLASTER: the pistol clip meter, drawn after every HUD style's art so none of them covers it
	CG_DrawSaberBlasterClip(cent);
}

/*
================
CG_ClearDataPadCvars
================
*/
static void CG_ClearDataPadCvars()
{
	cgi_Cvar_Set("cg_updatedDataPadForcePower1", "0");
	cgi_Cvar_Update(&cg_updatedDataPadForcePower1);
	cgi_Cvar_Set("cg_updatedDataPadForcePower2", "0");
	cgi_Cvar_Update(&cg_updatedDataPadForcePower2);
	cgi_Cvar_Set("cg_updatedDataPadForcePower3", "0");
	cgi_Cvar_Update(&cg_updatedDataPadForcePower3);

	cgi_Cvar_Set("cg_updatedDataPadObjective", "0");
	cgi_Cvar_Update(&cg_updatedDataPadObjective);
}

/*
================
CG_DrawHUDRightFrame1
================
*/
static void CG_DrawHUDRightFrame1(const int x, const int y)
{
	cgi_R_SetColor(colorTable[CT_WHITE]);
	// Inner gray wire frame
	CG_DrawPic(x, y, 80, 80, cgs.media.HUDInnerRight); //
}

/*
================
CG_DrawHUDRightFrame2
================
*/
static void CG_DrawHUDRightFrame2(const int x, const int y)
{
	cgi_R_SetColor(colorTable[CT_WHITE]);
	CG_DrawPic(x, y, 80, 80, cgs.media.HUDRightFrame); // Metal frame
}

/*
================
CG_DrawHUDLeftFrame1
================
*/
static void CG_DrawHUDLeftFrame1(const int x, const int y)
{
	// Inner gray wire frame
	cgi_R_SetColor(colorTable[CT_WHITE]);
	CG_DrawPic(x, y, 80, 80, cgs.media.HUDInnerLeft);
}

/*
================
CG_DrawHUDLeftFrame2
================
*/
static void CG_DrawHUDLeftFrame2(const int x, const int y)
{
	// Inner gray wire frame
	cgi_R_SetColor(colorTable[CT_WHITE]);
	CG_DrawPic(x, y, 80, 80, cgs.media.HUDLeftFrame); // Metal frame
}

/*
================
CG_DrawDatapadHealth
================
*/
static void CG_DrawDatapadHealth(const int x, const int y)
{
	vec4_t calc_color = {};

	const playerState_t* ps = &cg.snap->ps;

	memcpy(calc_color, colorTable[CT_HUD_RED], sizeof(vec4_t));
	const float health_percent = static_cast<float>(ps->stats[STAT_HEALTH]) / ps->stats[STAT_MAX_HEALTH];
	calc_color[0] *= health_percent;
	calc_color[1] *= health_percent;
	calc_color[2] *= health_percent;
	cgi_R_SetColor(calc_color);
	CG_DrawPic(x, y, 80, 80, cgs.media.HUDHealth);

	// Draw the ticks
	if (cg.HUDHealthFlag)
	{
		cgi_R_SetColor(colorTable[CT_HUD_RED]);
		CG_DrawPic(x, y, 80, 80, cgs.media.HUDHealthTic);
	}

	cgi_R_SetColor(colorTable[CT_HUD_RED]);
	CG_DrawNumField(x + 16, y + 40, 3, ps->stats[STAT_HEALTH], 6, 12,
		NUM_FONT_SMALL, qtrue);
}

static void CG_DrawDataPadArmor(const int x, const int y)
{
	vec4_t calc_color = {};

	const playerState_t* ps = &cg.snap->ps;

	//	Outer Armor circular
	memcpy(calc_color, colorTable[CT_HUD_GREEN], sizeof(vec4_t));

	const float hold = ps->stats[STAT_ARMOR] - ps->stats[STAT_MAX_HEALTH] / static_cast<float>(2);
	float armor_percent = static_cast<float>(hold) / (ps->stats[STAT_MAX_HEALTH] / static_cast<float>(2));
	if (armor_percent < 0)
	{
		armor_percent = 0;
	}
	calc_color[0] *= armor_percent;
	calc_color[1] *= armor_percent;
	calc_color[2] *= armor_percent;
	cgi_R_SetColor(calc_color);
	CG_DrawPic(x, y, 80, 80, cgs.media.HUDArmor1);

	// Inner Armor circular
	if (armor_percent > 0)
	{
		armor_percent = 1;
	}
	else
	{
		armor_percent = static_cast<float>(ps->stats[STAT_ARMOR]) / (ps->stats[STAT_MAX_HEALTH] / static_cast<float>(2));
	}
	memcpy(calc_color, colorTable[CT_HUD_GREEN], sizeof(vec4_t));
	calc_color[0] *= armor_percent;
	calc_color[1] *= armor_percent;
	calc_color[2] *= armor_percent;
	cgi_R_SetColor(calc_color);
	CG_DrawPic(x, y, 80, 80, cgs.media.HUDArmor2);

	cgi_R_SetColor(colorTable[CT_HUD_GREEN]);
	CG_DrawNumField(x + 16 + 14, y + 40 + 14, 3, ps->stats[STAT_ARMOR], 6, 12,
		NUM_FONT_SMALL, qfalse);
}

/*
================
CG_DrawForcePower
================
*/
static void CG_DrawDatapadForcePower(const centity_t* cent, const int x, const int y)
{
	vec4_t calc_color = {};
	float extra = 0, percent = 0.0f;

	if (!cent->gent->client->ps.forcePowersKnown)
	{
		return;
	}
	const float inc = static_cast<float>(cent->gent->client->ps.forcePowerMax) / MAX_DATAPADTICS;
	float value = cent->gent->client->ps.forcePower;

	if (value > cent->gent->client->ps.forcePowerMax)
	{
		//supercharged with force
		extra = value - cent->gent->client->ps.forcePowerMax;
		value = cent->gent->client->ps.forcePowerMax;
	}

	for (int i = MAX_DATAPADTICS - 1; i >= 0; i--)
	{
		if (extra)
		{
			//supercharged
			memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
			percent = 0.75f + sin(cg.time * 0.005f) * (extra / cent->gent->client->ps.forcePowerMax * 0.25f);
			calc_color[0] *= percent;
			calc_color[1] *= percent;
			calc_color[2] *= percent;
		}
		else if (value <= 0) // partial tic
		{
			memcpy(calc_color, colorTable[CT_BLACK], sizeof(vec4_t));
		}
		else if (value < inc) // partial tic
		{
			memcpy(calc_color, colorTable[CT_LTGREY], sizeof(vec4_t));
			percent = value / inc;
			calc_color[0] *= percent;
			calc_color[1] *= percent;
			calc_color[2] *= percent;
		}
		else
		{
			memcpy(calc_color, colorTable[CT_LTGREY], sizeof(vec4_t));
		}

		cgi_R_SetColor(calc_color);
		CG_DrawPic(x + forceTicPos[i].x,
			y + forceTicPos[i].y,
			forceTicPos[i].width,
			forceTicPos[i].height,
			forceTicPos[i].tic);

		value -= inc;
	}
}

/*
================
CG_DrawAmmo
================
*/
static void CG_DrawDataPadAmmo(const centity_t* cent, const int x, const int y)
{
	int num_color_i = 0;
	vec4_t calc_color = {};

	const playerState_t* ps = &cg.snap->ps;

	if (!cent->currentState.weapon) // We don't have a weapon right now
	{
		return;
	}

	if (cent->currentState.weapon == WP_STUN_BATON || cent->currentState.weapon == WP_MELEE)
	{
		return;
	}

	if (cent->currentState.weapon == WP_SABER && cent->gent)
	{
		CG_SaberWearSetColor(colorTable[CT_WHITE]);

		if (!cg.saberAnimLevelPending && cent->gent->client)
		{
			//uninitialized after a loadgame, cheat across and get it
			cg.saberAnimLevelPending = cent->gent->client->ps.saberAnimLevel;
		}
		// don't need to draw ammo, but we will draw the current saber style in this window
		switch (cg.saberAnimLevelPending)
		{
		case SS_FAST:
			CG_DrawPic(x, y, 80, 40, cgs.media.HUDSaberStyleFast);
			break;
		case SS_MEDIUM:
			CG_DrawPic(x, y, 80, 40, cgs.media.HUDSaberStyleMed);
			break;
		case SS_STRONG:
			CG_DrawPic(x, y, 80, 40, cgs.media.HUDSaberStyleStrong);
			break;
		case SS_DESANN:
			CG_DrawPic(x, y, 80, 40, cgs.media.HUDSaberStyleDesann);
			break;
		case SS_BLASTER: // SS_BLASTER (2026-10-14): the Desann icon tinted pink (placeholder)
			CG_SaberWearSetColor(colorTable[CT_LTPINK]);
			CG_DrawPic(x, y, 80, 40, cgs.media.HUDSaberStyleDesann);
			break;
		case SS_TAVION:
			CG_DrawPic(x, y, 80, 40, cgs.media.HUDSaberStyleTavion);
			break;
		case SS_DUAL:
			CG_DrawPic(x, y, 80, 40, cgs.media.HUDSaberStyleDuels);
			break;
		case SS_STAFF:
			CG_DrawPic(x, y, 80, 40, cgs.media.HUDSaberStyleStaff);
			break;
		default:;
		}
		return;
	}
	float value = ps->ammo[weaponData[cent->currentState.weapon].ammoIndex];

	if (value < 0) // No ammo
	{
		return;
	}

	//
	// ammo
	//
	if (cg.oldammo < value)
	{
		cg.oldAmmoTime = cg.time + 200;
	}

	cg.oldammo = value;

	// Firing or reloading?
	if (cg.predictedPlayerState.weaponstate == WEAPON_FIRING
		&& cg.predictedPlayerState.weaponTime > 100)
	{
		num_color_i = CT_LTGREY;
	}
	else
	{
		if (value > 0)
		{
			if (cg.oldAmmoTime > cg.time)
			{
				num_color_i = CT_YELLOW;
			}
			else
			{
				num_color_i = CT_HUD_ORANGE;
			}
		}
		else
		{
			num_color_i = CT_RED;
		}
	}

	cgi_R_SetColor(colorTable[num_color_i]);
	CG_DrawNumField(x + 29, y + 26, 3, value, 6, 12, NUM_FONT_SMALL, qfalse);

	const float inc = static_cast<float>(ammoData[weaponData[cent->currentState.weapon].ammoIndex].max) /
		MAX_DATAPADTICS;
	value = ps->ammo[weaponData[cent->currentState.weapon].ammoIndex];

	for (int i = MAX_DATAPADTICS - 1; i >= 0; i--)
	{
		if (value <= 0) // partial tic
		{
			memcpy(calc_color, colorTable[CT_BLACK], sizeof(vec4_t));
		}
		else if (value < inc) // partial tic
		{
			memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
			const float percent = value / inc;
			calc_color[0] *= percent;
			calc_color[1] *= percent;
			calc_color[2] *= percent;
		}
		else
		{
			memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
		}

		cgi_R_SetColor(calc_color);
		CG_DrawPic(x + ammoTicPos[i].x,
			y + ammoTicPos[i].y,
			ammoTicPos[i].width,
			ammoTicPos[i].height,
			ammoTicPos[i].tic);

		value -= inc;
	}
}

/*
================
CG_DrawDataPadHUD
================
*/
void CG_DrawDataPadHUD(const centity_t* cent)
{
	int x = 34;
	constexpr int y = 286;

	CG_DrawHUDLeftFrame1(x, y);
	CG_DrawHUDLeftFrame2(x, y);
	CG_DrawDataPadArmor(x, y);
	CG_DrawDatapadHealth(x, y);

	x = 526;

	if (missionInfo_Updated && (cg_updatedDataPadForcePower1.integer || cg_updatedDataPadObjective.integer))
	{
		// Stop flashing light
		cg.missionInfoFlashTime = 0;
		missionInfo_Updated = qfalse;

		// Set which force power to show
		if (cg_updatedDataPadForcePower1.integer)
		{
			cg.DataPadforcepowerSelect = cg_updatedDataPadForcePower1.integer - 1; // Not pretty, I know
			if (cg.DataPadforcepowerSelect >= MAX_DPSHOWPOWERS)
			{
				//duh
				cg.DataPadforcepowerSelect = MAX_DPSHOWPOWERS - 1;
			}
			else if (cg.DataPadforcepowerSelect < 0)
			{
				cg.DataPadforcepowerSelect = 0;
			}
		}
	}

	CG_DrawHUDRightFrame1(x, y);
	CG_DrawHUDRightFrame2(x, y);
	CG_DrawDatapadForcePower(cent, x, y);
	CG_DrawDataPadAmmo(cent, x, y);
	CG_DrawMessageLit(x, y);

	cgi_R_SetColor(colorTable[CT_WHITE]);
	CG_DrawPic(0, 0, 640, 480, cgs.media.dataPadFrame);
}

//------------------------
// CG_DrawZoomMask
//------------------------
static void CG_DrawBinocularNumbers(const qboolean power)
{
	cgi_R_SetColor(colorTable[CT_BLACK]);
	CG_DrawPic(212, 367, 200, 40, cgs.media.whiteShader);

	if (power)
	{
		vec4_t color1{};
		// Numbers should be kind of greenish
		color1[0] = 0.2f;
		color1[1] = 0.4f;
		color1[2] = 0.2f;
		color1[3] = 0.3f;
		cgi_R_SetColor(color1);

		// Draw scrolling numbers, use intervals 10 units apart--sorry, this section of code is just kind of hacked
		//	up with a bunch of magic numbers.....
		int val = static_cast<int>((cg.refdefViewAngles[YAW] + 180) / 10) * 10;
		const float off = cg.refdefViewAngles[YAW] + 180 - val;

		for (int i = -10; i < 30; i += 10)
		{
			val -= 10;

			if (val < 0)
			{
				val += 360;
			}

			// we only want to draw the very far left one some of the time, if it's too far to the left it will poke outside the mask.
			if (off > 3.0f && i == -10 || i > -10)
			{
				// draw the value, but add 200 just to bump the range up...arbitrary, so change it if you like
				CG_DrawNumField(155 + i * 10 + off * 10, 374, 3, val + 200, 24, 14, NUM_FONT_CHUNKY, qtrue);
				CG_DrawPic(245 + (i - 1) * 10 + off * 10, 376, 6, 6, cgs.media.whiteShader);
			}
		}

		CG_DrawPic(212, 367, 200, 28, cgs.media.binocularOverlay);
	}
}

/*
================
CG_DrawZoomMask

================
*/
extern float cg_zoomFov; //from cg_view.cpp

static void CG_DrawZoomMask()
{
	vec4_t color1{};
	float level = 0.0f;
	static qboolean flip = qtrue;
	const float charge = cg.snap->ps.batteryCharge / static_cast<float>(MAX_BATTERIES);
	// convert charge to a percentage
	qboolean power = qfalse;

	const centity_t* cent = &cg_entities[0];

	if (charge > 0.0f)
	{
		power = qtrue;
	}

	//-------------
	// Binoculars
	//--------------------------------
	if (cg.zoomMode == 1)
	{
		CG_RegisterItemVisuals(ITM_BINOCULARS_PICKUP);

		// zoom level
		level = (80.0f - cg_zoomFov) / 80.0f;

		// ...so we'll clamp it
		if (level < 0.0f)
		{
			level = 0.0f;
		}
		else if (level > 1.0f)
		{
			level = 1.0f;
		}

		// Using a magic number to convert the zoom level to scale amount
		level *= 162.0f;

		if (power)
		{
			// draw blue tinted distortion mask, trying to make it as small as is necessary to fill in the viewable area
			cgi_R_SetColor(colorTable[CT_WHITE]);
			CG_DrawPic(34, 48, 570, 362, cgs.media.binocularStatic);
		}

		CG_DrawBinocularNumbers(power);

		// Black out the area behind the battery display
		cgi_R_SetColor(colorTable[CT_DKGREY]);
		CG_DrawPic(50, 389, 161, 16, cgs.media.whiteShader);

		if (power)
		{
			color1[0] = sin(cg.time * 0.01f) * 0.5f + 0.5f;
			color1[0] = color1[0] * color1[0];
			color1[1] = color1[0];
			color1[2] = color1[0];
			color1[3] = 1.0f;

			cgi_R_SetColor(color1);

			CG_DrawPic(82, 94, 16, 16, cgs.media.binocularCircle);
		}

		CG_DrawPic(0, 0, 640, 480, cgs.media.binocularMask);

		if (power)
		{
			// Flickery color
			color1[0] = 0.7f + Q_flrand(-1.0f, 1.0f) * 0.1f;
			color1[1] = 0.8f + Q_flrand(-1.0f, 1.0f) * 0.1f;
			color1[2] = 0.7f + Q_flrand(-1.0f, 1.0f) * 0.1f;
			color1[3] = 1.0f;
			cgi_R_SetColor(color1);

			CG_DrawPic(4, 282 - level, 16, 16, cgs.media.binocularArrow);
		}
		else
		{
			// No power color
			color1[0] = 0.15f;
			color1[1] = 0.15f;
			color1[2] = 0.15f;
			color1[3] = 1.0f;
			cgi_R_SetColor(color1);
		}

		// The top triangle bit randomly flips when the power is on
		if (flip && power)
		{
			CG_DrawPic(330, 60, -26, -30, cgs.media.binocularTri);
		}
		else
		{
			CG_DrawPic(307, 40, 26, 30, cgs.media.binocularTri);
		}

		if (Q_flrand(0.0f, 1.0f) > 0.98f && cg.time & 1024)
		{
			flip = static_cast<qboolean>(!flip);
		}

		if (power)
		{
			color1[0] = 1.0f * (charge < 0.2f ? !!(cg.time & 256) : 1);
			color1[1] = charge * color1[0];
			color1[2] = 0.0f;
			color1[3] = 0.2f;

			cgi_R_SetColor(color1);
			CG_DrawPic(60, 394.5f, charge * 141, 5, cgs.media.whiteShader);
		}
	}
	//------------
	// Disruptor
	//--------------------------------
	else if (cg.zoomMode == 2)
	{
		level = (80.0f - cg_zoomFov) / 80.0f;

		// ...so we'll clamp it
		if (level < 0.0f)
		{
			level = 0.0f;
		}
		else if (level > 1.0f)
		{
			level = 1.0f;
		}

		// Using a magic number to convert the zoom level to a rotation amount that correlates more or less with the zoom artwork.
		level *= 103.0f;

		// Draw target mask
		cgi_R_SetColor(colorTable[CT_WHITE]);
		CG_DrawPic(0, 0, 640, 480, cgs.media.disruptorMask);

		// apparently 99.0f is the full zoom level
		if (level >= 99)
		{
			// Fully zoomed, so make the rotating insert pulse
			color1[0] = 1.0f;
			color1[1] = 1.0f;
			color1[2] = 1.0f;
			color1[3] = 0.7f + sin(cg.time * 0.01f) * 0.3f;

			cgi_R_SetColor(color1);
		}

		// Draw rotating insert
		CG_DrawRotatePic2(static_cast<float>(SCREEN_WIDTH) / 2, static_cast<float>(SCREEN_HEIGHT) / 2, SCREEN_WIDTH, SCREEN_HEIGHT, -level,
			cgs.media.disruptorInsert, cgs.widthRatioCoef);

		float max = cg_entities[0].gent->client->ps.ammo[weaponData[WP_DISRUPTOR].ammoIndex] / static_cast<float>(
			ammoData[weaponData[
				WP_DISRUPTOR].ammoIndex].max);

		if (max > 1.0f)
		{
			max = 1.0f;
		}

		color1[0] = (1.0f - max) * 2.0f;
		color1[1] = max * 1.5f;
		color1[2] = 0.0f;
		color1[3] = 1.0f;

		// If we are low on ammo, make us flash
		if (max < 0.15f && cg.time & 512)
		{
			VectorClear(color1);
		}

		if (color1[0] > 1.0f)
		{
			color1[0] = 1.0f;
		}

		if (color1[1] > 1.0f)
		{
			color1[1] = 1.0f;
		}

		cgi_R_SetColor(color1);

		max *= 58.0f;

		for (float i = 18.5f; i <= 18.5f + max; i += 3) // going from 15 to 45 degrees, with 5 degree increments
		{
			const float cx = 320 + sin((i + 90.0f) / 57.296f) * 190;
			const float cy = 240 + cos((i + 90.0f) / 57.296f) * 190;

			CG_DrawRotatePic2(cx, cy, 12, 24, 90 - i, cgs.media.disruptorInsertTick, cgs.widthRatioCoef);
		}

		// FIXME: doesn't know about ammo!! which is bad because it draws charge beyond what ammo you may have..
		if (cg_entities[0].gent->client->ps.weaponstate == WEAPON_CHARGING_ALT)
		{
			cgi_R_SetColor(colorTable[CT_WHITE]);

			// draw the charge level
			max = (cg.time - cg_entities[0].gent->client->ps.weaponChargeTime) / (150.0f * 10.0f);
			// bad hardcodedness 150 is disruptor charge unit and 10 is max charge units allowed.

			if (max > 1.0f)
			{
				max = 1.0f;
			}

			CG_DrawPic2(257, 435, 134 * max, 34, 0, 0, max, 1, cgi_R_RegisterShaderNoMip("gfx/2d/crop_charge"));
		}
	}
	//-----------
	// Light Amp
	//--------------------------------
	else if (cg.zoomMode == 3)
	{
		CG_RegisterItemVisuals(ITM_LA_GOGGLES_PICKUP);

		if (power)
		{
			cgi_R_SetColor(colorTable[CT_WHITE]);
			CG_DrawPic(34, 29, 580, 410, cgs.media.laGogglesStatic);

			CG_DrawPic(570, 140, 12, 160, cgs.media.laGogglesSideBit);

			float light = (128 - cent->gent->lightLevel) * 0.5f;

			if (light < -81) // saber can really jack up local light levels....?magic number??
			{
				light = -81;
			}

			const float pos1 = 220 + light;
			const float pos2 = 220 + cos(cg.time * 0.0004f + light * 0.05f) * 40 + sin(cg.time * 0.0013f + 1) * 20 +
				sin(cg.time * 0.0021f) * 5;

			// Flickery color
			color1[0] = 0.7f + Q_flrand(-1.0f, 1.0f) * 0.2f;
			color1[1] = 0.8f + Q_flrand(-1.0f, 1.0f) * 0.2f;
			color1[2] = 0.7f + Q_flrand(-1.0f, 1.0f) * 0.2f;
			color1[3] = 1.0f;
			cgi_R_SetColor(color1);

			CG_DrawPic(565, pos1, 22, 8, cgs.media.laGogglesBracket);
			CG_DrawPic(558, pos2, 14, 5, cgs.media.laGogglesArrow);
		}

		// Black out the area behind the battery display
		cgi_R_SetColor(colorTable[CT_DKGREY]);
		CG_DrawPic(236, 357, 164, 16, cgs.media.whiteShader);

		if (power)
		{
			// Power bar
			color1[0] = 1.0f * (charge < 0.2f ? !!(cg.time & 256) : 1);
			color1[1] = charge * color1[0];
			color1[2] = 0.0f;
			color1[3] = 0.4f;

			cgi_R_SetColor(color1);
			CG_DrawPic(247.0f, 362.5f, charge * 143.0f, 6, cgs.media.whiteShader);

			// pulsing dot bit
			color1[0] = sin(cg.time * 0.01f) * 0.5f + 0.5f;
			color1[0] = color1[0] * color1[0];
			color1[1] = color1[0];
			color1[2] = color1[0];
			color1[3] = 1.0f;

			cgi_R_SetColor(color1);

			CG_DrawPic(65, 94, 16, 16, cgs.media.binocularCircle);
		}

		CG_DrawPic(0, 0, 640, 480, cgs.media.laGogglesMask);
	}
}

/*
================
CG_DrawStats

================
*/
static void CG_DrawStats()
{
	if (cg_drawStatus.integer == 0)
	{
		return;
	}

	const centity_t* cent = &cg_entities[cg.snap->ps.clientNum];

	if (cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
	{
		// MIGHT try and draw a custom hud if it wants...
		CG_DrawCustomHealthHud(cent);
		return;
	}

	cgi_UI_MenuPaintAll();

	qboolean draw_hud = qtrue;

	if (cent && cent->gent)
	{
		draw_hud = CG_DrawCustomHealthHud(cent);
	}

	if (draw_hud && cg_drawHUD.integer)
	{
		CG_DrawHUD(cent);
		CG_DrawPersonalShield();
		CG_DrawGrenadeCook();
	}
}

/*
===================
CG_DrawPickupItem
===================
*/
constexpr auto PICKUP_ICON_SIZE = 22;

/*
================
The downed symbol (2026-12-17, Jace): over every mission NPC that is down, waiting for the player's revive
(g_combat.cpp G_NPCDownInstead), a pulsing symbol on the screen - seen through walls, smaller the farther it is.
================
*/
extern int G_NPCDownedTime(int entNum);

static void CG_DrawDownedNPCs()
{
	static qhandle_t icon = 0;
	static int iconEpoch = 0;
	const float pulse = 0.7f + 0.3f * sinf(cg.time * 0.008f);

	if (iconEpoch != cg_mediaEpoch)
	{	// (2026-12-20) after a vid_restart the old handle is another shader's (cg_mediaEpoch)
		iconEpoch = cg_mediaEpoch;
		icon = 0;
	}

	for (int n = 1; n < MAX_GENTITIES; n++)
	{
		const centity_t* cent = &cg_entities[n];
		vec3_t pos = { 0 };
		float x = 0.0f, y = 0.0f;

		if (!cent->currentValid || !G_NPCDownedTime(n))
		{
			continue;
		}
		if (!icon)
		{
			icon = cgi_R_RegisterShaderNoMip("gfx/mp/md_downed");
		}
		VectorCopy(cent->lerpOrigin, pos);
		pos[2] += 40.0f;
		if (!CG_WorldCoordToScreenCoordFloat(pos, &x, &y))
		{
			continue;
		}
		const float dist = Distance(cg.refdef.vieworg, pos);
		float size = dist > 1.0f ? 26.0f * 300.0f / dist : 26.0f;
		vec4_t colour = { 1.0f, 1.0f, 1.0f, 1.0f };

		size = size < 14.0f ? 14.0f : size > 34.0f ? 34.0f : size;
		size *= pulse;
		colour[3] = 0.6f + 0.4f * pulse;
		cgi_R_SetColor(colour);
		CG_DrawPic(x - size * 0.5f, y - size, size, size, icon);
	}
	cgi_R_SetColor(nullptr);
}

static void CG_DrawPickupItem()
{
	const int value = cg.itemPickup;
	if (value && cg_items[value].icon != -1)
	{
		const float* fade_color = CG_FadeColor(cg.itemPickupTime, 3000);
		if (fade_color)
		{
			CG_RegisterItemVisuals(value);
			cgi_R_SetColor(fade_color);
			CG_DrawPic(290, 20, PICKUP_ICON_SIZE, PICKUP_ICON_SIZE, cg_items[value].icon);
			cgi_R_SetColor(nullptr);
		}
	}
}

void CMD_CGCam_Disable();

/*
===================
CG_DrawPickupItem
===================
*/

static void CG_DrawCredits()
{
	if (!cg.creditsStart)
	{
		//
		cg.creditsStart = qtrue;
		CG_Credits_Init("CREDITS_RAVEN", &colorTable[CT_ICON_BLUE]);
		if (cg_skippingcin.integer)
		{
			//Were skipping a cinematic and it's over now
			gi.cvar_set("timescale", "1");
			gi.cvar_set("skippingCinematic", "0");
		}

		if (cg_com_outcast.integer == 0)
		{
			if (!cg_newgameplusJKA.integer)
			{
				gi.cvar_set("g_newgameplusJKA", "1");
			}
		}
		else if (cg_com_outcast.integer == 1)
		{
			if (!cg_newgameplusJKO.integer)
			{
				gi.cvar_set("g_newgameplusJKO", "1");
			}
		}
	}

	if (cg.creditsStart)
	{
		if (!CG_Credits_Running())
		{
			cgi_Cvar_Set("cg_endcredits", "0");
			CMD_CGCam_Disable();
			cgi_SendConsoleCommand("disconnect\n");
		}

		if (cg_com_outcast.integer == 0)
		{
			if (!cg_newgameplusJKA.integer)
			{
				gi.cvar_set("g_newgameplusJKA", "1");
			}
		}
		else if (cg_com_outcast.integer == 1)
		{
			if (!cg_newgameplusJKO.integer)
			{
				gi.cvar_set("g_newgameplusJKO", "1");
			}
		}
	}
}

extern qboolean G_ControlledByPlayer(const gentity_t* self);
constexpr auto HACK_WIDTH = 33.5f;
constexpr auto HACK_HEIGHT = 3.5f;
//same routine (at least for now), draw progress of a "hack" or whatever
static void CG_DrawHaqrBar(const float chX, const float chY, const float chW, const float chH)
{
	vec4_t aColor{};
	vec4_t cColor{};
	const float x = chX + (chW / 2 - HACK_WIDTH / 2);
	const float y = chY + chH + 8.0f;
	const float percent = ((float)cg.predictedPlayerState.hackingTime - (float)cg.time) / (float)cg.predictedPlayerState.hackingBaseTime * HACK_WIDTH;

	if (percent > HACK_WIDTH || percent < 1.0f)
	{
		return;
	}

	//color of the bar
	aColor[0] = 1.0f;
	aColor[1] = 1.0f;
	aColor[2] = 0.0f;
	aColor[3] = 0.4f;

	//color of greyed out done area
	cColor[0] = 0.5f;
	cColor[1] = 0.5f;
	cColor[2] = 0.5f;
	cColor[3] = 0.1f;

	//draw the background (black)
	CG_DrawRect(x, y, HACK_WIDTH, HACK_HEIGHT, 1.0f, colorTable[CT_BLACK]);

	//now draw the part to show how much health there is in the color specified
	CG_FillRect(x + 1.0f, y + 1.0f, percent - 1.0f, HACK_HEIGHT - 1.0f, aColor);

	//then draw the other part greyed out
	CG_FillRect(x + percent, y + 1.0f, HACK_WIDTH - percent - 1.0f, HACK_HEIGHT - 1.0f, cColor);

	//draw the hacker icon
	CG_DrawPic(x, y - HACK_WIDTH, HACK_WIDTH, HACK_WIDTH, cgs.media.hackerIconShader);
}

//generic timing bar
int cg_genericTimerBar = 0;
int cg_genericTimerDur = 0;
vec4_t cg_genericTimerColor = { 1.0f, 1.0f, 0.0f, 0.4f };
#define CGTIMERBAR_H			50.0f
#define CGTIMERBAR_W			10.0f
#define CGTIMERBAR_X			(SCREEN_WIDTH-CGTIMERBAR_W-120.0f)
#define CGTIMERBAR_Y			(SCREEN_HEIGHT-CGTIMERBAR_H-20.0f)

static void CG_DrawGenericTimerBar(void)
{
	vec4_t aColor = { 1.0f, 1.0f, 0.0f, 0.4f };
	vec4_t cColor = { 0.5f, 0.5f, 0.5f, 0.1f };
	float x = CGTIMERBAR_X;
	float y = CGTIMERBAR_Y;
	float percent = ((float)(cg_genericTimerBar - cg.time) / (float)cg_genericTimerDur) * CGTIMERBAR_H;

	if (percent > CGTIMERBAR_H)
	{
		return;
	}
	if (cg.predictedPlayerState.m_iVehicleNum)
	{
		return;
	}

	if (percent < 0.1f)
	{
		percent = 0.1f;
	}

	//color of the bar
	aColor[0] = cg_genericTimerColor[0];
	aColor[1] = cg_genericTimerColor[1];
	aColor[2] = cg_genericTimerColor[2];
	aColor[3] = cg_genericTimerColor[3];

	//color of greyed out "missing fuel"
	cColor[0] = 0.5f;
	cColor[1] = 0.5f;
	cColor[2] = 0.5f;
	cColor[3] = 0.1f;

	//draw the background (black)
	CG_DrawRect(x, y, CGTIMERBAR_W, CGTIMERBAR_H, 1.0f, colorTable[CT_BLACK]);

	//now draw the part to show how much health there is in the color specified
	CG_FillRect(x + 1.0f, y + 1.0f + (CGTIMERBAR_H - percent), CGTIMERBAR_W - 2.0f, CGTIMERBAR_H - 1.0f - (CGTIMERBAR_H - percent), aColor);

	//then draw the other part greyed out
	CG_FillRect(x + 1.0f, y + 1.0f, CGTIMERBAR_W - 2.0f, CGTIMERBAR_H - percent, cColor);
}

// slam timing bar
int cg_slamTimerBar = 0;
int cg_slamTimerDur = 0;
vec4_t cg_slamTimerColor = { 0.0f, 1.0f, 0.0f, 0.4f }; // green

#define CGSLAMTIMERBAR_H CGTIMERBAR_H
#define CGSLAMTIMERBAR_W CGTIMERBAR_W
#define CGSLAMTIMERBAR_X (CGTIMERBAR_X + CGTIMERBAR_W + 10.0f) // positioned to the right
#define CGSLAMTIMERBAR_Y CGTIMERBAR_Y

static void CG_DrawSlamTimerBar(void)
{
	vec4_t aColor = { cg_slamTimerColor[0], cg_slamTimerColor[1], cg_slamTimerColor[2], cg_slamTimerColor[3] };
	vec4_t cColor = { 0.5f, 0.5f, 0.5f, 0.1f };

	float x = CGSLAMTIMERBAR_X;
	float y = CGSLAMTIMERBAR_Y;

	float percent = ((float)(cg_slamTimerBar - cg.time) / (float)cg_slamTimerDur) * CGSLAMTIMERBAR_H;

	if (percent > CGSLAMTIMERBAR_H)
	{
		return;
	}

	if (percent < 0.1f)
	{
		percent = 0.1f;
	}
	if (cg.predictedPlayerState.m_iVehicleNum)
	{
		return;
	}

	// background
	CG_DrawRect(x, y, CGSLAMTIMERBAR_W, CGSLAMTIMERBAR_H, 1.0f, colorTable[CT_BLACK]);

	// filled portion
	CG_FillRect(x + 1.0f,
		y + 1.0f + (CGSLAMTIMERBAR_H - percent),
		CGSLAMTIMERBAR_W - 2.0f,
		CGSLAMTIMERBAR_H - 1.0f - (CGSLAMTIMERBAR_H - percent),
		aColor);

	// empty portion
	CG_FillRect(x + 1.0f,
		y + 1.0f,
		CGSLAMTIMERBAR_W - 2.0f,
		CGSLAMTIMERBAR_H - percent,
		cColor);
}

// dash timing bar
int cg_dashTimerBar = 0;
int cg_dashTimerDur = 0;
vec4_t cg_dashTimerColor = { 0.0f, 0.5f, 1.0f, 0.4f }; // blue

#define CGDASHTIMERBAR_H CGTIMERBAR_H
#define CGDASHTIMERBAR_W CGTIMERBAR_W
#define CGDASHTIMERBAR_X (CGTIMERBAR_X - CGDASHTIMERBAR_W + 20.0f) // positioned to the left
#define CGDASHTIMERBAR_Y CGTIMERBAR_Y

static void CG_DrawDashTimerBar(void)
{
	vec4_t aColor = { cg_dashTimerColor[0], cg_dashTimerColor[1], cg_dashTimerColor[2], cg_dashTimerColor[3] };
	vec4_t cColor = { 0.5f, 0.5f, 0.5f, 0.1f };

	float x = CGDASHTIMERBAR_X;
	float y = CGDASHTIMERBAR_Y;

	float percent = ((float)(cg_dashTimerBar - cg.time) / (float)cg_dashTimerDur) * CGDASHTIMERBAR_H;

	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}
	if (percent > CGDASHTIMERBAR_H)
	{
		return;
	}
	if (cg.predictedPlayerState.m_iVehicleNum)
	{
		return;
	}

	if (percent < 0.1f)
	{
		percent = 0.1f;
	}

	// background
	CG_DrawRect(x, y, CGDASHTIMERBAR_W, CGDASHTIMERBAR_H, 1.0f, colorTable[CT_BLACK]);

	// filled portion
	CG_FillRect(x + 1.0f,
		y + 1.0f + (CGDASHTIMERBAR_H - percent),
		CGDASHTIMERBAR_W - 2.0f,
		CGDASHTIMERBAR_H - 1.0f - (CGDASHTIMERBAR_H - percent),
		aColor);

	// empty portion
	CG_FillRect(x + 1.0f,
		y + 1.0f,
		CGDASHTIMERBAR_W - 2.0f,
		CGDASHTIMERBAR_H - percent,
		cColor);
}

// NPC overhead bars (2026-11-03, as MovieDuels): the health, stamina (saber fatigue) and block point bars over a
// character's head, and the crosshair name above them, all hang from one anchor point above the head
// (CG_OverheadAnchor) and share one distance scale and fade, so they keep their spacing and size together as you move.
// Only the bars that are on are stacked, tightly, from the bottom up: block points, stamina (with the block point bars,
// cg_drawStaminaBar), health, then the name. Each bar is the black back, the fill (a white copy of the back tinted with
// the bar colour and clipped by texture coordinates, so its rounded left end stays) and the gold frame on top
// (gfx/2d/npcbar_*).
constexpr float OVERHEAD_BAR_WIDTH = 60.0f;	// virtual 640x480 units at scale 1
constexpr float OVERHEAD_BAR_T0 = 12.0f / 128.0f;	// rows of the bar images that hold the frame
constexpr float OVERHEAD_BAR_T1 = 116.0f / 128.0f;
constexpr float OVERHEAD_BAR_S0 = 20.0f / 1024.0f;	// columns of the back (the fill runs from S0 to S1)
constexpr float OVERHEAD_BAR_S1 = 1004.0f / 1024.0f;
constexpr float OVERHEAD_BAR_HEIGHT = OVERHEAD_BAR_WIDTH * (OVERHEAD_BAR_T1 - OVERHEAD_BAR_T0) * 128.0f / 1024.0f;
constexpr float OVERHEAD_HEAD_GAP = 6.0f;	// world units from the top of the bounding box to the anchor
constexpr float OVERHEAD_NAME_SCALE = 0.4f;
constexpr auto BLOCKPOINT_BAR_RANGE = 200;
constexpr auto HEALTHBARRANGE = 200;

// the anchor above cent's head on screen, and the scale for that distance: 1 up close, easing down to 0.75 by 256
// units from the view (a gentle shrink, the bars keep about the same size on screen)
static qboolean CG_OverheadAnchor(const centity_t* cent, float* x, float* y, float* scale)
{
	vec3_t pos = {};
	VectorCopy(cent->lerpOrigin, pos);
	pos[2] += cent->gent->maxs[2] + OVERHEAD_HEAD_GAP;
	if (!CG_WorldCoordToScreenCoordFloat(pos, x, y))
	{
		return qfalse;
	}
	float t = (Distance(cent->lerpOrigin, cg.refdef.vieworg) - 64.0f) / (256.0f - 64.0f);
	t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
	*scale = 1.0f - 0.25f * t * t * (3.0f - 2.0f * t);
	return qtrue;
}

// 1, fading to 0 over the last fifth of range
static float CG_OverheadFade(const float dist, const float range)
{
	const float a = (range - dist) / (range * 0.2f);
	return a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a;
}

// where the name goes for each character this frame: just above its top bar (CG_DrawOverheadBars)
static float cg_overheadTop[MAX_GENTITIES];
static float cg_overheadAlpha[MAX_GENTITIES];
static int cg_overheadTime[MAX_GENTITIES];

static void CG_DrawOverheadBar(const float cx, const float y, const float w, const float h, const float frac,
	const vec4_t color, const float alpha)
{
	const float x = cx - w / 2.0f;
	const vec4_t white = { 1.0f, 1.0f, 1.0f, alpha };
	cgi_R_SetColor(white);
	cgi_R_DrawStretchPic(x, y, w, h, 0.0f, OVERHEAD_BAR_T0, 1.0f, OVERHEAD_BAR_T1, cgs.media.npcBarBack);
	if (frac > 0.0f)
	{
		const float s = OVERHEAD_BAR_S0 + (frac > 1.0f ? 1.0f : frac) * (OVERHEAD_BAR_S1 - OVERHEAD_BAR_S0);
		const vec4_t fill = { color[0], color[1], color[2], color[3] * alpha };
		cgi_R_SetColor(fill);
		cgi_R_DrawStretchPic(x, y, w * s, h, 0.0f, OVERHEAD_BAR_T0, s, OVERHEAD_BAR_T1, cgs.media.npcBarFill);
	}
	cgi_R_SetColor(white);
	cgi_R_DrawStretchPic(x, y, w, h, 0.0f, OVERHEAD_BAR_T0, 1.0f, OVERHEAD_BAR_T1, cgs.media.npcBarFrame);
	cgi_R_SetColor(nullptr);
}

// the checks every bar shares: a living character that isn't the player or an object
static qboolean CG_OverheadBarAllowed(const centity_t* cent)
{
	if (!cent || !cent->gent || !cent->gent->client || cent->gent->health < 1)
	{
		return qfalse;
	}
	if (cent->gent->s.number == 0 || G_ControlledByPlayer(cent->gent))
	{
		return qfalse;
	}
	if (PM_DeathCinAnim(cent->gent->client->ps.legsAnim))
	{
		return qfalse;
	}
	if (cent->gent->client->NPC_class == CLASS_OBJECT)
	{
		return qfalse;
	}
	return qtrue;
}

constexpr auto MAX_BLOCKPOINT_BAR_ENTS = 32;
int cg_numBlockPointBarEnts = 0;
int cg_BlockPointBarEnts[MAX_BLOCKPOINT_BAR_ENTS];

constexpr auto MAX_HEALTH_BAR_ENTS = 32;
int cg_numHealthBarEnts = 0;
int cg_healthBarEnts[MAX_HEALTH_BAR_ENTS];

static qboolean CG_InBarList(const int* list, const int count, const int entNum)
{
	for (int i = 0; i < count; i++)
	{
		if (list[i] == entNum)
		{
			return qtrue;
		}
	}
	return qfalse;
}

// all the overhead bars that are on, for each character in the bar lists
static void CG_DrawOverheadBars(const qboolean drawHealth, const qboolean drawBlock, const qboolean drawFatigue)
{
	static const vec4_t healthColor = { 1.0f, 0.0f, 0.0f, 0.9f };
	static const vec4_t blockColor = { 1.0f, 0.0f, 1.0f, 0.9f };
	static const vec4_t fatigueColor = { 0.8f, 0.8f, 0.8f, 0.9f };
	const int healthCount = drawHealth ? cg_numHealthBarEnts : 0;
	const int blockCount = drawBlock || drawFatigue ? cg_numBlockPointBarEnts : 0;

	for (int l = 0; l < 2; l++)
	{
		const int* list = l ? cg_BlockPointBarEnts : cg_healthBarEnts;
		const int count = l ? blockCount : healthCount;
		for (int i = 0; i < count; i++)
		{
			const int num = list[i];
			const centity_t* cent = &cg_entities[num];
			// once per character: skip it if an earlier list has it
			if (CG_InBarList(list, i, num) || l && CG_InBarList(cg_healthBarEnts, healthCount, num)
				|| !CG_OverheadBarAllowed(cent))
			{
				continue;
			}

			float frac[3] = { 0.0f, 0.0f, 0.0f };
			const float* colors[3] = { nullptr, nullptr, nullptr };
			int bars = 0;
			if (CG_InBarList(cg_BlockPointBarEnts, blockCount, num) && cent->currentState.weapon == WP_SABER)
			{
				if (drawBlock && cent->gent->client->ps.blockPoints > 0)
				{
					frac[bars] = static_cast<float>(cent->gent->client->ps.blockPoints) / static_cast<float>(BLOCK_POINTS_MAX);
					colors[bars++] = blockColor;
				}
				if (drawFatigue)
				{	// stamina left: the fatigue chain count against the most it gets
					frac[bars] = 1.0f - static_cast<float>(cent->gent->client->ps.saberFatigueChainCount) / MISHAPLEVEL_MAX;
					colors[bars++] = fatigueColor;
				}
			}
			if (CG_InBarList(cg_healthBarEnts, healthCount, num) && cent->gent->max_health > 0)
			{
				frac[bars] = static_cast<float>(cent->gent->health) / static_cast<float>(cent->gent->max_health);
				colors[bars++] = healthColor;
			}

			float x = 0, y = 0, scale = 0;
			if (!bars || !CG_OverheadAnchor(cent, &x, &y, &scale))
			{
				continue;
			}
			const float alpha = CG_OverheadFade(Distance(cent->lerpOrigin, g_entities[0].client->renderInfo.eyePoint),
				HEALTHBARRANGE);
			if (alpha <= 0.0f)
			{
				continue;
			}
			const float w = OVERHEAD_BAR_WIDTH * scale;
			const float h = OVERHEAD_BAR_HEIGHT * scale;
			for (int b = 0; b < bars; b++)
			{	// bottom up, frame to frame
				y -= h;
				CG_DrawOverheadBar(x, y, w, h, frac[b] < 0.0f ? 0.0f : frac[b], colors[b], alpha);
			}
			cg_overheadTop[num] = y;
			cg_overheadAlpha[num] = alpha;
			cg_overheadTime[num] = cg.time;
		}
	}
}

// the crosshair name over cent's head, with the bars' anchor, scale and fade, just above its top bar this frame
static void CG_DrawOverheadName(const centity_t* cent, const char* name, const vec4_t color)
{
	float x = 0, y = 0, scale = 0;
	if (!cent || !cent->gent || !name || !name[0] || !CG_OverheadAnchor(cent, &x, &y, &scale))
	{
		return;
	}
	const int num = cent->currentState.number;
	float alpha = CG_OverheadFade(Distance(cent->lerpOrigin, cg.refdef.vieworg), 256.0f);
	if (cg_overheadTime[num] == cg.time)
	{
		y = cg_overheadTop[num];
		alpha = cg_overheadAlpha[num];
	}
	if (alpha <= 0.0f)
	{
		return;
	}
	const float fontScale = OVERHEAD_NAME_SCALE * scale;
	const float w = static_cast<float>(cgi_R_Font_StrLenPixels(name, cgs.media.qhFontMedium, fontScale));
	const float h = static_cast<float>(cgi_R_Font_HeightPixels(cgs.media.qhFontMedium, fontScale));
	const vec4_t c = { color[0], color[1], color[2], color[3] * alpha };
	// the font takes whole virtual units: round, don't truncate
	cgi_R_Font_DrawString(static_cast<int>(floorf(x - w / 2.0f + 0.5f)), static_cast<int>(floorf(y - h - scale + 0.5f)),
		name, c, cgs.media.qhFontMedium, -1, fontScale);
}

void CG_AddBlockPointBarEnt(const int entNum)
{
	if (cg_numBlockPointBarEnts >= MAX_BLOCKPOINT_BAR_ENTS)
	{
		return;
	}

	if (DistanceSquared(cg_entities[entNum].lerpOrigin, g_entities[0].client->renderInfo.eyePoint) <
		BLOCKPOINT_BAR_RANGE * BLOCKPOINT_BAR_RANGE)
	{
		cg_BlockPointBarEnts[cg_numBlockPointBarEnts++] = entNum;
	}
}

void CG_ClearBlockPointBarEnts()
{
	if (cg_numBlockPointBarEnts)
	{
		cg_numBlockPointBarEnts = 0;
		memset(&cg_BlockPointBarEnts, 0, MAX_BLOCKPOINT_BAR_ENTS);
	}
}

void CG_AddHealthBarEnt(const int entNum)
{
	if (cg_numHealthBarEnts >= MAX_HEALTH_BAR_ENTS)
	{
		return;
	}

	if (DistanceSquared(cg_entities[entNum].lerpOrigin, g_entities[0].client->renderInfo.eyePoint) < HEALTHBARRANGE *
		HEALTHBARRANGE)
	{
		cg_healthBarEnts[cg_numHealthBarEnts++] = entNum;
	}
}

void CG_ClearHealthBarEnts()
{
	if (cg_numHealthBarEnts)
	{
		cg_numHealthBarEnts = 0;
		memset(&cg_healthBarEnts, 0, MAX_HEALTH_BAR_ENTS);
	}
}

/*
================================================================================

CROSSHAIR

================================================================================
*/

extern Vehicle_t* G_IsRidingVehicle(const gentity_t* ent);

// The ship the player is flying, if he sits hidden inside one: its guns are what the crosshair is for then.
static const Vehicle_t* CG_PlayerInsideVehicle()
{
	if (cg_entities[0].gent && cg_entities[0].currentState.eFlags & EF_NODRAW)
	{
		return G_IsRidingVehicle(cg_entities[0].gent);
	}
	//(2026-12-14) a pilot driving a swoop in the open, with no gun in hand: its guns are aimed then
	if (cg_entities[0].gent && cg.snap && cg.snap->ps.weapon == WP_NONE)
	{
		const Vehicle_t* p_veh = G_IsRidingVehicle(cg_entities[0].gent);
		if (p_veh && p_veh->m_pPilot == cg_entities[0].gent && p_veh->m_pParentEntity && p_veh->m_pVehicleInfo
			&& p_veh->m_pVehicleInfo->weapon[0].ID > VEH_WEAPON_BASE)
		{
			return p_veh;
		}
	}
	return nullptr;
}

/*
=================
CG_DrawCrosshair
=================
*/
// SS_BLASTER (Jace 2026-10-31): the adaptive crosshair shows while the left hand pistol is aimed - walk + dash held
// (a shot about to go, or charging; game/wp_saber.cpp) or a shot's arm still out
extern qboolean WP_SaberBlasterAiming(const gentity_t* ent);
static qboolean CG_SaberBlasterAiming()
{
	const gentity_t* player = cg_entities[0].gent;

	if (!player || !player->client)
	{
		return qfalse;
	}
	const playerState_t* ps = &player->client->ps;
	if (ps->weapon != WP_SABER || ps->saberAnimLevel != SS_BLASTER)
	{
		return qfalse;
	}
	if (WP_SaberBlasterAiming(player))
	{
		return qtrue;
	}
	return (ps->torsoAnim == BOTH_FORCELIGHTNING || ps->torsoAnim == BOTH_FORCEGRIP_HOLD
		|| ps->torsoAnim == BOTH_FORCELIGHTNING_RELEASE) && ps->torsoAnimTimer > 0 ? qtrue : qfalse;
}

static void CG_DrawSaberTargetLock(float cx, float cy, float cw, float ch);
static void CG_DrawVehicleTargetLock(float cx, float cy, float cw, float ch);
static void CG_DrawGunTargetLock(float cx, float cy, float cw, float ch);
static void CG_DrawCrosshair(vec3_t world_point)
{
	float w = 0.0f, h = 0.0f;
	qboolean corona = qfalse;
	vec4_t ecolor = { 0 };
	float x = 0.0f, y = 0.0f;
	qhandle_t hShader = 0;
	float		chX = 0.0f, chY = 0.0f;

	const qboolean holding_block = ((cg.predictedPlayerState.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;
	const qboolean holding_block_and_attack = ((cg.predictedPlayerState.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse;
	const qboolean holding_sprint = ((cg.predictedPlayerState.PlayerEffectFlags & (1 << PEF_SPRINTING)) != 0) ? qtrue : qfalse;
	const qboolean holding_block_button = ((cg.predictedPlayerState.pm_flags & PMF_BLOCK_HELD) != 0) ? qtrue : qfalse;
	const qboolean holding_walking_button = ((cg.predictedPlayerState.pm_flags & PMF_WALKING_HELD) != 0) ? qtrue : qfalse;

	if (!cg_drawCrosshair.integer)
	{
		return;
	}

	//the adaptive crosshair hides it for a saber or empty hands; not in a ship, where those are not what is aimed
	const Vehicle_t* ship = CG_PlayerInsideVehicle();
	const auto in_ship = static_cast<qboolean>(ship != nullptr);

	if (cg_adaptiveCrosshair.integer == 1 && !in_ship &&
		(cg.snap->ps.weapon == WP_SABER) && !CG_SaberBlasterAiming()) // SS_BLASTER: shown while the pistol is aimed
	{
		if ((holding_block == qfalse &&
			holding_block_and_attack == qfalse) ||
			holding_sprint == qtrue)
		{
			// Don't show crosshair when using a saber (unless blocking) and we're not blocking or holding block and attack if adaptive crosshair is on
			return;
		}
	}

	if (cg_adaptiveCrosshair.integer == 1 && !in_ship &&
		(cg.snap->ps.weapon == WP_MELEE || cg.snap->ps.weapon == WP_NONE))
	{
		if ((holding_block_button == qfalse || holding_walking_button == qfalse) ||
			holding_sprint == qtrue)
		{
			// Don't show crosshair when using a MELEE and we're not HOLDING THE BLOCK BUTTON
			return;
		}
	}

	if (in_camera)
	{
		//no crosshair while in cutscenes
		return;
	}

	if (cg.zoomMode > 0 && cg.zoomMode < 3)
	{
		//not while scoped
		return;
	}

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && cg_saberLockCinematicCamera.integer)
	{
		return;
	}
	const gentity_t* crossEnt = &g_entities[g_crosshairEntNum];

	//set color based on what kind of ent is under crosshair
	if (cg.crosshairclientNum >= ENTITYNUM_WORLD)
	{
		ecolor[0] = ecolor[1] = ecolor[2] = 1.0f;
	}
	else if (cg_forceCrosshair && cg_crosshairForceHint.integer)
	{
		ecolor[0] = 0.2f;
		ecolor[1] = 0.5f;
		ecolor[2] = 1.0f;

		corona = qtrue;
	}
	else if (cg_crosshairIdentifyTarget.integer)
	{
		if (crossEnt->client)
		{
			if (crossEnt->client->ps.powerups[PW_CLOAKED])
			{
				//cloaked don't show up
				ecolor[0] = 1.0f; //R
				ecolor[1] = 1.0f; //G
				ecolor[2] = 1.0f; //B
			}
			else if (g_entities[0].client && (g_entities[0].client->playerTeam == TEAM_FREE || g_entities[0].client->
				playerTeam == TEAM_SOLO) ||
				crossEnt->client->playerTeam == TEAM_FREE ||
				crossEnt->client->playerTeam == TEAM_SOLO)
			{
				//evil player or target: everyone is red
				ecolor[0] = 1.0f; //R
				ecolor[1] = 0.1f; //G
				ecolor[2] = 0.1f; //B
			}
			else if (g_entities[0].client && g_entities[0].client->playerTeam == crossEnt->client->playerTeam)
			{
				//Allies are green unless we are on Free or Solo
				ecolor[0] = 0.0f; //R
				ecolor[1] = 1.0f; //G
				ecolor[2] = 0.0f; //B
			}
			else if (crossEnt->client->playerTeam == TEAM_NEUTRAL || g_entities[0].client && g_entities[0].client->
				playerTeam == TEAM_NEUTRAL)
			{
				//Neutrals are yellow unless they are on our team or we are on Free or Solo. If we are Neutral everyone is yellow.
				ecolor[0] = 1.0f; //R
				ecolor[1] = 1.0f; //G
				ecolor[2] = 0.1f; //B
			}
			else
			{
				//Enemies are red
				ecolor[0] = 1.0f; //R
				ecolor[1] = 0.1f; //G
				ecolor[2] = 0.1f; //B
			}
		}
		else if (crossEnt->s.weapon == WP_TURRET && crossEnt->svFlags & SVF_NONNPC_ENEMY)
		{
			// a turret
			if (crossEnt->noDamageTeam == TEAM_PLAYER)
			{
				// mine are green
				ecolor[0] = 0.0; //R
				ecolor[1] = 1.0; //G
				ecolor[2] = 0.0; //B
			}
			else
			{
				// hostile ones are red
				ecolor[0] = 1.0; //R
				ecolor[1] = 0.0; //G
				ecolor[2] = 0.0; //B
			}
		}
		else if (crossEnt->s.weapon == WP_TRIP_MINE)
		{
			// tripmines are red
			ecolor[0] = 1.0; //R
			ecolor[1] = 0.0; //G
			ecolor[2] = 0.0; //B
		}
		else if (crossEnt->flags & FL_RED_CROSSHAIR)
		{
			//special case flagged to turn crosshair red
			ecolor[0] = 1.0; //R
			ecolor[1] = 0.0; //G
			ecolor[2] = 0.0; //B
		}
		else
		{
			VectorCopy(crossEnt->startRGBA, ecolor);

			if (!ecolor[0] && !ecolor[1] && !ecolor[2])
			{
				// We don't want a black crosshair, so use white since it will show up better
				ecolor[0] = 1.0f; //R
				ecolor[1] = 1.0f; //G
				ecolor[2] = 1.0f; //B
			}
		}
	}
	else // cg_crosshairIdentifyTarget is not on, so make it white
	{
		ecolor[0] = ecolor[1] = ecolor[2] = 1.0f;
	}

	if (g_saberTargetLockEnt >= 0 && g_saberTargetLockEnt < ENTITYNUM_WORLD
		|| g_vehicleTargetLockEnt >= 0 && g_vehicleTargetLockEnt < ENTITYNUM_WORLD
		|| g_gunTargetLockEnt >= 0 && g_gunTargetLockEnt < ENTITYNUM_WORLD)
	{
		//the saber block or vehicle target lock holds an enemy (g_saberTargetLock)
		ecolor[0] = 1.0f;
		ecolor[1] = ecolor[2] = 0.0f;
	}

	ecolor[3] = 1.0;
	cgi_R_SetColor(ecolor);

	if (cg.forceCrosshairStartTime)
	{
		// both of these calcs will fade the corona in one direction
		if (cg.forceCrosshairEndTime)
		{
			ecolor[3] = (cg.time - cg.forceCrosshairEndTime) / 500.0f;
		}
		else
		{
			ecolor[3] = (cg.time - cg.forceCrosshairStartTime) / 300.0f;
		}

		// clamp
		if (ecolor[3] < 0)
		{
			ecolor[3] = 0;
		}
		else if (ecolor[3] > 1.0f)
		{
			ecolor[3] = 1.0f;
		}

		if (!cg.forceCrosshairEndTime)
		{
			// but for the other direction, we'll need to reverse it
			ecolor[3] = 1.0f - ecolor[3];
		}
	}

	if (corona) // we are pointing at a crosshair item
	{
		if (!cg.forceCrosshairStartTime)
		{
			// must have just happened because we are not fading in yet...start it now
			cg.forceCrosshairStartTime = cg.time;
			cg.forceCrosshairEndTime = 0;
		}
		if (cg.forceCrosshairEndTime)
		{
			// must have just gone over a force thing again...and we were in the process of fading out.  Set fade in level to the level where the fade left off
			cg.forceCrosshairStartTime = cg.time - (1.0f - ecolor[3]) * 300.0f;
			cg.forceCrosshairEndTime = 0;
		}
	}
	else // not pointing at a crosshair item
	{
		if (cg.forceCrosshairStartTime && !cg.forceCrosshairEndTime) // were currently fading in
		{
			// must fade back out, but we will have to set the fadeout time to be equal to the current level of faded-in-edness
			cg.forceCrosshairEndTime = cg.time - ecolor[3] * 500.0f;
		}
		if (cg.forceCrosshairEndTime && cg.time - cg.forceCrosshairEndTime > 500.0f)
			// not pointing at anything and fade out is totally done
		{
			// reset everything
			cg.forceCrosshairStartTime = 0;
			cg.forceCrosshairEndTime = 0;
		}
	}

	if (in_ship)
	{
		//the ship's own reticle if it has one, and bigger in any ship, as in MP
		hShader = CG_VehicleHudShader(ship->m_pVehicleInfo->crosshairShader);
		w = h = cg_crosshairSize.value * 2.0f;
	}
	else if (cg.snap->ps.weapon == WP_BLASTER_PISTOL && cg_entities[0].currentState.eFlags & EF2_DUAL_WEAPONS && cg_trueguns.
		integer)
	{
		w = h = cg_crosshairDualSize.value;
	}
	else if (cg.snap->ps.weapon == WP_DROIDEKA)
	{
		w = h = cg_crosshairDualSize.value;
	}
	else
	{
		w = h = cg_crosshairSize.value;
	}

	// pulse the size of the crosshair when picking up items
	float f = cg.time - cg.itemPickupBlendTime;
	if (f > 0 && f < ITEM_BLOB_TIME)
	{
		f /= ITEM_BLOB_TIME;
		w *= 1 + f;
		h *= 1 + f;
	}

	if (world_point && VectorLength(world_point))
	{
		if (!CG_WorldCoordToScreenCoordFloat(world_point, &x, &y))
		{
			//off screen, don't draw it
			cgi_R_SetColor(nullptr);
			return;
		}
		x -= 320; //????
		y -= 240; //????
	}
	else
	{
		x = cg_crosshairX.integer;
		y = cg_crosshairY.integer;
	}

	if (cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
	{
		if (!Q_stricmp("misc_panel_turret", g_entities[cg.snap->ps.viewEntity].classname))
		{
			// draws a custom crosshair that is twice as large as normal
			cgi_R_DrawStretchPic(x + cg.refdef.x + 320 - w,
				y + cg.refdef.y + 240 - h,
				w * 2, h * 2, 0, 0, 1, 1, cgs.media.turretCrossHairShader);
		}
	}
	else if (hShader)
	{
		cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0, 1, 1, hShader);
	}
	else if (cg.snap->ps.weapon == WP_BLASTER_PISTOL && cg_entities[0].currentState.eFlags & EF2_DUAL_WEAPONS &&
		cg_trueguns.integer)
	{
		cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0, 1, 1,
			cgs.media.crosshairShader[4]);
	}
	else if (cg.snap->ps.weapon == WP_DROIDEKA)
	{
		cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0, 1, 1,
			cgs.media.crosshairShader[4]);
	}
	else
	{
		if (cg_weaponcrosshairs.integer)
		{
			if (cg.snap->ps.weapon == WP_MELEE || cg.snap->ps.weapon == WP_NONE || cg.snap->ps.weapon == WP_SABER)
			{
				cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0,
					1, 1, cgs.media.crosshairShader[1]);
			}
			else if (cg.snap->ps.weapon == WP_REPEATER ||
				cg.snap->ps.weapon == WP_Z6_ROTARY_CANNON ||
				cg.snap->ps.weapon == WP_BLASTER)
			{
				cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0,
					1, 1, cgs.media.crosshairShader[2]);
			}
			else if (cg.snap->ps.weapon == WP_FLECHETTE ||
				cg.snap->ps.weapon == WP_CONCUSSION ||
				cg.snap->ps.weapon == WP_BOWCASTER ||
				cg.snap->ps.weapon == WP_DEMP2)
			{
				cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0,
					1, 1, cgs.media.crosshairShader[3]);
			}
			else if (cg.snap->ps.weapon == WP_BLASTER_PISTOL && cg_entities[0].currentState.eFlags & EF2_DUAL_WEAPONS &&
				cg_trueguns.integer)
			{
				cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0,
					1, 1, cgs.media.crosshairShader[4]);
			}
			else if (cg.snap->ps.weapon == WP_DROIDEKA)
			{
				cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0,
					1, 1, cgs.media.crosshairShader[4]);
			}
			else if (cg.snap->ps.weapon == WP_THERMAL ||
				cg.snap->ps.weapon == WP_DET_PACK ||
				cg.snap->ps.weapon == WP_TRIP_MINE)
			{
				cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0,
					1, 1, cgs.media.crosshairShader[5]);
			}
			else if (cg.snap->ps.weapon == WP_DISRUPTOR ||
				cg.snap->ps.weapon == WP_TUSKEN_RIFLE)
			{
				cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0,
					1, 1, cgs.media.crosshairShader[6]);
			}
			else if (cg.snap->ps.weapon == WP_BRYAR_PISTOL ||
				cg.snap->ps.weapon == WP_STUN_BATON ||
				cg.snap->ps.weapon == WP_SBD_PISTOL)
			{
				cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0,
					1, 1, cgs.media.crosshairShader[7]);
			}
			else if (cg.snap->ps.weapon == WP_ROCKET_LAUNCHER)
			{
				cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0,
					1, 1, cgs.media.crosshairShader[8]);
			}
			else
			{
				hShader = cgs.media.crosshairShader[cg_drawCrosshair.integer % NUM_CROSSHAIRS];

				cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0,
					1, 1, hShader);
			}
		}
		else
		{
			hShader = cgs.media.crosshairShader[cg_drawCrosshair.integer % NUM_CROSSHAIRS];

			cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0, 1, 1, hShader);
		}
	}

	chX = x + cg.refdef.x + 0.5 * (640 - w);
	chY = y + cg.refdef.y + 0.5 * (480 - h);
	CG_DrawSaberTargetLock(chX, chY, w, h); // saber block target lock brackets
	CG_DrawVehicleTargetLock(chX, chY, w, h); // vehicle target lock brackets
	CG_DrawGunTargetLock(chX, chY, w, h); // gun target lock brackets

	if (cg.forceCrosshairStartTime && cg_crosshairForceHint.integer) // drawing extra bits
	{
		ecolor[0] = ecolor[1] = ecolor[2] = (1 - ecolor[3]) * (sin(cg.time * 0.001f) * 0.08f + 0.35f);
		// don't draw full color
		ecolor[3] = 1.0f;

		cgi_R_SetColor(ecolor);

		w *= 2.0f;
		h *= 2.0f;

		cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5f * (640 - w), y + cg.refdef.y + 0.5f * (480 - h),
			w, h,
			0, 0, 1, 1,
			cgs.media.forceCoronaShader);
	}

	if (cg.predictedPlayerState.hackingTime)
	{ //hacking something
		CG_DrawHaqrBar(chX, chY - 50, w, h);
	}

	cgi_R_SetColor(nullptr);
}

/*
qboolean CG_WorldCoordToScreenCoord(vec3_t worldCoord, int *x, int *y)

  Take any world coord and convert it to a 2D virtual 640x480 screen coord
*/
qboolean CG_WorldCoordToScreenCoordFloat(vec3_t world_coord, float* x, float* y)
{
	vec3_t trans = {};

	const float px = tan(cg.refdef.fov_x * (M_PI / 360));
	const float py = tan(cg.refdef.fov_y * (M_PI / 360));

	VectorSubtract(world_coord, cg.refdef.vieworg, trans);

	constexpr float xc = 640 / 2.0;
	constexpr float yc = 480 / 2.0;

	// z = how far is the object in our forward direction
	const float z = DotProduct(trans, cg.refdef.viewaxis[0]);
	if (z <= 0.001)
		return qfalse;

	*x = xc - DotProduct(trans, cg.refdef.viewaxis[1]) * xc / (z * px);
	*y = yc - DotProduct(trans, cg.refdef.viewaxis[2]) * yc / (z * py);

	return qtrue;
}

qboolean CG_WorldCoordToScreenCoord(vec3_t world_coord, int* x, int* y)
{
	float x_f = 0.0f, y_f = 0.0f;

	if (CG_WorldCoordToScreenCoordFloat(world_coord, &x_f, &y_f))
	{
		*x = static_cast<int>(x_f);
		*y = static_cast<int>(y_f);
		return qtrue;
	}

	return qfalse;
}

qboolean CG_InFighter()
{
	if (cg.predictedPlayerState.m_iVehicleNum)
	{
		//I'm in a vehicle
		const centity_t* veh_cent = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];

		if (veh_cent
			&& veh_cent->m_pVehicle
			&& veh_cent->m_pVehicle->m_pVehicleInfo
			&& veh_cent->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
		{
			//I'm in a fighter
			return qtrue;
		}
	}
	return qfalse;
}

static qboolean CG_InATST()
{
	if (cg.predictedPlayerState.m_iVehicleNum)
	{
		//I'm in a vehicle
		const centity_t* veh_cent = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];
		if (veh_cent
			&& veh_cent->m_pVehicle
			&& veh_cent->m_pVehicle->m_pVehicleInfo
			&& veh_cent->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
		{
			//I'm in an atst
			return qtrue;
		}
	}
	return qfalse;
}

// I'm keeping the rocket tracking code separate for now since I may want to do different logic...but it still uses trace info from scanCrosshairEnt
//-----------------------------------------
static void CG_ScanForRocketLock()
//-----------------------------------------
{
	static qboolean temp_lock = qfalse;
	// this will break if anything else uses this locking code ( other than the player )

	const gentity_t* traceEnt = &g_entities[g_crosshairEntNum];

	if (!traceEnt || g_crosshairEntNum <= 0 || g_crosshairEntNum >= ENTITYNUM_WORLD || !traceEnt->client && traceEnt
		->s.
		weapon != WP_TURRET || !traceEnt->health
		|| traceEnt && traceEnt->client && traceEnt->client->ps.powerups[PW_CLOAKED])
	{
		// see how much locking we have
		const int dif = (cg.time - g_rocketLockTime) / (1200.0f / 8.0f);

		// 8 is full locking....also if we just traced onto the world,
		//	give them 1/2 second of slop before dropping the lock
		if (dif < 8 && g_rocketSlackTime + 500 < cg.time)
		{
			// didn't have a full lock and not in grace period, so drop the lock
			g_rocketLockTime = 0;
			g_rocketSlackTime = 0;
			temp_lock = qfalse;
		}

		if (g_rocketSlackTime + 500 >= cg.time && g_rocketLockEntNum < ENTITYNUM_WORLD)
		{
			// were locked onto an ent, aren't right now.....but still within the slop grace period
			//	keep the current lock amount
			g_rocketLockTime += cg.frametime;
		}

		if (!temp_lock && g_rocketLockEntNum < ENTITYNUM_WORLD && dif >= 8)
		{
			temp_lock = qtrue;

			if (g_rocketLockTime + 1200 < cg.time)
			{
				g_rocketLockTime = cg.time - 1200; // doh, hacking the time so the targetting still gets drawn full
			}
		}

		// keep locking to this thing for one second after it gets out of view
		if (g_rocketLockTime + 2000.0f < cg.time)
			// since time was hacked above, I'm compensating so that 2000ms is really only 1000ms
		{
			// too bad, you had your chance
			g_rocketLockEntNum = ENTITYNUM_NONE;
			g_rocketSlackTime = 0;
			g_rocketLockTime = 0;
		}
	}
	else
	{
		temp_lock = qfalse;

		if (g_rocketLockEntNum >= ENTITYNUM_WORLD)
		{
			if (g_rocketSlackTime + 500 < cg.time)
			{
				// we just locked onto something, start the lock at the current time
				g_rocketLockEntNum = g_crosshairEntNum;
				g_rocketLockTime = cg.time;
				g_rocketSlackTime = cg.time;
			}
		}
		else
		{
			if (g_rocketLockEntNum != g_crosshairEntNum)
			{
				g_rocketLockTime = cg.time;
			}

			// may as well always set this when we can potentially lock to something
			g_rocketSlackTime = cg.time;
			g_rocketLockEntNum = g_crosshairEntNum;
		}
	}
}

/*
=================
CG_ScanForCrosshairEntity
=================
*/
extern Vehicle_t* G_IsRidingVehicle(const gentity_t* ent);
extern float forcePushPullRadius[];

// How far ahead of a ship the crosshair looks for what is under it (on foot: 4096).
constexpr auto SHIP_CROSSHAIR_RANGE = 32768.0f;

extern qboolean WP_PlayerAimRay(const gentity_t* ent, vec3_t start, vec3_t dir); // g_weapon.cpp
static void CG_ScanForCrosshairEntity(const qboolean scanAll)
{
	trace_t trace;
	const gentity_t* traceEnt = nullptr;
	vec3_t start = {}, end = {};
	int ignoreEnt = cg.snap->ps.clientNum;
	const Vehicle_t* p_veh = nullptr;
	float range = 4096; //was 8192

	cg_forceCrosshair = qfalse;
	if (cg_entities[0].gent && cg_entities[0].gent->client)
		// <-Mike said it should always do this   //if (cg_crosshairForceHint.integer &&
	{
		//try to check for force-affectable stuff first
		vec3_t d_f = {}, d_rt = {}, d_up = {};

		// If you're riding a vehicle and not being drawn.
		if ((p_veh = CG_PlayerInsideVehicle()) != nullptr)
		{
			//the trace starts inside the ship
			ignoreEnt = p_veh->m_pParentEntity->s.number;
			VectorCopy(cg_entities[p_veh->m_pParentEntity->s.number].lerpOrigin, start);
			AngleVectors(cg_entities[p_veh->m_pParentEntity->s.number].lerpAngles, d_f, d_rt, d_up);
		}
		else
		{
			VectorCopy(g_entities[0].client->renderInfo.eyePoint, start);
			AngleVectors(cg_entities[0].lerpAngles, d_f, d_rt, d_up);
		}

		VectorMA(start, 2048, d_f, end); //4028 is max for mind trick

		//YES!  This is very very bad... but it works!  James made me do it.  Really, he did.  Blame James.
		gi.trace(&trace, start, vec3_origin, vec3_origin, end,
			ignoreEnt, MASK_OPAQUE | CONTENTS_SHOTCLIP | CONTENTS_BODY | CONTENTS_ITEM | CONTENTS_TERRAIN,
			G2_NOCOLLIDE, 10);
		// ); took out CONTENTS_SOLID| so you can target people through glass.... took out CONTENTS_CORPSE so disintegrated guys aren't shown, could just remove their body earlier too...

		if (trace.entityNum < ENTITYNUM_WORLD)
		{
			//hit something
			traceEnt = &g_entities[trace.entityNum];
			if (traceEnt)
			{
				// Check for mind trickable-guys
				if (traceEnt->client)
				{
					//is a client
					if (cg_entities[0].gent->client->ps.forcePowerLevel[FP_TELEPATHY] && traceEnt->health > 0 &&
						VALIDSTRING(traceEnt->behaviorSet[BSET_MINDTRICK]))
					{
						//I have the ability to mind-trick and he is alive and he has a mind trick script
						//NOTE: no need to check range since it's always 2048
						cg_forceCrosshair = qtrue;
					}
				}
				// No?  Check for force-push/pullable doors and func_statics
				else if (traceEnt->s.eType == ET_MOVER)
				{
					//hit a mover
					if (!Q_stricmp("func_door", traceEnt->classname))
					{
						//it's a func_door
						if (traceEnt->spawnflags & 2/*MOVER_FORCE_ACTIVATE*/)
						{
							//it's force-usable
							if (cg_entities[0].gent->client->ps.forcePowerLevel[FP_PULL] || cg_entities[0].gent->client
								->ps.forcePowerLevel[FP_PUSH])
							{
								//player has push or pull
								float max_range = 0.0f;
								if (cg_entities[0].gent->client->ps.forcePowerLevel[FP_PULL] > cg_entities[0].gent->
									client->ps.forcePowerLevel[FP_PUSH])
								{
									//use the better range
									max_range = forcePushPullRadius[cg_entities[0].gent->client->ps.forcePowerLevel[
										FP_PULL]];
								}
								else
								{
									//use the better range
									max_range = forcePushPullRadius[cg_entities[0].gent->client->ps.forcePowerLevel[
										FP_PUSH]];
								}
								if (max_range >= trace.fraction * 2048)
								{
									//actually close enough to use one of our force powers on it
									cg_forceCrosshair = qtrue;
								}
							}
						}
					}
					else if (!Q_stricmp("func_static", traceEnt->classname))
					{
						//it's a func_static
						if (traceEnt->spawnflags & 1/*F_PUSH*/ && traceEnt->spawnflags & 2/*F_PULL*/)
						{
							//push or pullable
							float max_range = 0.0f;
							if (cg_entities[0].gent->client->ps.forcePowerLevel[FP_PULL] > cg_entities[0].gent->client->
								ps.forcePowerLevel[FP_PUSH])
							{
								//use the better range
								max_range = forcePushPullRadius[cg_entities[0].gent->client->ps.forcePowerLevel[
									FP_PULL]];
							}
							else
							{
								//use the better range
								max_range = forcePushPullRadius[cg_entities[0].gent->client->ps.forcePowerLevel[
									FP_PUSH]];
							}
							if (max_range >= trace.fraction * 2048)
							{
								//actually close enough to use one of our force powers on it
								cg_forceCrosshair = qtrue;
							}
						}
						else if (traceEnt->spawnflags & 1/*F_PUSH*/)
						{
							//pushable only
							if (forcePushPullRadius[cg_entities[0].gent->client->ps.forcePowerLevel[FP_PUSH]] >= trace.
								fraction * 2048)
							{
								//actually close enough to use force push on it
								cg_forceCrosshair = qtrue;
							}
						}
						else if (traceEnt->spawnflags & 2/*F_PULL*/)
						{
							//pullable only
							if (forcePushPullRadius[cg_entities[0].gent->client->ps.forcePowerLevel[FP_PULL]] >= trace.
								fraction * 2048)
							{
								//actually close enough to use force pull on it
								cg_forceCrosshair = qtrue;
							}
						}
					}
				}
			}
		}
	}
	if (!cg_forceCrosshair)
	{
		if (cg_dynamicCrosshair.integer)
		{
			//100% accurate
			vec3_t d_f = {}, d_rt = {}, d_up = {};
			// If you're riding a vehicle and not being drawn.
			if ((p_veh = CG_PlayerInsideVehicle()) != nullptr)
			{
				//the trace starts inside the ship
				ignoreEnt = p_veh->m_pParentEntity->s.number;
				VectorCopy(cg_entities[p_veh->m_pParentEntity->s.number].lerpOrigin, start);
				AngleVectors(cg_entities[p_veh->m_pParentEntity->s.number].lerpAngles, d_f, d_rt, d_up);
				range = SHIP_CROSSHAIR_RANGE;
			}
			else if (cg.snap->ps.weapon == WP_NONE || cg.snap->ps.weapon == WP_SABER || cg.snap->ps.weapon ==
				WP_STUN_BATON)
			{
				if (cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
				{
					//in camera ent view
					ignoreEnt = cg.snap->ps.viewEntity;
					if (g_entities[cg.snap->ps.viewEntity].client)
					{
						VectorCopy(g_entities[cg.snap->ps.viewEntity].client->renderInfo.eyePoint, start);
					}
					else
					{
						VectorCopy(cg_entities[cg.snap->ps.viewEntity].lerpOrigin, start);
					}
					AngleVectors(cg_entities[cg.snap->ps.viewEntity].lerpAngles, d_f, d_rt, d_up);
				}
				else
				{
					VectorCopy(g_entities[0].client->renderInfo.eyePoint, start);
					AngleVectors(cg_entities[0].lerpAngles, d_f, d_rt, d_up);
				}
			}
			else
			{
				AngleVectors(cg_entities[0].lerpAngles, d_f, d_rt, d_up);
				// g_aimConverge: the shot goes at what is in the middle of the screen - the crosshair marks that point
				// (before: where a shot along the view angles from the muzzle of the moment would land; DH 2026-12-01)
				if (!WP_PlayerAimRay(&g_entities[0], start, d_f))
				{
					calcmuzzlePoint(&g_entities[0], d_f, start, 0);
				}
			}
			//VectorCopy( g_entities[0].client->renderInfo.muzzlePoint, start );
			//FIXME: increase this?  Increase when zoom in?
			VectorMA(start, range, d_f, end);
		}
		else
		{
			//old way
			VectorCopy(cg.refdef.vieworg, start);
			//FIXME: increase this?  Increase when zoom in?
			VectorMA(start, 131072, cg.refdef.viewaxis[0], end); //was 8192
		}
		//YES!  This is very very bad... but it works!  James made me do it.  Really, he did.  Blame James.
		gi.trace(&trace, start, vec3_origin, vec3_origin, end,
			ignoreEnt, MASK_OPAQUE | CONTENTS_TERRAIN | CONTENTS_SHOTCLIP | CONTENTS_BODY | CONTENTS_ITEM,
			G2_NOCOLLIDE, 10);
		// ); took out CONTENTS_SOLID| so you can target people through glass.... took out CONTENTS_CORPSE so disintegrated guys aren't shown, could just remove their body earlier too...

		//FIXME: pick up corpses
		if (trace.startsolid || trace.allsolid)
		{
			// trace should not be allowed to pick up anything if it started solid.  I tried actually moving the trace start back, which also worked,
			//	but the dynamic cursor drawing caused it to render around the clip of the gun when I pushed the blaster all the way into a wall.
			//	It looked quite horrible...but, if this is bad for some reason that I don't know
			trace.entityNum = ENTITYNUM_NONE;
		}

		traceEnt = &g_entities[trace.entityNum];
	}
	//draw crosshair at endpoint
	CG_DrawCrosshair(trace.endpos);

	g_crosshairEntNum = trace.entityNum;
	g_crosshairEntDist = range * trace.fraction;

	if (!traceEnt)
	{
		//not looking at anything
		g_crosshairSameEntTime = 0;
		g_crosshairEntTime = 0;
	}
	else
	{
		//looking at a valid ent
		//store the distance
		if (trace.entityNum != g_crosshairEntNum)
		{
			//new crosshair ent
			g_crosshairSameEntTime = 0;
		}
		else if (g_crosshairEntDist < 256)
		{
			//close enough to start counting how long you've been looking
			g_crosshairSameEntTime += cg.frametime;
		}
		//remember the last time you looked at the person
		g_crosshairEntTime = cg.time;
	}

	if (!traceEnt)
	{
		if (traceEnt && scanAll)
		{
		}
		else
		{
			return;
		}
	}

	// if the player is in fog, don't show it
	const int content = cgi_CM_PointContents(trace.endpos, 0);
	if (content & CONTENTS_FOG)
	{
		return;
	}

	// if the player is cloaked, don't show it
	if (cg_entities[trace.entityNum].currentState.powerups & 1 << PW_CLOAKED)
	{
		return;
	}

	// update the fade timer
	if (cg.crosshairclientNum != trace.entityNum)
	{
		infoStringCount = 0;
	}

	cg.crosshairclientNum = trace.entityNum;
	cg.crosshairClientTime = cg.time;
}

static void CG_DrawCrosshairItem()
{
	constexpr qboolean scan_all = qfalse;

	if (!cg_DrawCrosshairItem.integer)
	{
		return;
	}

	if (in_camera)
	{
		return;
	}

	CG_ScanForCrosshairEntity(scan_all);

	if (cg_entities[cg.crosshairclientNum].currentState.eType == ET_ITEM)
	{
		vec3_t diff = {};
		VectorSubtract(cg_entities[cg.crosshairclientNum].lerpOrigin, cg.refdef.vieworg, diff);

		float distSq = VectorLengthSquared(diff);

		// Only show hint if within 256 units
		if (distSq < (256.0f * 256.0f))
		{
			CG_DrawPic(50, 285, 32, 32, cgs.media.useableHint);
			return;
		}
	}

	cgi_R_SetColor(nullptr);
}

/*
=====================
CG_DrawCrosshairNames
=====================
*/
static const char* GetFullName(const gentity_t* self)
{
	if (!self || !self->client)
	{
		return "";
	}

	if (self->fullName && self->fullName[0])
	{
		return self->fullName;
	}
	return "";
}

static void CG_DrawCrosshairBackupNames()
{
	constexpr qboolean scan_all = qfalse;

	if (in_camera)
	{
		return;
	}
	if (!cg_drawCrosshairNames.integer)
	{
		return;
	}

	CG_ScanForCrosshairEntity(scan_all);

	if (g_crosshairEntNum <= 0 || g_crosshairEntNum >= MAX_GENTITIES)
	{
		return;
	}
	gentity_t* CrosshairEnt = &g_entities[g_crosshairEntNum];

	if (!CrosshairEnt || !CrosshairEnt->client)
	{
		return;
	}

	if (CrosshairEnt->health <= 0)
	{
		return;
	}

	if (CrosshairEnt->client->ps.powerups[PW_CLOAKED])
	{
		return;
	}

	vec3_t diff = {};
	VectorSubtract(cg_entities[g_crosshairEntNum].lerpOrigin, cg.refdef.vieworg, diff);

	centity_t* cent = &cg_entities[g_crosshairEntNum];

	// drawn over the head with the overhead bars' anchor, scale and fade (CG_DrawOverheadName)

	vec4_t color = { 1.0f, 1.0f, 1.0f, 1.0f };

	if (cg_crosshairIdentifyTarget.integer)
	{
		float distSq = VectorLengthSquared(diff);

		if (distSq < (256.0f * 256.0f))
		{
			if (CrosshairEnt->client)
			{
				switch (CrosshairEnt->client->NPC_class)
				{
				case CLASS_REBEL:
					if (Q_stricmp("rosh_penin_noforce", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Rosh Penin"), color);
					}
					else if (Q_stricmp("rosh_penin", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Jedi Rosh"), color);
					}
					else if (Q_stricmp("rosh_dark", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Dark Rosh"), color);
					}
					else if (Q_stricmp("chewie", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Chewbacca"), color);
					}
					else if (Q_stricmp("chewie_cin", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Chewbacca"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Rebel"), color);
					}
					break;
				case CLASS_JEDI:
					if (Q_stricmp("rosh_penin_noforce", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Rosh Penin"), color);
					}
					else if (Q_stricmp("rosh_penin", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Jedi Rosh"), color);
					}
					else if (Q_stricmp("rosh_dark", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Dark Rosh"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Jedi Knight"), color);
					}
					break;
				case CLASS_KYLE:
					if (Q_stricmp("kyle", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("kyle Katarn"), color);
					}
					else if (Q_stricmp("kyle2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("kyle Katarn"), color);
					}
					else if (Q_stricmp("Kyle_boss", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("kyle Katarn"), color);
					}
					else if (Q_stricmp("KyleJK2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("kyle Katarn"), color);
					}
					else if (Q_stricmp("Kyle_JKA", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("kyle Katarn"), color);
					}
					else if (Q_stricmp("Kyle_MOD", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("kyle Katarn"), color);
					}
					else if (Q_stricmp("jedi_kyle", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Master Katarn"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Jedi Master"), color);
					}
					break;
				case CLASS_WOOKIE:
					CG_DrawOverheadName(cent, va("Chewie"), color);
					break;
				case CLASS_YODA:
					CG_DrawOverheadName(cent, va("Master Yoda"), color);
					break;
				case CLASS_LUKE:
					if (Q_stricmp("luke", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Luke Skywalker"), color);
					}
					else if (Q_stricmp("luke2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Luke Skywalker"), color);
					}
					else if (Q_stricmp("Luke_JKA1", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Luke Skywalker"), color);
					}
					else if (Q_stricmp("Luke_JKA2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Luke Skywalker"), color);
					}
					else if (Q_stricmp("LukeJK2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Luke Skywalker"), color);
					}
					else if (Q_stricmp("Luke_MOD1", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Luke Skywalker"), color);
					}
					else if (Q_stricmp("Luke_MOD2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Luke Skywalker"), color);
					}
					else if (Q_stricmp("Luke_EOC1", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Luke Skywalker"), color);
					}
					else if (Q_stricmp("Luke_EOC2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Luke Skywalker"), color);
					}
					else if (Q_stricmp("jedi_luke", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Master Skywalker"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Jedi GrandMaster"), color);
					}
					break;
				case CLASS_JAN:
					CG_DrawOverheadName(cent, va("Jan Ors"), color);
					break;
				case CLASS_MONMOTHA:
					CG_DrawOverheadName(cent, va("Monmothma"), color);
					break;
				case CLASS_MORGANKATARN:
					CG_DrawOverheadName(cent, va("Morgan Katarn"), color);
					break;
				case CLASS_GONK:
					if (Q_stricmp("gonk", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("gonk"), color);
					}
					else if (Q_stricmp("gonk2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("gonk"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("gonk"), color);
					}
					break;
				case CLASS_CLONETROOPER:
					CG_DrawOverheadName(cent, va("CloneTrooper"), color);
					break;
				case CLASS_STORMCOMMANDO:
					CG_DrawOverheadName(cent, va("StormCommando"), color);
					break;
				case CLASS_OBJECT:
					//
					break;
				case CLASS_STORMTROOPER:
					if (Q_stricmp("human_merc", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("human_merc_bow", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("human_merc_rep", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("human_merc_flc", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("human_merc_cnc", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("human_merc2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("human_merc_bow2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("human_merc_rep2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("human_merc_flc2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("human_merc_key", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Mercenary"), color);
					}
					else if (Q_stricmp("lannik_racto", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("lannik racto"), color);
					}
					else if (Q_stricmp("STCommander", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Storm Commander"), color);
					}
					else if (Q_stricmp("STOfficer", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("STOfficer2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Storm Officer"), color);
					}
					else if (Q_stricmp("StormPilot", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("StormPilot2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Storm Pilot"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Stormtrooper"), color);
					}
					break;
				case CLASS_SWAMPTROOPER:
					CG_DrawOverheadName(cent, va("Swamptrooper"), color);
					break;
				case CLASS_IMPWORKER:
					CG_DrawOverheadName(cent, va("ImpWorker"), color);
					break;
				case CLASS_IMPERIAL:
					if (Q_stricmp("Galak", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Galak"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Imperial"), color);
					}
					break;
				case CLASS_GALAKMECH:
					CG_DrawOverheadName(cent, va("GalakMech"), color);
					break;
				case CLASS_SHADOWTROOPER:
					CG_DrawOverheadName(cent, va("Shadowtrooper"), color);
					break;
				case CLASS_COMMANDO:
					CG_DrawOverheadName(cent, va("Commando"), color);
					break;
				case CLASS_TAVION:
					if (Q_stricmp("Tavion", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Master Tavion"), color);
					}
					else if (Q_stricmp("Tavion2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Darth Tavion"), color);
					}
					else if (Q_stricmp("Sith6", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Tavion"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Sith Boss"), color);
					}
					break;
				case CLASS_ALORA:
					if (Q_stricmp("alora", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Master alora"), color);
					}
					else if (Q_stricmp("Sith5", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Alora"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Sith Warrior"), color);
					}
					break;
				case CLASS_DESANN:
					if (Q_stricmp("Desann", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Lord Desann"), color);
					}
					else if (Q_stricmp("Sith7", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Desann"), color);
					}
					else if (Q_stricmp("Darth_Vader", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Darth Vader"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Sith Master"), color);
					}
					break;
				case CLASS_VADER:
					if (Q_stricmp("Darth Vader", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Lord Vader"), color);
					}
					else if (Q_stricmp("Darth_Vader", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Darth Vader"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Darth Vader"), color);
					}
					break;
				case CLASS_REBORN:
					if (Q_stricmp("human_merc", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("scout"), color);
					}
					else if (Q_stricmp("cultist_saber2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_throw2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_med2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_med_throw2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_strong2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_strong_throw2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_all2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("Sith1", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("Sith2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_all_throw2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Dark cultist"), color);
					}
					else if (Q_stricmp("cultist_saber", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_throw", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_med", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_med_throw", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_strong", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_strong_throw", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_all", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_all_throw", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Dark Cultist"), color);
					}
					else if (Q_stricmp("Sith3", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("RebornChiss"), color);
					}
					else if (Q_stricmp("cultist", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Cultist Commando"), color);
					}
					else if (Q_stricmp("RebornBoss", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn Boss"), color);
					}
					else if (Q_stricmp("Sith8", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn Boss"), color);
					}
					else if (Q_stricmp("Sith9", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn Rodian"), color);
					}
					else if (Q_stricmp("RebornRodian", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn"), color);
					}
					else if (Q_stricmp("Sith10", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn Trandoshan"), color);
					}
					else if (Q_stricmp("RebornTrandoshan", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn"), color);
					}
					else if (Q_stricmp("Sith11", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn Acrobat"), color);
					}
					else if (Q_stricmp("RebornAcrobat", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn Acrobat"), color);
					}
					else if (Q_stricmp("Sith12", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn Fencer"), color);
					}
					else if (Q_stricmp("RebornFencer", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn Fencer"), color);
					}
					else if (Q_stricmp("rosh_penin_noforce", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Rosh Penin"), color);
					}
					else if (Q_stricmp("rosh_penin", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Jedi Rosh"), color);
					}
					else if (Q_stricmp("Sith4", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Dark Rosh"), color);
					}
					else if (Q_stricmp("rosh_dark", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Dark Rosh"), color);
					}
					else if (Q_stricmp("RebornForceUser", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn ForceUser"), color);
					}
					else if (Q_stricmp("RebornWeequay", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn"), color);
					}
					else if (Q_stricmp("Reborn", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn"), color);
					}
					else if (Q_stricmp("reborn_dual", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn"), color);
					}
					else if (Q_stricmp("reborn_dual2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn"), color);
					}
					else if (Q_stricmp("reborn_new", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("reborn_new2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("reborn_staff", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("reborn_staff2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn"), color);
					}
					else if (Q_stricmp("DKothos", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("DKothos"), color);
					}
					else if (Q_stricmp("VKothos", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("VKothos"), color);
					}
					else if (Q_stricmp("RebornMaster", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("RebornMasterDual", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("RebornMasterStaff", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn Master"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Sith"), color);
					}
					break;
				case CLASS_BOBAFETT:
					CG_DrawOverheadName(cent, va("Bobafett"), color);
					break;
				case CLASS_MANDO:
					if (Q_stricmp("human_merc2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Mandolorian"), color);
					}
					else if (Q_stricmp("human_merc_bow2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Mandolorian"), color);
					}
					else if (Q_stricmp("human_merc_rep2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Mandolorian"), color);
					}
					else if (Q_stricmp("human_merc_flc2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Mandolorian"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Mandolorian"), color);
					}
					break;
				case CLASS_ATST:
					CG_DrawOverheadName(cent, va("Vehicle"), color);
					break;
				case CLASS_CLAW:
					CG_DrawOverheadName(cent, va("Animal"), color);
					break;
				case CLASS_FISH:
					CG_DrawOverheadName(cent, va("Animal"), color);
					break;
				case CLASS_FLIER2:
					CG_DrawOverheadName(cent, va("Animal"), color);
					break;
				case CLASS_GLIDER:
					CG_DrawOverheadName(cent, va("Animal"), color);
					break;
				case CLASS_HOWLER:
					CG_DrawOverheadName(cent, va("Howler"), color);
					break;
				case CLASS_MINEMONSTER:
					CG_DrawOverheadName(cent, va("MineMonster"), color);
					break;
				case CLASS_LIZARD:
					CG_DrawOverheadName(cent, va("Animal"), color);
					break;
				case CLASS_SWAMP:
					CG_DrawOverheadName(cent, va("Animal"), color);
					break;
				case CLASS_RANCOR:
					CG_DrawOverheadName(cent, va("Rancor"), color);
					break;
				case CLASS_WAMPA:
					CG_DrawOverheadName(cent, va("Wampa"), color);
					break;
				case CLASS_VEHICLE:
					CG_DrawOverheadName(cent, va("Vehicle"), color);
					break;
				case CLASS_BESPIN_COP:
					CG_DrawOverheadName(cent, va("Bespin Cop"), color);
					break;
				case CLASS_LANDO:
					CG_DrawOverheadName(cent, va("Lando"), color);
					break;
				case CLASS_PRISONER:
					CG_DrawOverheadName(cent, va("Prisoner"), color);
					break;
				case CLASS_GALAK:
					CG_DrawOverheadName(cent, va("Galak"), color);
					break;
				case CLASS_GRAN:
					CG_DrawOverheadName(cent, va("Gran"), color);
					break;
				case CLASS_REELO:
					CG_DrawOverheadName(cent, va("Reelo"), color);
					break;
				case CLASS_MURJJ:
					CG_DrawOverheadName(cent, va("Murjj"), color);
					break;
				case CLASS_RODIAN:
					CG_DrawOverheadName(cent, va("Rodian"), color);
					break;
				case CLASS_TRANDOSHAN:
					CG_DrawOverheadName(cent, va("Trandoshan"), color);
					break;
				case CLASS_UGNAUGHT:
					CG_DrawOverheadName(cent, va("Ugnaught"), color);
					break;
				case CLASS_WEEQUAY:
					CG_DrawOverheadName(cent, va("Weequay"), color);
					break;
				case CLASS_BARTENDER:
					CG_DrawOverheadName(cent, va("Bartender"), color);
					break;
				case CLASS_JAWA:
					CG_DrawOverheadName(cent, va("Jawa"), color);
					break;
				case CLASS_REMOTE:
					CG_DrawOverheadName(cent, va("Remote Droid"), color);
					break;
				case CLASS_SEEKER:
					CG_DrawOverheadName(cent, va("Seeker Droid"), color);
					break;
				case CLASS_PROTOCOL:
					CG_DrawOverheadName(cent, va("Protocol Droid"), color);
					break;
				case CLASS_R2D2:
					CG_DrawOverheadName(cent, va("R2 Astromech Droid"), color);
					break;
				case CLASS_PROBE:
					CG_DrawOverheadName(cent, va("Probe Droid"), color);
					break;
				case CLASS_R5D2:
					CG_DrawOverheadName(cent, va("R5 Astromech Droid"), color);
					break;
				case CLASS_ASSASSIN_DROID:
					CG_DrawOverheadName(cent, va("Assassin droid"), color);
					break;
				case CLASS_SABER_DROID:
					CG_DrawOverheadName(cent, va("Saber Droid"), color);
					break;
				case CLASS_TUSKEN:
					CG_DrawOverheadName(cent, va("Tusken"), color);
					break;
				case CLASS_MARK1:
					CG_DrawOverheadName(cent, va("Droid"), color);
					break;
				case CLASS_MARK2:
					CG_DrawOverheadName(cent, va("Droid"), color);
					break;
				case CLASS_DROIDEKA:
					if (Q_stricmp("Droideka_trooper", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Droideka"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Droideka"), color);
					}
					break;
				case CLASS_BATTLEDROID:
					if (Q_stricmp("Battle_Trooper", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Battle Droid"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Battle Droid"), color);
					}
					break;
				case CLASS_SBD:
					if (Q_stricmp("SBD_Trooper", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Super Battle Droid"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Super Battle Droid"), color);
					}
					break;
				default:
					CG_DrawOverheadName(cent, va("Unknown"), color);
					break;
				}
				VectorCopy4(colorTable[CT_WHITE], color);
			}
		}
	}
}

static void CG_DrawCrosshairNames(void)
{
	constexpr qboolean scan_all = qfalse;

	if (in_camera)
	{
		return;
	}
	if (!cg_drawCrosshairNames.integer)
	{
		return;
	}

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING))
	{
		return;
	}

	CG_ScanForCrosshairEntity(scan_all);

	if (g_crosshairEntNum <= 0 || g_crosshairEntNum >= MAX_GENTITIES)
	{
		return;
	}
	gentity_t* CrosshairEnt = &g_entities[g_crosshairEntNum];

	if (!CrosshairEnt || !CrosshairEnt->client)
	{
		return;
	}

	if (CrosshairEnt->health <= 0)
	{
		return;
	}

	if (CrosshairEnt->client->ps.powerups[PW_CLOAKED])
	{
		return;
	}

	// SJE: names (and the backup names) only for a character within 256 units of the view
	if (DistanceSquared(cg_entities[g_crosshairEntNum].lerpOrigin, cg.refdef.vieworg) > 256.0f * 256.0f)
	{
		return;
	}

	const char* name = GetFullName(CrosshairEnt);

	if (!name || !name[0])
	{
		CG_DrawCrosshairBackupNames();
		return;
	}

	vec3_t diff = {};
	VectorSubtract(cg_entities[g_crosshairEntNum].lerpOrigin, cg.refdef.vieworg, diff);

	centity_t* cent = &cg_entities[g_crosshairEntNum];

	// drawn over the head with the overhead bars' anchor, scale and fade (CG_DrawOverheadName)

	vec4_t color = { 1.0f, 1.0f, 1.0f, 1.0f };

	if (cg_crosshairIdentifyTarget.integer)
	{
		float distSq = VectorLengthSquared(diff);

		if (distSq < (256.0f * 256.0f))
		{
			if (CrosshairEnt->client && name)
			{
				switch (CrosshairEnt->client->playerTeam)
				{
				case TEAM_ENEMY:
					VectorCopy4(colorTable[CT_RED], color);
					break;

				case TEAM_NEUTRAL:
					VectorCopy4(colorTable[CT_WHITE], color);
					break;

				case TEAM_PLAYER:
					VectorCopy4(colorTable[CT_GREEN], color);
					break;

				case TEAM_SOLO:
					VectorCopy4(colorTable[CT_BLUE], color);
					break;

				case TEAM_FREE:
					VectorCopy4(colorTable[CT_YELLOW], color);
					break;

				default:
					VectorCopy4(colorTable[CT_WHITE], color);
					break;
				}
			}
		}
	}

	CG_DrawOverheadName(cent, name, color);
}

//--------------------------------------------------------------
static void CG_DrawActivePowers()
//--------------------------------------------------------------
{
	constexpr int icon_size = 20;
	constexpr int icon_size2 = 10;
	constexpr int icon_size3 = 60;
	constexpr int startx = icon_size2 * 2 + 16;
	constexpr int starty = SCREEN_HEIGHT - icon_size3 * 2;

	constexpr int endx = icon_size;
	constexpr int endy = icon_size;

	if (cg.zoomMode)
	{
		//don't display over zoom mask
		return;
	}

	//additionally, draw an icon force force rage recovery
	if (cg.snap->ps.forceRageRecoveryTime > cg.time)
	{
		CG_DrawPic(startx, starty, endx, endy, cgs.media.rageRecShader);
	}
}

//--------------------------------------------------------------
static void CG_DrawRocketLocking(const int lock_ent_num)
//--------------------------------------------------------------
{
	const gentity_t* gent = &g_entities[lock_ent_num];

	if (!gent)
	{
		return;
	}

	int cx = 0, cy = 0;
	vec3_t org = {};

	VectorCopy(gent->currentOrigin, org);
	org[2] += (gent->mins[2] + gent->maxs[2]) * 0.5f;

	if (CG_WorldCoordToScreenCoord(org, &cx, &cy))
	{
		static int old_dif = 0;
		// we care about distance from enemy to eye, so this is good enough
		float sz = Distance(gent->currentOrigin, cg.refdef.vieworg) / 1024.0f;

		if (cg.zoomMode > 0)
		{
			if (cg.overrides.active & CG_OVERRIDE_FOV)
			{
				sz -= (cg.overrides.fov - cg_zoomFov) / 80.0f;
			}
			else if (!cg.renderingThirdPerson && (cg_trueguns.integer || cg.snap->ps.weapon == WP_SABER
				|| cg.snap->ps.weapon == WP_MELEE) && cg_truefov.value)
			{
				sz -= (cg_truefov.value - cg_zoomFov) / 80.0f;
			}
			else
			{
				sz -= (cg_fov.value - cg_zoomFov) / 80.0f;
			}
		}

		if (sz > 1.0f)
		{
			sz = 1.0f;
		}
		else if (sz < 0.0f)
		{
			sz = 0.0f;
		}

		sz = (1.0f - sz) * (1.0f - sz) * 32 + 6;

		if (cg.predictedPlayerState.m_iVehicleNum)
		{
			sz *= 2.0f;
		}

		vec4_t color = { 0.0f, 0.0f, 0.0f, 0.0f };

		cy += sz * 0.5f;

		// well now, take our current lock time and divide that by 8 wedge slices to get the current lock amount
		int dif = (cg.time - g_rocketLockTime) / (1200.0f / 8.0f);

		if (dif < 0)
		{
			old_dif = 0;
			return;
		}
		if (dif > 8)
		{
			dif = 8;
		}

		// do sounds
		if (old_dif != dif)
		{
			if (dif == 8)
			{
				cgi_S_StartSound(org, 0, CHAN_AUTO, cgi_S_RegisterSound("sound/weapons/rocket/lock.wav"));
			}
			else
			{
				cgi_S_StartSound(org, 0, CHAN_AUTO, cgi_S_RegisterSound("sound/weapons/rocket/tick.wav"));
			}
		}

		old_dif = dif;

		for (int i = 0; i < dif; i++)
		{
			color[0] = 1.0f;
			color[1] = 0.0f;
			color[2] = 0.0f;
			color[3] = 0.1f * i + 0.2f;

			cgi_R_SetColor(color);

			// our slices are offset by about 45 degrees.
			CG_DrawRotatePic(cx - sz, cy - sz, sz, sz, i * 45.0f, cgi_R_RegisterShaderNoMip("gfx/2d/wedge"),
				cgs.widthRatioCoef);
		}

		// we are locked and loaded baby
		if (dif == 8)
		{
			color[0] = color[1] = color[2] = sin(cg.time * 0.05f) * 0.5f + 0.5f;
			color[3] = 1.0f; // this art is additive, so the alpha value does nothing

			cgi_R_SetColor(color);

			CG_DrawPic(cx - sz, cy - sz * 2, sz * 2, sz * 2, cgi_R_RegisterShaderNoMip("gfx/2d/lock"));
		}
	}
}

//------------------------------------
static void CG_RunRocketLocking()
//------------------------------------
{
	const centity_t* player = &cg_entities[0];

	// Only bother with this when the player is holding down the alt-fire button of the rocket launcher
	if (player->currentState.weapon == WP_ROCKET_LAUNCHER)
	{
		if (player->currentState.eFlags & EF_ALT_FIRING)
		{
			CG_ScanForRocketLock();

			if (g_rocketLockEntNum > 0 && g_rocketLockEntNum < ENTITYNUM_WORLD && g_rocketLockTime > 0)
			{
				CG_DrawRocketLocking(g_rocketLockEntNum);
			}
		}
		else
		{
			// disengage any residual locking
			g_rocketLockEntNum = ENTITYNUM_WORLD;
			g_rocketLockTime = 0;
		}
	}
}

/*
=================
CG_DrawIntermission
=================
*/
static void CG_DrawIntermission()
{
	CG_DrawScoreboard();
}

/*
==================
CG_DrawSnapshot
==================
*/
static float CG_DrawSnapshot(const float y)
{
	const char* s = va("time:%i snap:%i cmd:%i", cg.snap->serverTime,
		cg.latestSnapshotNum, cgs.serverCommandSequence);

	const int w = cgi_R_Font_StrLenPixels(s, cgs.media.qhFontMedium, 1.0f);
	cgi_R_Font_DrawString(635 - w, y + 2, s, colorTable[CT_LTGOLD1], cgs.media.qhFontMedium, -1, 1.0f);

	return y + BIGCHAR_HEIGHT + 10;
}

/*
==================
CG_DrawFPS
==================
*/
constexpr auto FPS_FRAMES = 16;

static float CG_DrawFPS(const float y)
{
	static unsigned short previous_times[FPS_FRAMES];
	static int previous, lastupdate;
	constexpr int x_offset = 0;

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && cg_saberLockCinematicCamera.integer)
	{
		return y;
	}

	// don't use serverTime, because that will be drifting to
	// correct for internet lag changes, timescales, timedemos, etc
	const int t = cgi_Milliseconds();
	const unsigned short frame_time = t - previous;
	previous = t;
	if (t - lastupdate > 50) //don't sample faster than this
	{
		static unsigned short index;
		lastupdate = t;
		previous_times[index % FPS_FRAMES] = frame_time;
		index++;
	}
	// average multiple frames together to smooth changes out a bit
	int total = 0;
	for (const unsigned short previousTime : previous_times)
	{
		total += previousTime;
	}
	if (!total)
	{
		total = 1;
	}
	const int fps = 1000 * FPS_FRAMES / total;

	const char* s = va("%ifps", fps);
	const int w = cgi_R_Font_StrLenPixels(s, cgs.media.qhFontMedium, 0.5f);
	cgi_R_Font_DrawString(635 - x_offset - w, y + 2, s, colorTable[CT_WHITE], cgs.media.qhFontMedium, -1, 0.5f);

	return y + BIGCHAR_HEIGHT + 10;
}

/*
=================
CG_DrawTimer
=================
*/
static float CG_DrawTimer(const float y)
{
	int seconds = cg.time / 1000;
	const int mins = seconds / 60;
	seconds -= mins * 60;
	const int tens = seconds / 10;
	seconds -= tens * 10;

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && cg_saberLockCinematicCamera.integer)
	{
		return y;
	}

	const char* s = va("%i:%i%i", mins, tens, seconds);

	const int w = cgi_R_Font_StrLenPixels(s, cgs.media.qhFontMedium, 1.0f);
	cgi_R_Font_DrawString(635 - w, y + 2, s, colorTable[CT_WHITE], cgs.media.qhFontMedium, -1, 1.0f);

	return y + BIGCHAR_HEIGHT + 10;
}

/*
=====================
CG_DrawRadar
=====================
*/
float cg_radarRange = 2500.0f;

constexpr auto RADAR_RADIUS = 40;
#define RADAR_RADIUS_X			40 * cgs.widthRatioCoef
#define RADAR_X					SCREEN_WIDTH - 2 * RADAR_RADIUS_X
static int radarLockSoundDebounceTime = 0;
constexpr auto RADAR_MISSILE_RANGE = 3000.0f;
constexpr auto RADAR_ASTEROID_RANGE = 10000.0f;
constexpr auto RADAR_MIN_ASTEROID_SURF_WARN_DIST = 1200.0f;

static float cg_draw_radar(const float y)
{
	vec4_t color{};
	float arrow_w = 0.0f;
	float arrow_h = 0.0f;
	float arrow_base_scale = 0.0f;
	float z_scale = 0.0f;
	constexpr int x_offset = 0;

	if (!cg.snap)
	{
		return y;
	}

	// Make sure the radar should be showing
	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return y;
	}

	if (cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
	{
		return y;
	}

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && cg_saberLockCinematicCamera.integer)
	{
		return y;
	}

	// Draw the radar background image
	color[0] = color[1] = color[2] = 1.0f;
	color[3] = 0.6f;
	cgi_R_SetColor(color);
	CG_DrawPic(RADAR_X + x_offset + 5, y + 5, RADAR_RADIUS_X * 2 - 11, RADAR_RADIUS * 2 - 11, cgs.media.radarScanShader);
	CG_DrawPic(RADAR_X + x_offset, y, RADAR_RADIUS_X * 2, RADAR_RADIUS * 2, cgs.media.radarShader);

	// Draw all of the radar entities.  Draw them backwards so players are drawn last
	for (int i = cg.radarEntityCount - 1; i >= 0; i--)
	{
		vec3_t dir_look = {};
		vec3_t dir_player = {};
		qboolean far_away = qfalse;

		const centity_t* cent = &cg_entities[cg.radarEntities[i]];

		// Get the distances first
		VectorSubtract(cg.predictedPlayerState.origin, cent->lerpOrigin, dir_player);
		dir_player[2] = 0;
		float distance = 0.0f;
		float actual_dist = distance = VectorNormalize(dir_player);

		if (distance > cg_radarRange * 0.8f)
		{
			if (cent->currentState.eFlags2 & EF2_RADAROBJECT) //still want to draw the direction
			{
				distance = cg_radarRange * 0.8f;
				far_away = qtrue;
			}
			else
			{
				continue;
			}
		}

		distance = distance / cg_radarRange;
		distance *= RADAR_RADIUS;

		AngleVectors(cg.predictedPlayerState.viewangles, dir_look, nullptr, nullptr);

		dir_look[2] = 0;
		const float angle_player = atan2(dir_player[0], dir_player[1]);
		VectorNormalize(dir_look);
		const float angle_look = atan2(dir_look[0], dir_look[1]);
		const float angle = angle_look - angle_player;

		const gentity_t* radar_ent = &g_entities[cent->currentState.number];

		switch (cent->currentState.eType)
		{
		default:
		{
			vec4_t rgba{};
			const float x = (float)RADAR_X + (float)RADAR_RADIUS_X + sin(angle) * distance * cgs.widthRatioCoef;
			const float ly = y + static_cast<float>(RADAR_RADIUS) + cos(angle) * distance;

			arrow_base_scale = 6.0f;
			qhandle_t shader = 0;
			z_scale = 1.0f;

			if (!far_away)
			{
				//we want to scale the thing up/down based on the relative Z (up/down) positioning
				if (cent->lerpOrigin[2] > cg.predictedPlayerState.origin[2])
				{
					//higher, scale up (between 16 and 24)
					float dif = cent->lerpOrigin[2] - cg.predictedPlayerState.origin[2];

					//max out to 1.5x scale at 512 units above local player's height
					dif /= 1024.0f;
					if (dif > 0.5f)
					{
						dif = 0.5f;
					}
					z_scale += dif;
				}
				else if (cent->lerpOrigin[2] < cg.predictedPlayerState.origin[2])
				{
					//lower, scale down (between 16 and 8)
					float dif = cg.predictedPlayerState.origin[2] - cent->lerpOrigin[2];

					//half scale at 512 units below local player's height
					dif /= 1024.0f;
					if (dif > 0.5f)
					{
						dif = 0.5f;
					}
					z_scale -= dif;
				}
			}

			arrow_base_scale *= z_scale;

			rgba[0] = rgba[1] = rgba[2] = rgba[3] = 1.0f;

			// generic enemy index specifies a shader to use for the radar entity.
			if (cent->currentState.genericenemyindex && cent->currentState.genericenemyindex < MAX_ICONS)
			{
				shader = cgs.media.radarIcons[cent->currentState.genericenemyindex];
			}
			else if (cent->currentState.radarIcon)
			{
				shader = cgs.media.radarIcons[cent->currentState.radarIcon];
			}
			else
			{
				shader = cgs.media.siegeItemShader;
			}

			if (shader)
			{
				// Pulse the alpha if time2 is set.  time2 gets set when the entity takes pain
				if (cent->currentState.time2 && cg.time - cent->currentState.time2 < 5000 ||
					cent->currentState.time2 == 0xFFFFFFFF)
				{
					if (cg.time / 200 & 1)
					{
						rgba[3] = 0.1f + 0.9f * static_cast<float>(cg.time % 200) / 200.0f;
					}
					else
					{
						rgba[3] = 1.0f - 0.9f * static_cast<float>(cg.time % 200) / 200.0f;
					}
				}

				cgi_R_SetColor(rgba);
				CG_DrawPic(x - 4 + x_offset, ly - 4, arrow_base_scale, arrow_base_scale, shader);
			}
		}
		break;

		case ET_PLAYER:
		{
			qhandle_t shader;
			vec4_t rgba;

			if (radar_ent->client->ps.stats[STAT_HEALTH] <= 0)
			{
				continue;
			}

			switch (radar_ent->client->playerTeam)
			{
			case TEAM_ENEMY:
				VectorCopy(colorTable[CT_RED], rgba);
				break;
			case TEAM_NEUTRAL:
				VectorCopy(colorTable[CT_YELLOW], rgba);
				break;
			case TEAM_PLAYER:
				VectorCopy(colorTable[CT_GREEN], rgba);
				break;
			case TEAM_SOLO:
				VectorCopy(colorTable[CT_MAGENTA], rgba);
				break;
			case TEAM_FREE:
				VectorCopy(colorTable[CT_CYAN], rgba);
				break;
			default:
				VectorCopy(colorTable[CT_WHITE], rgba);
				break;
			}

			rgba[3] = 1.0f;

			arrow_base_scale = 8.0f;
			z_scale = 1.0f;

			cgi_R_SetColor(rgba);

			if (cent->currentState.radarIcon)
			{
				shader = cgs.media.radarIcons[cent->currentState.radarIcon];
			}
			else
			{
				shader = cgs.media.mAutomapPlayerIcon;
			}

			if (!far_away)
			{
				//we want to scale the thing up/down based on the relative Z (up/down) positioning
				if (cent->lerpOrigin[2] > cg.predictedPlayerState.origin[2])
				{
					//higher, scale up (between 16 and 32)
					float dif = cent->lerpOrigin[2] - cg.predictedPlayerState.origin[2];

					//max out to 2x scale at 1024 units above local player's height
					dif /= 1024.0f;
					if (dif > 1.0f)
					{
						dif = 1.0f;
					}
					z_scale += dif;
				}
				else if (cent->lerpOrigin[2] < cg.predictedPlayerState.origin[2])
				{
					//lower, scale down (between 16 and 8)
					float dif = cg.predictedPlayerState.origin[2] - cent->lerpOrigin[2];

					//half scale at 512 units below local player's height
					dif /= 1024.0f;
					if (dif > 0.5f)
					{
						dif = 0.5f;
					}
					z_scale -= dif;
				}
			}

			arrow_base_scale *= z_scale;

			arrow_w = arrow_base_scale * RADAR_RADIUS / 128;
			arrow_h = arrow_base_scale * RADAR_RADIUS / 128;

			if (cent->currentState.radarIcon)
			{
				arrow_w *= 2.0f;
				arrow_h *= 2.0f;
				CG_DrawPic(0, 0, 0, 0, cgs.media.whiteShader);
				CG_DrawRotatePic2(RADAR_X + RADAR_RADIUS_X + sin(angle) * distance * cgs.widthRatioCoef + x_offset,
					y + RADAR_RADIUS + cos(angle) * distance,
					arrow_w, arrow_h,
					0, shader, cgs.widthRatioCoef);
			}
			else
			{
				CG_DrawPic(0, 0, 0, 0, cgs.media.whiteShader);
				CG_DrawRotatePic2(RADAR_X + RADAR_RADIUS_X + sin(angle) * distance * cgs.widthRatioCoef + x_offset,
					y + RADAR_RADIUS + cos(angle) * distance,
					arrow_w, arrow_h,
					360 - cent->lerpAngles[YAW] + cg.predictedPlayerState.viewangles[YAW], shader,
					cgs.widthRatioCoef);
			}
			break;

		case ET_MISSILE:

			if (cent->currentState.clientNum > MAX_CLIENTS //belongs to an NPC
				&& cg_entities[cent->currentState.clientNum].currentState.NPC_class == CLASS_VEHICLE)
			{
				//a rocket belonging to an NPC, FIXME: only tracking rockets!
				const float x = (float)RADAR_X + static_cast<float>(RADAR_RADIUS) + sin(angle) * distance;
				const float ly = y + static_cast<float>(RADAR_RADIUS) + cos(angle) * distance;

				arrow_base_scale = 3.0f;
				if (cg.predictedPlayerState.m_iVehicleNum)
				{
					//I'm in a vehicle
					//if it's targeting me, then play an alarm sound if I'm in a vehicle
					if (cent->currentState.otherEntityNum == cg.predictedPlayerState.clientNum || cent->
						currentState.otherEntityNum == cg.predictedPlayerState.m_iVehicleNum)
					{
						if (radarLockSoundDebounceTime < cg.time)
						{
							vec3_t sound_org = {};
							int alarm_sound = 0;
							if (actual_dist > RADAR_MISSILE_RANGE * 0.66f)
							{
								radarLockSoundDebounceTime = cg.time + 1000;
								arrow_base_scale = 3.0f;
								alarm_sound = cgi_S_RegisterSound("sound/vehicles/common/lockalarm1.wav");
							}
							else if (actual_dist > RADAR_MISSILE_RANGE / 3.0f)
							{
								radarLockSoundDebounceTime = cg.time + 500;
								arrow_base_scale = 6.0f;
								alarm_sound = cgi_S_RegisterSound("sound/vehicles/common/lockalarm2.wav");
							}
							else
							{
								radarLockSoundDebounceTime = cg.time + 250;
								arrow_base_scale = 9.0f;
								alarm_sound = cgi_S_RegisterSound("sound/vehicles/common/lockalarm3.wav");
							}
							if (actual_dist > RADAR_MISSILE_RANGE)
							{
								actual_dist = RADAR_MISSILE_RANGE;
							}
							VectorMA(cg.refdef.vieworg, -500.0f * (actual_dist / RADAR_MISSILE_RANGE), dir_player,
								sound_org);
							cgi_S_StartSound(sound_org, ENTITYNUM_WORLD, CHAN_AUTO, alarm_sound);
						}
					}
				}
				z_scale = 1.0f;

				//we want to scale the thing up/down based on the relative Z (up/down) positioning
				if (cent->lerpOrigin[2] > cg.predictedPlayerState.origin[2])
				{
					//higher, scale up (between 16 and 24)
					float dif = cent->lerpOrigin[2] - cg.predictedPlayerState.origin[2];

					//max out to 1.5x scale at 512 units above local player's height
					dif /= 1024.0f;
					if (dif > 0.5f)
					{
						dif = 0.5f;
					}
					z_scale += dif;
				}
				else if (cent->lerpOrigin[2] < cg.predictedPlayerState.origin[2])
				{
					//lower, scale down (between 16 and 8)
					float dif = cg.predictedPlayerState.origin[2] - cent->lerpOrigin[2];

					//half scale at 512 units below local player's height
					dif /= 1024.0f;
					if (dif > 0.5f)
					{
						dif = 0.5f;
					}
					z_scale -= dif;
				}

				arrow_base_scale *= z_scale;

				if (cent->currentState.clientNum >= MAX_CLIENTS //missile owned by an NPC
					&& cg_entities[cent->currentState.clientNum].currentState.NPC_class == CLASS_VEHICLE
					//NPC is a vehicle
					&& cg_entities[cent->currentState.clientNum].currentState.m_iVehicleNum >= 1 // 0 = no driver, would read clientinfo[-1]
					&& cg_entities[cent->currentState.clientNum].currentState.m_iVehicleNum <= MAX_CLIENTS
					//Vehicle has a player driver
					&& cgs.clientinfo[cg_entities[cent->currentState.clientNum].currentState.m_iVehicleNum - 1].
					infoValid) //player driver is valid
				{
					cgi_R_SetColor(colorTable[CT_RED]);
				}
				else
				{
					cgi_R_SetColor(nullptr);
				}
				CG_DrawPic(x - 4 + x_offset, ly - 4, arrow_base_scale, arrow_base_scale,
					cgs.media.mAutomapRocketIcon);
			}
			break;
		}
		}
	}

	arrow_base_scale = 8.0f;

	arrow_w = arrow_base_scale * RADAR_RADIUS / 128;
	arrow_h = arrow_base_scale * RADAR_RADIUS / 128;

	cgi_R_SetColor(colorTable[CT_WHITE]);
	CG_DrawRotatePic2(RADAR_X + RADAR_RADIUS_X + x_offset, y + RADAR_RADIUS, arrow_w, arrow_h,
		0, cgs.media.mAutomapPlayerIcon, cgs.widthRatioCoef);

	return y + RADAR_RADIUS * 2;
}

/*
=================
CG_DrawAmmoWarning
=================
*/
static void CG_DrawAmmoWarning()
{
	char text[1024] = { 0 };

	if (cg_drawAmmoWarning.integer == 0)
	{
		return;
	}

	if (!cg.lowAmmoWarning)
	{
		return;
	}

	if (weaponData[cg.snap->ps.weapon].ammoIndex == AMMO_NONE)
	{
		//doesn't use ammo, so no warning
		return;
	}

	if (cg.lowAmmoWarning == 2)
	{
		cgi_SP_GetStringTextString("SP_INGAME_INSUFFICIENTENERGY", text, sizeof text);
	}
	else
	{
		return;
	}

	const int w = cgi_R_Font_StrLenPixels(text, cgs.media.qhFontSmall, 1.0f);
	cgi_R_Font_DrawString(320 - w / 2, 64, text, colorTable[CT_LTGOLD1], cgs.media.qhFontSmall, -1, 1.0f);
}

//---------------------------------------
static qboolean CG_RenderingFromMiscCamera()
{
	if (cg.snap->ps.viewEntity > 0 &&
		cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
	{
		// Only check viewEntities
		if (!Q_stricmp("misc_camera", g_entities[cg.snap->ps.viewEntity].classname))
		{
			// Only doing a misc_camera, so check health.
			if (g_entities[cg.snap->ps.viewEntity].health > 0)
			{
				CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/workingCamera"));
			}
			else
			{
				CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/brokenCamera"));
			}
			// don't render other 2d stuff
			return qtrue;
		}
		if (!Q_stricmp("misc_panel_turret", g_entities[cg.snap->ps.viewEntity].classname))
		{
			// could do a panel turret screen overlay...this is a cheesy placeholder
			CG_DrawPic(30, 90, 128, 300, cgs.media.turretComputerOverlayShader);
			CG_DrawPic(610, 90, -128, 300, cgs.media.turretComputerOverlayShader);
		}
		else
		{
			// FIXME: make sure that this assumption is correct...because I'm assuming that I must be a droid.
			CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/droid_view"));
		}
	}

	// not in misc_camera, render other stuff.
	return qfalse;
}

qboolean cg_usingInFrontOf = qfalse;
qboolean CanUseInfrontOf(const gentity_t*);
qboolean G_GonkCanGiveBacta(const gentity_t* gonk);

static void CG_UseIcon()
{
	cg_usingInFrontOf = CanUseInfrontOf(cg_entities[cg.snap->ps.clientNum].gent);

	// SJE: a gonk with a bacta canister to give (G_GonkCanGiveBacta) under the crosshair gets the use icon too
	qboolean show_hint = cg_usingInFrontOf;
	if (!show_hint)
	{
		CG_ScanForCrosshairEntity(qfalse);
		show_hint = cg.crosshairClientTime == cg.time && cg.crosshairclientNum > 0 && cg.crosshairclientNum < ENTITYNUM_WORLD
			&& G_GonkCanGiveBacta(&g_entities[cg.crosshairclientNum]) ? qtrue : qfalse;
	}

	if (show_hint)
	{
		vec3_t diff = {};
		VectorSubtract(cg_entities[cg.crosshairclientNum].lerpOrigin, cg.refdef.vieworg, diff);

		float distSq = VectorLengthSquared(diff);

		// Only show hint if within 256 units
		if (cg_usingInFrontOf || distSq < (256.0f * 256.0f))
		{
			cgi_R_SetColor(nullptr);
			CG_DrawPic(50, 285, 32, 32, cgs.media.useableHint);
		}
	}
}

// grenades (2026-10-31): a flash grenade whites out the screen of a player who sees it go off (G_GrenadeStatus)
static int cgGrenadeFlashStart = 0;
static int cgGrenadeFlashLength = 0;

void CG_GrenadeFlash(const int duration)
{
	if (duration <= 0 || (cgGrenadeFlashStart + cgGrenadeFlashLength > cg.time + duration && cgGrenadeFlashStart <= cg.time))
	{
		return; // nothing, or already blinded longer
	}
	cgGrenadeFlashStart = cg.time;
	cgGrenadeFlashLength = duration;
}

static void CG_DrawGrenadeFlash()
{
	const int t = cg.time - cgGrenadeFlashStart;

	if (cgGrenadeFlashLength <= 0 || t < 0 || t >= cgGrenadeFlashLength)
	{
		if (t < 0)
		{
			cgGrenadeFlashLength = 0; // the clock went back (new map, a load)
		}
		return;
	}
	// full white for the first third, then it fades
	const float hold = cgGrenadeFlashLength * 0.35f;
	vec4_t white = { 1.0f, 1.0f, 1.0f, t < hold ? 1.0f : 1.0f - (t - hold) / (cgGrenadeFlashLength - hold) };
	CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, white);
}

static void CG_Draw2DScreenTints()
{
	float rage_time = 0.0f, rage_rec_time = 0.0f, absorb_time = 0.0f, protect_time = 0.0f;
	vec4_t hcolor{};
	//force effects
	if (cg.snap->ps.forcePowersActive & 1 << FP_RAGE)
	{
		if (!cgRageTime)
		{
			cgRageTime = cg.time;
		}

		rage_time = static_cast<float>(cg.time - cgRageTime);

		rage_time /= 9000;

		if (rage_time < 0)
		{
			rage_time = 0;
		}
		if (rage_time > 0.15f)
		{
			rage_time = 0.15f;
		}

		hcolor[3] = rage_time;
		hcolor[0] = 0.7f;
		hcolor[1] = 0;
		hcolor[2] = 0;

		if (!cg.renderingThirdPerson)
		{
			CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
		}

		cgRageFadeTime = 0;
		cgRageFadeVal = 0;
	}
	else if (cgRageTime)
	{
		if (!cgRageFadeTime)
		{
			cgRageFadeTime = cg.time;
			cgRageFadeVal = 0.15f;
		}

		rage_time = cgRageFadeVal;

		cgRageFadeVal -= (cg.time - cgRageFadeTime) * 0.000005f;

		if (rage_time < 0)
		{
			rage_time = 0;
		}
		if (rage_time > 0.15f)
		{
			rage_time = 0.15f;
		}

		if (cg.snap->ps.forceRageRecoveryTime > cg.time)
		{
			float check_rage_rec_time = rage_time;

			if (check_rage_rec_time < 0.15f)
			{
				check_rage_rec_time = 0.15f;
			}

			hcolor[3] = check_rage_rec_time;
			hcolor[0] = rage_time * 4;
			if (hcolor[0] < 0.2f)
			{
				hcolor[0] = 0.2f;
			}
			hcolor[1] = 0.2f;
			hcolor[2] = 0.2f;
		}
		else
		{
			hcolor[3] = rage_time;
			hcolor[0] = 0.7f;
			hcolor[1] = 0;
			hcolor[2] = 0;
		}

		if (!cg.renderingThirdPerson && rage_time)
		{
			CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
		}
		else
		{
			if (cg.snap->ps.forceRageRecoveryTime > cg.time)
			{
				hcolor[3] = 0.15f;
				hcolor[0] = 0.2f;
				hcolor[1] = 0.2f;
				hcolor[2] = 0.2f;
				CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
			}
			cgRageTime = 0;
		}
	}
	else if (cg.snap->ps.forceRageRecoveryTime > cg.time)
	{
		if (!cgRageRecTime)
		{
			cgRageRecTime = cg.time;
		}

		rage_rec_time = static_cast<float>(cg.time - cgRageRecTime);

		rage_rec_time /= 9000;

		if (rage_rec_time < 0.15f) //0)
		{
			rage_rec_time = 0.15f; //0;
		}
		if (rage_rec_time > 0.15f)
		{
			rage_rec_time = 0.15f;
		}

		hcolor[3] = rage_rec_time;
		hcolor[0] = 0.2f;
		hcolor[1] = 0.2f;
		hcolor[2] = 0.2f;

		if (!cg.renderingThirdPerson)
		{
			CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
		}

		cgRageRecFadeTime = 0;
		cgRageRecFadeVal = 0;
	}
	else if (cgRageRecTime)
	{
		if (!cgRageRecFadeTime)
		{
			cgRageRecFadeTime = cg.time;
			cgRageRecFadeVal = 0.15f;
		}

		rage_rec_time = cgRageRecFadeVal;

		cgRageRecFadeVal -= (cg.time - cgRageRecFadeTime) * 0.000005f;

		if (rage_rec_time < 0)
		{
			rage_rec_time = 0;
		}
		if (rage_rec_time > 0.15f)
		{
			rage_rec_time = 0.15f;
		}

		hcolor[3] = rage_rec_time;
		hcolor[0] = 0.2f;
		hcolor[1] = 0.2f;
		hcolor[2] = 0.2f;

		if (!cg.renderingThirdPerson && rage_rec_time)
		{
			CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
		}
		else
		{
			cgRageRecTime = 0;
		}
	}

	if (cg.snap->ps.forcePowersActive & 1 << FP_ABSORB)
	{
		if (!cgAbsorbTime)
		{
			cgAbsorbTime = cg.time;
		}

		absorb_time = static_cast<float>(cg.time - cgAbsorbTime);

		absorb_time /= 9000;

		if (absorb_time < 0)
		{
			absorb_time = 0;
		}
		if (absorb_time > 0.15f)
		{
			absorb_time = 0.15f;
		}

		hcolor[3] = absorb_time / 2;
		hcolor[0] = 0;
		hcolor[1] = 0;
		hcolor[2] = 0.7f;

		if (!cg.renderingThirdPerson)
		{
			CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
		}

		cgAbsorbFadeTime = 0;
		cgAbsorbFadeVal = 0;
	}
	else if (cgAbsorbTime)
	{
		if (!cgAbsorbFadeTime)
		{
			cgAbsorbFadeTime = cg.time;
			cgAbsorbFadeVal = 0.15f;
		}

		absorb_time = cgAbsorbFadeVal;

		cgAbsorbFadeVal -= (cg.time - cgAbsorbFadeTime) * 0.000005f;

		if (absorb_time < 0)
		{
			absorb_time = 0;
		}
		if (absorb_time > 0.15f)
		{
			absorb_time = 0.15f;
		}

		hcolor[3] = absorb_time / 2;
		hcolor[0] = 0;
		hcolor[1] = 0;
		hcolor[2] = 0.7f;

		if (!cg.renderingThirdPerson && absorb_time)
		{
			CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
		}
		else
		{
			cgAbsorbTime = 0;
		}
	}

	if (cg.snap->ps.forcePowersActive & 1 << FP_PROTECT)
	{
		if (!cgProtectTime)
		{
			cgProtectTime = cg.time;
		}

		protect_time = static_cast<float>(cg.time - cgProtectTime);

		protect_time /= 9000;

		if (protect_time < 0)
		{
			protect_time = 0;
		}
		if (protect_time > 0.15f)
		{
			protect_time = 0.15f;
		}

		hcolor[3] = protect_time / 2;
		hcolor[0] = 0;
		hcolor[1] = 0.7f;
		hcolor[2] = 0;

		if (!cg.renderingThirdPerson)
		{
			CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
		}

		cgProtectFadeTime = 0;
		cgProtectFadeVal = 0;
	}
	else if (cgProtectTime)
	{
		if (!cgProtectFadeTime)
		{
			cgProtectFadeTime = cg.time;
			cgProtectFadeVal = 0.15f;
		}

		protect_time = cgProtectFadeVal;

		cgProtectFadeVal -= (cg.time - cgProtectFadeTime) * 0.000005f;

		if (protect_time < 0)
		{
			protect_time = 0;
		}
		if (protect_time > 0.15f)
		{
			protect_time = 0.15f;
		}

		hcolor[3] = protect_time / 2;
		hcolor[0] = 0;
		hcolor[1] = 0.7f;
		hcolor[2] = 0;

		if (!cg.renderingThirdPerson && protect_time)
		{
			CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
		}
		else
		{
			cgProtectTime = 0;
		}
	}

	if (cg.refdef.viewContents & CONTENTS_LAVA)
	{
		//tint screen red
		const float phase = cg.time / 1000.0 * WAVE_FREQUENCY * M_PI * 2;
		hcolor[3] = 0.5f + 0.15f * sin(phase);
		hcolor[0] = 0.7f;
		hcolor[1] = 0;
		hcolor[2] = 0;

		CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
	}
	else if (cg.refdef.viewContents & CONTENTS_SLIME)
	{
		//tint screen green
		const float phase = cg.time / 1000.0 * WAVE_FREQUENCY * M_PI * 2;
		hcolor[3] = 0.4f + 0.1f * sin(phase);
		hcolor[0] = 0;
		hcolor[1] = 0.7f;
		hcolor[2] = 0;

		CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
	}
	else if (cg.refdef.viewContents & CONTENTS_WATER)
	{
		//tint screen light blue -- FIXME: check to see if in fog?
		const float phase = cg.time / 1000.0 * WAVE_FREQUENCY * M_PI * 2;
		hcolor[3] = 0.3f + 0.05f * sin(phase);
		hcolor[0] = 0;
		hcolor[1] = 0.2f;
		hcolor[2] = 0.8f;

		CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
	}

	CG_DrawGrenadeFlash(); // grenades (2026-10-31): blinded by a flash grenade
}

/*
=================
CG_Draw2D
=================
*/
extern void CG_SaberClashFlare();
extern void CG_SaberBlockFlare();

extern int cg_pazaakPrintTime;
static void CG_VehDottedLine(const float x1, const float y1, const float x2, const float y2, const int num_dots,
	const vec4_t color)
{
	const vec4_t dot_color = { color[0], color[1], color[2], 0.5f };
	cgi_R_SetColor(dot_color);
	for (int i = 0; i < num_dots; i++)
	{
		CG_DrawPic(x1 + (x2 - x1) * i / num_dots - 0.5f, y1 + (y2 - y1) * i / num_dots - 0.5f, 1, 1,
			cgs.media.whiteShader);
	}
}

/*
==================
CG_DrawVehicleTargets

Flying a fighter, as in MP: brackets on the other piloted ships (red: enemies, green: the player's side), and for a
moving enemy one, where to aim so the shots meet it (the lead indicator, cg_drawVehLeadIndicator).
==================
*/
// the camera position, for the saber block target lock range (g_active.cpp G_SaberTargetLock): the lock reaches as
// far as the crosshair names show (256 units from the view)
void CG_TargetLockViewOrg(vec3_t out)
{
	VectorCopy(cg.refdef.vieworg, out);
}

// the interpolated origin of the locked enemy (game frames move NPCs in steps): the lock follows it without shaking
qboolean CG_TargetLockEntOrigin(const int num, vec3_t out)
{
	if (num < 0 || num >= ENTITYNUM_WORLD || VectorCompare(cg_entities[num].lerpOrigin, vec3_origin))
	{
		return qfalse;
	}
	VectorCopy(cg_entities[num].lerpOrigin, out);
	return qtrue;
}

/*
=====================
Vehicle target lock marker (g_vehicleTargetLock, g_active.cpp G_VehicleTargetLock)

A small box of corner brackets around the crosshair while the vehicle target lock holds an enemy.
=====================
*/
static void CG_DrawVehicleTargetLock(const float cx, const float cy, const float cw, const float ch)
{
	if (g_vehicleTargetLockEnt < 0 || g_vehicleTargetLockEnt >= ENTITYNUM_WORLD || in_camera)
	{
		return;
	}

	const gentity_t* target = &g_entities[g_vehicleTargetLockEnt];

	if (!target->inuse || !target->client || target->health <= 0)
	{
		return;
	}

	const float line_length = Q_max(2.0f, cw * 0.2f);
	const vec4_t grey = { 0.8f, 0.8f, 0.8f, 0.6f }; // as the saber lock's brackets, a little stronger for the speed

	cgi_R_SetColor(grey);
	CG_DrawPic(cx, cy, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(cx, cy, 1, line_length, cgs.media.whiteShader);
	CG_DrawPic(cx + cw - line_length, cy, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(cx + cw - 1, cy, 1, line_length, cgs.media.whiteShader);
	CG_DrawPic(cx, cy + ch - 1, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(cx, cy + ch - line_length, 1, line_length, cgs.media.whiteShader);
	CG_DrawPic(cx + cw - line_length, cy + ch - 1, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(cx + cw - 1, cy + ch - line_length, 1, line_length, cgs.media.whiteShader);
	cgi_R_SetColor(nullptr);
}

/*
=====================
Gun target lock marker (g_gunTargetLock, g_active.cpp G_GunTargetLock)

A small box of corner brackets around the crosshair while the gun target lock holds an enemy (as the vehicle lock's).
=====================
*/
static void CG_DrawGunTargetLock(const float cx, const float cy, const float cw, const float ch)
{
	if (g_gunTargetLockEnt < 0 || g_gunTargetLockEnt >= ENTITYNUM_WORLD || in_camera)
	{
		return;
	}
	const gentity_t* target = &g_entities[g_gunTargetLockEnt];
	if (!target->inuse || !target->client || target->health <= 0)
	{
		return;
	}
	const float line_length = Q_max(2.0f, cw * 0.2f);
	const vec4_t grey = { 0.8f, 0.8f, 0.8f, 0.6f };

	cgi_R_SetColor(grey);
	CG_DrawPic(cx, cy, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(cx, cy, 1, line_length, cgs.media.whiteShader);
	CG_DrawPic(cx + cw - line_length, cy, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(cx + cw - 1, cy, 1, line_length, cgs.media.whiteShader);
	CG_DrawPic(cx, cy + ch - 1, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(cx, cy + ch - line_length, 1, line_length, cgs.media.whiteShader);
	CG_DrawPic(cx + cw - line_length, cy + ch - 1, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(cx + cw - 1, cy + ch - line_length, 1, line_length, cgs.media.whiteShader);
	cgi_R_SetColor(nullptr);
}

/*
=====================
Saber block target lock marker (g_saberTargetLock, g_active.cpp G_SaberTargetLock)

Faint grey corner brackets around the crosshair while the lock holds an enemy, fading out like the crosshair names.
=====================
*/
static void CG_DrawSaberTargetLock(const float cx, const float cy, const float cw, const float ch)
{
	// faint grey corner brackets around the crosshair (DH: around the crosshair, not the target) while the saber block
	// target lock holds an enemy; called from CG_DrawCrosshair with the crosshair's screen box
	if (g_saberTargetLockEnt < 0 || g_saberTargetLockEnt >= ENTITYNUM_WORLD || in_camera)
	{
		return;
	}

	const gentity_t* target = &g_entities[g_saberTargetLockEnt];

	if (!target->inuse || !target->client || target->health <= 0)
	{
		return;
	}

	// fades out over the last fifth of the crosshair name range, as the names do
	const float alpha = CG_OverheadFade(Distance(cg_entities[g_saberTargetLockEnt].lerpOrigin, cg.refdef.vieworg), 256.0f);
	if (alpha <= 0.0f)
	{
		return;
	}

	const float pad = 0.0f; // the crosshair box itself: the ring inside it fills ~85%, so the brackets almost touch it (DH: discreet)
	const float x = cx - pad;
	const float y = cy - pad;
	const float w = cw + pad * 2.0f;
	const float h = ch + pad * 2.0f;
	const float line_length = Q_max(2.0f, w * 0.2f);
	const vec4_t grey = { 0.7f, 0.7f, 0.7f, alpha * 0.45f }; // faint grey (DH)

	cgi_R_SetColor(grey);
	CG_DrawPic(x, y, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(x, y, 1, line_length, cgs.media.whiteShader);
	CG_DrawPic(x + w - line_length, y, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(x + w - 1, y, 1, line_length, cgs.media.whiteShader);
	CG_DrawPic(x, y + h - 1, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(x, y + h - line_length, 1, line_length, cgs.media.whiteShader);
	CG_DrawPic(x + w - line_length, y + h - 1, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(x + w - 1, y + h - line_length, 1, line_length, cgs.media.whiteShader);
	cgi_R_SetColor(nullptr);
}

static void CG_DrawVehicleTargets()
{
	const gentity_t* my_ship = cg.snap->ps.m_iVehicleNum ? &g_entities[cg.snap->ps.m_iVehicleNum] : nullptr;
	if (!my_ship || !my_ship->client || !my_ship->m_pVehicle || !my_ship->m_pVehicle->m_pVehicleInfo
		|| my_ship->m_pVehicle->m_pVehicleInfo->type != VH_FIGHTER || !player || !player->client)
	{
		return;
	}
	// my primary weapon's shot speed, for the lead (a straight, fast shot only)
	float shot_speed = 0.0f;
	const int weap = my_ship->m_pVehicle->m_pVehicleInfo->weapon[0].ID;
	if (weap > VEH_WEAPON_BASE)
	{
		const vehWeaponInfo_t* veh_weapon = &g_vehWeaponInfo[weap];
		if (veh_weapon->bIsProjectile && !veh_weapon->bHasGravity && !veh_weapon->fHoming && veh_weapon->fSpeed > 0.0f)
		{
			shot_speed = veh_weapon->fSpeed;
		}
	}

	for (int n = 0; n < cg.snap->numEntities; n++)
	{
		const centity_t* cent = &cg_entities[cg.snap->entities[n].number];
		const gentity_t* ship = cent->gent;
		if (!ship || ship == my_ship || !ship->client || ship->client->NPC_class != CLASS_VEHICLE || !ship->m_pVehicle
			|| !ship->m_pVehicle->m_pVehicleInfo || ship->health <= 0)
		{
			continue;
		}
		const gentity_t* pilot = reinterpret_cast<const gentity_t*>(ship->m_pVehicle->m_pPilot);
		if (!pilot || !pilot->client)
		{
			continue; // an empty ship is nobody's
		}
		const qboolean is_enemy = static_cast<qboolean>(pilot->client->playerTeam != player->client->playerTeam);

		vec3_t dif = {};
		VectorSubtract(cent->lerpOrigin, cg.refdef.vieworg, dif);
		const float len = VectorNormalize(dif);
		if (cg.crosshairclientNum != ship->s.number)
		{
			// the one under the crosshair always, the others not too near and only when they can be seen
			if (len < 2000.0f)
			{
				continue;
			}
			trace_t tr;
			CG_Trace(&tr, cg.refdef.vieworg, nullptr, nullptr, cent->lerpOrigin, -1, CONTENTS_OPAQUE);
			if (tr.fraction < 1.0f)
			{
				continue;
			}
		}
		float x = 0.0f, y = 0.0f;
		vec3_t org = {};
		VectorCopy(cent->lerpOrigin, org);
		if (!CG_WorldCoordToScreenCoordFloat(org, &x, &y))
		{
			continue; // off the screen
		}

		const float* color = g_color_table[ColorIndex(is_enemy ? COLOR_RED : COLOR_GREEN)];
		cgi_R_SetColor(color);
		const float radius = ship->m_pVehicle->m_pVehicleInfo->g2radius
			? static_cast<float>(ship->m_pVehicle->m_pVehicleInfo->g2radius)
			: 64.0f;
		const float size = Q_max(1.0f, len <= 1.0f ? radius * 400.0f : radius * (400.0f / len));
		const float line_length = Q_max(0.5f, size * 0.1f);
		const float bx = x - size * 0.5f;
		const float by = y - size * 0.5f;
		// the four corners
		CG_DrawPic(bx, by, line_length, 1, cgs.media.whiteShader);
		CG_DrawPic(bx, by, 1, line_length, cgs.media.whiteShader);
		CG_DrawPic(bx + size - line_length, by, line_length, 1, cgs.media.whiteShader);
		CG_DrawPic(bx + size - 1, by, 1, line_length, cgs.media.whiteShader);
		CG_DrawPic(bx, by + size - 1, line_length, 1, cgs.media.whiteShader);
		CG_DrawPic(bx, by + size - line_length, 1, line_length, cgs.media.whiteShader);
		CG_DrawPic(bx + size - line_length, by + size - 1, line_length, 1, cgs.media.whiteShader);
		CG_DrawPic(bx + size - 1, by + size - line_length, 1, line_length, cgs.media.whiteShader);

		// the lead: where it will be when a shot gets there, with a dotted line to it from the ship
		if (cg_drawVehLeadIndicator.integer && is_enemy && shot_speed > 0.0f
			&& VectorLengthSquared(ship->client->ps.velocity) > 1.0f)
		{
			vec3_t lead_pos = {};
			const float eta = Distance(cent->lerpOrigin, my_ship->currentOrigin) / shot_speed;
			VectorMA(cent->lerpOrigin, eta, ship->client->ps.velocity, lead_pos);
			float lead_x = 0.0f, lead_y = 0.0f;
			const qboolean on_screen = CG_WorldCoordToScreenCoordFloat(lead_pos, &lead_x, &lead_y);
			CG_VehDottedLine(x, y, lead_x, lead_y, 10, g_color_table[ColorIndex(COLOR_RED)]);
			if (on_screen)
			{
				cgi_R_SetColor(g_color_table[ColorIndex(COLOR_RED)]);
				CG_DrawPic(lead_x - 8, lead_y - 8, 16, 16, cgi_R_RegisterShader("gfx/menus/radar/lead"));
			}
		}
	}
	cgi_R_SetColor(nullptr);
}

/*
=====================
Dynamic HUD (cg_dynamicHud 1)

The HUD (health / armor / force / ammo / saber style frames and the weapon, force and inventory select bars) fades
out when the player is not in action and comes back fast when he is: an enemy close by and in sight (or after him),
damage or a health / armor / ammo pickup, the saber being ignited or used (swings, blocks, parries, putting it away),
holding block, a gun being fired, charged or aimed, a weapon change, the Force being used, sprint / jetpack / cloak
fuel being used, or a select bar being opened. The crosshair is not part of it; the radar fades with it.
The renderer does the fading (r_hudAlpha scales the alpha of everything drawn in 2D while it is below 1), so the
menu-built parts of the HUD fade with the rest; it is set back to 1 straight after the HUD is drawn.
=====================
*/
constexpr int DYNAMIC_HUD_FADE_IN_MS = 150;
constexpr int DYNAMIC_HUD_FADE_OUT_MS = 1000;
constexpr int DYNAMIC_HUD_ENEMY_CHECK_MS = 250;

constexpr int DYNAMIC_HUD_PICKUP_MIN = 5; // a rise this big at once is a pickup, not regeneration

struct dynamicHud_t
{
	qboolean started;
	qboolean valid;
	int lastTime;
	int wakeTime;
	int nextEnemyCheck;
	qboolean enemyNear;
	float alpha;
	int health;
	int armor;
	int weapon;
	int ammo;
	int forcePower;
	int sprintFuel;
	int jetpackFuel;
	int cloakFuel;
	int barrierFuel;
	qboolean saberOn;
};

static dynamicHud_t dynamicHud;

// an enemy close by: after the player, or in sight
static qboolean CG_DynamicHudEnemyNear()
{
	const int player_num = cg.snap->ps.clientNum;
	const gentity_t* player = &g_entities[player_num];
	const float range = cg_dynamicHudRange.value > 0.0f ? cg_dynamicHudRange.value : 1024.0f;

	if (!player->client)
	{
		return qfalse;
	}

	for (int i = 0; i < ENTITYNUM_WORLD; i++)
	{
		const gentity_t* ent = &g_entities[i];

		if (i == player_num || !ent->inuse || !ent->client || ent->health <= 0)
		{
			continue;
		}
		if (ent->enemy != player
			&& (player->client->enemyTeam == TEAM_FREE || ent->client->playerTeam != player->client->enemyTeam))
		{
			continue;
		}

		vec3_t spot = {};
		VectorCopy(ent->currentOrigin, spot);
		spot[2] += 16.0f;
		if (Distance(cg.refdef.vieworg, spot) > range)
		{
			continue;
		}
		if (ent->enemy == player)
		{
			return qtrue;
		}

		trace_t tr;
		CG_Trace(&tr, cg.refdef.vieworg, vec3_origin, vec3_origin, spot, player_num, CONTENTS_SOLID);
		if (tr.fraction >= 1.0f || tr.entityNum == i)
		{
			return qtrue;
		}
	}
	return qfalse;
}

// the player is "in action" this frame (also notes the values that wake the HUD when they change)
static qboolean CG_DynamicHudWake()
{
	playerState_t* ps = &cg.predictedPlayerState; // (SaberActive() is not const)
	const int weapon = ps->weapon;
	const int ammo = weapon > WP_NONE && weapon < WP_NUM_WEAPONS ? ps->ammo[weaponData[weapon].ammoIndex] : 0;
	const qboolean saber_on = weapon == WP_SABER && ps->SaberActive() ? qtrue : qfalse;
	qboolean wake = qfalse;

	if (dynamicHud.valid)
	{
		if (cg.snap->ps.stats[STAT_HEALTH] < dynamicHud.health // damage
			|| cg.snap->ps.stats[STAT_HEALTH] >= dynamicHud.health + DYNAMIC_HUD_PICKUP_MIN // a health pickup
			|| cg.snap->ps.stats[STAT_ARMOR] < dynamicHud.armor
			|| cg.snap->ps.stats[STAT_ARMOR] >= dynamicHud.armor + DYNAMIC_HUD_PICKUP_MIN
			|| weapon != dynamicHud.weapon // weapon change
			|| weapon == dynamicHud.weapon && ammo < dynamicHud.ammo // firing
			|| weapon == dynamicHud.weapon && ammo >= dynamicHud.ammo + DYNAMIC_HUD_PICKUP_MIN // an ammo pickup
			|| ps->forcePower < dynamicHud.forcePower // a Force power used
			|| ps->sprintFuel < dynamicHud.sprintFuel
			|| ps->jetpackFuel < dynamicHud.jetpackFuel
			|| ps->cloakFuel < dynamicHud.cloakFuel
			|| ps->BarrierFuel < dynamicHud.barrierFuel
			|| saber_on && !dynamicHud.saberOn) // the saber ignited
		{
			wake = qtrue;
		}
	}
	dynamicHud.valid = qtrue;
	dynamicHud.health = cg.snap->ps.stats[STAT_HEALTH];
	dynamicHud.armor = cg.snap->ps.stats[STAT_ARMOR];
	dynamicHud.weapon = weapon;
	dynamicHud.ammo = ammo;
	dynamicHud.forcePower = ps->forcePower;
	dynamicHud.sprintFuel = ps->sprintFuel;
	dynamicHud.jetpackFuel = ps->jetpackFuel;
	dynamicHud.cloakFuel = ps->cloakFuel;
	dynamicHud.barrierFuel = ps->BarrierFuel;
	dynamicHud.saberOn = saber_on;

	// the saber in use (swings, blocks, parries, ignition / putting away) or block held
	if (weapon == WP_SABER && ps->saberMove != LS_READY && ps->saberMove != LS_NONE)
	{
		wake = qtrue;
	}
	if (ps->ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK)
	{
		wake = qtrue;
	}
	// a gun fired, charged, aimed or being changed
	if (weapon != WP_SABER && weapon != WP_NONE
		&& (ps->weaponstate == WEAPON_FIRING
			|| ps->weaponstate == WEAPON_CHARGING
			|| ps->weaponstate == WEAPON_CHARGING_ALT
			|| ps->communicatingflags & 1 << CF_AIMINGGUN))
	{
		wake = qtrue;
	}
	if (ps->weaponstate == WEAPON_RAISING || ps->weaponstate == WEAPON_DROPPING)
	{
		wake = qtrue;
	}
	// the Force in use
	if (ps->forcePowersActive)
	{
		wake = qtrue;
	}
	// a select bar open
	if (cg.weaponSelectTime + WEAPON_SELECT_TIME > cg.time
		|| cg.inventorySelectTime + WEAPON_SELECT_TIME > cg.time
		|| cg.forcepowerSelectTime + WEAPON_SELECT_TIME > cg.time)
	{
		wake = qtrue;
	}
	// an enemy close by (checked a few times a second)
	if (cg.time >= dynamicHud.nextEnemyCheck || cg.time < dynamicHud.nextEnemyCheck - DYNAMIC_HUD_ENEMY_CHECK_MS)
	{
		dynamicHud.enemyNear = CG_DynamicHudEnemyNear();
		dynamicHud.nextEnemyCheck = cg.time + DYNAMIC_HUD_ENEMY_CHECK_MS;
	}
	if (dynamicHud.enemyNear)
	{
		wake = qtrue;
	}
	return wake;
}

// the HUD's alpha this frame: 1 shown, 0 hidden
static float CG_DynamicHudAlpha()
{
	if (!cg_dynamicHud.integer)
	{
		dynamicHud.valid = qfalse;
		dynamicHud.alpha = 1.0f;
		return 1.0f;
	}
	if (!dynamicHud.started || cg.time < dynamicHud.lastTime || cg.time < dynamicHud.wakeTime)
	{
		// first frame / new map / loaded game: start shown
		memset(&dynamicHud, 0, sizeof dynamicHud);
		dynamicHud.started = qtrue;
		dynamicHud.alpha = 1.0f;
		dynamicHud.wakeTime = cg.time;
		dynamicHud.lastTime = cg.time;
	}
	if (CG_DynamicHudWake())
	{
		dynamicHud.wakeTime = cg.time;
	}
	// (2026-12-12, Jace / DH) in any vehicle (pilot or passenger, an animal too) the HUD stays fully shown; after
	// getting off it fades as before (cg_dynamicHudTime after the ride)
	if (cg.predictedPlayerState.m_iVehicleNum)
	{
		dynamicHud.wakeTime = cg.time;
		dynamicHud.lastTime = cg.time;
		dynamicHud.alpha = 1.0f;
		return 1.0f;
	}

	int frame_ms = cg.time - dynamicHud.lastTime;
	if (frame_ms > 100)
	{
		frame_ms = 100;
	}
	dynamicHud.lastTime = cg.time;

	const int hold = cg_dynamicHudTime.integer > 0 ? cg_dynamicHudTime.integer : 0;
	if (cg.time - dynamicHud.wakeTime <= hold)
	{
		dynamicHud.alpha += static_cast<float>(frame_ms) / DYNAMIC_HUD_FADE_IN_MS;
	}
	else
	{
		dynamicHud.alpha -= static_cast<float>(frame_ms) / DYNAMIC_HUD_FADE_OUT_MS;
	}
	if (dynamicHud.alpha > 1.0f)
	{
		dynamicHud.alpha = 1.0f;
	}
	else if (dynamicHud.alpha < 0.0f)
	{
		dynamicHud.alpha = 0.0f;
	}
	return dynamicHud.alpha;
}

// the renderer fades the 2D drawing between these two (r_hudAlpha); the colour is set again so the fade applies to
// the next picture too
static void CG_DynamicHudBegin(const float alpha)
{
	if (alpha > 0.0f && alpha < 1.0f)
	{
		cgi_Cvar_Set("r_hudAlpha", va("%.3f", alpha));
		cgi_R_SetColor(nullptr);
	}
}

static void CG_DynamicHudEnd(const float alpha)
{
	if (alpha > 0.0f && alpha < 1.0f)
	{
		cgi_Cvar_Set("r_hudAlpha", "1");
		cgi_R_SetColor(nullptr);
	}
}

// the HUD's fade this frame (set in CG_Draw2D), for the radar, which is drawn later but fades with the HUD
static float cg_dynamicHudFrameAlpha = 1.0f;

// Saber lock meter (cg_saberLockMeter 1, 2026-11-09): a bar at the bottom middle of the screen while the player is in a
// saber lock. Blue = the player's side, red = the enemy's; the marker is the lock position (WP_SaberLockMeterProgress,
// the lock anim frame PM_SaberLocked pushes). The thin bar under it is the lock time left.
extern float WP_SaberLockMeterProgress(gentity_t* ent, float* time_frac); // game/wp_saber.cpp

static void CG_DrawSaberLockMeter()
{
	static float shown = 0.5f;
	static int last_time = 0;

	if (!cg_saberLockMeter.integer || cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		shown = 0.5f;
		return;
	}
	if (!(cg.predictedPlayerState.communicatingflags & 1 << CF_SABERLOCKING))
	{
		shown = 0.5f;
		return;
	}
	gentity_t* player = cg_entities[cg.snap->ps.clientNum].gent;
	float time_frac = 0.0f;
	const float progress = WP_SaberLockMeterProgress(player, &time_frac);
	if (progress < 0.0f)
	{
		shown = 0.5f;
		return;
	}

	// glide to the new position instead of jumping a whole push at once
	int msec = cg.time - last_time;
	last_time = cg.time;
	if (msec < 0 || msec > 200)
	{
		msec = 200;
	}
	const float blend = msec / 80.0f > 1.0f ? 1.0f : msec / 80.0f;
	shown += (progress - shown) * blend;

	const float ratio = cg_hudRatio.integer ? cgs.widthRatioCoef : 1.0f;
	const float w = 200.0f * ratio;
	const float h = 8.0f;
	const float x = (SCREEN_WIDTH - w) * 0.5f;
	const float y = 452.0f; // bottom of the screen, between the HUD corners (DH 2026-11-09; was 372, under the middle)
	const float split = w * shown;

	vec4_t back = { 0.0f, 0.0f, 0.0f, 0.6f };
	vec4_t mine = { 0.25f, 0.55f, 1.0f, 0.9f };
	vec4_t theirs = { 1.0f, 0.22f, 0.15f, 0.9f };
	vec4_t frame = { 0.85f, 0.75f, 0.4f, 1.0f };
	vec4_t marker = { 1.0f, 1.0f, 1.0f, 1.0f };
	vec4_t timer = { 0.85f, 0.75f, 0.4f, 0.8f };

	if (shown > 0.85f || shown < 0.15f)
	{
		// close to the end: the marker pulses
		marker[3] = 0.6f + 0.4f * sinf(cg.time * 0.02f);
	}

	CG_FillRect(x - 1.0f, y - 1.0f, w + 2.0f, h + 2.0f, back);
	CG_FillRect(x, y, split, h, mine);
	CG_FillRect(x + split, y, w - split, h, theirs);
	CG_FillRect(x + w * 0.5f - 0.5f, y, 1.0f, h, back); // the middle
	CG_FillRect(x + split - 1.0f, y - 2.0f, 2.0f, h + 4.0f, marker);
	CG_DrawRect(x - 1.0f, y - 1.0f, w + 2.0f, h + 2.0f, 1.0f, frame);
	CG_FillRect(x, y + h + 3.0f, w * time_frac, 2.0f, timer);
}

static void CG_Draw2D()
{
	char text[1024] = { 0 };
	int w = 0, y_pos = 0;
	const float scale = cg_textprintscale.value;
	const centity_t* cent = &cg_entities[cg.snap->ps.clientNum];

	// if we are taking a levelshot for the menu, don't draw anything
	if (cg.levelShot)
	{
		return;
	}

	if (cg_draw2D.integer == 0)
	{
		return;
	}

	if (cg.snap->ps.pm_type == PM_INTERMISSION)
	{
		CG_DrawIntermission();
		return;
	}

	CG_Draw2DScreenTints();

	//end credits
	if (cg_endcredits.integer)
	{
		if (!CG_Credits_Draw())
		{
			CG_DrawCredits(); // will probably get rid of this soon
		}
	}

	CGCam_DrawWideScreen();

	CG_DrawBatteryCharge();

	if (cg.snap->ps.forcePowersActive || cg.snap->ps.forceRageRecoveryTime > cg.time)
	{
		CG_DrawActivePowers();
	}

	// Draw this before the text so that any text won't get clipped off
	if (!in_camera)
	{
		CG_DrawZoomMask();
	}

	CG_DrawScrollText();
	CG_DrawCaptionText();

	if (in_camera)
	{
		//still draw the saber clash flare, but nothing else
		CG_SaberBlockFlare();
		if (cg_pazaakPrintTime && cg.centerPrintTime == cg_pazaakPrintTime)
		{
			CG_DrawCenterString(); // "Pazaak is unavailable at this time"
		}
		return;
	}

	if (CG_RenderingFromMiscCamera())
	{
		// purposely doing an early out when in a misc_camera, change it if needed.

		// allowing center print when in camera mode, probably just an alpha thing - dmv
		CG_DrawCenterString();
		return;
	}

	if (cg.snap->ps.powerups[PW_CLOAKED])
	{
		//draw it as long as it isn't full
		CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/cloaksense"));
	}
	else if (cg.predictedPlayerState.PlayerEffectFlags & 1 << PEF_BURNING)
	{
		if (cg.snap->ps.stats[STAT_HEALTH] <= 15)
		{
			CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/firesense"));
		}
	}
	else if (cg.predictedPlayerState.PlayerEffectFlags & 1 << PEF_FREEZING)
	{
		//draw it as long as it isn't full
		CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/stasissense"));
	}
	else if ((cg.snap->ps.stats[STAT_HEALTH] <= 25 && cg.snap->ps.stats[STAT_MAX_HEALTH] >= 100) ||
		(cg.snap->ps.stats[STAT_HEALTH] <= (cg.snap->ps.stats[STAT_MAX_HEALTH] / 3) && cg.snap->ps.stats[STAT_MAX_HEALTH] < 100))
	{
		//tint screen red
		CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/dmgsense"));
	}
	if (cg.snap->ps.forcePowersActive & 1 << FP_DARK_STASIS)
	{
		//Dark Stasis: the screen tinted red, pulsing, with the damage-sense ring round it
		const float pulse = 0.5f + 0.5f * sin(cg.time * 0.006f);
		const vec4_t dark_stasis_tint = { 0.55f, 0.0f, 0.0f, 0.16f + 0.12f * pulse };
		const vec4_t dark_stasis_ring = { 1.0f, 0.75f + 0.25f * pulse, 0.75f + 0.25f * pulse, 1.0f };

		CG_FillRect(0, 0, 640, 480, dark_stasis_tint);
		cgi_R_SetColor(dark_stasis_ring);
		CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/dmgsense"));
		cgi_R_SetColor(nullptr);
	}
	if (cg.snap->ps.forcePowersActive & 1 << FP_SEE)
	{
		//force sight is on
		//indicate this with sight cone thingy
		CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/jsense"));
	}
	if (cg.snap->ps.forcePowersActive & 1 << FP_PROJECTION)
	{
		// Force Projection: the caster looks through his copy's "remote" view (as MD 9)
		CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/droid_view"));
	}

	//if (cg.predictedPlayerState.hackingTime)
	//if (cg.predictedPlayerState.communicatingflags & (1 << HACKER))
	//if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCK_ADVANCE))
	//if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING))
	//if (cg.predictedPlayerState.communicatingflags & (1 << PROJECTING))
	//if (cg.predictedPlayerState.pm_flags & PMF_DASH_HELD)
	//if (cg.predictedPlayerState.ManualBlockingFlags & (1 << MBF_PROJBLOCKING))
	//if (cg.predictedPlayerState.userInt3 & (1 << FLAG_ATTACKFAKE))
	//if (cent->currentState.eFlags & EF2_DUAL_WEAPONS)
	//if (cent->currentState.eFlags & EF2_DUAL_PISTOLS)
	//if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_ACCURATEMISSILEBLOCKING)
	//if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_NPCBLOCKSTANCE)
	//if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_MISSILESTASIS)
	//if (cg_entities[cg.snap->ps.clientNum].currentState.userInt3 & 1 << FLAG_PERFECTBLOCK)
	//if (cg.snap->ps.userInt3 & (1 << FLAG_PERFECTBLOCK))
	//if (cg.predictedPlayerState.communicatingflags & (1 << CF_AIMINGGUN))
	//{//test for all sorts of shit... does it work? show me.
		//CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/jsense"));
		//CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/droid_view"));
	//}

	// the overhead bars, stacked (CG_DrawOverheadBars): health with cg_debugHealthBars, block points with
	// cg_drawblockpointbar and the stamina with them (cg_drawStaminaBar); all of them while force sight is on
	{
		const qboolean sight = cg.snap->ps.forcePowersActive & 1 << FP_SEE ? qtrue : qfalse;
		const qboolean drawBlock = cg_drawblockpointbar.integer || sight ? qtrue : qfalse;
		CG_DrawOverheadBars(cg_debugHealthBars.integer || sight ? qtrue : qfalse, drawBlock,
			drawBlock && cg_drawStaminaBar.integer ? qtrue : qfalse);
	}

	// the saber lock meter (cg_saberLockMeter, 2026-11-09)
	CG_DrawSaberLockMeter();

	// don't draw any status if dead
	if (cg.snap->ps.stats[STAT_HEALTH] > 0)
	{
		// the HUD: faded out when the player is not in action (cg_dynamicHud)
		const float hud_alpha = CG_DynamicHudAlpha();
		cg_dynamicHudFrameAlpha = hud_alpha;

		if (hud_alpha > 0.0f)
		{
			CG_DynamicHudBegin(hud_alpha);

			if (!(cent->gent &&
				cent->gent->s.eFlags & (EF_LOCKED_TO_WEAPON | EF_IN_ATST)) &&
				!G_IsRidingVehicle(cent->gent))
			{
				// HUD scale: the select bar stretches between the two (smaller) HUD bezels, its icons shrink
				// towards the bottom centre
				CG_HudScaleBegin(HUDX_STRETCH);
				CG_DrawIconBackground();
				CG_HudScaleBegin(HUDX_CENTER);
				cg_draw_inventory_select();
				CG_DrawForceSelect();
				CG_HudScaleEnd();
			}

			CG_HudScaleBegin(HUDX_CENTER);
			CG_DrawWeaponSelect();
			CG_HudScaleEnd();

			if (cg.zoomMode == 0)
			{
				CG_HudScaleBegin(HUDX_AUTO); // the side HUDs: each towards its own corner
				CG_DrawStats();
				CG_HudScaleEnd();
			}

			CG_DynamicHudEnd(hud_alpha);
		}
		// breath bar: the game's air timer (P_WorldEffects) while it is being used up - outside the dynamic HUD,
		// so it shows even when the HUD has faded out
		if (cg_drawAirBar.integer && g_entities[cg.snap->ps.clientNum].client)
		{
			const int airLeft = g_entities[cg.snap->ps.clientNum].client->airOutTime - level.time;
			if (airLeft < 11900)
			{
				CG_DrawAirBar(airLeft / 12000.0f);
			}
		}
		CG_DrawAmmoWarning();

		CG_DrawCrosshairNames();

		CG_DrawCrosshairItem();

		CG_DrawVehicleTargets();

		CG_RunRocketLocking();

		CG_DrawDownedNPCs(); // (2026-12-17: the symbol over every mission NPC that is down)

		CG_DrawPickupItem();

		CG_UseIcon();

		if (cg_genericTimerBar > cg.time)
		{
			//draw generic timing bar, can be used for whatever
			CG_DrawGenericTimerBar();
		}

		if (cg_slamTimerBar > cg.time)
		{
			//draw slam timing bar, can be used for Saberslam coldown
			CG_HudScaleBegin(HUDX_AUTO); // HUD scale: shrinks with the right HUD, beside it
			CG_DrawSlamTimerBar();
			CG_HudScaleEnd();
		}

		if (cg_dashTimerBar > cg.time)
		{
			//draw dash timing bar, can be used for Dash cooldown
			CG_HudScaleBegin(HUDX_AUTO); // HUD scale: shrinks with the right HUD, beside it
			CG_DrawDashTimerBar();
			CG_HudScaleEnd();
		}
	}
	CG_SaberClashFlare();

	float y = 0;
	if (cg_drawSnapshot.integer)
	{
		y = CG_DrawSnapshot(y);
	}
	if (cg_drawFPS.integer)
	{
		y = CG_DrawFPS(y);
	}
	if (cg_drawTimer.integer)
	{
		y = CG_DrawTimer(y);
	}

	// don't draw center string if scoreboard is up
	if (!CG_DrawScoreboard())
	{
		CG_DrawCenterString();
	}
	// the radar fades with the dynamic HUD (still drawn when fully faded, so its missile lock warnings keep sounding)
	const float radar_alpha = cg_dynamicHudFrameAlpha;
	cg_dynamicHudFrameAlpha = 1.0f;
	if (cg_drawRadar.integer)
	{
		if (radar_alpha < 1.0f)
		{
			cgi_Cvar_Set("r_hudAlpha", va("%.3f", radar_alpha > 0.0f ? radar_alpha : 0.0f));
			cgi_R_SetColor(nullptr);
		}
		CG_HudScaleBegin(HUDX_AUTO); // HUD scale: towards the top right corner
		cg_draw_radar(y);
		CG_HudScaleEnd();
		if (radar_alpha < 1.0f)
		{
			cgi_Cvar_Set("r_hudAlpha", "1");
			cgi_R_SetColor(nullptr);
		}
	}

	if (missionInfo_Updated)
	{
		if (cg.predictedPlayerState.pm_type != PM_DEAD)
		{
			if (!cg.missionInfoFlashTime)
			{
				cg.missionInfoFlashTime = cg.time + cg_missionInfoFlashTime.integer;
			}

			if (cg.missionInfoFlashTime < cg.time) // Time's up.  They didn't read it.
			{
				cg.missionInfoFlashTime = 0;
				missionInfo_Updated = qfalse;

				CG_ClearDataPadCvars();
			}

			cgi_SP_GetStringTextString("SP_INGAME_NEW_OBJECTIVE_INFO", text, sizeof text);

			y_pos = 20;
			w = cgi_R_Font_StrLenPixels(text, cgs.media.qhFontMedium, scale);
			const int x_pos = SCREEN_WIDTH / 2 - w / 2;
			cgi_R_Font_DrawString(x_pos, y_pos, text, colorTable[CT_LTRED1], cgs.media.qhFontMedium, -1, scale);
		}
	}

	if (cg.weaponPickupTextTime > cg.time)
	{
		y_pos = 5;
		gi.Cvar_VariableStringBuffer("cg_WeaponPickupText", text, sizeof text);

		w = cgi_R_Font_StrLenPixels(text, cgs.media.qhFontMedium, scale);
		const int x_pos = SCREEN_WIDTH / 2 - w / 2;

		cgi_R_Font_DrawString(x_pos, y_pos, text, colorTable[CT_WHITE], cgs.media.qhFontMedium, -1, scale);
	}

	// the weapon / force wheel, while its key is held (cg_main.cpp)
	CG_DrawMDWheel();
}

/*
===================
CG_DrawIconBackground

Choose the proper background for the icons, scale it depending on if your opening or
closing the icon section of the HU
===================
*/
void CG_DrawIconBackground()
{
	int height = 0, x_add = 0, x2 = 0, y2 = 0;
	int background_width = 0, background_height = 0;
	qhandle_t background = 0;
	const Vehicle_t* p_veh = nullptr;
	const float hud_ratio = cg_hudRatio.integer ? cgs.widthRatioCoef : 1.0f;

	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	if (cg_hudFiles.integer)
	{
		//simple hud
		return;
	}

	// Are we in zoom mode or the HUD is turned off?
	if (cg.zoomMode != 0 || !cg_drawHUD.integer)
	{
		return;
	}

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && cg_saberLockCinematicCamera.integer)
	{
		return;
	}

	if (cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
	{
		return;
	}

	if ((p_veh = G_IsRidingVehicle(cg_entities[0].gent)) != nullptr)
	{
		return;
	}

	if (!cgi_UI_GetMenuInfo("iconbackground", &x2, &y2, &background_width, &background_height))
	{
		return;
	}

	int prong_left_x = x2 + 37;
	int prong_right_x = x2 + 544;

	if (cg.inventorySelectTime + WEAPON_SELECT_TIME > cg.time || cgs.media.currentBackground == ICON_INVENTORY)
		// Display inventory background?
	{
		background = cgs.media.inventoryIconBackground;
	}
	else if (cg.weaponSelectTime + WEAPON_SELECT_TIME > cg.time || cgs.media.currentBackground == ICON_WEAPONS)
		// Display weapon background?
	{
		background = cgs.media.weaponIconBackground;
	}
	else // Display force background?
	{
		background = cgs.media.forceIconBackground;
	}

	if (cg.iconSelectTime + WEAPON_SELECT_TIME < cg.time) // Time is up for the HUD to display
	{
		if (background && cg.iconHUDActive)
			// The time is up, but we still need to move the prongs back to their original position
		{
			constexpr float shutdown_time = 130.0f;
			cg.iconHUDPercent = (cg.time - (cg.iconSelectTime + WEAPON_SELECT_TIME)) / shutdown_time;
			cg.iconHUDPercent = 1.0f - cg.iconHUDPercent;

			if (cg.iconHUDPercent < 0)
			{
				cg.iconHUDActive = qfalse;
				cg.iconHUDPercent = 0;
			}

			x_add = 8 * cg.iconHUDPercent;

			height = static_cast<int>(60.0f * cg.iconHUDPercent);
			CG_DrawPic(x2 + 60, y2 + 30, 460, -height, background); // Top half
			CG_DrawPic(x2 + 60, y2 + 30 - 2, 460, height, background); // Bottom half
		}
		else
		{
			x_add = 0;
		}

		cgi_R_SetColor(colorTable[CT_WHITE]);
		CG_DrawPic(prong_left_x + x_add * hud_ratio, y2 - 10, 40 * hud_ratio, 80, cgs.media.weaponProngsOff);
		CG_DrawPic(prong_right_x - x_add * hud_ratio, y2 - 10, -40 * hud_ratio, 80, cgs.media.weaponProngsOff);

		return;
	}

	prong_left_x = x2 + 37;
	prong_right_x = x2 + 544;

	if (!cg.iconHUDActive)
	{
		const int t = cg.time - cg.iconSelectTime;
		cg.iconHUDPercent = t / 130.0f;

		// Calc how far into opening sequence we are
		if (cg.iconHUDPercent > 1)
		{
			cg.iconHUDActive = qtrue;
			cg.iconHUDPercent = 1;
		}
		else if (cg.iconHUDPercent < 0)
		{
			cg.iconHUDPercent = 0;
		}
	}
	else
	{
		cg.iconHUDPercent = 1;
	}

	cgi_R_SetColor(colorTable[CT_WHITE]);
	height = static_cast<int>(60.0f * cg.iconHUDPercent);
	CG_DrawPic(x2 + 60, y2 + 30, 460, -height, background); // Top half
	CG_DrawPic(x2 + 60, y2 + 30 - 2, 460, height, background); // Bottom half

	// And now for the prongs
	if (cg.inventorySelectTime + WEAPON_SELECT_TIME > cg.time)
	{
		cgs.media.currentBackground = ICON_INVENTORY;
		background = cgs.media.inventoryProngsOn;
	}
	else if (cg.weaponSelectTime + WEAPON_SELECT_TIME > cg.time)
	{
		cgs.media.currentBackground = ICON_WEAPONS;
		background = cgs.media.weaponProngsOn;
	}
	else
	{
		cgs.media.currentBackground = ICON_FORCE;
		background = cgs.media.forceProngsOn;
	}

	// Side Prongs
	cgi_R_SetColor(colorTable[CT_WHITE]);
	x_add = 8 * cg.iconHUDPercent;
	CG_DrawPic(prong_left_x + x_add * hud_ratio, y2 - 10, 40 * hud_ratio, 80, background);
	CG_DrawPic(prong_right_x - x_add * hud_ratio, y2 - 10, -40 * hud_ratio, 80, background);
}

/*
=====================
CG_DrawActive

Perform all drawing needed to completely fill the screen
=====================
*/
void CG_DrawActive(const stereoFrame_t stereo_view)
{
	float separation = 0.0f;
	vec3_t base_org = {};

	// optionally draw the info screen instead
	if (!cg.snap)
	{
		CG_DrawInformation();
		return;
	}

	//FIXME: these globals done once at start of frame for various funcs
	AngleVectors(cg.refdefViewAngles, vfwd, vright, vup);
	VectorCopy(vfwd, vfwd_n);
	VectorCopy(vright, vright_n);
	VectorCopy(vup, vup_n);
	VectorNormalize(vfwd_n);
	VectorNormalize(vright_n);
	VectorNormalize(vup_n);

	switch (stereo_view)
	{
	case STEREO_CENTER:
		separation = 0;
		break;
	case STEREO_LEFT:
		separation = -cg_stereoSeparation.value / 2;
		break;
	case STEREO_RIGHT:
		separation = cg_stereoSeparation.value / 2;
		break;
	default:
		separation = 0;
		CG_Error("CG_DrawActive: Undefined stereoView");
	}

	// clear around the rendered view if sized down
	CG_TileClear();

	// offset vieworg appropriately if we're doing stereo separation
	VectorCopy(cg.refdef.vieworg, base_org);
	if (separation != 0)
	{
		VectorMA(cg.refdef.vieworg, -separation, cg.refdef.viewaxis[1], cg.refdef.vieworg);
	}

	if (cg.zoomMode == 3 && cg.snap->ps.batteryCharge) // doing the Light amp goggles thing
	{
		cgi_R_LAGoggles();
	}

	if (cg.snap->ps.forcePowersActive & 1 << FP_SEE)
	{
		cg.refdef.rdflags |= RDF_ForceSightOn;
	}

	cg.refdef.rdflags |= RDF_DRAWSKYBOX;

	// draw 3D view
	cgi_R_RenderScene(&cg.refdef);

	// restore original viewpoint if running stereo
	if (separation != 0)
	{
		VectorCopy(base_org, cg.refdef.vieworg);
	}

	// draw status bar and other floating elements
	CG_Draw2D();
}