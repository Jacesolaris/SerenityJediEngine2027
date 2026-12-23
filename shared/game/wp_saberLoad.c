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

/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///
///																																///
///																																///
///													SERENITY JEDI ENGINE														///
///										          LIGHTSABER COMBAT SYSTEM													    ///
///																																///
///						      System designed by Serenity and modded by JaceSolaris. (c) 2026 SJE   		                    ///
///								    https://www.moddb.com/mods/serenityjediengine-20											///
///																																///
/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///

//wp_saberLoad.cpp

#include "qcommon/q_shared.h"
#ifdef SP_GAME
#include "game/g_local.h"
#include "game/wp_saber.h"
#include "cgame/cg_local.h"

extern qboolean G_ParseLiteral(const char** data, const char* string);
extern saber_colors_t TranslateSaberColor(const char* name);
extern qboolean PM_SaberInStart(int move);
extern qboolean PM_SaberInTransition(int move);
extern qboolean PM_SaberInAttack(int move);

extern stringID_table_t FPTable[];

constexpr auto MAX_SABER_DATA_SIZE = 1024 * 1024 * 16; // 16mb, was 512kb;
char SaberParms[MAX_SABER_DATA_SIZE];

void Saber_SithSwordPrecache()
{
	//*SIGH* special sounds used by the sith sword
	int i = 0;
	for (i = 1; i < 5; i++)
	{
		G_SoundIndex(va("sound/weapons/sword/stab%d.wav", i));
	}
	for (i = 1; i < 5; i++)
	{
		G_SoundIndex(va("sound/weapons/sword/swing%d.wav", i));
	}
	for (i = 1; i < 7; i++)
	{
		G_SoundIndex(va("sound/weapons/sword/fall%d.wav", i));
	}

	for (i = 1; i < 4; i++)
	{
		G_SoundIndex(va("sound/weapons/sword/spin%d.wav", i));
	}
}

stringID_table_t SaberTable[] =
{
#else
#include "game/bg_public.h"
#include "game/bg_local.h"
#include "game/w_saber.h"

#ifdef _GAME
#include "game/g_local.h"
#elif _CGAME
#include "cgame/cg_local.h"
#elif UI_BUILD
#include "ui/ui_local.h"
#endif
#include <stdlib.h>

qboolean BG_SaberIsCrossguard(const saberInfo_t* saber);
extern stringID_table_t animTable[MAX_ANIMATIONS + 1];

int BG_SoundIndex(const char* sound)
{
#ifdef _GAME
	return G_SoundIndex(sound);
#elif defined(_CGAME) || defined(UI_BUILD)
	return trap->S_RegisterSound(sound);
#endif
}

extern stringID_table_t FPTable[];

#define MAX_SABER_DATA_SIZE (1024*1024*16) // 16mb, was 512kb
static char saberParms[MAX_SABER_DATA_SIZE];

stringID_table_t saberTable[] =
{
#endif
	ENUM2STRING(SABER_NONE),
	ENUM2STRING(SABER_SINGLE), // Base Jka
	ENUM2STRING(SABER_STAFF), // Base Jka
	//Custom Jka Sabers
	ENUM2STRING(SABER_BROAD),
	ENUM2STRING(SABER_PRONG),
	ENUM2STRING(SABER_DAGGER),
	ENUM2STRING(SABER_ARC),
	ENUM2STRING(SABER_SAI),
	ENUM2STRING(SABER_CLAW),
	ENUM2STRING(SABER_LANCE),
	ENUM2STRING(SABER_STAR),
	ENUM2STRING(SABER_TRIDENT),
	ENUM2STRING(SABER_SITH_SWORD),// Tavion sword
	// custom Added sabers for specific animations
	ENUM2STRING(SABER_SINGLE_ANAKIN),
	ENUM2STRING(SABER_SINGLE_KENOBI),
	ENUM2STRING(SABER_SINGLE_KESTIS),
	ENUM2STRING(SABER_SINGLE_DARKFORCES),
	ENUM2STRING(SABER_SINGLE_DOOKU),
	ENUM2STRING(SABER_SINGLE_GALEN),
	ENUM2STRING(SABER_SINGLE_QUIGON),
	ENUM2STRING(SABER_DUAL_GRIE),
	ENUM2STRING(SABER_DUAL_GRIE4),
	ENUM2STRING(SABER_SINGLE_KOTOR),
	ENUM2STRING(SABER_SINGLE_LUKE),
	ENUM2STRING(SABER_SINGLE_WINDU),
	ENUM2STRING(SABER_SINGLE_MAUL),
	ENUM2STRING(SABER_STAFF_MAUL),
	ENUM2STRING(SABER_SINGLE_MOVIEDUELS),
	ENUM2STRING(SABER_SINGLE_OBIWAN),
	ENUM2STRING(SABER_SINGLE_PALP),
	ENUM2STRING(SABER_SINGLE_KYLO_REN),
	ENUM2STRING(SABER_SINGLE_REY),
	ENUM2STRING(SABER_SINGLE_VADER),
	ENUM2STRING(SABER_SINGLE_YODA),
	// custom added sabers for specific models
	ENUM2STRING(SABER_SINGLE_BACKHAND),
	ENUM2STRING(SABER_SINGLE_ASBACKHAND),
	ENUM2STRING(SABER_STAFF_ELECTROSTAFF),
	//Misc added sabers
	ENUM2STRING(SABER_SINGLE_CLASSIC),
	ENUM2STRING(SABER_UNSTABLE),
	ENUM2STRING(SABER_STAFF_UNSTABLE),
	ENUM2STRING(SABER_THIN),
	ENUM2STRING(SABER_STAFF_THIN),
	ENUM2STRING(SABER_SFX),
	ENUM2STRING(SABER_STAFF_SFX),
	ENUM2STRING(SABER_CUSTOMSFX),
	{ "", -1 }
};

stringID_table_t saber_moveTable[] =
{
	ENUM2STRING(LS_INVALID),

	ENUM2STRING(LS_NONE),
	// General movements with saber
	ENUM2STRING(LS_READY),
	ENUM2STRING(LS_DRAW),
	ENUM2STRING(LS_DRAW2),
	ENUM2STRING(LS_DRAW3),
	ENUM2STRING(LS_PUTAWAY),
	// Attacks
	ENUM2STRING(LS_A_TL2BR),
	ENUM2STRING(LS_A_L2R),
	ENUM2STRING(LS_A_BL2TR),
	ENUM2STRING(LS_A_BR2TL),
	ENUM2STRING(LS_A_R2L),
	ENUM2STRING(LS_A_TR2BL),
	ENUM2STRING(LS_A_T2B),
	ENUM2STRING(LS_A_BACKSTAB),
	ENUM2STRING(LS_A_BACKSTAB_B),
	ENUM2STRING(LS_A_BACK),
	ENUM2STRING(LS_A_BACK_CR),
	ENUM2STRING(LS_ROLL_STAB),
	ENUM2STRING(LS_A_LUNGE),
	ENUM2STRING(LS_A_JUMP_T__B_),
	ENUM2STRING(LS_A_JUMP_PALP_),
	ENUM2STRING(LS_A_FLIP_STAB),
	ENUM2STRING(LS_A_FLIP_SLASH),
	ENUM2STRING(LS_JUMPATTACK_DUAL),
	ENUM2STRING(LS_GRIEVOUS_LUNGE),
	ENUM2STRING(LS_JUMPATTACK_ARIAL_LEFT),
	ENUM2STRING(LS_JUMPATTACK_ARIAL_RIGHT),
	ENUM2STRING(LS_JUMPATTACK_CART_LEFT),
	ENUM2STRING(LS_JUMPATTACK_CART_RIGHT),
	ENUM2STRING(LS_JUMPATTACK_STAFF_LEFT),
	ENUM2STRING(LS_JUMPATTACK_STAFF_RIGHT),
	ENUM2STRING(LS_BUTTERFLY_LEFT),
	ENUM2STRING(LS_BUTTERFLY_RIGHT),
	ENUM2STRING(LS_A_BACKFLIP_ATK),
	ENUM2STRING(LS_SPINATTACK_DUAL),
	ENUM2STRING(LS_SPINATTACK_GRIEV),
	ENUM2STRING(LS_SPINATTACK),
	ENUM2STRING(LS_LEAP_ATTACK),
#ifndef SP_GAME
	ENUM2STRING(LS_LEAP_ATTACK2),
#endif
	ENUM2STRING(LS_SWOOP_ATTACK_RIGHT),
	ENUM2STRING(LS_SWOOP_ATTACK_LEFT),
	ENUM2STRING(LS_TAUNTAUN_ATTACK_RIGHT),
	ENUM2STRING(LS_TAUNTAUN_ATTACK_LEFT),
	ENUM2STRING(LS_KICK_F),
	ENUM2STRING(LS_KICK_F2),
	ENUM2STRING(LS_KICK_B),
	ENUM2STRING(LS_KICK_B2),
	ENUM2STRING(LS_KICK_B3),
	ENUM2STRING(LS_KICK_R),
	ENUM2STRING(LS_SLAP_R),
	ENUM2STRING(LS_KICK_L),
	ENUM2STRING(LS_SLAP_L),
	ENUM2STRING(LS_KICK_S),
	ENUM2STRING(LS_KICK_BF),
	ENUM2STRING(LS_KICK_RL),
	ENUM2STRING(LS_KICK_F_AIR),
	ENUM2STRING(LS_KICK_F_AIR2),
	ENUM2STRING(LS_KICK_B_AIR),
	ENUM2STRING(LS_KICK_R_AIR),
	ENUM2STRING(LS_KICK_L_AIR),
	ENUM2STRING(LS_STABDOWN),
	ENUM2STRING(LS_STABDOWN_STAFF),
	ENUM2STRING(LS_STABDOWN_DUAL),
	ENUM2STRING(LS_STABDOWN_BACKHAND),
	ENUM2STRING(LS_SMASHDOWN_SINGLE),
	ENUM2STRING(LS_SMASHDOWN_STAFF),
	ENUM2STRING(LS_SMASHDOWN_DUAL),
	ENUM2STRING(LS_DUAL_SPIN_PROTECT),
	ENUM2STRING(LS_DUAL_SPIN_PROTECT_GRIE),
	ENUM2STRING(LS_STAFF_SOULCAL),
	ENUM2STRING(LS_YODA_SPECIAL),
	ENUM2STRING(LS_A1_SPECIAL),
	ENUM2STRING(LS_A2_SPECIAL),
	ENUM2STRING(LS_A3_SPECIAL),
	ENUM2STRING(LS_A4_SPECIAL),
	ENUM2STRING(LS_A5_SPECIAL),
	ENUM2STRING(LS_GRIEVOUS_SPECIAL),
	ENUM2STRING(LS_UPSIDE_DOWN_ATTACK),
	ENUM2STRING(LS_PULL_ATTACK_STAB),
	ENUM2STRING(LS_PULL_ATTACK_SWING),
	ENUM2STRING(LS_SPINATTACK_ALORA),
	ENUM2STRING(LS_DUAL_FB),
	ENUM2STRING(LS_DUAL_LR),
	ENUM2STRING(LS_HILT_BASH),
	ENUM2STRING(LS_SMACK_R),
	ENUM2STRING(LS_SMACK_L),

	//starts
	ENUM2STRING(LS_S_TL2BR),
	ENUM2STRING(LS_S_L2R),
	ENUM2STRING(LS_S_BL2TR),
	ENUM2STRING(LS_S_BR2TL),
	ENUM2STRING(LS_S_R2L),
	ENUM2STRING(LS_S_TR2BL),
	ENUM2STRING(LS_S_T2B),

	//returns
	ENUM2STRING(LS_R_TL2BR),
	ENUM2STRING(LS_R_L2R),
	ENUM2STRING(LS_R_BL2TR),
	ENUM2STRING(LS_R_BR2TL),
	ENUM2STRING(LS_R_R2L),
	ENUM2STRING(LS_R_TR2BL),
	ENUM2STRING(LS_R_T2B),

	//transitions
	ENUM2STRING(LS_T1_BR__R), //40
	ENUM2STRING(LS_T1_BR_TR),
	ENUM2STRING(LS_T1_BR_T_),
	ENUM2STRING(LS_T1_BR_TL),
	ENUM2STRING(LS_T1_BR__L),
	ENUM2STRING(LS_T1_BR_BL),
	ENUM2STRING(LS_T1__R_BR), //46
	ENUM2STRING(LS_T1__R_TR),
	ENUM2STRING(LS_T1__R_T_),
	ENUM2STRING(LS_T1__R_TL),
	ENUM2STRING(LS_T1__R__L),
	ENUM2STRING(LS_T1__R_BL),
	ENUM2STRING(LS_T1_TR_BR), //52
	ENUM2STRING(LS_T1_TR__R),
	ENUM2STRING(LS_T1_TR_T_),
	ENUM2STRING(LS_T1_TR_TL),
	ENUM2STRING(LS_T1_TR__L),
	ENUM2STRING(LS_T1_TR_BL),
	ENUM2STRING(LS_T1_T__BR), //58
	ENUM2STRING(LS_T1_T___R),
	ENUM2STRING(LS_T1_T__TR),
	ENUM2STRING(LS_T1_T__TL),
	ENUM2STRING(LS_T1_T___L),
	ENUM2STRING(LS_T1_T__BL),
	ENUM2STRING(LS_T1_TL_BR), //64
	ENUM2STRING(LS_T1_TL__R),
	ENUM2STRING(LS_T1_TL_TR),
	ENUM2STRING(LS_T1_TL_T_),
	ENUM2STRING(LS_T1_TL__L),
	ENUM2STRING(LS_T1_TL_BL),
	ENUM2STRING(LS_T1__L_BR), //70
	ENUM2STRING(LS_T1__L__R),
	ENUM2STRING(LS_T1__L_TR),
	ENUM2STRING(LS_T1__L_T_),
	ENUM2STRING(LS_T1__L_TL),
	ENUM2STRING(LS_T1__L_BL),
	ENUM2STRING(LS_T1_BL_BR), //76
	ENUM2STRING(LS_T1_BL__R),
	ENUM2STRING(LS_T1_BL_TR),
	ENUM2STRING(LS_T1_BL_T_),
	ENUM2STRING(LS_T1_BL_TL),
	ENUM2STRING(LS_T1_BL__L),

	//Bounces
	ENUM2STRING(LS_B1_BR),
	ENUM2STRING(LS_B1__R),
	ENUM2STRING(LS_B1_TR),
	ENUM2STRING(LS_B1_T_),
	ENUM2STRING(LS_B1_TL),
	ENUM2STRING(LS_B1__L),
	ENUM2STRING(LS_B1_BL),

	//Deflected attacks
	ENUM2STRING(LS_D1_BR),
	ENUM2STRING(LS_D1__R),
	ENUM2STRING(LS_D1_TR),
	ENUM2STRING(LS_D1_T_),
	ENUM2STRING(LS_D1_TL),
	ENUM2STRING(LS_D1__L),
	ENUM2STRING(LS_D1_BL),
	ENUM2STRING(LS_D1_B_),

	//Reflected attacks
	ENUM2STRING(LS_V1_BR),
	ENUM2STRING(LS_V1__R),
	ENUM2STRING(LS_V1_TR),
	ENUM2STRING(LS_V1_T_),
	ENUM2STRING(LS_V1_TL),
	ENUM2STRING(LS_V1__L),
	ENUM2STRING(LS_V1_BL),
	ENUM2STRING(LS_V1_B_),

	// Broken parries
	ENUM2STRING(LS_H1_T_), //
	ENUM2STRING(LS_H1_TR),
	ENUM2STRING(LS_H1_TL),
	ENUM2STRING(LS_H1_BR),
	ENUM2STRING(LS_H1_B_),
	ENUM2STRING(LS_H1_BL),

	// Knockaways
	ENUM2STRING(LS_K1_T_), //
	ENUM2STRING(LS_K1_TR),
	ENUM2STRING(LS_K1_TL),
	ENUM2STRING(LS_K1_BR),
	ENUM2STRING(LS_K1_BL),

	// Parries
	ENUM2STRING(LS_PARRY_UP), //
	ENUM2STRING(LS_PARRY_FRONT), //
	ENUM2STRING(LS_PARRY_WALK), //
	ENUM2STRING(LS_PARRY_WALK_DUAL), //
	ENUM2STRING(LS_PARRY_WALK_STAFF), //
	ENUM2STRING(LS_PARRY_UR),
	ENUM2STRING(LS_PARRY_UL),
	ENUM2STRING(LS_PARRY_LR),
	ENUM2STRING(LS_PARRY_LL),

	// Projectile Reflections
	ENUM2STRING(LS_REFLECT_UP), //
	ENUM2STRING(LS_REFLECT_FRONT), //
	ENUM2STRING(LS_REFLECT_UR),
	ENUM2STRING(LS_REFLECT_UL),
	ENUM2STRING(LS_REFLECT_LR),
	ENUM2STRING(LS_REFLECT_LL),

	ENUM2STRING(LS_REFLECT_ATTACK_LEFT),
	ENUM2STRING(LS_REFLECT_ATTACK_RIGHT),
	ENUM2STRING(LS_REFLECT_ATTACK_FRONT),

	ENUM2STRING(LS_BLOCK_FULL_RIGHT),
	ENUM2STRING(LS_BLOCK_FULL_LEFT),

	ENUM2STRING(LS_PERFECTBLOCK_RIGHT),
	ENUM2STRING(LS_PERFECTBLOCK_LEFT),

	ENUM2STRING(LS_KNOCK_RIGHT),
	ENUM2STRING(LS_KNOCK_LEFT),
	ENUM2STRING(LS_JUMPDASH_ATTACK),

	{ "", -1 }
};

stringID_table_t SaberQuadrants[] = {
	ENUM2STRING(Q_BR),
	ENUM2STRING(Q_R),
	ENUM2STRING(Q_TR),
	ENUM2STRING(Q_T),
	ENUM2STRING(Q_TL),
	ENUM2STRING(Q_L),
	ENUM2STRING(Q_BL),
	ENUM2STRING(Q_B),
};

#ifdef SP_GAME
stringID_table_t HolsterTable[] =
{
	ENUM2STRING(HOLSTER_NONE),
	ENUM2STRING(HOLSTER_HIPS),
	ENUM2STRING(HOLSTER_BACK),
	ENUM2STRING(HOLSTER_LHIP),
	{ "none", HOLSTER_NONE },
	{ "hips", HOLSTER_HIPS },
	{ "back", HOLSTER_BACK },
	{ "lhip", HOLSTER_LHIP },
	{ "", -1 }
};
#else
//Also used in npc code
qboolean BG_ParseLiteral(const char** data, const char* string)
{
	const char* token = COM_ParseExt(data, qtrue);
	if (!token[0])
	{
		Com_Printf("unexpected EOF\n");
		return qtrue;
	}

	if (Q_stricmp(token, string))
	{
		Com_Printf("required string '%s' missing\n", string);
		return qtrue;
	}

	return qfalse;
}

static qboolean BG_ParseLiteralSilent(const char** data, const char* string)
{
	const char* token = COM_ParseExt(data, qtrue);
	if (!token[0])
	{
		return qtrue;
	}

	if (Q_stricmp(token, string))
	{
		return qtrue;
	}

	return qfalse;
}

static int BG_ParseSaberColorCode(const char* p, float* color)
{
	char c = *p++;
	if ((c >= 'a' && c < 'u') || (c >= 'A' && c < 'U'))
	{
		const int deg = ((c | 32) - 'a') * 360 / 24;
		const float angle = DEG2RAD(deg % 120);
		const float v = (cos(angle) / cos(M_PI / 3 - angle) + 1) / 3;
		if (deg <= 120)
		{
			color[0] = v;
			color[1] = 1 - v;
			color[2] = 0;
		}
		else if (deg <= 240)
		{
			color[0] = 0;
			color[1] = v;
			color[2] = 1 - v;
		}
		else
		{
			color[0] = 1 - v;
			color[1] = 0;
			color[2] = v;
		}
		return 1;
	}
	if ((c >= 'u' && c <= 'z') || (c >= 'U' && c <= 'Z'))
	{
		int val = 0;
		if (strlen(p) < 6)
		{
			color[0] = color[1] = color[2] = 1.0f;
			return 1;
		}
		for (int i = 0; i < 6; i++)
		{
			const char hex = p[i];
			int readHex;
			if (hex >= '0' && hex <= '9')
			{
				readHex = hex - '0';
			}
			else if (hex >= 'a' && hex <= 'f')
			{
				readHex = 0xa + hex - 'a';
			}
			else if (hex >= 'A' && hex <= 'F')
			{
				readHex = 0xa + hex - 'A';
			}
			else
			{
				color[0] = color[1] = color[2] = 1.0f;
				return 1;
			}
			if (i & 1)
			{
				val |= readHex;
				color[i >> 1] = val * (1 / 255.0f);
			}
			else
			{
				val = readHex << 4;
			}
		}
		return 7;
	}
	color[0] = color[1] = color[2] = 1.0f;
	return 0;
}

saber_colors_t TranslateSaberColor(const char* name)
{
	if (!Q_stricmp(name, "red"))
	{
		return SABER_RED;
	}
	if (!Q_stricmp(name, "orange"))
	{
		return SABER_ORANGE;
	}
	if (!Q_stricmp(name, "yellow"))
	{
		return SABER_YELLOW;
	}
	if (!Q_stricmp(name, "green"))
	{
		return SABER_GREEN;
	}
	if (!Q_stricmp(name, "blue"))
	{
		return SABER_BLUE;
	}
	if (!Q_stricmp(name, "purple"))
	{
		return SABER_PURPLE;
	}
	if (!Q_stricmp(name, "rgb"))
	{
		return SABER_RGB;
	}
	if (!Q_stricmp(name, "pimp"))
	{
		return SABER_PIMP;
	}
	if (!Q_stricmp(name, "white"))
	{
		return SABER_WHITE;
	}
	if (!Q_stricmp(name, "black"))
	{
		return SABER_BLACK;
	}
	if (!Q_stricmp(name, "scripted"))
	{
		return SABER_SCRIPTED;
	}
	if (!Q_stricmp(name, "lime"))
	{
		return SABER_LIME;
	}
	if (!Q_stricmp(name, "random"))
	{
		return Q_irand(SABER_ORANGE, SABER_PURPLE);
	}
	if (!Q_stricmp(name, "custom"))
	{
		return SABER_CUSTOM;
	}
	if (!Q_stricmp(name, "prequel_random"))
	{
		return Q_irand(SABER_GREEN, SABER_BLUE);
	}
	{
		float colors[3] = { 0 };
		int packed[3];
		BG_ParseSaberColorCode(name, colors);
		for (int i = 0; i < 3; i++)
		{
			packed[i] = (int)(colors[i] * 255);
		}
		return (saber_colors_t)(packed[0] + (packed[1] << 8) + (packed[2] << 16) + (1 << 24));
	}
}

const char* SaberColorToString(const saber_colors_t color)
{
	if (color == SABER_RED) return "red";
	if (color == SABER_ORANGE) return "orange";
	if (color == SABER_YELLOW) return "yellow";
	if (color == SABER_GREEN) return "green";
	if (color == SABER_BLUE) return "blue";
	if (color == SABER_PURPLE) return "purple";
	if (color == SABER_WHITE) return "white";
	if (color == SABER_BLACK) return "black";
	if (color == SABER_RGB) return "rgb";
	if (color == SABER_PIMP) return "pimp";
	if (color == SABER_SCRIPTED) return "scripted";
	if (color == SABER_LIME) return "lime";

	return NULL;
}
#endif

// SS_BLASTER (2026-10-14): style cycle order (SS_BLASTER is appended to the enum but cycles after SS_TAVION)
int BG_NextSaberStyleInCycle(const int style)
{
#ifdef SP_GAME
	static constexpr int cycle[] = { SS_FAST, SS_MEDIUM, SS_STRONG, SS_DESANN, SS_TAVION, SS_BLASTER, SS_DUAL, SS_STAFF };
	constexpr int count = static_cast<int>(sizeof cycle / sizeof cycle[0]);
#else
	static const int cycle[] = { SS_FAST, SS_MEDIUM, SS_STRONG, SS_DESANN, SS_TAVION, SS_BLASTER, SS_DUAL, SS_STAFF };
	const int count = (int)(sizeof cycle / sizeof cycle[0]);
#endif

	for (int i = 0; i < count; i++)
	{
		if (cycle[i] == style)
		{
			return i + 1 < count ? cycle[i + 1] : SS_NUM_SABER_STYLES;
		}
	}
	return style + 1;
}

saber_styles_t TranslateSaberStyle(const char* name)
{
	if (!Q_stricmp(name, "fast")) return SS_FAST;
	if (!Q_stricmp(name, "medium")) return SS_MEDIUM;
	if (!Q_stricmp(name, "strong")) return SS_STRONG;
	if (!Q_stricmp(name, "desann")) return SS_DESANN;
	if (!Q_stricmp(name, "blaster")) return SS_BLASTER; // SS_BLASTER (2026-10-14)
	if (!Q_stricmp(name, "tavion")) return SS_TAVION;
	if (!Q_stricmp(name, "dual")) return SS_DUAL;
	if (!Q_stricmp(name, "staff")) return SS_STAFF;

	return SS_NONE;
}

#ifdef SP_GAME
void WP_SaberFreeStrings(saberInfo_t& saber)
{
	if (saber.name && gi.bIsFromZone(saber.name, TAG_G_ALLOC))
	{
		gi.Free(saber.name);
		saber.name = nullptr;
	}
	if (saber.fullName && gi.bIsFromZone(saber.fullName, TAG_G_ALLOC))
	{
		gi.Free(saber.fullName);
		saber.fullName = nullptr;
	}
	if (saber.model && gi.bIsFromZone(saber.model, TAG_G_ALLOC))
	{
		gi.Free(saber.model);
		saber.model = nullptr;
	}
	if (saber.skin && gi.bIsFromZone(saber.skin, TAG_G_ALLOC))
	{
		gi.Free(saber.skin);
		saber.skin = nullptr;
	}
	if (saber.brokenSaber1 && gi.bIsFromZone(saber.brokenSaber1, TAG_G_ALLOC))
	{
		gi.Free(saber.brokenSaber1);
		saber.brokenSaber1 = nullptr;
	}
	if (saber.brokenSaber2 && gi.bIsFromZone(saber.brokenSaber2, TAG_G_ALLOC))
	{
		gi.Free(saber.brokenSaber2);
		saber.brokenSaber2 = nullptr;
	}
#else
saberType_t TranslateSaberType(const char* name)
{
	if (!Q_stricmp(name, "SABER_SINGLE"))//Base Jka
	{
		return SABER_SINGLE;
	}
	if (!Q_stricmp(name, "SABER_STAFF"))//Base Jka
	{
		return SABER_STAFF;
	}
	//Custom Jka Sabers
	if (!Q_stricmp(name, "SABER_DAGGER"))
	{
		return SABER_DAGGER;
	}
	if (!Q_stricmp(name, "SABER_BROAD"))
	{
		return SABER_BROAD;
	}
	if (!Q_stricmp(name, "SABER_PRONG"))
	{
		return SABER_PRONG;
	}
	if (!Q_stricmp(name, "SABER_ARC"))
	{
		return SABER_ARC;
	}
	if (!Q_stricmp(name, "SABER_SAI"))
	{
		return SABER_SAI;
	}
	if (!Q_stricmp(name, "SABER_CLAW"))
	{
		return SABER_CLAW;
	}
	if (!Q_stricmp(name, "SABER_LANCE"))
	{
		return SABER_LANCE;
	}
	if (!Q_stricmp(name, "SABER_STAR"))
	{
		return SABER_STAR;
	}
	if (!Q_stricmp(name, "SABER_TRIDENT"))
	{
		return SABER_TRIDENT;
	}
	if (!Q_stricmp(name, "SABER_SITH_SWORD"))// Tavion sword
	{
		return SABER_SITH_SWORD;
	}
	// custom Added sabers for specific animations
	if (!Q_stricmp(name, "SABER_SINGLE_ANAKIN"))
	{
		return SABER_SINGLE_ANAKIN;
	}
	if (!Q_stricmp(name, "SABER_SINGLE_KENOBI"))
	{
		return SABER_SINGLE_KENOBI;
	}
	if (!Q_stricmp(name, "SABER_SINGLE_KESTIS"))
	{
		return SABER_SINGLE_KESTIS;
	}
	if (!Q_stricmp(name, "SABER_SINGLE_DARKFORCES"))
	{
		return SABER_SINGLE_DARKFORCES;
	}
	if (!Q_stricmp(name, "SABER_SINGLE_DOOKU"))
	{
		return SABER_SINGLE_DOOKU;
	}
	if (!Q_stricmp(name, "SABER_SINGLE_GALEN"))
	{
		return SABER_SINGLE_GALEN;
	}
	if (!Q_stricmp(name, "SABER_SINGLE_QUIGON"))
	{
		return SABER_SINGLE_QUIGON;
	}
	if (!Q_stricmp(name, "SABER_DUAL_GRIE"))
	{
		return SABER_DUAL_GRIE;
	}
	if (!Q_stricmp(name, "SABER_DUAL_GRIE4"))
	{
		return SABER_DUAL_GRIE4;
	}
	if (!Q_stricmp(name, "SABER_SINGLE_KOTOR"))
	{
		return SABER_SINGLE_KOTOR;
	}
	if (!Q_stricmp(name, "SABER_SINGLE_LUKE"))
	{
		return SABER_SINGLE_LUKE;
	}
	if (!Q_stricmp(name, "SABER_SINGLE_WINDU"))
	{
		return SABER_SINGLE_WINDU;
	}
	if (!Q_stricmp(name, "SABER_SINGLE_MAUL"))
	{
		return SABER_SINGLE_MAUL;
	}
	if (!Q_stricmp(name, "SABER_STAFF_MAUL"))
	{
		return SABER_STAFF_MAUL;
	}
	if (!Q_stricmp(name, "SABER_SINGLE_MOVIEDUELS"))
	{
		return SABER_SINGLE_MOVIEDUELS;
	}
	if (!Q_stricmp(name, "SABER_SINGLE_OBIWAN"))
	{
		return SABER_SINGLE_OBIWAN;
	}
	if (!Q_stricmp(name, "SABER_SINGLE_PALP"))
	{
		return SABER_SINGLE_PALP;
	}
	if (!Q_stricmp(name, "SABER_SINGLE_KYLO_REN"))
	{
		return SABER_SINGLE_KYLO_REN;
	}
	if (!Q_stricmp(name, "SABER_SINGLE_REY"))
	{
		return SABER_SINGLE_REY;
	}
	if (!Q_stricmp(name, "SABER_SINGLE_VADER"))
	{
		return SABER_SINGLE_VADER;
	}
	if (!Q_stricmp(name, "SABER_SINGLE_YODA"))
	{
		return SABER_SINGLE_YODA;
	}
	// custom added sabers for specific models
	if (!Q_stricmp(name, "SABER_SINGLE_BACKHAND"))
	{
		return SABER_SINGLE_BACKHAND;
	}
	if (!Q_stricmp(name, "SABER_SINGLE_ASBACKHAND"))
	{
		return SABER_SINGLE_ASBACKHAND;
	}
	if (!Q_stricmp(name, "SABER_STAFF_ELECTROSTAFF"))
	{
		return SABER_STAFF_ELECTROSTAFF;
	}
	//Misc added sabers
	if (!Q_stricmp(name, "SABER_SINGLE_CLASSIC"))
	{
		return SABER_SINGLE_CLASSIC;
	}
	if (!Q_stricmp(name, "SABER_UNSTABLE"))
	{
		return SABER_UNSTABLE;
	}
	if (!Q_stricmp(name, "SABER_STAFF_UNSTABLE"))
	{
		return SABER_STAFF_UNSTABLE;
	}
	if (!Q_stricmp(name, "SABER_THIN"))
	{
		return SABER_THIN;
	}
	if (!Q_stricmp(name, "SABER_STAFF_THIN"))
	{
		return SABER_STAFF_THIN;
	}
	if (!Q_stricmp(name, "SABER_SFX"))
	{
		return SABER_SFX;
	}
	if (!Q_stricmp(name, "SABER_CUSTOMSFX"))
	{
		return SABER_CUSTOMSFX;
	}
	return SABER_SINGLE;
#endif
}

qboolean WP_SaberBladeUseSecondBladeStyle(const saberInfo_t* saber, const int bladeNum)
{
	if (saber
		&& saber->bladeStyle2Start > 0
		&& bladeNum >= saber->bladeStyle2Start)
		return qtrue;

	return qfalse;
}

qboolean WP_SaberBladeDoTransitionDamage(const saberInfo_t* saber, const int bladeNum)
{
	//use first blade style for this blade
	if (!WP_SaberBladeUseSecondBladeStyle(saber, bladeNum) && saber->saberFlags2 & SFL2_TRANSITION_DAMAGE)
		return qtrue;

	//use second blade style for this blade
	if (WP_SaberBladeUseSecondBladeStyle(saber, bladeNum) && saber->saberFlags2 & SFL2_TRANSITION_DAMAGE2)
		return qtrue;

	return qfalse;
}

#ifdef SP_GAME
qboolean WP_UseFirstValidSaberStyle(const gentity_t* ent, int* saberAnimLevel)
{
	if (ent && ent->client)
	{
		qboolean style_invalid = qfalse;
		int valid_styles = 0, style_num = 0;

		//initially, all styles are valid
		for (style_num = SS_NONE + 1; style_num < SS_NUM_SABER_STYLES; style_num++)
		{
			valid_styles |= 1 << style_num;
		}

		if (ent->client->ps.saber[0].Active()
			&& ent->client->ps.saber[0].stylesForbidden)
		{
			if (ent->client->ps.saber[0].stylesForbidden & 1 << *saberAnimLevel)
			{
				//not a valid style for first saber!
				style_invalid = qtrue;
				valid_styles &= ~ent->client->ps.saber[0].stylesForbidden;
			}
		}
		if (ent->client->ps.dualSabers)
		{
			//check second saber, too
			if (ent->client->ps.saber[1].Active()
				&& ent->client->ps.saber[1].stylesForbidden)
			{
				if (ent->client->ps.saber[1].stylesForbidden & 1 << *saberAnimLevel)
				{
					//not a valid style for second saber!
					style_invalid = qtrue;
					//only the ones both sabers allow is valid
					valid_styles &= ~ent->client->ps.saber[1].stylesForbidden;
				}
			}
			else
			{
				//can't use dual style if not using 2 sabers
				valid_styles &= ~(1 << SS_DUAL);
			}
		}
		else
		{
			//can't use dual style if not using 2 sabers
			valid_styles &= ~(1 << SS_DUAL);
			if (*saberAnimLevel == SS_DUAL) // saber style switch bug fixed
			{
				style_invalid = qtrue;
			}
		}
		if (style_invalid && valid_styles)
		{
			//using an invalid style and have at least one valid style to use, so switch to it
			for (style_num = SS_NONE + 1; style_num < SS_NUM_SABER_STYLES; style_num++)
			{
				if (valid_styles & 1 << style_num)
				{
					*saberAnimLevel = style_num;
					return qtrue;
				}
			}
		}
	}
	return qfalse;
}

qboolean WP_SaberStyleValidForSaber(const gentity_t* ent, const int saberAnimLevel)
{
	if (ent && ent->client)
	{
		if (ent->client->ps.saber[0].Active()
			&& ent->client->ps.saber[0].stylesForbidden)
		{
			if (ent->client->ps.saber[0].stylesForbidden & 1 << saberAnimLevel)
			{
				//not a valid style for first saber!
				return qfalse;
			}
		}
		if (ent->client->ps.dualSabers)
		{
			//check second saber, too
			if (ent->client->ps.saber[1].Active())
			{
				if (ent->client->ps.saber[1].stylesForbidden)
				{
					if (ent->client->ps.saber[1].stylesForbidden & 1 << saberAnimLevel)
					{
						//not a valid style for second saber!
						return qfalse;
					}
				}

				//now: if using dual sabers, only dual and tavion (if given with this saber) are allowed
				if (saberAnimLevel != SS_DUAL)
				{
					//dual is okay
					if (saberAnimLevel != SS_TAVION)
					{
						//tavion might be okay, all others are not
						return qfalse;
					}
					//see if "tavion" style is okay
					if (ent->client->ps.saber[0].Active()
						&& ent->client->ps.saber[0].stylesLearned & 1 << SS_TAVION)
					{
						//okay to use tavion style, first saber gave it to us
					}
					else if (ent->client->ps.saber[1].stylesLearned & 1 << SS_TAVION)
					{
						//okay to use tavion style, second saber gave it to us
					}
					else
					{
						//tavion style is not allowed because neither of the sabers we're using gave it to us (I know, doesn't quite make sense, but...)
						return qfalse;
					}
				}
			}
			else if (saberAnimLevel == SS_DUAL)
			{
				//can't use dual style if not using dualSabers
				return qfalse;
			}
		}
		else if (saberAnimLevel == SS_DUAL)
		{
			//can't use dual style if not using dualSabers
			return qfalse;
		}
	}
	return qtrue;
}
#else
qboolean WP_UseFirstValidSaberStyle(
	const saberInfo_t* ent,
	const saberInfo_t* saber2,
	const int saberHolstered,
	int* saberAnimLevel)
{
	qboolean style_invalid = qfalse;
	qboolean saber1Active = qfalse;
	qboolean saber2Active = qfalse;
	qboolean dualSabers = qfalse;
	int valid_styles = 0;
	int style_num = 0;

	// -----------------------------------------------------
	// DETERMINE DUAL SABERS
	// -----------------------------------------------------
	if (saber2 && saber2->model[0])
		dualSabers = qtrue;

	// -----------------------------------------------------
	// DETERMINE ACTIVE SABERS
	// -----------------------------------------------------
	if (dualSabers)
	{
		if (saberHolstered > 1)
		{
			saber1Active = qfalse;
			saber2Active = qfalse;
		}
		else if (saberHolstered > 0)
		{
			saber1Active = qtrue;
			saber2Active = qfalse;
		}
		else
		{
			saber1Active = qtrue;
			saber2Active = qtrue;
		}
	}
	else
	{
		saber2Active = qfalse;

		if (!ent || !ent->model[0])
		{
			saber1Active = qfalse;
		}
		else if (ent->numBlades > 1) // staff
		{
			saber1Active = (saberHolstered <= 1);
		}
		else // single
		{
			saber1Active = (saberHolstered == 0);
		}
	}

	// -----------------------------------------------------
	// INITIAL VALID STYLE MASK
	// -----------------------------------------------------
	valid_styles = (1 << SS_NUM_SABER_STYLES) - 2; // mask off SS_NONE

	// -----------------------------------------------------
	// FILTER FORBIDDEN STYLES (SABER 1)
	// -----------------------------------------------------
	if (saber1Active &&
		ent &&
		ent->model[0] &&
		ent->stylesForbidden)
	{
		if (ent->stylesForbidden & (1 << *saberAnimLevel))
		{
			style_invalid = qtrue;
			valid_styles &= ~ent->stylesForbidden;
		}
	}

	// -----------------------------------------------------
	// FILTER FORBIDDEN STYLES (SABER 2)
	// -----------------------------------------------------
	if (dualSabers &&
		saber2 &&
		saber2->model[0] &&
		saber2Active &&
		saber2->stylesForbidden)
	{
		if (saber2->stylesForbidden & (1 << *saberAnimLevel))
		{
			style_invalid = qtrue;
			valid_styles &= ~saber2->stylesForbidden;
		}
	}

	// -----------------------------------------------------
	// HANDLE INVALID STYLE CASES
	// -----------------------------------------------------
	if (!valid_styles)
	{
		if (dualSabers)
		{
			Com_Printf("WARNING: No valid saber styles for %s\n",
				ent ? ent->name : "<NULL>");
			Com_Printf("WARNING: No valid saber styles for %s\n",
				saber2 ? saber2->name : "<NULL>");
		}
		else
		{
			Com_Printf("WARNING: No valid saber styles for %s\n",
				ent ? ent->name : "<NULL>");
		}
	}
	else if (style_invalid)
	{
		// Preferred fallback style
		int preferredStyle = SS_MEDIUM;

		// If preferred style is valid, use it
		if (valid_styles & (1 << preferredStyle))
		{
			*saberAnimLevel = preferredStyle;
			return qtrue;
		}

		// Otherwise fall back to first valid style
		for (style_num = SS_FAST; style_num < SS_NUM_SABER_STYLES; style_num++)
		{
			if (valid_styles & (1 << style_num))
			{
				*saberAnimLevel = style_num;
				return qtrue;
			}
		}
	}

	return qfalse;
}

qboolean WP_SaberStyleValidForSaber(
	const saberInfo_t* saber1,
	const saberInfo_t* ent,
	const int saberHolstered,
	int saberAnimLevel)
{
	qboolean saber1Active = qfalse;
	qboolean saber2Active = qfalse;
	qboolean dualSabers = qfalse;

	// -----------------------------------------------------
	// DETECT DUAL SABERS
	// -----------------------------------------------------
	if (ent && ent->model[0])
		dualSabers = qtrue;

	// -----------------------------------------------------
	// DETERMINE ACTIVE SABERS
	// -----------------------------------------------------
	if (dualSabers)
	{
		if (saberHolstered > 1)
		{
			saber1Active = qfalse;
			saber2Active = qfalse;
		}
		else if (saberHolstered > 0)
		{
			saber1Active = qtrue;
			saber2Active = qfalse;
		}
		else
		{
			saber1Active = qtrue;
			saber2Active = qtrue;
		}
	}
	else
	{
		saber2Active = qfalse;

		if (!saber1 || !saber1->model[0])
		{
			saber1Active = qfalse;
		}
		else if (saber1->numBlades > 1 && !BG_SaberIsCrossguard(saber1)) // staff
		{
			saber1Active = (saberHolstered > 1) ? qfalse : qtrue;
		}
		else // single
		{
			saber1Active = saberHolstered ? qfalse : qtrue;
		}
	}

	// -----------------------------------------------------
	// NEW RULE:
	// SINGLE SABER USERS CAN USE *ALL* STYLES
	// -----------------------------------------------------
	if (!dualSabers &&
		saber1 &&
		saber1->model[0] &&
		saber1->numBlades == 1 &&
		saber1Active)
	{
		return qtrue;
	}

	// -----------------------------------------------------
	// FORBIDDEN STYLE CHECKS (SABER 1)
	// -----------------------------------------------------
	if (saber1Active &&
		saber1 &&
		saber1->model[0] &&
		saber1->stylesForbidden)
	{
		if (saber1->stylesForbidden & (1 << saberAnimLevel))
			return qfalse;
	}

	// -----------------------------------------------------
	// DUAL SABER RESTRICTIONS
	// -----------------------------------------------------
	if (dualSabers &&
		ent &&
		ent->model[0] &&
		saber2Active)
	{
		// Forbidden styles for saber2
		if (ent->stylesForbidden &&
			(ent->stylesForbidden & (1 << saberAnimLevel)))
		{
			return qfalse;
		}

		// Dual sabers only allow:
		// - SS_DUAL
		// - SS_TAVION (if both sabers support it)
		if (saberAnimLevel != SS_DUAL)
		{
			if (saberAnimLevel != SS_TAVION)
				return qfalse;

			// Check both sabers allow Tavion
			if (!saber1 ||
				!ent ||
				!saber1Active ||
				!(saber1->stylesLearned & (1 << SS_TAVION)) ||
				!(ent->stylesLearned & (1 << SS_TAVION)))
			{
				return qfalse;
			}
		}
	}

	return qtrue;
}

// MD 9 (Jace 2026-11-04): a crossguard saber (Kylo Ren's: one main blade plus short side blades, every other blade
// under half the main one's length) is a single saber, not a staff: single blade styles, its side blades always on
qboolean BG_SaberIsCrossguard(const saberInfo_t* saber)
{
	if (!saber || !saber->model[0] || saber->numBlades < 2)
	{
		return qfalse;
	}
	for (int i = 1; i < saber->numBlades; i++)
	{
		if (saber->blade[i].lengthMax * 2.0f >= saber->blade[0].lengthMax)
		{
			return qfalse;
		}
	}
	return qtrue;
}
#endif

qboolean WP_SaberCanTurnOffSomeBlades(const saberInfo_t* saber)
{
	if (saber->bladeStyle2Start > 0
		&& saber->numBlades > saber->bladeStyle2Start)
	{
		// check if all blades are always on
		if (saber->saberFlags2 & SFL2_NO_MANUAL_DEACTIVATE
			&& saber->saberFlags2 & SFL2_NO_MANUAL_DEACTIVATE2)
		{
			//all blades are always on
			return qfalse;
		}
	}
	else
	{
		// check if all blades are always on
		if (saber->saberFlags2 & SFL2_NO_MANUAL_DEACTIVATE)
		{
			//all blades are always on
			return qfalse;
		}
	}
	//you can turn some off
	return qtrue;
}

#ifdef SP_GAME
void wp_saber_set_defaults(saberInfo_t* saber, const qboolean set_colors = qtrue)
{
	//Set defaults so that, if it fails, there's at least something there
	saber->name = DEFAULT_SABER;
	saber->fullName = DEFAULT_SABER_NAME;
	for (auto& i : saber->blade)
	{
		if (set_colors)
		{
			i.color = static_cast<saber_colors_t>(Q_irand(SABER_ORANGE, SABER_PURPLE));
		}
		i.radius = SABER_RADIUS_STANDARD;
		i.lengthMax = 38;
	}
	saber->model = DEFAULT_SABER_MODEL;
	saber->skin = nullptr;
	saber->soundOn = G_SoundIndex("sound/weapons/saber/enemy_saber_on");
	saber->soundLoop = G_SoundIndex("sound/weapons/saber/saberhum3");
	saber->soundOff = G_SoundIndex("sound/weapons/saber/enemy_saber_off");
#else
static void wp_saber_set_defaults(saberInfo_t* saber)
{
	//Set defaults so that, if it fails, there's at least something there
	for (int i = 0; i < MAX_BLADES; i++)
	{
		saber->blade[i].color = (saber_colors_t)Q_irand(SABER_ORANGE, SABER_PURPLE);
		saber->blade[i].radius = SABER_RADIUS_STANDARD;
		saber->blade[i].lengthMax = 38;
	}

	Q_strncpyz(saber->name, DEFAULT_SABER, sizeof saber->name);
	Q_strncpyz(saber->fullName, DEFAULT_SABER_NAME, sizeof saber->fullName);
	Q_strncpyz(saber->model, DEFAULT_SABER_MODEL, sizeof saber->model);
	saber->brokenSaber1[0] = 0;
	saber->brokenSaber2[0] = 0;
	saber->skin = 0;
	saber->soundOn = BG_SoundIndex("sound/weapons/saber/enemy_saber_on");
	saber->soundLoop = BG_SoundIndex("sound/weapons/saber/saberhum3");
	saber->soundOff = BG_SoundIndex("sound/weapons/saber/enemy_saber_off");
#endif
	saber->numBlades = 1;
	saber->type = SABER_SINGLE;
	saber->stylesLearned = 0;
	saber->stylesForbidden = 0; // allow all styles
	saber->maxChain = 0; //0 = use default behavior
	saber->forceRestrictions = 0;
	saber->lockBonus = 0;
	saber->parryBonus = 0;
	saber->breakParryBonus = 0;
	saber->breakParryBonus2 = 0;
	saber->disarmBonus = 0;
	saber->disarmBonus2 = 0;
	saber->singleBladeStyle = SS_NONE;
#ifdef SP_GAME
	//makes it so that you use a different style if you only have the first blade active
	saber->brokenSaber1 = nullptr;
	//if saber is actually hit by another saber, it can be cut in half/broken and will be replaced with this saber in your right hand
	saber->brokenSaber2 = nullptr;
#endif
	//if saber is actually hit by another saber, it can be cut in half/broken and will be replaced with this saber in your left hand
	//===NEW========================================================================================
	//these values are global to the saber, like all of the ones above
	saber->saberFlags = 0; //see all the SFL_ flags
	saber->saberFlags2 = 0; //see all the SFL2_ flags
	saber->spinSound = 0; //none - if set, plays this sound as it spins when thrown
	saber->swingSound[0] = 0;
	//none - if set, plays one of these 3 sounds when swung during an attack - NOTE: must provide all 3!!!
	saber->swingSound[1] = 0;
	//none - if set, plays one of these 3 sounds when swung during an attack - NOTE: must provide all 3!!!
	saber->swingSound[2] = 0;
#ifdef SP_GAME
	//none - if set, plays one of these 3 sounds when swung during an attack - NOTE: must provide all 3!!!
	saber->fallSound[0] = 0;
	//none - if set, plays one of these 3 sounds when weapon falls to the ground - NOTE: must provide all 3!!!
	saber->fallSound[1] = 0;
	//none - if set, plays one of these 3 sounds when weapon falls to the ground - NOTE: must provide all 3!!!
	saber->fallSound[2] = 0;
#endif
	//none - if set, plays one of these 3 sounds when weapon falls to the ground - NOTE: must provide all 3!!!

	//done in game (server-side code)
	saber->moveSpeedScale = 1.0f; //1.0 - you move faster/slower when using this saber
	saber->animSpeedScale = 1.0f; //1.0 - plays normal attack animations faster/slower

	saber->kataMove = LS_INVALID;
	//LS_INVALID - if set, player will execute this move when they press both attack buttons at the same time
	saber->lungeAtkMove = LS_INVALID; //LS_INVALID - if set, player will execute this move when they crouch+fwd+attack
	saber->jumpAtkUpMove = LS_INVALID; //LS_INVALID - if set, player will execute this move when they jump+attack
	saber->jumpAtkFwdMove = LS_INVALID; //LS_INVALID - if set, player will execute this move when they jump+fwd+attack
	saber->jumpAtkBackMove = LS_INVALID; //LS_INVALID - if set, player will execute this move when they jump+back+attack
	// LS_INVALID - if set, player will execute this move when they jump+back+attack
	saber->jumpAtkRightMove = LS_INVALID;
	//LS_INVALID - if set, player will execute this move when they jump+rightattack
	saber->jumpAtkLeftMove = LS_INVALID; //LS_INVALID - if set, player will execute this move when they jump+left+attack
	// LS_INVALID - if set, player will execute this move when they jump+left+attack
	saber->readyAnim = -1; //-1 - anim to use when standing idle
	saber->drawAnim = -1; //-1 - anim to use when drawing weapon
	saber->putawayAnim = -1; //-1 - anim to use when putting weapon away
	saber->tauntAnim = -1; //-1 - anim to use when hit "taunt"
	saber->bowAnim = -1; //-1 - anim to use when hit "bow"
	saber->meditateAnim = -1; //-1 - anim to use when hit "meditate"
	saber->flourishAnim = -1; //-1 - anim to use when hit "flourish"
	saber->gloatAnim = -1; //-1 - anim to use when hit "gloat"
	saber->surrenderAnim = -1; //-1 - anim to use when hit "surrenderAnim"

	//***NOTE: you can only have a maximum of 2 "styles" of blades, so this next value, "bladeStyle2Start" is the number of the first blade to use these value on... all blades before this use the normal values above, all blades at and after this number use the secondary values below***
	saber->bladeStyle2Start = 0;
	//0 - if set, blades from this number and higher use the following values (otherwise, they use the normal values already set)

	//***The following can be different for the extra blades - not setting them individually defaults them to the value for the whole saber (and first blade)***

	//===PRIMARY BLADES=====================
	//done in cgame (client-side code)
	saber->trailStyle = 0;
#ifdef SP_GAME
	//0 - default (0) is normal, 1 is a motion blur and 2 is no trail at all (good for real-sword type mods)
	saber->g2MarksShader[0] = 0;
	//none - if set, the game will use this shader for marks on enemies instead of the default "gfx/damage/saberglowmark"
	saber->g2WeaponMarkShader[0] = 0;
	//none - if set, the game will ry to project this shader onto the weapon when it damages a person (good for a blood splatter on the weapon)
	// Custom saber glow, blade & dlight color code
	saber->glowshader[0] = 0; //none - if set, overrides the shader used for the saber glow
	saber->bladeshader[0] = 0; //none - if set, overrides the shader used for the saber blade
	saber->saberDLightColor[0] = 1; //none - if set, overrides the default white color used for the saber dlight
	saber->saberDLightColor[1] = 1;
	saber->saberDLightColor[2] = 1;
#else
	// 0 - default (0) is normal, 1 is a motion blur and 2 is no trail at all (good for real-sword type mods)
	saber->g2MarksShader = 0;
	// none - if set, the game will use this shader for marks on enemies instead of the default "gfx/damage/saberglowmark"
	saber->g2WeaponMarkShader = 0;
#endif
	//saber->trailShader = 0;				//none - if set, overrides the shader used for the saber trail?
	saber->hit_sound[0] = 0;
	//none - if set, plays one of these 3 sounds when saber hits a person - NOTE: must provide all 3!!!
	saber->hit_sound[1] = 0;
	//none - if set, plays one of these 3 sounds when saber hits a person - NOTE: must provide all 3!!!
	saber->hit_sound[2] = 0;
	//none - if set, plays one of these 3 sounds when saber hits a person - NOTE: must provide all 3!!!
	saber->blockSound[0] = 0;
	//none - if set, plays one of these 3 sounds when saber/sword hits another saber/sword - NOTE: must provide all 3!!!
	saber->blockSound[1] = 0;
	//none - if set, plays one of these 3 sounds when saber/sword hits another saber/sword - NOTE: must provide all 3!!!
	saber->blockSound[2] = 0;
	//none - if set, plays one of these 3 sounds when saber/sword hits another saber/sword - NOTE: must provide all 3!!!
	saber->bounceSound[0] = 0;
	//none - if set, plays one of these 3 sounds when saber/sword hits a wall and bounces off (must set bounceOnWall to 1 to use these sounds) - NOTE: must provide all 3!!!
	saber->bounceSound[1] = 0;
	//none - if set, plays one of these 3 sounds when saber/sword hits a wall and bounces off (must set bounceOnWall to 1 to use these sounds) - NOTE: must provide all 3!!!
	saber->bounceSound[2] = 0;
	//none - if set, plays one of these 3 sounds when saber/sword hits a wall and bounces off (must set bounceOnWall to 1 to use these sounds) - NOTE: must provide all 3!!!
	saber->blockEffect = 0;
	//none - if set, plays this effect when the saber/sword hits another saber/sword (instead of "saber/saber_block.efx")
	saber->hitPersonEffect = 0;
	//none - if set, plays this effect when the saber/sword hits a person (instead of "saber/blood_sparks_mp.efx")
	saber->hitOtherEffect = 0;
	//none - if set, plays this effect when the saber/sword hits something else damagable (instead of "saber/saber_cut.efx")
	saber->bladeEffect = 0; //none - if set, plays this effect at the blade tag

	//done in game (server-side code)
	saber->knockbackScale = 0; //0 - if non-zero, uses damage done to calculate an appropriate amount of knockback
	saber->damageScale = 1.0f; //1 - scale up or down the damage done by the saber
	saber->splashRadius = 0.0f; //0 - radius of splashDamage
	saber->splashDamage = 0; //0 - amount of splashDamage, 100% at a distance of 0, 0% at a distance = splashRadius
	saber->splashKnockback = 0.0f;
	//0 - amount of splashKnockback, 100% at a distance of 0, 0% at a distance = splashRadius

	//===SECONDARY BLADES===================
	//done in cgame (client-side code)
	saber->trailStyle2 = 0;
#ifdef SP_GAME
	//0 - default (0) is normal, 1 is a motion blur and 2 is no trail at all (good for real-sword type mods)
	saber->g2MarksShader2[0] = 0;
	//none - if set, the game will use this shader for marks on enemies instead of the default "gfx/damage/saberglowmark"
	saber->g2WeaponMarkShader2[0] = 0;
#else
	// 0 - default (0) is normal, 1 is a motion blur and 2 is no trail at all (good for real-sword type mods)
	saber->g2MarksShader2 = 0;
	// none - if set, the game will use this shader for marks on enemies instead of the default "gfx/damage/saberglowmark"
	saber->g2WeaponMarkShader2 = 0;
#endif
	//none - if set, the game will ry to project this shader onto the weapon when it damages a person (good for a blood splatter on the weapon)
	//saber->bladeshader = 0;				//none - if set, overrides the shader used for the saber blade?
	//saber->trailShader = 0;				//none - if set, overrides the shader used for the saber trail?
	saber->hit2Sound[0] = 0;
	//none - if set, plays one of these 3 sounds when saber hits a person - NOTE: must provide all 3!!!
	saber->hit2Sound[1] = 0;
	//none - if set, plays one of these 3 sounds when saber hits a person - NOTE: must provide all 3!!!
	saber->hit2Sound[2] = 0;
	//none - if set, plays one of these 3 sounds when saber hits a person - NOTE: must provide all 3!!!
	saber->block2Sound[0] = 0;
	//none - if set, plays one of these 3 sounds when saber/sword hits another saber/sword - NOTE: must provide all 3!!!
	saber->block2Sound[1] = 0;
	//none - if set, plays one of these 3 sounds when saber/sword hits another saber/sword - NOTE: must provide all 3!!!
	saber->block2Sound[2] = 0;
	//none - if set, plays one of these 3 sounds when saber/sword hits another saber/sword - NOTE: must provide all 3!!!
	saber->bounce2Sound[0] = 0;
	//none - if set, plays one of these 3 sounds when saber/sword hits a wall and bounces off (must set bounceOnWall to 1 to use these sounds) - NOTE: must provide all 3!!!
	saber->bounce2Sound[1] = 0;
	//none - if set, plays one of these 3 sounds when saber/sword hits a wall and bounces off (must set bounceOnWall to 1 to use these sounds) - NOTE: must provide all 3!!!
	saber->bounce2Sound[2] = 0;
	//none - if set, plays one of these 3 sounds when saber/sword hits a wall and bounces off (must set bounceOnWall to 1 to use these sounds) - NOTE: must provide all 3!!!
	saber->blockEffect2 = 0;
	//none - if set, plays this effect when the saber/sword hits another saber/sword (instead of "saber/saber_block.efx")
	saber->hitPersonEffect2 = 0;
	//none - if set, plays this effect when the saber/sword hits a person (instead of "saber/blood_sparks_mp.efx")
	saber->hitOtherEffect2 = 0;
	//none - if set, plays this effect when the saber/sword hits something else damagable (instead of "saber/saber_cut.efx")
	saber->bladeEffect2 = 0; //none - if set, plays this effect at the blade tag

	//done in game (server-side code)
	saber->knockbackScale2 = 0; //0 - if non-zero, uses damage done to calculate an appropriate amount of knockback
	saber->damageScale2 = 1.0f; //1 - scale up or down the damage done by the saber
	saber->splashRadius2 = 0.0f; //0 - radius of splashDamage
	saber->splashDamage2 = 0; //0 - amount of splashDamage, 100% at a distance of 0, 0% at a distance = splashRadius
	saber->splashKnockback2 = 0.0f;
	//0 - amount of splashKnockback, 100% at a distance of 0, 0% at a distance = splashRadius
	//=========================================================================================================================================
	saber->BPregenRate = 300;
#ifdef SP_GAME
	saber->holsterPlace = HOLSTER_INVALID;
#endif
}

static void Saber_ParseName(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->fullName = G_NewString(value);
#else
	Q_strncpyz(saber->fullName, value, sizeof saber->fullName);
#endif
}

static void Saber_ParseSaberType(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	int saberType = GetIDForString(SaberTable, value);
	if (saberType >= SABER_SINGLE && saberType < NUM_SABERS)
		saber->type = static_cast<saberType_t>(saberType);
#else
	const int saberType = GetIDForString(saberTable, value);
	if (saberType >= SABER_SINGLE && saberType < NUM_SABERS)
		saber->type = (saberType_t)saberType;
#endif
}

static void Saber_ParseSaberModel(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->model = G_NewString(value);
#else
	Q_strncpyz(saber->model, value, sizeof saber->model);
#endif
}

static void Saber_ParseCustomSkin(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->skin = G_NewString(value);
#else
	saber->skin = trap->R_RegisterSkin(value);
#endif
}

static void Saber_ParseSoundOn(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->soundOn = G_SoundIndex(value);
#else
	saber->soundOn = BG_SoundIndex(value);
#endif
}

static void Saber_ParseSoundLoop(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->soundLoop = G_SoundIndex(value);
#else
	saber->soundLoop = BG_SoundIndex(value);
#endif
}

static void Saber_ParseSoundOff(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->soundOff = G_SoundIndex(value);
#else
	saber->soundOff = BG_SoundIndex(value);
#endif
}

static void Saber_ParseNumBlades(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n < 1 || n > MAX_BLADES)
	{
		Com_Error(ERR_DROP, "WP_SaberParseParms: saber %s has illegal number of blades (%d) max: %d", saber->name, n,
			MAX_BLADES);
#ifdef SP_GAME
	}
	saber->numBlades = n;
}

qboolean Saber_SetColor = qtrue;
#else
		return;
	}
	saber->numBlades = n;
}
#endif

static void Saber_ParseSaberColor(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;

	if (COM_ParseString(p, &value))
		return;

#ifdef SP_GAME
	// don't actually want to set the colors
	// read the color out anyway just to advance the *p pointer
	if (!Saber_SetColor)
		return;
#endif

	const saber_colors_t color = TranslateSaberColor(value);
	for (int i = 0; i < MAX_BLADES; i++)
		saber->blade[i].color = color;
}

static void Saber_ParseSaberColor2(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;

	if (COM_ParseString(p, &value))
		return;

#ifdef SP_GAME
	// don't actually want to set the colors
	// read the color out anyway just to advance the *p pointer
	if (!Saber_SetColor)
		return;
#endif

	const saber_colors_t color = TranslateSaberColor(value);
	saber->blade[1].color = color;
}

static void Saber_ParseSaberColor3(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;

	if (COM_ParseString(p, &value))
		return;

#ifdef SP_GAME
	// don't actually want to set the colors
	// read the color out anyway just to advance the *p pointer
	if (!Saber_SetColor)
		return;
#endif

	const saber_colors_t color = TranslateSaberColor(value);
	saber->blade[2].color = color;
}

static void Saber_ParseSaberColor4(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;

	if (COM_ParseString(p, &value))
		return;

#ifdef SP_GAME
	// don't actually want to set the colors
	// read the color out anyway just to advance the *p pointer
	if (!Saber_SetColor)
		return;
#endif

	const saber_colors_t color = TranslateSaberColor(value);
	saber->blade[3].color = color;
}

static void Saber_ParseSaberColor5(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;

	if (COM_ParseString(p, &value))
		return;

#ifdef SP_GAME
	// don't actually want to set the colors
	// read the color out anyway just to advance the *p pointer
	if (!Saber_SetColor)
		return;
#endif

	const saber_colors_t color = TranslateSaberColor(value);
	saber->blade[4].color = color;
}

static void Saber_ParseSaberColor6(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;

	if (COM_ParseString(p, &value))
		return;

#ifdef SP_GAME
	// don't actually want to set the colors
	// read the color out anyway just to advance the *p pointer
	if (!Saber_SetColor)
		return;
#endif

	const saber_colors_t color = TranslateSaberColor(value);
	saber->blade[5].color = color;
}

static void Saber_ParseSaberColor7(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;

	if (COM_ParseString(p, &value))
		return;

#ifdef SP_GAME
	// don't actually want to set the colors
	// read the color out anyway just to advance the *p pointer
	if (!Saber_SetColor)
		return;
#endif

	const saber_colors_t color = TranslateSaberColor(value);
	saber->blade[6].color = color;
}

static void Saber_ParseSaberLength(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;

	if (COM_ParseFloat(p, &f))
		return;

	if (f < 4.0f)
		f = 4.0f;

	for (int i = 0; i < MAX_BLADES; i++)
		saber->blade[i].lengthMax = f;
}

static void Saber_ParseSaberLength2(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;

	if (COM_ParseFloat(p, &f))
		return;

	if (f < 4.0f)
		f = 4.0f;

	saber->blade[1].lengthMax = f;
}

static void Saber_ParseSaberLength3(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;

	if (COM_ParseFloat(p, &f))
		return;

	if (f < 4.0f)
		f = 4.0f;

	saber->blade[2].lengthMax = f;
}

static void Saber_ParseSaberLength4(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;

	if (COM_ParseFloat(p, &f))
		return;

	if (f < 4.0f)
		f = 4.0f;

	saber->blade[3].lengthMax = f;
}

static void Saber_ParseSaberLength5(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;

	if (COM_ParseFloat(p, &f))
		return;

	if (f < 4.0f)
		f = 4.0f;

	saber->blade[4].lengthMax = f;
}

static void Saber_ParseSaberLength6(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;

	if (COM_ParseFloat(p, &f))
		return;

	if (f < 4.0f)
		f = 4.0f;

	saber->blade[5].lengthMax = f;
}

static void Saber_ParseSaberLength7(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;

	if (COM_ParseFloat(p, &f))
		return;

	if (f < 4.0f)
		f = 4.0f;

	saber->blade[6].lengthMax = f;
}

static void Saber_ParseSaberRadius(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;

	if (COM_ParseFloat(p, &f))
		return;

	if (f < 0.25f)
		f = 0.25f;

	for (int i = 0; i < MAX_BLADES; i++)
		saber->blade[i].radius = f;
}

static void Saber_ParseSaberRadius2(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;

	if (COM_ParseFloat(p, &f))
		return;

	if (f < 0.25f)
		f = 0.25f;

	saber->blade[1].radius = f;
}

static void Saber_ParseSaberRadius3(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;

	if (COM_ParseFloat(p, &f))
		return;

	if (f < 0.25f)
		f = 0.25f;

	saber->blade[2].radius = f;
}

static void Saber_ParseSaberRadius4(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;

	if (COM_ParseFloat(p, &f))
		return;

	if (f < 0.25f)
		f = 0.25f;

	saber->blade[3].radius = f;
}

static void Saber_ParseSaberRadius5(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;

	if (COM_ParseFloat(p, &f))
		return;

	if (f < 0.25f)
		f = 0.25f;

	saber->blade[4].radius = f;
}

static void Saber_ParseSaberRadius6(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;

	if (COM_ParseFloat(p, &f))
		return;

	if (f < 0.25f)
		f = 0.25f;

	saber->blade[5].radius = f;
}

static void Saber_ParseSaberRadius7(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;

	if (COM_ParseFloat(p, &f))
		return;

	if (f < 0.25f)
		f = 0.25f;

	saber->blade[6].radius = f;
}

static void Saber_ParseSaberStyle(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;

	if (COM_ParseString(p, &value))
		return;

	//OLD WAY: only allowed ONE style
	const int style = TranslateSaberStyle(value);
	//learn only this style
	saber->stylesLearned = 1 << style;
	//forbid all other styles
	saber->stylesForbidden = 0;
	for (int styleNum = SS_NONE + 1; styleNum < SS_NUM_SABER_STYLES; styleNum++)
	{
		if (styleNum != style)
			saber->stylesForbidden |= 1 << styleNum;
	}
}

static void Saber_ParseSaberStyleLearned(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
	saber->stylesLearned |= 1 << TranslateSaberStyle(value);
}

static void Saber_ParseSaberStyleForbidden(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
	saber->stylesForbidden |= 1 << TranslateSaberStyle(value);
}

static void Saber_ParseMaxChain(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	saber->maxChain = n;
}

static void Saber_ParseLockable(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n == 0)
		saber->saberFlags |= SFL_NOT_LOCKABLE;
}

static void Saber_ParseThrowable(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n == 0)
		saber->saberFlags |= SFL_NOT_THROWABLE;
}

static void Saber_ParseDisarmable(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n == 0)
		saber->saberFlags |= SFL_NOT_DISARMABLE;
}

static void Saber_ParseBlocking(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n == 0)
		saber->saberFlags |= SFL_NOT_ACTIVE_BLOCKING;
}

static void Saber_ParseTwoHanded(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags |= SFL_TWO_HANDED;
}

static void Saber_ParseForceRestrict(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;

	if (COM_ParseString(p, &value))
		return;

	const int fp = GetIDForString(FPTable, value);
	if (fp >= FP_FIRST && fp < NUM_FORCE_POWERS)
		saber->forceRestrictions |= 1 << fp;
}

static void Saber_ParseLockBonus(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	saber->lockBonus = n;
}

static void Saber_ParseParryBonus(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	saber->parryBonus = n;
}

static void Saber_ParseBreakParryBonus(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	saber->breakParryBonus = n;
}

static void Saber_ParseBreakParryBonus2(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	saber->breakParryBonus2 = n;
}

static void Saber_ParseDisarmBonus(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	saber->disarmBonus = n;
}

static void Saber_ParseDisarmBonus2(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	saber->disarmBonus2 = n;
}

static void Saber_ParseSingleBladeStyle(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
	saber->singleBladeStyle = TranslateSaberStyle(value);
}

static void Saber_ParseSingleBladeThrowable(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags |= SFL_SINGLE_BLADE_THROWABLE;
}

static void Saber_ParseBrokenSaber1(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->brokenSaber1 = G_NewString(value);
#else
	Q_strncpyz(saber->brokenSaber1, Q_stricmp(value, "none") ? value : "", sizeof saber->brokenSaber1);
#endif
}

static void Saber_ParseBrokenSaber2(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->brokenSaber2 = G_NewString(value);
#else
	Q_strncpyz(saber->brokenSaber2, Q_stricmp(value, "none") ? value : "", sizeof saber->brokenSaber2);
#endif
}

static void Saber_ParseReturnDamage(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags |= SFL_RETURN_DAMAGE;
}

static void Saber_ParseSpinSound(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->spinSound = G_SoundIndex(value);
#else
	saber->spinSound = BG_SoundIndex(value);
#endif
}

static void Saber_ParseSwingSound1(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->swingSound[0] = G_SoundIndex(value);
#else
	saber->swingSound[0] = BG_SoundIndex(value);
#endif
}

static void Saber_ParseSwingSound2(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->swingSound[1] = G_SoundIndex(value);
#else
	saber->swingSound[1] = BG_SoundIndex(value);
#endif
}

static void Saber_ParseSwingSound3(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->swingSound[2] = G_SoundIndex(value);
}

static void Saber_ParseFallSound1(saberInfo_t* saber, const char** p)
{
	const char* value = nullptr;
	if (COM_ParseString(p, &value))
		return;
	saber->fallSound[0] = G_SoundIndex(value);
}

static void Saber_ParseFallSound2(saberInfo_t* saber, const char** p)
{
	const char* value = nullptr;
	if (COM_ParseString(p, &value))
		return;
	saber->fallSound[1] = G_SoundIndex(value);
}

static void Saber_ParseFallSound3(saberInfo_t* saber, const char** p)
{
	const char* value = nullptr;
	if (COM_ParseString(p, &value))
		return;
	saber->fallSound[2] = G_SoundIndex(value);
}
#else
	saber->swingSound[2] = BG_SoundIndex(value);
}
#endif

static void Saber_ParseMoveSpeedScale(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;
	if (COM_ParseFloat(p, &f))
	{
		SkipRestOfLine(p);
		return;
	}
	saber->moveSpeedScale = f;
}

static void Saber_ParseAnimSpeedScale(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;
	if (COM_ParseFloat(p, &f))
	{
		SkipRestOfLine(p);
		return;
	}
	saber->animSpeedScale = f;
}

static void Saber_ParseOnInWater(saberInfo_t* saber, const char** p)
{
#ifdef SP_GAME
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags |= SFL_ON_IN_WATER;
#else
	SkipRestOfLine(p);
#endif
}

static void Saber_ParseBounceOnWalls(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags |= SFL_BOUNCE_ON_WALLS;
}

static void Saber_ParseBoltToWrist(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags |= SFL_BOLT_TO_WRIST;
}

static void Saber_ParseKataMove(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
	const int saberMove = GetIDForString(saber_moveTable, value);
	if (saberMove >= LS_INVALID && saberMove < LS_MOVE_MAX)
		saber->kataMove = saberMove;
	//LS_INVALID - if set, player will execute this move when they press both attack buttons at the same time
}

static void Saber_ParseLungeAtkMove(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
	const int saberMove = GetIDForString(saber_moveTable, value);
	if (saberMove >= LS_INVALID && saberMove < LS_MOVE_MAX)
		saber->lungeAtkMove = saberMove;
}

static void Saber_ParseJumpAtkUpMove(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
	const int saberMove = GetIDForString(saber_moveTable, value);
	if (saberMove >= LS_INVALID && saberMove < LS_MOVE_MAX)
		saber->jumpAtkUpMove = saberMove;
}

static void Saber_ParseJumpAtkFwdMove(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
	const int saberMove = GetIDForString(saber_moveTable, value);
	if (saberMove >= LS_INVALID && saberMove < LS_MOVE_MAX)
		saber->jumpAtkFwdMove = saberMove;
}

static void Saber_ParseJumpAtkBackMove(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
	const int saberMove = GetIDForString(saber_moveTable, value);
	if (saberMove >= LS_INVALID && saberMove < LS_MOVE_MAX)
		saber->jumpAtkBackMove = saberMove;
}

static void Saber_ParseJumpAtkRightMove(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
	const int saberMove = GetIDForString(saber_moveTable, value);
	if (saberMove >= LS_INVALID && saberMove < LS_MOVE_MAX)
		saber->jumpAtkRightMove = saberMove;
}

static void Saber_ParseJumpAtkLeftMove(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
	const int saberMove = GetIDForString(saber_moveTable, value);
	if (saberMove >= LS_INVALID && saberMove < LS_MOVE_MAX)
		saber->jumpAtkLeftMove = saberMove;
}

static void Saber_ParseReadyAnim(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
	const int anim = GetIDForString(animTable, value);
	if (anim >= 0 && anim < MAX_ANIMATIONS)
		saber->readyAnim = anim;
}

static void Saber_ParseDrawAnim(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
	const int anim = GetIDForString(animTable, value);
	if (anim >= 0 && anim < MAX_ANIMATIONS)
		saber->drawAnim = anim;
}

static void Saber_ParsePutawayAnim(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
	const int anim = GetIDForString(animTable, value);
	if (anim >= 0 && anim < MAX_ANIMATIONS)
		saber->putawayAnim = anim;
}

static void Saber_ParseTauntAnim(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
	const int anim = GetIDForString(animTable, value);
	if (anim >= 0 && anim < MAX_ANIMATIONS)
		saber->tauntAnim = anim;
}

static void Saber_ParseBowAnim(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;

	const int anim = GetIDForString(animTable, value);
	if (anim >= 0 && anim < MAX_ANIMATIONS)
		saber->bowAnim = anim;
}

static void Saber_ParseMeditateAnim(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
	const int anim = GetIDForString(animTable, value);
	if (anim >= 0 && anim < MAX_ANIMATIONS)
		saber->meditateAnim = anim;
}

static void Saber_ParseFlourishAnim(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
	const int anim = GetIDForString(animTable, value);
	if (anim >= 0 && anim < MAX_ANIMATIONS)
		saber->flourishAnim = anim;
}

static void Saber_ParseGloatAnim(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
	const int anim = GetIDForString(animTable, value);
	if (anim >= 0 && anim < MAX_ANIMATIONS)
		saber->gloatAnim = anim;
}

static void Saber_ParseSurrenderAnim(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
	const int anim = GetIDForString(animTable, value);
	if (anim >= 0 && anim < MAX_ANIMATIONS)
		saber->surrenderAnim = anim;
}

static void Saber_ParseNoRollStab(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags |= SFL_NO_ROLL_STAB;
}

static void Saber_ParseNoPullAttack(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags |= SFL_NO_PULL_ATTACK;
}

static void Saber_ParseNoBackAttack(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags |= SFL_NO_BACK_ATTACK;
}

static void Saber_ParseNoStabDown(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags |= SFL_NO_STABDOWN;
}

static void Saber_ParseNoWallRuns(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags |= SFL_NO_WALL_RUNS;
}

static void Saber_ParseNoWallFlips(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags |= SFL_NO_WALL_FLIPS;
}

static void Saber_ParseNoWallGrab(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags |= SFL_NO_WALL_GRAB;
}

static void Saber_ParseNoRolls(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags |= SFL_NO_ROLLS;
}

static void Saber_ParseNoFlips(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags |= SFL_NO_FLIPS;
}

static void Saber_ParseNoCartwheels(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags |= SFL_NO_CARTWHEELS;
}

static void Saber_ParseNoKicks(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags |= SFL_NO_KICKS;
}

static void Saber_ParseNoMirrorAttacks(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags |= SFL_NO_MIRROR_ATTACKS;
}

static void Saber_ParseNotInMP(saberInfo_t* saber, const char** p)
{
	SkipRestOfLine(p);
}

// the saber builder: read with WP_SaberParseParm (BG_SaberIsCustomBuilt)
static void Saber_ParseIsCustomSaber(saberInfo_t* saber, const char** p)
{// the saber builder: read by WP_SaberIsCustomBuilt (no saberInfo_t field, so the player state stays the same)
	SkipRestOfLine(p);
}

static void Saber_ParseBladeStyle2Start(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	saber->bladeStyle2Start = n;
}

static void Saber_ParseNoWallMarks(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags2 |= SFL2_NO_WALL_MARKS;
}

static void Saber_ParseNoDLight(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags2 |= SFL2_NO_DLIGHT;
}

static void Saber_ParseNoBlade(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags2 |= SFL2_NO_BLADE;
}

static void Saber_ParseTrailStyle(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	saber->trailStyle = n;
}

static void Saber_ParseG2MarksShader(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
	{
		SkipRestOfLine(p);
		return;
	}
#ifdef SP_GAME
	Q_strncpyz(saber->g2MarksShader, value, sizeof saber->g2MarksShader);
#else
#ifdef _CGAME
	saber->g2MarksShader = trap->R_RegisterShader(value);
#else
	SkipRestOfLine(p);
#endif
#endif
	//NOTE: registers this on cgame side where it registers all client assets
}

static void Saber_ParseG2WeaponMarkShader(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
	{
		SkipRestOfLine(p);
		return;
	}
#ifdef SP_GAME
	Q_strncpyz(saber->g2WeaponMarkShader, value, sizeof saber->g2WeaponMarkShader);
#else
#ifdef _CGAME
	saber->g2WeaponMarkShader = trap->R_RegisterShader(value);
#else
	SkipRestOfLine(p);
#endif
#endif
	//NOTE: registers this on cgame side where it registers all client assets
}

static void Saber_ParseKnockbackScale(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;
	if (COM_ParseFloat(p, &f))
	{
		SkipRestOfLine(p);
		return;
	}
	saber->knockbackScale = f;
}

static void Saber_ParseDamageScale(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;
	if (COM_ParseFloat(p, &f))
	{
		SkipRestOfLine(p);
		return;
	}
	saber->damageScale = f;
}

static void Saber_ParseNoDismemberment(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags2 |= SFL2_NO_DISMEMBERMENT;
}

static void Saber_ParseNoIdleEffect(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags2 |= SFL2_NO_IDLE_EFFECT;
}

static void Saber_ParseAlwaysBlock(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags2 |= SFL2_ALWAYS_BLOCK;
}

static void Saber_ParseNoManualDeactivate(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags2 |= SFL2_NO_MANUAL_DEACTIVATE;
}

static void Saber_ParseTransitionDamage(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags2 |= SFL2_TRANSITION_DAMAGE;
}

static void Saber_ParseSplashRadius(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;
	if (COM_ParseFloat(p, &f))
	{
		SkipRestOfLine(p);
		return;
	}
	saber->splashRadius = f;
}

static void Saber_ParseSplashDamage(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	saber->splashDamage = n;
}

static void Saber_ParseSplashKnockback(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;
	if (COM_ParseFloat(p, &f))
	{
		SkipRestOfLine(p);
		return;
	}
	saber->splashKnockback = f;
}

static void Saber_ParseHitSound1(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->hit_sound[0] = G_SoundIndex(value);
#else
	saber->hit_sound[0] = BG_SoundIndex(value);
#endif
}

static void Saber_ParseHitSound2(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->hit_sound[1] = G_SoundIndex(value);
#else
	saber->hit_sound[1] = BG_SoundIndex(value);
#endif
}

static void Saber_ParseHitSound3(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->hit_sound[2] = G_SoundIndex(value);
#else
	saber->hit_sound[2] = BG_SoundIndex(value);
#endif
}

static void Saber_ParseBlockSound1(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->blockSound[0] = G_SoundIndex(value);
#else
	saber->blockSound[0] = BG_SoundIndex(value);
#endif
}

static void Saber_ParseBlockSound2(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->blockSound[1] = G_SoundIndex(value);
#else
	saber->blockSound[1] = BG_SoundIndex(value);
#endif
}

static void Saber_ParseBlockSound3(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->blockSound[2] = G_SoundIndex(value);
#else
	saber->blockSound[2] = BG_SoundIndex(value);
#endif
}

static void Saber_ParseBounceSound1(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->bounceSound[0] = G_SoundIndex(value);
#else
	saber->bounceSound[0] = BG_SoundIndex(value);
#endif
}

static void Saber_ParseBounceSound2(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->bounceSound[1] = G_SoundIndex(value);
#else
	saber->bounceSound[1] = BG_SoundIndex(value);
#endif
}

static void Saber_ParseBounceSound3(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->bounceSound[2] = G_SoundIndex(value);
#else
	saber->bounceSound[2] = BG_SoundIndex(value);
#endif
}

static void Saber_ParseBlockEffect(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->blockEffect = G_EffectIndex(value);
#else
#ifdef _CGAME
	saber->blockEffect = trap->FX_RegisterEffect(value);
#else
	SkipRestOfLine(p);
#endif
#endif
}

static void Saber_ParseHitPersonEffect(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->hitPersonEffect = G_EffectIndex(value);
#else
#ifdef _CGAME
	saber->hitPersonEffect = trap->FX_RegisterEffect(value);
#else
	SkipRestOfLine(p);
#endif
#endif
}

static void Saber_ParseHitOtherEffect(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->hitOtherEffect = G_EffectIndex(value);
#else
#ifdef _CGAME
	saber->hitOtherEffect = trap->FX_RegisterEffect(value);
#else
	SkipRestOfLine(p);
#endif
#endif
}

static void Saber_ParseBladeEffect(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->bladeEffect = G_EffectIndex(value);
#else
#ifdef _CGAME
	saber->bladeEffect = trap->FX_RegisterEffect(value);
#else
	SkipRestOfLine(p);
#endif
#endif
}

static void Saber_ParseNoClashFlare(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags2 |= SFL2_NO_CLASH_FLARE;
}

static void Saber_ParseNoWallMarks2(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags2 |= SFL2_NO_WALL_MARKS2;
}

static void Saber_ParseNoDLight2(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags2 |= SFL2_NO_DLIGHT2;
}

static void Saber_ParseNoBlade2(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags2 |= SFL2_NO_BLADE2;
}

static void Saber_ParseTrailStyle2(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	saber->trailStyle2 = n;
}

static void Saber_ParseG2MarksShader2(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
	{
		SkipRestOfLine(p);
		return;
	}
#ifdef SP_GAME
	Q_strncpyz(saber->g2MarksShader2, value, sizeof saber->g2MarksShader2);
#else
#ifdef _CGAME
	saber->g2MarksShader2 = trap->R_RegisterShader(value);
#else
	SkipRestOfLine(p);
#endif
#endif
	//NOTE: registers this on cgame side where it registers all client assets
}

static void Saber_ParseG2WeaponMarkShader2(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
	{
		SkipRestOfLine(p);
		return;
	}
#ifdef SP_GAME
	Q_strncpyz(saber->g2WeaponMarkShader2, value, sizeof saber->g2WeaponMarkShader2);
#else
#ifdef _CGAME
	saber->g2WeaponMarkShader2 = trap->R_RegisterShader(value);
#else
	SkipRestOfLine(p);
#endif
#endif
	//NOTE: registers this on cgame side where it registers all client assets
}

static void Saber_ParseKnockbackScale2(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;
	if (COM_ParseFloat(p, &f))
	{
		SkipRestOfLine(p);
		return;
	}
	saber->knockbackScale2 = f;
}

static void Saber_ParseDamageScale2(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;
	if (COM_ParseFloat(p, &f))
	{
		SkipRestOfLine(p);
		return;
	}
	saber->damageScale2 = f;
}

static void Saber_ParseNoDismemberment2(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags2 |= SFL2_NO_DISMEMBERMENT2;
}

static void Saber_ParseNoIdleEffect2(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags2 |= SFL2_NO_IDLE_EFFECT2;
}

static void Saber_ParseAlwaysBlock2(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags2 |= SFL2_ALWAYS_BLOCK2;
}

static void Saber_ParseNoManualDeactivate2(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags2 |= SFL2_NO_MANUAL_DEACTIVATE2;
}

static void Saber_ParseTransitionDamage2(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags2 |= SFL2_TRANSITION_DAMAGE2;
}

static void Saber_ParseSplashRadius2(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;
	if (COM_ParseFloat(p, &f))
	{
		SkipRestOfLine(p);
		return;
	}
	saber->splashRadius2 = f;
}

static void Saber_ParseSplashDamage2(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	saber->splashDamage2 = n;
}

static void Saber_ParseSplashKnockback2(saberInfo_t* saber, const char** p)
{
	float f = 0.0f;
	if (COM_ParseFloat(p, &f))
	{
		SkipRestOfLine(p);
		return;
	}
	saber->splashKnockback2 = f;
}

static void Saber_ParseHit2Sound1(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->hit2Sound[0] = G_SoundIndex(value);
#else
	saber->hit2Sound[0] = BG_SoundIndex(value);
#endif
}

static void Saber_ParseHit2Sound2(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->hit2Sound[1] = G_SoundIndex(value);
#else
	saber->hit2Sound[1] = BG_SoundIndex(value);
#endif
}

static void Saber_ParseHit2Sound3(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->hit2Sound[2] = G_SoundIndex(value);
#else
	saber->hit2Sound[2] = BG_SoundIndex(value);
#endif
}

static void Saber_ParseBlock2Sound1(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->block2Sound[0] = G_SoundIndex(value);
#else
	saber->block2Sound[0] = BG_SoundIndex(value);
#endif
}

static void Saber_ParseBlock2Sound2(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->block2Sound[1] = G_SoundIndex(value);
#else
	saber->block2Sound[1] = BG_SoundIndex(value);
#endif
}

static void Saber_ParseBlock2Sound3(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->block2Sound[2] = G_SoundIndex(value);
#else
	saber->block2Sound[2] = BG_SoundIndex(value);
#endif
}

static void Saber_ParseBounce2Sound1(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->bounce2Sound[0] = G_SoundIndex(value);
#else
	saber->bounce2Sound[0] = BG_SoundIndex(value);
#endif
}

static void Saber_ParseBounce2Sound2(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->bounce2Sound[1] = G_SoundIndex(value);
#else
	saber->bounce2Sound[1] = BG_SoundIndex(value);
#endif
}

static void Saber_ParseBounce2Sound3(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->bounce2Sound[2] = G_SoundIndex(value);
#else
	saber->bounce2Sound[2] = BG_SoundIndex(value);
#endif
}

static void Saber_ParseBlockEffect2(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->blockEffect2 = G_EffectIndex(value);
#else
#ifdef _CGAME
	saber->blockEffect2 = trap->FX_RegisterEffect(value);
#else
	SkipRestOfLine(p);
#endif
#endif
}

static void Saber_ParseHitPersonEffect2(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->hitPersonEffect2 = G_EffectIndex(value);
#else
#ifdef _CGAME
	saber->hitPersonEffect2 = trap->FX_RegisterEffect(value);
#else
	SkipRestOfLine(p);
#endif
#endif
}

static void Saber_ParseHitOtherEffect2(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->hitOtherEffect2 = G_EffectIndex(value);
#else
#ifdef _CGAME
	saber->hitOtherEffect2 = trap->FX_RegisterEffect(value);
#else
	SkipRestOfLine(p);
#endif
#endif
}

static void Saber_ParseBladeEffect2(saberInfo_t* saber, const char** p)
{
	const char* value = NULL;
	if (COM_ParseString(p, &value))
		return;
#ifdef SP_GAME
	saber->bladeEffect2 = G_EffectIndex(value);
#else
#ifdef _CGAME
	saber->bladeEffect2 = trap->FX_RegisterEffect(value);
#else
	SkipRestOfLine(p);
#endif
#endif
}

static void Saber_ParseNoClashFlare2(saberInfo_t* saber, const char** p)
{
	int n = 0;
	if (COM_ParseInt(p, &n))
	{
		SkipRestOfLine(p);
		return;
	}
	if (n)
		saber->saberFlags2 |= SFL2_NO_CLASH_FLARE2;
}

#ifdef SP_GAME
static void Saber_ParseHolsterPlace(saberInfo_t* saber, const char** p)
{
	const char* value = nullptr;
	if (COM_ParseString(p, &value))
		return;
	int holsterType = GetIDForString(HolsterTable, value);
	if (holsterType >= HOLSTER_NONE && holsterType <= HOLSTER_BACK)
		saber->holsterPlace = static_cast<holster_locations_t>(holsterType);
}

// Custom glow & blade
static void Saber_ParseGlowShader(saberInfo_t* saber, const char** p)
{
	const char* value = nullptr;
	if (COM_ParseString(p, &value))
		return;
	Q_strncpyz(saber->glowshader, value, sizeof saber->glowshader);
	//NOTE: registers this on cgame side where it registers all client assets
}

static void Saber_ParseBladeShader(saberInfo_t* saber, const char** p)
{
	const char* value = nullptr;
	if (COM_ParseString(p, &value))
		return;
	Q_strncpyz(saber->bladeshader, value, sizeof saber->bladeshader);
	//NOTE: registers this on cgame side where it registers all client assets
}

static void Saber_ParseSaberDLightColor(saberInfo_t* saber, const char** p)
{
	vec3_t rgbValue{};
	float f = 0.0f;

	for (int i = 0; i < 3; i++)
	{
		if (COM_ParseFloat(p, &f))
		{
			return;
		}
		rgbValue[i] = f;
	}

	saber->saberDLightColor[0] = rgbValue[0];
	saber->saberDLightColor[1] = rgbValue[1];
	saber->saberDLightColor[2] = rgbValue[2];
}

/*
===============
Keyword Hash
===============
*/

constexpr auto KEYWORDHASH_SIZE = 512;

using keywordHash_t = struct keywordHash_s
{
#else
/*
===============
Keyword Hash
===============
*/

#define KEYWORDHASH_SIZE (512)

typedef struct keywordHash_s
{
#endif
	char* keyword;
	void (*func)(saberInfo_t* saber, const char** p);

#ifdef SP_GAME
	keywordHash_s* next;
};
#else
	struct keywordHash_s* next;
} keywordHash_t;
#endif

static int KeywordHash_Key(const char* keyword)
{
#ifdef SP_GAME
	int hash = 0;
	for (int i = 0; keyword[i]; i++)
	{
#else
	int register hash = 0;
	for (int register i = 0; keyword[i]; i++)
	{
#endif
		if (keyword[i] >= 'A' && keyword[i] <= 'Z')
			hash += (keyword[i] + ('a' - 'A')) * (119 + i);
		else
			hash += keyword[i] * (119 + i);
	}

	hash = (hash ^ hash >> 10 ^ hash >> 20) & KEYWORDHASH_SIZE - 1;
	return hash;
}

static void KeywordHash_Add(keywordHash_t* table[], keywordHash_t* key)
{
	const int hash = KeywordHash_Key(key->keyword);

	key->next = table[hash];
	table[hash] = key;
}

static keywordHash_t* KeywordHash_Find(keywordHash_t* table[], const char* keyword)
{
	const int hash = KeywordHash_Key(keyword);

	for (keywordHash_t* key = table[hash]; key; key = key->next)
	{
		if (!Q_stricmp(key->keyword, keyword))
			return key;
	}

	return NULL;
}

static keywordHash_t saberParseKeywords[] = {
	{ "name", Saber_ParseName, NULL },
	{ "saberType", Saber_ParseSaberType, NULL },
	{ "saberModel", Saber_ParseSaberModel, NULL },
	{ "customSkin", Saber_ParseCustomSkin, NULL },
	{ "soundOn", Saber_ParseSoundOn, NULL },
	{ "soundLoop", Saber_ParseSoundLoop, NULL },
	{ "soundOff", Saber_ParseSoundOff, NULL },
	{ "numBlades", Saber_ParseNumBlades, NULL },
	{ "saberColor", Saber_ParseSaberColor, NULL },
	{ "saberColor2", Saber_ParseSaberColor2, NULL },
	{ "saberColor3", Saber_ParseSaberColor3, NULL },
	{ "saberColor4", Saber_ParseSaberColor4, NULL },
	{ "saberColor5", Saber_ParseSaberColor5, NULL },
	{ "saberColor6", Saber_ParseSaberColor6, NULL },
	{ "saberColor7", Saber_ParseSaberColor7, NULL },
	{ "saberLength", Saber_ParseSaberLength, NULL },
	{ "saberLength2", Saber_ParseSaberLength2, NULL },
	{ "saberLength3", Saber_ParseSaberLength3, NULL },
	{ "saberLength4", Saber_ParseSaberLength4, NULL },
	{ "saberLength5", Saber_ParseSaberLength5, NULL },
	{ "saberLength6", Saber_ParseSaberLength6, NULL },
	{ "saberLength7", Saber_ParseSaberLength7, NULL },
	{ "saberRadius", Saber_ParseSaberRadius, NULL },
	{ "saberRadius2", Saber_ParseSaberRadius2, NULL },
	{ "saberRadius3", Saber_ParseSaberRadius3, NULL },
	{ "saberRadius4", Saber_ParseSaberRadius4, NULL },
	{ "saberRadius5", Saber_ParseSaberRadius5, NULL },
	{ "saberRadius6", Saber_ParseSaberRadius6, NULL },
	{ "saberRadius7", Saber_ParseSaberRadius7, NULL },
	{ "saberStyle", Saber_ParseSaberStyle, NULL },
	{ "saberStyleLearned", Saber_ParseSaberStyleLearned, NULL },
	{ "saberStyleForbidden", Saber_ParseSaberStyleForbidden, NULL },
	{ "maxChain", Saber_ParseMaxChain, NULL },
	{ "lockable", Saber_ParseLockable, NULL },
	{ "throwable", Saber_ParseThrowable, NULL },
	{ "disarmable", Saber_ParseDisarmable, NULL },
	{ "blocking", Saber_ParseBlocking, NULL },
	{ "twoHanded", Saber_ParseTwoHanded, NULL },
	{ "forceRestrict", Saber_ParseForceRestrict, NULL },
	{ "lockBonus", Saber_ParseLockBonus, NULL },
	{ "parryBonus", Saber_ParseParryBonus, NULL },
	{ "breakParryBonus", Saber_ParseBreakParryBonus, NULL },
	{ "breakParryBonus2", Saber_ParseBreakParryBonus2, NULL },
	{ "disarmBonus", Saber_ParseDisarmBonus, NULL },
	{ "disarmBonus2", Saber_ParseDisarmBonus2, NULL },
	{ "singleBladeStyle", Saber_ParseSingleBladeStyle, NULL },
	{ "singleBladeThrowable", Saber_ParseSingleBladeThrowable, NULL },
	{ "brokenSaber1", Saber_ParseBrokenSaber1, NULL },
	{ "brokenSaber2", Saber_ParseBrokenSaber2, NULL },
	{ "returnDamage", Saber_ParseReturnDamage, NULL },
	{ "spinSound", Saber_ParseSpinSound, NULL },
	{ "swingSound1", Saber_ParseSwingSound1, NULL },
	{ "swingSound2", Saber_ParseSwingSound2, NULL },
	{ "swingSound3", Saber_ParseSwingSound3, NULL },
#ifdef SP_GAME
	{ "fallSound1", Saber_ParseFallSound1, nullptr },
	{ "fallSound2", Saber_ParseFallSound2, nullptr },
	{ "fallSound3", Saber_ParseFallSound3, nullptr },
#endif
	{ "moveSpeedScale", Saber_ParseMoveSpeedScale, NULL },
	{ "animSpeedScale", Saber_ParseAnimSpeedScale, NULL },
#ifdef SP_GAME
	{ "onInWater", Saber_ParseOnInWater, nullptr },
#endif
	{ "bounceOnWalls", Saber_ParseBounceOnWalls, NULL },
	{ "boltToWrist", Saber_ParseBoltToWrist, NULL },
	{ "kataMove", Saber_ParseKataMove, NULL },
	{ "lungeAtkMove", Saber_ParseLungeAtkMove, NULL },
	{ "jumpAtkUpMove", Saber_ParseJumpAtkUpMove, NULL },
	{ "jumpAtkFwdMove", Saber_ParseJumpAtkFwdMove, NULL },
	{ "jumpAtkBackMove", Saber_ParseJumpAtkBackMove, NULL },
	{ "jumpAtkRightMove", Saber_ParseJumpAtkRightMove, NULL },
	{ "jumpAtkLeftMove", Saber_ParseJumpAtkLeftMove, NULL },
	{ "readyAnim", Saber_ParseReadyAnim, NULL },
	{ "drawAnim", Saber_ParseDrawAnim, NULL },
	{ "putawayAnim", Saber_ParsePutawayAnim, NULL },
	{ "tauntAnim", Saber_ParseTauntAnim, NULL },
	{ "bowAnim", Saber_ParseBowAnim, NULL },
	{ "meditateAnim", Saber_ParseMeditateAnim, NULL },
	{ "flourishAnim", Saber_ParseFlourishAnim, NULL },
	{ "gloatAnim", Saber_ParseGloatAnim, NULL },
	{ "noRollStab", Saber_ParseNoRollStab, NULL },
	{ "noPullAttack", Saber_ParseNoPullAttack, NULL },
	{ "noBackAttack", Saber_ParseNoBackAttack, NULL },
	{ "noStabDown", Saber_ParseNoStabDown, NULL },
	{ "noWallRuns", Saber_ParseNoWallRuns, NULL },
	{ "noWallFlips", Saber_ParseNoWallFlips, NULL },
	{ "noWallGrab", Saber_ParseNoWallGrab, NULL },
	{ "noRolls", Saber_ParseNoRolls, NULL },
	{ "noFlips", Saber_ParseNoFlips, NULL },
	{ "noCartwheels", Saber_ParseNoCartwheels, NULL },
	{ "noKicks", Saber_ParseNoKicks, NULL },
	{ "noMirrorAttacks", Saber_ParseNoMirrorAttacks, NULL },
#ifndef SP_GAME
	{ "onInWater", Saber_ParseOnInWater, NULL },
#endif
	{ "notInMP", Saber_ParseNotInMP, NULL },
	{ "isCustomSaber", Saber_ParseIsCustomSaber, NULL },
	{ "bladeStyle2Start", Saber_ParseBladeStyle2Start, NULL },
	{ "noWallMarks", Saber_ParseNoWallMarks, NULL },
	{ "noWallMarks2", Saber_ParseNoWallMarks2, NULL },
	{ "noDlight", Saber_ParseNoDLight, NULL },
	{ "noDlight2", Saber_ParseNoDLight2, NULL },
	{ "noBlade", Saber_ParseNoBlade, NULL },
	{ "noBlade2", Saber_ParseNoBlade2, NULL },
	{ "trailStyle", Saber_ParseTrailStyle, NULL },
	{ "trailStyle2", Saber_ParseTrailStyle2, NULL },
	{ "g2MarksShader", Saber_ParseG2MarksShader, NULL },
	{ "g2MarksShader2", Saber_ParseG2MarksShader2, NULL },
	{ "g2WeaponMarkShader", Saber_ParseG2WeaponMarkShader, NULL },
	{ "g2WeaponMarkShader2", Saber_ParseG2WeaponMarkShader2, NULL },
	{ "knockbackScale", Saber_ParseKnockbackScale, NULL },
	{ "knockbackScale2", Saber_ParseKnockbackScale2, NULL },
	{ "damageScale", Saber_ParseDamageScale, NULL },
	{ "damageScale2", Saber_ParseDamageScale2, NULL },
	{ "noDismemberment", Saber_ParseNoDismemberment, NULL },
	{ "noDismemberment2", Saber_ParseNoDismemberment2, NULL },
	{ "noIdleEffect", Saber_ParseNoIdleEffect, NULL },
	{ "noIdleEffect2", Saber_ParseNoIdleEffect2, NULL },
	{ "alwaysBlock", Saber_ParseAlwaysBlock, NULL },
	{ "alwaysBlock2", Saber_ParseAlwaysBlock2, NULL },
	{ "noManualDeactivate", Saber_ParseNoManualDeactivate, NULL },
	{ "noManualDeactivate2", Saber_ParseNoManualDeactivate2, NULL },
	{ "transitionDamage", Saber_ParseTransitionDamage, NULL },
	{ "transitionDamage2", Saber_ParseTransitionDamage2, NULL },
	{ "splashRadius", Saber_ParseSplashRadius, NULL },
	{ "splashRadius2", Saber_ParseSplashRadius2, NULL },
	{ "splashDamage", Saber_ParseSplashDamage, NULL },
	{ "splashDamage2", Saber_ParseSplashDamage2, NULL },
	{ "splashKnockback", Saber_ParseSplashKnockback, NULL },
	{ "splashKnockback2", Saber_ParseSplashKnockback2, NULL },
	{ "hit_sound1", Saber_ParseHitSound1, NULL },
	{ "hitSound1", Saber_ParseHitSound1, NULL },
	{ "hit2Sound1", Saber_ParseHit2Sound1, NULL },
	{ "hitSound2", Saber_ParseHitSound2, NULL },
	{ "hit_sound2", Saber_ParseHitSound2, NULL },
	{ "hit2Sound2", Saber_ParseHit2Sound2, NULL },
	{ "hit_sound3", Saber_ParseHitSound3, NULL },
	{ "hitSound3", Saber_ParseHitSound3, NULL },
	{ "hit2Sound3", Saber_ParseHit2Sound3, NULL },
	{ "blockSound1", Saber_ParseBlockSound1, NULL },
	{ "block2Sound1", Saber_ParseBlock2Sound1, NULL },
	{ "blockSound2", Saber_ParseBlockSound2, NULL },
	{ "block2Sound2", Saber_ParseBlock2Sound2, NULL },
	{ "blockSound3", Saber_ParseBlockSound3, NULL },
	{ "block2Sound3", Saber_ParseBlock2Sound3, NULL },
	{ "bounceSound1", Saber_ParseBounceSound1, NULL },
	{ "bounce2Sound1", Saber_ParseBounce2Sound1, NULL },
	{ "bounceSound2", Saber_ParseBounceSound2, NULL },
	{ "bounce2Sound2", Saber_ParseBounce2Sound2, NULL },
	{ "bounceSound3", Saber_ParseBounceSound3, NULL },
	{ "bounce2Sound3", Saber_ParseBounce2Sound3, NULL },
	{ "blockEffect", Saber_ParseBlockEffect, NULL },
	{ "blockEffect2", Saber_ParseBlockEffect2, NULL },
	{ "hitPersonEffect", Saber_ParseHitPersonEffect, NULL },
	{ "hitPersonEffect2", Saber_ParseHitPersonEffect2, NULL },
	{ "hitOtherEffect", Saber_ParseHitOtherEffect, NULL },
	{ "hitOtherEffect2", Saber_ParseHitOtherEffect2, NULL },
	{ "bladeEffect", Saber_ParseBladeEffect, NULL },
	{ "bladeEffect2", Saber_ParseBladeEffect2, NULL },
	{ "noClashFlare", Saber_ParseNoClashFlare, NULL },
	{ "noClashFlare2", Saber_ParseNoClashFlare2, NULL },
#ifdef SP_GAME
	{ "holsterPlace", Saber_ParseHolsterPlace, nullptr },
	// Custom saber glow, blade & dlight color code
	{ "glowshader", Saber_ParseGlowShader, nullptr },
	{ "bladeshader", Saber_ParseBladeShader, nullptr },
	{ "saberDLightColor", Saber_ParseSaberDLightColor, nullptr },
#endif
	{ "surrenderAnim", Saber_ParseSurrenderAnim, NULL },

	{ NULL, NULL, NULL }
};
static keywordHash_t* saberParseKeywordHash[KEYWORDHASH_SIZE];
static qboolean hashSetup = qfalse;

#ifdef SP_GAME
static void WP_SaberSetupKeywordHash()
{
#else
static void WP_SaberSetupKeywordHash(void)
{
#endif
	memset(saberParseKeywordHash, 0, sizeof saberParseKeywordHash);
	for (int i = 0; saberParseKeywords[i].keyword; i++)
		KeywordHash_Add(saberParseKeywordHash, &saberParseKeywords[i]);

	hashSetup = qtrue;
}

#ifdef SP_GAME
// The saber builder (from JA Enhanced): this saber's hilt is built from part skins (.csab) - "saberbuilder" in its name
// or "isCustomSaber 1" in its .sab
qboolean WP_SaberIsCustomBuilt(const char* saberName)
{
	if (!VALIDSTRING(saberName))
	{
		return qfalse;
	}
	if (Q_stristr(saberName, "saberbuilder"))
	{
		return qtrue;
	}
	const char* token = nullptr;
	const char* p = SaberParms;
	COM_ParseSession ps;

	while (p)
	{
		token = COM_ParseExt(&p, qtrue);
		if (!token[0])
		{
			return qfalse;
		}
		if (!Q_stricmp(token, saberName))
		{
			break;
		}
		SkipBracedSection(&p);
	}
	if (!p || G_ParseLiteral(&p, "{"))
	{
		return qfalse;
	}
	while (true)
	{
		token = COM_ParseExt(&p, qtrue);
		if (!token[0] || !Q_stricmp(token, "}"))
		{
			return qfalse;
		}
		if (!Q_stricmp(token, "isCustomSaber"))
		{
			int n = 0;
			if (COM_ParseInt(&p, &n))
			{
				return qfalse;
			}
			return n ? qtrue : qfalse;
		}
		SkipRestOfLine(&p);
	}
}

qboolean WP_SaberParseParms(const char* SaberName, saberInfo_t* saber, const qboolean setColors)
{
	const char* token = nullptr;
	const char* p = nullptr;
#else
qboolean WP_SaberParseParms(const char* saber_name, saberInfo_t* saber)
{
	const char* token = NULL, * p = NULL;
	char SaberName[SABER_NAME_LENGTH] = { 0 };
	qboolean triedDefault = qfalse;
#endif

	// make sure the hash table has been setup
	if (!hashSetup)
		WP_SaberSetupKeywordHash();

	if (!saber)
		return qfalse;

	//Set defaults so that, if it fails, there's at least something there
#ifdef SP_GAME
	wp_saber_set_defaults(saber, setColors);

	if (!VALIDSTRING(SaberName))
		return qfalse;

	//check if we want to set the sabercolors or not (for if we're loading a savegame)
	Saber_SetColor = setColors;

	//try to parse it out
	p = SaberParms;
	COM_ParseSession ps;

	// look for the right saber
	while (p)
	{
		token = COM_ParseExt(&p, qtrue);
		if (!token[0])
			return qfalse;

		if (!Q_stricmp(token, SaberName))
			break;

		SkipBracedSection(&p);
	}

	if (!p)
		return qfalse;

	saber->name = G_NewString(SaberName);

	if (G_ParseLiteral(&p, "{"))
		return qfalse;

	// parse the saber info block
	while (true)
	{
#else
	wp_saber_set_defaults(saber);

	if (!VALIDSTRING(saber_name))
	{
		Q_strncpyz(SaberName, DEFAULT_SABER, sizeof SaberName);
		triedDefault = qtrue;
	}
	else
		Q_strncpyz(SaberName, saber_name, sizeof SaberName);

	//try to parse it out
	p = saberParms;
	COM_BeginParseSession("saberinfo");

	// look for the right saber
	while (p)
	{
		token = COM_ParseExt(&p, qtrue);
		if (!token[0])
		{
			if (!triedDefault)
			{
				// fall back to default and restart, should always be there
				p = saberParms;
				COM_BeginParseSession("saberinfo");
				Q_strncpyz(SaberName, DEFAULT_SABER, sizeof SaberName);
				triedDefault = qtrue;
			}
			else
				return qfalse;
		}

		if (!Q_stricmp(token, SaberName))
			break;

		SkipBracedSection(&p, 0);
	}

	// even the default saber isn't found?
	if (!p)
		return qfalse;

	// got the name we're using for sure
	Q_strncpyz(saber->name, SaberName, sizeof saber->name);

	if (BG_ParseLiteral(&p, "{"))
		return qfalse;

	// parse the saber info block
	while (1)
	{
#endif
		token = COM_ParseExt(&p, qtrue);
		if (!token[0])
		{
#ifdef SP_GAME
			gi.Printf(S_COLOR_RED"ERROR: unexpected EOF while parsing '%s' (WP_SaberParseParms)\n", SaberName);
#else
			Com_Printf(S_COLOR_RED"ERROR: unexpected EOF while parsing '%s' (WP_SaberParseParms)\n", SaberName);
#endif
			return qfalse;
		}

		if (!Q_stricmp(token, "}"))
			break;

		const keywordHash_t* key = KeywordHash_Find(saberParseKeywordHash, token);
		if (key)
		{
			key->func(saber, &p);
			continue;
		}

#ifdef SP_GAME
		gi.Printf("WARNING: unknown keyword '%s' while parsing '%s'\n", token, SaberName);
		SkipRestOfLine(&p);
	}

	//FIXME: precache the saberModel(s)?

	if (saber->type == SABER_SITH_SWORD)
	{
		//precache all the sith sword sounds
		Saber_SithSwordPrecache();
	}

	if (saber->holsterPlace == HOLSTER_INVALID)
	{
		if (saber->type == SABER_SITH_SWORD)
		{
			saber->holsterPlace = HOLSTER_BACK;
		}
		else
		{
			saber->holsterPlace = HOLSTER_HIPS;
		}
	}
	return qtrue;
}

// Every blade of a saber off and drawn in. WP_RemoveSaber puts the defaults back first and those have one blade, so
// its Deactivate() and SetLength() only reached blade 0: the second blade of a staff stayed "on". A single saber
// never shows that, but the on / off flags are kept per blade number while the saber is replaced, and the next
// staff came up with its second blade lit and its first one dark, until the saber was put away and drawn again.
static void WP_SaberAllBladesOff(saberInfo_t* saber)
{
	for (auto& blade : saber->blade)
	{
		blade.active = qfalse;
		blade.length = 0.0f;
	}
}

void WP_RemoveSaber(gentity_t* ent, const int saberNum)
{
	if (!ent || !ent->client)
	{
		return;
	}
	//reset everything for this saber just in case
	wp_saber_set_defaults(&ent->client->ps.saber[saberNum]);

	ent->client->ps.dualSabers = qfalse;
	ent->client->ps.saber[saberNum].Deactivate();
	ent->client->ps.saber[saberNum].SetLength(0.0f);
	WP_SaberAllBladesOff(&ent->client->ps.saber[saberNum]);
	if (ent->weaponModel[saberNum] > 0)
	{
		gi.G2API_SetSkin(&ent->ghoul2[ent->weaponModel[saberNum]], -1, 0);
		gi.G2API_RemoveGhoul2Model(ent->ghoul2, ent->weaponModel[saberNum]);
		ent->weaponModel[saberNum] = -1;
	}
	if (ent->client->ps.saberAnimLevel == SS_DUAL
		|| ent->client->ps.saberAnimLevel == SS_STAFF)
	{
		//change to the style to the default
		for (int i = SS_NONE + 1; i < SS_NUM_SABER_STYLES; i++)
		{
			if (ent->client->ps.saberStylesKnown & 1 << i)
			{
				ent->client->ps.saberAnimLevel = i;
				if (ent->s.number < MAX_CLIENTS)
				{
					cg.saberAnimLevelPending = ent->client->ps.saberAnimLevel;
				}
				break;
			}
		}
	}
}

void WP_RemoveSecondSaber(gentity_t* ent, const int saberNum)
{
	if (!ent || !ent->client)
	{
		return;
	}
	//reset everything for this saber just in case
	wp_saber_set_defaults(&ent->client->ps.saber[saberNum]);

	ent->client->ps.dualSabers = qfalse;
	ent->client->ps.saber[saberNum].Deactivate();
	ent->client->ps.saber[saberNum].SetLength(0.0f);
	WP_SaberAllBladesOff(&ent->client->ps.saber[saberNum]);
	if (ent->weaponModel[saberNum] > 0)
	{
		gi.G2API_SetSkin(&ent->ghoul2[ent->weaponModel[saberNum]], -1, 0);
		gi.G2API_RemoveGhoul2Model(ent->ghoul2, ent->weaponModel[saberNum]);
		ent->weaponModel[saberNum] = -1;
	}
	if (ent->client->ps.saberAnimLevel == SS_DUAL
		|| ent->client->ps.saberAnimLevel == SS_STAFF)
	{
		//change to the style to the default
		for (int i = SS_NONE + 1; i < SS_NUM_SABER_STYLES; i++)
		{
			if (ent->client->ps.saberStylesKnown & 1 << i)
			{
				ent->client->ps.saberAnimLevel = i;
				if (ent->s.number < MAX_CLIENTS)
				{
					cg.saberAnimLevelPending = ent->client->ps.saberAnimLevel;
				}
				break;
			}
		}
	}
}

void WP_SetSaber(gentity_t* ent, const int saberNum, const char* saber_name)
{
	if (!ent || !ent->client)
	{
		return;
	}
	if (Q_stricmp("none", saber_name) == 0 || Q_stricmp("remove", saber_name) == 0)
	{
		WP_RemoveSaber(ent, saberNum);
		return;
	}
	if (ent->weaponModel[saberNum] > 0)
	{
		gi.G2API_RemoveGhoul2Model(ent->ghoul2, ent->weaponModel[saberNum]);
		ent->weaponModel[saberNum] = -1;
	}
	WP_SaberParseParms(saber_name, &ent->client->ps.saber[saberNum]); //get saber info
	if (ent->client->ps.saber[saberNum].stylesLearned)
	{
		ent->client->ps.saberStylesKnown |= ent->client->ps.saber[saberNum].stylesLearned;
	}
	if (ent->client->ps.saber[saberNum].singleBladeStyle)
	{
		ent->client->ps.saberStylesKnown |= ent->client->ps.saber[saberNum].singleBladeStyle;
	}
	if (saberNum == 1 && ent->client->ps.saber[1].saberFlags & SFL_TWO_HANDED)
	{
		//not allowed to use a 2-handed saber as second saber
		WP_RemoveSaber(ent, saberNum);
		return;
	}
	G_ModelIndex(ent->client->ps.saber[saberNum].model);
	wp_saber_init_blade_data(ent);
	if (saberNum == 1)
	{
		//now have 2 sabers
		ent->client->ps.dualSabers = qtrue;
	}
	if (ent->client->ps.weapon == WP_SABER)
	{
		WP_SaberAddG2SaberModels(ent, saberNum);
		ent->client->ps.saber[saberNum].SetLength(0.0f);
		ent->client->ps.saber[saberNum].Activate();
	}
	else
	{
		G_RemoveHolsterModels(ent);
		wp_saber_add_holstered_g2_saber_models(ent);
	}

	if (ent->client->ps.saber[saberNum].stylesLearned)
	{
		//change to the style we're supposed to be using
		ent->client->ps.saberStylesKnown |= ent->client->ps.saber[saberNum].stylesLearned;
	}
	if (ent->client->ps.saber[saberNum].singleBladeStyle)
	{
		ent->client->ps.saberStylesKnown |= ent->client->ps.saber[saberNum].singleBladeStyle;
	}
	WP_UseFirstValidSaberStyle(ent, &ent->client->ps.saberAnimLevel);
	if (saberNum == 1 && ent->client->ps.dualSabers
		&& !(ent->client->ps.saber[0].stylesForbidden & 1 << SS_DUAL)
		&& !(ent->client->ps.saber[1].stylesForbidden & 1 << SS_DUAL))
	{
		// given a second saber (a script's SET_SABER2): dual stance. Before, the NPC kept the single
		// saber style it had (fast/medium/strong) with a saber in each hand.
		ent->client->ps.saberStylesKnown |= 1 << SS_DUAL;
		ent->client->ps.saberAnimLevel = SS_DUAL;
	}
	if (ent->s.number < MAX_CLIENTS)
	{
		cg.saberAnimLevelPending = ent->client->ps.saberAnimLevel;
	}
}

void WP_SaberSetColor(const gentity_t* ent, const int saberNum, const int bladeNum, const char* colorName)
{
	if (!ent || !ent->client)
	{
		return;
	}
	ent->client->ps.saber[saberNum].blade[bladeNum].color = TranslateSaberColor(colorName);
}

extern void wp_set_saber_ent_model_skin(const gentity_t* ent, gentity_t* saberent);

qboolean WP_BreakSaber(gentity_t* ent, const char* surfName, const saberType_t saberType)
{
	//Make sure there *is* one specified and not using dualSabers
	if (ent == nullptr || ent->client == nullptr)
	{
		//invalid ent or client
		return qfalse;
	}

	if (ent->s.number < MAX_CLIENTS)
	{
		//player
		return qfalse;
	}

	if (ent->health <= 0)
	{
		//not if they're dead
		return qfalse;
	}

	if (ent->client->ps.weapon != WP_SABER)
	{
		//not holding saber
		return qfalse;
	}

	if (ent->client->ps.dualSabers)
	{
		//FIXME: handle this?
		return qfalse;
	}

	if (!ent->client->ps.saber[0].brokenSaber1)
	{
		//not breakable into another type of saber
		return qfalse;
	}

	if (PM_SaberInStart(ent->client->ps.saberMove) //in a start
		|| PM_SaberInTransition(ent->client->ps.saberMove) //in a transition
		|| PM_SaberInAttack(ent->client->ps.saberMove)) //in an attack
	{
		//don't break when in the middle of an attack
		return qfalse;
	}

	if (Q_stricmpn("w_", surfName, 2)
		&& Q_stricmpn("saber", surfName, 5) //hack because using mod-community made saber
		&& Q_stricmp("cylinder01", surfName)) //hack because using mod-community made saber
	{
		//didn't hit my weapon
		return qfalse;
	}

	//Sith Sword should ALWAYS do this
	if (saberType != SABER_SITH_SWORD && Q_irand(0, 50)) //&& Q_irand( 0, 10 ) )
	{
		//10% chance - FIXME: extern this, too?
		return qfalse;
	}

	//break it
	const char* replacementSaber1 = G_NewString(ent->client->ps.saber[0].brokenSaber1);
	const char* replacementSaber2 = G_NewString(ent->client->ps.saber[0].brokenSaber2);
	int i = 0;
	const int originalNumBlades = ent->client->ps.saber[0].numBlades;
	qboolean broken = qfalse;
	saber_colors_t colors[MAX_BLADES]{};

	//store the colors
	for (i = 0; i < MAX_BLADES; i++)
	{
		colors[i] = ent->client->ps.saber[0].blade[i].color;
	}

	//FIXME: chance of dropping the right-hand one?  Based on damage, or...?
	//FIXME: sound & effect when this happens, and send them into a broken parry?

	//remove saber[0], replace with replacementSaber1
	if (replacementSaber1)
	{
		WP_RemoveSaber(ent, 0);
		WP_SetSaber(ent, 0, replacementSaber1);
		for (i = 0; i < ent->client->ps.saber[0].numBlades; i++)
		{
			ent->client->ps.saber[0].blade[i].color = colors[i];
		}
		broken = qtrue;
		//change my saberent's model and skin to match my new right-hand saber
		wp_set_saber_ent_model_skin(ent, &g_entities[ent->client->ps.saberEntityNum]);
	}

	if (originalNumBlades <= 1)
	{
		//nothing to split off
		//FIXME: handle this?
	}
	else
	{
		//remove saber[1], replace with replacementSaber2
		if (replacementSaber2)
		{
			//FIXME: 25% chance that it just breaks - just spawn the second saber piece and toss it away immediately, can't be picked up.
			//shouldn't be one in this hand, but just in case, remove it
			WP_RemoveSaber(ent, 1);
			WP_SetSaber(ent, 1, replacementSaber2);

			//put the remainder of the original saber's blade colors onto this saber's blade(s)
			for (i = ent->client->ps.saber[0].numBlades; i < MAX_BLADES; i++)
			{
				ent->client->ps.saber[1].blade[i - ent->client->ps.saber[0].numBlades].color = colors[i];
			}
			broken = qtrue;
		}
	}
	return broken;
}

// the staff breaks into its brokenSaber1 (right hand) / brokenSaber2 (left hand; "none": one half), blade colours kept
// (the swap of WP_BreakSaber, used by the saber wear: wp_saberblocking.cpp WP_SaberWearBreak)
qboolean WP_SaberDoBreak(gentity_t* ent)
{
	if (!ent || !ent->client || !ent->client->ps.saber[0].brokenSaber1 || !ent->client->ps.saber[0].brokenSaber1[0])
	{
		return qfalse;
	}
	//break it
	const char* replacementSaber1 = G_NewString(ent->client->ps.saber[0].brokenSaber1);
	const char* replacementSaber2 = ent->client->ps.saber[0].brokenSaber2 ? G_NewString(ent->client->ps.saber[0].brokenSaber2) : nullptr;
	int i = 0;
	const int originalNumBlades = ent->client->ps.saber[0].numBlades;
	qboolean broken = qfalse;
	saber_colors_t colors[MAX_BLADES]{};

	//store the colors
	for (i = 0; i < MAX_BLADES; i++)
	{
		colors[i] = ent->client->ps.saber[0].blade[i].color;
	}

	//remove saber[0], replace with replacementSaber1
	if (replacementSaber1)
	{
		WP_RemoveSaber(ent, 0);
		WP_SetSaber(ent, 0, replacementSaber1);
		for (i = 0; i < ent->client->ps.saber[0].numBlades; i++)
		{
			ent->client->ps.saber[0].blade[i].color = colors[i];
		}
		broken = qtrue;
		//change my saberent's model and skin to match my new right-hand saber
		wp_set_saber_ent_model_skin(ent, &g_entities[ent->client->ps.saberEntityNum]);
	}

	if (originalNumBlades <= 1)
	{
		//nothing to split off
		//FIXME: handle this?
	}
	else
	{
		//remove saber[1], replace with replacementSaber2
		if (replacementSaber2)
		{
			//FIXME: 25% chance that it just breaks - just spawn the second saber piece and toss it away immediately, can't be picked up.
			//shouldn't be one in this hand, but just in case, remove it
			WP_RemoveSaber(ent, 1);
			WP_SetSaber(ent, 1, replacementSaber2);

			//put the remainder of the original saber's blade colors onto this saber's blade(s)
			for (i = ent->client->ps.saber[0].numBlades; i < MAX_BLADES; i++)
			{
				ent->client->ps.saber[1].blade[i - ent->client->ps.saber[0].numBlades].color = colors[i];
			}
			broken = qtrue;
		}
	}
	if (broken && ent->client->ps.dualSabers)
	{
		// two hilts now: dual style
		ent->client->ps.saberStylesKnown |= 1 << SS_DUAL;
		ent->client->ps.saberAnimLevel = SS_DUAL;
	}
	else if (broken && !WP_SaberStyleValidForSaber(ent, ent->client->ps.saberAnimLevel))
	{
		// one half left (brokenSaber2 none): a single saber style
		WP_UseFirstValidSaberStyle(ent, &ent->client->ps.saberAnimLevel);
	}
	return broken;
}

void WP_SaberLoadParms()
{
	int saberExtFNLen = 0;
	char* buffer = nullptr;
	char saberExtensionListBuf[2048] = {}; //	The list of file names read in

	//gi.Printf( "Parsing *.sab saber definitions\n" );

	//set where to store the first one
	int totallen = 0;
	char* marker = SaberParms;
	marker[0] = '\0';

	//now load in the .sab definitions
	const int fileCnt = gi.FS_GetFileList("ext_data/sabers", ".sab", saberExtensionListBuf,
		sizeof saberExtensionListBuf);

	char* holdChar = saberExtensionListBuf;
	for (int i = 0; i < fileCnt; i++, holdChar += saberExtFNLen + 1)
	{
		saberExtFNLen = strlen(holdChar);

		int len = gi.FS_ReadFile(va("ext_data/sabers/%s", holdChar), reinterpret_cast<void**>(&buffer));

		if (len == -1)
		{
			gi.Printf("WP_SaberLoadParms: error reading %s\n", holdChar);
		}
		else
		{
			if (totallen && *(marker - 1) == '}')
			{
				//don't let it end on a } because that should be a stand-alone token
				strcat(marker, " ");
				totallen++;
				marker++;
			}
			len = COM_Compress(buffer);

			if (totallen + len >= MAX_SABER_DATA_SIZE)
			{
				G_Error("WP_SaberLoadParms: ran out of space before reading %s\n(you must make the .sab files smaller)",
					holdChar);
			}
			strcat(marker, buffer);
			gi.FS_FreeFile(buffer);

			totallen += len;
			marker += len;
		}
	}
}

void WP_SaberLoadParms_yav()
{
	int saberExtFNLen = 0;
	char* buffer = nullptr;
	char saberExtensionListBuf[2048] = {}; //	The list of file names read in

	//gi.Printf( "Parsing *.sab saber definitions\n" );

	//set where to store the first one
	int totallen = 0;
	char* marker = SaberParms;
	marker[0] = '\0';

	//now load in the .sab definitions
	const int fileCnt = gi.FS_GetFileList("ext_data/sabers", ".sab", saberExtensionListBuf,
		sizeof saberExtensionListBuf);

	char* holdChar = saberExtensionListBuf;
	for (int i = 0; i < fileCnt; i++, holdChar += saberExtFNLen + 1)
	{
		saberExtFNLen = strlen(holdChar);

		int len = gi.FS_ReadFile(va("ext_data/sabers/%s", holdChar), reinterpret_cast<void**>(&buffer));

		if (len == -1)
		{
			gi.Printf("WP_SaberLoadParms_yav: error reading %s\n", holdChar);
		}
		else
		{
			if (totallen && *(marker - 1) == '}')
			{
				//don't let it end on a } because that should be a stand-alone token
				strcat(marker, " ");
				totallen++;
				marker++;
			}
			len = COM_Compress(buffer);

			if (totallen + len >= MAX_SABER_DATA_SIZE)
			{
				G_Error(
					"WP_SaberLoadParms_yav: ran out of space before reading %s\n(you must make the .sab files smaller)",
					holdChar);
			}
			strcat(marker, buffer);
			gi.FS_FreeFile(buffer);

			totallen += len;
			marker += len;
		}
	}
}
#else
		Com_Printf("WARNING: unknown keyword '%s' while parsing saber '%s'\n", token, SaberName);
		SkipRestOfLine(&p);
	}

	//FIXME: precache the saberModel(s)?

	return qtrue;
}

qboolean WP_SaberParseParm(const char* saber_name, const char* parmname, char* saberData)
{
	const char* token = NULL;
	const char* value = NULL;
	const char* p = NULL;

	if (!saber_name || !saber_name[0])
	{
		return qfalse;
	}

	//try to parse it out
	p = saberParms;
	COM_BeginParseSession("saberinfo");

	// look for the right saber
	while (p)
	{
		token = COM_ParseExt(&p, qtrue);
		if (token[0] == 0)
		{
			return qfalse;
		}

		if (!Q_stricmp(token, saber_name))
		{
			break;
		}

		SkipBracedSection(&p, 0);
	}
	if (!p)
	{
		return qfalse;
	}

	if (BG_ParseLiteral(&p, "{"))
	{
		return qfalse;
	}

	// parse the saber info block
	while (1)
	{
		token = COM_ParseExt(&p, qtrue);
		if (!token[0])
		{
			Com_Printf(S_COLOR_RED"ERROR: unexpected EOF while parsing '%s'\n", saber_name);
			return qfalse;
		}

		if (!Q_stricmp(token, "}"))
		{
			break;
		}

		if (!Q_stricmp(token, parmname))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			strcpy(saberData, value);
			return qtrue;
		}

		SkipRestOfLine(&p);
	}

	return qfalse;
}

static qboolean WP_SaberValidForPlayerInMP(const char* saber_name)
{
	char allowed[8] = { 0 };
	if (!WP_SaberParseParm(saber_name, "notInMP", allowed))
	{
		//not defined, default is yes
		return qtrue;
	}
	if (!allowed[0])
	{
		//not defined, default is yes
		return qtrue;
	}
	//return value
	return atoi(allowed) == 0;
}

// notInMP 1: never for a player; notInMP 2: not in the menus, but a player can be given it (the pieces of a broken saber staff)
static qboolean WP_SaberNotForPlayerInMP(const char* saber_name)
{
	char allowed[8] = { 0 };
	if (!WP_SaberParseParm(saber_name, "notInMP", allowed) || !allowed[0])
	{
		return qfalse;
	}
	return atoi(allowed) == 1;
}
void BG_SI_Deactivate(saberInfo_t* saber);
void BG_SI_SetLength(saberInfo_t* saber, const float length);

void WP_RemoveSaber(saberInfo_t* sabers, const int saberNum)
{
	if (!sabers)
	{
		return;
	}
	//reset everything for this saber just in case
	wp_saber_set_defaults(&sabers[saberNum]);

	strcpy(sabers[saberNum].name, "none");
	sabers[saberNum].model[0] = 0;

	//ent->client->ps.dualSabers = qfalse;
	BG_SI_Deactivate(&sabers[saberNum]);
	BG_SI_SetLength(&sabers[saberNum], 0.0f);
}

// the saber builder (from JA Enhanced): a hilt built from part skins - its name has "saberbuilder" or its .sab has
// isCustomSaber 1
qboolean BG_SaberIsCustomBuilt(const char* saber_name)
{
	char isCustom[8] = { 0 };

	if (!saber_name || !saber_name[0] || !Q_stricmp(saber_name, "none"))
	{
		return qfalse;
	}
	if (Q_stristr(saber_name, "saberbuilder"))
	{
		return qtrue;
	}
	return WP_SaberParseParm(saber_name, "isCustomSaber", isCustom) && atoi(isCustom) ? qtrue : qfalse;
}

// the skin of a built hilt: "models/weapons2/<folder>/|_|p1|p2|p3|p4|p5" from its model and its parts "p1|p2|..."
qboolean BG_SaberBuiltSkin(const char* saber_name, const char* saberModel, const char* parts, char* skinOut,
	const int skinOutSize)
{
	if (!parts || !parts[0] || !saberModel || !saberModel[0] || !BG_SaberIsCustomBuilt(saber_name))
	{
		return qfalse;
	}

	const char* slash = strrchr(saberModel, '/');
	if (!slash)
	{
		return qfalse;
	}

	const int folderLen = (int)(slash - saberModel) + 1;
	if (folderLen + 3 + (int)strlen(parts) >= skinOutSize || folderLen + 3 + (int)strlen(parts) >= MAX_QPATH)
	{
		return qfalse;
	}

	Q_strncpyz(skinOut, saberModel, folderLen + 1);
	Q_strcat(skinOut, skinOutSize, "|_|");
	Q_strcat(skinOut, skinOutSize, parts);
	return qtrue;
}

void WP_SetSaber(const int entNum, saberInfo_t* sabers, const int saberNum, const char* saber_name)
{
	if (!sabers)
	{
		return;
	}
	if (Q_stricmp("none", saber_name) == 0 || Q_stricmp("remove", saber_name) == 0)
	{
		if (saberNum != 0)
		{
			//can't remove saber 0 ever
			WP_RemoveSaber(sabers, saberNum);
		}
		return;
	}

	if (entNum < MAX_CLIENTS &&
		WP_SaberNotForPlayerInMP(saber_name))
	{
		WP_SaberParseParms(DEFAULT_SABER, &sabers[saberNum]); //get saber info
	}
	else
	{
		WP_SaberParseParms(saber_name, &sabers[saberNum]); //get saber info
	}
	if (sabers[1].saberFlags & SFL_TWO_HANDED)
	{
		//not allowed to use a 2-handed saber as second saber
		WP_RemoveSaber(sabers, 1);
		return;
	}
	if (sabers[0].saberFlags & SFL_TWO_HANDED &&
		sabers[1].model[0])
	{
		//you can't use a two-handed saber with a second saber, so remove saber 2
		WP_RemoveSaber(sabers, 1);
	}
}

static void WP_SaberSetColor(saberInfo_t* ent, const int saberNum, const int bladeNum, const char* colorName)
{
	if (!ent)
	{
		return;
	}
	ent[saberNum].blade[bladeNum].color = TranslateSaberColor(colorName);
}

static char bgSaberParseTBuffer[MAX_SABER_DATA_SIZE];

static void WP_SaberLoadFolder(const char* folder, int* totallen_out)
{
	int saberExtFNLen = 0;
	char saberExtensionListBuf[2048] = { 0 };
	fileHandle_t f = 0;
	int len = 0;
	int totallen = *totallen_out;
	char* marker = saberParms + totallen;

	const int fileCnt = trap->FS_GetFileList(folder, ".sab", saberExtensionListBuf, sizeof saberExtensionListBuf);
	char* holdChar = saberExtensionListBuf;
	for (int i = 0; i < fileCnt; i++, holdChar += saberExtFNLen + 1)
	{
		saberExtFNLen = strlen(holdChar);
		len = trap->FS_Open(va("%s/%s", folder, holdChar), &f, FS_READ);
		if (!f)
		{
			Com_Printf("WP_SaberLoadParms: error reading file: %s\n", holdChar);
			continue;
		}

		if (totallen + len + 1 >= MAX_SABER_DATA_SIZE)
		{
			trap->FS_Close(f);
#ifdef UI_BUILD
			Com_Error(ERR_FATAL,
				"WP_SaberLoadParms: Saber extensions (*.sab) are too large!\nRan out of space before reading %s",
				holdChar);
#else
			Com_Error(ERR_DROP,
				"WP_SaberLoadParms: Saber extensions (*.sab) are too large!\nRan out of space before reading %s",
				holdChar);
#endif
		}

		trap->FS_Read(bgSaberParseTBuffer, len, f);
		bgSaberParseTBuffer[len] = 0;
		len = COM_Compress(bgSaberParseTBuffer);
		Q_strcat(marker, MAX_SABER_DATA_SIZE - totallen, bgSaberParseTBuffer);
		trap->FS_Close(f);
		Q_strcat(marker, MAX_SABER_DATA_SIZE - totallen, "\n");
		len++;
		totallen += len;
		marker = saberParms + totallen;
	}
	*totallen_out = totallen;
}

//static char bgSaberParseTBuffer[MAX_SABER_DATA_SIZE];
//
//void WP_SaberLoadParms()
//{
//	int saberExtFNLen = 0;
//	char saberExtensionListBuf[2048] = { 0 }; //	The list of file names read in
//	fileHandle_t f = 0;
//
//	int len = 0;
//
//	//remember where to store the next one
//	int totallen = len;
//	char* marker = saberParms + totallen;
//	*marker = 0;
//
//	//now load in the extra .sab extensions
//	const int fileCnt = trap->FS_GetFileList("ext_data/sabers", ".sab", saberExtensionListBuf,
//		sizeof saberExtensionListBuf);
//
//	char* holdChar = saberExtensionListBuf;
//	for (int i = 0; i < fileCnt; i++, holdChar += saberExtFNLen + 1)
//	{
//		saberExtFNLen = strlen(holdChar);
//
//		len = trap->FS_Open(va("ext_data/sabers/%s", holdChar), &f, FS_READ);
//
//		if (!f)
//		{
//			Com_Printf("WP_SaberLoadParms: error reading file: %s\n", holdChar);
//			continue;
//		}
//
//		if (totallen + len + 1 >= MAX_SABER_DATA_SIZE)
//		{
//			trap->FS_Close(f);
//#ifdef UI_BUILD
//			Com_Error(ERR_FATAL,
//				"WP_SaberLoadParms: Saber extensions (*.sab) are too large!\nRan out of space before reading %s",
//				holdChar);
//#else
//			Com_Error(ERR_DROP,
//				"WP_SaberLoadParms: Saber extensions (*.sab) are too large!\nRan out of space before reading %s",
//				holdChar);
//#endif
//		}
//
//		trap->FS_Read(bgSaberParseTBuffer, len, f);
//		bgSaberParseTBuffer[len] = 0;
//
//		len = COM_Compress(bgSaberParseTBuffer);
//
//		Q_strcat(marker, MAX_SABER_DATA_SIZE - totallen, bgSaberParseTBuffer);
//		trap->FS_Close(f);
//
//		//get around the stupid problem of not having an endline at the bottom
//		//of a sab file -rww
//		Q_strcat(marker, MAX_SABER_DATA_SIZE - totallen, "\n");
//		len++;
//
//		totallen += len;
//		marker = saberParms + totallen;
//	}
//}

void WP_SaberLoadParms()
{
	int totallen = 0;
	saberParms[0] = 0;
	WP_SaberLoadFolder("ext_data/sabers", &totallen);
#ifndef UI_BUILD
	WP_SaberLoadFolder("ext_data/sabers", &totallen);
#endif
}

#if defined(UI_BUILD) || defined(_GAME)
static qboolean WP_IsSaberTwoHanded(const char* saber_name)
{
	char twoHandedString[8] = { 0 };
	WP_SaberParseParm(saber_name, "twoHanded", twoHandedString);
	if (!twoHandedString[0])
	{
		//not defined defaults to "no"
		return qfalse;
	}
	const int twoHanded = atoi(twoHandedString);
	return twoHanded != 0;
}
#endif

#ifdef _GAME
// "saber1|saber2" as a player gets them for the two names in his userinfo (G_SetSaber, WP_SetSaber): a saber he can't have
// is the default one, a two-handed one has no second (2026-12-21)
void WP_PlayerSaberNames(const char* saber1, const char* saber2, char* names, const int size)
{
	if (WP_SaberNotForPlayerInMP(saber1))
	{
		saber1 = DEFAULT_SABER;
	}
	if (!Q_stricmp("none", saber2) || !Q_stricmp("remove", saber2))
	{
		saber2 = "none";
	}
	else if (WP_SaberNotForPlayerInMP(saber2))
	{
		saber2 = DEFAULT_SABER;
	}

	if (WP_IsSaberTwoHanded(saber1) || WP_IsSaberTwoHanded(saber2))
	{
		saber2 = "none";
	}

	Com_sprintf(names, size, "%s|%s", saber1, saber2);
}
#endif

#ifdef UI_BUILD

void WP_SaberGetHiltInfo(const char* singleHilts[MAX_SABER_HILTS], const char* staffHilts[MAX_SABER_HILTS])
{
	int numSingleHilts = 0, numStaffHilts = 0;
	const char* p;

	//go through all the loaded sabers and put the valid ones in the proper list
	p = saberParms;
	COM_BeginParseSession("saberlist");

	// look for a saber
	while (p)
	{
		const char* token = COM_ParseExt(&p, qtrue);
		if (token[0] == 0)
		{
			//invalid name
			continue;
		}
		const char* saber_name = String_Alloc(token);
		//see if there's a "{" on the next line
		SkipRestOfLine(&p);

		if (BG_ParseLiteralSilent(&p, "{"))
		{
			//nope, not a name, keep looking
			continue;
		}

		//this is a saber name
		if (!WP_SaberValidForPlayerInMP(saber_name))
		{
			SkipBracedSection(&p, 0);
			continue;
		}

		if (WP_IsSaberTwoHanded(saber_name))
		{
			if (numStaffHilts < MAX_SABER_HILTS - 1) //-1 because we have to NULL terminate the list
			{
				staffHilts[numStaffHilts++] = saber_name;
			}
			else
			{
				Com_Printf("WARNING: too many two-handed sabers, ignoring saber '%s'\n", saber_name);
			}
		}
		else
		{
			if (numSingleHilts < MAX_SABER_HILTS - 1) //-1 because we have to NULL terminate the list
			{
				singleHilts[numSingleHilts++] = saber_name;
			}
			else
			{
				Com_Printf("WARNING: too many one-handed sabers, ignoring saber '%s'\n", saber_name);
			}
		}
		//skip the whole braced section and move on to the next entry
		SkipBracedSection(&p, 0);
	}
	//null terminate the list so the UI code knows where to stop listing them
	singleHilts[numSingleHilts] = NULL;
	staffHilts[numStaffHilts] = NULL;
}
#endif

/*
rww -
The following were struct functions in SP. Of course
we can't have that in this codebase so I'm having to
externalize them. Which is why this probably seems
structured a bit oddly. But it's to make porting stuff
easier on myself. SI indicates it was under saberinfo,
and BLADE indicates it was under bladeinfo.
*/

//---------------------------------------
void BG_BLADE_ActivateTrail(bladeInfo_t* blade, const float duration)
{
	blade->trail.inAction = qtrue;
	blade->trail.duration = duration;
}

void BG_BLADE_DeactivateTrail(bladeInfo_t* blade, const float duration)
{
	blade->trail.inAction = qfalse;
	blade->trail.duration = duration;
}

//---------------------------------------
void BG_SI_Activate(saberInfo_t* saber)
{
	for (int i = 0; i < saber->numBlades; i++)
	{
		saber->blade[i].active = qtrue;
	}
}

void BG_SI_Deactivate(saberInfo_t* saber)
{
	for (int i = 0; i < saber->numBlades; i++)
	{
		saber->blade[i].active = qfalse;
	}
}

// Description: Activate a specific Blade of this Saber.
// Created: 10/03/02 by Aurelio Reis, Modified: 10/03/02 by Aurelio Reis.
//	[in]		int iBlade		Which Blade to activate.
//	[in]		bool bActive	Whether to activate it (default true), or deactivate it (false).
//	[return]	void
void BG_SI_BladeActivate(saberInfo_t* saber, const int iBlade, const qboolean bActive)
{
	// Validate blade ID/Index.
	if (iBlade < 0 || iBlade >= saber->numBlades)
		return;

	saber->blade[iBlade].active = bActive;
}

qboolean BG_SI_Active(const saberInfo_t* saber)
{
	for (int i = 0; i < saber->numBlades; i++)
	{
		if (saber->blade[i].active)
		{
			return qtrue;
		}
	}
	return qfalse;
}

void BG_SI_SetLength(saberInfo_t* saber, const float length)
{
	for (int i = 0; i < saber->numBlades; i++)
	{
		saber->blade[i].length = length;
	}
}

//not in sp, added it for my own convenience
void BG_SI_SetDesiredLength(saberInfo_t* saber, const float len, const int bladeNum)
{
	int startBlade = 0, maxBlades = saber->numBlades;

	if (bladeNum >= 0 && bladeNum < saber->numBlades)
	{
		//doing this on a specific blade
		startBlade = bladeNum;
		maxBlades = bladeNum + 1;
	}
	for (int i = startBlade; i < maxBlades; i++)
	{
		saber->blade[i].desiredLength = len;
	}
}

//also not in sp, added it for my own convenience
void BG_SI_SetLengthGradual(saberInfo_t* saber, const int time)
{
	for (int i = 0; i < saber->numBlades; i++)
	{
		float dLen = saber->blade[i].desiredLength;

		if (dLen == -1)
		{
			//assume we want max blade len
			dLen = saber->blade[i].lengthMax;
		}

		if (saber->blade[i].length == dLen)
		{
			continue;
		}

		if (saber->blade[i].length == saber->blade[i].lengthMax ||
			saber->blade[i].length == 0)
		{
			saber->blade[i].extendDebounce = time;
			if (saber->blade[i].length == 0)
			{
				saber->blade[i].length++;
			}
			else
			{
				saber->blade[i].length--;
			}
		}

		float amt = ((double)time - saber->blade[i].extendDebounce) * 0.01;

		if (amt < 0.2f)
		{
			amt = 0.2f;
		}

		if (saber->blade[i].length < dLen)
		{
			saber->blade[i].length += amt;

			if (saber->blade[i].length > dLen)
			{
				saber->blade[i].length = dLen;
			}
			if (saber->blade[i].length > saber->blade[i].lengthMax)
			{
				saber->blade[i].length = saber->blade[i].lengthMax;
			}
		}
		else if (saber->blade[i].length > dLen)
		{
			saber->blade[i].length -= amt;

			if (saber->blade[i].length < dLen)
			{
				saber->blade[i].length = dLen;
			}
			if (saber->blade[i].length < 0)
			{
				saber->blade[i].length = 0;
			}
		}
	}
}

float BG_SI_Length(const saberInfo_t* saber)
{
	//return largest length
	int len1 = 0;

	for (int i = 0; i < saber->numBlades; i++)
	{
		if (saber->blade[i].length > len1)
		{
			len1 = saber->blade[i].length;
		}
	}
	return len1;
}

float BG_SI_LengthMax(const saberInfo_t* saber)
{
	int len1 = 0;

	for (int i = 0; i < saber->numBlades; i++)
	{
		if (saber->blade[i].lengthMax > len1)
		{
			len1 = saber->blade[i].lengthMax;
		}
	}
	return len1;
}

void BG_SI_ActivateTrail(saberInfo_t* saber, const float duration)
{
	for (int i = 0; i < saber->numBlades; i++)
	{
		//saber->blade[i].ActivateTrail( duration );
		BG_BLADE_ActivateTrail(&saber->blade[i], duration);
	}
}

void BG_SI_DeactivateTrail(saberInfo_t* saber, const float duration)
{
	for (int i = 0; i < saber->numBlades; i++)
	{
		//saber->blade[i].DeactivateTrail( duration );
		BG_BLADE_DeactivateTrail(&saber->blade[i], duration);
	}
}
#endif
