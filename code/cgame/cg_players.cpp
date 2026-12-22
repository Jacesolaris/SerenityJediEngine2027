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

#include "cg_headers.h"

#define	CG_PLAYERS_CPP
#include "cg_media.h"
#include "cg_holster.h"
#include "FxScheduler.h"
#include "../game/ghoul2_shared.h"
#include "../ghoul2/ghoul2_gore.h"
#include "../game/anims.h"
#include "../game/wp_saber.h"
#include "../game/g_vehicles.h"
#include "../Rufl/hstring.h"

constexpr auto LOOK_SWING_SCALE = 0.5f;
constexpr auto CG_SWINGSPEED = 0.3f;

#include "cgame/animtable.h"
#include <cmath>

// saber-only light (DH 2026-10-27): cg_saberLightRadius / cg_saberLightIntensity scale only lightsaber light, on top of r_dlightRadius / r_dlightIntensity.
// In rend2 with r_hdr 1 a light colour above 1 is cut back to 1, so cg_saberLightIntensity stops getting
// brighter at about 1.5 there (the blade colour is already scaled to 0.66)
extern vmCvar_t cg_saberLightClassic;

static void CG_AddSaberLight(const vec3_t org, const float radius, const vec3_t rgb)
{
	float radiusScale = cg_saberLightRadius.value > 0.0f ? cg_saberLightRadius.value : 1.0f;
	float intensity = cg_saberLightIntensity.value > 0.0f ? cg_saberLightIntensity.value : 1.0f;
	// cg_saberLightClassic (changelog 375): saber light ignores the global rend2 boosts r_dlightIntensity / r_dlightRadius
	// (2.5 / 2 by default since 2026-10-26), so the blade light is as strong as in SJE2026 / MD Build 7 and does not
	// flood the blade and the body; shots and explosions keep the boost. Vanilla renderer: those cvars do nothing anyway.
	if (cg_saberLightClassic.integer && strstr(cg_saberSliceRenderer.string, "rend2"))
	{
		char buf[32] = {};
		gi.Cvar_VariableStringBuffer("r_dlightIntensity", buf, sizeof buf);
		const float globalIntensity = static_cast<float>(atof(buf));
		gi.Cvar_VariableStringBuffer("r_dlightRadius", buf, sizeof buf);
		const float globalRadius = static_cast<float>(atof(buf));
		if (globalIntensity > 0.0f)
		{
			intensity /= globalIntensity;
		}
		if (globalRadius > 0.0f)
		{
			radiusScale /= globalRadius;
		}
	}
	cgi_R_AddLightToScene(org, radius * radiusScale, rgb[0] * intensity, rgb[1] * intensity, rgb[2] * intensity);
}

extern qboolean WP_SaberBlasterChargeState(gentity_t* ent, vec3_t muzzle, float* frac, int* cost); // SS_BLASTER (2026-10-31)
static vec3_t cg_saberBlasterMuzzle[MAX_GENTITIES]; // SS_BLASTER pistol muzzle as drawn (item 404), set in CG_Player
static int cg_saberBlasterMuzzleTime[MAX_GENTITIES]; // cg.time it was set (0 = not this frame)
extern qboolean WP_SaberBladeUseSecondBladeStyle(const saberInfo_t* saber, int bladeNum);
extern void WP_SaberSwingSound(const gentity_t* ent, int saberNum, swingType_t swing_type);
extern qboolean PM_InKataAnim(const int anim);
extern qboolean PM_InLedgeMove(int anim);
extern void WP_SabersDamageTrace(gentity_t* ent, qboolean no_effects);
extern void wp_saber_update_old_blade_data(gentity_t* ent);

extern vmCvar_t cg_debugHealthBars;
extern vmCvar_t cg_drawblockpointbar;
extern vmCvar_t cg_ignitionSpeed;
extern vmCvar_t cg_ignitionSpeedstaff;
extern vmCvar_t cg_ignitionSpeedvader;
extern vmCvar_t cg_SFXSabers;
extern vmCvar_t cg_SFXSabersGlowSize;
extern vmCvar_t cg_SFXSabersCoreSize;

extern vmCvar_t cg_SFXSabersGlowSizeBF2;
extern vmCvar_t cg_SFXSabersCoreSizeBF2;
extern vmCvar_t cg_SFXSabersGlowSizeSFX;
extern vmCvar_t cg_SFXSabersCoreSizeSFX;
extern vmCvar_t cg_SFXSabersGlowSizeEP1;
extern vmCvar_t cg_SFXSabersCoreSizeEP1;
extern vmCvar_t cg_SFXSabersGlowSizeEP2;
extern vmCvar_t cg_SFXSabersCoreSizeEP2;
extern vmCvar_t cg_SFXSabersGlowSizeEP3;
extern vmCvar_t cg_SFXSabersCoreSizeEP3;
extern vmCvar_t cg_SFXSabersGlowSizeOT;
extern vmCvar_t cg_SFXSabersCoreSizeOT;
extern vmCvar_t cg_SFXSabersGlowSizeTFA;
extern vmCvar_t cg_SFXSabersCoreSizeTFA;
extern vmCvar_t cg_SFXSabersGlowSizeCSM;
extern vmCvar_t cg_SFXSabersCoreSizeCSM;

extern vmCvar_t cg_SaberInnonblockableAttackWarning;
extern vmCvar_t cg_IsSaberDoingAttackDamage;
extern vmCvar_t cg_DebugSaberCombat;
extern vmCvar_t cg_com_outcast;
extern vmCvar_t cg_com_rend2;

extern void CheckCameraLocation(vec3_t oldeye_origin);
extern qboolean PM_RunningAnim(int anim);
extern qboolean PM_WalkingAnim(int anim);
extern qboolean PM_StrafeAnim(int anim);
extern qboolean PM_StrafeLeftAnim(int anim);
extern qboolean PM_WindAnim(int anim);
extern qboolean PM_StandingAtReadyAnim(int anim);
extern qboolean PM_SaberInnonblockableAttack(int anim);
extern qboolean NPC_IsMando(const gentity_t* self);
extern qboolean NPC_IsOversized(const gentity_t* self);
extern qboolean BG_SaberInPartialDamageMove(gentity_t* self);
extern qboolean PM_SaberInTransitionDamageMove(const playerState_t* ps);
extern qboolean PM_SaberInNonIdleDamageMove(const playerState_t* ps);
extern void CG_CubeOutline(vec3_t mins, vec3_t maxs, int time, unsigned int color);

//rww - generic function for applying a shader to the skin.
extern vmCvar_t cg_g2Marks;

void CG_AddGhoul2Mark(
	const int type,
	const float size,
	vec3_t hitloc,
	vec3_t hitdirection,
	const int entnum,
	vec3_t entposition,
	const float entangle,
	CGhoul2Info_v& ghoul2,
	vec3_t modelScale,
	const int lifeTime,
	const int firstModel,
	const vec3_t uaxis)   // <-- FIXED
{
	if (!cg_g2Marks.integer)
	{
		return;
	}

	static SSkinGoreData goreSkin = {};

	goreSkin.growDuration = -1;
	goreSkin.goreScaleStartFraction = 1.0;
	goreSkin.frontFaces = true;
	goreSkin.backFaces = false;
	goreSkin.lifeTime = lifeTime;
	goreSkin.firstModel = firstModel;
	goreSkin.currentTime = cg.time;
	goreSkin.entNum = entnum;
	goreSkin.SSize = size;
	goreSkin.TSize = size;
	goreSkin.shader = type;
	goreSkin.theta = flrand(0.0f, 6.28f);

	// -----------------------------
	// FIXED: uaxis is now a pointer
	// -----------------------------
	if (uaxis != nullptr)
	{
		goreSkin.backFaces = true;
		goreSkin.SSize = 6;
		goreSkin.TSize = 3;
		goreSkin.depthStart = -10;
		goreSkin.depthEnd = 15;
		goreSkin.useTheta = false;

		VectorCopy(uaxis, goreSkin.uaxis);

		if (VectorNormalize(goreSkin.uaxis) < 0.001f)
		{
			return;
		}
	}
	else
	{
		goreSkin.depthStart = -48;
		goreSkin.depthEnd = 48;
		goreSkin.useTheta = true;
	}

	VectorCopy(modelScale, goreSkin.scale);

	if (VectorCompare(hitdirection, vec3_origin))
	{
		VectorSubtract(entposition, hitloc, goreSkin.rayDirection);
		VectorNormalize(goreSkin.rayDirection);
	}
	else
	{
		VectorCopy(hitdirection, goreSkin.rayDirection);
	}

	VectorCopy(hitloc, goreSkin.hitLocation);
	VectorCopy(entposition, goreSkin.position);
	goreSkin.angles[YAW] = entangle;

	gi.G2API_AddSkinGore(ghoul2, goreSkin);
}

void CG_AddGhoul2Mark_rend2(int type, float size, vec3_t hitloc, vec3_t hitdirection,
	int entnum, vec3_t entposition, float entangle, CGhoul2Info_v& ghoul2, vec3_t modelScale, int lifeTime, int firstModel, vec3_t uaxis)
{
	if (!cg_g2Marks.integer)
	{//don't want these
		return;
	}

	static SSkinGoreData goreSkin;

	memset(&goreSkin, 0, sizeof(goreSkin));

	goreSkin.growDuration = -1; // do not grow
	goreSkin.goreScaleStartFraction = 1.0; // default start scale
	goreSkin.frontFaces = true; // yes front
	goreSkin.backFaces = false; // no back
	goreSkin.lifeTime = lifeTime;
	goreSkin.firstModel = firstModel;

	goreSkin.currentTime = cg.time;
	goreSkin.entNum = entnum;
	goreSkin.SSize = size;
	goreSkin.TSize = size;
	goreSkin.shader = type;
	goreSkin.theta = flrand(0.0f, 6.28f);

	if (uaxis)
	{
		goreSkin.backFaces = true;
		goreSkin.SSize = 6;
		goreSkin.TSize = 3;
		goreSkin.depthStart = -10;	//arbitrary depths, just limiting marks to near hit loc
		goreSkin.depthEnd = 15;
		goreSkin.useTheta = false;
		VectorCopy(uaxis, goreSkin.uaxis);
		if (VectorNormalize(goreSkin.uaxis) < 0.001f)
		{//too short to make a mark
			return;
		}
	}
	else
	{
		goreSkin.depthStart = -1000;
		goreSkin.depthEnd = 1000;
		goreSkin.useTheta = true;
	}
	VectorCopy(modelScale, goreSkin.scale);

	if (VectorCompare(hitdirection, vec3_origin))
	{//wtf, no dir?  Make one up
		VectorSubtract(entposition, hitloc, goreSkin.rayDirection);
		VectorNormalize(goreSkin.rayDirection);
	}
	else
	{//use passed in value
		VectorCopy(hitdirection, goreSkin.rayDirection);
	}

	VectorCopy(hitloc, goreSkin.hitLocation);
	VectorCopy(entposition, goreSkin.position);
	goreSkin.angles[YAW] = entangle;

	gi.G2API_AddSkinGore(ghoul2, goreSkin);
}

qboolean CG_RegisterClientModelname(clientInfo_t* ci, const char* headModelName, const char* headSkinName,
	const char* torsoModelName, const char* torsoSkinName,
	const char* legsModelName, const char* legsSkinName);

static void CG_PlayerFootsteps(const centity_t* cent, footstepType_t foot_step_type);
static void CG_PlayerAnimEvents(int animFileIndex, qboolean torso, int old_frame, int frame, int entNum);
extern void BG_G2SetBoneAngles(const centity_t* cent, int boneIndex, const vec3_t angles, int flags,
	Eorientations up, Eorientations left, Eorientations forward, qhandle_t* modelList);

extern qboolean PM_SaberInSpecialAttack(int anim);
extern qboolean PM_SaberInAttack(int move);
extern qboolean PM_SaberInTransitionAny(int move);
extern int PM_GetTurnAnim(const gentity_t* gent, int anim);
extern int PM_AnimLength(const int index, const animNumber_t anim);
extern qboolean PM_InRoll(const playerState_t* ps);
extern Vehicle_t* G_IsRidingVehicle(const gentity_t* pEnt);
extern qboolean PM_SuperBreakWinAnim(int anim);

//Basic set of custom sounds that everyone needs
// (keep numbers in ascending order in order for variant-capping to work)
const char* cg_customBasicSoundNames[MAX_CUSTOM_BASIC_SOUNDS] =
{
	"*death1.wav",
	"*death2.wav",
	"*death3.wav",
	"*jump1.wav",
	"*pain25.wav",
	"*pain50.wav",
	"*pain75.wav",
	"*pain100.wav",
	"*gurp1.wav",
	"*gurp2.wav",
	"*drown.wav",
	"*gasp.wav",
	"*land1.wav",
	"*falling1.wav",
};

//Used as a supplement to the basic set for enemies and hazard team
// (keep numbers in ascending order in order for variant-capping to work)
const char* cg_customCombatSoundNames[MAX_CUSTOM_COMBAT_SOUNDS] =
{
	"*anger1.wav", //Say when acquire an enemy when didn't have one before
	"*anger2.wav",
	"*anger3.wav",
	"*victory1.wav", //Say when killed an enemy
	"*victory2.wav",
	"*victory3.wav",
	"*confuse1.wav", //Say when confused
	"*confuse2.wav",
	"*confuse3.wav",
	"*pushed1.wav", //Say when force-pushed
	"*pushed2.wav",
	"*pushed3.wav",
	"*choke1.wav",
	"*choke2.wav",
	"*choke3.wav",
	"*ffwarn.wav",
	"*ffturn.wav",
};

//Used as a supplement to the basic set for stormtroopers
// (keep numbers in ascending order in order for variant-capping to work)
const char* cg_customExtraSoundNames[MAX_CUSTOM_EXTRA_SOUNDS] =
{
	"*chase1.wav",
	"*chase2.wav",
	"*chase3.wav",
	"*cover1.wav",
	"*cover2.wav",
	"*cover3.wav",
	"*cover4.wav",
	"*cover5.wav",
	"*detected1.wav",
	"*detected2.wav",
	"*detected3.wav",
	"*detected4.wav",
	"*detected5.wav",
	"*lost1.wav",
	"*outflank1.wav",
	"*outflank2.wav",
	"*escaping1.wav",
	"*escaping2.wav",
	"*escaping3.wav",
	"*giveup1.wav",
	"*giveup2.wav",
	"*giveup3.wav",
	"*giveup4.wav",
	"*look1.wav",
	"*look2.wav",
	"*sight1.wav",
	"*sight2.wav",
	"*sight3.wav",
	"*sound1.wav",
	"*sound2.wav",
	"*sound3.wav",
	"*suspicious1.wav",
	"*suspicious2.wav",
	"*suspicious3.wav",
	"*suspicious4.wav",
	"*suspicious5.wav",
};

//Used as a supplement to the basic set for jedi
// (keep numbers in ascending order in order for variant-capping to work)
const char* cg_customJediSoundNames[MAX_CUSTOM_JEDI_SOUNDS] =
{
	"*combat1.wav",
	"*combat2.wav",
	"*combat3.wav",
	"*jdetected1.wav",
	"*jdetected2.wav",
	"*jdetected3.wav",
	"*taunt.wav",
	"*taunt1.wav",
	"*taunt2.wav",
	"*taunt3.wav",
	"*jchase1.wav",
	"*jchase2.wav",
	"*jchase3.wav",
	"*jlost1.wav",
	"*jlost2.wav",
	"*jlost3.wav",
	"*deflect1.wav",
	"*deflect2.wav",
	"*deflect3.wav",
	"*gloat1.wav",
	"*gloat2.wav",
	"*gloat3.wav",
	"*pushfail.wav",
};

// Callouts
const char* cg_customCalloutSoundNames[MAX_CUSTOM_CALLOUT_SOUNDS] =
{
	"*confuse1.wav", //Say when confused
	"*confuse2.wav",
	"*confuse3.wav",
	"*escaping1.wav",
	"*escaping2.wav",
	"*escaping3.wav",
	"*sight1.wav",
	"*sight2.wav",
	"*sight3.wav",
	"*req_assist.mp3",
	"*req_medic.mp3",
};

// done at registration time only...
//
// cuts down on sound-variant registration for low end machines,
//		eg *gloat1.wav (plus...2,...3) can be capped to all be just *gloat1.wav
//
static const char* GetCustomSound_VariantCapped(const char* pps_table[], const int i_entry_num,
	const qboolean b_force_variant1)
{
	extern vmCvar_t cg_VariantSoundCap;

	//	const int iVariantCap = 2;	// test
	const int& i_variant_cap = cg_VariantSoundCap.integer;

	if (i_variant_cap || b_force_variant1)
	{
		auto p = const_cast<char*>(strchr(pps_table[i_entry_num], '.'));
		if (p && p - 2 > pps_table[i_entry_num] && isdigit(p[-1]) && !isdigit(p[-2]))
		{
			const int i_this_variant = p[-1] - '0';

			if (i_this_variant > i_variant_cap || b_force_variant1)
			{
				// ok, let's not load this variant, so pick a random one below the cap value...
				//
				for (int i = 0; i < 2; i++)
					// 1st pass, choose random, 2nd pass (if random not in list), choose xxx1, else fall through...
				{
					char s_name[MAX_QPATH] = {};

					Q_strncpyz(s_name, pps_table[i_entry_num], sizeof s_name);
					p = strchr(s_name, '.');
					if (p)
					{
						*p = '\0';
						s_name[strlen(s_name) - 1] = '\0'; // strip the digit

						const int i_random = b_force_variant1 ? 1 : !i ? Q_irand(1, i_variant_cap) : 1;

						strcat(s_name, va("%d", i_random));

						// does this exist in the entries before the original one?...
						//
						for (int iScanNum = 0; iScanNum < i_entry_num; iScanNum++)
						{
							if (!Q_stricmp(pps_table[iScanNum], s_name))
							{
								// yeah, this entry is also present in the table, so ok to return it
								//
								return pps_table[iScanNum];
							}
						}
					}
				}

				// didn't find an entry corresponding to either the random name, or the xxxx1 version,
				//	so give up and drop through to return the original...
				//
			}
		}
	}

	return pps_table[i_entry_num];
}

extern cvar_t* g_sex;
extern cvar_t* com_buildScript;

static void CG_RegisterCustomSounds(clientInfo_t* ci, const int i_sound_entry_base,
	const int i_table_entries, const char* pps_table[], const char* ps_dir)
{
	for (int i = 0; i < i_table_entries; i++)
	{
		char s[MAX_QPATH] = { 0 };
		const char* p_s = GetCustomSound_VariantCapped(pps_table, i, qfalse);
		COM_StripExtension(p_s, s, sizeof s);

		sfxHandle_t h_sfx = 0;
		if (g_sex->string[0] == 'f')
		{
			h_sfx = cgi_S_RegisterSound(va("sound/chars/%s/misc/%s_f.wav", ps_dir, s + 1));
		}
		if (h_sfx == 0 || com_buildScript->integer)
		{
			h_sfx = cgi_S_RegisterSound(va("sound/chars/%s/misc/%s.wav", ps_dir, s + 1));
		}
		if (h_sfx == 0)
		{
			// hmmm... variant in table was missing, so forcibly-retry with %1 version (which we may have just tried, but wtf?)...
			//
			p_s = GetCustomSound_VariantCapped(pps_table, i, qtrue);
			COM_StripExtension(p_s, s, sizeof s);
			if (g_sex->string[0] == 'f')
			{
				h_sfx = cgi_S_RegisterSound(va("sound/chars/%s/misc/%s_f.wav", ps_dir, s + 1));
			}
			if (h_sfx == 0 || com_buildScript->integer)
			{
				h_sfx = cgi_S_RegisterSound(va("sound/chars/%s/misc/%s.wav", ps_dir, s + 1));
			}
			//
			// and fall through regardless...
			//
		}

		ci->sounds[i + i_sound_entry_base] = h_sfx;
	}
}

/*
================
CG_CustomSound

  NOTE: when you call this, check the value.  If zero, do not try to play the sound.
		Either that or when a sound that doesn't exist is played, don't play the null
		sound honk and don't display the error message

================
*/
static sfxHandle_t CG_CustomSound(const int entityNum, const char* sound_name, const int custom_sound_set)
{
	int i = 0;

	if (sound_name[0] != '*')
	{
		return cgi_S_RegisterSound(sound_name);
	}

	if (!g_entities[entityNum].client)
	{
		// No client, this should never happen, so just don't
#ifndef FINAL_BUILD
		//		CG_Printf( "custom sound not on client: %s", soundName );
#endif
		return 0;
	}
	const clientInfo_t* ci = &g_entities[entityNum].client->clientInfo;

	//FIXME: if the sound you want to play could not be found, pick another from the same
	//general grouping?  ie: if you want ff_2c and there is none, try ff_2b or ff_2a...
	switch (custom_sound_set)
	{
	case CS_BASIC:
		// There should always be a clientInfo structure if there is a client, but just make sure...
		if (ci)
		{
			for (i = 0; i < MAX_CUSTOM_BASIC_SOUNDS && cg_customBasicSoundNames[i]; i++)
			{
				if (!Q_stricmp(sound_name, cg_customBasicSoundNames[i]))
				{
					return ci->sounds[i];
				}
			}
		}
		break;
	case CS_COMBAT:
		// There should always be a clientInfo structure if there is a client, but just make sure...
		if (ci)
		{
			for (i = 0; i < MAX_CUSTOM_COMBAT_SOUNDS && cg_customCombatSoundNames[i]; i++)
			{
				if (!Q_stricmp(sound_name, cg_customCombatSoundNames[i]))
				{
					return ci->sounds[i + MAX_CUSTOM_BASIC_SOUNDS];
				}
			}
		}
		break;
	case CS_EXTRA:
		// There should always be a clientInfo structure if there is a client, but just make sure...
		if (ci)
		{
			for (i = 0; i < MAX_CUSTOM_EXTRA_SOUNDS && cg_customExtraSoundNames[i]; i++)
			{
				if (!Q_stricmp(sound_name, cg_customExtraSoundNames[i]))
				{
					return ci->sounds[i + MAX_CUSTOM_BASIC_SOUNDS + MAX_CUSTOM_COMBAT_SOUNDS];
				}
			}
		}
		break;
	case CS_JEDI:
		// There should always be a clientInfo structure if there is a client, but just make sure...
		if (ci)
		{
			for (i = 0; i < MAX_CUSTOM_JEDI_SOUNDS && cg_customJediSoundNames[i]; i++)
			{
				if (!Q_stricmp(sound_name, cg_customJediSoundNames[i]))
				{
					return ci->sounds[i + MAX_CUSTOM_BASIC_SOUNDS + MAX_CUSTOM_COMBAT_SOUNDS + MAX_CUSTOM_EXTRA_SOUNDS];
				}
			}
		}
		break;
	case CS_CALLOUT:
		// There should always be a clientInfo structure if there is a client, but just make sure...
		if (ci)
		{
			for (i = 0; i < MAX_CUSTOM_CALLOUT_SOUNDS && cg_customCalloutSoundNames[i]; i++)
			{
				if (!Q_stricmp(sound_name, cg_customCalloutSoundNames[i]))
				{
					return ci->sounds[i + MAX_CUSTOM_BASIC_SOUNDS + MAX_CUSTOM_COMBAT_SOUNDS + MAX_CUSTOM_EXTRA_SOUNDS +
						MAX_CUSTOM_JEDI_SOUNDS];
				}
			}
		}
		break;
	case CS_TRY_ALL:
	default:
		//no set specified, search all
		if (ci)
		{
			for (i = 0; i < MAX_CUSTOM_BASIC_SOUNDS && cg_customBasicSoundNames[i]; i++)
			{
				if (!Q_stricmp(sound_name, cg_customBasicSoundNames[i]))
				{
					return ci->sounds[i];
				}
			}
			for (i = 0; i < MAX_CUSTOM_COMBAT_SOUNDS && cg_customCombatSoundNames[i]; i++)
			{
				if (!Q_stricmp(sound_name, cg_customCombatSoundNames[i]))
				{
					return ci->sounds[i + MAX_CUSTOM_BASIC_SOUNDS];
				}
			}
			for (i = 0; i < MAX_CUSTOM_EXTRA_SOUNDS && cg_customExtraSoundNames[i]; i++)
			{
				if (!Q_stricmp(sound_name, cg_customExtraSoundNames[i]))
				{
					return ci->sounds[i + MAX_CUSTOM_BASIC_SOUNDS + MAX_CUSTOM_COMBAT_SOUNDS];
				}
			}
			for (i = 0; i < MAX_CUSTOM_JEDI_SOUNDS && cg_customJediSoundNames[i]; i++)
			{
				if (!Q_stricmp(sound_name, cg_customJediSoundNames[i]))
				{
					return ci->sounds[i + MAX_CUSTOM_BASIC_SOUNDS + MAX_CUSTOM_COMBAT_SOUNDS + MAX_CUSTOM_EXTRA_SOUNDS];
				}
			}
			for (i = 0; i < MAX_CUSTOM_CALLOUT_SOUNDS && cg_customCalloutSoundNames[i]; i++)
			{
				if (!Q_stricmp(sound_name, cg_customCalloutSoundNames[i]))
				{
					return ci->sounds[i + MAX_CUSTOM_BASIC_SOUNDS + MAX_CUSTOM_COMBAT_SOUNDS + MAX_CUSTOM_EXTRA_SOUNDS +
						MAX_CUSTOM_CALLOUT_SOUNDS];
				}
			}
		}
		break;
	}

#ifdef FINAL_BUILD
	CG_Printf("Unknown custom sound: %s", sound_name);
#else
	CG_Error("Unknown custom sound: %s", soundName);
#endif
	return 0;
}

qboolean CG_TryPlayCustomSound(vec3_t origin, const int entityNum, const soundChannel_t channel, const char* sound_name, const int custom_sound_set)
{
	const sfxHandle_t sound_index = CG_CustomSound(entityNum, sound_name, custom_sound_set);
	if (!sound_index)
	{
		return qfalse;
	}

	cgi_S_StartSound(origin, entityNum, channel, sound_index);
	return qtrue;
}

/*
======================
CG_NewClientinfo

  For player only, NPCs get them through NPC_stats and G_ModelIndex
======================
*/
void CG_NewClientinfo(const int clientNum)
{
	const char* configstring = CG_ConfigString(clientNum + CS_PLAYERS);

	if (!configstring[0])
	{
		return; // player just left
	}

	if (!g_entities[clientNum].client)
	{
		return;
	}
	clientInfo_t* ci = &g_entities[clientNum].client->clientInfo;

	// isolate the player's name
	const char* v = Info_ValueForKey(configstring, "n");
	Q_strncpyz(ci->name, v, sizeof ci->name);

	// handicap
	v = Info_ValueForKey(configstring, "hc");
	ci->handicap = atoi(v);

	// team
	v = Info_ValueForKey(configstring, "t");
	ci->team = static_cast<team_t>(atoi(v));

	// legsModel
	v = Info_ValueForKey(configstring, "legsModel");

	Q_strncpyz(g_entities[clientNum].client->renderInfo.legsModelName, v,
		sizeof g_entities[clientNum].client->renderInfo.legsModelName);

	// torsoModel
	v = Info_ValueForKey(configstring, "torsoModel");

	Q_strncpyz(g_entities[clientNum].client->renderInfo.torsoModelName, v,
		sizeof g_entities[clientNum].client->renderInfo.torsoModelName);

	// headModel
	v = Info_ValueForKey(configstring, "headModel");

	Q_strncpyz(g_entities[clientNum].client->renderInfo.headModelName, v,
		sizeof g_entities[clientNum].client->renderInfo.headModelName);

	// Check if NPC sounds are already registered
	if (ci->customBasicSoundDir && ci->customBasicSoundDir[0])
	{
		//Com_Printf(S_COLOR_YELLOW "Skipping SP sounds because NPC sounds are already registered.\n");
		ci->infoValid = qfalse;
		return;
	}
	// sounds
	v = Info_ValueForKey(configstring, "snd");

	// Always refresh the player sound set here.
	// After save/load, the clientInfo can survive while the underlying sound
	// handles are no longer valid, which causes out-of-range S_StartSound errors.
	if (ci->customBasicSoundDir && ci->customBasicSoundDir[0])
	{
		memset(ci->sounds, 0, sizeof ci->sounds);
	}
	else
	{
		ci->customBasicSoundDir = G_NewString(v);
	}

	//player uses only the basic custom and combat sound sets, not the extra or jedi
	CG_RegisterCustomSounds(ci,
		0, // int iSoundEntryBase,
		MAX_CUSTOM_BASIC_SOUNDS, // int iTableEntries,
		cg_customBasicSoundNames, // const char *ppsTable[],
		ci->customBasicSoundDir // const char *psDir
	);

	CG_RegisterCustomSounds(ci,
		MAX_CUSTOM_BASIC_SOUNDS + MAX_CUSTOM_COMBAT_SOUNDS + MAX_CUSTOM_EXTRA_SOUNDS +
		MAX_CUSTOM_JEDI_SOUNDS,
		MAX_CUSTOM_CALLOUT_SOUNDS,
		cg_customCalloutSoundNames,
		ci->customCalloutSoundDir
	);

	ci->infoValid = qfalse;
	// True View: the player's eye position for this model is set by CG_TrueViewCheckModel (cg_trueview.cpp)
	// from the True View camera code (this passed the empty model name of a new clientInfo_t: always 0)
}

/*
CG_RegisterNPCCustomSounds
*/
void CG_RegisterNPCCustomSounds(clientInfo_t* ci)
{
	// sounds

	if (ci->customBasicSoundDir && ci->customBasicSoundDir[0])
	{
		CG_RegisterCustomSounds(ci,
			0, // int iSoundEntryBase,
			MAX_CUSTOM_BASIC_SOUNDS, // int iTableEntries,
			cg_customBasicSoundNames, // const char *ppsTable[],
			ci->customBasicSoundDir // const char *psDir
		);
	}

	if (ci->customCombatSoundDir && ci->customCombatSoundDir[0])
	{
		CG_RegisterCustomSounds(ci,
			MAX_CUSTOM_BASIC_SOUNDS, // int iSoundEntryBase,
			MAX_CUSTOM_COMBAT_SOUNDS, // int iTableEntries,
			cg_customCombatSoundNames, // const char *ppsTable[],
			ci->customCombatSoundDir // const char *psDir
		);
	}

	if (ci->customExtraSoundDir && ci->customExtraSoundDir[0])
	{
		CG_RegisterCustomSounds(ci,
			MAX_CUSTOM_BASIC_SOUNDS + MAX_CUSTOM_COMBAT_SOUNDS, // int iSoundEntryBase,
			MAX_CUSTOM_EXTRA_SOUNDS, // int iTableEntries,
			cg_customExtraSoundNames, // const char *ppsTable[],
			ci->customExtraSoundDir // const char *psDir
		);
	}

	if (ci->customJediSoundDir && ci->customJediSoundDir[0])
	{
		CG_RegisterCustomSounds(ci,
			MAX_CUSTOM_BASIC_SOUNDS + MAX_CUSTOM_COMBAT_SOUNDS + MAX_CUSTOM_EXTRA_SOUNDS,
			// int iSoundEntryBase,
			MAX_CUSTOM_JEDI_SOUNDS, // int iTableEntries,
			cg_customJediSoundNames, // const char *ppsTable[],
			ci->customJediSoundDir // const char *psDir
		);
	}

	if (ci->customCalloutSoundDir && ci->customCalloutSoundDir[0])
	{
		CG_RegisterCustomSounds(ci,
			MAX_CUSTOM_BASIC_SOUNDS + MAX_CUSTOM_COMBAT_SOUNDS + MAX_CUSTOM_EXTRA_SOUNDS +
			MAX_CUSTOM_JEDI_SOUNDS,
			MAX_CUSTOM_CALLOUT_SOUNDS,
			cg_customCalloutSoundNames,
			ci->customCalloutSoundDir
		);
	}
}

/*
=============================================================================

PLAYER ANIMATION

=============================================================================
*/

qboolean ValidAnimFileIndex(const int index)
{
	if (index < 0 || index >= level.numKnownAnimFileSets)
	{
		Com_Printf(S_COLOR_RED "Bad animFileIndex: %d\n", index);
		return qfalse;
	}

	return qtrue;
}

/*
======================
CG_ClearAnimEvtCache

resets all the eventcache so that a vid restart will recache them
======================
*/
void CG_ClearAnimEvtCache()
{
	for (int i = 0; i < level.numKnownAnimFileSets; i++)
	{
		//	level.knownAnimFileSets[i].eventsParsed = qfalse;
	}
}

/*
===============
CG_SetLerpFrameAnimation
===============
*/
static void CG_SetLerpFrameAnimation(clientInfo_t* ci, lerpFrame_t* lf, int new_animation)
{
	if (new_animation < 0 || new_animation >= MAX_ANIMATIONS)
	{
#ifdef FINAL_BUILD
		new_animation = 0;
#else
		CG_Error("Bad animation number: %i for %s", new_animation, ci->name);
#endif
	}

	lf->animationNumber = new_animation;

	if (!ValidAnimFileIndex(ci->animFileIndex))
	{
#ifdef FINAL_BUILD
		ci->animFileIndex = 0;
#else
		CG_Error("Bad animFileIndex: %i for %s", ci->animFileIndex, ci->name);
#endif
	}

	animation_t* anim = &level.knownAnimFileSets[ci->animFileIndex].animations[new_animation];

	lf->animation = anim;

	int frame_time = abs(anim->frameLerp);
	if (frame_time <= 0)
	{
		frame_time = 100;
	}

	lf->animationTime = lf->frameTime + frame_time;
}

/*
==========================
CG_RunLerpFrame

Advances a lerpFrame_t based on current time, animation data,
and animation switching rules. Behaviour preserved exactly.
==========================
*/
static qboolean CG_RunLerpFrame(clientInfo_t* ci, lerpFrame_t* lf, const int new_animation, const int entNum)
{
	qboolean newFrame = qfalse;

	// If animation changed or uninitialized, reset lerp state
	if ((new_animation != lf->animationNumber) || (lf->animation == NULL))
	{
		CG_SetLerpFrameAnimation(ci, lf, new_animation);
	}

	// SAFETY CHECK: animation pointer must be valid
	if (lf->animation == NULL)
	{
		gi.Printf("^1CG_RunLerpFrame: NULL animation for ent %d anim %d\n",
			entNum, new_animation);

		lf->backlerp = 0.0f;
		return qfalse;
	}

	const animation_t* anim = lf->animation;

	// Guard against invalid numFrames
	if (anim->numFrames <= 0)
	{
		gi.Printf("^1CG_RunLerpFrame: anim %d has numFrames <= 0 for ent %d\n",
			lf->animationNumber, entNum);
		lf->backlerp = 0.0f;
		return qfalse;
	}

	if (cg.time >= lf->frameTime)
	{
		lf->oldFrame = lf->frame;
		lf->oldFrameTime = lf->frameTime;

		int anim_frame_time = abs(anim->frameLerp);
		if (anim_frame_time <= 0)
		{
			anim_frame_time = 100;
		}

		// Special case: speed up weapon raise/drop for player entity
		if (entNum == 0)
		{
			if (lf->animationNumber == TORSO_DROPWEAP1 ||
				lf->animationNumber == TORSO_RAISEWEAP1)
			{
				anim_frame_time = 50;
			}
		}

		if (cg.time < lf->animationTime)
		{
			lf->frameTime = lf->animationTime;
		}
		else
		{
			lf->frameTime = lf->oldFrameTime + anim_frame_time;
		}

		int f = (lf->frameTime - lf->animationTime) / anim_frame_time;

		if (f >= anim->numFrames)
		{
			f -= anim->numFrames;

			int loopFrames = anim->loopFrames;

			if (loopFrames != -1)
			{
				if (loopFrames < 0)
				{
					loopFrames = 0;
				}
				else if (loopFrames > anim->numFrames)
				{
					loopFrames = anim->numFrames;
				}

				const int nonLoop = anim->numFrames - loopFrames;

				if (nonLoop == 0)
				{
					f %= anim->numFrames;
				}
				else
				{
					f %= nonLoop;
				}

				f += loopFrames;
			}
			else
			{
				f = anim->numFrames - 1;
				if (f < 0)
				{
					f = 0;
				}

				lf->frameTime = cg.time;
			}
		}

		if (anim->frameLerp < 0)
		{
			lf->frame = anim->firstFrame + (anim->numFrames - 1 - f);
		}
		else
		{
			lf->frame = anim->firstFrame + f;
		}

		if (cg.time > lf->frameTime)
		{
			lf->frameTime = cg.time;
		}

		newFrame = qtrue;
	}

	if (lf->frameTime > cg.time + 200)
	{
		lf->frameTime = cg.time;
	}

	if (lf->oldFrameTime > cg.time)
	{
		lf->oldFrameTime = cg.time;
	}

	if (lf->frameTime == lf->oldFrameTime)
	{
		lf->backlerp = 0.0f;
	}
	else
	{
		const float numerator = static_cast<float>(cg.time - lf->oldFrameTime);
		const float denominator = static_cast<float>(lf->frameTime - lf->oldFrameTime);
		lf->backlerp = 1.0f - (numerator / denominator);
	}

	return newFrame;
}

/*
===============
CG_ClearLerpFrame
===============
*/
static void CG_ClearLerpFrame(clientInfo_t* ci, lerpFrame_t* lf, const int animation_number)
{
	lf->frameTime = lf->oldFrameTime = cg.time;
	CG_SetLerpFrameAnimation(ci, lf, animation_number);
	if (lf->animation->frameLerp < 0)
	{
		//Plays backwards
		lf->oldFrame = lf->frame = lf->animation->firstFrame + lf->animation->numFrames;
	}
	else
	{
		lf->oldFrame = lf->frame = lf->animation->firstFrame;
	}
}

/*
===============
CG_PlayerAnimation
===============
*/
extern qboolean G_ControlledByPlayer(const gentity_t* self);

static void CG_PlayerAnimation(centity_t* cent, int* legs_old, int* legs, float* legs_back_lerp, int* torso_old,
	int* torso, float* torso_back_lerp)
{
	int legs_turn_anim = -1;
	qboolean new_legs_frame = qfalse;

	clientInfo_t* ci = &cent->gent->client->clientInfo;
	//Changed this from cent->currentState.legsAnim to cent->gent->client->ps.legsAnim because it was screwing up our timers when we've just changed anims while turning
	const int legs_anim = cent->gent->client->ps.legsAnim;

	// do the shuffle turn frames locally (MAN this is an Fugly-ass hack!)

	if (cent->pe.legs.yawing)
	{
		legs_turn_anim = PM_GetTurnAnim(cent->gent, legs_anim);
	}

	if (legs_turn_anim != -1)
	{
		new_legs_frame = CG_RunLerpFrame(ci, &cent->pe.legs, legs_turn_anim, cent->gent->s.number);
	}
	else
	{
		new_legs_frame = CG_RunLerpFrame(ci, &cent->pe.legs, legs_anim, cent->gent->s.number);
	}

	*legs_old = cent->pe.legs.oldFrame;
	*legs = cent->pe.legs.frame;
	*legs_back_lerp = cent->pe.legs.backlerp;

	if (new_legs_frame)
	{
		if (ValidAnimFileIndex(ci->animFileIndex))
		{
			CG_PlayerAnimEvents(ci->animFileIndex, qfalse, cent->pe.legs.frame, cent->pe.legs.frame,
				cent->currentState.number);
		}
	}

	const qboolean new_torso_frame = CG_RunLerpFrame(ci, &cent->pe.torso, cent->gent->client->ps.torsoAnim,
		cent->gent->s.number);

	*torso_old = cent->pe.torso.oldFrame;
	*torso = cent->pe.torso.frame;
	*torso_back_lerp = cent->pe.torso.backlerp;

	if (new_torso_frame)
	{
		if (ValidAnimFileIndex(ci->animFileIndex))
		{
			CG_PlayerAnimEvents(ci->animFileIndex, qtrue, cent->pe.torso.frame, cent->pe.torso.frame,
				cent->currentState.number);
		}
	}
}

extern int PM_LegsAnimForFrame(gentity_t* ent, int legs_frame);
extern int PM_TorsoAnimForFrame(gentity_t* ent, int torso_frame);

// A Darksaber (saberType SABER_CUSTOMSFX) or a sword (SABER_SITH_SWORD) makes no saber swing sound: the saber moves'
// "sound/weapons/saber/lowswing%d" animevents (animevents.cfg) play silent with it, the moves themselves as before.
static qboolean CG_NoSaberSwingSounds(const centity_t* cent)
{
	if (!cent->gent || !cent->gent->client || cent->gent->client->ps.weapon != WP_SABER)
	{
		return qfalse;
	}
	const int type = cent->gent->client->ps.saber[0].type;
	return type == SABER_CUSTOMSFX || type == SABER_SITH_SWORD ? qtrue : qfalse;
}

static void CG_PlayerAnimEventDo(centity_t* cent, animevent_t* anim_event)
{
	//FIXME: pass in event, switch off the type
	if (cent == nullptr || anim_event == nullptr)
	{
		return;
	}

	soundChannel_t channel = CHAN_AUTO;
	switch (anim_event->eventType)
	{
	case AEV_SOUNDCHAN:
		channel = static_cast<soundChannel_t>(anim_event->eventData[AED_SOUNDCHANNEL]);
		[[fallthrough]];
	case AEV_SOUND:
		// are there variations on the sound?
	{
		const int holdSnd = anim_event->eventData[AED_SOUNDINDEX_START + Q_irand(
			0, anim_event->eventData[AED_SOUND_NUMRANDOMSNDS])];
		if (holdSnd > 0)
		{
			if (CG_NoSaberSwingSounds(cent) && strstr(CG_ConfigString(CS_SOUNDS + holdSnd), "saber/lowswing"))
			{
				break; // (no swing sound with a Darksaber / sword)
			}
			if (cgs.sound_precache[holdSnd])
			{
				cgi_S_StartSound(nullptr, cent->currentState.clientNum, channel, cgs.sound_precache[holdSnd]);
			}
			else
			{
				//try a custom sound
				const char* s = CG_ConfigString(CS_SOUNDS + holdSnd);
				CG_TryPlayCustomSound(nullptr, cent->currentState.clientNum, channel, va("%s.wav", s), CS_TRY_ALL);
			}
		}
	}
	break;
	case AEV_SABER_SWING:
		if (cent->gent)
		{
			//cheat over to game side and play sound from there...
			WP_SaberSwingSound(cent->gent, anim_event->eventData[AED_SABER_SWING_saber_num],
				static_cast<swingType_t>(anim_event->eventData[AED_SABER_SWING_TYPE]));
		}
		break;
	case AEV_SABER_SPIN:
		if (cent->gent
			&& cent->gent->client)
		{
			const saberInfo_t* saber = &cent->gent->client->ps.saber[anim_event->eventData[AED_SABER_SPIN_saber_num]];
			if (saber)
			{
				int spin_sound = 0;
				if (saber->spinSound
					&& cgs.sound_precache[saber->spinSound])
				{
					//use override
					spin_sound = cgs.sound_precache[saber->spinSound];
				}
				else
				{
					switch (anim_event->eventData[AED_SABER_SPIN_TYPE])
					{
					case 0: //saberspinoff
						spin_sound = cgi_S_RegisterSound("sound/weapons/saber/saberspinoff.wav");
						break;
					case 1: //saberspin
						spin_sound = cgi_S_RegisterSound("sound/weapons/saber/saberspin.wav");
						break;
					case 2: //saberspin1
						spin_sound = cgi_S_RegisterSound("sound/weapons/saber/saberspin1.wav");
						break;
					case 3: //saberspin2
						spin_sound = cgi_S_RegisterSound("sound/weapons/saber/saberspin2.wav");
						break;
					case 4: //saberspin3
						spin_sound = cgi_S_RegisterSound("sound/weapons/saber/saberspin3.wav");
						break;
					default: //random saberspin1-3
						spin_sound = cgi_S_RegisterSound(va("sound/weapons/saber/saberspin%d.wav", Q_irand(1, 3)));
						break;
					}
				}
				if (spin_sound)
				{
					cgi_S_StartSound(nullptr, cent->currentState.clientNum, CHAN_AUTO, spin_sound);
				}
			}
		}
		break;
	case AEV_FOOTSTEP:
		CG_PlayerFootsteps(cent, static_cast<footstepType_t>(anim_event->eventData[AED_FOOTSTEP_TYPE]));
		break;
	case AEV_EFFECT:
		if (anim_event->eventData[AED_EFFECTINDEX] == -1)
		{
			//invalid effect
			if (anim_event->stringData != nullptr
				&& anim_event->stringData[0])
			{
				//some sort of hard-coded effect
				if (Q_stricmp("push_l", anim_event->stringData) == 0)
				{
					cgi_S_StartSound(cent->lerpOrigin, cent->currentState.clientNum, CHAN_AUTO,
						cgi_S_RegisterSound("sound/weapons/force/push.mp3"));
					cgi_S_StartSound(cent->lerpOrigin, cent->currentState.clientNum, CHAN_AUTO,
						cgi_S_RegisterSound("sound/weapons/force/pushlow.mp3"));
					cgi_S_StartSound(cent->lerpOrigin, cent->currentState.clientNum, CHAN_AUTO,
						cgi_S_RegisterSound("sound/weapons/force/pushhard.mp3"));
					cgi_S_StartSound(cent->lerpOrigin, cent->currentState.clientNum, CHAN_AUTO,
						cgi_S_RegisterSound("sound/weapons/force/pushyoda.mp3"));
					cgi_S_StartSound(cent->lerpOrigin, cent->currentState.clientNum, CHAN_AUTO,
						cgi_S_RegisterSound("sound/weapons/force/repulsepush.wav"));
					cent->gent->client->ps.powerups[PW_FORCE_PUSH] = cg.time + anim_event->eventData[
						AED_EFFECT_PROBABILITY];
					//AED_EFFECT_PROBABILITY in this case is the number of ms for the effect to last
					cent->gent->client->pushEffectFadeTime = 0;
				}
				else if (Q_stricmp("push_r", anim_event->stringData) == 0)
				{
					cgi_S_StartSound(cent->lerpOrigin, cent->currentState.clientNum, CHAN_AUTO,
						cgi_S_RegisterSound("sound/weapons/force/push.mp3"));
					cgi_S_StartSound(cent->lerpOrigin, cent->currentState.clientNum, CHAN_AUTO,
						cgi_S_RegisterSound("sound/weapons/force/pushlow.mp3"));
					cgi_S_StartSound(cent->lerpOrigin, cent->currentState.clientNum, CHAN_AUTO,
						cgi_S_RegisterSound("sound/weapons/force/pushhard.mp3"));
					cgi_S_StartSound(cent->lerpOrigin, cent->currentState.clientNum, CHAN_AUTO,
						cgi_S_RegisterSound("sound/weapons/force/pushyoda.mp3"));
					cgi_S_StartSound(cent->lerpOrigin, cent->currentState.clientNum, CHAN_AUTO,
						cgi_S_RegisterSound("sound/weapons/force/repulsepush.wav"));
					cent->gent->client->ps.powerups[PW_FORCE_PUSH_RHAND] = cg.time + anim_event->eventData[
						AED_EFFECT_PROBABILITY];
					//AED_EFFECT_PROBABILITY in this case is the number of ms for the effect to last
					cent->gent->client->pushEffectFadeTime = 0;
				}
				else if (Q_stricmp("scepter_beam", anim_event->stringData) == 0)
				{
					int modelIndex = cent->gent->weaponModel[1];
					if (modelIndex <= 0)
					{
						modelIndex = cent->gent->cinematicModel;
					}
					if (modelIndex > 0)
					{
						//we have a cinematic model
						const int boltIndex = gi.G2API_AddBolt(&cent->gent->ghoul2[modelIndex], "*flash");
						if (boltIndex > -1)
						{
							//cinematic model has a flash bolt
							CG_PlayEffectBolted("scepter/beam.efx", modelIndex, boltIndex,
								cent->currentState.clientNum,
								cent->lerpOrigin, anim_event->eventData[AED_EFFECT_PROBABILITY], qtrue);
						}
					}
				}
				//FIXME: add more
			}
		}
		else
		{
			//add bolt, play effect
			// The bolt is looked up on THIS entity's model each time. It was looked up once and stored in the animevent, which is
			// shared by every model using the same animation file, so other models got the first model's bolt index
			// (md_ga_jedi SBDs: "G2API_AttachEnt: invalid toBoltIndex 10 ... (num bolts 10)", or the effect on a wrong bolt).
			int model_index = anim_event->eventData[AED_MODELINDEX];
			int bolt_index = anim_event->eventData[AED_BOLTINDEX];
			if (anim_event->stringData != nullptr && cent && cent->gent && cent->gent->ghoul2.size())
			{
				//have a bolt name we want to use
				model_index = cent->gent->playerModel;
				if ((Q_stricmpn("*blade", anim_event->stringData, 6) == 0
					|| Q_stricmp("*flash", anim_event->stringData) == 0)
					&& cent->gent->weaponModel[0] > 0)
				{
					//must be a weapon, try weapon 0?
					bolt_index = gi.G2API_AddBolt(
						&cent->gent->ghoul2[cent->gent->weaponModel[0]], anim_event->stringData);
					if (bolt_index != -1)
					{
						//found it!
						model_index = cent->gent->weaponModel[0];
					}
					else
					{
						//hmm, just try on the player model, then?
						bolt_index = gi.G2API_AddBolt(
							&cent->gent->ghoul2[cent->gent->playerModel], anim_event->stringData);
					}
				}
				else
				{
					bolt_index = gi.G2API_AddBolt(
						&cent->gent->ghoul2[cent->gent->playerModel], anim_event->stringData);
				}
			}
			if (bolt_index != -1)
			{
				//have a bolt we want to play the effect on
				CG_PlayEffectIDBolted(anim_event->eventData[AED_EFFECTINDEX],
					model_index,
					bolt_index,
					cent->currentState.clientNum,
					cent->lerpOrigin);
			}
			else
			{
				//play at origin?  FIXME: maybe allow a fwd/rt/up offset?
				constexpr vec3_t up = { 0, 0, 1 };
				CG_PlayEffectID(anim_event->eventData[AED_EFFECTINDEX], cent->lerpOrigin, up);
			}
		}
		break;
	case AEV_FIRE:
		//add fire event
		if (anim_event->eventData[AED_FIRE_ALT])
		{
			G_AddEvent(cent->gent, EV_ALTFIRE, 0);
		}
		else
		{
			G_AddEvent(cent->gent, EV_FIRE_WEAPON, 0);
		}
		break;
	case AEV_MOVE:
		//make him jump
		if (cent && cent->gent && cent->gent->client)
		{
			if (cent->gent->client->ps.groundEntityNum != ENTITYNUM_NONE)
			{
				//on something
				vec3_t fwd = {}, rt = {}, up = {};
				const vec3_t angles = { 0, cent->gent->client->ps.viewangles[YAW], 0 };
				AngleVectors(angles, fwd, rt, up);
				//FIXME: set or add to velocity?
				VectorScale(fwd, anim_event->eventData[AED_MOVE_FWD], cent->gent->client->ps.velocity);
				VectorMA(cent->gent->client->ps.velocity, anim_event->eventData[AED_MOVE_RT], rt,
					cent->gent->client->ps.velocity);
				VectorMA(cent->gent->client->ps.velocity, anim_event->eventData[AED_MOVE_UP], up,
					cent->gent->client->ps.velocity);

				if (anim_event->eventData[AED_MOVE_UP] > 0)
				{
					//a jump
					cent->gent->client->ps.pm_flags |= PMF_JUMPING;

					G_AddEvent(cent->gent, EV_JUMP, 0);
				}
			}
		}
		break;
	default:;
	}
}

static void CG_PlayerAnimEvents(const int animFileIndex, const qboolean torso, const int old_frame, const int frame,
	const int entNum)
{
	int first_frame = 0, last_frame = 0;
	qboolean do_event = qfalse, in_same_anim = qfalse, loop_anim = qfalse, anim_backward = qfalse;
	animevent_t* anim_events = nullptr;
	int glaIndex = -1;

	if (g_entities[entNum].ghoul2.size())
	{
		glaIndex = gi.G2API_GetAnimIndex(&g_entities[entNum].ghoul2[0]) ? 1 : 0; // offset -> GLA slot (item 355)
	}

	if (torso)
	{
		anim_events = level.knownAnimFileSets[animFileIndex].torsoAnimEvents;
	}
	else
	{
		anim_events = level.knownAnimFileSets[animFileIndex].legsAnimEvents;
	}
	if (abs(old_frame - frame) > 1)
	{
		//given a range, see if keyFrame falls in that range
		int old_anim = 0, anim = 0;
		if (torso)
		{
			//more precise, slower
			old_anim = PM_TorsoAnimForFrame(&g_entities[entNum], old_frame);
			anim = PM_TorsoAnimForFrame(&g_entities[entNum], frame);
		}
		else
		{
			//more precise, slower
			old_anim = PM_LegsAnimForFrame(&g_entities[entNum], old_frame);
			anim = PM_LegsAnimForFrame(&g_entities[entNum], frame);
		}

		if (anim < 0 || anim != old_anim)
		{
			//not in same anim
			in_same_anim = qfalse;
			//FIXME: we *could* see if the oldFrame was *just about* to play the keyframed sound...
		}
		else
		{
			//still in same anim, check for looping anim
			in_same_anim = qtrue;
			const animation_t* animation = &level.knownAnimFileSets[animFileIndex].animations[anim];
			anim_backward = static_cast<qboolean>(animation->frameLerp < 0);
			if (animation->loopFrames != -1)
			{
				//a looping anim!
				loop_anim = qtrue;
				first_frame = animation->firstFrame;
				last_frame = animation->firstFrame + animation->numFrames;
			}
		}
	}

	const hstring my_model = g_entities[entNum].NPC_type; //apparently NPC_type is always the same as the model name???

	// Check for anim event
	for (int i = 0; i < MAX_ANIM_EVENTS; ++i)
	{
		if (anim_events[i].eventType == AEV_NONE) // No event, end of list
		{
			break;
		}

		if (glaIndex != -1 && anim_events[i].glaIndex != glaIndex)
		{
			continue;
		}

		qboolean match = qfalse;
		if (anim_events[i].modelOnly == 0 || anim_events[i].modelOnly == my_model.handle())
		{
			if (anim_events[i].keyFrame == frame)
			{
				//exact match
				match = qtrue;
			}
			else if (abs(old_frame - frame) > 1) //&& cg_reliableAnimEvents.integer )
			{
				//given a range, see if keyFrame falls in that range
				if (in_same_anim)
				{
					//if changed anims altogether, sorry, the sound is lost
					if (abs(old_frame - anim_events[i].keyFrame) <= 3
						|| abs(frame - anim_events[i].keyFrame) <= 3)
					{
						//must be at least close to the keyframe
						if (anim_backward)
						{
							//animation plays backwards
							if (old_frame > anim_events[i].keyFrame && frame < anim_events[i].keyFrame)
							{
								//old to new passed through keyframe
								match = qtrue;
							}
							else if (loop_anim)
							{
								//hmm, didn't pass through it linearally, see if we looped
								if (anim_events[i].keyFrame >= first_frame && anim_events[i].keyFrame < last_frame)
								{
									//keyframe is in this anim
									if (old_frame > anim_events[i].keyFrame
										&& frame > old_frame)
									{
										//old to new passed through keyframe
										match = qtrue;
									}
								}
							}
						}
						else
						{
							//anim plays forwards
							if (old_frame < anim_events[i].keyFrame && frame > anim_events[i].keyFrame)
							{
								//old to new passed through keyframe
								match = qtrue;
							}
							else if (loop_anim)
							{
								//hmm, didn't pass through it linearally, see if we looped
								if (anim_events[i].keyFrame >= first_frame && anim_events[i].keyFrame < last_frame)
								{
									//keyframe is in this anim
									if (old_frame < anim_events[i].keyFrame
										&& frame < old_frame)
									{
										//old to new passed through keyframe
										match = qtrue;
									}
								}
							}
						}
					}
				}
			}
			if (match)
			{
				switch (anim_events[i].eventType)
				{
				case AEV_SOUNDCHAN:
				case AEV_SOUND:
					// Determine probability of playing sound
					if (!anim_events[i].eventData[AED_SOUND_PROBABILITY]) // 100%
					{
						do_event = qtrue;
					}
					else if (anim_events[i].eventData[AED_SOUND_PROBABILITY] > Q_irand(0, 99))
					{
						do_event = qtrue;
					}
					break;
				case AEV_SABER_SWING:
					// Determine probability of playing sound
					if (!anim_events[i].eventData[AED_SABER_SWING_PROBABILITY]) // 100%
					{
						do_event = qtrue;
					}
					else if (anim_events[i].eventData[AED_SABER_SWING_PROBABILITY] > Q_irand(0, 99))
					{
						do_event = qtrue;
					}
					break;
				case AEV_SABER_SPIN:
					// Determine probability of playing sound
					if (!anim_events[i].eventData[AED_SABER_SPIN_PROBABILITY]) // 100%
					{
						do_event = qtrue;
					}
					else if (anim_events[i].eventData[AED_SABER_SPIN_PROBABILITY] > Q_irand(0, 99))
					{
						do_event = qtrue;
					}
					break;
				case AEV_FOOTSTEP:
					// Determine probability of playing sound
					//Com_Printf( "Footstep event on frame %d, even should be on frame %d, off by %d\n", frame, animEvents[i].keyFrame, frame-animEvents[i].keyFrame );
					if (!anim_events[i].eventData[AED_FOOTSTEP_PROBABILITY]) // 100%
					{
						do_event = qtrue;
					}
					else if (anim_events[i].eventData[AED_FOOTSTEP_PROBABILITY] > Q_irand(0, 99))
					{
						do_event = qtrue;
					}
					break;
				case AEV_EFFECT:
					// Determine probability of playing sound
					if (!anim_events[i].eventData[AED_EFFECT_PROBABILITY]) // 100%
					{
						do_event = qtrue;
					}
					else if (anim_events[i].eventData[AED_EFFECT_PROBABILITY] > Q_irand(0, 99))
					{
						do_event = qtrue;
					}
					break;
				case AEV_FIRE:
					// Determine probability of playing sound
					if (!anim_events[i].eventData[AED_FIRE_PROBABILITY]) // 100%
					{
						do_event = qtrue;
					}
					else if (anim_events[i].eventData[AED_FIRE_PROBABILITY] > Q_irand(0, 99))
					{
						do_event = qtrue;
					}
					break;
				case AEV_MOVE:
					do_event = qtrue;
					break;
				default:
					//doEvent = qfalse;//implicit
					break;
				}
				// do event
				if (do_event)
				{
					CG_PlayerAnimEventDo(&cg_entities[entNum], &anim_events[i]);
				}
			} // end if event matches
		} // end if model matches
	} // end for
}

static void CGG2_AnimEvents(centity_t* cent)
{
	if (!cent || !cent->gent || !cent->gent->client)
	{
		return;
	}
	if (!cent->gent->ghoul2.size())
	{
		//sorry, ghoul2 models only
		return;
	}
	assert(cent->gent->playerModel >= 0 && cent->gent->playerModel < cent->gent->ghoul2.size());
	if (ValidAnimFileIndex(cent->gent->client->clientInfo.animFileIndex))
	{
		int junk = 0, cur_frame = 0;
		float currentFrame = 0, animSpeed = 0.0f;

		if (cent->gent->rootBone >= 0 && gi.G2API_GetBoneAnimIndex(&cent->gent->ghoul2[cent->gent->playerModel],
			cent->gent->rootBone, cg.time, &currentFrame, &junk,
			&junk, &junk, &animSpeed, cgs.model_draw))
		{
			// the above may have failed, not sure what to do about it, current frame will be zero in that case
			cur_frame = floor(currentFrame);
		}
		if (cur_frame != cent->gent->client->renderInfo.legsFrame)
		{
			CG_PlayerAnimEvents(cent->gent->client->clientInfo.animFileIndex, qfalse,
				cent->gent->client->renderInfo.legsFrame, cur_frame, cent->currentState.clientNum);
		}
		cent->gent->client->renderInfo.legsFrame = cur_frame;
		cent->pe.legs.frame = cur_frame;

		if (cent->gent->lowerLumbarBone >= 0 && gi.G2API_GetBoneAnimIndex(
			&cent->gent->ghoul2[cent->gent->playerModel], cent->gent->lowerLumbarBone, cg.time, &currentFrame, &junk,
			&junk, &junk, &animSpeed, cgs.model_draw))
		{
			cur_frame = floor(currentFrame);
		}
		if (cur_frame != cent->gent->client->renderInfo.torsoFrame)
		{
			CG_PlayerAnimEvents(cent->gent->client->clientInfo.animFileIndex, qtrue,
				cent->gent->client->renderInfo.torsoFrame, cur_frame, cent->currentState.clientNum);
		}
		cent->gent->client->renderInfo.torsoFrame = cur_frame;
		cent->pe.torso.frame = cur_frame;
	}
}

/*
=============================================================================

PLAYER ANGLES

=============================================================================
*/

/*
==================
CG_UpdateAngleClamp
Turn curAngle toward destAngle at angleSpeed, but stay within clampMin and Max
==================
*/
static void CG_UpdateAngleClamp(const float dest_angle, const float clamp_min, const float clamp_max,
	const float angle_speed, float* cur_angle, const float normal_angle)
{
	float move = 0.0f;

	float swing = AngleSubtract(dest_angle, *cur_angle);

	if (swing == 0)
	{
		//Don't have to turn
		return;
	}

	// modify the angleSpeed depending on the delta
	// so it doesn't seem so linear
	float scale = 0.0f;
	if (swing > 0)
	{
		if (swing < clamp_max * 0.25)
		{
			//Pretty small way to go
			scale = 0.25;
		}
		else if (swing > clamp_max * 2.0)
		{
			//Way out of our range
			scale = 2.0;
		}
		else
		{
			//Scale it smoothly
			scale = swing / clamp_max;
		}
	}
	else // if (swing < 0)
	{
		if (swing > clamp_min * 0.25)
		{
			//Pretty small way to go
			scale = 0.5;
		}
		else if (swing < clamp_min * 2.0)
		{
			//Way out of our range
			scale = 2.0;
		}
		else
		{
			//Scale it smoothly
			scale = swing / clamp_min;
		}
	}

	const float actual_speed = scale * angle_speed;
	// swing towards the destination angle
	if (swing >= 0)
	{
		move = cg.frametime * actual_speed;
		if (move >= swing)
		{
			//our turnspeed is so fast, no need to swing, just match
			*cur_angle = dest_angle;
		}
		else
		{
			*cur_angle = AngleNormalize360(*cur_angle + move);
		}
	}
	else if (swing < 0)
	{
		move = cg.frametime * -actual_speed;
		if (move <= swing)
		{
			//our turnspeed is so fast, no need to swing, just match
			*cur_angle = dest_angle;
		}
		else
		{
			*cur_angle = AngleNormalize180(*cur_angle + move);
		}
	}

	swing = AngleSubtract(*cur_angle, normal_angle);

	// clamp to no more than normalAngle + tolerance
	if (swing > clamp_max)
	{
		*cur_angle = AngleNormalize180(normal_angle + clamp_max);
	}
	else if (swing < clamp_min)
	{
		*cur_angle = AngleNormalize180(normal_angle + clamp_min);
	}
}

/*
==================
CG_SwingAngles

  If the body is not locked OR if the upper part is trying to swing beyond it's
	range, turn the lower body part to catch up.

  Parms:	desired angle,		(Our eventual goal angle
			min swing tolerance,(Lower angle value threshold at which to start turning)
			max swing tolerance,(Upper angle value threshold at which to start turning)
			min clamp tolerance,(Lower angle value threshold to clamp output angle to)
			max clamp tolerance,(Upper angle value threshold to clamp output angle to)
			angle speed,		(How fast to turn)
			current angle,		(Current angle to modify)
			locked mode			(Don't turn unless you exceed the swing/clamp tolerance)
==================
*/
static void CG_SwingAngles(const float dest_angle,
	const float swing_tol_min, const float swing_tol_max,
	const float clamp_min, const float clamp_max,
	const float angle_speed, float* cur_angle,
	qboolean* turning)
{
	float move = 0.0f;

	const float swing = AngleSubtract(dest_angle, *cur_angle);

	if (swing == 0)
	{
		//Don't have to turn
		*turning = qfalse;
	}
	else
	{
		*turning = qtrue;
	}

	//If we're not turning, then we're done
	if (*turning == qfalse)
		return;

	// modify the angleSpeed depending on the delta
	// so it doesn't seem so linear
	float scale = fabs(swing);

	if (swing > 0)
	{
		if (clamp_max <= 0)
		{
			*cur_angle = dest_angle;
			return;
		}

		if (swing < swing_tol_max * 0.5)
		{
			//Pretty small way to go
			scale = 0.5;
		}
		else if (scale < swing_tol_max)
		{
			//More than halfway to go
			scale = 1.0;
		}
		else
		{
			//Way out of our range
			scale = 2.0;
		}
	}
	else // if (swing < 0)
	{
		if (clamp_min >= 0)
		{
			*cur_angle = dest_angle;
			return;
		}

		if (swing > swing_tol_min * 0.5)
		{
			//Pretty small way to go
			scale = 0.5;
		}
		else if (scale > swing_tol_min)
		{
			//More than halfway to go
			scale = 1.0;
		}
		else
		{
			//Way out of our range
			scale = 2.0;
		}
	}

	// swing towards the destination angle
	if (swing >= 0)
	{
		move = cg.frametime * scale * angle_speed;
		if (move >= swing)
		{
			//our turnspeed is so fast, no need to swing, just match
			move = swing;
		}
		*cur_angle = AngleNormalize360(*cur_angle + move);
	}
	else if (swing < 0)
	{
		move = cg.frametime * scale * -angle_speed;
		if (move <= swing)
		{
			//our turnspeed is so fast, no need to swing, just match
			move = swing;
		}
		*cur_angle = AngleNormalize360(*cur_angle + move);
	}

	// clamp to no more than tolerance
	if (swing > clamp_max)
	{
		*cur_angle = AngleNormalize360(dest_angle - (clamp_max - 1));
	}
	else if (swing < clamp_min)
	{
		*cur_angle = AngleNormalize360(dest_angle + (-clamp_min - 1));
	}
}

/*
=================
CG_AddPainTwitch
=================
*/
constexpr auto PAIN_TWITCH_TIME = 200;

static void CG_AddPainTwitch(const int pain_time, const int pain_direction, const int currentTime, vec3_t torso_angles)
{
	const int t = currentTime - pain_time;
	if (t >= PAIN_TWITCH_TIME)
	{
		return;
	}

	const float f = 1.0 - static_cast<float>(t) / PAIN_TWITCH_TIME;

	if (pain_direction)
	{
		torso_angles[ROLL] += 20 * f;
	}
	else
	{
		torso_angles[ROLL] -= 20 * f;
	}
}

/*
===============
CG_BreathPuffs
===============
Description: Makes the player appear to have breath puffs (from the cold).
Added 11/06/02 by Aurelio Reis.
*/
extern vmCvar_t cg_drawBreath;

// SJE 2026-12-03: Boba Fett / Mandalorian jetpack flight (MT_FLYSWIM): the jet flames at the model's *jet1 / *jet2 and
// the jet hover loop every frame while flying, hovering too, as MP's CG_Player (cg_players.c: mBobaJet + jethover).
// Boba_FlyStart's one looping bolted effect could be gone while he hovered, and the loop sound was cleared every frame.
// The flames come out of the nozzles straight down the body (boba/jet blows opposite to the direction it is given) (SP's bolt axes are not MP's: MP's NEGATIVE_X - 13.5 put
// them out of his side)
static void CG_JetpackFlames(const centity_t* cent, vec3_t angles, vec3_t origin)
{
	static int jet_fx = 0;
	static sfxHandle_t jet_sound = 0;
	const gentity_t* gent = cent->gent;

	if (!gent || !gent->client || gent->health <= 0 || gent->client->ps.pm_type == PM_DEAD
		|| gent->client->NPC_class != CLASS_BOBAFETT && gent->client->NPC_class != CLASS_MANDO
		|| gent->client->moveType != MT_FLYSWIM
		|| gent->playerModel < 0 || gent->ghoul2.size() <= gent->playerModel)
	{
		return;
	}
	if (!jet_fx)
	{
		jet_fx = theFxScheduler.RegisterEffect("boba/jet");
		jet_sound = cgi_S_RegisterSound("sound/chars/boba/jethover.wav");
	}

	vec3_t body_up = {};
	AngleVectors(angles, nullptr, nullptr, body_up);

	for (int n = 0; n < 2; n++)
	{
		const int bolt = gi.G2API_AddBolt(&cent->gent->ghoul2[gent->playerModel], n ? "*jet2" : "*jet1");
		if (bolt == -1)
		{
			continue;
		}
		mdxaBone_t bolt_matrix = {};
		vec3_t flame_pos = {}, flame_dir = {};
		gi.G2API_GetBoltMatrix(cent->gent->ghoul2, gent->playerModel, bolt, &bolt_matrix, angles, origin, cg.time,
			cgs.model_draw, cent->currentState.modelScale);
		gi.G2API_GiveMeVectorFromMatrix(bolt_matrix, ORIGIN, flame_pos);
		VectorCopy(body_up, flame_dir); // the effect blows out against its direction: up = flames down out of the nozzle
		theFxScheduler.PlayEffect(jet_fx, flame_pos, flame_dir);
	}

	cgi_S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin, jet_sound);
}

static void CG_BreathPuffs(const centity_t* cent, vec3_t angles, vec3_t origin)
{
	gclient_t* client = cent->gent->client;

	if (!client
		|| cg_drawBreath.integer == 0
		|| !cg.renderingThirdPerson && !(cg_trueguns.integer || client->ps.weapon == WP_MELEE || client->ps.weapon ==
			WP_SABER)
		|| client->ps.pm_type == PM_DEAD
		|| client->breathPuffTime > cg.time)
	{
		return;
	}

	// Get the head-front bolt/tag.
	const int bolt = gi.G2API_AddBolt(&cent->gent->ghoul2[cent->gent->playerModel], "*head_front");
	if (bolt == -1)
	{
		return;
	}

	vec3_t v_effect_origin = {};
	mdxaBone_t boltMatrix = {};
	gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, bolt, &boltMatrix, angles, origin, cg.time,
		cgs.model_draw, cent->currentState.modelScale);
	gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, v_effect_origin);

	const int contents = cgi_CM_PointContents(v_effect_origin, 0);
	if (contents & (CONTENTS_SLIME | CONTENTS_LAVA)) // If they're submerged in something bad, leave.
	{
		return;
	}

	// Show bubbles effect if we're under water.
	if (contents & CONTENTS_WATER && (cg_drawBreath.integer == 1 || cg_drawBreath.integer == 3))
	{
		CG_PlayEffectBolted("misc/waterbreath", cent->gent->playerModel, bolt, cent->currentState.clientNum,
			v_effect_origin);
	}
	// Draw cold breath effect.
	else if (cg_drawBreath.integer == 1 || cg_drawBreath.integer == 2)
	{
		CG_PlayEffectBolted("misc/breath", cent->gent->playerModel, bolt, cent->currentState.clientNum,
			v_effect_origin);
	}

	if (gi.VoiceVolume[cent->currentState.number] > 0)
	{
		//make breath when talking
		client->breathPuffTime = cg.time + 300; // every 200 ms
	}
	else
	{
		client->breathPuffTime = cg.time + 3000; // every 3 seconds.
	}
}

static void CG_BreathPuffsSith(const centity_t* cent, vec3_t angles, vec3_t origin)
{
	gclient_t* client = cent->gent->client;

	if (!client
		|| !cg.renderingThirdPerson && !(cg_trueguns.integer || client->ps.weapon == WP_MELEE || client->ps.weapon ==
			WP_SABER)
		|| client->ps.pm_type == PM_DEAD
		|| client->breathPuffTime > cg.time)
	{
		return;
	}

	// Get the head-front bolt/tag.
	const int bolt = gi.G2API_AddBolt(&cent->gent->ghoul2[cent->gent->playerModel], "*head_front");
	if (bolt == -1)
	{
		return;
	}

	vec3_t v_effect_origin = {};
	mdxaBone_t boltMatrix = {};
	gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, bolt, &boltMatrix, angles, origin, cg.time,
		cgs.model_draw, cent->currentState.modelScale);
	gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, v_effect_origin);

	const int contents = cgi_CM_PointContents(v_effect_origin, 0);
	if (contents & (CONTENTS_SLIME | CONTENTS_LAVA)) // If they're submerged in something bad, leave.
	{
		return;
	}

	// Show bubbles effect if we're under water.
	if (contents & CONTENTS_WATER && (client->NPC_class == CLASS_DESANN || client->NPC_class == CLASS_TAVION))
	{
		CG_PlayEffectBolted("misc/waterbreathSith", cent->gent->playerModel, bolt, cent->currentState.clientNum,
			v_effect_origin);
	}
	else if (contents & CONTENTS_WATER && cent->gent->client->NPC_class == CLASS_VADER)
	{
		CG_PlayEffectBolted("misc/waterbreathVader", cent->gent->playerModel, bolt, cent->currentState.clientNum,
			v_effect_origin);
	}
	else if (cent->gent->client->NPC_class == CLASS_DESANN || cent->gent->client->NPC_class == CLASS_TAVION)
	{
		CG_PlayEffectBolted("misc/breathSith", cent->gent->playerModel, bolt, cent->currentState.clientNum,
			v_effect_origin);
	}
	if (gi.VoiceVolume[cent->currentState.number] > 0)
	{
		//make breath when talking
		client->breathPuffTime = cg.time + 300; // every 200 ms
	}
	else
	{
		client->breathPuffTime = cg.time + 2500; // every 3 seconds.
	}
}

constexpr auto LOOK_DEFAULT_SPEED = 0.15f;
constexpr auto LOOK_TALKING_SPEED = 0.15f;

static qboolean CG_CheckLookTarget(centity_t* cent, vec3_t look_angles, float* looking_speed)
{
	if (!cent->gent->ghoul2.size())
	{
		if (!cent->gent->client->clientInfo.torsoModel || !cent->gent->client->clientInfo.headModel)
		{
			return qfalse;
		}
	}

	//FIXME: also clamp the lookAngles based on the clamp + the existing difference between
	//		headAngles and torsoAngles?  But often the tag_torso is straight but the torso itself
	//		is deformed to not face straight... sigh...

	//Now calc head angle to lookTarget, if any
	if (cent->gent->client->renderInfo.lookTarget >= 0 && cent->gent->client->renderInfo.lookTarget < ENTITYNUM_WORLD)
	{
		vec3_t look_dir = {}, look_org = { 0.0f }, eyeOrg = {};
		if (cent->gent->client->renderInfo.lookMode == LM_ENT)
		{
			const centity_t* look_cent = &cg_entities[cent->gent->client->renderInfo.lookTarget];
			if (look_cent && look_cent->gent)
			{
				if (look_cent->gent != cent->gent->enemy)
				{
					//We turn heads faster than headbob speed, but not as fast as if watching an enemy
					if (cent->gent->client->NPC_class == CLASS_ROCKETTROOPER)
					{
						//they look around slowly and deliberately
						*looking_speed = LOOK_DEFAULT_SPEED * 0.25f;
					}
					else
					{
						*looking_speed = LOOK_DEFAULT_SPEED;
					}
				}

				//FIXME: Ignore small deltas from current angles so we don't bob our head in synch with theirs?

				if (cent->gent->client->renderInfo.lookTarget == 0 && !cg.renderingThirdPerson)
					//!cg_thirdPerson.integer )
				{
					//Special case- use cg.refdef.vieworg if looking at player and not in third person view
					VectorCopy(cg.refdef.vieworg, look_org);
				}
				else if (look_cent->gent->client)
				{
					VectorCopy(look_cent->gent->client->renderInfo.eyePoint, look_org);
				}
				else if (look_cent->gent->s.pos.trType == TR_INTERPOLATE)
				{
					VectorCopy(look_cent->lerpOrigin, look_org);
				}
				else if (look_cent->gent->inuse && !VectorCompare(look_cent->gent->currentOrigin, vec3_origin))
				{
					VectorCopy(look_cent->gent->currentOrigin, look_org);
				}
				else
				{
					//at origin of world
					return qfalse;
				}
				//Look in dir of lookTarget
			}
		}
		else if (cent->gent->client->renderInfo.lookMode == LM_INTEREST && cent->gent->client->renderInfo.lookTarget > -
			1 && cent->gent->client->renderInfo.lookTarget < MAX_INTEREST_POINTS)
		{
			VectorCopy(level.interestPoints[cent->gent->client->renderInfo.lookTarget].origin, look_org);
		}
		else
		{
			return qfalse;
		}

		VectorCopy(cent->gent->client->renderInfo.eyePoint, eyeOrg);

		VectorSubtract(look_org, eyeOrg, look_dir);
#if 1
		vectoangles(look_dir, look_angles);
#else
		//FIXME: get the angle of the head tag and account for that when finding the lookAngles-
		//		so if they're lying on their back we get an accurate lookAngle...
		vec3_t	headDirs[3];
		vec3_t	finalDir;

		AnglesToAxis(cent->gent->client->renderInfo.headAngles, headDirs);
		VectorRotate(lookDir, headDirs, finalDir);
		vectoangles(finalDir, lookAngles);
#endif
		for (int i = 0; i < 3; i++)
		{
			look_angles[i] = AngleNormalize180(look_angles[i]);
			cent->gent->client->renderInfo.eyeAngles[i] =
				AngleNormalize180(cent->gent->client->renderInfo.eyeAngles[i]);
		}
		AnglesSubtract(look_angles, cent->gent->client->renderInfo.eyeAngles, look_angles);
		return qtrue;
	}

	return qfalse;
}

/*
=================
CG_AddHeadBob
=================
*/
static qboolean CG_AddHeadBob(const centity_t* cent, vec3_t add_to)
{
	renderInfo_t* render_info = &cent->gent->client->renderInfo;
	const int volume = gi.VoiceVolume[cent->gent->s.clientNum];
	const int vol_change = volume - render_info->lastVoiceVolume; //was *3 because voice fromLA was too low
	int i = 0;

	render_info->lastVoiceVolume = volume;

	if (!volume)
	{
		// Not talking, set our target to be the normal head position
		VectorClear(render_info->targetHeadBobAngles);

		if (VectorLengthSquared(render_info->headBobAngles) < 1.0f)
		{
			// We are close enough to being back to our normal head position, so we are done for now
			return qfalse;
		}
	}
	else if (vol_change > 2)
	{
		// a big positive change in volume
		for (i = 0; i < 3; i++)
		{
			// Move our head angle target a bit
			render_info->targetHeadBobAngles[i] += Q_flrand(-1.0 * vol_change, 1.0 * vol_change);

			// Clamp so we don't get too out of hand
			if (render_info->targetHeadBobAngles[i] > 7.0f)
				render_info->targetHeadBobAngles[i] = 7.0f;

			if (render_info->targetHeadBobAngles[i] < -7.0f)
				render_info->targetHeadBobAngles[i] = -7.0f;
		}
	}

	for (i = 0; i < 3; i++)
	{
		// Always try to move head angles towards our target
		render_info->headBobAngles[i] += (render_info->targetHeadBobAngles[i] - render_info->headBobAngles[i]) * (cg.
			frametime / 150.0f);
		if (add_to)
		{
			add_to[i] = AngleNormalize180(add_to[i] + AngleNormalize180(render_info->headBobAngles[i]));
		}
	}

	// We aren't back to our normal position yet, so we still have to apply headBobAngles
	return qtrue;
}

extern float vectoyaw(const vec3_t vec);

static qboolean CG_PlayerLegsYawFromMovement(const centity_t* cent, const vec3_t velocity, float* yaw,
	const float fwd_angle,
	const float swing_tol_min, const float swing_tol_max,
	const qboolean always_face)
{
	float turn_rate = 10, add_angle = 0;

	//figure out what the offset, if any, should be
	if (velocity[0] || velocity[1])
	{
		// (DH 2026-12-07) running backwards the legs face away from the move: the offset is taken from the reversed move,
		// so they come after the view as they do running forward. Before, the back run's offset came from the move itself
		// (about 180 off the view): under 30 degrees it fell into the 150-degree cut and was dropped - the legs turned with
		// the view at once ("snappy") - and above it jumped to the full swing limit
		const qboolean backwards = cent->gent->client->ps.pm_flags & PMF_BACKWARDS_RUN ? qtrue : qfalse;
		const float move_yaw = backwards ? AngleNormalize360(vectoyaw(velocity) + 180.0f) : vectoyaw(velocity);
		add_angle = AngleDelta(cent->lerpAngles[YAW], move_yaw) * -1;
		if (add_angle > 150 || add_angle < -150)
		{
			add_angle = 0;
		}
		else
		{
			//FIXME: use actual swing/clamp tolerances
			if (add_angle > swing_tol_max)
			{
				add_angle = swing_tol_max;
			}
			else if (add_angle < swing_tol_min)
			{
				add_angle = swing_tol_min;
			}
			turn_rate = 5;
		}
	}
	else if (!always_face)
	{
		return qfalse;
	}
	if (cent->gent && cent->gent->client && cent->gent->client->ps.forcePowersActive & 1 << FP_SPEED)
	{
		//using force speed
		//scale up the turning speed
		turn_rate /= cg_timescale.value;
	}
	//lerp the legs angle to the new angle
	float angle_diff = AngleDelta(cent->pe.legs.yawAngle, *yaw + add_angle);
	float new_add_angle = angle_diff * cg.frameInterpolation * -1;
	if (fabs(new_add_angle) > fabs(angle_diff))
	{
		new_add_angle = angle_diff * -1;
	}
	if (new_add_angle > turn_rate)
	{
		new_add_angle = turn_rate;
	}
	else if (new_add_angle < -turn_rate)
	{
		new_add_angle = -turn_rate;
	}
	*yaw = cent->pe.legs.yawAngle + new_add_angle;
	//Now clamp
	angle_diff = AngleDelta(fwd_angle, *yaw);
	if (angle_diff > swing_tol_max)
	{
		*yaw = fwd_angle - swing_tol_max;
	}
	else if (angle_diff < swing_tol_min)
	{
		*yaw = fwd_angle - swing_tol_min;
	}
	return qtrue;
}

// when each entity last played a side step (CG_G2PlayerAngles: stopping out of one keeps the legs to the front)
static int cg_strafeLegsTime[MAX_GENTITIES];

// A side step (bg_pmove.cpp PM_StrafeLegsAnim): the animation steps to the side, the legs face the front and turn only by
// how far the move is off his exact side - at most STRAFE_LEGS_TURN degrees, eased in as for a run -, as a run's legs
// turn by how far the move is off his front. Without it a move between side and front slid the feet sideways.
static void CG_StrafeLegsYaw(const centity_t* cent, float* yaw)
{
	constexpr float STRAFE_LEGS_TURN = 35.0f;
	const playerState_t& ps = cent->gent->client->ps;
	float off = 0.0f;
	// only a real move to that side turns them: slower than 60 units/s, or more than 45 degrees off the side (the last of
	// the old move after a change of keys), the legs face the front - else they swung 25 - 35 degrees out and back
	if (ps.velocity[0] * ps.velocity[0] + ps.velocity[1] * ps.velocity[1] >= 60.0f * 60.0f)
	{
		const float side_yaw = cent->lerpAngles[YAW] + (PM_StrafeLeftAnim(ps.legsAnim) ? 90.0f : -90.0f);
		const float delta = AngleDelta(vectoyaw(ps.velocity), side_yaw);
		if (fabsf(delta) <= 45.0f)
		{
			off = delta > STRAFE_LEGS_TURN ? STRAFE_LEGS_TURN : (delta < -STRAFE_LEGS_TURN ? -STRAFE_LEGS_TURN : delta);
		}
		// legs still turned the other way (a run's, after a change of keys) come to the front first, not over to this side
		const float legs_now = AngleDelta(cent->pe.legs.yawAngle, cent->lerpAngles[YAW]);
		if (legs_now * off < 0.0f && fabsf(legs_now) > 5.0f)
		{
			off = 0.0f;
		}
	}
	// (CG_PlayerLegsYawFromMovement takes the reversed move while running backwards: the move handed in points back then)
	const float move_yaw = DEG2RAD(cent->lerpAngles[YAW] + off + (ps.pm_flags & PMF_BACKWARDS_RUN ? 180.0f : 0.0f));
	const vec3_t move = { cosf(move_yaw), sinf(move_yaw), 0.0f };
	// (the swing limits stay a run's 60: legs a run had turned further come round at the turning rate, not in one frame)
	CG_PlayerLegsYawFromMovement(cent, move, yaw, cent->lerpAngles[YAW], -60, 60, qtrue);
}

static void CG_ATSTLegsYaw(centity_t* cent, vec3_t trailing_legs_angles)
{
	float atst_legs_yaw = cent->lerpAngles[YAW];

	CG_PlayerLegsYawFromMovement(cent, cent->gent->client->ps.velocity, &atst_legs_yaw, cent->lerpAngles[YAW], -60, 60,
		qtrue);

	float leg_angle_diff = AngleNormalize180(atst_legs_yaw) - AngleNormalize180(cent->pe.legs.yawAngle);
	int legs_anim = cent->currentState.legsAnim;
	const auto moving = static_cast<qboolean>(!VectorCompare(cent->gent->client->ps.velocity, vec3_origin));
	if (moving || legs_anim == BOTH_TURN_LEFT1 || legs_anim == BOTH_TURN_RIGHT1 || fabs(leg_angle_diff) > 45)
	{
		//moving or turning or beyond the turn allowance
		if ((legs_anim == BOTH_STAND1 || legs_anim == BOTH_STAND1_BDROID) && !moving)
		{
			//standing
			if (leg_angle_diff > 0)
			{
				NPC_SetAnim(cent->gent, SETANIM_LEGS, BOTH_TURN_LEFT1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else
			{
				NPC_SetAnim(cent->gent, SETANIM_LEGS, BOTH_TURN_RIGHT1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			VectorSet(trailing_legs_angles, 0, cent->pe.legs.yawAngle, 0);
			cent->gent->client->renderInfo.legsYaw = trailing_legs_angles[YAW];
		}
		else if (legs_anim == BOTH_TURN_LEFT1 || legs_anim == BOTH_TURN_RIGHT1)
		{
			//turning
			leg_angle_diff = AngleSubtract(atst_legs_yaw, cent->gent->client->renderInfo.legsYaw);
			constexpr float add = 0;
			if (leg_angle_diff > 50)
			{
				cent->pe.legs.yawAngle += leg_angle_diff - 50;
			}
			else if (leg_angle_diff < -50)
			{
				cent->pe.legs.yawAngle += leg_angle_diff + 50;
			}
			const float anim_length = PM_AnimLength(cent->gent->client->clientInfo.animFileIndex,
				static_cast<animNumber_t>(legs_anim));
			leg_angle_diff *= (anim_length - cent->gent->client->ps.legsAnimTimer) / anim_length;
			VectorSet(trailing_legs_angles, 0, cent->pe.legs.yawAngle + leg_angle_diff + add, 0);
			if (!cent->gent->client->ps.legsAnimTimer)
			{
				//FIXME: if start turning in the middle of this, our legs pop back to the old cent->pe.legs.yawAngle...
				cent->gent->client->renderInfo.legsYaw = trailing_legs_angles[YAW];
			}
		}
		else
		{
			//moving
			leg_angle_diff = AngleSubtract(atst_legs_yaw, cent->pe.legs.yawAngle);
			//FIXME: framerate dependant!!!
			if (leg_angle_diff > 50)
			{
				leg_angle_diff -= 50;
			}
			else if (leg_angle_diff > 5)
			{
				leg_angle_diff = 5;
			}
			else if (leg_angle_diff < -50)
			{
				leg_angle_diff += 50;
			}
			else if (leg_angle_diff < -5)
			{
				leg_angle_diff = -5;
			}
			leg_angle_diff *= cg.frameInterpolation;
			VectorSet(trailing_legs_angles, 0, AngleNormalize180(cent->pe.legs.yawAngle + leg_angle_diff), 0);
			cent->gent->client->renderInfo.legsYaw = trailing_legs_angles[YAW];
		}
		cent->gent->client->renderInfo.legsYaw = cent->pe.legs.yawAngle = trailing_legs_angles[YAW];
		cent->pe.legs.yawing = qtrue;
	}
	else
	{
		VectorSet(trailing_legs_angles, 0, cent->pe.legs.yawAngle, 0);
		cent->gent->client->renderInfo.legsYaw = cent->pe.legs.yawAngle = trailing_legs_angles[YAW];
		cent->pe.legs.yawing = qfalse;
	}
}

extern qboolean G_ClassHasBadBones(int NPC_class);
extern void G_BoneOrientationsForClass(int NPC_class, const char* boneName, Eorientations* oUp, Eorientations* oRt,
	Eorientations* oFwd);
extern qboolean PM_FlippingAnim(int anim);
extern qboolean PM_SpinningSaberAnim(int anim);
static CGhoul2Info_v dummyGhoul2;
static int dummyRootBone;
static int dummyHipsBolt;

static void CG_G2ClientSpineAngles(centity_t* cent, vec3_t view_angles, const vec3_t angles, vec3_t thoracic_angles,
	vec3_t ul_angles, vec3_t ll_angles)
{
	vec3_t motion_bone_correct_angles = { 0 };
	cent->pe.torso.pitchAngle = view_angles[PITCH];
	view_angles[YAW] = AngleDelta(cent->lerpAngles[YAW], angles[YAW]);
	cent->pe.torso.yawAngle = view_angles[YAW];

	if (cent->gent->client->NPC_class == CLASS_SABER_DROID)
	{
		//don't use lower bones
		VectorClear(thoracic_angles);
		VectorClear(ul_angles);
		VectorClear(ll_angles);
		return;
	}

	if (cg_motionBoneComp.integer
		&& !PM_FlippingAnim(cent->currentState.legsAnim)
		&& !PM_SpinningSaberAnim(cent->currentState.legsAnim)
		&& !PM_SpinningSaberAnim(cent->currentState.torsoAnim)
		&& cent->currentState.legsAnim != cent->currentState.torsoAnim
		//NOTE: presumes your legs & torso are on the same frame, though they *should* be because PM_SetAnimFinal tries to keep them in synch
		&& !G_ClassHasBadBones(cent->gent->client->NPC_class))
		//these guys' bones are so fucked up we shouldn't even bother with this motion bone comp...
	{
		//FIXME: no need to do this if legs and torso on are same frame
		mdxaBone_t boltMatrix = {};

		if (cg_motionBoneComp.integer > 2 && cent->gent->rootBone >= 0 && cent->gent->lowerLumbarBone >= 0)
		{
			//expensive version
			//have a local ghoul2 instance to mess with for this stuff... :/
			//remember the frame the lower is on
			float upper_frame = 0.0f, animSpeed = 0.0f;
			int junk = 0;
			vec3_t ll_fwd = {}, ll_rt = {}, dest_p_angles = {}, cur_p_angles = {}, temp_ang = {};

			if (!dummyGhoul2.size())
			{
				//set it up
				const int dummy_h_model = cgi_R_RegisterModel("models/players/_humanoid/_humanoid.glm");
				gi.G2API_InitGhoul2Model(dummyGhoul2, "models/players/_humanoid/_humanoid.glm", dummy_h_model,
					NULL_HANDLE, NULL_HANDLE, 0, 0);
				dummyRootBone = gi.G2API_GetBoneIndex(&dummyGhoul2[0], "model_root", qtrue);
				dummyHipsBolt = gi.G2API_AddBolt(&dummyGhoul2[0], "pelvis");
			}

			gi.G2API_GetBoneAnimIndex(&cent->gent->ghoul2[cent->gent->playerModel], cent->gent->lowerLumbarBone,
				cg.time, &upper_frame, &junk, &junk, &junk, &animSpeed, cgs.model_draw);
			//set the dummyGhoul2 lower body to same frame as upper
			gi.G2API_SetBoneAnimIndex(&dummyGhoul2[0], dummyRootBone, upper_frame, upper_frame,
				BONE_ANIM_OVERRIDE_FREEZE,
				1, cg.time, upper_frame, 0);
			//get the dummyGhoul2 lower_lumbar orientation
			gi.G2API_GetBoltMatrix(dummyGhoul2, 0, dummyHipsBolt, &boltMatrix, vec3_origin, vec3_origin, cg.time,
				cgs.model_draw, cent->currentState.modelScale);
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Z, ll_fwd);
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Y, ll_rt);
			vectoangles(ll_fwd, dest_p_angles);
			vectoangles(ll_rt, temp_ang);
			dest_p_angles[ROLL] = -temp_ang[PITCH];
			//get my lower_lumbar
			gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, cent->gent->crotchBolt, &boltMatrix,
				vec3_origin, vec3_origin, cg.time, cgs.model_draw, cent->currentState.modelScale);
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Z, ll_fwd);
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Y, ll_rt);
			vectoangles(ll_fwd, cur_p_angles);
			vectoangles(ll_rt, temp_ang);
			cur_p_angles[ROLL] = -temp_ang[PITCH];

			//get the difference
			for (int ang = 0; ang < 3; ang++)
			{
				motion_bone_correct_angles[ang] = AngleNormalize180(
					AngleDelta(AngleNormalize180(dest_p_angles[ang]), AngleNormalize180(cur_p_angles[ang])));
			}
#ifdef _DEBUG
			Com_Printf("motion bone correction:  %4.2f %4.2f %4.2f\n", motion_bone_correct_angles[PITCH],
				motion_bone_correct_angles[YAW], motion_bone_correct_angles[ROLL]);
#endif// _DEBUG
		}
		else
		{
			//adjust for motion offset
			vec3_t motion_fwd = {}, motion_angles = {};

			gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, cent->gent->motionBolt, &boltMatrix,
				vec3_origin, cent->lerpOrigin, cg.time, cgs.model_draw,
				cent->currentState.modelScale);
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Y, motion_fwd);
			vectoangles(motion_fwd, motion_angles);
			if (cg_motionBoneComp.integer > 1)
			{
				//do roll, too
				vec3_t motionRt = {}, tempAng = {};
				gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_X, motionRt);
				vectoangles(motionRt, tempAng);
				motion_angles[ROLL] = -tempAng[PITCH];
			}

			// (2026-12-22) some clips have a Motion bone that lies flat (pitch 89) on a body that stands upright: the
			// BOTH_KISSER1* ones, BOTH_TALKGESTURE3 / 5, BOTH_THUMBING1, BOTH_EXAMINE2... Taken off the view angles it folded
			// the upper body backwards, arms in the air (yavin_swamp's intro, Kyle with Jan). The pelvis tells how the body
			// really stands: use its angles then. (In the lying clips the two agree.)
			if (cent->gent->crotchBolt >= 0 && fabs(AngleNormalize180(motion_angles[PITCH])) > 45.0f)
			{
				vec3_t pelvis_fwd = {}, pelvis_angles = {};

				gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, cent->gent->crotchBolt, &boltMatrix,
					vec3_origin, cent->lerpOrigin, cg.time, cgs.model_draw,
					cent->currentState.modelScale);
				gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Z, pelvis_fwd);
				vectoangles(pelvis_fwd, pelvis_angles);
				if (fabs(AngleNormalize180(pelvis_angles[PITCH])) < 30.0f)
				{
					VectorSet(motion_angles, pelvis_angles[PITCH], pelvis_angles[YAW], 0);
				}
			}

			for (int ang = 0; ang < 3; ang++)
			{
				view_angles[ang] = AngleNormalize180(view_angles[ang] - AngleNormalize180(motion_angles[ang]));
			}
		}
	}
	//distribute the angles differently up the spine
	//NOTE: each of these distributions must add up to 1.0f
	if (cent->gent->client->NPC_class == CLASS_HAZARD_TROOPER)
	{
		//only uses lower_lumbar and upper_lumbar to look around
		VectorClear(thoracic_angles);
		ul_angles[PITCH] = view_angles[PITCH] * 0.50f;
		ll_angles[PITCH] = view_angles[PITCH] * 0.50f + motion_bone_correct_angles[PITCH];

		ul_angles[YAW] = view_angles[YAW] * 0.45f;
		ll_angles[YAW] = view_angles[YAW] * 0.55f + motion_bone_correct_angles[YAW];

		ul_angles[ROLL] = view_angles[ROLL] * 0.45f;
		ll_angles[ROLL] = view_angles[ROLL] * 0.55f + motion_bone_correct_angles[ROLL];
	}
	else if (cent->gent->client->NPC_class == CLASS_ASSASSIN_DROID)
	{
		//each bone has only 1 axis of rotation!
		//upper lumbar does not pitch
		thoracic_angles[PITCH] = view_angles[PITCH] * 0.40f;
		ul_angles[PITCH] = 0.0f;
		ll_angles[PITCH] = view_angles[PITCH] * 0.60f + motion_bone_correct_angles[PITCH];
		//only upper lumbar yaws
		thoracic_angles[YAW] = 0.0f;
		ul_angles[YAW] = view_angles[YAW];
		ll_angles[YAW] = motion_bone_correct_angles[YAW];
		//no bone is capable of rolling
		thoracic_angles[ROLL] = 0.0f;
		ul_angles[ROLL] = 0.0f;
		ll_angles[ROLL] = motion_bone_correct_angles[ROLL];
	}
	else if (cent->gent->client->NPC_class == CLASS_DROIDEKA)
	{
		//each bone has only 1 axis of rotation!
		//upper lumbar does not pitch
		thoracic_angles[PITCH] = view_angles[PITCH] * 0.40f;
		ul_angles[PITCH] = 0.0f;
		ll_angles[PITCH] = view_angles[PITCH] * 0.60f + motion_bone_correct_angles[PITCH];
		//only upper lumbar yaws
		thoracic_angles[YAW] = 0.0f;
		ul_angles[YAW] = view_angles[YAW];
		ll_angles[YAW] = motion_bone_correct_angles[YAW];
		//no bone is capable of rolling
		thoracic_angles[ROLL] = 0.0f;
		ul_angles[ROLL] = 0.0f;
		ll_angles[ROLL] = motion_bone_correct_angles[ROLL];
	}
	else
	{
		//use all 3 bones
		if (PM_InLedgeMove(cent->gent->client->ps.legsAnim))
		{
			//lock spine to animation
			thoracic_angles[PITCH] = 0;
			ll_angles[PITCH] = 0;
			ul_angles[PITCH] = 0;
		}
		else
		{
			thoracic_angles[PITCH] = view_angles[PITCH] * 0.20f;
			ul_angles[PITCH] = view_angles[PITCH] * 0.40f;
			ll_angles[PITCH] = view_angles[PITCH] * 0.40f + motion_bone_correct_angles[PITCH];
		}

		thoracic_angles[YAW] = view_angles[YAW] * 0.20f;
		ul_angles[YAW] = view_angles[YAW] * 0.35f;
		ll_angles[YAW] = view_angles[YAW] * 0.45f + motion_bone_correct_angles[YAW];

		thoracic_angles[ROLL] = view_angles[ROLL] * 0.20f;
		ul_angles[ROLL] = view_angles[ROLL] * 0.35f;
		ll_angles[ROLL] = view_angles[ROLL] * 0.45f + motion_bone_correct_angles[ROLL];
	}

	if (G_IsRidingVehicle(cent->gent)) // && type == VH_SPEEDER ?
	{
		//aim torso forward too
		ul_angles[YAW] = ll_angles[YAW] = 0;

		// Only if they have weapon can they pitch forward/back.
		if (cent->gent->client->ps.weapon == WP_NONE || cent->gent->client->ps.weapon == WP_SABER)
		{
			ul_angles[PITCH] = ll_angles[PITCH] = 0;
		}
	}
	//thoracic is added modified again by neckAngle calculations, so don't set it until then
	if (G_ClassHasBadBones(cent->gent->client->NPC_class))
	{
		Eorientations o_up = ORIGIN, o_rt = ORIGIN, o_fwd = ORIGIN;
		if (cent->gent->client->NPC_class == CLASS_RANCOR)
		{
			ll_angles[YAW] = ll_angles[ROLL] = 0.0f;
			ul_angles[YAW] = ul_angles[ROLL] = 0.0f;
		}
		G_BoneOrientationsForClass(cent->gent->client->NPC_class, "upper_lumbar", &o_up, &o_rt, &o_fwd);
		BG_G2SetBoneAngles(cent, cent->gent->upperLumbarBone, ul_angles, BONE_ANGLES_POSTMULT, o_up, o_rt, o_fwd,
			cgs.model_draw);
		G_BoneOrientationsForClass(cent->gent->client->NPC_class, "lower_lumbar", &o_up, &o_rt, &o_fwd);
		BG_G2SetBoneAngles(cent, cent->gent->lowerLumbarBone, ll_angles, BONE_ANGLES_POSTMULT, o_up, o_rt, o_fwd,
			cgs.model_draw);
	}
	else
	{
		BG_G2SetBoneAngles(cent, cent->gent->upperLumbarBone, ul_angles, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, cgs.model_draw);
		BG_G2SetBoneAngles(cent, cent->gent->lowerLumbarBone, ll_angles, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, cgs.model_draw);
	}
}

static void CG_G2ClientNeckAngles(const centity_t* cent, const vec3_t look_angles, vec3_t head_angles,
	vec3_t neck_angles,
	vec3_t thoracic_angles, vec3_t head_clamp_min_angles, vec3_t head_clamp_max_angles)
{
	if (cent->gent->client->NPC_class == CLASS_HAZARD_TROOPER)
	{
		//don't use upper bones
		return;
	}
	vec3_t l_a = {};
	VectorCopy(look_angles, l_a);
	//clamp the headangles (which should now be relative to the cervical (neck) angles
	if (l_a[PITCH] < head_clamp_min_angles[PITCH])
	{
		l_a[PITCH] = head_clamp_min_angles[PITCH];
	}
	else if (l_a[PITCH] > head_clamp_max_angles[PITCH])
	{
		l_a[PITCH] = head_clamp_max_angles[PITCH];
	}

	if (l_a[YAW] < head_clamp_min_angles[YAW])
	{
		l_a[YAW] = head_clamp_min_angles[YAW];
	}
	else if (l_a[YAW] > head_clamp_max_angles[YAW])
	{
		l_a[YAW] = head_clamp_max_angles[YAW];
	}

	if (l_a[ROLL] < head_clamp_min_angles[ROLL])
	{
		l_a[ROLL] = head_clamp_min_angles[ROLL];
	}
	else if (l_a[ROLL] > head_clamp_max_angles[ROLL])
	{
		l_a[ROLL] = head_clamp_max_angles[ROLL];
	}

	//split it up between the neck and cranium
	if (cent->gent->client->NPC_class == CLASS_ASSASSIN_DROID)
	{
		//each bone has only 1 axis of rotation!
		//thoracic only pitches, split with cervical
		if (thoracic_angles[PITCH])
		{
			//already been set above, blend them
			thoracic_angles[PITCH] = (thoracic_angles[PITCH] + l_a[PITCH] * 0.5f) * 0.5f;
		}
		else
		{
			thoracic_angles[PITCH] = l_a[PITCH] * 0.5f;
		}
		thoracic_angles[YAW] = thoracic_angles[ROLL] = 0.0f;
		//cervical only pitches, split with thoracis
		neck_angles[PITCH] = l_a[PITCH] * 0.5f;
		neck_angles[YAW] = 0.0f;
		neck_angles[ROLL] = 0.0f;
		//cranium only yaws
		head_angles[PITCH] = 0.0f;
		head_angles[YAW] = l_a[YAW];
		head_angles[ROLL] = 0.0f;
		//no bones roll
	}
	else if (cent->gent->client->NPC_class == CLASS_DROIDEKA)
	{
		//each bone has only 1 axis of rotation!
		//thoracic only pitches, split with cervical
		if (thoracic_angles[PITCH])
		{
			//already been set above, blend them
			thoracic_angles[PITCH] = (thoracic_angles[PITCH] + l_a[PITCH] * 0.5f) * 0.5f;
		}
		else
		{
			thoracic_angles[PITCH] = l_a[PITCH] * 0.5f;
		}
		thoracic_angles[YAW] = thoracic_angles[ROLL] = 0.0f;
		//cervical only pitches, split with thoracis
		neck_angles[PITCH] = l_a[PITCH] * 0.5f;
		neck_angles[YAW] = 0.0f;
		neck_angles[ROLL] = 0.0f;
		//cranium only yaws
		head_angles[PITCH] = 0.0f;
		head_angles[YAW] = l_a[YAW];
		head_angles[ROLL] = 0.0f;
		//no bones roll
	}
	else if (cent->gent->client->NPC_class == CLASS_SABER_DROID)
	{
		//each bone has only 1 axis of rotation!
		//no thoracic
		VectorClear(thoracic_angles);
		//cervical only yaws
		neck_angles[PITCH] = 0.0f;
		neck_angles[YAW] = l_a[YAW];
		neck_angles[ROLL] = 0.0f;
		//cranium only pitches
		head_angles[PITCH] = l_a[PITCH];
		head_angles[YAW] = 0.0f;
		head_angles[ROLL] = 0.0f;
		//none of the bones roll
	}
	else
	{
		if (PM_InLedgeMove(cent->gent->client->ps.legsAnim))
		{
			//lock arm parent bone to animation
			thoracic_angles[PITCH] = 0;
		}
		else if (thoracic_angles[PITCH])
		{
			//already been set above, blend them
			thoracic_angles[PITCH] = (thoracic_angles[PITCH] + l_a[PITCH] * 0.4f) * 0.5f;
		}
		else
		{
			thoracic_angles[PITCH] = l_a[PITCH] * 0.4f;
		}
		if (thoracic_angles[YAW])
		{
			//already been set above, blend them
			thoracic_angles[YAW] = (thoracic_angles[YAW] + l_a[YAW] * 0.1f) * 0.5f;
		}
		else
		{
			thoracic_angles[YAW] = l_a[YAW] * 0.1f;
		}
		if (thoracic_angles[ROLL])
		{
			//already been set above, blend them
			thoracic_angles[ROLL] = (thoracic_angles[ROLL] + l_a[ROLL] * 0.1f) * 0.5f;
		}
		else
		{
			thoracic_angles[ROLL] = l_a[ROLL] * 0.1f;
		}

		if (PM_InLedgeMove(cent->gent->client->ps.legsAnim))
		{
			//lock the neckAngles to prevent the head from acting weird
			VectorClear(neck_angles);
			VectorClear(head_angles);
		}
		else
		{
			neck_angles[PITCH] = l_a[PITCH] * 0.2f;
			neck_angles[YAW] = l_a[YAW] * 0.3f;
			neck_angles[ROLL] = l_a[ROLL] * 0.3f;

			head_angles[PITCH] = l_a[PITCH] * 0.4f;
			head_angles[YAW] = l_a[YAW] * 0.6f;
			head_angles[ROLL] = l_a[ROLL] * 0.6f;
		}
	}

	if (G_IsRidingVehicle(cent->gent)) // && type == VH_SPEEDER ?
	{
		//aim torso forward too
		head_angles[YAW] = neck_angles[YAW] = thoracic_angles[YAW] = 0;

		// Only if they have weapon can they pitch forward/back.
		if (cent->gent->client->ps.weapon == WP_NONE || cent->gent->client->ps.weapon == WP_SABER)
		{
			thoracic_angles[PITCH] = 0;
		}
	}
	if (G_ClassHasBadBones(cent->gent->client->NPC_class))
	{
		Eorientations oUp = ORIGIN, oRt = ORIGIN, oFwd = ORIGIN;
		if (cent->gent->client->NPC_class != CLASS_RANCOR)
		{
			//Rancor doesn't use cranium and cervical
			G_BoneOrientationsForClass(cent->gent->client->NPC_class, "cranium", &oUp, &oRt, &oFwd);
			BG_G2SetBoneAngles(cent, cent->gent->craniumBone, head_angles, BONE_ANGLES_POSTMULT, oUp, oRt, oFwd,
				cgs.model_draw);
			G_BoneOrientationsForClass(cent->gent->client->NPC_class, "cervical", &oUp, &oRt, &oFwd);
			BG_G2SetBoneAngles(cent, cent->gent->cervicalBone, neck_angles, BONE_ANGLES_POSTMULT, oUp, oRt, oFwd,
				cgs.model_draw);
		}
		if (cent->gent->client->NPC_class != CLASS_SABER_DROID)
		{
			//saber droid doesn't use thoracic
			if (cent->gent->client->NPC_class == CLASS_RANCOR)
			{
				thoracic_angles[YAW] = thoracic_angles[ROLL] = 0.0f;
			}
			G_BoneOrientationsForClass(cent->gent->client->NPC_class, "thoracic", &oUp, &oRt, &oFwd);
			BG_G2SetBoneAngles(cent, cent->gent->thoracicBone, thoracic_angles, BONE_ANGLES_POSTMULT, oUp, oRt,
				oFwd, cgs.model_draw);
		}
	}
	else
	{
		BG_G2SetBoneAngles(cent, cent->gent->craniumBone, head_angles, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, cgs.model_draw);
		BG_G2SetBoneAngles(cent, cent->gent->cervicalBone, neck_angles, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, cgs.model_draw);
		BG_G2SetBoneAngles(cent, cent->gent->thoracicBone, thoracic_angles, BONE_ANGLES_POSTMULT, POSITIVE_X,
			NEGATIVE_Y,
			NEGATIVE_Z, cgs.model_draw);
	}
}

static void CG_UpdateLookAngles(const centity_t* cent, vec3_t look_angles, const float look_speed,
	const float min_pitch,
	const float max_pitch, const float min_yaw, const float max_yaw, const float min_roll,
	const float max_roll)
{
	if (!cent || !cent->gent || !cent->gent->client)
	{
		return;
	}
	if (cent->gent->client->renderInfo.lookingDebounceTime > cg.time)
	{
		//clamp so don't get "Exorcist" effect
		if (look_angles[PITCH] > max_pitch)
		{
			look_angles[PITCH] = max_pitch;
		}
		else if (look_angles[PITCH] < min_pitch)
		{
			look_angles[PITCH] = min_pitch;
		}
		if (look_angles[YAW] > max_yaw)
		{
			look_angles[YAW] = max_yaw;
		}
		else if (look_angles[YAW] < min_yaw)
		{
			look_angles[YAW] = min_yaw;
		}
		if (look_angles[ROLL] > max_roll)
		{
			look_angles[ROLL] = max_roll;
		}
		else if (look_angles[ROLL] < min_roll)
		{
			look_angles[ROLL] = min_roll;
		}

		//slowly lerp to this new value
		//Remember last headAngles
		vec3_t old_look_angles = {};
		VectorCopy(cent->gent->client->renderInfo.lastHeadAngles, old_look_angles);
		vec3_t look_angles_diff = {};
		VectorSubtract(look_angles, old_look_angles, look_angles_diff);

		for (float& ang : look_angles_diff)
		{
			ang = AngleNormalize180(ang);
		}

		if (VectorLengthSquared(look_angles_diff))
		{
			look_angles[PITCH] = AngleNormalize180(
				old_look_angles[PITCH] + look_angles_diff[PITCH] * cg.frameInterpolation * look_speed);
			look_angles[YAW] = AngleNormalize180(
				old_look_angles[YAW] + look_angles_diff[YAW] * cg.frameInterpolation * look_speed);
			look_angles[ROLL] = AngleNormalize180(
				old_look_angles[ROLL] + look_angles_diff[ROLL] * cg.frameInterpolation * look_speed);
		}
	}
	//Remember current lookAngles next time
	VectorCopy(look_angles, cent->gent->client->renderInfo.lastHeadAngles);
}

/*
===============
CG_PlayerAngles

Handles seperate torso motion

  legs pivot based on direction of movement

  head always looks exactly at cent->lerpAngles

  if motion < 20 degrees, show in head only
  if < 45 degrees, also show in torso

===============
*/
extern int PM_TurnAnimForLegsAnim(const gentity_t* gent, int anim);
extern float PM_GetTimeScaleMod(const gentity_t* gent);

/*
==============================================================================
Turn in place (DH 2026-12-02; cg_turnInPlace 1, 0 = as before, 2 = the player only)

Standing still, a figure's whole model turned with the view: its feet slid
round on the floor. Now the legs stay where they stand while he looks round -
the spine twists by view against legs, as it does when the legs lag in a run
(CG_G2ClientSpineAngles) - and when the view is cg_turnInPlaceStart degrees
(60) off the legs, the legs step round: one of the Master set's 90-degree turn
clips (game/turn_in_place.h: one per leg placement, found by the stance's
frames) plays on the hips bone, and the legs' yaw follows the clip's own
curve, so the foot that stands does not slide. He stops looking round before
90 degrees: the step ends where he looks (the curve is scaled, 60 .. 90). He
turns faster than the clips: past cg_turnInPlaceMax degrees (80) the legs are
dragged along.

Drawing only: ps.legsAnim stays the stance - foot IK, the stance tests and the
game's rules see no change. Nothing of it is saved. A set that does not have
the clips (an older Master, a model with a skeleton of its own): as before.
==============================================================================
*/
// SJE: every humanoid plays the one _humanoid set (no MD9 style copies "_humanoid@ANI" here)
#ifndef MD_MASTER_HUMANOID_DIR
#define MD_MASTER_HUMANOID_DIR "_humanoid"
#endif

struct turnStance_t
{
	short stance, left, right;
};
static const turnStance_t cg_turnStances[] = {
#define TURN_STANCE(stance, left, right) { stance, left, right },
#include "game/turn_in_place.h"
#undef TURN_STANCE
};
static const float cg_turnCurveLeft[] = {
#define TURN_CURVE_LEFT(degrees) degrees,
#include "game/turn_in_place.h"
#undef TURN_CURVE_LEFT
};
static const float cg_turnCurveRight[] = {
#define TURN_CURVE_RIGHT(degrees) degrees,
#include "game/turn_in_place.h"
#undef TURN_CURVE_RIGHT
};
struct turnSteps_t
{
	short clip, frameA, footA, frameB, footB;
};
static const turnSteps_t cg_turnSteps[] = {
#define TURN_STEPS(clip, frame_a, foot_a, frame_b, foot_b) { clip, frame_a, foot_a, frame_b, foot_b },
#include "game/turn_in_place.h"
#undef TURN_STEPS
};

struct turnState_t
{
	int callTime; // cg.time of the last frame this figure was looked at
	int lastTime; // cg.time of the last frame the legs were held (0: not in use)
	float legsYaw; // where the legs stand
	int dir; // a step is on: 1 to the left, -1 to the right
	float fromYaw; // the legs' yaw when it began
	float total; // how far it goes (degrees)
	int clipFirst, clipFrames;
	short stepFrame[2], stepFoot[2]; // DH: the clip's two footsteps (frame in the clip, FOOTSTEP_R / _L; -1: none)
	int stepAt; // ... the last frame of the clip they were looked at for (-1: the step has just begun)
	qboolean ending; // a step has just reached its clip's last frame: the hips still hold that pose
	int outUntil; // the hips are blended back into the legs' own animation until then (0: not)
	int outFirst; // ... which began at this frame
	// the stance's clips, looked up when the stance or the set changes
	int forSet, forAnim, forFirstFrame;
	short left, right;
};
static turnState_t cg_turnState[MAX_GENTITIES];
// DH 2026-12-02 (his video 19:31, "Das popt so am ende"): into a step and out of it the pose is BLENDED. A clip's last
// pose is not every stance's pose (Kyle with the saber on: the clip ends with the legs apart, he stands with them
// together), and taking the clip off the hips in one frame made the legs jump.
constexpr int TURN_BLEND_IN_MS = 150; // the stance into the step's clip
constexpr int TURN_BLEND_OUT_MS = 220; // the clip's last pose back into the legs' own animation
static vmCvar_t cg_turnInPlace;
static vmCvar_t cg_turnInPlaceStart;
static vmCvar_t cg_turnInPlaceMax;
static vmCvar_t cg_turnInPlaceDebug;
static vmCvar_t cg_turnInPlaceBlend; // 1: into and out of a step the pose is blended; 0: switched in one frame (as it first was)
extern int PM_GunStanceOfClip(int anim); // bg_pmove.cpp
// the turn clips of the stance a figure's legs are in. qfalse: it has none
static qboolean CG_TurnClips(const gentity_t* gent, turnState_t* st)
{
	const int set = gent->client->clientInfo.animFileIndex;
	const int anim = gent->client->ps.legsAnim;
	if (set < 0 || set >= level.numKnownAnimFileSets || anim < 0 || anim >= MAX_ANIMATIONS)
	{
		return qfalse;
	}
	const animation_t* mine = level.knownAnimFileSets[set].animations;
	if (st->forSet == set && st->forAnim == anim && st->forFirstFrame == mine[anim].firstFrame)
	{
		return st->left >= 0 ? qtrue : qfalse;
	}
	st->forSet = set;
	st->forAnim = anim;
	st->forFirstFrame = mine[anim].firstFrame;
	st->left = st->right = -1;

	// DH 2026-12-02 (his video 23:18, "beim schiessen im stand bewegen sich die beine nicht mit wenn ich mich drehe"): a
	// gun stance's shot, reload and recharge clips begin and end in the stance and stand as it stands - they take the
	// stance's turn clips. (They were no stances here: while he fired, his legs slid round with the view.)
	const int gun_stance = PM_GunStanceOfClip(anim);
	const int stands_as = gun_stance >= 0 && gun_stance < MAX_ANIMATIONS && mine[gun_stance].numFrames > 0 ? gun_stance : anim;

	// The table names the stances of the Master set. A character with a style plays that style's copy of the set
	// ("_humanoid@ANI"), in which the base stance has the style's frames: the row is found by the frames.
	const char* name = level.knownAnimFileSets[set].filename;
	const qboolean on_master = Q_stricmp(name, MD_MASTER_HUMANOID_DIR) ? qfalse : qtrue;
	if (!on_master && Q_stricmpn(name, "_humanoid@", 10))
	{
		return qfalse; // a model with a skeleton of its own
	}
	const animation_t* master = on_master ? mine : nullptr;
	for (int i = 0; !master && i < level.numKnownAnimFileSets; i++)
	{
		if (!Q_stricmp(level.knownAnimFileSets[i].filename, MD_MASTER_HUMANOID_DIR))
		{
			master = level.knownAnimFileSets[i].animations;
		}
	}
	if (!master || mine[anim].numFrames <= 0)
	{
		return qfalse;
	}
	const turnStance_t* found = nullptr;
	for (const turnStance_t& row : cg_turnStances)
	{
		if (row.stance == stands_as && on_master)
		{
			found = &row;
			break;
		}
		if (!on_master && !found && master[row.stance].numFrames > 0 && master[row.stance].firstFrame == mine[stands_as].firstFrame
			&& master[row.stance].numFrames == mine[stands_as].numFrames)
		{
			found = &row;
		}
	}
	if (!found || mine[found->left].numFrames < 2 || mine[found->right].numFrames < 2)
	{
		return qfalse; // not a stance - or a set without the clips (an older Master)
	}
	st->left = found->left;
	st->right = found->right;
	return qtrue;
}

// how much of a step is done at 'frame' of its clip (0 .. 1), by the clip's own curve
static float CG_TurnCurve(const int dir, const float frame)
{
	const float* curve = dir > 0 ? cg_turnCurveLeft : cg_turnCurveRight;
	const int count = static_cast<int>(dir > 0 ? sizeof(cg_turnCurveLeft) / sizeof(cg_turnCurveLeft[0])
		: sizeof(cg_turnCurveRight) / sizeof(cg_turnCurveRight[0]));
	if (count < 2 || !curve[count - 1])
	{
		return 1.0f;
	}
	const float f = frame < 0.0f ? 0.0f : frame > count - 1 ? static_cast<float>(count - 1) : frame;
	const int i = static_cast<int>(f);
	const int j = i + 1 < count ? i + 1 : i;
	return (curve[i] + (curve[j] - curve[i]) * (f - static_cast<float>(i))) / curve[count - 1];
}

// The hips bone takes the legs' own animation (the root bone's) as it stands right now, frame for frame. 'blend_ms' 0:
// at once - a blend needs an animation to blend FROM; else blended from what the hips play. qfalse: could not be read
static qboolean CG_TurnHipsToLegs(const gentity_t* gent, CGhoul2Info* ghl, const int blend_ms, int* first_out)
{
	float frame = 0.0f, speed = 0.0f;
	int first = 0, last = 0, flags = 0;
	if (gent->rootBone < 0 || !gi.G2API_GetBoneAnimIndex(ghl, gent->rootBone, cg.time, &frame, &first, &last, &flags, &speed, cgs.model_draw)
		|| last <= first)
	{
		return qfalse;
	}
	frame = frame < static_cast<float>(first) ? static_cast<float>(first) : frame > static_cast<float>(last - 1) ? static_cast<float>(last - 1) : frame;
	// only the root's animation flags: G2API_GetBoneAnimIndex gives all of the bone's flags and G2API_SetBoneAnimIndex
	// keeps whatever it is given - an angles flag of the root (BONE_ANGLES_POSTMULT) on the hips made the renderer use
	// their matrix as a rotation, and that matrix may hold the foot IK numbers (BONE_FOOT_IK), not a rotation: the bones
	// below the hips were thrown far away (seen in MP, codemp CG_TurnPelvisToLegs; the same here)
	flags &= BONE_ANIM_TOTAL & ~BONE_ANIM_BLEND;
	gi.G2API_SetBoneAnimIndex(ghl, gent->hipsBone, first, last, blend_ms > 0 ? flags | BONE_ANIM_BLEND : flags, speed, cg.time, frame, blend_ms);
	if (first_out)
	{
		*first_out = first;
	}
	return qtrue;
}

// qtrue: the figure stands and its legs are held - '*yaw' is where they stand
static qboolean CG_TurnInPlace(centity_t* cent, float* yaw)
{
	static qboolean registered = qfalse;
	if (!registered)
	{
		cgi_Cvar_Register(&cg_turnInPlace, "cg_turnInPlace", "1", CVAR_ARCHIVE);
		cgi_Cvar_Register(&cg_turnInPlaceStart, "cg_turnInPlaceStart", "60", 0);
		cgi_Cvar_Register(&cg_turnInPlaceMax, "cg_turnInPlaceMax", "80", 0);
		cgi_Cvar_Register(&cg_turnInPlaceDebug, "cg_turnInPlaceDebug", "0", 0);
		cgi_Cvar_Register(&cg_turnInPlaceBlend, "cg_turnInPlaceBlend", "1", 0);
		registered = qtrue;
	}
	gentity_t* gent = cent->gent;
	const int num = cent->currentState.number;
	if (!gent || !gent->client || num < 0 || num >= MAX_GENTITIES || gent->playerModel < 0
		|| gent->playerModel >= static_cast<int>(gent->ghoul2.size()))
	{
		return qfalse;
	}
	if (num == 0)
	{
		cgi_Cvar_Update(&cg_turnInPlace);
		cgi_Cvar_Update(&cg_turnInPlaceStart);
		cgi_Cvar_Update(&cg_turnInPlaceMax);
		cgi_Cvar_Update(&cg_turnInPlaceDebug);
		cgi_Cvar_Update(&cg_turnInPlaceBlend);
	}
	const int blend_in = cg_turnInPlaceBlend.integer ? TURN_BLEND_IN_MS : 0;
	const int blend_out = cg_turnInPlaceBlend.integer ? TURN_BLEND_OUT_MS : 0;
	turnState_t& st = cg_turnState[num];
	CGhoul2Info* ghl = &gent->ghoul2[gent->playerModel];
	const playerState_t& ps = gent->client->ps;
	if (!st.callTime || cg.time < st.callTime || cg.time - st.callTime > 250)
	{
		// This figure was not looked at a moment ago: a new map, a loaded game (the time goes back), another figure
		// with this number, or it was out of sight. What is remembered is not its own - and a game saved in the
		// middle of a step comes back with the step's clip still on its hips bone (bone animations are saved, this
		// state is not): its legs would stay in the clip's pose for good.
		int first = 0, last = 0;
		if (gent->hipsBone >= 0 && !cg_turnAnims.integer && gi.G2API_GetAnimRangeIndex(ghl, gent->hipsBone, &first, &last))
		{
			gi.G2API_StopBoneAnimIndex(ghl, gent->hipsBone);
			if (cg_turnInPlaceDebug.integer)
			{
				Com_Printf("turn in place: entity %d came with a clip on its hips bone (frames %d - %d), taken off\n", num, first, last);
			}
		}
		st.dir = 0;
		st.lastTime = 0;
		st.forSet = -1;
		st.ending = qfalse;
		st.outUntil = 0;
	}
	st.callTime = cg.time;
	if (st.outUntil)
	{
		// a blend back into the legs' animation: when it is over the hips play what the legs play, and are given back.
		// (The legs' animation has changed meanwhile: given back at once.)
		int first = 0, last = 0;
		const qboolean same = gent->rootBone >= 0 && gi.G2API_GetAnimRangeIndex(ghl, gent->rootBone, &first, &last) && first == st.outFirst
			? qtrue : qfalse;
		if (!same || cg.time >= st.outUntil || cg.time + 2000 < st.outUntil)
		{
			gi.G2API_StopBoneAnimIndex(ghl, gent->hipsBone);
			st.outUntil = 0;
		}
	}
	const qboolean stands = cg_turnInPlace.integer && (cg_turnInPlace.integer != 2 || num == 0) && !in_camera && gent->health > 0
		&& gent->hipsBone >= 0 && ps.groundEntityNum != ENTITYNUM_NONE && fabsf(ps.velocity[0]) < 1.0f && fabsf(ps.velocity[1]) < 1.0f
		&& CG_TurnClips(gent, &st) ? qtrue : qfalse;
	if (!stands)
	{
		if (st.dir || st.ending)
		{
			// he walks off in the middle of a step: the hips go back to the legs' animation - blended from the step's pose
			if (blend_out && gent->hipsBone >= 0 && gent->health > 0 && CG_TurnHipsToLegs(gent, ghl, blend_out, &st.outFirst))
			{
				st.outUntil = cg.time + blend_out + 30;
			}
			else if (gent->hipsBone >= 0)
			{
				gi.G2API_StopBoneAnimIndex(ghl, gent->hipsBone);
			}
		}
		st.dir = 0;
		st.ending = qfalse;
		st.lastTime = 0;
		return qfalse;
	}

	const float view = cent->lerpAngles[YAW];
	if (!st.lastTime || cg.time < st.lastTime || cg.time - st.lastTime > 250)
	{
		// he has just come to stand: the legs stay as they were drawn last
		if (st.dir || st.ending)
		{
			gi.G2API_StopBoneAnimIndex(ghl, gent->hipsBone);
		}
		st.legsYaw = cent->pe.legs.yawAngle;
		st.dir = 0;
		st.ending = qfalse;
	}

	if (st.dir)
	{
		// where the clip is: its frame, read back from the hips bone
		float frame = 0.0f, speed = 0.0f;
		int first = 0, last = 0, flags = 0;
		if (gi.G2API_GetBoneAnimIndex(ghl, gent->hipsBone, cg.time, &frame, &first, &last, &flags, &speed, cgs.model_draw)
			&& first == st.clipFirst)
		{
			const float at = frame - static_cast<float>(st.clipFirst);
			// DH 2026-12-03 (Jace: "it's only missing quiet footsteps when the playermodels are turning"): the step's clip
			// plays on the hips bone only - the legs' animation stays the stance - so a turn had no footsteps. The clip's two
			// landings (TURN_STEPS, measured in each clip: the first frame a foot stands again after its swing) are played
			// as its frames pass them, quiet ones (FOOTSTEP_R / _L: the walk sounds). Not through animevents.cfg: single
			// player keeps 1000 events per block (the size is in the saved games), and the Master's LOWEREVENTS with a
			// style's own lines are about there already - 476 lines more would have been dropped.
			const int step_at = static_cast<int>(floorf(at));
			if (step_at != st.stepAt)
			{
				for (int k = 0; k < 2; k++)
				{
					if (st.stepFrame[k] > st.stepAt && st.stepFrame[k] <= step_at)
					{
						CG_PlayerFootsteps(cent, static_cast<footstepType_t>(st.stepFoot[k]));
						if (cg_turnInPlaceDebug.integer && num == 0)
						{
							Com_Printf("turn in place: footstep %s at frame %d of the clip\n", st.stepFoot[k] == FOOTSTEP_L ? "left" : "right", st.stepFrame[k]);
						}
					}
				}
				st.stepAt = step_at;
			}
			// how far the step goes: as far as he has looked round since it began, at most 90 degrees - never less than
			// it was going to be
			const float looked = AngleSubtract(view, st.fromYaw) * static_cast<float>(st.dir);
			if (looked > st.total)
			{
				st.total = looked > 90.0f ? 90.0f : looked;
			}
			st.legsYaw = st.fromYaw + static_cast<float>(st.dir) * st.total * CG_TurnCurve(st.dir, at);
			if (at >= static_cast<float>(st.clipFrames - 1) - 0.01f)
			{
				// the clip's last frame: the step is done. The hips still hold its pose - the next step is blended from
				// it, or (below) it is blended back into the stance
				st.legsYaw = st.fromYaw + static_cast<float>(st.dir) * st.total;
				st.dir = 0;
				st.ending = qtrue;
				if (cg_turnInPlaceDebug.integer && num == 0)
				{
					Com_Printf("turn in place: step done, legs %.0f view %.0f\n", st.legsYaw, view);
				}
			}
		}
		else
		{
			st.dir = 0; // (something else took the hips bone: the legs stay where they have come to)
		}
	}

	float start_at = cg_turnInPlaceStart.value;
	start_at = start_at < 20.0f ? 20.0f : start_at > 90.0f ? 90.0f : start_at;
	if (!st.dir)
	{
		const float off = AngleSubtract(view, st.legsYaw);
		if (fabsf(off) > start_at)
		{
			const int clip = off > 0.0f ? st.left : st.right;
			const animation_t& anim = level.knownAnimFileSets[gent->client->clientInfo.animFileIndex].animations[clip];
			if (anim.numFrames >= 2 && anim.frameLerp)
			{
				st.dir = off > 0.0f ? 1 : -1;
				st.fromYaw = st.legsYaw;
				st.total = fabsf(off) > 90.0f ? 90.0f : fabsf(off);
				st.clipFirst = anim.firstFrame;
				st.clipFrames = anim.numFrames;
				st.stepAt = -1;
				st.stepFrame[0] = st.stepFrame[1] = -1;
				for (const turnSteps_t& row : cg_turnSteps)
				{
					if (row.clip == clip)
					{
						st.stepFrame[0] = row.frameA;
						st.stepFoot[0] = row.footA;
						st.stepFrame[1] = row.frameB;
						st.stepFoot[1] = row.footB;
						break;
					}
				}
				if (blend_in && !st.ending && !st.outUntil)
				{
					// (the hips play nothing of their own yet, and a blend needs an animation to blend FROM: they take the
					// legs' own animation first, as it stands right now)
					CG_TurnHipsToLegs(gent, ghl, 0, nullptr);
				}
				gi.G2API_SetBoneAnimIndex(ghl, gent->hipsBone, anim.firstFrame, anim.firstFrame + anim.numFrames,
					blend_in ? BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND : BONE_ANIM_OVERRIDE_FREEZE,
					50.0f / fabsf(static_cast<float>(anim.frameLerp)) * PM_GetTimeScaleMod(gent), cg.time, -1, blend_in);
				st.ending = qfalse;
				st.outUntil = 0;
				if (cg_turnInPlaceDebug.integer && num == 0)
				{
					Com_Printf("turn in place: step %s, legs %.0f view %.0f, clip %d (%d frames)\n", st.dir > 0 ? "left" : "right", st.legsYaw, view,
						clip, anim.numFrames);
				}
			}
		}
	}

	if (st.ending)
	{
		// the step is done and no other follows it: the hips go back into the legs' own animation, blended
		if (blend_out && CG_TurnHipsToLegs(gent, ghl, blend_out, &st.outFirst))
		{
			st.outUntil = cg.time + blend_out + 30;
		}
		else
		{
			gi.G2API_StopBoneAnimIndex(ghl, gent->hipsBone);
		}
		st.ending = qfalse;
	}

	// he turns faster than the legs step: they are dragged along
	float most = cg_turnInPlaceMax.value;
	most = most < start_at + 5.0f ? start_at + 5.0f : most;
	const float off = AngleSubtract(view, st.legsYaw);
	if (fabsf(off) > most)
	{
		const float pull = off > 0.0f ? off - most : off + most;
		st.legsYaw += pull;
		st.fromYaw += pull;
	}
	st.legsYaw = AngleNormalize360(st.legsYaw);
	st.fromYaw = AngleNormalize360(st.fromYaw);
	*yaw = st.legsYaw;
	st.lastTime = cg.time;
	return qtrue;
}

extern qboolean G_JoltRagged(const gentity_t* ent);

static void CG_G2PlayerAngles(centity_t* cent, vec3_t legs[3], vec3_t angles)
{
	vec3_t thoracic_angles = { 0, 0, 0 }; //legsAngles, torsoAngles,
	vec3_t look_angles = {}, view_angles = {};
	float look_angle_speed = LOOK_TALKING_SPEED; //shut up the compiler
	qboolean looking = qfalse;

	if (cent->gent
		&& (cent->gent->flags & FL_NO_ANGLES
			|| cent->gent->client && cent->gent->client->ps.stasisTime > cg.time))
	{
		//flatten out all bone angles we might have been overriding
		cent->lerpAngles[PITCH] = cent->lerpAngles[ROLL] = 0;
		VectorCopy(cent->lerpAngles, angles);

		BG_G2SetBoneAngles(cent, cent->gent->craniumBone, vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, cgs.model_draw);
		BG_G2SetBoneAngles(cent, cent->gent->cervicalBone, vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, cgs.model_draw);
		BG_G2SetBoneAngles(cent, cent->gent->thoracicBone, vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, cgs.model_draw);

		cent->pe.torso.pitchAngle = 0;
		cent->pe.torso.yawAngle = 0;
		BG_G2SetBoneAngles(cent, cent->gent->upperLumbarBone, vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, cgs.model_draw);
		BG_G2SetBoneAngles(cent, cent->gent->lowerLumbarBone, vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, cgs.model_draw);

		cent->pe.legs.pitchAngle = angles[0];
		cent->pe.legs.yawAngle = angles[1];
		if (cent->gent->client)
		{
			cent->gent->client->renderInfo.legsYaw = angles[1];
		}
		AnglesToAxis(angles, legs);
		return;
	}
	if (cent->gent
		&& (cent->gent->flags & FL_NO_ANGLES
			|| cent->gent->client && cent->gent->client->ps.stasisJediTime > cg.time))
	{
		//flatten out all bone angles we might have been overriding
		cent->lerpAngles[PITCH] = cent->lerpAngles[ROLL] = 0;
		VectorCopy(cent->lerpAngles, angles);

		BG_G2SetBoneAngles(cent, cent->gent->craniumBone, vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, cgs.model_draw);
		BG_G2SetBoneAngles(cent, cent->gent->cervicalBone, vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, cgs.model_draw);
		BG_G2SetBoneAngles(cent, cent->gent->thoracicBone, vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, cgs.model_draw);

		cent->pe.torso.pitchAngle = 0;
		cent->pe.torso.yawAngle = 0;
		BG_G2SetBoneAngles(cent, cent->gent->upperLumbarBone, vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, cgs.model_draw);
		BG_G2SetBoneAngles(cent, cent->gent->lowerLumbarBone, vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, cgs.model_draw);

		cent->pe.legs.pitchAngle = angles[0];
		cent->pe.legs.yawAngle = angles[1];
		if (cent->gent->client)
		{
			cent->gent->client->renderInfo.legsYaw = angles[1];
		}
		AnglesToAxis(angles, legs);
		return;
	}
	if (cent->gent && G_JoltRagged(cent->gent))
	{
		// a ragdoll of the physics world (dead, or knocked down alive - g_main.cpp G_RagFall): its spine is turned as its
		// parts lie (G_JoltRagDraw) - not set straight here, nor turned where he looks. The
		// model is turned by its yaw only, as the server's traces put it (sv_world.cpp: legsYaw) - the parts' turns are
		// drawn against that, a blade meets the limbs where they are drawn
		VectorSet(angles, 0.0f, cent->lerpAngles[YAW], 0.0f);
		cent->pe.torso.pitchAngle = 0;
		cent->pe.torso.yawAngle = 0;
		cent->pe.legs.pitchAngle = angles[0];
		cent->pe.legs.yawAngle = angles[1];
		if (cent->gent->client)
		{
			cent->gent->client->renderInfo.legsYaw = angles[1];
		}
		AnglesToAxis(angles, legs);
		return;
	}
	// Dead entity
	if (cent->gent && cent->gent->health <= 0)
	{
		if (cent->gent->hipsBone != -1)
		{
			gi.G2API_StopBoneAnimIndex(&cent->gent->ghoul2[cent->gent->playerModel], cent->gent->hipsBone);
		}

		VectorCopy(cent->lerpAngles, angles);

		BG_G2SetBoneAngles(cent, cent->gent->craniumBone, vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, cgs.model_draw);
		BG_G2SetBoneAngles(cent, cent->gent->cervicalBone, vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, cgs.model_draw);
		BG_G2SetBoneAngles(cent, cent->gent->thoracicBone, vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, cgs.model_draw);

		cent->pe.torso.pitchAngle = 0;
		cent->pe.torso.yawAngle = 0;
		BG_G2SetBoneAngles(cent, cent->gent->upperLumbarBone, vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, cgs.model_draw);
		BG_G2SetBoneAngles(cent, cent->gent->lowerLumbarBone, vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, cgs.model_draw);

		cent->pe.legs.pitchAngle = angles[0];
		cent->pe.legs.yawAngle = angles[1];
		if (cent->gent->client)
		{
			cent->gent->client->renderInfo.legsYaw = angles[1];
		}
		AnglesToAxis(angles, legs);
		return;
	}

	if (cent->gent && cent->gent->client
		&& cent->gent->client->NPC_class != CLASS_GONK
		&& cent->gent->client->NPC_class != CLASS_INTERROGATOR
		&& cent->gent->client->NPC_class != CLASS_SENTRY
		&& cent->gent->client->NPC_class != CLASS_PROBE
		&& cent->gent->client->NPC_class != CLASS_R2D2
		&& cent->gent->client->NPC_class != CLASS_R5D2
		&& (cent->gent->client->NPC_class != CLASS_ATST || !cent->gent->s.number))
	{
		vec3_t trailing_legs_angles = { 0.0f, 0.0f, 0.0f };
		// If we are rendering third person, we should just force the player body to always fully face
		//	whatever way they are looking, otherwise, you can end up with gun shots coming off of the
		//	gun at angles that just look really wrong.

		//NOTENOTE: shots are coming out of the gun at ridiculous angles. The head & torso
		//should pitch *some* when looking up and down...
		VectorCopy(cent->lerpAngles, angles);
		angles[PITCH] = 0;

		if (cent->gent->client)
		{
			if (cent->gent->client->NPC_class != CLASS_ATST)
			{
				if (!PM_SpinningSaberAnim(cent->currentState.legsAnim))
				{
					//don't turn legs if in a spinning saber transition
					//FIXME: use actual swing/clamp tolerances?
					if (cent->gent->client->ps.groundEntityNum != ENTITYNUM_NONE && !PM_InRoll(&cent->gent->client->ps)
						&& PM_StrafeAnim(cent->gent->client->ps.legsAnim))
					{
						// a side step: the animation steps to the side, the legs turn only by how far the move is off his side
						CG_StrafeLegsYaw(cent, &angles[YAW]);
						cg_strafeLegsTime[cent->currentState.number] = cg.time;
					}
					else if (cent->gent->client->ps.groundEntityNum != ENTITYNUM_NONE && !PM_InRoll(&cent->gent->client->ps)
						&& cg_strafeLegsTime[cent->currentState.number] && cg.time >= cg_strafeLegsTime[cent->currentState.number]
						&& cg.time - cg_strafeLegsTime[cent->currentState.number] < 500
						&& !PM_WalkingAnim(cent->gent->client->ps.legsAnim) && !PM_RunningAnim(cent->gent->client->ps.legsAnim))
					{
						// stopping out of a side step: the legs stay to the front - turned into the slide (as for a stop out of a
						// run) they swung 60 degrees out and back while he came to a halt
						CG_PlayerLegsYawFromMovement(cent, vec3_origin, &angles[YAW], cent->lerpAngles[YAW], -60, 60, qtrue);
					}
					else if (cent->gent->client->ps.groundEntityNum != ENTITYNUM_NONE && !PM_InRoll(&cent->gent->client->ps))
					{
						//on the ground
						CG_PlayerLegsYawFromMovement(cent, cent->gent->client->ps.velocity, &angles[YAW],
							cent->lerpAngles[YAW], -60, 60, qtrue);
					}
					else
					{
						//face legs to front
						CG_PlayerLegsYawFromMovement(cent, vec3_origin, &angles[YAW], cent->lerpAngles[YAW], -60, 60,
							qtrue);
					}
				}
			}
		}

		// DH 2026-12-02 - turn in place: standing still the legs stay where they stand while he looks round, and step
		// round with a turn clip when the view is far enough off them (CG_TurnInPlace)
		const qboolean turn_in_place = cent->gent->client->NPC_class != CLASS_ATST ? CG_TurnInPlace(cent, &angles[YAW]) : qfalse;

		VectorCopy(cent->lerpAngles, view_angles);
		view_angles[YAW] = view_angles[ROLL] = 0;
		if (cent->gent && cent->gent->client && cent->gent->client->NPC_class == CLASS_RANCOR)
		{
			//rancor uses full pitch
			if (cent->gent->count)
			{
				//don't look up or down at enemy when he's in your hand...
				view_angles[PITCH] = 0.0f;
			}
			else if (cent->gent->enemy)
			{
				if (cent->gent->enemy->s.solid == SOLID_BMODEL)
				{
					//don't look up or down at architecture?
					view_angles[PITCH] = 0.0f;
				}
				else if (cent->gent->client->ps.legsAnim == BOTH_MELEE1)
				{
					//don't look up or down when smashing the ground
					view_angles[PITCH] = 0.0f;
				}
				else
				{
					vec3_t e_dir = {}, e_angles = {}, look_from = {};
					VectorCopy(cent->lerpOrigin, look_from);
					look_from[2] += cent->gent->maxs[2] * 0.6f;
					VectorSubtract(cg_entities[cent->gent->enemy->s.number].lerpOrigin, look_from, e_dir);
					vectoangles(e_dir, e_angles);
					view_angles[PITCH] = AngleNormalize180(e_angles[0]);
					if ((cent->gent->client->ps.legsAnim == BOTH_ATTACK2 || cent->gent->client->ps.legsAnim == BOTH_ATTACK2_CLO || cent->gent->client->ps.legsAnim == BOTH_ATTACK2_JANGO))
					{
						//swinging at something on the ground
						if (view_angles[PITCH] > 0.0f)
						{
							//don't look down
							view_angles[PITCH] = 0.0f;
						}
					}
					else if ((cent->gent->client->ps.legsAnim == BOTH_ATTACK4 || cent->gent->client->ps.legsAnim == BOTH_ATTACK3_BDROID))
					{
						//in breath attack anim
						if (view_angles[PITCH] > 0.0f)
						{
							//don't look down
							view_angles[PITCH] = 0.0f;
						}
						else
						{
							//exaggerate looking up
							view_angles[PITCH] *= 2.0f;
						}
					}
					else if (view_angles[PITCH] > 0.0f)
					{
						//reduce looking down
						view_angles[PITCH] *= 0.5f;
					}
				}
			}
			else
			{
				view_angles[PITCH] = 0.0f;
			}
		}
		else
		{
			view_angles[PITCH] *= 0.5;
		}
		VectorCopy(view_angles, look_angles);

		if (cent->gent && cent->gent->client && cent->gent->client->NPC_class == CLASS_ATST)
		{
			look_angles[YAW] = 0;
			BG_G2SetBoneAngles(cent, cent->gent->craniumBone, look_angles, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
				NEGATIVE_Z, cgs.model_draw);
			VectorCopy(view_angles, look_angles);
		}
		else
		{
			vec3_t ll_angles = {};
			vec3_t ul_angles = {};
			if (cg_turnAnims.integer && !turn_in_place && !in_camera && cent->gent->hipsBone >= 0)
			{
				//override the hips bone with a turn anim when turning
				//and clear it when we're not... does blend from and to parent actually work?
				int startFrame = 0, endFrame = 0;
				const qboolean animating_hips = gi.G2API_GetAnimRangeIndex(
					&cent->gent->ghoul2[cent->gent->playerModel], cent->gent->hipsBone, &startFrame, &endFrame);

				//FIXME: make legs lag behind when turning in place, only play turn anim when legs have to catch up
				if (angles[YAW] == cent->pe.legs.yawAngle)
				{
					gi.G2API_StopBoneAnimIndex(&cent->gent->ghoul2[cent->gent->playerModel], cent->gent->hipsBone);
				}
				else if (VectorCompare(vec3_origin, cent->gent->client->ps.velocity))
				{
					//FIXME: because of LegsYawFromMovement, we play the turnAnims when we stop running, which looks really bad.
					const int turn_anim = PM_TurnAnimForLegsAnim(cent->gent, cent->gent->client->ps.legsAnim);
					if (turn_anim != -1 && cent->gent->health > 0)
					{
						const animation_t* animations = level.knownAnimFileSets[cent->gent->client->clientInfo.
							animFileIndex].animations;

						if (!animating_hips || animations[turn_anim].firstFrame != startFrame)
							// only set the anim if we aren't going to do the same animation again
						{
							const float animSpeed = 50.0f / animations[turn_anim].frameLerp * PM_GetTimeScaleMod(
								cent->gent);

							gi.G2API_SetBoneAnimIndex(&cent->gent->ghoul2[cent->gent->playerModel],
								cent->gent->hipsBone,
								animations[turn_anim].firstFrame,
								animations[turn_anim].firstFrame + animations[turn_anim].
								numFrames,
								BONE_ANIM_OVERRIDE_LOOP
								/*|BONE_ANIM_OVERRIDE_FREEZE|BONE_ANIM_BLEND*/, animSpeed,
								cg.time, -1, 100);
						}
					}
					else
					{
						gi.G2API_StopBoneAnimIndex(&cent->gent->ghoul2[cent->gent->playerModel], cent->gent->hipsBone);
					}
				}
				else
				{
					gi.G2API_StopBoneAnimIndex(&cent->gent->ghoul2[cent->gent->playerModel], cent->gent->hipsBone);
				}
			}

			CG_G2ClientSpineAngles(cent, view_angles, angles, thoracic_angles, ul_angles, ll_angles);
		}

		if (cent->gent->client && cent->gent->client->NPC_class == CLASS_ATST)
		{
			CG_ATSTLegsYaw(cent, trailing_legs_angles);
			AnglesToAxis(trailing_legs_angles, legs);
			angles[YAW] = trailing_legs_angles[YAW];
		}
		// either riding a vehicle or we are a vehicle
		if (cent->gent && cent->gent->client && cent->gent->client->NPC_class == CLASS_VEHICLE)
		{
			//you are a vehicle, just use your lerpAngles which comes from m_vOrientation
			cent->pe.legs.yawing = qfalse;
			cent->pe.legs.yawAngle = cent->lerpAngles[YAW];
			if (cent->gent->client)
			{
				cent->gent->client->renderInfo.legsYaw = cent->lerpAngles[YAW];
			}
			if (cent->gent->m_pVehicle && cent->gent->m_pVehicle->m_pVehicleInfo
				&& cent->gent->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
			{
				//a walker stands level at its yaw, only its head looks up and down (a bone, set in the vehicle's
				//Update), as in MP. The whole model used to tip over with the pilot's view, its feet the pivot.
				const vec3_t walker_angles = { 0.0f, cent->lerpAngles[YAW], 0.0f };
				AnglesToAxis(walker_angles, legs);
			}
			else
			{
				AnglesToAxis(cent->lerpAngles, legs);
			}
			if (cent->gent->m_pVehicle)
			{
				if (cent->gent->m_pVehicle->m_pVehicleInfo)
				{
					if (cent->gent->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER || cent->gent->m_pVehicle->
						m_pVehicleInfo->type == VH_SPEEDER)
					{
						VectorCopy(cent->lerpAngles, angles);
					}
				}
			}
		}
		else if (G_IsRidingVehicle(cent->gent))
		{
			//riding a vehicle, get the vehicle's lerpAngles (which comes from m_vOrientation)
			cent->pe.legs.yawing = qfalse;
			cent->pe.legs.yawAngle = cg_entities[cent->gent->owner->s.number].lerpAngles[YAW];
			if (cent->gent->client)
			{
				cent->gent->client->renderInfo.legsYaw = cg_entities[cent->gent->owner->s.number].lerpAngles[YAW];
			}
			AnglesToAxis(cg_entities[cent->gent->owner->s.number].lerpAngles, legs);
		}
		else
		{
			//set the legs.yawing field so we play the turning anim when turning in place
			if (angles[YAW] == cent->pe.legs.yawAngle)
			{
				cent->pe.legs.yawing = qfalse;
			}
			else
			{
				cent->pe.legs.yawing = qtrue;
			}
			cent->pe.legs.yawAngle = angles[YAW];
			if (cent->gent->client)
			{
				cent->gent->client->renderInfo.legsYaw = angles[YAW];
			}
			if ((cent->gent->client->ps.eFlags & EF_FORCE_GRIPPED || cent->gent->client->ps.eFlags &
				EF_FORCE_GRASPED
				|| (cent->gent->client->NPC_class == CLASS_BOBAFETT || cent->gent->client->NPC_class == CLASS_MANDO
					|| cent->gent->client->NPC_class == CLASS_ROCKETTROOPER) && cent->gent->client->moveType ==
				MT_FLYSWIM)
				&& cent->gent->client->ps.groundEntityNum == ENTITYNUM_NONE)
			{
				vec3_t cent_fwd = {}, centRt = {};
				float div_factor = 1.0f;
				if ((cent->gent->client->NPC_class == CLASS_BOBAFETT || cent->gent->client->NPC_class == CLASS_MANDO ||
					cent->gent->client->NPC_class == CLASS_ROCKETTROOPER)
					&& cent->gent->client->moveType == MT_FLYSWIM)
				{
					div_factor = 3.0f;
				}

				AngleVectors(cent->lerpAngles, cent_fwd, centRt, nullptr);
				angles[PITCH] = AngleNormalize180(
					DotProduct(cent->gent->client->ps.velocity, cent_fwd) / (2 * div_factor));
				if (angles[PITCH] > 90)
				{
					angles[PITCH] = 90;
				}
				else if (angles[PITCH] < -90)
				{
					angles[PITCH] = -90;
				}
				angles[ROLL] =
					AngleNormalize180(DotProduct(cent->gent->client->ps.velocity, centRt) / (10 * div_factor));
				if (angles[ROLL] > 90)
				{
					angles[ROLL] = 90;
				}
				else if (angles[ROLL] < -90)
				{
					angles[ROLL] = -90;
				}
			}
			AnglesToAxis(angles, legs);
		}

		//clamp relative to forward of cervical bone!
		if (cent->gent && cent->gent->client && cent->gent->client->NPC_class == CLASS_ATST)
		{
			vec3_t chest_angles = {};
			VectorCopy(vec3_origin, chest_angles);
		}
		else
		{
			//look at lookTarget!
			float looking_speed = 0.3f;
			looking = CG_CheckLookTarget(cent, look_angles, &looking_speed);
			//Now add head bob when talking
			const qboolean talking = CG_AddHeadBob(cent, look_angles);

			//NOTE: previously, lookAngleSpeed was always 0.25f for the player
			//Figure out how fast head should be turning
			if (cent->pe.torso.yawing || cent->pe.torso.pitching)
			{
				//If torso is turning, we want to turn head just as fast
				if (cent->gent->NPC)
				{
					look_angle_speed = cent->gent->NPC->stats.yawSpeed / 150; //about 0.33 normally
				}
				else
				{
					look_angle_speed = CG_SWINGSPEED;
				}
			}
			else if (talking)
			{
				//Slow for head bobbing
				look_angle_speed = LOOK_TALKING_SPEED;
			}
			else if (looking)
			{
				//Not talking, set it up for looking at enemy, CheckLookTarget will scale it down if neccessary
				look_angle_speed = looking_speed;
			}
			else if (cent->gent->client->renderInfo.lookingDebounceTime > cg.time)
			{
				//Not looking, not talking, head is returning from a talking head bob, use talking speed
				look_angle_speed = LOOK_TALKING_SPEED;
			}

			if (looking || talking)
			{
				//want to keep doing this lerp behavior for a full second after stopped looking (so don't snap)
				//we should have a relative look angle, normalized to 180
				cent->gent->client->renderInfo.lookingDebounceTime = cg.time + 1000;
			}
			else
			{
				//still have a relative look angle from above
			}

			if (cent->gent->client->NPC_class == CLASS_RANCOR)
			{
				//always use the viewAngles we calced
				VectorCopy(view_angles, look_angles);
			}
			CG_UpdateLookAngles(cent, look_angles, look_angle_speed, -50.0f, 50.0f, -70.0f, 70.0f, -30.0f, 30.0f);
		}

		if (cent->gent && cent->gent->client && cent->gent->client->NPC_class == CLASS_ATST)
		{
			VectorCopy(cent->lerpAngles, look_angles);
			look_angles[0] = look_angles[2] = 0;
			look_angles[YAW] -= trailing_legs_angles[YAW];
			BG_G2SetBoneAngles(cent, cent->gent->thoracicBone, look_angles, BONE_ANGLES_POSTMULT, POSITIVE_X,
				NEGATIVE_Y,
				NEGATIVE_Z, cgs.model_draw);
		}
		else
		{
			vec3_t neck_angles = {};
			vec3_t head_angles = {};
			vec3_t head_clamp_min_angles = { -25, -55, -10 }, head_clamp_max_angles = { 50, 50, 10 };
			CG_G2ClientNeckAngles(cent, look_angles, head_angles, neck_angles, thoracic_angles, head_clamp_min_angles,
				head_clamp_max_angles);
		}
		return;
	}
	// All other entities
	if (cent->gent && cent->gent->client)
	{
		if (cent->gent->client->NPC_class == CLASS_PROBE
			|| cent->gent->client->NPC_class == CLASS_R2D2
			|| cent->gent->client->NPC_class == CLASS_R5D2
			|| cent->gent->client->NPC_class == CLASS_RANCOR
			|| cent->gent->client->NPC_class == CLASS_WAMPA
			|| cent->gent->client->NPC_class == CLASS_ATST)
		{
			VectorCopy(cent->lerpAngles, angles);
			angles[PITCH] = 0;

			//FIXME: use actual swing/clamp tolerances?
			if (cent->gent->client->ps.groundEntityNum != ENTITYNUM_NONE)
			{
				//on the ground
				CG_PlayerLegsYawFromMovement(cent, cent->gent->client->ps.velocity, &angles[YAW], cent->lerpAngles[YAW],
					-60, 60, qtrue);
			}
			else
			{
				//face legs to front
				CG_PlayerLegsYawFromMovement(cent, vec3_origin, &angles[YAW], cent->lerpAngles[YAW], -60, 60, qtrue);
			}

			VectorCopy(cent->lerpAngles, view_angles);
			//			viewAngles[YAW] = viewAngles[ROLL] = 0;
			view_angles[PITCH] *= 0.5;
			VectorCopy(view_angles, look_angles);

			look_angles[1] = 0;

			if (cent->gent->client->NPC_class == CLASS_ATST)
			{
				//body pitch
				BG_G2SetBoneAngles(cent, cent->gent->thoracicBone, look_angles, BONE_ANGLES_POSTMULT, POSITIVE_X,
					NEGATIVE_Y, NEGATIVE_Z, cgs.model_draw);
			}

			VectorCopy(view_angles, look_angles);

			vec3_t trailing_legs_angles = { 0.0f, 0.0f, 0.0f };
			if (cent->gent && cent->gent->client && cent->gent->client->NPC_class == CLASS_ATST)
			{
				CG_ATSTLegsYaw(cent, trailing_legs_angles);
				AnglesToAxis(trailing_legs_angles, legs);
			}
			else
			{
				//FIXME: this needs to properly set the legs.yawing field so we don't erroneously play the turning anim, but we do play it when turning in place
				if (angles[YAW] == cent->pe.legs.yawAngle)
				{
					cent->pe.legs.yawing = qfalse;
				}
				else
				{
					cent->pe.legs.yawing = qtrue;
				}

				cent->pe.legs.yawAngle = angles[YAW];
				if (cent->gent->client)
				{
					cent->gent->client->renderInfo.legsYaw = angles[YAW];
				}
				AnglesToAxis(angles, legs);
			}
			{
				//look at lookTarget!
				//FIXME: snaps to side when lets go of lookTarget... ?
				float looking_speed = 0.3f;
				looking = CG_CheckLookTarget(cent, look_angles, &looking_speed);
				look_angles[PITCH] = look_angles[ROLL] = 0; //droids can't pitch or roll their heads
				if (looking)
				{
					//want to keep doing this lerp behavior for a full second after stopped looking (so don't snap)
					cent->gent->client->renderInfo.lookingDebounceTime = cg.time + 1000;
				}
			}
			if (cent->gent->client->renderInfo.lookingDebounceTime > cg.time)
			{
				//adjust for current body orientation
				look_angles[YAW] -= cent->pe.torso.yawAngle;
				look_angles[YAW] -= cent->pe.legs.yawAngle;

				//normalize
				look_angles[YAW] = AngleNormalize180(look_angles[YAW]);

				//slowly lerp to this new value
				//Remember last headAngles
				vec3_t old_look_angles = {};
				VectorCopy(cent->gent->client->renderInfo.lastHeadAngles, old_look_angles);
				if (VectorCompare(old_look_angles, look_angles) == qfalse)
				{
					//FIXME: This clamp goes off viewAngles,
					//but really should go off the tag_torso's axis[0] angles, no?
					look_angles[YAW] = old_look_angles[YAW] + (look_angles[YAW] - old_look_angles[YAW]) * cg.
						frameInterpolation * 0.25;
				}
				//Remember current lookAngles next time
				VectorCopy(look_angles, cent->gent->client->renderInfo.lastHeadAngles);
			}
			else
			{
				//Remember current lookAngles next time
				VectorCopy(look_angles, cent->gent->client->renderInfo.lastHeadAngles);
			}
			if (cent->gent->client->NPC_class == CLASS_ATST)
			{
				VectorCopy(cent->lerpAngles, look_angles);
				look_angles[0] = look_angles[2] = 0;
				look_angles[YAW] -= trailing_legs_angles[YAW];
			}
			else
			{
				look_angles[PITCH] = look_angles[ROLL] = 0;
				look_angles[YAW] -= cent->pe.legs.yawAngle;
			}
			if (cent->gent->client->NPC_class == CLASS_WAMPA)
			{
				Eorientations o_up = ORIGIN, o_rt = ORIGIN, o_fwd = ORIGIN;
				G_BoneOrientationsForClass(cent->gent->client->NPC_class, "cranium", &o_up, &o_rt, &o_fwd);
				BG_G2SetBoneAngles(cent, cent->gent->craniumBone, look_angles, BONE_ANGLES_POSTMULT, o_up, o_rt,
					o_fwd, cgs.model_draw);
			}
			else
			{
				BG_G2SetBoneAngles(cent, cent->gent->craniumBone, look_angles, BONE_ANGLES_POSTMULT, POSITIVE_X,
					NEGATIVE_Y, NEGATIVE_Z, cgs.model_draw);
			}
			//return;
		}
		else
			//if ( (cent->gent->client->NPC_class == CLASS_GONK ) || (cent->gent->client->NPC_class == CLASS_INTERROGATOR) || (cent->gent->client->NPC_class == CLASS_SENTRY) )
		{
			VectorCopy(cent->lerpAngles, angles);
			cent->pe.torso.pitchAngle = 0;
			cent->pe.torso.yawAngle = 0;
			cent->pe.legs.pitchAngle = angles[0];
			cent->gent->client->renderInfo.legsYaw = cent->pe.legs.yawAngle = angles[1];
			AnglesToAxis(angles, legs);
			//return;
		}
	}
}

static void CG_PlayerAngles(centity_t* cent, vec3_t legs[3], vec3_t torso[3], vec3_t head[3])
{
	vec3_t legs_angles = {}, torso_angles = {}, head_angles = {};
	vec3_t look_angles = {}, view_angles = {};
	float head_yaw_clamp_min = 0.0f, head_yaw_clamp_max = 0.0f;
	float head_pitch_clamp_min = 0.0f, head_pitch_clamp_max = 0.0f;
	float torso_yaw_swing_tol_min = 0.0f, torso_yaw_swing_tol_max = 0.0f;
	float torso_yaw_clamp_min = 0.0f, torso_yaw_clamp_max = 0.0f;
	float torso_pitch_swing_tol_min = 0.0f, torso_pitch_swing_tol_max = 0.0f;
	float torso_pitch_clamp_min = 0.0f, torso_pitch_clamp_max = 0.0f;
	float legs_yaw_swing_tol_min = 0.0f, legs_yaw_swing_tol_max = 0.0f;
	float max_yaw_speed = 0.0f, yaw_speed = 0.0f, looking_speed = 0.0f;
	float look_angle_speed = LOOK_TALKING_SPEED;

	// Basic safety: require valid cent, gent, client
	if (cent == NULL || cent->gent == NULL || cent->gent->client == NULL)
	{
		return;
	}

	// Local player third‑person / trueguns / saber/melee special case
	if ((cg.renderingThirdPerson ||
		(cg_trueguns.integer && (cg.zoomMode == qfalse)) ||
		cent->gent->client->ps.weapon == WP_SABER ||
		cent->gent->client->ps.weapon == WP_MELEE) &&
		cent->gent->s.number == 0)
	{
		VectorCopy(cent->lerpAngles, view_angles);

		view_angles[YAW] = 0.0f;
		view_angles[ROLL] = 0.0f;
		view_angles[PITCH] *= 0.5f;
		AnglesToAxis(view_angles, head);

		view_angles[PITCH] *= 0.75f;
		cent->pe.torso.pitchAngle = view_angles[PITCH];
		cent->pe.torso.yawAngle = view_angles[YAW];
		AnglesToAxis(view_angles, torso);

		VectorCopy(cent->lerpAngles, look_angles);
		look_angles[PITCH] = 0.0f;

		// Turn‑in‑place detection for legs
		if (look_angles[YAW] == cent->pe.legs.yawAngle)
		{
			cent->pe.legs.yawing = qfalse;
		}
		else
		{
			cent->pe.legs.yawing = qtrue;
		}

		// If moving, bias legs yaw toward movement direction
		if (cent->gent->client->ps.velocity[0] != 0.0f ||
			cent->gent->client->ps.velocity[1] != 0.0f)
		{
			const float move_yaw = vectoyaw(cent->gent->client->ps.velocity);
			look_angles[YAW] = cent->lerpAngles[YAW] + AngleDelta(cent->lerpAngles[YAW], move_yaw);
		}

		cent->pe.legs.yawAngle = look_angles[YAW];
		cent->gent->client->renderInfo.legsYaw = look_angles[YAW];

		AnglesToAxis(look_angles, legs);
		return;
	}

	// Non‑local player / NPC setup
	if (cent->currentState.clientNum != 0)
	{
		head_yaw_clamp_min = -cent->gent->client->renderInfo.headYawRangeLeft;
		head_yaw_clamp_max = cent->gent->client->renderInfo.headYawRangeRight;
		head_pitch_clamp_min = -cent->gent->client->renderInfo.headPitchRangeUp;
		head_pitch_clamp_max = cent->gent->client->renderInfo.headPitchRangeDown;

		torso_yaw_swing_tol_min = head_yaw_clamp_min * 0.3f;
		torso_yaw_swing_tol_max = head_yaw_clamp_max * 0.3f;
		torso_pitch_swing_tol_min = head_pitch_clamp_min * 0.5f;
		torso_pitch_swing_tol_max = head_pitch_clamp_max * 0.5f;

		torso_yaw_clamp_min = -cent->gent->client->renderInfo.torsoYawRangeLeft;
		torso_yaw_clamp_max = cent->gent->client->renderInfo.torsoYawRangeRight;
		torso_pitch_clamp_min = -cent->gent->client->renderInfo.torsoPitchRangeUp;
		torso_pitch_clamp_max = cent->gent->client->renderInfo.torsoPitchRangeDown;

		legs_yaw_swing_tol_min = torso_yaw_clamp_min * 0.5f;
		legs_yaw_swing_tol_max = torso_yaw_clamp_max * 0.5f;

		// Roff‑driven: lock body to head yaw
		if (cent->gent->next_roff_time != 0 &&
			cent->gent->next_roff_time >= cg.time)
		{
			head_yaw_clamp_min =
				head_yaw_clamp_max =
				torso_yaw_swing_tol_min =
				torso_yaw_swing_tol_max =
				torso_yaw_clamp_min =
				torso_yaw_clamp_max =
				legs_yaw_swing_tol_min =
				legs_yaw_swing_tol_max = 0.0f;
		}

		if (cent->gent->NPC != NULL)
		{
			yaw_speed = cent->gent->NPC->stats.yawSpeed / 150.0f;
		}
		else
		{
			yaw_speed = CG_SWINGSPEED;
		}
		max_yaw_speed = yaw_speed;
	}
	else
	{
		// Local player default clamps
		head_yaw_clamp_min = -70.0f;
		head_yaw_clamp_max = 70.0f;
		head_pitch_clamp_min = -90.0f;
		head_pitch_clamp_max = 90.0f;

		torso_yaw_swing_tol_min = -90.0f;
		torso_yaw_swing_tol_max = 90.0f;
		torso_pitch_swing_tol_min = -90.0f;
		torso_pitch_swing_tol_max = 90.0f;

		torso_yaw_clamp_min = -90.0f;
		torso_yaw_clamp_max = 90.0f;
		torso_pitch_clamp_min = -90.0f;
		torso_pitch_clamp_max = 90.0f;

		legs_yaw_swing_tol_min = -90.0f;
		legs_yaw_swing_tol_max = 90.0f;

		yaw_speed = CG_SWINGSPEED;
		max_yaw_speed = CG_SWINGSPEED;
	}

	if (yaw_speed <= 0.0f)
	{
		yaw_speed = 0.5f;
	}
	looking_speed = yaw_speed;

	VectorCopy(cent->lerpAngles, head_angles);
	head_angles[YAW] = AngleNormalize360(head_angles[YAW]);
	VectorClear(legs_angles);
	VectorClear(torso_angles);

	// --------- yaw: legs ---------

	legs_angles[YAW] = head_angles[YAW];

	if ((cent->gent->client->renderInfo.renderFlags & RF_LOCKEDANGLE) != 0)
	{
		cent->gent->client->renderInfo.legsYaw = cent->pe.legs.yawAngle =
			cent->gent->client->renderInfo.lockYaw;
		cent->pe.legs.yawing = qfalse;
		legs_angles[YAW] = cent->pe.legs.yawAngle;
	}
	else
	{
		qboolean always_face = qfalse;

		if (cent->gent != NULL && cent->gent->health > 0)
		{
			if (cent->gent->enemy != NULL)
			{
				always_face = qtrue;
			}

			if (CG_PlayerLegsYawFromMovement(
				cent,
				cent->gent->client->ps.velocity,
				&legs_angles[YAW],
				head_angles[YAW],
				torso_yaw_clamp_min,
				torso_yaw_clamp_max,
				always_face) == qtrue)
			{
				if (legs_angles[YAW] == cent->pe.legs.yawAngle)
				{
					cent->pe.legs.yawing = qfalse;
				}
				else
				{
					cent->pe.legs.yawing = qtrue;
				}

				cent->pe.legs.yawAngle = legs_angles[YAW];
				cent->gent->client->renderInfo.legsYaw = legs_angles[YAW];
			}
			else
			{
				CG_SwingAngles(
					legs_angles[YAW],
					legs_yaw_swing_tol_min,
					legs_yaw_swing_tol_max,
					torso_yaw_clamp_min,
					torso_yaw_clamp_max,
					max_yaw_speed,
					&cent->pe.legs.yawAngle,
					&cent->pe.legs.yawing);

				legs_angles[YAW] = cent->pe.legs.yawAngle;
				cent->gent->client->renderInfo.legsYaw = legs_angles[YAW];
			}
		}
		else
		{
			CG_SwingAngles(
				legs_angles[YAW],
				legs_yaw_swing_tol_min,
				legs_yaw_swing_tol_max,
				torso_yaw_clamp_min,
				torso_yaw_clamp_max,
				max_yaw_speed,
				&cent->pe.legs.yawAngle,
				&cent->pe.legs.yawing);

			legs_angles[YAW] = cent->pe.legs.yawAngle;

			if (cent->gent != NULL && cent->gent->client != NULL)
			{
				cent->gent->client->renderInfo.legsYaw = legs_angles[YAW];
			}
		}
	}

	// --------- yaw: torso ---------

	CG_SwingAngles(
		head_angles[YAW],
		torso_yaw_swing_tol_min,
		torso_yaw_swing_tol_max,
		head_yaw_clamp_min,
		head_yaw_clamp_max,
		yaw_speed,
		&cent->pe.torso.yawAngle,
		&cent->pe.torso.yawing);

	torso_angles[YAW] = cent->pe.torso.yawAngle;

	// ---------- pitch: torso -----------

	float dest = 0.0f;

	if (head_angles[PITCH] > 180.0f)
	{
		dest = (-360.0f + head_angles[PITCH]) * 0.75f;
	}
	else
	{
		dest = head_angles[PITCH] * 0.75f;
	}

	CG_SwingAngles(
		dest,
		torso_pitch_swing_tol_min,
		torso_pitch_swing_tol_max,
		torso_pitch_clamp_min,
		torso_pitch_clamp_max,
		0.1f,
		&cent->pe.torso.pitchAngle,
		&cent->pe.torso.pitching);

	torso_angles[PITCH] = cent->pe.torso.pitchAngle;

	// --------- roll / head look ---------

	VectorCopy(head_angles, view_angles);
	VectorCopy(head_angles, look_angles);

	// Start from last head angles
	VectorCopy(cent->gent->client->renderInfo.lastHeadAngles, head_angles);

	// Check if we are looking at a target
	const qboolean looking = CG_CheckLookTarget(cent, look_angles, &looking_speed);

	// Determine head turning speed
	if (cent->pe.torso.yawing == qtrue || cent->pe.torso.pitching == qtrue)
	{
		look_angle_speed = yaw_speed;
	}
	else if (looking == qtrue)
	{
		look_angle_speed = looking_speed;
	}
	else if (cent->gent->client->renderInfo.lookingDebounceTime > cg.time)
	{
		look_angle_speed = LOOK_TALKING_SPEED;
	}

	if (looking == qtrue)
	{
		cent->gent->client->renderInfo.lookingDebounceTime = cg.time + 1000;
	}

	if (cent->gent->client->renderInfo.lookingDebounceTime > cg.time)
	{
		for (int i = 0; i < 3; i++)
		{
			look_angles[i] = AngleNormalize360(
				cent->gent->client->renderInfo.headBobAngles[i] + look_angles[i]);
		}

		if (VectorCompare(head_angles, look_angles) == qfalse)
		{
			CG_UpdateAngleClamp(
				look_angles[PITCH],
				head_pitch_clamp_min / 1.25f,
				head_pitch_clamp_max / 1.25f,
				look_angle_speed,
				&head_angles[PITCH],
				view_angles[PITCH]);

			CG_UpdateAngleClamp(
				look_angles[YAW],
				head_yaw_clamp_min / 1.25f,
				head_yaw_clamp_max / 1.25f,
				look_angle_speed,
				&head_angles[YAW],
				view_angles[YAW]);

			CG_UpdateAngleClamp(
				look_angles[ROLL],
				-10.0f,
				10.0f,
				look_angle_speed,
				&head_angles[ROLL],
				view_angles[ROLL]);
		}

		if (cent->gent->enemy == NULL ||
			cent->gent->enemy->s.number != cent->gent->client->renderInfo.lookTarget)
		{
			// Yaw swing from legs toward head
			float swing = AngleSubtract(legs_angles[YAW], head_angles[YAW]);
			float scale = fabsf(swing) / (torso_yaw_clamp_max + 0.01f);
			scale *= LOOK_SWING_SCALE;
			torso_angles[YAW] = legs_angles[YAW] - swing * scale;

			// Pitch swing from legs toward head
			swing = AngleSubtract(legs_angles[PITCH], head_angles[PITCH]);
			scale = fabsf(swing) / (torso_pitch_clamp_max + 0.01f);
			scale *= LOOK_SWING_SCALE;
			torso_angles[PITCH] = legs_angles[PITCH] - swing * scale;
		}
	}
	else
	{
		// Look straight ahead
		VectorCopy(view_angles, head_angles);
	}

	// Remember current head angles
	VectorCopy(head_angles, cent->gent->client->renderInfo.lastHeadAngles);

	// Final hierarchical decomposition
	AnglesSubtract(head_angles, torso_angles, head_angles);
	AnglesSubtract(torso_angles, legs_angles, torso_angles);

	AnglesToAxis(legs_angles, legs);
	AnglesToAxis(torso_angles, torso);
	AnglesToAxis(head_angles, head);
}

/*
===============
CG_PlayerPowerups
===============
*/
static void CG_PlayerPowerups(const centity_t* cent)
{
	// ------------------------------------------------------------------
	// SAFETY: gent or client may be NULL for many entity types.
	// If we cannot resolve team or forcePower safely, bail out.
	// ------------------------------------------------------------------
	if (cent->gent == NULL)
	{
		return;
	}

	gclient_t* client = cent->gent->client;

	// Resolve team
	team_t team = TEAM_NEUTRAL;

	if (client != NULL)
	{
		team = client->playerTeam;
	}
	else if (cent->gent->owner != NULL)
	{
		if (cent->gent->owner->client != NULL)
		{
			team = cent->gent->owner->client->playerTeam;
		}
		else
		{
			team = cent->gent->owner->noDamageTeam;
		}
	}

	// No powerups → nothing to draw
	if (cent->currentState.powerups == 0)
	{
		return;
	}

	const int health = cg.snap->ps.stats[STAT_HEALTH];

	if (health < 1)
	{
		return;
	}

	// ------------------------------------------------------------------
	// Force Push aura
	// ------------------------------------------------------------------
	const qboolean hasPush =
		(((cent->currentState.powerups & (1 << PW_FORCE_PUSH)) ? qtrue : qfalse) ||
			((cent->currentState.powerups & (1 << PW_FORCE_PUSH_RHAND)) ? qtrue : qfalse))
		? qtrue
		: qfalse;

	if (hasPush == qtrue &&
		health > 1 &&
		client != NULL &&
		client->ps.forcePower > 80)
	{
		const int radius = 60 + (rand() & 20);

		switch (team)
		{
		case TEAM_ENEMY:
			cgi_R_AddLightToScene(cent->lerpOrigin, radius, 1.0f, 0.2f, 0.2f);
			break;

		case TEAM_PLAYER:
			cgi_R_AddLightToScene(cent->lerpOrigin, radius, 0.2f, 0.2f, 1.0f);
			break;

		case TEAM_FREE:
			cgi_R_AddLightToScene(cent->lerpOrigin, radius, 0.9f, 0.9f, 0.9f);
			break;

		case TEAM_NEUTRAL:
		default:
			cgi_R_AddLightToScene(cent->lerpOrigin, radius, 0.0f, 0.0f, 0.0f);
			break;
		}
	}

	// ------------------------------------------------------------------
	// Meditate aura
	// ------------------------------------------------------------------
	const qboolean hasMeditate =
		((cent->currentState.powerups & (1 << PW_MEDITATE)) ? qtrue : qfalse);

	if (hasMeditate == qtrue &&
		health > 1 &&
		client != NULL &&
		client->ps.forcePower > 80)
	{
		const int radius = 150 + (rand() & 31);

		switch (team)
		{
		case TEAM_ENEMY:
			cgi_R_AddLightToScene(cent->lerpOrigin, radius, 1.0f, 0.2f, 0.2f);
			break;

		case TEAM_PLAYER:
			cgi_R_AddLightToScene(cent->lerpOrigin, radius, 0.2f, 0.2f, 1.0f);
			break;

		case TEAM_FREE:
			cgi_R_AddLightToScene(cent->lerpOrigin, radius, 0.9f, 0.9f, 0.9f);
			break;

		case TEAM_NEUTRAL:
		default:
			cgi_R_AddLightToScene(cent->lerpOrigin, radius, 0.0f, 0.0f, 0.0f);
			break;
		}
	}
}

constexpr auto SHADOW_DISTANCE = 128;

static qboolean player_shadow(const vec3_t origin, const float orientation, float* const shadowPlane, const float radius, qhandle_t markShader)
{
	vec3_t end = {};
	constexpr vec3_t maxs = { 14, 14, 2 };
	constexpr vec3_t mins = { -14, -14, 0 };
	trace_t trace;

	// send a trace down from the player to the ground
	VectorCopy(origin, end);
	end[2] -= SHADOW_DISTANCE;

	cgi_CM_BoxTrace(&trace, origin, end, mins, maxs, 0, MASK_PLAYERSOLID);

	// no shadow if too high
	if (trace.fraction == 1.0 || trace.startsolid && trace.allsolid)
	{
		return qfalse;
	}

	*shadowPlane = trace.endpos[2] + 1;

	// no mark for stencil or projection shadows
	if (cg_shadows.integer == 1)
	{
		// fade the shadow out with height
		const float alpha = 1.0 - trace.fraction;

		// add the mark as a temporary, so it goes directly to the renderer
		// without taking a spot in the cg_marks array
		CG_ImpactMark(cgs.media.shadowMarkShader, trace.endpos, trace.plane.normal, orientation, 1, 1, 1, alpha, qfalse, radius, qtrue);
	}

	return qtrue;
}

/*
===============
CG_PlayerShadow

Returns the Z component of the surface being shadowed

  should it return a full plane instead of a Z?
===============
*/
static qboolean CG_PlayerShadow(centity_t* const cent, float* const shadowPlane)
{
	*shadowPlane = 0;

	if (cg_shadows.integer == 0)
	{
		return qfalse;
	}

	// no shadows when cloaked
	if (cent->currentState.powerups & 1 << PW_CLOAKED)
	{
		return qfalse;
	}

	if (cent->gent->client->NPC_class == CLASS_SAND_CREATURE)
	{
		//sand creatures have no shadow
		return qfalse;
	}

	vec3_t rootOrigin = {};
	vec3_t temp_angles{};
	temp_angles[PITCH] = 0;
	temp_angles[YAW] = cent->pe.legs.yawAngle;
	temp_angles[ROLL] = 0;
	if (cent->gent->rootBone >= 0 && cent->gent->ghoul2.IsValid() && cent->gent->ghoul2[0].animModelIndexOffset)
		//If it has an animOffset it's a cinematic anim
	{
		//i might be running out of my bounding box, so get my root origin
		mdxaBone_t boltMatrix = {};
		gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, cent->gent->rootBone,
			&boltMatrix, temp_angles, cent->lerpOrigin,
			cg.time, cgs.model_draw, cent->currentState.modelScale);
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, rootOrigin);
	}
	else
	{
		VectorCopy(cent->lerpOrigin, rootOrigin);
	}

	if (DistanceSquared(cg.refdef.vieworg, rootOrigin) > cg_shadowCullDistance.value * cg_shadowCullDistance.value)
	{
		// Shadow is too far away, don't do any traces, don't do any marks...blah
		return qfalse;
	}

	if (cent->gent->client->NPC_class == CLASS_ATST)
	{
		mdxaBone_t boltMatrix = {};
		vec3_t sideOrigin = {};

		gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, cent->gent->footLBolt,
			&boltMatrix, temp_angles, cent->lerpOrigin,
			cg.time, cgs.model_draw, cent->currentState.modelScale);
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, sideOrigin);
		sideOrigin[2] += 30; //fudge up a bit for coplaner
		qboolean bShadowed = player_shadow(sideOrigin, 0, shadowPlane, 28, cgs.media.shadowMarkShader);

		gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, cent->gent->footRBolt,
			&boltMatrix, temp_angles, cent->lerpOrigin, cg.time,
			cgs.model_draw, cent->currentState.modelScale);
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, sideOrigin);
		sideOrigin[2] += 30; //fudge up a bit for coplaner
		bShadowed = static_cast<qboolean>(player_shadow(sideOrigin, 0, shadowPlane, 28, cgs.media.shadowMarkShader) || bShadowed);

		bShadowed = static_cast<qboolean>(player_shadow(rootOrigin, cent->pe.legs.yawAngle, shadowPlane, 64, cgs.media.shadowMarkShader) || bShadowed);
		return bShadowed;
	}
	else if (cent->gent->client->NPC_class == CLASS_RANCOR)
	{
		return player_shadow(rootOrigin, cent->pe.legs.yawAngle, shadowPlane, 64, cgs.media.shadowMarkShader);
	}
	else
	{
		return player_shadow(rootOrigin, cent->pe.legs.yawAngle, shadowPlane, 24, cgs.media.shadowMarkShader);
	}
}

void CG_LandingEffect(vec3_t origin, vec3_t normal, const int material)
{
	int effect_id = -1;
	switch (material)
	{
	case MATERIAL_MUD:
		effect_id = cgs.effects.landingMud;
		break;
	case MATERIAL_DIRT:
		effect_id = cgs.effects.landingDirt;
		break;
	case MATERIAL_SAND:
		effect_id = cgs.effects.landingSand;
		break;
	case MATERIAL_SNOW:
		effect_id = cgs.effects.landingSnow;
		break;
	case MATERIAL_GRAVEL:
		effect_id = cgs.effects.landingGravel;
		break;
	case MATERIAL_LAVA:
		effect_id = cgs.effects.landingLava;
		break;
	default:;
	}

	if (effect_id != -1)
	{
		theFxScheduler.PlayEffect(effect_id, origin, normal);
	}
}

constexpr auto FOOTSTEP_DISTANCE = 32;
static void player_foot_step(
	const vec3_t origin,
	const vec3_t trace_dir,
	const float orientation,
	const float radius,
	const centity_t* cent,
	const footstepType_t foot_step_type)
{
	// ---------------------------------------------------------------------
	// Basic safety: we need a valid cent to play sounds on a client channel
	// ---------------------------------------------------------------------
	if (cent == NULL)
	{
		return;
	}

	vec3_t end = {};
	constexpr vec3_t mins = { -7.0f, -7.0f, 0.0f };
	constexpr vec3_t maxs = { 7.0f,  7.0f, 2.0f };

	trace_t    trace{};
	footstep_t sound_type = FOOTSTEP_STONEWALK; // safe default, overwritten below
	bool       b_mark = false;
	int        effect_id = -1;

	// ---------------------------------------------------------------------
	// Trace from the foot origin downwards along trace_dir
	// ---------------------------------------------------------------------
	VectorCopy(origin, end);
	VectorMA(origin, FOOTSTEP_DISTANCE, trace_dir, end);

	cgi_CM_BoxTrace(&trace, origin, end, mins, maxs, 0, MASK_PLAYERSOLID);

	// No ground hit → no footstep
	if (trace.fraction >= 1.0f)
	{
		return;
	}

	// ---------------------------------------------------------------------
	// Determine material and select sound/effect/mark behaviour
	// ---------------------------------------------------------------------
	const int material = (trace.surfaceFlags & MATERIAL_MASK);

	switch (material)
	{
	case MATERIAL_MUD:
		b_mark = true;
		if (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
		{
			sound_type = FOOTSTEP_MUDRUN;
		}
		else
		{
			sound_type = FOOTSTEP_MUDWALK;
		}
		effect_id = cgs.effects.footstepMud;
		break;

	case MATERIAL_DIRT:
		b_mark = true;
		if (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
		{
			sound_type = FOOTSTEP_DIRTRUN;
		}
		else
		{
			sound_type = FOOTSTEP_DIRTWALK;
		}
		effect_id = cgs.effects.footstepSand;
		break;

	case MATERIAL_SAND:
		b_mark = true;
		if (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
		{
			sound_type = FOOTSTEP_SANDRUN;
		}
		else
		{
			sound_type = FOOTSTEP_SANDWALK;
		}
		effect_id = cgs.effects.footstepSand;
		break;

	case MATERIAL_SNOW:
		b_mark = true;
		if (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
		{
			sound_type = FOOTSTEP_SNOWRUN;
		}
		else
		{
			sound_type = FOOTSTEP_SNOWWALK;
		}
		effect_id = cgs.effects.footstepSnow;
		break;

	case MATERIAL_LAVA:
		b_mark = true;
		if (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
		{
			sound_type = FOOTSTEP_DIRTRUN;
		}
		else
		{
			sound_type = FOOTSTEP_DIRTWALK;
		}
		effect_id = cgs.effects.footstepSand;
		break;

	case MATERIAL_SHORTGRASS:
	case MATERIAL_LONGGRASS:
		if (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
		{
			sound_type = FOOTSTEP_GRASSRUN;
		}
		else
		{
			sound_type = FOOTSTEP_GRASSWALK;
		}
		break;

	case MATERIAL_SOLIDMETAL:
		if (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
		{
			sound_type = FOOTSTEP_METALRUN;
		}
		else
		{
			sound_type = FOOTSTEP_METALWALK;
		}
		break;

	case MATERIAL_HOLLOWMETAL:
		if (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
		{
			sound_type = FOOTSTEP_PIPERUN;
		}
		else
		{
			sound_type = FOOTSTEP_PIPEWALK;
		}
		break;

	case MATERIAL_GRAVEL:
		if (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
		{
			sound_type = FOOTSTEP_GRAVELRUN;
		}
		else
		{
			sound_type = FOOTSTEP_GRAVELWALK;
		}
		effect_id = cgs.effects.footstepGravel;
		break;

	case MATERIAL_CARPET:
	case MATERIAL_FABRIC:
	case MATERIAL_CANVAS:
	case MATERIAL_RUBBER:
	case MATERIAL_PLASTIC:
		if (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
		{
			sound_type = FOOTSTEP_RUGRUN;
		}
		else
		{
			sound_type = FOOTSTEP_RUGWALK;
		}
		break;

	case MATERIAL_SOLIDWOOD:
	case MATERIAL_HOLLOWWOOD:
		if (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
		{
			sound_type = FOOTSTEP_WOODRUN;
		}
		else
		{
			sound_type = FOOTSTEP_WOODWALK;
		}
		break;

	default:
	case MATERIAL_GLASS:
	case MATERIAL_WATER:
	case MATERIAL_FLESH:
	case MATERIAL_BPGLASS:
	case MATERIAL_DRYLEAVES:
	case MATERIAL_GREENLEAVES:
	case MATERIAL_TILES:
	case MATERIAL_PLASTER:
	case MATERIAL_SHATTERGLASS:
	case MATERIAL_ARMOR:
	case MATERIAL_COMPUTER:
	case MATERIAL_CONCRETE:
	case MATERIAL_ROCK:
	case MATERIAL_ICE:
	case MATERIAL_MARBLE:
		if (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
		{
			sound_type = FOOTSTEP_STONERUN;
		}
		else
		{
			sound_type = FOOTSTEP_STONEWALK;
		}
		break;
	}

	// ---------------------------------------------------------------------
	// Play footstep sound (if valid index)
	// ---------------------------------------------------------------------
	if (sound_type < FOOTSTEP_TOTAL)
	{
		const int randomIndex = Q_irand(0, 3);
		cgi_S_StartSound(
			NULL,
			cent->currentState.clientNum,
			CHAN_BODY,
			cgs.media.footsteps[sound_type][randomIndex]);
	}

	// ---------------------------------------------------------------------
	// Footstep debug / control via cg_footsteps:
	// 1 = sounds only
	// 2 = sounds + effects
	// 3 = sounds + effects + marks
	// 4 = always do both effects and marks
	// ---------------------------------------------------------------------
	if (cg_footsteps.integer < 4)
	{
		if (cg_footsteps.integer < 2)
		{
			// Sounds only
			return;
		}
	}

	// ---------------------------------------------------------------------
	// Spawn footstep effect (dust, splashes, etc.)
	// ---------------------------------------------------------------------
	if (effect_id != -1)
	{
		theFxScheduler.PlayEffect(effect_id, trace.endpos, trace.plane.normal);
	}

	if (cg_footsteps.integer < 4)
	{
		// 4 always does footprint decal
		if (b_mark == false || cg_footsteps.integer < 3)
		{
			// No mark for this material or marks disabled
			return;
		}
	}

	// ---------------------------------------------------------------------
	// Choose footprint decal shader based on which foot
	// ---------------------------------------------------------------------
	qhandle_t footMarkShader = 0;
	switch (foot_step_type)
	{
	case FOOTSTEP_HEAVY_R:
		footMarkShader = cgs.media.fshrMarkShader;
		break;
	case FOOTSTEP_HEAVY_L:
		footMarkShader = cgs.media.fshlMarkShader;
		break;
	case FOOTSTEP_R:
		footMarkShader = cgs.media.fsrMarkShader;
		break;
	default:
	case FOOTSTEP_L:
		footMarkShader = cgs.media.fslMarkShader;
		break;
	}

	// ---------------------------------------------------------------------
	// Add footprint mark as a temporary impact mark
	// ---------------------------------------------------------------------
	vec3_t proj_normal = {};
	VectorCopy(trace.plane.normal, proj_normal);

	// If surface is reasonably flat, project straight up to avoid weird rotations
	if (proj_normal[2] > 0.5f)
	{
		proj_normal[0] = 0.0f;
		proj_normal[1] = 0.0f;
		proj_normal[2] = 1.0f;
	}

	CG_ImpactMark(
		footMarkShader,
		trace.endpos,
		proj_normal,
		orientation,
		1.0f, 1.0f, 1.0f, 1.0f,
		qfalse,
		radius,
		qfalse);
}

extern vmCvar_t cg_footsteps;

static void CG_PlayerFootsteps(const centity_t* cent, const footstepType_t foot_step_type)
{
	if (cg_footsteps.integer == 0)
	{
		return;
	}

	//FIXME: make this a feature of NPCs in the NPCs.cfg? Specify a footstep shader, if any?
	if (cent->gent->client->NPC_class != CLASS_ATST
		&& cent->gent->client->NPC_class != CLASS_CLAW
		&& cent->gent->client->NPC_class != CLASS_FISH
		&& cent->gent->client->NPC_class != CLASS_FLIER2
		&& cent->gent->client->NPC_class != CLASS_GLIDER
		&& cent->gent->client->NPC_class != CLASS_INTERROGATOR
		&& cent->gent->client->NPC_class != CLASS_MURJJ
		&& cent->gent->client->NPC_class != CLASS_PROBE
		&& cent->gent->client->NPC_class != CLASS_R2D2
		&& cent->gent->client->NPC_class != CLASS_R5D2
		&& cent->gent->client->NPC_class != CLASS_REMOTE
		&& cent->gent->client->NPC_class != CLASS_SEEKER
		&& cent->gent->client->NPC_class != CLASS_SENTRY
		&& cent->gent->client->NPC_class != CLASS_SWAMP)
	{
		mdxaBone_t boltMatrix = {};
		vec3_t temp_angles{}, sideOrigin = {}, foot_down_dir = {};

		temp_angles[PITCH] = 0;
		temp_angles[YAW] = cent->pe.legs.yawAngle;
		temp_angles[ROLL] = 0;

		int foot_bolt = cent->gent->footLBolt;
		if (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_R || foot_step_type == FOOTSTEP_HEAVY_SBD_R
			||
			foot_step_type == FOOTSTEP_SBD_R)
		{
			foot_bolt = cent->gent->footRBolt;
		}
		gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, foot_bolt,
			&boltMatrix, temp_angles, cent->lerpOrigin,
			cg.time, cgs.model_draw, cent->currentState.modelScale);
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, sideOrigin);
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Y, foot_down_dir);
		VectorMA(sideOrigin, -8.0f, foot_down_dir, sideOrigin); //was [2] += 15;	//fudge up a bit for coplanar
		// the print points where the foot points: the foot tag's +Z axis runs along the foot (heel -> toes) - in a side
		// step the feet point to the side while the legs face the front. The legs' yaw if that axis stands up or down,
		// or lies more than 120 degrees off the legs (a model whose tag lies otherwise). (MD9 PR #27, DH)
		vec3_t foot_dir = {};
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, POSITIVE_Z, foot_dir);
		float print_yaw = cent->pe.legs.yawAngle;
		if (foot_dir[0] * foot_dir[0] + foot_dir[1] * foot_dir[1] > 0.04f)
		{
			const float foot_yaw = vectoyaw(foot_dir);
			if (fabsf(AngleDelta(foot_yaw, print_yaw)) <= 120.0f)
			{
				print_yaw = foot_yaw;
			}
		}
		player_foot_step(sideOrigin, foot_down_dir, print_yaw, 6, cent, foot_step_type);
	}
}

static void player_splash(const vec3_t origin, const vec3_t velocity, const float radius, const int max_up)
{
	static vec3_t WHITE = { 1, 1, 1 };
	vec3_t start = {}, end = {};
	trace_t trace;

	VectorCopy(origin, end);
	end[2] -= 24;

	// if the feet aren't in liquid, don't make a mark
	// this won't handle moving water brushes, but they wouldn't draw right anyway...
	int contents = cgi_CM_PointContents(end, 0);
	if (!(contents & (CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA)))
	{
		return;
	}

	VectorCopy(origin, start);
	if (max_up < 32)
	{
		//our head may actually be lower than 32 above our origin
		start[2] += max_up;
	}
	else
	{
		start[2] += 32;
	}

	// if the head isn't out of liquid, don't make a mark
	contents = cgi_CM_PointContents(start, 0);
	if (contents & (CONTENTS_SOLID | CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA))
	{
		return;
	}

	// trace down to find the surface
	cgi_CM_BoxTrace(&trace, start, end, nullptr, nullptr, 0, CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA);

	if (trace.fraction == 1.0)
	{
		return;
	}

	VectorCopy(trace.endpos, end);

	end[0] += Q_flrand(-1.0f, 1.0f) * 3.0f;
	end[1] += Q_flrand(-1.0f, 1.0f) * 3.0f;
	end[2] += 1.0f; //fudge up

	int t = VectorLengthSquared(velocity);

	if (t > 8192) // oh, magic number
	{
		t = 8192;
	}

	const float alpha = t / 8192.0f * 0.6f + 0.2f;

	FX_AddOrientedParticle(-1, end, trace.plane.normal, nullptr, nullptr,
		6.0f, radius + Q_flrand(0.0f, 1.0f) * 48.0f, 0,
		alpha, 0.0f, 0.0f,
		WHITE, WHITE, 0.0f,
		Q_flrand(0.0f, 1.0f) * 360, Q_flrand(-1.0f, 1.0f) * 6.0f, nullptr, nullptr, 0.0f, 0, 0, 1200,
		cgs.media.wakeMarkShader, FX_ALPHA_LINEAR | FX_SIZE_LINEAR);
}

/*
===============
CG_PlayerSplash

Draw a mark at the water surface
===============
*/
static void CG_PlayerSplash(const centity_t* cent)
{
	if (!cg_shadows.integer)
	{
		return;
	}

	if (cent->gent && cent->gent->client)
	{
		const gclient_t* cl = cent->gent->client;

		if (cent->gent->disconnectDebounceTime < cg.time) // can't do these expanding ripples all the time
		{
			if (cl->NPC_class == CLASS_ATST)
			{
				mdxaBone_t boltMatrix = {};
				vec3_t temp_angles{}, sideOrigin = {};

				temp_angles[PITCH] = 0;
				temp_angles[YAW] = cent->pe.legs.yawAngle;
				temp_angles[ROLL] = 0;

				gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, cent->gent->footLBolt,
					&boltMatrix, temp_angles, cent->lerpOrigin,
					cg.time, cgs.model_draw, cent->currentState.modelScale);
				gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, sideOrigin);
				sideOrigin[2] += 22; //fudge up a bit for coplaner
				player_splash(sideOrigin, cl->ps.velocity, 42, cent->gent->maxs[2]);

				gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, cent->gent->footRBolt,
					&boltMatrix, temp_angles, cent->lerpOrigin, cg.time,
					cgs.model_draw, cent->currentState.modelScale);
				gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, sideOrigin);
				sideOrigin[2] += 22; //fudge up a bit for coplaner

				player_splash(sideOrigin, cl->ps.velocity, 42, cent->gent->maxs[2]);
			}
			else
			{
				// player splash mark
				player_splash(cent->lerpOrigin, cl->ps.velocity, 36,
					cl->renderInfo.eyePoint[2] - cent->lerpOrigin[2] + 5);
			}

			cent->gent->disconnectDebounceTime = cg.time + 125 + Q_flrand(0.0f, 1.0f) * 50.0f;
		}
	}
}

/*
===============
CG_StrikeBolt
===============
*/

extern void FX_Strike_Beam(vec3_t start, vec3_t end, vec3_t targ1, vec3_t targ2);

void CG_StrikeBolt(const centity_t* cent, vec3_t origin)
{
	trace_t trace;
	vec3_t end = {}, forward = {}, org = {}, angs = {};

	// for lightning weapons coming from the player, it had better hit the crosshair or else..
	if (cent->gent->s.number)
	{
		VectorCopy(origin, org);
	}
	else
	{
		VectorCopy(cent->gent->client->renderInfo.handLPoint, org);
	}

	// Find the impact point of the beam
	VectorCopy(cent->lerpAngles, angs);

	AngleVectors(angs, forward, nullptr, nullptr);

	VectorMA(org, 8192, forward, end);

	CG_Trace(&trace, org, vec3_origin, vec3_origin, end, cent->currentState.number, MASK_SHOT);

	// Make sparking be a bit less frame-rate dependent..also never add sparking when we hit a surface with a NOIMPACT flag
	if (cent->gent->fx_time < cg.time && !(trace.surfaceFlags & SURF_NOIMPACT))
	{
		cent->gent->fx_time = cg.time + Q_flrand(0.0f, 1.0f) * 100 + 100;
	}

	// Add in the effect
	FX_Strike_Beam(origin, trace.endpos, cent->gent->pos1, cent->gent->pos2);
}

//-------------------------------------------
constexpr auto REFRACT_EFFECT_DURATION = 500;
constexpr auto REPULSE_EFFECT_DURATION = 1000;
void CG_ForcePushBlur(const vec3_t org, qboolean dark_side = qfalse);

static void CG_ForcePushRefraction(vec3_t org, const centity_t* cent, const float scale_factor, vec3_t colour)
{
	refEntity_t ent = {};
	vec3_t ang = {};
	float scale = 0.0f;
	float alpha = 0.0f;

	if (!cg_renderToTextureFX.integer)
	{
		CG_ForcePushBlur(org);
		return;
	}

	if (!cent->gent ||
		!cent->gent->client)
	{
		//can only do this for player/npc's
		return;
	}

	if (!cent->gent->client->pushEffectFadeTime)
	{
		//the duration for the expansion and fade
		cent->gent->client->pushEffectFadeTime = cg.time + REFRACT_EFFECT_DURATION;
	}

	//closer tDif is to 0, the closer we are to
	//being "done"
	const int t_dif = cent->gent->client->pushEffectFadeTime - cg.time;
	if (REFRACT_EFFECT_DURATION - t_dif < 200)
	{
		//stop following the hand after a little and stay in a fixed spot
		//save the initial spot of the effect
		VectorCopy(org, cent->gent->client->pushEffectOrigin);
	}

	//scale from 1.0f to 0.1f then hold at 0.1 for the rest of the duration
	if (cent->gent->client->ps.forcePowersActive & 1 << FP_REPULSE)
	{
		scale = 1.0f;
	}
	else if (cent->gent->client->ps.forcePowersActive & 1 << FP_PULL)
	{
		scale = static_cast<float>(REFRACT_EFFECT_DURATION - t_dif) * 0.003f;
	}
	else
	{
		scale = static_cast<float>(t_dif) * 0.003f;
	}
	if (scale > 1.0f)
	{
		scale = 1.0f;
	}
	else if (scale < 0.2f)
	{
		scale = 0.2f;
	}

	//start alpha at 244, fade to 10
	if (cent->gent->client->ps.forcePowersActive & 1 << FP_REPULSE)
	{
		alpha = 244.0f;
	}
	else
	{
		alpha = static_cast<float>(t_dif) * 0.488f;
	}

	if (alpha > 244.0f)
	{
		alpha = 244.0f;
	}
	else if (alpha < 0.0f)
	{
		alpha = 0.0f;
	}

	memset(&ent, 0, sizeof ent);
	ent.shaderTime = (cent->gent->client->pushEffectFadeTime - REFRACT_EFFECT_DURATION) / 1000.0f;

	VectorCopy(cent->gent->client->pushEffectOrigin, ent.origin);

	VectorSubtract(ent.origin, cg.refdef.vieworg, ent.axis[0]);
	const float v_len = VectorLength(ent.axis[0]);
	if (v_len <= 0.1f)
	{
		// Entity is right on vieworg.  quit.
		return;
	}

	vectoangles(ent.axis[0], ang);
	ang[ROLL] += 180.0f;

	AnglesToAxis(ang, ent.axis);

	//radius must be a power of 2, and is the actual captured texture size
	if (v_len < 128)
	{
		ent.radius = 256;
	}
	else if (v_len < 256)
	{
		ent.radius = 128;
	}
	else if (v_len < 512)
	{
		ent.radius = 64;
	}
	else
	{
		ent.radius = 32;
	}

	if (scale_factor)
	{
		scale *= scale_factor;
	}

	VectorScale(ent.axis[0], scale, ent.axis[0]);
	VectorScale(ent.axis[1], scale, ent.axis[1]);
	VectorScale(ent.axis[2], scale, ent.axis[2]);

	ent.hModel = cgs.media.halfShieldModel;
	ent.customShader = cgs.media.refractShader;
	ent.nonNormalizedAxes = qtrue;

	//make it partially transparent so it blends with the background
	ent.renderfx = RF_DISTORTION | RF_ALPHA_FADE;
	ent.shaderRGBA[0] = 255.0f;
	ent.shaderRGBA[1] = 255.0f;
	ent.shaderRGBA[2] = 255.0f;
	ent.shaderRGBA[3] = alpha;

	if (colour)
	{
		ent.shaderRGBA[0] = colour[0];
		ent.shaderRGBA[1] = colour[1];
		ent.shaderRGBA[2] = colour[2];
	}

	cgi_R_AddRefEntityToScene(&ent);
}

static void CG_ForceRepulseRefraction(vec3_t org, const centity_t* cent, const float scale_factor, vec3_t colour)
{
	refEntity_t ent = {};
	vec3_t ang = {};
	float scale = 0.0f;
	float alpha = 0.0f;

	if (!cg_renderToTextureFX.integer)
	{
		CG_ForcePushBlur(org);
		return;
	}

	if (!cent->gent ||
		!cent->gent->client)
	{
		//can only do this for player/npc's
		return;
	}

	if (!cent->gent->client->pushEffectFadeTime)
	{
		//the duration for the expansion and fade
		cent->gent->client->pushEffectFadeTime = cg.time + REFRACT_EFFECT_DURATION;
	}

	//closer tDif is to 0, the closer we are to
	//being "done"
	const int t_dif = cent->gent->client->pushEffectFadeTime - cg.time;
	if (REFRACT_EFFECT_DURATION - t_dif < 200)
	{
		//stop following the hand after a little and stay in a fixed spot
		//save the initial spot of the effect
		VectorCopy(org, cent->gent->client->pushEffectOrigin);
	}

	//scale from 1.0f to 0.1f then hold at 0.1 for the rest of the duration
	if ((cent->gent->client->ps.weapon == WP_NONE || cent->gent->client->ps.weapon == WP_MELEE)
		&& cent->gent->client->ps.forcePowersActive & 1 << FP_PUSH && cent->gent->client->ps.groundEntityNum ==
		ENTITYNUM_NONE)
	{
		scale = 1.0f;
	}
	else if (cent->gent->client->ps.forcePowersActive & 1 << FP_PULL)
	{
		scale = static_cast<float>(REFRACT_EFFECT_DURATION - t_dif) * 0.003f;
	}
	else
	{
		scale = static_cast<float>(t_dif) * 0.003f;
	}
	if (scale > 1.0f)
	{
		scale = 1.0f;
	}
	else if (scale < 0.2f)
	{
		scale = 0.2f;
	}

	//start alpha at 244, fade to 10
	if ((cent->gent->client->ps.weapon == WP_NONE || cent->gent->client->ps.weapon == WP_MELEE)
		&& cent->gent->client->ps.forcePowersActive & 1 << FP_PUSH && cent->gent->client->ps.groundEntityNum ==
		ENTITYNUM_NONE)
	{
		alpha = 244.0f;
	}
	else
	{
		alpha = static_cast<float>(t_dif) * 0.488f;
	}

	if (alpha > 244.0f)
	{
		alpha = 244.0f;
	}
	else if (alpha < 0.0f)
	{
		alpha = 0.0f;
	}

	memset(&ent, 0, sizeof ent);

	memset(&ent, 0, sizeof ent);
	ent.shaderTime = (cent->gent->client->pushEffectFadeTime - REFRACT_EFFECT_DURATION) / 1000.0f;

	VectorCopy(cent->gent->client->pushEffectOrigin, ent.origin);

	VectorSubtract(ent.origin, cg.refdef.vieworg, ent.axis[0]);
	const float v_len = VectorLength(ent.axis[0]);
	if (v_len <= 0.1f)
	{
		// Entity is right on vieworg.  quit.
		return;
	}

	vectoangles(ent.axis[0], ang);
	ang[ROLL] += 180.0f;

	AnglesToAxis(ang, ent.axis);

	//radius must be a power of 2, and is the actual captured texture size
	if (v_len < 128)
	{
		ent.radius = 256;
	}
	else if (v_len < 256)
	{
		ent.radius = 128;
	}
	else if (v_len < 512)
	{
		ent.radius = 64;
	}
	else
	{
		ent.radius = 32;
	}

	if (scale_factor)
	{
		scale *= scale_factor;
	}

	VectorScale(ent.axis[0], scale, ent.axis[0]);
	VectorScale(ent.axis[1], scale, ent.axis[1]);
	VectorScale(ent.axis[2], scale, ent.axis[2]);

	ent.hModel = cgs.media.halfShieldModel;
	ent.customShader = cgs.media.refractShader;
	ent.nonNormalizedAxes = qtrue;

	//make it partially transparent so it blends with the background
	ent.renderfx = RF_DISTORTION | RF_ALPHA_FADE;
	ent.shaderRGBA[0] = 255.0f;
	ent.shaderRGBA[1] = 255.0f;
	ent.shaderRGBA[2] = 255.0f;
	ent.shaderRGBA[3] = alpha;

	if (colour)
	{
		ent.shaderRGBA[0] = colour[0];
		ent.shaderRGBA[1] = colour[1];
		ent.shaderRGBA[2] = colour[2];
	}

	cgi_R_AddRefEntityToScene(&ent);
}

/*
===============
CG_PlayerFloatSprite

Float a sprite over the player's head
===============
*/
static void CG_PlayerFloatSprite(const centity_t* cent, const qhandle_t shader)
{
	int rf = 0;
	refEntity_t ent = {};

	if (cent->currentState.number == cg.snap->ps.clientNum && !cg.renderingThirdPerson)
	{
		rf = RF_THIRD_PERSON; // only show in mirrors
	}
	else
	{
		rf = 0;
	}

	memset(&ent, 0, sizeof ent);
	VectorCopy(cent->lerpOrigin, ent.origin);
	ent.origin[2] += 48;
	ent.reType = RT_SPRITE;
	ent.customShader = shader;
	ent.radius = 10;
	ent.renderfx = rf;
	ent.shaderRGBA[0] = 255;
	ent.shaderRGBA[1] = 255;
	ent.shaderRGBA[2] = 255;
	ent.shaderRGBA[3] = 255;
	cgi_R_AddRefEntityToScene(&ent);
}

/*
===============
CG_PlayerSprites

Float sprites over the player's head
===============
*/
static void CG_PlayerSprites(const centity_t* cent)
{
	if (cent->currentState.eFlags & EF_MEDITATING)
	{
		//CG_PlayerFloatSprite(cent, cgs.media.balloonShader);
		CG_PlayerFloatSprite(cent, cgs.media.meditateShader);
	}

	//if (cent->currentState.eFlags & EF_AWARD_EXCELLENT)
	//{
	//	//CG_PlayerFloatSprite(cent, cgs.media.medalExcellent);
	//	return;
	//}

	/*if (cent->currentState.eFlags & EF_AWARD_IMPRESSIVE)
	{
		CG_PlayerFloatSprite(cent, cgs.media.medalImpressive);
		return;
	}

	if (cent->currentState.eFlags & EF_AWARD_GAUNTLET)
	{
		CG_PlayerFloatSprite(cent, cgs.media.medalGauntlet);
		return;
	}

	if (cent->currentState.eFlags & EF_AWARD_DEFEND)
	{
		CG_PlayerFloatSprite(cent, cgs.media.medalDefend);
		return;
	}

	if (cent->currentState.eFlags & EF_AWARD_ASSIST)
	{
		CG_PlayerFloatSprite(cent, cgs.media.medalAssist);
		return;
	}

	if (cent->currentState.eFlags & EF_AWARD_CAP)
	{
		CG_PlayerFloatSprite(cent, cgs.media.medalCapture);
		return;
	}*/
}

void CG_ForcePushBlur(const vec3_t org, const qboolean dark_side)
{
	localEntity_t* ex = CG_AllocLocalEntity();
	ex->leType = LE_PUFF;
	ex->refEntity.reType = RT_SPRITE;
	ex->radius = 2.0f;
	ex->startTime = cg.time;
	ex->endTime = ex->startTime + 120;
	VectorCopy(org, ex->pos.trBase);
	ex->pos.trTime = cg.time;
	ex->pos.trType = TR_LINEAR;
	VectorScale(cg.refdef.viewaxis[1], 55, ex->pos.trDelta);

	if (dark_side)
	{
		//make it red
		ex->color[0] = 60;
		ex->color[1] = 8;
		ex->color[2] = 8;
	}
	else
	{
		//blue
		ex->color[0] = 24;
		ex->color[1] = 32;
		ex->color[2] = 40;
	}
	ex->refEntity.customShader = cgi_R_RegisterShader("gfx/effects/forcePush");

	ex = CG_AllocLocalEntity();
	ex->leType = LE_PUFF;
	ex->refEntity.reType = RT_SPRITE;
	ex->refEntity.rotation = 180.0f;
	ex->radius = 2.0f;
	ex->startTime = cg.time;
	ex->endTime = ex->startTime + 120;
	VectorCopy(org, ex->pos.trBase);
	ex->pos.trTime = cg.time;
	ex->pos.trType = TR_LINEAR;
	VectorScale(cg.refdef.viewaxis[1], -55, ex->pos.trDelta);

	if (dark_side)
	{
		//make it red
		ex->color[0] = 60;
		ex->color[1] = 8;
		ex->color[2] = 8;
	}
	else
	{
		//blue
		ex->color[0] = 24;
		ex->color[1] = 32;
		ex->color[2] = 40;
	}
	ex->refEntity.customShader = cgi_R_RegisterShader("gfx/effects/forcePush");
}

static void CG_ForceGrabBlur(const vec3_t org)
{
	localEntity_t* ex = CG_AllocLocalEntity();
	ex->leType = LE_PUFF;
	ex->refEntity.reType = RT_SPRITE;
	ex->radius = 2.0f;
	ex->startTime = cg.time;
	ex->endTime = ex->startTime + 120;
	VectorCopy(org, ex->pos.trBase);
	ex->pos.trTime = cg.time;
	ex->pos.trType = TR_LINEAR;
	VectorScale(cg.refdef.viewaxis[1], 55, ex->pos.trDelta);

	ex->color[0] = 24;
	ex->color[1] = 32;
	ex->color[2] = 40;
	ex->refEntity.customShader = cgi_R_RegisterShader("gfx/effects/forcePush");

	ex = CG_AllocLocalEntity();
	ex->leType = LE_PUFF;
	ex->refEntity.reType = RT_SPRITE;
	ex->refEntity.rotation = 180.0f;
	ex->radius = 2.0f;
	ex->startTime = cg.time;
	ex->endTime = ex->startTime + 120;
	VectorCopy(org, ex->pos.trBase);
	ex->pos.trTime = cg.time;
	ex->pos.trType = TR_LINEAR;
	VectorScale(cg.refdef.viewaxis[1], -55, ex->pos.trDelta);

	ex->color[0] = 24;
	ex->color[1] = 32;
	ex->color[2] = 40;
	ex->refEntity.customShader = cgi_R_RegisterShader("gfx/effects/forcePush");
}

static void CG_ForceDeadlySightBlur(const vec3_t org)
{
	localEntity_t* ex = CG_AllocLocalEntity();
	ex->leType = LE_PUFF;
	ex->refEntity.reType = RT_SPRITE;
	ex->radius = 2.0f;
	ex->startTime = cg.time;
	ex->endTime = ex->startTime + 120;
	VectorCopy(org, ex->pos.trBase);
	ex->pos.trTime = cg.time;
	ex->pos.trType = TR_LINEAR;
	VectorScale(cg.refdef.viewaxis[1], 55, ex->pos.trDelta);

	ex->color[0] = 60;
	ex->color[1] = 8;
	ex->color[2] = 8;
	ex->refEntity.customShader = cgi_R_RegisterShader("gfx/effects/forcePush");

	ex = CG_AllocLocalEntity();
	ex->leType = LE_PUFF;
	ex->refEntity.reType = RT_SPRITE;
	ex->refEntity.rotation = 180.0f;
	ex->radius = 2.0f;
	ex->startTime = cg.time;
	ex->endTime = ex->startTime + 120;
	VectorCopy(org, ex->pos.trBase);
	ex->pos.trTime = cg.time;
	ex->pos.trType = TR_LINEAR;
	VectorScale(cg.refdef.viewaxis[1], -55, ex->pos.trDelta);

	ex->color[0] = 60;
	ex->color[1] = 8;
	ex->color[2] = 8;
	ex->refEntity.customShader = cgi_R_RegisterShader("gfx/effects/forcePush");
}

// A force push / pull just started (its refraction powerup came on): tell the renderer, whose mesh cloth then blows
// the capes and robes in front of the user (renderer command meshcloth_push). cg_clothForcePush scales it, 0 = off.
static void CG_ClothForcePush(const centity_t* cent)
{
	static qboolean wasOn[MAX_GENTITIES];
	const int num = cent->currentState.number;
	if (num < 0 || num >= MAX_GENTITIES || !cent->gent || !cent->gent->client)
	{
		return;
	}
	const playerState_t* ps = &cent->gent->client->ps;
	const qboolean on = (ps->powerups[PW_FORCE_PUSH] > cg.time || ps->powerups[PW_FORCE_PUSH_RHAND] > cg.time) ? qtrue : qfalse;
	const qboolean started = on && !wasOn[num] ? qtrue : qfalse;
	wasOn[num] = on;
	if (!started || cg_clothForcePush.value <= 0.0f)
	{
		return;
	}
	vec3_t fwd = {};
	AngleVectors(ps->viewangles, fwd, nullptr, nullptr);
	const vec_t* org = cent->gent->client->renderInfo.eyePoint;
	const float strength = (ps->forcePowersActive & 1 << FP_PULL ? -500.0f : 800.0f) * cg_clothForcePush.value;
	cgi_SendConsoleCommand(va("meshcloth_push %.0f %.0f %.0f %.3f %.3f %.3f %.0f 400\n",
		org[0], org[1], org[2], fwd[0], fwd[1], fwd[2], strength));
}

// SJE cg_clothFans (1 = on, other values scale how far the stream runs ahead of the push, 0 = off): the map's pushers -
// trigger_push (jump pads, air streams, fans) and the triggers that fire a target_push - blow the capes and robes of the
// characters in them: a stream of air in the push direction (renderer commands meshcloth_windzone /
// meshcloth_windzones_clear; the renderer keeps it on a character for a moment after a push threw it out of the
// trigger). The stream moves with the push and runs ahead of it by 1.6 times its speed, at most CG_FAN_AHEAD units/s,
// so cloth carried along by the push still streams its way: a jump pad blows the cape up, not down (a stream that
// runs along a hanging cape lifts it far less than one that meets it: with 0.8 times the speed its hem rose 3 units in
// the climb, with 1.6 times 7 to 15, with 2.4 times it was torn). Conveyor belts (CONVEYOR) move the floor, not the
// air: left out. Looked at every 200 ms; sent again only when something changed (a pusher switched on or off, its aim
// worked out at the map's start, a new map).
static constexpr float CG_FAN_MAX = 2000.0f;	// a push faster than this counts as this fast
static constexpr float CG_FAN_AHEAD = 1800.0f;	// the stream runs ahead of the push by at most this much (units/s)
static constexpr int CG_FAN_MAX_ZONES = 128;
static unsigned int cg_clothFanSig = 0xFFFFFFFFu;	// the set last sent (0 = none, ~0 = not known: send)
static int cg_clothFanTime = -1;

void CG_ClothWindZonesReset()
{
	cg_clothFanSig = 0xFFFFFFFFu;	// the renderer may still hold the last map's zones: clear them at least
	cg_clothFanTime = -1;
}

// the stream of a push velocity (qfalse: none); pushSpeed: the push's speed as counted (the stream runs ahead of it)
static qboolean CG_ClothFanAir(const vec3_t push, vec3_t air, float* pushSpeed)
{
	vec3_t dir = {};
	VectorCopy(push, dir);
	float speed = VectorNormalize(dir);
	if (speed < 1.0f)
	{
		return qfalse;
	}
	if (speed > CG_FAN_MAX)
	{
		speed = CG_FAN_MAX;
	}
	float ahead = speed * 1.6f;
	if (ahead > CG_FAN_AHEAD)
	{
		ahead = CG_FAN_AHEAD;
	}
	VectorScale(dir, speed + ahead * cg_clothFans.value, air);
	*pushSpeed = speed;
	return qtrue;
}

// the velocity a trigger_push gives (trigger_push_touch; RELATIVE: as from the middle of the trigger)
static void CG_TriggerPushVelocity(const gentity_t* ent, vec3_t push)
{
	if (ent->spawnflags & 16)
	{
		// RELATIVE: towards the target_position, whose point is in origin2 (with no speed: the distance as the speed)
		vec3_t mid = {};
		VectorAdd(ent->absmin, ent->absmax, mid);
		VectorScale(mid, 0.5f, mid);
		VectorSubtract(ent->s.origin2, mid, push);
		if (ent->speed)
		{
			VectorNormalize(push);
			VectorScale(push, ent->speed, push);
		}
	}
	else if (ent->spawnflags & 4)
	{
		VectorScale(ent->s.origin2, ent->speed, push);	// LINEAR: origin2 is the direction
	}
	else
	{
		VectorCopy(ent->s.origin2, push);	// a throw at the target's apex: origin2 is the velocity (AimAtTarget)
	}
}

// a zone: the trigger's box, grown by CG_FAN_GROW all round and by CG_FAN_REACH along the stream (the air of a jump pad
// rises above it; and the renderer sees a character where the frames between two game frames put it, a few units off
// the thin slab a pad's trigger often is)
static constexpr float CG_FAN_GROW = 8.0f;
static constexpr float CG_FAN_REACH = 96.0f;
static void CG_ClothFanZone(float* zone, const vec3_t mins, const vec3_t maxs, const vec3_t air, const float pushSpeed)
{
	vec3_t dir = {};
	VectorCopy(air, dir);
	VectorNormalize(dir);
	for (int k = 0; k < 3; k++)
	{
		zone[k] = mins[k] - CG_FAN_GROW + (dir[k] < 0.0f ? CG_FAN_REACH * dir[k] : 0.0f);
		zone[3 + k] = maxs[k] + CG_FAN_GROW + (dir[k] > 0.0f ? CG_FAN_REACH * dir[k] : 0.0f);
		zone[6 + k] = air[k];
	}
	zone[9] = pushSpeed;
}

void CG_ClothWindZones()
{
	if (cg_clothFanTime >= 0 && cg.time >= cg_clothFanTime && cg.time - cg_clothFanTime < 200)
	{
		return;
	}
	cg_clothFanTime = cg.time;
	static float zone[CG_FAN_MAX_ZONES][10];	// mins, maxs, air, push speed
	int n = 0;
	if (cg_clothFans.value > 0.0f)
	{
		for (int i = MAX_CLIENTS; i < ENTITYNUM_WORLD && n < CG_FAN_MAX_ZONES; i++)
		{
			const gentity_t* ent = &g_entities[i];
			if (!ent->inuse || !ent->classname)
			{
				continue;
			}
			// its aim (origin2) is worked out a moment after the map starts (AimAtTarget)
			const bool aimPending = ent->e_ThinkFunc == thinkF_AimAtTarget && ent->nextthink > 0;
			vec3_t air = {};
			float tpSpeed = 0.0f;
			if (!Q_stricmp(ent->classname, "trigger_push"))
			{
				if (ent->e_TouchFunc != touchF_trigger_push_touch || ent->svFlags & SVF_INACTIVE || ent->spawnflags & 32 || aimPending)
				{
					continue;	// off (inactive, used up, no clear path) or a conveyor belt
				}
				vec3_t push = {};
				CG_TriggerPushVelocity(ent, push);
				float pushSpeed = 0;
				if (CG_ClothFanAir(push, air, &pushSpeed))
				{
					CG_ClothFanZone(zone[n++], ent->absmin, ent->absmax, air, pushSpeed);
				}
			}
			else if (!Q_stricmp(ent->classname, "target_push") && ent->targetname && ent->e_UseFunc == useF_Use_target_push && !aimPending
				&& CG_ClothFanAir(ent->s.origin2, air, &tpSpeed))
			{
				// a target_push has no room of its own: the triggers that fire it are its zones
				for (int j = MAX_CLIENTS; j < ENTITYNUM_WORLD && n < CG_FAN_MAX_ZONES; j++)
				{
					const gentity_t* t = &g_entities[j];
					if (!t->inuse || !t->classname || !t->target || t->e_TouchFunc == touchF_NULL || t->svFlags & SVF_INACTIVE
						|| Q_stricmpn(t->classname, "trigger_", 8) || !Q_stricmp(t->classname, "trigger_push")
						|| Q_stricmp(t->target, ent->targetname))
					{
						continue;
					}
					CG_ClothFanZone(zone[n++], t->absmin, t->absmax, air, tpSpeed);
				}
			}
		}
	}
	// the set's signature (whole units, FNV-1a; 0 = none)
	unsigned int sig = 0;
	if (n > 0)
	{
		sig = 2166136261u;
		for (int z = 0; z < n; z++)
		{
			for (int k = 0; k < 10; k++)
			{
				const int v = static_cast<int>(floorf(zone[z][k] + 0.5f));
				for (int b = 0; b < 4; b++)
				{
					sig ^= static_cast<unsigned int>(v >> 8 * b) & 255u;
					sig *= 16777619u;
				}
			}
		}
		if (sig == 0 || sig == 0xFFFFFFFFu)
		{
			sig = 1;
		}
	}
	if (sig == cg_clothFanSig)
	{
		return;
	}
	cg_clothFanSig = sig;
	cgi_SendConsoleCommand("meshcloth_windzones_clear\n");
	for (int z = 0; z < n; z++)
	{
		cgi_SendConsoleCommand(va("meshcloth_windzone %.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f\n", zone[z][0], zone[z][1], zone[z][2],
			zone[z][3], zone[z][4], zone[z][5], zone[z][6], zone[z][7], zone[z][8], zone[z][9]));
	}
}

// Grass force waves (2026-10-27): when someone's force push or pull starts (its refraction powerup came on) or their
// repulse blast goes off (PW_FORCE_REPULSE turns from "charging" to the blast time), tell the renderer (renderer
// command grass_wave), which sends a wave through the grass in front of them (all round for repulse).
// r_grassForceWave in the renderer scales it, 0 = off.
static void CG_GrassForceWave(const centity_t* cent)
{
	static qboolean pushWasOn[MAX_GENTITIES];
	static qboolean repulseWasOn[MAX_GENTITIES];
	const int num = cent->currentState.number;
	if (num < 0 || num >= MAX_GENTITIES || !cent->gent || !cent->gent->client)
	{
		return;
	}
	const playerState_t* ps = &cent->gent->client->ps;
	const qboolean push = (ps->powerups[PW_FORCE_PUSH] > cg.time || ps->powerups[PW_FORCE_PUSH_RHAND] > cg.time) ? qtrue : qfalse;
	// while charging it holds a never-ending time, the blast sets a real one
	const int repulseTime = ps->powerups[PW_FORCE_REPULSE];
	const qboolean repulse = repulseTime > cg.time && repulseTime < cg.time + 60000 ? qtrue : qfalse;
	const qboolean pushStarted = push && !pushWasOn[num] ? qtrue : qfalse;
	const qboolean repulseStarted = repulse && !repulseWasOn[num] ? qtrue : qfalse;
	pushWasOn[num] = push;
	repulseWasOn[num] = repulse;
	if (!pushStarted && !repulseStarted)
	{
		return;
	}
	vec3_t fwd = {};
	AngleVectors(ps->viewangles, fwd, nullptr, nullptr);
	int type = 0;		// push
	float range = 640.0f;
	if (repulseStarted)
	{
		type = 2;
		range = 448.0f;
	}
	else if (ps->forcePowersActive & 1 << FP_PULL)
	{
		type = 1;
		range = 512.0f;
	}
	cgi_SendConsoleCommand(va("grass_wave %d %.0f %.0f %.0f %.3f %.3f %d %.0f\n", cg.time,
		cent->lerpOrigin[0], cent->lerpOrigin[1], cent->lerpOrigin[2], fwd[0], fwd[1], type, range));
}

static void CG_ForcePushBodyBlur(const centity_t* cent, const vec3_t origin, vec3_t temp_angles)
{
	vec3_t fx_org = {};
	mdxaBone_t boltMatrix = {};

	// Head blur
	CG_ForcePushBlur(cent->gent->client->renderInfo.eyePoint);

	// Do a torso based blur
	if (cent->gent->torsoBolt >= 0)
	{
		gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, cent->gent->torsoBolt,
			&boltMatrix, temp_angles, origin, cg.time,
			cgs.model_draw, cent->currentState.modelScale);
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, fx_org);
		CG_ForcePushBlur(fx_org);
	}

	if (cent->gent->handRBolt >= 0)
	{
		// Do a right-hand based blur
		gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, cent->gent->handRBolt,
			&boltMatrix, temp_angles, origin, cg.time,
			cgs.model_draw, cent->currentState.modelScale);
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, fx_org);
		CG_ForcePushBlur(fx_org);
	}

	if (cent->gent->handLBolt >= 0)
	{
		// Do a left-hand based blur
		gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, cent->gent->handLBolt,
			&boltMatrix, temp_angles, origin, cg.time,
			cgs.model_draw, cent->currentState.modelScale);
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, fx_org);
		CG_ForcePushBlur(fx_org);
	}

	// Do the knees
	if (cent->gent->kneeLBolt >= 0)
	{
		gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, cent->gent->kneeLBolt,
			&boltMatrix, temp_angles, origin, cg.time,
			cgs.model_draw, cent->currentState.modelScale);
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, fx_org);
		CG_ForcePushBlur(fx_org);
	}

	if (cent->gent->kneeRBolt >= 0)
	{
		gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, cent->gent->kneeRBolt,
			&boltMatrix, temp_angles, origin, cg.time,
			cgs.model_draw, cent->currentState.modelScale);
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, fx_org);
		CG_ForcePushBlur(fx_org);
	}

	if (cent->gent->elbowLBolt >= 0)
	{
		// Do the elbows
		gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, cent->gent->elbowLBolt,
			&boltMatrix, temp_angles, origin, cg.time,
			cgs.model_draw, cent->currentState.modelScale);
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, fx_org);
		CG_ForcePushBlur(fx_org);
	}
	if (cent->gent->elbowRBolt >= 0)
	{
		gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, cent->gent->elbowRBolt,
			&boltMatrix, temp_angles, origin, cg.time,
			cgs.model_draw, cent->currentState.modelScale);
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, fx_org);
		CG_ForcePushBlur(fx_org);
	}
}

// Continuous force effects (lightning, drain, electrocution) are started again on every rendered frame while they last.
// Their pieces live 50-150 ms, so at high frame rates more and more copies overlap: at 300 fps five times the bolts,
// traces and dynamic lights of 60 fps, and the frame rate drops sharply. They are started at most once per CFX_INTERVAL
// ms per entity and effect: at 60 fps and below nothing changes; above, the effect looks as it does at 60 fps.
#define CFX_INTERVAL 16

// force lightning bolts (DH 2026-11-02): cg_lightningFxInterval ms between new copies of the bolt effect (default 50,
// fewer overlapping lines); 16 or less = as before
static int CG_ContinuousFxInterval(const int slot)
{
	if ((slot == CFX_LIGHTNING || slot == CFX_LIGHTNING_STRIKE || slot == CFX_VIEW_LIGHTNING || slot == CFX_VIEW_LIGHTNING_STRIKE)
		&& cg_lightningFxInterval.integer > CFX_INTERVAL)
	{
		return cg_lightningFxInterval.integer > 500 ? 500 : cg_lightningFxInterval.integer;
	}
	return CFX_INTERVAL;
}

qboolean CG_ContinuousFxReady(const int ent_num, const int slot)
{
	static int next_time[MAX_GENTITIES][CFX_NUM_SLOTS];

	if (ent_num < 0 || ent_num >= MAX_GENTITIES || slot < 0 || slot >= CFX_NUM_SLOTS)
	{
		return qtrue;
	}
	int& next = next_time[ent_num][slot];
	const int interval = CG_ContinuousFxInterval(slot);
	if (cg.time >= next || next - cg.time > interval) // (the second test: time went back - map restart / load)
	{
		next = cg.time + interval;
		return qtrue;
	}
	return qfalse;
}

// Force lightning scorch marks (DH 2026-11-02): where the bolts hit walls and floors they leave the saber's scorch mark,
// which fades the same way (10 s); on bodies a burn decal for 6-10 s. cg_lightningMarks 0 = off;
// cg_lightningMarkInterval = ms between marks per caster (default 150). slot 0 = lightning, 1 = lightning strike.
extern markPoly_t* CG_AllocMark();

// Lightning wall mark (DH 2026-11-02): like a saber burn, a scorch mark plus a glow pass that starts bright orange and
// darkens over ~1.5 s (its start time is moved back 8.5 s into the 10 s mark life, as the saber does), then the scorch
// fades out after 10 s.
// (Jace 2026-11-04) the marks use JKG's burn line images: a scorched streak (gfx/burnmarks/lightningburn, 1 in 3
// the ash version lightningburn_ash) with its ember glow (lightningburn_glow) cooling over ~1.5 s; on bodies JKG's
// flickering burn line (lightningburn_body). shaders/zz_lightningburn.shader; falls back to the old marks.
static void CG_LightningWallMark(const vec3_t origin, const vec3_t dir, const float radius)
{
	enum { LM_MAX_FRAGMENTS = 32, LM_MAX_POINTS = 128 };
	vec3_t axis[3] = {};
	vec3_t original_points[4] = {};
	vec3_t projection = {};
	vec3_t mark_points[LM_MAX_POINTS] = {};
	markFragment_t mark_frags[LM_MAX_FRAGMENTS] = {};
	int num_frags = 0, i = 0, j = 0, k = 0;
	const float tex_scale = 0.5f / radius;
	byte glow[4] = {};

	if (!cg_addMarks.integer || radius <= 0.0f)
	{
		return;
	}

	VectorNormalize2(dir, axis[0]);
	PerpendicularVector(axis[1], axis[0]);
	RotatePointAroundVector(axis[2], axis[0], axis[1], Q_flrand(0.0f, 360.0f));
	CrossProduct(axis[0], axis[2], axis[1]);

	for (i = 0; i < 3; i++)
	{
		original_points[0][i] = origin[i] - radius * axis[1][i] - radius * axis[2][i];
		original_points[1][i] = origin[i] + radius * axis[1][i] - radius * axis[2][i];
		original_points[2][i] = origin[i] + radius * axis[1][i] + radius * axis[2][i];
		original_points[3][i] = origin[i] - radius * axis[1][i] + radius * axis[2][i];
	}
	VectorScale(dir, -20, projection);
	num_frags = cgi_CM_MarkFragments(4, original_points, projection, LM_MAX_POINTS, mark_points[0], LM_MAX_FRAGMENTS, mark_frags);
	if (num_frags <= 0)
	{
		return;
	}
	if (num_frags > LM_MAX_FRAGMENTS)
	{
		num_frags = LM_MAX_FRAGMENTS;
	}

	// the saber's glow colour, one colour for the whole mark
	// the ember glow (burnline_glow is orange already): a warm white, so the embers keep their own colour
	glow[0] = 255;
	glow[1] = static_cast<byte>(215 + Q_flrand(0.0f, 1.0f) * 40.0f);
	glow[2] = glow[3] = static_cast<byte>(170 + Q_flrand(0.0f, 1.0f) * 50.0f);
	// the scorched streak (JKG burnline) or, now and then, its ash version (burnline_overlay)
	const qhandle_t scorch_shader = Q_irand(0, 2) ? cgs.media.lightningBurnShader : cgs.media.lightningBurnAshShader;

	for (i = 0; i < num_frags; i++)
	{
		markFragment_t* mf = &mark_frags[i];
		polyVert_t verts[MAX_VERTS_ON_POLY] = {};
		markPoly_t* mark = nullptr;

		if (mf->numPoints > MAX_VERTS_ON_POLY)
		{
			mf->numPoints = MAX_VERTS_ON_POLY;
		}
		memset(verts, 0, sizeof verts);
		for (j = 0; j < mf->numPoints; j++)
		{
			vec3_t delta = {};
			VectorCopy(mark_points[mf->firstPoint + j], verts[j].xyz);
			VectorMA(verts[j].xyz, 0.125f, dir, verts[j].xyz); // off the surface a little (no z-fighting)
			VectorSubtract(verts[j].xyz, origin, delta);
			verts[j].st[0] = 0.5f + DotProduct(delta, axis[1]) * tex_scale;
			verts[j].st[1] = 0.5f + DotProduct(delta, axis[2]) * tex_scale;
			for (k = 0; k < 4; k++)
			{
				verts[j].modulate[k] = 255;
			}
		}

		// the scorch
		mark = CG_AllocMark();
		mark->time = cg.time;
		mark->alphaFade = qtrue;
		mark->markShader = scorch_shader ? scorch_shader : cgs.media.rivetMarkShader;
		mark->poly.numVerts = mf->numPoints;
		mark->color[0] = mark->color[1] = mark->color[2] = mark->color[3] = 255;
		memcpy(mark->verts, verts, mf->numPoints * sizeof verts[0]);

		// the glow: bright first, dark after ~1.5 s
		mark = CG_AllocMark();
		mark->time = cg.time - 8500;
		mark->alphaFade = qfalse;
		mark->markShader = cgs.media.lightningBurnGlowShader ? cgs.media.lightningBurnGlowShader : cgs.media.bdecal_saberglow;
		mark->poly.numVerts = mf->numPoints;
		mark->color[0] = glow[0];
		mark->color[1] = glow[1];
		mark->color[2] = glow[2];
		mark->color[3] = glow[3];
		memcpy(mark->verts, verts, mf->numPoints * sizeof verts[0]);
	}
}

static void CG_LightningScorch(const centity_t* cent, const int force_level, const int slot)
{
	static int next_time[MAX_GENTITIES][2];

	if (!cg_lightningMarks.integer || !cent || !cent->gent || !cent->gent->client || slot < 0 || slot > 1)
	{
		return;
	}
	const int num = cent->currentState.number;
	if (num < 0 || num >= MAX_GENTITIES)
	{
		return;
	}
	const int interval = cg_lightningMarkInterval.integer < 30 ? 30 : cg_lightningMarkInterval.integer > 2000 ? 2000 : cg_lightningMarkInterval.integer;
	int& next = next_time[num][slot];
	if (cg.time < next && next - cg.time <= interval)
	{
		return;
	}
	next = cg.time + interval;

	vec3_t ang = {}, fwd = {}, start = {}, end = {};
	VectorCopy(cent->gent->client->renderInfo.handLPoint, start);
	VectorCopy(cent->gent->client->ps.viewangles, ang);
	float range = 0;
	if (force_level > FORCE_LEVEL_2)
	{
		// the wide arc: anywhere in the cone in front
		ang[PITCH] += Q_flrand(-12.0f, 12.0f);
		ang[YAW] += Q_flrand(-30.0f, 30.0f);
		range = 512.0f;
	}
	else
	{
		ang[PITCH] += Q_flrand(-3.0f, 3.0f);
		ang[YAW] += Q_flrand(-3.0f, 3.0f);
		range = 2048.0f;
	}
	AngleVectors(ang, fwd, nullptr, nullptr);
	VectorMA(start, range, fwd, end);

	trace_t tr;
	CG_Trace(&tr, start, vec3_origin, vec3_origin, end, num, MASK_SHOT);
	if (tr.fraction >= 1.0f || tr.startsolid || tr.allsolid || tr.surfaceFlags & SURF_NOIMPACT)
	{
		return;
	}
	if (tr.entityNum == ENTITYNUM_WORLD
		|| tr.entityNum < ENTITYNUM_WORLD && (cg_entities[tr.entityNum].currentState.eFlags & EF_PERMANENT
			|| cg_entities[tr.entityNum].currentState.eType == ET_TERRAIN))
	{
		// architecture only, like the saber's wall marks
		CG_LightningWallMark(tr.endpos, tr.plane.normal, Q_flrand(4.0f, 7.0f)); // the streak needs a little more room than the old scorch
	}
	else if (tr.entityNum < ENTITYNUM_WORLD)
	{
		gentity_t* hit = cg_entities[tr.entityNum].gent;
		if (hit && hit->client && hit->ghoul2.size() && cgs.media.bdecal_burnmark1)
		{
			const qhandle_t body_mark = cgs.media.lightningBurnBodyShader ? cgs.media.lightningBurnBodyShader : cgs.media.bdecal_burnmark1;
			const float size = Q_flrand(2.5f, 4.0f);
			const int life = Q_irand(6000, 10000);
			if (cg_com_rend2.integer == 0)
			{
				CG_AddGhoul2Mark(body_mark, size, tr.endpos, fwd, tr.entityNum, hit->client->ps.origin,
					hit->client->renderInfo.legsYaw, hit->ghoul2, hit->s.modelScale, life, 0, nullptr);
			}
			else
			{
				CG_AddGhoul2Mark_rend2(body_mark, size, tr.endpos, fwd, tr.entityNum, hit->client->ps.origin,
					hit->client->renderInfo.legsYaw, hit->ghoul2, hit->s.modelScale, life, 0, nullptr);
			}
		}
	}
}

static void CG_ForceElectrocution(const centity_t* cent, const vec3_t origin, vec3_t temp_angles,
	const qhandle_t shader,
	const qboolean always_do = qfalse)
{
	// Undoing for now, at least this code should compile if I ( or anyone else ) decides to work on this effect
	qboolean found = qfalse;
	vec3_t fx_org = {}, fx_org2 = {}, dir = {};
	vec3_t rgb = { 1.0f, 1.0f, 1.0f };
	mdxaBone_t boltMatrix = {};

	int bolt = -1;
	int iter = 0;
	// Pick a random start point
	while (bolt < 0)
	{
		int test = 0;
		if (iter > 5)
		{
			test = iter - 5;
		}
		else
		{
			test = Q_irand(0, 6);
		}
		switch (test)
		{
		case 0:
			// Right Elbow
			bolt = cent->gent->elbowRBolt;
			break;
		case 1:
			// Left Hand
			bolt = cent->gent->handLBolt;
			break;
		case 2:
			// Right hand
			bolt = cent->gent->handRBolt;
			break;
		case 3:
			// Left Foot
			bolt = cent->gent->footLBolt;
			break;
		case 4:
			// Right foot
			bolt = cent->gent->footRBolt;
			break;
		case 5:
			// Torso
			bolt = cent->gent->torsoBolt;
			break;
		case 6:
		default:
			// Left Elbow
			bolt = cent->gent->elbowLBolt;
			break;
		}
		if (++iter == 20)
			break;
	}
	if (bolt >= 0)
	{
		found = gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, bolt,
			&boltMatrix, temp_angles, origin, cg.time,
			cgs.model_draw, cent->currentState.modelScale);
	}
	// Make sure that it's safe to even try and get these values out of the Matrix, otherwise the values could be garbage
	if (found)
	{
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, fx_org);
		if (Q_flrand(0.0f, 1.0f) > 0.5f)
		{
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_X, dir);
		}
		else
		{
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Y, dir);
		}

		// Add some fudge, makes us not normalized, but that isn't really important
		dir[0] += Q_flrand(-1.0f, 1.0f) * 0.4f;
		dir[1] += Q_flrand(-1.0f, 1.0f) * 0.4f;
		dir[2] += Q_flrand(-1.0f, 1.0f) * 0.4f;
	}
	else
	{
		// Just use the lerp Origin and a random direction
		VectorCopy(cent->lerpOrigin, fx_org);
		VectorSet(dir, Q_flrand(-1.0f, 1.0f), Q_flrand(-1.0f, 1.0f), Q_flrand(-1.0f, 1.0f));
		// Not normalized, but who cares.
		if (cent->gent && cent->gent->client)
		{
			switch (cent->gent->client->NPC_class)
			{
			case CLASS_PROBE:
				fx_org[2] += 50;
				break;
			case CLASS_MARK1:
				fx_org[2] += 50;
				break;
			case CLASS_ATST:
				fx_org[2] += 120;
				break;
			default:
				break;
			}
		}
	}

	VectorMA(fx_org, Q_flrand(0.0f, 1.0f) * 40 + 40, dir, fx_org2);

	trace_t tr;

	CG_Trace(&tr, fx_org, nullptr, nullptr, fx_org2, -1, CONTENTS_SOLID);

	if (tr.fraction < 1.0f || Q_flrand(0.0f, 1.0f) > 0.94f || always_do)
	{
		FX_AddElectricity(-1, fx_org, tr.endpos,
			1.5f, 4.0f, 0.0f,
			1.0f, 0.5f, 0.0f,
			rgb, rgb, 0.0f,
			5.5f, Q_flrand(0.0f, 1.0f) * 50 + 100, shader,
			FX_ALPHA_LINEAR | FX_SIZE_LINEAR | FX_BRANCH | FX_GROW | FX_TAPER, -1, -1);
	}
}

static void CG_BoltedEffects(const centity_t* cent)
{
	if (cent->gent && cent->gent->client && cent->gent->client->NPC_class == CLASS_VEHICLE)
	{
		Vehicle_t* p_veh = cent->gent->m_pVehicle;
		gentity_t* parent = cent->gent;

		if (p_veh->m_ulFlags & VEH_ARMORLOW
			&& p_veh->m_iLastFXTime <= cg.time
			&& Q_irand(0, 1) == 0)
		{
			p_veh->m_iLastFXTime = cg.time + 50; //Q_irand(50, 100);
			CG_PlayEffectIDBolted(p_veh->m_pVehicleInfo->iArmorLowFX, parent->playerModel, parent->crotchBolt,
				parent->s.number, parent->currentOrigin);
		}
	}
}

int cg_lastHyperSpaceEffectTime = 0;
static int lastFlyBySound[MAX_GENTITIES] = { 0 };
constexpr auto FLYBYSOUNDTIME = 2000;
static int vehExhaustFxTime[MAX_GENTITIES] = { 0 }; //when a ship next draws its exhaust
constexpr auto VEH_EXHAUST_FX_DELAY = 50;

/*
===============
CG_MyVehiclePS

The playerState of the vehicle the local player rides, or nullptr. This is SP's counterpart of
MP's cg.predictedVehicleState: hyperspace time/flags live on the VEHICLE, not on the pilot.
===============
*/
const playerState_t* CG_MyVehiclePS()
{
	const int veh_num = cg.predictedPlayerState.m_iVehicleNum;
	if (veh_num <= 0 || veh_num >= ENTITYNUM_WORLD)
	{
		return nullptr;
	}
	const gentity_t* veh = cg_entities[veh_num].gent;
	if (!veh || !veh->client || !veh->m_pVehicle)
	{
		return nullptr;
	}
	return &veh->client->ps;
}

static void CG_VehicleEffects(centity_t* cent)
{
	if (!cent->gent || !cent->gent->client || cent->gent->client->NPC_class != CLASS_VEHICLE)
	{
		return;
	}

	const Vehicle_t* p_veh_npc = cent->gent->m_pVehicle;
	if (!p_veh_npc || !p_veh_npc->m_pVehicleInfo)
	{
		//not set up (yet); MP checks this too
		return;
	}

	const playerState_t* veh_ps = CG_MyVehiclePS();
	if (veh_ps
		&& cent->currentState.number == cg.predictedPlayerState.m_iVehicleNum //my vehicle
		&& veh_ps->eFlags2 & EF2_HYPERSPACE) //hyperspacing
	{
		//in hyperspace!
		if (veh_ps->hyperSpaceTime && cg.time - veh_ps->hyperSpaceTime < HYPERSPACE_TIME)
		{
			if (!cg_lastHyperSpaceEffectTime || cg.time - cg_lastHyperSpaceEffectTime > HYPERSPACE_TIME + 500)
			{
				//can't be from the last time we were in hyperspace, so play the effect!
				//bolted to the ship's model, bolt 0, as MP does. (The old call passed the entity number as
				//the ghoul2 model index and an FX-scheduler handle as a CS_EFFECTS index.)
				if (cent->gent && cent->gent->playerModel >= 0)
				{
					CG_PlayEffectBolted("ships/hyperspace_stars", cent->gent->playerModel, 0,
						cent->currentState.number, cent->lerpOrigin, 0, qtrue);
				}
				cg_lastHyperSpaceEffectTime = cg.time;
			}
		}
	}

	//EXHAUST of a ship, drawn as MP draws it: a burst on every exhaust bolt, twenty times a second, while the ship
	//moves; the turbo exhaust while it boosts. (The game used to start one looping effect per bolt. That repeats three
	//times a second, which is next to nothing, and the turbo exhaust was only started by ships that also have a
	//turboStartFX - none of the fighters has one.)
	if (p_veh_npc->m_pVehicleInfo->type == VH_FIGHTER
		&& cent->gent->health > 0
		&& cent->gent->client->ps.speed > 0
		&& cent->gent->playerModel >= 0 && cent->gent->ghoul2.size()
		&& !cent->gent->client->ps.powerups[PW_CLOAKED])
	{
		int& next_time = vehExhaustFxTime[cent->currentState.number];
		if (next_time <= cg.time || next_time > cg.time + VEH_EXHAUST_FX_DELAY)
		{
			const playerState_t* parent_ps = &cent->gent->client->ps;
			int fx = p_veh_npc->m_pVehicleInfo->iExhaustFX;
			if (parent_ps->eFlags & EF_JETPACK_ACTIVE && p_veh_npc->m_pVehicleInfo->iTurboFX)
			{
				//cheap way of telling us the vehicle is in "turbo" mode
				fx = p_veh_npc->m_pVehicleInfo->iTurboFX;
			}
			next_time = cg.time + VEH_EXHAUST_FX_DELAY;

			for (int i = 0; fx && i < MAX_VEHICLE_EXHAUSTS && p_veh_npc->m_iExhaustTag[i] != -1; i++)
			{
				if (parent_ps->brokenLimbs & 1 << SHIPSURF_DAMAGE_BACK_HEAVY)
				{
					//engine has taken heavy damage
					if (!Q_irand(0, 1))
					{
						//50% chance of not drawing this engine glow this frame
						continue;
					}
				}
				else if (parent_ps->brokenLimbs & 1 << SHIPSURF_DAMAGE_BACK_LIGHT)
				{
					//engine has taken light damage
					if (!Q_irand(0, 4))
					{
						//20% chance of not drawing this engine glow this frame
						continue;
					}
				}
				CG_PlayEffectIDBolted(fx, cent->gent->playerModel, p_veh_npc->m_iExhaustTag[i], cent->currentState.number,
					cent->lerpOrigin, 0, true);
			}
		}
	}

	//FLYBY sound
	if (cent->currentState.clientNum != cg.predictedPlayerState.m_iVehicleNum
		&& (p_veh_npc->m_pVehicleInfo->soundFlyBy || p_veh_npc->m_pVehicleInfo->soundFlyBy2))
	{
		//not my vehicle
		if (cent->currentState.speed && cg.predictedPlayerState.speed + cent->currentState.speed > 500)
		{
			//he's moving and between the two of us, we're moving fast
			vec3_t diff = {};
			VectorSubtract(cent->lerpOrigin, cg.predictedPlayerState.origin, diff);
			if (VectorLength(diff) < 2048)
			{
				//close
				vec3_t my_fwd = {}, their_fwd = {};
				AngleVectors(cg.predictedPlayerState.viewangles, my_fwd, nullptr, nullptr);
				VectorScale(my_fwd, cg.predictedPlayerState.speed, my_fwd);
				AngleVectors(cent->lerpAngles, their_fwd, nullptr, nullptr);
				VectorScale(their_fwd, cent->currentState.speed, their_fwd);
				if (lastFlyBySound[cent->currentState.clientNum] + FLYBYSOUNDTIME < cg.time)
				{
					//okay to do a flyby sound on this vehicle
					if (DotProduct(my_fwd, their_fwd) < 500)
					{
						int fly_by_sound = 0;
						if (p_veh_npc->m_pVehicleInfo->soundFlyBy && p_veh_npc->m_pVehicleInfo->soundFlyBy2)
						{
							fly_by_sound = Q_irand(0, 1)
								? p_veh_npc->m_pVehicleInfo->soundFlyBy
								: p_veh_npc->m_pVehicleInfo->soundFlyBy2;
						}
						else if (p_veh_npc->m_pVehicleInfo->soundFlyBy)
						{
							fly_by_sound = p_veh_npc->m_pVehicleInfo->soundFlyBy;
						}
						else
						{
							fly_by_sound = p_veh_npc->m_pVehicleInfo->soundFlyBy2;
						}
						cgi_S_StartSound(nullptr, cent->currentState.clientNum, CHAN_LESS_ATTEN, fly_by_sound);
						lastFlyBySound[cent->currentState.clientNum] = cg.time;
					}
				}
			}
		}
	}
}

/*
===============
CG_PlayerCanSeeCent

tests force sight level
===============
*/
qboolean CG_PlayerCanSeeCent(const centity_t* cent)
{
	//return true if this cent is in view
	//NOTE: this is similar to the func SV_PlayerCanSeeEnt in sv_snapshot
	if (cent->currentState.eFlags & EF_FORCE_VISIBLE)
	{
		//can always be seen
		return qtrue;
	}

	if (g_entities[0].client->ps.forcePowerLevel[FP_SEE] < FORCE_LEVEL_2
		&& cent->currentState.eType != ET_PLAYER)
	{
		//TEST: level 1 only sees force hints and enemies
		return qfalse;
	}

	float dot = 0.25f; //1.0f;
	float range = 512.0f;

	switch (g_entities[0].client->ps.forcePowerLevel[FP_SEE])
	{
	case FORCE_LEVEL_1:
		range = 1024.0f;
		break;
	case FORCE_LEVEL_2:
		range = 2048.0f;
		break;
	case FORCE_LEVEL_3:
	case FORCE_LEVEL_4:
	case FORCE_LEVEL_5:
		range = 4096.0f;
		break;
	default:;
	}

	vec3_t cent_dir = {}, look_dir = {};
	VectorSubtract(cent->lerpOrigin, cg.refdef.vieworg, cent_dir);
	const float cent_dist = VectorNormalize(cent_dir);

	if (cent_dist < 128.0f)
	{
		//can always see them if they're really close
		return qtrue;
	}

	if (cent_dist > range)
	{
		//too far away to see them
		return qfalse;
	}

	dot += (0.99f - dot) * cent_dist / range; //the farther away they are, the more in front they have to be

	AngleVectors(cg.refdefViewAngles, look_dir, nullptr, nullptr);

	if (DotProduct(cent_dir, look_dir) < dot)
	{
		//not in force sight cone
		return qfalse;
	}

	return qtrue;
}

/*
===============
CG_AddForceSightShell

Adds the special effect
===============
*/
extern void CG_AddHealthBarEnt(int entNum);
extern void CG_AddBlockPointBarEnt(int entNum);

static void CG_DrawPlayerSphere(const centity_t* cent, vec3_t origin, const float scale, const int shader)
{
	refEntity_t ent = {};
	vec3_t ang = {};
	vec3_t view_dir = {};

	memset(&ent, 0, sizeof ent);

	VectorCopy(origin, ent.origin);
	ent.origin[2] += 9.0;

	VectorSubtract(ent.origin, cg.refdef.vieworg, ent.axis[0]);
	const float v_len = VectorLength(ent.axis[0]);
	if (v_len <= 0.1f)
	{	// Entity is right on vieworg.  quit.
		return;
	}

	VectorCopy(ent.axis[0], view_dir);
	VectorInverse(view_dir);
	VectorNormalize(view_dir);

	vectoangles(ent.axis[0], ang);
	ang[ROLL] += 180.0f;
	ang[PITCH] += 180.0f;
	AnglesToAxis(ang, ent.axis);

	VectorScale(ent.axis[0], scale, ent.axis[0]);
	VectorScale(ent.axis[1], scale, ent.axis[1]);
	VectorScale(ent.axis[2], scale, ent.axis[2]);

	ent.nonNormalizedAxes = qtrue;

	ent.hModel = cgs.media.halfShieldModel;
	ent.customShader = shader;

	cgi_R_AddRefEntityToScene(&ent);

	if (!cg.renderingThirdPerson && cent->currentState.number == cg.predictedPlayerState.clientNum)
	{ //don't do the rest then
		return;
	}
	if (!cg_renderToTextureFX.integer)
	{
		return;
	}

	ang[PITCH] -= 180.0f;
	AnglesToAxis(ang, ent.axis);

	VectorScale(ent.axis[0], scale * 0.5f, ent.axis[0]);
	VectorScale(ent.axis[1], scale * 0.5f, ent.axis[1]);
	VectorScale(ent.axis[2], scale * 0.5f, ent.axis[2]);

	ent.renderfx = (RF_DISTORTION | RF_FORCE_ENT_ALPHA);
	if (shader == cgs.media.invulnerabilityShader)
	{ //ok, ok, this is a little hacky. sorry!
		ent.shaderRGBA[0] = 0;
		ent.shaderRGBA[1] = 255;
		ent.shaderRGBA[2] = 0;
		ent.shaderRGBA[3] = 100;
	}
	else if (shader == cgs.media.ysalimariShader)
	{
		ent.shaderRGBA[0] = 255;
		ent.shaderRGBA[1] = 255;
		ent.shaderRGBA[2] = 0;
		ent.shaderRGBA[3] = 100;
	}
	else if (shader == cgs.media.endarkenmentShader)
	{
		ent.shaderRGBA[0] = 100;
		ent.shaderRGBA[1] = 0;
		ent.shaderRGBA[2] = 0;
		ent.shaderRGBA[3] = 20;
	}
	else if (shader == cgs.media.enlightenmentShader)
	{
		ent.shaderRGBA[0] = 255;
		ent.shaderRGBA[1] = 255;
		ent.shaderRGBA[2] = 255;
		ent.shaderRGBA[3] = 20;
	}
	else
	{ //ysal red/blue, boon
		ent.shaderRGBA[0] = 255.0f;
		ent.shaderRGBA[1] = 255.0f;
		ent.shaderRGBA[2] = 255.0f;
		ent.shaderRGBA[3] = 20;
	}

	ent.radius = 256;

	VectorMA(ent.origin, 40.0f, view_dir, ent.origin);

	ent.customShader = cgi_R_RegisterShader("effects/refract_2");

	cgi_R_AddRefEntityToScene(&ent);
}

void CG_AddForceSightShell(refEntity_t* ent, const centity_t* cent)
{
	ent->customShader = cgs.media.sightShell;
	ent->renderfx &= ~RF_RGB_TINT;
	// See through walls.
	ent->renderfx |= (RF_MORELIGHT | RF_NODEPTH);

	if (cent->currentState.eFlags & EF_FORCE_VISIBLE
		|| cent->currentState.eType == ET_PLAYER && cent->gent && cent->gent->message)
	{
		ent->shaderRGBA[0] = 0;
		ent->shaderRGBA[1] = 0;
		ent->shaderRGBA[2] = 255;
		ent->shaderRGBA[3] = 254;

		cgi_R_AddRefEntityToScene(ent);
		return;
	}

	ent->shaderRGBA[0] = 210;
	ent->shaderRGBA[1] = 145;
	ent->shaderRGBA[2] = 55;

	team_t team = TEAM_NEUTRAL;
	if (cent->gent && cent->gent->client)
	{
		team = cent->gent->client->playerTeam;
	}
	else if (cent->gent && cent->gent->owner)
	{
		if (cent->gent->owner->client)
		{
			team = cent->gent->owner->client->playerTeam;
		}
		else
		{
			team = cent->gent->owner->noDamageTeam;
		}
	}
	switch (team)
	{
	case TEAM_ENEMY:
		if (cent->gent && cent->gent->client)
		{
			if (cent->gent->client->NPC_class == CLASS_DESANN
				|| cent->gent->client->NPC_class == CLASS_SITHLORD
				|| cent->gent->client->NPC_class == CLASS_VADER
				|| cent->gent->client->NPC_class == CLASS_SHADOWTROOPER
				|| cent->gent->client->NPC_class == CLASS_TAVION
				|| cent->gent->client->NPC_class == CLASS_ALORA
				|| cent->gent->client->NPC_class == CLASS_REBORN)
			{
				ent->shaderRGBA[0] = 255;
				ent->shaderRGBA[1] = 120;
				ent->shaderRGBA[2] = 255;
			}
			else if (cent->gent->client->NPC_class == CLASS_SBD
				|| cent->gent->client->NPC_class == CLASS_ASSASSIN_DROID
				|| cent->gent->client->NPC_class == CLASS_BATTLEDROID
				|| cent->gent->client->NPC_class == CLASS_DROIDEKA
				|| cent->gent->client->NPC_class == CLASS_SABER_DROID)
			{
				ent->shaderRGBA[0] = 100;
				ent->shaderRGBA[1] = 90;
				ent->shaderRGBA[2] = 160;
			}
			else if (cent->gent->client->NPC_class == CLASS_BOBAFETT
				|| cent->gent->client->NPC_class == CLASS_ROCKETTROOPER
				|| cent->gent->client->NPC_class == CLASS_MANDO)
			{
				ent->shaderRGBA[0] = 85;
				ent->shaderRGBA[1] = 155;
				ent->shaderRGBA[2] = 210;
			}
			else if (cent->gent->client->NPC_class == CLASS_TUSKEN)
			{
				ent->shaderRGBA[0] = 255;
				ent->shaderRGBA[1] = 120;
				ent->shaderRGBA[2] = 0;
			}
			else if (cent->gent->client->NPC_class == CLASS_MARK1
				|| cent->gent->client->NPC_class == CLASS_MARK2
				|| cent->gent->client->NPC_class == CLASS_GALAKMECH)
			{
				ent->shaderRGBA[0] = 10;
				ent->shaderRGBA[1] = 10;
				ent->shaderRGBA[2] = 10;
			}
			else if (cent->gent->client->NPC_class == CLASS_IMPERIAL)
			{
				ent->shaderRGBA[0] = 255;
				ent->shaderRGBA[1] = 255;
				ent->shaderRGBA[2] = 0;
			}
			else
			{
				ent->shaderRGBA[0] = 255;
				ent->shaderRGBA[1] = 50;
				ent->shaderRGBA[2] = 50;
			}
		}
		break;
	case TEAM_PLAYER:
		if (cent->gent && cent->gent->client)
		{
			if (cent->gent->client->NPC_class == CLASS_JEDI
				|| cent->gent->client->NPC_class == CLASS_LUKE
				|| cent->gent->client->NPC_class == CLASS_KYLE
				|| cent->gent->client->NPC_class == CLASS_YODA)
			{
				ent->shaderRGBA[0] = 0;
				ent->shaderRGBA[1] = 120;
				ent->shaderRGBA[2] = 0;
			}
			else if (cent->gent->client->NPC_class == CLASS_R2D2
				|| cent->gent->client->NPC_class == CLASS_R5D2
				|| cent->gent->client->NPC_class == CLASS_PROTOCOL)
			{
				ent->shaderRGBA[0] = 255;
				ent->shaderRGBA[1] = 255;
				ent->shaderRGBA[2] = 230;
			}
			else if (cent->gent->client->NPC_class == CLASS_JAN)
			{
				ent->shaderRGBA[0] = 125;
				ent->shaderRGBA[1] = 255;
				ent->shaderRGBA[2] = 230;
			}
			else
			{
				ent->shaderRGBA[0] = 75;
				ent->shaderRGBA[1] = 75;
				ent->shaderRGBA[2] = 255;
			}
		}
		break;
	case TEAM_FREE:
		if (cent->gent && cent->gent->client)
		{
			if (cent->gent->client->NPC_class == CLASS_TUSKEN)
			{
				ent->shaderRGBA[0] = 255;
				ent->shaderRGBA[1] = 120;
				ent->shaderRGBA[2] = 0;
			}
			else if (cent->gent->client->NPC_class == CLASS_RANCOR
				|| cent->gent->client->NPC_class == CLASS_WAMPA
				|| cent->gent->client->NPC_class == CLASS_SAND_CREATURE)
			{
				ent->shaderRGBA[0] = 255;
				ent->shaderRGBA[1] = 0;
				ent->shaderRGBA[2] = 0;
			}
			else
			{
				ent->shaderRGBA[0] = 75;
				ent->shaderRGBA[1] = 75;
				ent->shaderRGBA[2] = 255;
			}
		}
		break;
	case TEAM_SOLO:
		if (cent->gent && cent->gent->client)
		{
			if (cent->gent->client->NPC_class == CLASS_TUSKEN)
			{
				ent->shaderRGBA[0] = 255;
				ent->shaderRGBA[1] = 120;
				ent->shaderRGBA[2] = 0;
			}
			else if (cent->gent->client->NPC_class == CLASS_RANCOR
				|| cent->gent->client->NPC_class == CLASS_WAMPA
				|| cent->gent->client->NPC_class == CLASS_SAND_CREATURE)
			{
				ent->shaderRGBA[0] = 255;
				ent->shaderRGBA[1] = 0;
				ent->shaderRGBA[2] = 0;
			}
			else
			{
				ent->shaderRGBA[0] = 255;
				ent->shaderRGBA[1] = 255;
				ent->shaderRGBA[2] = 255;
			}
		}
		break;
	default:;
	}

	if (g_entities[0].client->ps.forcePowerLevel[FP_SEE] > FORCE_LEVEL_2)
	{
		//TEST: level 3 also displays health
		if (cent->gent && cent->gent->health > 0 && cent->gent->max_health > 0)
		{
			//draw a health bar over them
			CG_AddHealthBarEnt(cent->currentState.clientNum);
		}
	}

	if (g_entities[0].client->ps.forcePowerLevel[FP_SEE] < FORCE_LEVEL_2)
	{
		//only level 2+ can see players through walls
		ent->renderfx &= ~RF_NODEPTH;
	}

	cgi_R_AddRefEntityToScene(ent);
}

static void CG_RGBForSaberColor(const saber_colors_t color, vec3_t rgb)
{
	constexpr int saberNum = 0;
	const saberInfo_t* saber_info = &cg_entities->gent->client->ps.saber[saberNum];

	switch (color)
	{
	case SABER_RED:
		VectorSet(rgb, 1.0f, 0.2f, 0.2f);
		break;
	case SABER_ORANGE:
		VectorSet(rgb, 1.0f, 0.5f, 0.1f);
		break;
	case SABER_YELLOW:
		VectorSet(rgb, 1.0f, 1.0f, 0.2f);
		break;
	case SABER_GREEN:
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
		break;
	case SABER_BLUE:
		VectorSet(rgb, 0.2f, 0.4f, 1.0f);
		break;
	case SABER_PURPLE:
		VectorSet(rgb, 0.9f, 0.2f, 1.0f);
		break;
	case SABER_PIMP:
	case SABER_SCRIPTED:
	case SABER_RGB:
		VectorSet(rgb, (color & 0xff) / 255.0f, (color >> 8 & 0xff) / 255.0f, (color >> 16 & 0xff) / 255.0f);
		break;
	case SABER_BLACK:
		VectorSet(rgb, 0.0f, 0.0f, 0.0f);
		break;
	case SABER_WHITE:
		VectorSet(rgb, 1.0f, 1.0f, 1.0f);
		break;
	case SABER_LIME:
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
		break;
	case SABER_CUSTOM:
		VectorSet(rgb, saber_info->saberDLightColor[0], saber_info->saberDLightColor[1],
			saber_info->saberDLightColor[2]);
		break;
	default: //SABER_RGB
		VectorSet(rgb, (color & 0xff) / 255.0f, (color >> 8 & 0xff) / 255.0f, (color >> 16 & 0xff) / 255.0f);
		break;
	}
}

/*
===============
Saber slice (Jedi Survivor style cuts, see g_combat.cpp G_SaberSlice)

CG_SaberSliceApply turns the cuts stored on gent (bone space planes) into the
world space planes the renderer wants (RF_SABERSLICE), draws the glowing cut
faces for the vanilla renderer and puffs embers while a cut is still hot.
Call it on the final refEntity, just before it is added to the scene.
Returns qfalse when a cut-off piece can't be placed (then don't draw it,
or the whole body would show).
===============
*/
static qboolean CG_SaberSliceUseCaps()
{
	if (cg_saberSliceCaps.integer <= 0)
	{
		return qfalse;
	}
	if (cg_saberSliceCaps.integer >= 2)
	{
		return qtrue;
	}
	// rend2 draws the inside of the body as molten metal by itself
	return static_cast<qboolean>(!strstr(cg_saberSliceRenderer.string, "rend2"));
}

// model space (where the ghoul2 vertices are) -> world, the way the renderer places the model
static void CG_SaberSliceModelToWorld(const refEntity_t* ent, const vec3_t in, vec3_t out)
{
	VectorCopy(ent->origin, out);
	VectorMA(out, in[0], ent->axis[0], out);
	VectorMA(out, in[1], ent->axis[1], out);
	VectorMA(out, in[2], ent->axis[2], out);
}

static void CG_SaberSlicePlaneToWorld(const refEntity_t* ent, const float* model_plane, float* out)
{
	// p_world = origin + sum v_k axis[k]; the axes may be scaled (ScaleModelAxis)
	vec3_t n = { 0, 0, 0 };
	for (int k = 0; k < 3; k++)
	{
		const float len_sq = DotProduct(ent->axis[k], ent->axis[k]);
		if (len_sq > 0.0001f)
		{
			VectorMA(n, model_plane[k] / len_sq, ent->axis[k], n);
		}
	}
	float d = model_plane[3] + DotProduct(n, ent->origin);
	const float len = VectorLength(n);
	if (len > 0.0001f)
	{
		VectorScale(n, 1.0f / len, n);
		d /= len;
	}
	VectorCopy(n, out);
	out[3] = d;
}

static qboolean CG_SaberSliceBoltModel(gentity_t* gent, const int bolt, mdxaBone_t* m)
{
	if (bolt < 0 || gent->playerModel < 0 || gent->playerModel >= gent->ghoul2.size())
	{
		return qfalse;
	}
	// no angles, no origin, no scale: the model space the renderer skins the vertices in
	return gi.G2API_GetBoltMatrix(gent->ghoul2, gent->playerModel, bolt, m, vec3_origin, vec3_origin, cg.time,
		cgs.model_draw, vec3_origin);
}

// the bone segment a cut slot uses on this body's skeleton (tr_types.h SaberSlice_Seg), nullptr if none
static const saberSliceSeg_t* CG_SaberSliceSeg(gentity_t* gent, const int slot)
{
	if (gent->playerModel < 0 || gent->playerModel >= gent->ghoul2.size())
	{
		return nullptr;
	}
	return SaberSlice_FindSeg(slot, [](void* g2, const char* name) -> int
		{
			return gi.G2API_AddBolt(static_cast<CGhoul2Info*>(g2), name) >= 0;
		}, &gent->ghoul2[gent->playerModel]);
}

// the middle of cut s's face on the drawn body - where the bone line crosses the cut's plane (world) - with the bone's
// direction u and how straight the plane stands on it (nu, at least 0.3). qfalse: no such segment on this skeleton.
static qboolean CG_SaberSliceFaceCenter(gentity_t* gent, const refEntity_t* ent, const int s, const float* world_plane, vec3_t center, vec3_t u,
	float* nu_out)
{
	const saberSliceSeg_t* slice_seg = CG_SaberSliceSeg(gent, gent->saberSliceBone[s]);
	if (!slice_seg)
	{
		return qfalse;
	}
	const int child_bolt = gi.G2API_AddBolt(&gent->ghoul2[gent->playerModel], slice_seg->child);
	mdxaBone_t m_joint = {}, m_child = {};
	if (!CG_SaberSliceBoltModel(gent, gent->saberSliceBolt[s], &m_joint) || !CG_SaberSliceBoltModel(gent, child_bolt, &m_child))
	{
		return qfalse;
	}
	vec3_t joint = {}, child = {};
	{
		const vec3_t j = { m_joint.matrix[0][3], m_joint.matrix[1][3], m_joint.matrix[2][3] };
		const vec3_t c = { m_child.matrix[0][3], m_child.matrix[1][3], m_child.matrix[2][3] };
		CG_SaberSliceModelToWorld(ent, j, joint);
		CG_SaberSliceModelToWorld(ent, c, child);
	}
	VectorSubtract(child, joint, u);
	const float seg = VectorNormalize(u);
	if (seg < 0.5f)
	{
		return qfalse;
	}
	float nu = DotProduct(world_plane, u);
	if (fabsf(nu) < 0.3f)
	{
		nu = nu < 0.0f ? -0.3f : 0.3f;
	}
	// where the bone line crosses the plane
	{
		float t = (world_plane[3] - DotProduct(world_plane, joint)) / nu;
		t = Com_Clamp(-seg, seg * 2.0f, t);
		VectorMA(joint, t, u, center);
	}
	*nu_out = nu;
	return qtrue;
}

// the glowing cut face: the bone's cross section (ellipse) laid on the cut plane
static void CG_SaberSliceDrawCap(gentity_t* gent, const refEntity_t* ent, const int s, const float* world_plane, const float heat, const float side)
{
	const int b = gent->saberSliceBone[s];
	const saberSliceSeg_t* slice_seg = CG_SaberSliceSeg(gent, b);
	vec3_t u = {}, n = {}, center = {};
	float nu = 0.0f;
	if (!slice_seg || !CG_SaberSliceFaceCenter(gent, ent, s, world_plane, center, u, &nu))
	{
		return;
	}
	VectorCopy(world_plane, n);
	// cross section axes, perpendicular to the bone
	float scale = 1.0f;
	if (gent->s.modelScale[2] > 0.0f)
	{
		scale = gent->s.modelScale[2];
	}
	const float r = slice_seg->radius * scale * 0.95f;
	float rx = r, ry = r;
	vec3_t a = {}, c2 = {};
	if (SaberSlice_IsTorso(b))
	{
		// wider side to side than front to back; ent->axis[1] is the body's left
		VectorCopy(ent->axis[1], a);
		rx = r * 1.3f;
		ry = r * 0.85f;
	}
	else
	{
		PerpendicularVector(a, u);
	}
	VectorMA(a, -DotProduct(a, u), u, a);
	if (VectorNormalize(a) < 0.001f)
	{
		PerpendicularVector(a, u);
	}
	CrossProduct(u, a, c2);

	// cool from orange-white to dark red
	const float h = Com_Clamp(0.0f, 1.0f, heat);
	const byte col[4] = {
		static_cast<byte>(110 + 145 * h),
		static_cast<byte>(18 + 170 * h * h),
		static_cast<byte>(6 + 70 * h * h * h),
		static_cast<byte>(200 + 55 * h)
	};

	constexpr int CAP_VERTS = 16;
	polyVert_t verts[CAP_VERTS]{};
	for (int i = 0; i < CAP_VERTS; i++)
	{
		const float ang = 6.2831853f * i / CAP_VERTS;
		const float cs = cosf(ang), sn = sinf(ang);
		vec3_t p = {};
		VectorScale(a, rx * cs, p);
		VectorMA(p, ry * sn, c2, p);
		// slide along the bone onto the cut plane, then a hair towards the side that stays
		VectorMA(p, -DotProduct(n, p) / nu, u, p);
		VectorAdd(center, p, verts[i].xyz);
		VectorMA(verts[i].xyz, 0.3f * side, n, verts[i].xyz);
		verts[i].st[0] = 0.5f + 0.5f * cs;
		verts[i].st[1] = 0.5f + 0.5f * sn;
		verts[i].modulate[0] = col[0];
		verts[i].modulate[1] = col[1];
		verts[i].modulate[2] = col[2];
		verts[i].modulate[3] = col[3];
	}
	// the cap shader comes with the mod's pk3; without it a plain vertex coloured disc
	cgi_R_AddPolyToScene(cgs.media.saberSliceCapShader ? cgs.media.saberSliceCapShader : cgs.media.whiteShader, CAP_VERTS, verts);
}

extern qboolean G_SaberSliceGoneOn(); // g_combat.cpp
extern int G_SaberSliceFaces(gentity_t* ent);

qboolean CG_SaberSliceApply(gentity_t* gent, refEntity_t* ent)
{
	if (!gent || gent->saberSliceCount <= 0 || !ent || !ent->ghoul2 || gent->playerModel < 0)
	{
		return qtrue;
	}
	const int count = gent->saberSliceCount < MAX_SABER_SLICES ? gent->saberSliceCount : MAX_SABER_SLICES;
	const qboolean caps = CG_SaberSliceUseCaps();
	const int cool_time = cg_saberSliceCoolTime.integer > 100 ? cg_saberSliceCoolTime.integer : 100;
	float hottest = 0.0f;
	// which cuts have their face on this entity, and where the newest cut's face is for its embers (DH 2026-12-03)
	const qboolean gone_on = G_SaberSliceGoneOn();
	const int faces = gone_on ? G_SaberSliceFaces(gent) : -1;
	qboolean ember_at_face = qfalse;
	vec3_t ember_at = {}, ember_dir = {};
	// a droid (or a piece of one) is cut metal: hot metal cut face and sparks, no flesh (DH 2026-10-31)
	const gentity_t* body = gent->client ? gent : gent->owner;
	qboolean metal = qfalse;
	if (body && body->client)
	{
		switch (body->client->NPC_class)
		{
		case CLASS_SBD: case CLASS_BATTLEDROID: case CLASS_GONK: case CLASS_INTERROGATOR: case CLASS_MARK1:
		case CLASS_MARK2: case CLASS_MOUSE: case CLASS_PROBE: case CLASS_PROTOCOL: case CLASS_R2D2: case CLASS_R5D2:
		case CLASS_SEEKER: case CLASS_REMOTE: case CLASS_SENTRY: case CLASS_DROIDEKA: case CLASS_ASSASSIN_DROID:
		case CLASS_SABER_DROID: case CLASS_GALAKMECH:
			metal = qtrue;
			break;
		default:
			break;
		}
	}

	ent->sliceCount = 0;
	ent->sliceInvert = 0;
	for (int s = 0; s < count; s++)
	{
		mdxaBone_t m = {};
		float model_plane[4] = {};
		if (!CG_SaberSliceBoltModel(gent, gent->saberSliceBolt[s], &m)
			|| !SaberSlice_PlaneFromBone(m.matrix, &gent->saberSliceLocal[s * 6], model_plane))
		{
			if (gent->saberSliceInvert & 1 << s)
			{
				ent->renderfx &= ~RF_SABERSLICE;
				ent->sliceCount = 0;
				return qfalse; // the piece would show the whole body
			}
			continue; // the body just skips this cut for a frame
		}
		const int n = ent->sliceCount++;
		CG_SaberSlicePlaneToWorld(ent, model_plane, ent->slicePlane[n]);
		ent->sliceBone[n] = gent->saberSliceBone[s];
		const qboolean piece = static_cast<qboolean>((gent->saberSliceInvert & 1 << s) != 0);
		if (piece)
		{
			ent->sliceInvert |= 1 << n;
		}
		const float heat = 1.0f - static_cast<float>(cg.time - gent->saberSliceTime[s]) / cool_time;
		if (heat > hottest)
		{
			hottest = heat;
		}
		// only a face the entity has: a cut whose stump went with another piece has none here (its disc hung at the
		// unseen bone beside the body, DH 2026-12-03)
		if (caps && (faces & 1 << s) != 0)
		{
			// the body keeps the negative side, the piece the positive side
			CG_SaberSliceDrawCap(gent, ent, s, ent->slicePlane[n], heat, piece ? 1.0f : -1.0f);
		}
		if (gone_on && s == count - 1 && heat > (metal ? 0.6f : 0.25f) && gent->saberSliceFxTime <= cg.time)
		{
			// the embers come from the newest cut's face itself, not from its anchor joint: on a piece that joint is in
			// its unseen rest - they hung beside the piece (DH 2026-12-03). Out of the face, away from the entity.
			vec3_t u = {};
			float nu = 0.0f;
			ember_at_face = CG_SaberSliceFaceCenter(gent, ent, s, ent->slicePlane[n], ember_at, u, &nu);
			VectorScale(ent->slicePlane[n], piece ? -1.0f : 1.0f, ember_dir);
		}
		// the renderer places the cut on the skeleton it draws (smoothed, ragdoll), so it gets the bone space plane;
		// the world plane above was only for the cap disc. Our bolt matrices are unsmoothed: a falling ragdoll
		// could show a cut off head on the body again (DH video 2026-10-31)
		memcpy(ent->slicePlane[n], &gent->saberSliceLocal[s * 6], sizeof(float) * 4);
		// ... and who goes with the cut-away side, as the game decided when it cut (0 0: not decided; DH 2026-12-02)
		ent->sliceOwned[n][0] = gent->saberSliceLocal[s * 6 + 4];
		ent->sliceOwned[n][1] = gent->saberSliceLocal[s * 6 + 5];
		ent->sliceBone[n] |= SABERSLICE_PLANE_LOCAL | (metal ? SABERSLICE_METAL : 0);
	}
	if (ent->sliceCount <= 0)
	{
		ent->renderfx &= ~RF_SABERSLICE;
		return qtrue;
	}
	ent->renderfx |= RF_SABERSLICE;
	ent->sliceHeat = Com_Clamp(0.0f, 1.0f, hottest);

	// embers and smoke from a hot cut (sparks from hot metal)
	if (hottest > (metal ? 0.6f : 0.25f) && gent->saberSliceFxTime <= cg.time)
	{
		gent->saberSliceFxTime = cg.time + 700;
		const int s = count - 1;
		if (ember_at_face)
		{
			CG_PlayEffect(metal ? "sparks/spark_nosnd" : "saber/limb_bolton", ember_at, ember_dir);
		}
		else if (gent->saberSliceBolt[s] >= 0)
		{
			CG_PlayEffectBolted(metal ? "sparks/spark_nosnd" : "saber/limb_bolton", gent->playerModel, gent->saberSliceBolt[s], gent->s.number,
				ent->origin);
		}
	}
	return qtrue;
}

/*
===============
CG_AddRefEntityWithPowerups

Adds a piece with modifications or duplications for powerups
===============
*/
extern vmCvar_t cg_thirdPersonAlpha;

/*
===============
CG_MPPowerupVisuals

MP map powerups in SP (2026-12-03, g_items.cpp): the MP shells round whoever holds a ysalamiri,
boon or enlightenment, and the holocrons he carries circling above him (MP cg_players.c)
===============
*/
extern const char* const g_mpHolocronModels[MP_NUM_HOLOCRONS];

static void CG_MPPowerupVisuals(centity_t* cent)
{
	const gentity_t* gent = cent->gent;

	if (!gent || !gent->client || gent->health <= 0)
	{
		return;
	}
	const gclient_t* cl = gent->client;

	if (cl->mpYsalTime > cg.time)
	{
		CG_DrawPlayerSphere(cent, cent->lerpOrigin, 1.4f, cgs.media.ysalimariShader);
	}
	if (cl->mpBoonTime > cg.time)
	{
		CG_DrawPlayerSphere(cent, cent->lerpOrigin, 2.0f, cgs.media.boonShader);
	}
	if (cl->mpEnlightenTime > cg.time)
	{
		CG_DrawPlayerSphere(cent, cent->lerpOrigin, 2.0f,
			cl->mpEnlightenSide == FORCE_DARKSIDE ? cgs.media.endarkenmentShader : cgs.media.enlightenmentShader);
	}

	int carried = 0;
	for (int i = 0; i < MP_NUM_HOLOCRONS; i++)
	{
		if (cl->mpHolocronsCarried[i])
		{
			carried++;
		}
	}
	if (!carried)
	{
		return;
	}

	static qhandle_t holocronModels[MP_NUM_HOLOCRONS];
	static int holocronEpoch = 0;
	if (holocronEpoch != cg_mediaEpoch)
	{	// (2026-12-20) after a vid_restart the old handles are other models' (cg_mediaEpoch)
		holocronEpoch = cg_mediaEpoch;
		memset(holocronModels, 0, sizeof holocronModels);
	}
	int n = 0;
	for (int i = 0; i < MP_NUM_HOLOCRONS; i++)
	{
		if (!cl->mpHolocronsCarried[i])
		{
			continue;
		}
		if (!holocronModels[i])
		{
			holocronModels[i] = cgi_R_RegisterModel(g_mpHolocronModels[i]);
		}

		refEntity_t re = {};
		const float ang = DEG2RAD(cg.time * 0.1f + n * (360.0f / carried));
		VectorCopy(cent->lerpOrigin, re.origin);
		re.origin[0] += cos(ang) * 20.0f;
		re.origin[1] += sin(ang) * 20.0f;
		re.origin[2] += 44.0f + sin(cg.time * 0.004f + n) * 3.0f;
		vec3_t angles = { 0, cg.time * 0.2f, 0 };
		AnglesToAxis(angles, re.axis);
		VectorScale(re.axis[0], 0.5f, re.axis[0]);
		VectorScale(re.axis[1], 0.5f, re.axis[1]);
		VectorScale(re.axis[2], 0.5f, re.axis[2]);
		re.nonNormalizedAxes = qtrue;
		re.hModel = holocronModels[i];
		re.renderfx = RF_NOSHADOW;
		VectorCopy(re.origin, re.lightingOrigin);
		cgi_R_AddRefEntityToScene(&re);
		n++;
	}
}

void CG_AddRefEntityWithPowerups(refEntity_t* ent, int powerups, centity_t* cent)
{
	qboolean doing_dash_action = cg.predictedPlayerState.communicatingflags & 1 << CF_DASHING ? qtrue : qfalse;
	refEntity_t legs = {};

	if (!cent)
	{
		cgi_R_AddRefEntityToScene(ent);
		return;
	}
	gentity_t* gent = cent->gent;
	if (!gent)
	{
		cgi_R_AddRefEntityToScene(ent);
		return;
	}
	if (gent->client->ps.powerups[PW_DISRUPTION] < cg.time)
	{
		//disruptor
		if (powerups & 1 << PW_DISRUPTION)
		{
			//stop drawing him after this effect
			gent->client->ps.eFlags |= EF_NODRAW;
			return;
		}
	}

	if (gent->markTime > level.time)
	{
		ent->renderfx &= ~RF_RGB_TINT;
		ent->customShader = 0;
		cgi_R_AddRefEntityToScene(ent);

		ent->customShader = cgs.media.playerShieldDamage;
		ent->renderfx |= RF_RGB_TINT;

		ent->shaderRGBA[0] = 255;
		ent->shaderRGBA[1] = 120;
		ent->shaderRGBA[2] = 255;

		ent->shaderRGBA[3] = 0;

		ent->renderfx &= ~RF_ALPHA_FADE;
		cgi_R_AddRefEntityToScene(ent);
		cgi_R_AddLightToScene(cent->lerpOrigin, 60 + (rand() & 20), 1, 0.2f, 0.2f); //red
	}

	//get the dude's color choice in
	ent->shaderRGBA[0] = gent->client->renderInfo.customRGBA[0];
	ent->shaderRGBA[1] = gent->client->renderInfo.customRGBA[1];
	ent->shaderRGBA[2] = gent->client->renderInfo.customRGBA[2];
	ent->shaderRGBA[3] = gent->client->renderInfo.customRGBA[3];

	for (int index = 0; index < MAX_CVAR_TINT; index++)
	{
		ent->newShaderRGBA[index][0] = gent->client->renderInfo.newCustomRGBA[index][0];
		ent->newShaderRGBA[index][1] = gent->client->renderInfo.newCustomRGBA[index][1];
		ent->newShaderRGBA[index][2] = gent->client->renderInfo.newCustomRGBA[index][2];
		ent->newShaderRGBA[index][3] = gent->client->renderInfo.newCustomRGBA[index][3];
	}
	//get the saber colours
	if (gent->client->ps.weapon == WP_SABER)
	{
		vec3_t rgb = { 1,1,1 };

		CG_RGBForSaberColor(gent->client->ps.saber[0].blade[0].color, rgb);
		ent->newShaderRGBA[TINT_BLADE1][0] = 0xff * rgb[0];
		ent->newShaderRGBA[TINT_BLADE1][1] = 0xff * rgb[1];
		ent->newShaderRGBA[TINT_BLADE1][2] = 0xff * rgb[2];

		if (gent->client->ps.dualSabers)
		{
			CG_RGBForSaberColor(gent->client->ps.saber[1].blade[0].color, rgb);
			ent->newShaderRGBA[TINT_BLADE2][0] = 0xff * rgb[0];
			ent->newShaderRGBA[TINT_BLADE2][1] = 0xff * rgb[1];
			ent->newShaderRGBA[TINT_BLADE2][2] = 0xff * rgb[2];
		}
	}

	memset(&legs, 0, sizeof legs);

	if (cent->gent->s.number == 0 || G_ControlledByPlayer(cent->gent))
	{
		float alpha = 1.0f;
		if (cg.overrides.active & CG_OVERRIDE_3RD_PERSON_APH)
		{
			alpha = cg.overrides.thirdPersonAlpha;
		}
		else
		{
			alpha = cg_thirdPersonAlpha.value;
		}

		if (alpha < 1.0f)
		{
			ent->renderfx |= RF_ALPHA_FADE;
			ent->shaderRGBA[3] *= alpha;
		}
	}

	// If certain states are active, we don't want to add in the regular body
	if (!gent->client->ps.powerups[PW_CLOAKED] &&
		!gent->client->ps.powerups[PW_UNCLOAKING] &&
		!gent->client->ps.powerups[PW_DISRUPTION])
	{
		cgi_R_AddRefEntityToScene(ent);
	}

	// Disruptor Gun Alt-fire
	if (gent->client->ps.powerups[PW_DISRUPTION])
	{
		// I guess when something dies, it looks like pos1 gets set to the impact point on death, we can do fun stuff with this
		vec3_t temp_ang = {};
		VectorSubtract(gent->pos1, ent->origin, ent->oldorigin);
		//er, adjust this to get the proper position in model space... account for yaw
		float temp_length = VectorNormalize(ent->oldorigin);
		vectoangles(ent->oldorigin, temp_ang);
		temp_ang[YAW] -= gent->client->ps.viewangles[YAW];
		AngleVectors(temp_ang, ent->oldorigin, nullptr, nullptr);
		VectorScale(ent->oldorigin, temp_length, ent->oldorigin);

		ent->endTime = gent->fx_time;

		ent->renderfx |= RF_DISINTEGRATE2;
		ent->customShader = cgs.media.disruptorShader;
		cgi_R_AddRefEntityToScene(ent);

		ent->renderfx &= ~RF_DISINTEGRATE2;
		ent->renderfx |= RF_DISINTEGRATE1;
		ent->customShader = 0;
		cgi_R_AddRefEntityToScene(ent);

		if (cg.time - ent->endTime < 1000 && cg_timescale.value * cg_timescale.value * Q_flrand(0.0f, 1.0f) > 0.05f)
		{
			vec3_t fx_org = {};
			mdxaBone_t boltMatrix = {};

			gi.G2API_GetBoltMatrix(cent->gent->ghoul2, gent->playerModel, gent->torsoBolt, &boltMatrix,
				gent->currentAngles, ent->origin, cg.time, cgs.model_draw, gent->s.modelScale);
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, fx_org);

			VectorMA(fx_org, -18, cg.refdef.viewaxis[0], fx_org);
			fx_org[2] += Q_flrand(-1.0f, 1.0f) * 20;
			theFxScheduler.PlayEffect(cgs.effects.mDisruptorDeathSmoke, fx_org);

			if (Q_flrand(0.0f, 1.0f) > 0.5f)
			{
				theFxScheduler.PlayEffect(cgs.effects.mDisruptorDeathSmoke, fx_org);
			}
		}
	}

	// Cloaking & Uncloaking Technology
	//----------------------------------------

	if (powerups & 1 << PW_UNCLOAKING)
	{
		//in the middle of cloaking
		if (cg.snap->ps.forcePowersActive & 1 << FP_SEE
			&& cg.snap->ps.clientNum != cent->currentState.number
			&& CG_PlayerCanSeeCent(cent))
		{
			//just draw him
			cgi_R_AddRefEntityToScene(ent);
		}
		else
		{
			float perc = static_cast<float>(gent->client->ps.powerups[PW_UNCLOAKING] - cg.time) / 2000.0f;
			if (powerups & 1 << PW_CLOAKED)
			{
				//actually cloaking, so reverse it
				perc = 1.0f - perc;
			}

			if (perc >= 0.0f && perc <= 1.0f)
			{
				ent->renderfx &= ~RF_ALPHA_FADE;
				ent->renderfx |= RF_RGB_TINT;
				ent->shaderRGBA[0] = ent->shaderRGBA[1] = ent->shaderRGBA[2] = 255.0f * perc;
				ent->shaderRGBA[3] = 0;
				ent->customShader = cgs.media.cloakedShader;
				cgi_R_AddRefEntityToScene(ent);

				ent->shaderRGBA[0] = ent->shaderRGBA[1] = ent->shaderRGBA[2] = 255;
				ent->shaderRGBA[3] = 255 * (1.0f - perc); // let model alpha in
				ent->customShader = 0; // use regular skin
				ent->renderfx &= ~RF_RGB_TINT;
				ent->renderfx |= RF_ALPHA_FADE;
				cgi_R_AddRefEntityToScene(ent);
			}
		}
	}
	else if (powerups & 1 << PW_CLOAKED)
	{
		//fully cloaked
		if ((cg.snap->ps.forcePowersActive & (1 << FP_SEE))
			&& cg.snap->ps.clientNum != cent->currentState.number
			&& CG_PlayerCanSeeCent(cent))
		{//just draw him
			cgi_R_AddRefEntityToScene(ent);
		}
		else
		{
			if (cg_renderToTextureFX.integer && cg_shadows.integer != 2 && cgs.glconfig.stencilBits >= 4)
			{
				cgi_R_SetRefractProp(1.0f, 0.0f, qfalse, qfalse); //don't need to do this every frame.. but..
				ent->customShader = 2; //crazy "refractive" shader
				cgi_R_AddRefEntityToScene(ent);
				ent->customShader = 0;
			}
			else
			{
				//stencil buffer's in use, sorry
				ent->renderfx = 0; //&= ~(RF_RGB_TINT|RF_ALPHA_FADE);
				ent->shaderRGBA[0] = ent->shaderRGBA[1] = ent->shaderRGBA[2] = ent->shaderRGBA[3] = 255;
				ent->customShader = cgs.media.cloakedShader;
				cgi_R_AddRefEntityToScene(ent);
			}
		}
	}

	// Electricity
	//------------------------------------------------
	if (powerups & 1 << PW_SHOCKED)
	{
		int dif = gent->client->ps.powerups[PW_SHOCKED] - cg.time;

		if (dif > 0 && Q_flrand(0.0f, 1.0f) > 0.4f)
		{
			// fade out over the last 500 ms
			int brightness = 255;

			if (dif < 500)
			{
				brightness = floor((dif - 500.0f) / 500.0f * 255.0f);
			}

			ent->renderfx |= RF_RGB_TINT;
			ent->shaderRGBA[0] = ent->shaderRGBA[1] = ent->shaderRGBA[2] = brightness;
			ent->shaderRGBA[3] = 255;

			if (rand() & 1)
			{
				ent->customShader = cgs.media.electricBodyShader;
			}
			else
			{
				ent->customShader = cgs.media.electricBody2Shader;
			}

			cgi_R_AddRefEntityToScene(ent);

			if (Q_flrand(0.0f, 1.0f) > 0.9f)
				cgi_S_StartSound(ent->origin, gent->s.number, CHAN_AUTO,
					cgi_S_RegisterSound("sound/effects/energy_crackle.wav"));
		}
	}
	//------------------------------------------------
	if (powerups & 1 << PW_STUNNED)
	{
		int dif = gent->client->ps.powerups[PW_STUNNED] - cg.time;

		if (dif > 0 && Q_flrand(0.0f, 1.0f) > 0.4f)
		{
			// fade out over the last 500 ms
			int brightness = 255;

			if (dif < 500)
			{
				brightness = floor((dif - 500.0f) / 500.0f * 255.0f);
			}

			ent->renderfx |= RF_RGB_TINT;
			ent->shaderRGBA[0] = ent->shaderRGBA[1] = ent->shaderRGBA[2] = brightness;
			ent->shaderRGBA[3] = 255;

			if (rand() & 1)
			{
				ent->customShader = cgs.media.shockBodyShader;
			}
			else
			{
				ent->customShader = cgs.media.shockBody2Shader;
			}

			cgi_R_AddRefEntityToScene(ent);

			if (Q_flrand(0.0f, 1.0f) > 0.9f)
				cgi_S_StartSound(ent->origin, gent->s.number, CHAN_AUTO,
					cgi_S_RegisterSound("sound/effects/energy_crackle.wav"));
		}
	}

	// FORCE speed does blur trails
	//------------------------------------------------------
	if (!doing_dash_action
		&& cg_speedTrail.integer
		&& (gent->client->ps.forcePowersActive & 1 << FP_SPEED //in force speed
			|| cent->gent->client->ps.legsAnim == BOTH_FORCELONGLEAP_START
			//or force long jump - FIXME: only 1st half of that anim?
			|| cent->gent->client->ps.legsAnim == BOTH_FORCELONGLEAP_ATTACK //or force long jump attack
			|| cent->gent->client->ps.legsAnim == BOTH_FORCEJUMPDASH_START //or the force jump dash
			|| cent->gent->client->ps.legsAnim == BOTH_FORCEJUMPDASH_ATTACK)
		&& (gent->s.number || cg.renderingThirdPerson)) // looks dumb doing this with first peron mode on
	{
		localEntity_t* ex = nullptr;

		ex = CG_AllocLocalEntity();
		ex->leType = LE_FADE_MODEL;
		memcpy(&ex->refEntity, ent, sizeof(refEntity_t));

		ex->refEntity.renderfx |= RF_ALPHA_FADE | RF_NOSHADOW | RF_G2MINLOD;
		ex->startTime = cg.time;
		ex->endTime = ex->startTime + 75;
		VectorCopy(ex->refEntity.origin, ex->pos.trBase);
		VectorClear(ex->pos.trDelta);

		if (gent->client->renderInfo.customRGBA[0]
			|| gent->client->renderInfo.customRGBA[1]
			|| gent->client->renderInfo.customRGBA[2])
		{
			ex->color[0] = gent->client->renderInfo.customRGBA[0];
			ex->color[1] = gent->client->renderInfo.customRGBA[1];
			ex->color[2] = gent->client->renderInfo.customRGBA[2];
		}
		else
		{
			ex->color[0] = ex->color[1] = ex->color[2] = 255.0f;
		}
		ex->color[3] = 50.0f;
	}

	// Personal Shields
	//------------------------
	if (powerups & 1 << PW_BATTLESUIT)
	{
		//looks shit.
	}
	//------------------------------------------------------

	if (powerups & 1 << PW_GALAK_SHIELD && (cent->gent->s.number == 0 || G_ControlledByPlayer(cent->gent)))
	{
		if (NPC_IsMando(cent->gent) || NPC_IsOversized(cent->gent))
		{
			refEntity_t tent = {};

			tent.reType = RT_LATHE;

			// Setting up the 2d control points, these get swept around to make a 3D lathed model
			Vector2Set(tent.axis[0], 0.5, 0); // start point of curve
			Vector2Set(tent.axis[1], 50, 85); // control point 1
			Vector2Set(tent.axis[2], 135, -100); // control point 2
			Vector2Set(tent.oldorigin, 0, -90); // end point of curve

			if (gent->client->poisonTime && gent->client->poisonTime + 1000 > cg.time)
			{
				VectorCopy(gent->pos4, tent.lightingOrigin);
				tent.frame = gent->client->poisonTime;
			}

			if (gent->client->stunTime && gent->client->stunTime + 1000 > cg.time)
			{
				VectorCopy(gent->pos4, tent.lightingOrigin);
				tent.frame = gent->client->stunTime;
			}

			mdxaBone_t boltMatrix = {};
			vec3_t angles = { 0, gent->client->ps.legsYaw, 0 };

			gi.G2API_GetBoltMatrix(cent->gent->ghoul2, gent->playerModel, gent->headModel, &boltMatrix, angles,
				cent->lerpOrigin, cg.time, cgs.model_draw, cent->currentState.modelScale);
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, tent.origin); // pass in the emitter origin here

			tent.endTime = gent->fx_time + 1000;
			// if you want the shell to build around the guy, pass in a time that is 1000ms after the start of the turn-on-effect
			tent.customShader = cgi_R_RegisterShader("gfx/effects/barrier_shield");

			cgi_R_AddRefEntityToScene(&tent);
		}
		else if (cent->gent->client->NPC_class == CLASS_DROIDEKA && cent->gent->client->ps.weapon == WP_DROIDEKA)
		{
			//
		}
		else
		{
			if (cg_com_outcast.integer == 1 || cg_com_outcast.integer == 4) //jko
			{
				if (cent->gent->client->ps.weapon == WP_NONE)
				{
					CG_DrawPlayerSphere(cent, cent->lerpOrigin, 1.4f, cgs.media.ysalimariShader);
				}
				else if (cent->gent->client->ps.weapon == WP_STUN_BATON)
				{
					CG_DrawPlayerSphere(cent, cent->lerpOrigin, 1.4f, cgs.media.ysaliblueShader);
				}
				else if (cent->gent->client->ps.weapon == WP_BRYAR_PISTOL)
				{
					CG_DrawPlayerSphere(cent, cent->lerpOrigin, 1.4f, cgs.media.ysaliredShader);
				}
				else if (cent->gent->client->ps.weapon == WP_BLASTER_PISTOL)
				{
					CG_DrawPlayerSphere(cent, cent->lerpOrigin, 1.4f, cgs.media.invulnerabilityShader);
				}
				else
				{
					CG_DrawPlayerSphere(cent, cent->lerpOrigin, 1.4f, cgs.media.barriershader);
				}
			}
			else
			{
				refEntity_t tent = {};

				tent.reType = RT_LATHE;

				// Setting up the 2d control points, these get swept around to make a 3D lathed model
				Vector2Set(tent.axis[0], 0.5, 0); // start point of curve
				Vector2Set(tent.axis[1], 30, 50); // control point 1
				Vector2Set(tent.axis[2], 70, -55); // control point 2
				Vector2Set(tent.oldorigin, 0, -50); // end point of curve

				if (gent->client->poisonTime && gent->client->poisonTime + 1000 > cg.time)
				{
					VectorCopy(gent->pos4, tent.lightingOrigin);
					tent.frame = gent->client->poisonTime;
				}

				if (gent->client->stunTime && gent->client->stunTime + 1000 > cg.time)
				{
					VectorCopy(gent->pos4, tent.lightingOrigin);
					tent.frame = gent->client->stunTime;
				}

				mdxaBone_t boltMatrix = {};
				vec3_t angles = { 0, gent->client->ps.legsYaw, 0 };

				gi.G2API_GetBoltMatrix(cent->gent->ghoul2, gent->playerModel, gent->headModel, &boltMatrix, angles,
					cent->lerpOrigin, cg.time, cgs.model_draw, cent->currentState.modelScale);
				gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, tent.origin); // pass in the emitter origin here

				tent.endTime = gent->fx_time + 1000;
				// if you want the shell to build around the guy, pass in a time that is 1000ms after the start of the turn-on-effect
				tent.customShader = cgs.media.barriershader;

				cgi_R_AddRefEntityToScene(&tent);
			}
		}
	}

	if (powerups & 1 << PW_GALAK_SHIELD && cent->gent->client->NPC_class == CLASS_GALAKMECH)
	{
		refEntity_t tent = {};

		tent.reType = RT_LATHE;

		// Setting up the 2d control points, these get swept around to make a 3D lathed model
		Vector2Set(tent.axis[0], 0.5, 0); // start point of curve
		Vector2Set(tent.axis[1], 50, 85); // control point 1
		Vector2Set(tent.axis[2], 135, -100); // control point 2
		Vector2Set(tent.oldorigin, 0, -90); // end point of curve

		if (gent->client->poisonTime && gent->client->poisonTime + 1000 > cg.time)
		{
			VectorCopy(gent->pos4, tent.lightingOrigin);
			tent.frame = gent->client->poisonTime;
		}

		if (gent->client->stunTime && gent->client->stunTime + 1000 > cg.time)
		{
			VectorCopy(gent->pos4, tent.lightingOrigin);
			tent.frame = gent->client->stunTime;
		}

		mdxaBone_t boltMatrix = {};
		vec3_t angles = { 0, gent->client->ps.legsYaw, 0 };

		gi.G2API_GetBoltMatrix(cent->gent->ghoul2, gent->playerModel, gent->genericBolt1, &boltMatrix, angles,
			cent->lerpOrigin, cg.time, cgs.model_draw, cent->currentState.modelScale);
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, tent.origin); // pass in the emitter origin here

		tent.endTime = gent->fx_time + 1000;
		// if you want the shell to build around the guy, pass in a time that is 1000ms after the start of the turn-on-effect
		tent.customShader = cgi_R_RegisterShader("gfx/effects/irid_shield");

		cgi_R_AddRefEntityToScene(&tent);
	}

	// Invincibility -- effect needs work
	//------------------------------------------------------

	if (powerups & 1 << PW_INVINCIBLE
		&& cent->gent->client->ps.groundEntityNum != ENTITYNUM_NONE
		&& cent->gent->health > 1)
	{
		theFxScheduler.PlayEffect(cgs.effects.forceInvincibility, cent->lerpOrigin);
	}

	if (powerups & 1 << PW_MEDITATE
		&& cent->gent->health > 1)
	{
		theFxScheduler.PlayEffect(cgs.effects.forceInvincibility, cent->lerpOrigin);
	}

	// Push Blur
	if (gent->forcePushTime > cg.time && gi.G2API_HaveWeGhoul2Models(cent->gent->ghoul2))
	{
		CG_ForcePushBlur(ent->origin);
	}

	//new Jedi Academy force powers
	//Rage effect
	if (cent->gent->client->ps.forcePowersActive & 1 << FP_RAGE &&
		(cg.renderingThirdPerson || cent->currentState.number != cg.snap->ps.clientNum
			|| cg_trueguns.integer || cent->gent->client->ps.weapon == WP_SABER
			|| cent->gent->client->ps.weapon == WP_MELEE))
	{
		ent->renderfx |= RF_RGB_TINT;
		ent->shaderRGBA[0] = 255;
		ent->shaderRGBA[1] = ent->shaderRGBA[2] = 0;
		ent->shaderRGBA[3] = 255;

		if (rand() & 1)
		{
			ent->customShader = cgs.media.electricBodyShader;
		}
		else
		{
			ent->customShader = cgs.media.electricBody2Shader;
		}

		cgi_R_AddRefEntityToScene(ent);
	}

	if (!in_camera)
	{
		if (cent->gent->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(cent->gent))
		{
			if (cg_SaberInnonblockableAttackWarning.integer == 1)
			{
				if (PM_SaberInnonblockableAttack(cent->currentState.torsoAnim) && !(cent->currentState.powerups & 1 << PW_CLOAKED))
				{
					ent->renderfx |= RF_RGB_TINT;
					ent->shaderRGBA[0] = 255;
					ent->shaderRGBA[1] = ent->shaderRGBA[2] = 0;
					ent->shaderRGBA[3] = 255;

					cgi_R_AddRefEntityToScene(ent);
				}
			}
		}
	}

	if (!in_camera)
	{
		if (cent->currentState.number == cg.snap->ps.clientNum)
		{
			// test for saber damage coloring
			if (cg_IsSaberDoingAttackDamage.integer == 1)
			{
				qboolean doTint = qfalse;
				qboolean tintBlue = qfalse;
				qboolean tintRed = qfalse;
				qboolean tintGreen = qfalse;

				// 1. Transition damage
				if (PM_SaberInTransitionDamageMove(&cent->gent->client->ps) == qtrue)
				{
					doTint = qtrue;
					tintGreen = qtrue;
				}
				else
				{
					// 2. Non‑idle damage moves
					if (PM_SaberInNonIdleDamageMove(&cent->gent->client->ps) == qtrue)
					{
						// 2a. Partial damage window → BLUE
						if (BG_SaberInPartialDamageMove(cent->gent) == qtrue)
						{
							doTint = qtrue;
							tintBlue = qtrue;
						}
						else
						{
							// 2b. Full damage window → RED
							doTint = qtrue;
							tintRed = qtrue;
						}
					}
				}

				// Apply tint if needed
				if (doTint == qtrue)
				{
					ent->renderfx |= RF_RGB_TINT;

					if (tintGreen == qtrue)
					{
						// GREEN tint
						ent->shaderRGBA[0] = 0;     // R
						ent->shaderRGBA[1] = 255;   // G
						ent->shaderRGBA[2] = 0;     // B
						ent->shaderRGBA[3] = 255;   // A
					}
					else if (tintBlue == qtrue)
					{// BLUE tint (partial damage)
						ent->shaderRGBA[0] = 0;
						ent->shaderRGBA[1] = 0;
						ent->shaderRGBA[2] = 255;
						ent->shaderRGBA[3] = 255;
					}
					else if (tintRed == qtrue)
					{// RED tint (full damage)
						ent->shaderRGBA[0] = 255;
						ent->shaderRGBA[1] = 0;
						ent->shaderRGBA[2] = 0;
						ent->shaderRGBA[3] = 255;
					}

					cgi_R_AddRefEntityToScene(ent);
				}
			}
		}
	}

	//For now, these two are using the old shield shader. This is just so that you
	//can tell it apart from the JM/duel shaders, but it's still very obvious.
	if (cent->gent->client->ps.forcePowersActive & 1 << FP_PROTECT
		&& cent->gent->client->ps.forcePowersActive & 1 << FP_ABSORB)
	{
		//using both at once, save ourselves some rendering
		//protect+absorb is represented by cyan..

		if (cent->gent->client->ps.forcePowerLevel[FP_PROTECT] > FORCE_LEVEL_1
			|| cent->gent->client->ps.forcePowerLevel[FP_ABSORB] > FORCE_LEVEL_1)
		{
			ent->shaderRGBA[0] = 0;
			ent->shaderRGBA[1] = 255;
			ent->shaderRGBA[2] = 255;
			ent->shaderRGBA[3] = 254;
		}
		else
		{
			ent->shaderRGBA[0] = 0;
			ent->shaderRGBA[1] = 0;
			ent->shaderRGBA[2] = 255;
			ent->shaderRGBA[3] = 254;
		}

		ent->renderfx &= ~RF_RGB_TINT;

		if (cent->gent->client->ps.forcePowerLevel[FP_PROTECT] > FORCE_LEVEL_1
			|| cent->gent->client->ps.forcePowerLevel[FP_ABSORB] > FORCE_LEVEL_1)
		{
			ent->customShader = cgs.media.forceShell;
		}
		else
		{
			ent->customShader = cgs.media.playerShieldDamage;
		}

		cgi_R_AddRefEntityToScene(ent);
	}
	else if (cent->gent->client->ps.forcePowersActive & 1 << FP_PROTECT)
	{
		//protect is represented by green..
		if (cent->gent->client->ps.forcePowerLevel[FP_PROTECT] > FORCE_LEVEL_2) // if i have fp 3 i get this color
		{
			ent->shaderRGBA[0] = 120;
			ent->shaderRGBA[1] = 190;
			ent->shaderRGBA[2] = 0;
			ent->shaderRGBA[3] = 254;
		}
		else //if i have less than FP 3 i get this color
		{
			ent->shaderRGBA[0] = 80;
			ent->shaderRGBA[1] = 75;
			ent->shaderRGBA[2] = 140;
			ent->shaderRGBA[3] = 254;
		}

		ent->renderfx &= ~RF_RGB_TINT;

		if (cent->gent->client->ps.forcePowerLevel[FP_PROTECT] > FORCE_LEVEL_1)
		{
			ent->customShader = cgs.media.forceShell;
		}
		else
		{
			ent->customShader = cgs.media.playerShieldDamage;
		}

		cgi_R_AddRefEntityToScene(ent);
	}
	else if (cent->gent->client->ps.forcePowersActive & 1 << FP_PROJECTION)
	{
		// Force Projection: the caster turns see-through (refraction) while his copy fights (as MD 9)
		if (cg_renderToTextureFX.integer && cg_shadows.integer != 2 && cgs.glconfig.stencilBits >= 4)
		{
			cgi_R_SetRefractProp(1.0f, 0.0f, qfalse, qfalse);
			ent->customShader = 2; //"refractive" shader
			cgi_R_AddRefEntityToScene(ent);
			ent->customShader = 0;
		}
		else
		{
			//stencil buffer's in use
			ent->renderfx = 0;
			ent->shaderRGBA[0] = ent->shaderRGBA[1] = ent->shaderRGBA[2] = ent->shaderRGBA[3] = 255;
			ent->customShader = cgs.media.forceShell;
			cgi_R_AddRefEntityToScene(ent);
		}
	}
	else if (cent->gent->client->ps.forcePowersActive & 1 << FP_ABSORB)
	{
		//absorb is represented by blue..
		if (cent->gent->client->ps.forcePowerLevel[FP_ABSORB] > FORCE_LEVEL_2) // if i have fp 3 i get this color
		{
			ent->shaderRGBA[0] = 90;
			ent->shaderRGBA[1] = 30;
			ent->shaderRGBA[2] = 185;
			ent->shaderRGBA[3] = 254;
		}
		else //if i have less than FP 3 i get this color
		{
			ent->shaderRGBA[0] = 255;
			ent->shaderRGBA[1] = 115;
			ent->shaderRGBA[2] = 0;
			ent->shaderRGBA[3] = 254;
		}

		ent->renderfx &= ~RF_RGB_TINT;

		if (cent->gent->client->ps.forcePowerLevel[FP_ABSORB] > FORCE_LEVEL_1)
		{
			ent->customShader = cgs.media.forceShell;
		}
		else
		{
			ent->customShader = cgs.media.playerShieldDamage;
		}

		cgi_R_AddRefEntityToScene(ent);
	}

	// Render the shield effect if they've been hit recently
	if (cent->shieldHitTime > cg.time)
	{
		float t = (cent->shieldHitTime - cg.time) / 250.0f;

		ent->shaderRGBA[0] = ent->shaderRGBA[1] = ent->shaderRGBA[2] = t * 255.0f;
		ent->shaderRGBA[3] = 255.0f;

		ent->renderfx &= ~RF_RGB_TINT;
		ent->renderfx &= ~RF_FORCE_ENT_ALPHA;

		ent->customShader = cgs.media.playerShieldDamage;
		cgi_R_AddRefEntityToScene(ent);
	}

	// ...or have started recharging their shield
	if (cent->shieldRechargeTime > cg.time)
	{
		float t = 1.0f - (cent->shieldRechargeTime - cg.time) / 1000.0f;

		ent->shaderRGBA[0] = ent->shaderRGBA[1] = ent->shaderRGBA[2] = t * 255.0f;
		ent->shaderRGBA[3] = 255.0f;

		ent->renderfx &= ~RF_RGB_TINT;
		ent->renderfx &= ~RF_FORCE_ENT_ALPHA;

		ent->customShader = cgs.media.playerShieldDamage;
		cgi_R_AddRefEntityToScene(ent);
	}

	if (cg.snap->ps.forcePowersActive & 1 << FP_SEE
		&& cg.snap->ps.clientNum != cent->currentState.number
		&& (cent->currentState.eFlags & EF_FORCE_VISIBLE
			|| (cent->gent->health > 0 || cent->gent->message)
			&& cent->currentState.eType == ET_PLAYER //other things handle this in their own render funcs
			&& CG_PlayerCanSeeCent(cent)))
	{
		//force sight draws auras around living things
		CG_AddForceSightShell(ent, cent);
	}

	//temp stuff for drain
	if ((cent->gent->client->ps.eFlags & EF_FORCE_DRAINED || cent->gent->client->ps.forcePowersActive & 1 <<
		FP_DRAIN) &&
		(cg.renderingThirdPerson || cent->currentState.number != cg.snap->ps.clientNum
			|| cg_trueguns.integer || cent->gent->client->ps.weapon == WP_SABER
			|| cent->gent->client->ps.weapon == WP_MELEE))
	{
		//draining or being drained
		ent->renderfx |= RF_RGB_TINT;
		ent->shaderRGBA[0] = 255;
		ent->shaderRGBA[1] = ent->shaderRGBA[2] = 0;
		ent->shaderRGBA[3] = 255;

		if (rand() & 1)
		{
			ent->customShader = cgs.media.electricBodyShader;
		}
		else
		{
			ent->customShader = cgs.media.electricBody2Shader;
		}

		cgi_R_AddRefEntityToScene(ent);
	}

	// status looks (2026-11-16, DH; the Jedi Knight Galaxies body overlays): ice (cryoban grenade / cloud), carbonite
	// (a hitfreeze gun) instead of the stasis shell below, the blue stun glow (stun grenades)
	const int status_look = cent->gent->statusLookTime > cg.time ? cent->gent->statusLook : SL_NONE;
	if (status_look != SL_NONE)
	{
		refEntity_t shell = *ent;

		shell.renderfx &= ~(RF_RGB_TINT | RF_ALPHA_FADE);
		shell.shaderRGBA[0] = shell.shaderRGBA[1] = shell.shaderRGBA[2] = shell.shaderRGBA[3] = 255;
		shell.customShader = status_look == SL_ICE ? cgs.media.overlayIceShader
			: status_look == SL_CARBONITE ? cgs.media.overlayCarboniteShader : cgs.media.overlayStunShader;
		if (shell.customShader)
		{
			cgi_R_AddRefEntityToScene(&shell);
		}
	}

	if (cent->gent->client->ps.darkStasisTime > (cg.time ? cg.time : level.time))
	{
		//dark stasis is represented by red..
		ent->shaderRGBA[0] = 255;
		ent->shaderRGBA[1] = 20;
		ent->shaderRGBA[2] = 10;
		ent->shaderRGBA[3] = 254;

		ent->renderfx &= ~RF_RGB_TINT;
		ent->customShader = cgs.media.playerShieldDamage;

		cgi_R_AddRefEntityToScene(ent);
	}
	else if (cent->gent->client->ps.stasisTime > (cg.time ? cg.time : level.time) && status_look != SL_ICE && status_look != SL_CARBONITE)
	{
		//stasis is represented by grey..
		ent->shaderRGBA[0] = 10;
		ent->shaderRGBA[1] = 100;
		ent->shaderRGBA[2] = 100;
		ent->shaderRGBA[3] = 254;

		ent->renderfx &= ~RF_RGB_TINT;
		ent->customShader = cgs.media.playerShieldDamage;

		cgi_R_AddRefEntityToScene(ent);
	}

	if (cent->gent->client->ps.stasisJediTime > (cg.time ? cg.time : level.time))
	{
		//stasis is represented by grey..
		ent->shaderRGBA[0] = 255;
		ent->shaderRGBA[1] = 100;
		ent->shaderRGBA[2] = 10;
		ent->shaderRGBA[3] = 10;

		ent->renderfx &= ~RF_RGB_TINT;
		ent->customShader = cgs.media.playerShieldDamage;

		cgi_R_AddRefEntityToScene(ent);
	}
}

constexpr auto MAX_SHIELD_TIME = 2000.0;
constexpr auto MIN_SHIELD_TIME = 2000.0;

void CG_PlayerShieldHit(const int entityNum, vec3_t dir, const int amount)
{
	int time = 0;

	if (entityNum < 0 || entityNum >= MAX_GENTITIES)
	{
		return;
	}

	centity_t* cent = &cg_entities[entityNum];

	if (cent->currentState.weapon == WP_SABER)
	{
		return;
	}

	if (amount > 100)
	{
		time = cg.time + MAX_SHIELD_TIME; // 2 sec.
	}
	else
	{
		time = cg.time + 500 + amount * 15;
	}

	if (time > cent->damageTime)
	{
		cent->damageTime = time;
		VectorScale(dir, -1, dir);
		vectoangles(dir, cent->damageAngles);
	}
	cent->shieldHitTime = cg.time + 250;
}

static void CG_PlayerShieldRecharging(const int entityNum)
{
	if (entityNum < 0 || entityNum >= MAX_GENTITIES)
	{
		return;
	}

	centity_t* cent = &cg_entities[entityNum];
	cent->shieldRechargeTime = cg.time + 1000;
}

static void CG_DrawPlayerShield(const centity_t* cent, vec3_t origin)
{
	refEntity_t ent = {};

	// Don't draw the shield when the player is dead.
	if (cent->gent->client->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	memset(&ent, 0, sizeof ent);

	VectorCopy(origin, ent.origin);
	ent.origin[2] += 10.0;
	AnglesToAxis(cent->damageAngles, ent.axis);

	int alpha = 255.0f * ((static_cast<double>(cent->damageTime) - cg.time) / MIN_SHIELD_TIME) + Q_flrand(0.1f, 1.0f) * 16;
	if (alpha > 255)
		alpha = 255;

	// Make it bigger, but tighter if more solid
	const float scale = 1.4 - static_cast<float>(alpha) * (0.4 / 255.0); // Range from 1.0 to 1.4
	VectorScale(ent.axis[0], scale, ent.axis[0]);
	VectorScale(ent.axis[1], scale, ent.axis[1]);
	VectorScale(ent.axis[2], scale, ent.axis[2]);

	ent.hModel = cgs.media.halfShieldModel;
	ent.customShader = cgs.media.halfShieldShader;
	ent.shaderRGBA[0] = alpha;
	ent.shaderRGBA[1] = alpha;
	ent.shaderRGBA[2] = alpha;
	ent.shaderRGBA[3] = 255;
	cgi_R_AddRefEntityToScene(&ent);
}

static void CG_PlayerHitFX(centity_t* cent)
{
	// only do the below fx if the cent in question is...uh...me, and it's first person.
	if (cent->currentState.clientNum == cg.snap->ps.clientNum || cg.renderingThirdPerson)
	{
		if (cent->damageTime > cg.time && cent->gent->client->NPC_class != CLASS_VEHICLE
			&& cent->gent->client->NPC_class != CLASS_SEEKER
			&& cent->gent->client->NPC_class != CLASS_REMOTE)
		{
			CG_DrawPlayerShield(cent, cent->lerpOrigin);
		}
	}
}

/*
-------------------------
CG_G2SetHeadBlink
-------------------------
*/
static void CG_G2SetHeadBlink(const centity_t* cent, const qboolean b_start)
{
	if (!cent)
	{
		return;
	}
	gentity_t* gent = cent->gent;
	//FIXME: get these boneIndices game-side and pass it down?
	//FIXME: need a version of this that *doesn't* need the mFileName in the ghoul2
	const int h_leye = gi.G2API_GetBoneIndex(&gent->ghoul2[0], "leye", qtrue);
	if (h_leye == -1)
	{
		return;
	}

	vec3_t desired_angles = { 0 };
	int blendTime = 80;
	qboolean b_wink = qfalse;

	if (b_start)
	{
		desired_angles[YAW] = -38;
		if (!in_camera && Q_flrand(0.0f, 1.0f) > 0.95f)
		{
			b_wink = qtrue;
			blendTime /= 3;
		}
	}
	gi.G2API_SetBoneAnglesIndex(&gent->ghoul2[gent->playerModel], h_leye, desired_angles,
		BONE_ANGLES_POSTMULT, POSITIVE_Y, POSITIVE_Z, POSITIVE_X, nullptr, blendTime, cg.time);
	const int h_reye = gi.G2API_GetBoneIndex(&gent->ghoul2[0], "reye", qtrue);
	if (h_reye == -1)
	{
		return;
	}

	if (!b_wink)
		gi.G2API_SetBoneAnglesIndex(&gent->ghoul2[gent->playerModel], h_reye, desired_angles,
			BONE_ANGLES_POSTMULT, POSITIVE_Y, POSITIVE_Z, POSITIVE_X, nullptr, blendTime,
			cg.time);
}

/*
-------------------------
CG_G2SetHeadAnims
-------------------------
*/
static void CG_G2SetHeadAnim(const centity_t* cent, const int anim)
{
	gentity_t* gent = cent->gent;
	const animation_t* animations = level.knownAnimFileSets[gent->client->clientInfo.animFileIndex].animations;
	int anim_flags = BONE_ANIM_OVERRIDE;
	const float time_scale_mod = cg_timescale.value ? 1.0 / cg_timescale.value : 1.0;
	const float animSpeed = 50.0f / animations[anim].frameLerp * time_scale_mod;

	if (animations[anim].numFrames <= 0)
	{
		return;
	}
	if (anim == FACE_DEAD)
	{
		anim_flags |= BONE_ANIM_OVERRIDE_FREEZE;
	}
	// animSpeed is 1.0 if the frameLerp (ms/frame) is 50 (20 fps).
	int first_frame = 0;
	int last_frame = 0;
	if (animSpeed < 0)
	{
		//play anim backwards
		last_frame = animations[anim].firstFrame - 1;
		first_frame = animations[anim].numFrames - 1 + animations[anim].firstFrame;
	}
	else
	{
		first_frame = animations[anim].firstFrame;
		last_frame = animations[anim].numFrames + animations[anim].firstFrame;
	}

	// first decide if we are doing an animation on the head already
	//	int startFrame, endFrame;
	//	const qboolean animatingHead =  gi.G2API_GetAnimRangeIndex(&gent->ghoul2[gent->playerModel], cent->gent->faceBone, &startFrame, &endFrame);

	//	if (!animatingHead || ( animations[anim].firstFrame != startFrame ) )// only set the anim if we aren't going to do the same animation again
	{
		constexpr int blendTime = 50;
		gi.G2API_SetBoneAnimIndex(&gent->ghoul2[gent->playerModel], cent->gent->faceBone,
			first_frame, last_frame, anim_flags, animSpeed, cg.time, -1, blendTime);
	}
}

static qboolean CG_G2PlayerHeadAnims(const centity_t* cent)
{
	if (!ValidAnimFileIndex(cent->gent->client->clientInfo.animFileIndex))
	{
		return qfalse;
	}

	if (cent->gent->faceBone == BONE_INDEX_INVALID)
	{
		// i don't have a face
		return qfalse;
	}

	int anim = -1;

	if (cent->gent->health <= 0)
	{
		//Dead people close their eyes and don't make faces!
		anim = FACE_DEAD;
	}
	else
	{
		if (!cent->gent->client->facial_blink)
		{
			// set the timers
			cent->gent->client->facial_blink = cg.time + Q_flrand(4000.0, 8000.0);
			cent->gent->client->facial_timer = cg.time + Q_flrand(6000.0, 10000.0);
		}

		//are we blinking?
		if (cent->gent->client->facial_blink < 0)
		{
			// yes, check if we are we done blinking ?
			if (-cent->gent->client->facial_blink < cg.time)
			{
				// yes, so reset blink timer
				cent->gent->client->facial_blink = cg.time + Q_flrand(4000.0, 8000.0);
				CG_G2SetHeadBlink(cent, qfalse); //stop the blink
			}
		}
		else // no we aren't blinking
		{
			if (cent->gent->client->facial_blink < cg.time) // but should we start ?
			{
				CG_G2SetHeadBlink(cent, qtrue);
				if (cent->gent->client->facial_blink == 1)
				{
					//requested to stay shut by SET_FACEEYESCLOSED
					cent->gent->client->facial_blink = -(cg.time + 99999999.0f); // set blink timer
				}
				else
				{
					cent->gent->client->facial_blink = -(cg.time + 300.0f); // set blink timer
				}
			}
		}

		if (gi.VoiceVolume[cent->gent->s.clientNum] > 0)
			// if we aren't talking, then it will be 0, -1 for talking but paused
		{
			anim = FACE_TALK1 + gi.VoiceVolume[cent->gent->s.clientNum] - 1;
			cent->gent->client->facial_timer = cg.time + Q_flrand(2000.0, 7000.0);
			if (cent->gent->client->breathPuffTime > cg.time + 300)
			{
				//when talking, do breath puff
				cent->gent->client->breathPuffTime = cg.time;
			}
		}
		else if (gi.VoiceVolume[cent->gent->s.clientNum] == -1)
		{
			//talking but silent
			anim = FACE_TALK0;
			cent->gent->client->facial_timer = cg.time + Q_flrand(2000.0, 7000.0);
		}
		else if (gi.VoiceVolume[cent->gent->s.clientNum] == 0) //don't do aux if in a slient part of speech
		{
			//not talking
			if (cent->gent->client->facial_timer < 0) // are we auxing ?
			{
				//yes
				if (-cent->gent->client->facial_timer < cg.time) // are we done auxing ?
				{
					// yes, reset aux timer
					cent->gent->client->facial_timer = cg.time + Q_flrand(7000.0, 10000.0);
				}
				else
				{
					// not yet, so choose anim
					anim = cent->gent->client->facial_anim;
				}
			}
			else // no we aren't auxing
			{
				// but should we start ?
				if (cent->gent->client->facial_timer < cg.time)
				{
					//yes
					cent->gent->client->facial_anim = FACE_ALERT + Q_irand(0, 2); //alert, smile, frown
					// set aux timer
					cent->gent->client->facial_timer = -(cg.time + 2000.0);
					anim = cent->gent->client->facial_anim;
				}
			}
		} //talking
	} //dead
	if (anim != -1)
	{
		CG_G2SetHeadAnim(cent, anim);
		return qtrue;
	}
	return qfalse;
}

/*
-------------------------
CG_PlayerHeadExtension
-------------------------
*/
/*
int CG_PlayerHeadExtension( centity_t *cent, refEntity_t *head )
{
	clientInfo_t	*ci = &cent->gent->client->clientInfo;

	// if we have facial texture extensions, go get the sound override and add it to the face skin
	// if we aren't talking, then it will be 0
	if (ci->extensions && (gi.VoiceVolume[cent->gent->s.clientNum] > 0))
	{//FIXME: When talking, look at talkTarget, if any
		//ALSO: When talking, add a head bob/movement on syllables - when gi.VoiceVolume[] changes drastically

		if ( cent->gent->health <= 0 )
		{//Dead people close their eyes and don't make faces!  They also tell no tales...  BUM BUM BAHHHHHHH!
			//Make them always blink and frown
			head->customSkin = ci->headSkin + 3;
			return qtrue;
		}

		head->customSkin = ci->headSkin + 4+gi.VoiceVolume[cent->gent->s.clientNum];
		//reset the frown and blink timers
	}
	else
	// ok, we have facial extensions, but we aren't speaking. Lets decide if we need to frown or blink
	if (ci->extensions)
	{
		int	add_in = 0;

		// deal with blink first

		//Dead people close their eyes and don't make faces!  They also tell no tales...  BUM BUM BAHHHHHHH!
		if ( cent->gent->health <= 0 )
		{
			//Make them always blink and frown
			head->customSkin = ci->headSkin + 3;
			return qtrue;
		}

		if (!cent->gent->client->facial_blink)
		{	// reset blink timer
			cent->gent->client->facial_blink = cg.time + Q_flrand(3000.0, 5000.0);
			cent->gent->client->facial_frown = cg.time + Q_flrand(6000.0, 10000.0);
			cent->gent->client->facial_aux = cg.time + Q_flrand(6000.0, 10000.0);
		}

		// now deal with auxing
		// are we frowning ?
		if (cent->gent->client->facial_aux < 0)
		{
			// are we done frowning ?
			if (-(cent->gent->client->facial_aux) < cg.time)
			{
				// reset frown timer
				cent->gent->client->facial_aux = cg.time + Q_flrand(6000.0, 10000.0);
			}
			else
			{
				// yes so set offset to frown
				add_in = 4;
			}
		}
		// no we aren't frowning
		else
		{
			// but should we start ?
			if (cent->gent->client->facial_aux < cg.time)
			{
				add_in = 4;
				// set blink timer
				cent->gent->client->facial_aux = -(cg.time + 3000.0);
			}
		}

		// now, if we aren't auxing - lets see if we should be blinking or frowning
		if (!add_in)
		{
			if( gi.VoiceVolume[cent->gent->s.clientNum] == -1 )
			{//then we're talking and don't want to use blinking normal frames, force open eyes.
				add_in = 0;
				// reset blink timer
				cent->gent->client->facial_blink = cg.time + Q_flrand(3000.0, 5000.0);
			}
			// are we blinking ?
			else if (cent->gent->client->facial_blink < 0)
			{
				// yes so set offset to blink
				add_in = 1;

				// are we done blinking ?
				if (-(cent->gent->client->facial_blink) < cg.time)
				{
					add_in = 0;
					// reset blink timer
					cent->gent->client->facial_blink = cg.time + Q_flrand(3000.0, 5000.0);
				}
			}
			// no we aren't blinking
			else
			{
				// but should we start ?
				if (cent->gent->client->facial_blink < cg.time)
				{
					add_in = 1;
					// set blink timer
					cent->gent->client->facial_blink = -(cg.time + 200.0);
				}
			}

			// now deal with frowning
			// are we frowning ?
			if (cent->gent->client->facial_frown < 0)
			{
				// yes so set offset to frown
				add_in += 2;

				// are we done frowning ?
				if (-(cent->gent->client->facial_frown) < cg.time)
				{
					add_in -= 2;
					// reset frown timer
					cent->gent->client->facial_frown = cg.time + Q_flrand(6000.0, 10000.0);
				}
			}
			// no we aren't frowning
			else
			{
				// but should we start ?
				if (cent->gent->client->facial_frown < cg.time)
				{
					add_in += 2;
					// set blink timer
					cent->gent->client->facial_frown = -(cg.time + 3000.0);
				}
			}
		}

		// add in whatever we should
		head->customSkin = ci->headSkin + add_in;
	}
	// at this point, we don't have any facial extensions, so who cares ?
	else
	{
		head->customSkin = ci->headSkin;
	}

	return qtrue;
}
*/

//--------------------------------------------------------------
// CG_GetTagWorldPosition
//
// Can pass in NULL for the axis
//--------------------------------------------------------------
void CG_GetTagWorldPosition(refEntity_t* model, const char* tag, vec3_t pos, vec3_t axis[3])
{
	orientation_t orientation = {};

	// Get the requested tag
	cgi_R_LerpTag(&orientation, model->hModel, model->oldframe, model->frame,
		1.0f - model->backlerp, tag);

	VectorCopy(model->origin, pos);
	for (int i = 0; i < 3; i++)
	{
		VectorMA(pos, orientation.origin[i], model->axis[i], pos);
	}

	if (axis)
	{
		MatrixMultiply(orientation.axis, model->axis, axis);
	}
}

static qboolean calcedMp = qfalse;

/*
-------------------------
CG_GetPlayerLightLevel
-------------------------
*/

static void CG_GetPlayerLightLevel(const centity_t* cent)
{
	vec3_t ambient = { 0 }, directed = {}, lightDir = {};

	//Poll the renderer for the light level
	if (cent->currentState.clientNum == cg.snap->ps.clientNum)
	{
		//hAX0R
		ambient[0] = 666;
	}
	cgi_R_GetLighting(cent->lerpOrigin, ambient, directed, lightDir);

	//Get the maximum value for the player
	cent->gent->lightLevel = directed[0];

	if (directed[1] > cent->gent->lightLevel)
		cent->gent->lightLevel = directed[1];

	if (directed[2] > cent->gent->lightLevel)
		cent->gent->lightLevel = directed[2];

	if (cent->gent->client->ps.weapon == WP_SABER && cent->gent->client->ps.SaberLength() > 0)
	{
		cent->gent->lightLevel += cent->gent->client->ps.SaberLength() / cent->gent->client->ps.SaberLengthMax() *
			200;
	}
}

/*
===============
CG_StopWeaponSounds

Stops any weapon sounds as needed
===============
*/
static void CG_StopWeaponSounds(centity_t* cent)
{
	const weaponInfo_t* weapon = &cg_weapons[cent->currentState.weapon];

	if (cent->currentState.weapon == WP_SABER)
	{
		if (cent->gent && cent->gent->client)
		{
			if (!cent->gent->client->ps.SaberActive())
			{
				//neither saber is on
				return;
			}
			if (cent->gent->client->ps.saberInFlight) //cent->gent->client->ps.saberInFlight )
			{
				//throwing saber
				if (!cent->gent->client->ps.dualSabers || !cent->gent->client->ps.saber[1].Active())
				{
					//don't have a second saber or it's not on
					return;
				}
			}
		}

		cgi_S_AddLoopingSound(cent->currentState.number,
			cent->lerpOrigin,
			vec3_origin,
			cgs.sound_precache[g_entities[cent->currentState.clientNum].client->ps.saber[0].
			soundLoop]);
		return;
	}

	if (cent->currentState.weapon == WP_STUN_BATON || cent->currentState.weapon == WP_CONCUSSION)
	{
		//idling sounds
		if (cent->currentState.weapon == WP_STUN_BATON && cent->currentState.eFlags & EF_ALT_FIRING)
		{
			cgi_S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->altFiringSound);
		}
		else
		{
			cgi_S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->firingSound);
		}
		return;
	}

	if (!(cent->currentState.eFlags & (EF_FIRING | EF_ALT_FIRING)))
	{
		if (cent->pe.lightningFiring)
		{
			if (weapon->stopSound)
			{
				cgi_S_StartSound(cent->lerpOrigin, cent->currentState.number, CHAN_WEAPON, weapon->stopSound);
			}

			cent->pe.lightningFiring = qfalse;
		}
		return;
	}

	if (cent->currentState.eFlags & EF_ALT_FIRING)
	{
		if (weapon->altFiringSound)
		{
			cgi_S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->altFiringSound);
		}
		cent->pe.lightningFiring = qtrue;
	}
	else if (cent->currentState.eFlags & EF_FIRING)
	{
		cent->pe.lightningFiring = qtrue;
	}
}

//--------------- SABER STUFF --------

void CG_SaberDoWeaponHitMarks(const gclient_t* client, const gentity_t* saber_ent, gentity_t* hitEnt, const int saberNum, const int bladeNum, vec3_t hit_pos, vec3_t hit_dir, vec3_t uaxis, const float sizeTimeScale)
{
	if (!client ||
		sizeTimeScale <= 0.0f ||
		!hitEnt ||
		!hitEnt->client ||
		!hitEnt->ghoul2.size())
	{
		return;
	}

	// ----------------------------------------------------------------------
	// Sanity fix #1: normalize hit_dir (prevents stretched/rotated artifacts)
	// ----------------------------------------------------------------------
	if (!VectorNormalize(hit_dir))
	{
		VectorSet(hit_dir, 0, 0, 1);
	}

	// ----------------------------------------------------------------------
	// Sanity fix #2: validate uaxis (prevents twisted/inside-body artifacts)
	// ----------------------------------------------------------------------
	qboolean use_uaxis = qtrue;

	if (VectorNormalize(uaxis) < 0.001f)
	{
		// Too small or invalid → disable custom orientation
		use_uaxis = qfalse;
		VectorClear(uaxis);
	}

	// ----------------------------------------------------------------------
	// Burn mark with glow
	// ----------------------------------------------------------------------
	int lifeTime =
		(1.01f - (static_cast<float>(hitEnt->health) / hitEnt->max_health)) *
		static_cast<float>(Q_irand(8000, 15000));

	float size = 0.0f;

	int weapon_mark_shader = 0;
	int mark_shader = cgs.media.bdecal_saberglowmark;

	const qboolean usingSecondStyle =
		static_cast<qboolean>(WP_SaberBladeUseSecondBladeStyle(&client->ps.saber[saberNum], bladeNum));

	// ----------------------------------------------------------------------
	// 1. Choose the correct G2 mark shader
	// ----------------------------------------------------------------------
	if (usingSecondStyle)
	{
		if (client->ps.saber[saberNum].g2MarksShader2[0])
		{
			mark_shader = cgi_R_RegisterShader(client->ps.saber[saberNum].g2MarksShader2);
			lifeTime = Q_irand(20000, 30000);
		}
	}
	else
	{
		if (client->ps.saber[saberNum].g2MarksShader[0])
		{
			mark_shader = cgi_R_RegisterShader(client->ps.saber[saberNum].g2MarksShader);
			lifeTime = Q_irand(20000, 30000);
		}
	}

	// ----------------------------------------------------------------------
	// 2. Apply the burn mark to the hit entity
	// ----------------------------------------------------------------------
	if (mark_shader)
	{
		lifeTime = static_cast<int>(ceilf(static_cast<float>(lifeTime) * sizeTimeScale));
		size = Q_flrand(2.0f, 3.0f) * sizeTimeScale;

		CG_AddGhoul2Mark(
			mark_shader,
			size,
			hit_pos,
			hit_dir,
			hitEnt->s.number,
			hitEnt->client->ps.origin,
			hitEnt->client->renderInfo.legsYaw,
			hitEnt->ghoul2,
			hitEnt->s.modelScale,
			lifeTime,
			0,
			use_uaxis ? uaxis : nullptr);
	}

	// ----------------------------------------------------------------------
	// 3. Weapon splashback decal
	// ----------------------------------------------------------------------
	if (usingSecondStyle)
	{
		if (client->ps.saber[saberNum].g2WeaponMarkShader2[0])
		{
			weapon_mark_shader =
				cgi_R_RegisterShader(client->ps.saber[saberNum].g2WeaponMarkShader2);
			lifeTime = Q_irand(7000, 12000);
		}
	}
	else
	{
		if (client->ps.saber[saberNum].g2WeaponMarkShader[0])
		{
			weapon_mark_shader =
				cgi_R_RegisterShader(client->ps.saber[saberNum].g2WeaponMarkShader);
			lifeTime = Q_irand(7000, 12000);
		}
	}

	if (!weapon_mark_shader)
	{
		return;
	}

	// ----------------------------------------------------------------------
	// 4. Determine which entity receives the splashback mark
	// ----------------------------------------------------------------------
	centity_t* splatter_on_cent = nullptr;

	if (saber_ent && client->ps.saberInFlight)
	{
		splatter_on_cent = &cg_entities[saber_ent->s.number];
	}
	else
	{
		splatter_on_cent = &cg_entities[client->ps.clientNum];
	}

	if (!splatter_on_cent || !splatter_on_cent->gent)
	{
		return;
	}

	// ----------------------------------------------------------------------
	// 5. Compute yaw and back direction
	// ----------------------------------------------------------------------
	float yaw_angle = 0.0f;

	if (splatter_on_cent->gent->client)
	{
		yaw_angle = splatter_on_cent->gent->client->renderInfo.legsYaw;
	}
	else
	{
		yaw_angle = splatter_on_cent->lerpAngles[YAW];
	}

	vec3_t back_dir = {};
	VectorScale(hit_dir, -1, back_dir);

	lifeTime = static_cast<int>(ceilf(static_cast<float>(lifeTime) * sizeTimeScale));
	size = Q_flrand(1.0f, 3.0f) * sizeTimeScale;

	if (splatter_on_cent->gent->ghoul2.size() > saberNum + 1)
	{
		CG_AddGhoul2Mark(
			weapon_mark_shader,
			size,
			hit_pos,
			back_dir,
			splatter_on_cent->currentState.number,
			splatter_on_cent->lerpOrigin,
			yaw_angle,
			splatter_on_cent->gent->ghoul2,
			splatter_on_cent->currentState.modelScale,
			lifeTime,
			saberNum + 1,
			use_uaxis ? uaxis : nullptr);
	}
}

void CG_SaberDoWeaponHitMarks_Rend2(gclient_t* client, gentity_t* saberEnt, gentity_t* hitEnt, int saberNum, int bladeNum, vec3_t hitPos, vec3_t hitDir, vec3_t uaxis, vec3_t splashBackDir, float sizeTimeScale)
{
	if (client
		&& sizeTimeScale > 0.0f
		&& hitEnt
		&& hitEnt->client
		&& hitEnt->ghoul2.size())
	{//burn mark with glow
		int lifeTime = (1.01 - (float)(hitEnt->health) / hitEnt->max_health) * (float)Q_irand(5000, 10000);
		float size = 0.0f;
		int weaponMarkShader = 0, markShader = cgs.media.bdecal_saberglowmark;

		//First: do mark decal on hitEnt
		if (WP_SaberBladeUseSecondBladeStyle(&client->ps.saber[saberNum], bladeNum))
		{
			if (client->ps.saber[saberNum].g2MarksShader2[0])
			{//we have a shader to use instead of the standard mark shader
				markShader = cgi_R_RegisterShader(client->ps.saber[saberNum].g2MarksShader2);
				lifeTime = Q_irand(20000, 30000);//last longer if overridden
			}
		}
		else
		{
			if (client->ps.saber[saberNum].g2MarksShader[0])
			{//we have a shader to use instead of the standard mark shader
				markShader = cgi_R_RegisterShader(client->ps.saber[saberNum].g2MarksShader);
				lifeTime = Q_irand(20000, 30000);//last longer if overridden
			}
		}

		if (markShader)
		{
			lifeTime = ceil((float)lifeTime * sizeTimeScale);
			size = Q_flrand(2.0f, 3.0f) * sizeTimeScale;
			CG_AddGhoul2Mark_rend2(markShader, size, hitPos, hitDir, hitEnt->s.number,
				hitEnt->client->ps.origin, hitEnt->client->renderInfo.legsYaw, hitEnt->ghoul2, hitEnt->s.modelScale,
				lifeTime, 0, uaxis);
		}

		//now do weaponMarkShader - splashback decal on weapon
		if (WP_SaberBladeUseSecondBladeStyle(&client->ps.saber[saberNum], bladeNum))
		{
			if (client->ps.saber[saberNum].g2WeaponMarkShader2[0])
			{//we have a shader to use instead of the standard mark shader
				weaponMarkShader = cgi_R_RegisterShader(client->ps.saber[saberNum].g2WeaponMarkShader2);
				lifeTime = Q_irand(7000, 12000);//last longer if overridden
			}
		}
		else
		{
			if (client->ps.saber[saberNum].g2WeaponMarkShader[0])
			{//we have a shader to use instead of the standard mark shader
				weaponMarkShader = cgi_R_RegisterShader(client->ps.saber[saberNum].g2WeaponMarkShader);
				lifeTime = Q_irand(7000, 12000);//last longer if overridden
			}
		}

		if (weaponMarkShader)
		{
			centity_t* splatterOnCent = (saberEnt && client->ps.saberInFlight ? &cg_entities[saberEnt->s.number] : &cg_entities[client->ps.clientNum]);
			float yawAngle = 0;
			vec3_t backDir = {};
			VectorScale(hitDir, -1, backDir);
			if (!splatterOnCent->gent->client)
			{
				yawAngle = splatterOnCent->lerpAngles[YAW];
			}
			else
			{
				yawAngle = splatterOnCent->gent->client->renderInfo.legsYaw;
			}
			lifeTime = ceil((float)lifeTime * sizeTimeScale);
			size = Q_flrand(1.0f, 3.0f) * sizeTimeScale;
			if (splatterOnCent->gent->ghoul2.size() > saberNum + 1)
			{
				CG_AddGhoul2Mark_rend2(weaponMarkShader, size, hitPos, backDir, splatterOnCent->currentState.number,
					splatterOnCent->lerpOrigin, yawAngle, splatterOnCent->gent->ghoul2, splatterOnCent->currentState.modelScale,
					lifeTime, saberNum + 1, uaxis);
			}
		}
	}
}

static void CG_DoSaberLight(const saberInfo_t* saber)
{
	int first_blade = 0;
	//RGB combine all the colors of the sabers you're using into one averaged color!
	if (!saber)
	{
		return;
	}

	int last_blade = saber->numBlades - 1;

	if (saber->saberFlags2 & SFL2_NO_DLIGHT)
	{
		if (saber->bladeStyle2Start > 0)
		{
			if (saber->saberFlags2 & SFL2_NO_DLIGHT2)
			{
				return;
			}
			first_blade = saber->bladeStyle2Start;
		}
		else
		{
			return;
		}
	}
	else if (saber->bladeStyle2Start > 0)
	{
		if (saber->saberFlags2 & SFL2_NO_DLIGHT2)
		{
			last_blade = saber->bladeStyle2Start;
		}
	}

	vec3_t positions[MAX_BLADES * 2]{}, mid = { 0 }, rgbs[MAX_BLADES * 2]{}, rgb = { 0 };
	float lengths[MAX_BLADES * 2] = { 0 }, totallength = 0, numpositions = 0, diameter = 0;
	int i = 0;

	if (saber)
	{
		for (i = first_blade; i <= last_blade; i++)
		{
			if (saber->blade[i].length >= MIN_SABERBLADE_DRAW_LENGTH)
			{
				//FIXME: make RGB sabers
				CG_RGBForSaberColor(saber->blade[i].color, rgbs[i]);
				lengths[i] = saber->blade[i].length;
				if (saber->blade[i].length * 2.0f > diameter)
				{
					diameter = saber->blade[i].length * 2.0f;
				}
				totallength += saber->blade[i].length;
				VectorMA(saber->blade[i].muzzlePoint, saber->blade[i].length, saber->blade[i].muzzleDir, positions[i]);
				if (!numpositions)
				{
					//first blade, store middle of that as midpoint
					VectorMA(saber->blade[i].muzzlePoint, saber->blade[i].length * 0.5, saber->blade[i].muzzleDir, mid);
					VectorCopy(rgbs[i], rgb);
				}
				numpositions++;
			}
		}
	}

	if (totallength)
	{
		//actually have something to do
		if (numpositions == 1)
		{
			//only 1 blade, midpoint is already set (halfway between the start and end of that blade), rgb is already set, so it diameter
		}
		else
		{
			//multiple blades, calc averages
			VectorClear(mid);
			VectorClear(rgb);
			//now go through all the data and get the average RGB and middle position and the radius
			for (i = 0; i < MAX_BLADES * 2; i++)
			{
				if (lengths[i])
				{
					VectorMA(rgb, lengths[i], rgbs[i], rgb);
					VectorAdd(mid, positions[i], mid);
				}
			}

			//get middle rgb
			VectorScale(rgb, 1 / totallength, rgb); //get the average, normalized RGB
			//get mid position
			VectorScale(mid, 1 / numpositions, mid);
			//find the farthest distance between the blade tips, this will be our diameter
			for (i = 0; i < MAX_BLADES * 2; i++)
			{
				if (lengths[i])
				{
					for (int j = 0; j < MAX_BLADES * 2; j++)
					{
						if (lengths[j])
						{
							const float dist = Distance(positions[i], positions[j]);
							if (dist > diameter)
							{
								diameter = dist;
							}
						}
					}
				}
			}
		}

		CG_AddSaberLight(mid, diameter + Q_flrand(0.0f, 1.0f) * 8.0f, rgb);
	}
}

// set by CG_AddSaberBladeGo for the blade it is drawing: no ignition flare (a thrown saber stuck in a wall or body)
static qboolean cg_saberNoIgniteFlare = qfalse;

// cg_saberSolidCore: the blade core shaders are additive (GL_ONE GL_ONE), so against a bright background
// (sky, fog, HDR / tonemap) the core takes on what is behind it and looks see-through. This adds a mask
// pass on the same core line, sorted before the core ("sort banner"), that blocks out the background
// behind the core: 1 = background blocked, core keeps its own colour; 2 = also a white-hot centre.
// Black blades and cloaked sabers are left as they were.
extern vmCvar_t cg_saberSolidCore;

#define SABER_SOLIDCORE_MIN_GLOW 0.6f

static void CG_AddSaberSolidCore(const refEntity_t* core, const saber_colors_t color)
{
	refEntity_t mask = {};

	if (cg_saberSolidCore.integer <= 0 || color == SABER_BLACK)
	{
		return;
	}

	mask = *core;
	mask.customShader = cg_saberSolidCore.integer >= 2 ? cgs.media.saberSolidCoreHotShader : cgs.media.saberSolidCoreShader;

	if (!mask.customShader)
	{
		return;
	}

	mask.shaderRGBA[0] = mask.shaderRGBA[1] = mask.shaderRGBA[2] = mask.shaderRGBA[3] = 0xff;
	cgi_R_AddRefEntityToScene(&mask);
}

static void CG_DoTFASaber(vec3_t blade_muz, vec3_t blade_tip, vec3_t trail_tip, vec3_t trail_muz, float length_max,
	float radius, saber_colors_t color, int rfx, qboolean do_light)
{
	vec3_t dif = {}, mid = {}, blade_dir = {}, end_dir = {}, trail_dir = {}, base_dir = {};
	float radiusmult = 0.0f;
	float effectradius = 0.0f;
	float coreradius = 0.0f;
	float effectalpha = 0.0f;
	float angle_scale = 0.0f;
	float blade_len = 0.0f, end_len = 0.0f, trail_len = 0.0f, base_len = 0.0f, dis_tip = 0.0f, dis_muz = 0.0f, dis_dif = 0.0f;
	float v1 = 0.0f, v2 = 0.0f;
	vec3_t rgb = { 1, 1, 1 };
	float ignite_len = 0.0f, ignite_radius = 0.0f;
	qhandle_t blade = 0, glow = 0, ignite = 0;
	refEntity_t saber = {};

	VectorSubtract(blade_tip, blade_muz, blade_dir);
	VectorSubtract(trail_tip, trail_muz, trail_dir);
	blade_len = VectorLength(blade_dir);
	trail_len = VectorLength(trail_dir);
	VectorNormalize(blade_dir);
	VectorNormalize(trail_dir);

	if (blade_len < MIN_SABERBLADE_DRAW_LENGTH)
	{
		return;
	}

	VectorSubtract(trail_tip, blade_tip, end_dir);
	VectorSubtract(trail_muz, blade_muz, base_dir);
	end_len = VectorLength(end_dir);
	base_len = VectorLength(base_dir);
	VectorNormalize(end_dir);
	VectorNormalize(base_dir);

	switch (color)
	{
	case SABER_RED:
		glow = cgs.media.redSaberGlowShader;
		blade = cgs.media.rgbTFASaberCoreShader;
		ignite = cgs.media.redIgniteFlare;
		break;
	case SABER_ORANGE:
		glow = cgs.media.orangeSaberGlowShader;
		blade = cgs.media.rgbTFASaberCoreShader;
		ignite = cgs.media.orangeIgniteFlare;
		break;
	case SABER_YELLOW:
		glow = cgs.media.yellowSaberGlowShader;
		blade = cgs.media.rgbTFASaberCoreShader;
		ignite = cgs.media.yellowIgniteFlare;
		break;
	case SABER_GREEN:
		glow = cgs.media.greenSaberGlowShader;
		blade = cgs.media.rgbTFASaberCoreShader;
		ignite = cgs.media.greenIgniteFlare;
		break;
	case SABER_PURPLE:
		glow = cgs.media.purpleSaberGlowShader;
		blade = cgs.media.rgbTFASaberCoreShader;
		ignite = cgs.media.purpleIgniteFlare;
		break;
	case SABER_BLUE:
		glow = cgs.media.blueSaberGlowShader;
		blade = cgs.media.rgbTFASaberCoreShader;
		ignite = cgs.media.blueIgniteFlare;
		break;
	case SABER_LIME:
		glow = cgs.media.limeSaberGlowShader;
		blade = cgs.media.rgbTFASaberCoreShader;
		ignite = cgs.media.greenIgniteFlare;
		break;
	case SABER_SCRIPTED:
	case SABER_WHITE:
	case SABER_PIMP:
	case SABER_RGB:
		glow = cgs.media.rgbSaberGlowShader;
		blade = cgs.media.rgbTFASaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare02;
		break;
	case SABER_BLACK:
		glow = cgs.media.blackSaberGlowShader;
		blade = cgs.media.blackSaberCoreShader;
		ignite = cgs.media.blackIgniteFlare;
		break;
	case SABER_CUSTOM:
		glow = cgs.media.customSaberGlowShader;
		blade = cgs.media.rgbTFASaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare02;
		break;
	default:
		glow = cgs.media.rgbSaberGlowShader;
		blade = cgs.media.rgbTFASaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare;
		break;
	}

	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);

	if (do_light)
	{
		CG_RGBForSaberColor(color, rgb);
		VectorScale(rgb, 0.66f, rgb);
		CG_AddSaberLight(mid, blade_len * 2.0f + randoms() * 10.0f, rgb);
	}

	//Distance Scale
	{
		float len = 0.0f;
		float glowscale = 0.5;
		VectorSubtract(mid, cg.refdef.vieworg, dif);
		len = VectorLength(dif);
		if (len > 4000)
		{
			len = 4000;
		}
		else if (len < 1)
		{
			len = 1;
		}

		v1 = (len + 400) / 400;
		v2 = (len + 4000) / 4000;

		if (end_len > 1 || base_len > 1)
		{
			if (end_len > base_len)
				glowscale = (end_len + 4) * 0.1;
			else
				glowscale = (base_len + 4) * 0.1;

			if (glowscale > 1.0)
				glowscale = 1.0;
		}
		effectalpha = glowscale;
	}

	//Angle Scale
	{
		VectorSubtract(blade_tip, cg.refdef.vieworg, dif);
		dis_tip = VectorLength(dif);

		VectorSubtract(blade_muz, cg.refdef.vieworg, dif);
		dis_muz = VectorLength(dif);

		if (dis_tip > dis_muz)
		{
			dis_dif = dis_tip - dis_muz;
		}
		else if (dis_tip < dis_muz)
		{
			dis_dif = dis_muz - dis_tip;
		}
		else
		{
			dis_dif = 0;
		}

		angle_scale = 1.2f - dis_dif / blade_len * (dis_dif / blade_len);

		if (angle_scale > 1.0)
			angle_scale = 1.0f;
		if (angle_scale < 0.2)
			angle_scale = 0.2f;

		effectalpha *= angle_scale;
		if (cg_saberSolidCore.integer > 0 && effectalpha < SABER_SOLIDCORE_MIN_GLOW) // cg_saberSolidCore: glow never fades to nothing (still / pointing at the camera)
			effectalpha = SABER_SOLIDCORE_MIN_GLOW;

		angle_scale += 0.3f;

		if (angle_scale > 1.0)
			angle_scale = 1.0f;
		if (angle_scale < 0.4)
			angle_scale = 0.4f;
	}

	memset(&saber, 0, sizeof(refEntity_t));

	if (blade_len < length_max)
	{
		radiusmult = 0.5 + blade_len / length_max / 2;
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f * v1 + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersGlowSizeTFA.value;
	coreradius = (radius * 0.4f * v2 + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersCoreSizeTFA.value;

	ignite_len = length_max * 0.30f;
	ignite_radius = effectradius * effectradius * 1.5f;
	ignite_radius -= blade_len;
	ignite_radius *= 2.2f;

	{
		saber.renderfx = rfx;
		if (blade_len - effectradius * angle_scale / 2 > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = blade_len - saber.radius / 2;
			VectorCopy(blade_muz, saber.origin);
			VectorCopy(blade_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;

		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	{
		saber.renderfx = rfx;
		if (trail_len - effectradius * angle_scale / 2 > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = trail_len - saber.radius / 2;
			VectorCopy(trail_muz, saber.origin);
			VectorCopy(trail_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(trail_muz, trail_len, trail_dir, saber.origin);
		VectorMA(trail_muz, -1, trail_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	VectorMA(blade_muz, blade_len - 0.5, blade_dir, blade_tip);
	VectorMA(trail_muz, trail_len - 0.5, trail_dir, trail_tip);

	if (base_len > 2)
	{
		saber.renderfx = rfx;
		if (base_len - effectradius * angle_scale > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = base_len - effectradius * angle_scale;
			VectorMA(blade_muz, effectradius * angle_scale / 2, base_dir, saber.origin);
			VectorCopy(base_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, base_len, base_dir, saber.origin);
		VectorMA(blade_muz, -0.1f, base_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;
		saber.saberLength = base_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	if (end_len > 1)
	{
		{
			VectorSubtract(blade_tip, cg.refdef.vieworg, dif);
			dis_tip = VectorLength(dif);

			VectorSubtract(trail_tip, cg.refdef.vieworg, dif);
			dis_muz = VectorLength(dif);

			if (dis_tip > dis_muz)
			{
				dis_dif = dis_tip - dis_muz;
			}
			else if (dis_tip < dis_muz)
			{
				dis_dif = dis_muz - dis_tip;
			}
			else
			{
				dis_dif = 0;
			}

			if (dis_dif > end_len * 0.9)
			{
				effectalpha *= 0.3f;
			}
			else if (dis_dif > end_len * 0.8)
			{
				effectalpha *= 0.5f;
			}
			else if (dis_dif > end_len * 0.7)
			{
				effectalpha *= 0.7f;
			}
		}

		saber.renderfx = rfx;
		if (end_len - effectradius * angle_scale > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = end_len - effectradius * angle_scale;
			VectorMA(blade_tip, effectradius * angle_scale / 2, end_dir, saber.origin);
			VectorCopy(end_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_tip, end_len, end_dir, saber.origin);
		VectorMA(blade_tip, -0.1f, end_dir, saber.oldorigin);

		saber.customShader = cgs.media.sfxSaberEndShader;

		saber.reType = RT_LINE;

		if (end_len > 9)
		{
			angle_scale = 5;
		}
		else if (end_len < 3)
		{
			angle_scale = 1;
		}
		else
		{
			angle_scale = end_len / 5;
		}

		{
			angle_scale -= dis_dif / end_len * (dis_dif / end_len) * angle_scale;

			if (angle_scale < 0.8)
				angle_scale = 0.8f;
		}

		saber.radius = coreradius * angle_scale;
		saber.saberLength = end_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
	}

	//Ignition Flare
	//--------------------
	//GR - Do the flares

	if (blade_len <= ignite_len && !cg_saberNoIgniteFlare)
	{
		int i = 0;
		saber.renderfx = rfx;
		saber.radius = ignite_radius;
		VectorCopy(blade_muz, saber.origin);
		saber.reType = RT_SPRITE;
		saber.customShader = ignite;

		for (i = 0; i < 3; i++)
		{
			saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}

		if (color == SABER_RGB
			|| color == SABER_PIMP
			|| color == SABER_WHITE
			|| color == SABER_SCRIPTED)
		{
			for (i = 0; i < 3; i++)
			{
				saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}
		}
		else
		{
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
		}
		if (color == SABER_BLACK)
		{
			saber.customShader = cgs.media.blackIgniteFlare;
		}
		else
		{
			saber.customShader = ignite;
			cgi_R_AddRefEntityToScene(&saber);
		}
		saber.customShader = ignite;
		saber.radius = ignite_radius * 0.25f;
		saber.shaderRGBA[0] = 0xff;
		saber.shaderRGBA[1] = 0xff;
		saber.shaderRGBA[2] = 0xff;
		saber.shaderRGBA[3] = 0xff;
		cgi_R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			saber.customShader = cgs.media.whiteIgniteFlare;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
			cgi_R_AddRefEntityToScene(&saber);
		}
	}
}

static void CG_DoBattlefrontSaber(vec3_t blade_muz, vec3_t blade_tip, vec3_t trail_tip, vec3_t trail_muz, float length_max,
	float radius, saber_colors_t color, int rfx, qboolean do_light)
{
	vec3_t dif = {}, mid = {}, blade_dir = {}, end_dir = {}, trail_dir = {}, base_dir = {};
	float radiusmult = 0.0f;
	float effectradius = 0.0f;
	float coreradius = 0.0f;
	float effectalpha = 0.0f;
	float angle_scale = 0.0f;
	float blade_len = 0.0f, end_len = 0.0f, trail_len = 0.0f, base_len = 0.0f, dis_tip = 0.0f, dis_muz = 0.0f, dis_dif = 0.0f;
	float v1 = 0.0f, v2 = 0.0f;
	vec3_t rgb = { 1, 1, 1 };
	float ignite_len = 0.0f, ignite_radius = 0.0f;
	qhandle_t blade = 0, glow = 0, ignite = 0;
	refEntity_t saber = {};

	VectorSubtract(blade_tip, blade_muz, blade_dir);
	VectorSubtract(trail_tip, trail_muz, trail_dir);
	blade_len = VectorLength(blade_dir);
	trail_len = VectorLength(trail_dir);
	VectorNormalize(blade_dir);
	VectorNormalize(trail_dir);

	if (blade_len < MIN_SABERBLADE_DRAW_LENGTH)
	{
		return;
	}

	VectorSubtract(trail_tip, blade_tip, end_dir);
	VectorSubtract(trail_muz, blade_muz, base_dir);
	end_len = VectorLength(end_dir);
	base_len = VectorLength(base_dir);
	VectorNormalize(end_dir);
	VectorNormalize(base_dir);

	switch (color)
	{
	case SABER_RED:
		glow = cgs.media.redSaberGlowShader;
		ignite = cgs.media.redIgniteFlare;
		blade = cgs.media.redSaberCoreShader;
		break;
	case SABER_ORANGE:
		glow = cgs.media.orangeSaberGlowShader;
		ignite = cgs.media.orangeIgniteFlare;
		blade = cgs.media.orangeSaberCoreShader;
		break;
	case SABER_YELLOW:
		glow = cgs.media.yellowSaberGlowShader;
		ignite = cgs.media.yellowIgniteFlare;
		blade = cgs.media.yellowSaberCoreShader;
		break;
	case SABER_GREEN:
		glow = cgs.media.greenSaberGlowShader;
		ignite = cgs.media.greenIgniteFlare;
		blade = cgs.media.greenSaberCoreShader;
		break;
	case SABER_BLUE:
		glow = cgs.media.blueSaberGlowShader;
		ignite = cgs.media.blueIgniteFlare;
		blade = cgs.media.blueSaberCoreShader;
		break;
	case SABER_PURPLE:
		glow = cgs.media.purpleSaberGlowShader;
		ignite = cgs.media.purpleIgniteFlare;
		blade = cgs.media.purpleSaberCoreShader;
		break;
	case SABER_LIME:
		glow = cgs.media.limeSaberGlowShader;
		ignite = cgs.media.greenIgniteFlare;
		blade = cgs.media.limeSaberCoreShader;
		break;
	case SABER_SCRIPTED:
	case SABER_WHITE:
	case SABER_PIMP:
	case SABER_RGB:
		glow = cgs.media.rgbSaberGlowShader;
		ignite = cgs.media.whiteIgniteFlare02;
		blade = cgs.media.rgbSaberCoreShader;
		break;
	case SABER_BLACK:
		glow = cgs.media.blackSaberGlowShader;
		ignite = cgs.media.blackIgniteFlare;
		blade = cgs.media.blackSaberCoreShader;
		break;
	case SABER_CUSTOM:
		glow = cgs.media.customSaberGlowShader;
		blade = cgs.media.customSaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare02;
		break;
	default:
		glow = cgs.media.rgbSaberGlowShader;
		blade = cgs.media.rgbSaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare;
		break;
	}

	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);

	if (do_light)
	{
		CG_RGBForSaberColor(color, rgb);
		VectorScale(rgb, 0.66f, rgb);
		CG_AddSaberLight(mid, blade_len * 2.0f + randoms() * 10.0f, rgb);
	}

	//Distance Scale
	{
		float len = 0.0f;
		float glowscale = 0.5;
		VectorSubtract(mid, cg.refdef.vieworg, dif);
		len = VectorLength(dif);
		if (len > 4000)
		{
			len = 4000;
		}
		else if (len < 1)
		{
			len = 1;
		}

		v1 = (len + 400) / 400;
		v2 = (len + 4000) / 4000;

		if (end_len > 1 || base_len > 1)
		{
			if (end_len > base_len)
				glowscale = (end_len + 4) * 0.1;
			else
				glowscale = (base_len + 4) * 0.1;

			if (glowscale > 1.0)
				glowscale = 1.0;
		}
		effectalpha = glowscale;
	}

	//Angle Scale
	{
		VectorSubtract(blade_tip, cg.refdef.vieworg, dif);
		dis_tip = VectorLength(dif);

		VectorSubtract(blade_muz, cg.refdef.vieworg, dif);
		dis_muz = VectorLength(dif);

		if (dis_tip > dis_muz)
		{
			dis_dif = dis_tip - dis_muz;
		}
		else if (dis_tip < dis_muz)
		{
			dis_dif = dis_muz - dis_tip;
		}
		else
		{
			dis_dif = 0;
		}

		angle_scale = 1.2f - dis_dif / blade_len * (dis_dif / blade_len);

		if (angle_scale > 1.0)
			angle_scale = 1.0f;
		if (angle_scale < 0.2)
			angle_scale = 0.2f;

		effectalpha *= angle_scale;
		if (cg_saberSolidCore.integer > 0 && effectalpha < SABER_SOLIDCORE_MIN_GLOW) // cg_saberSolidCore: glow never fades to nothing (still / pointing at the camera)
			effectalpha = SABER_SOLIDCORE_MIN_GLOW;

		angle_scale += 0.3f;

		if (angle_scale > 1.0)
			angle_scale = 1.0f;
		if (angle_scale < 0.4)
			angle_scale = 0.4f;
	}

	memset(&saber, 0, sizeof(refEntity_t));

	if (blade_len < length_max)
	{
		radiusmult = 0.5 + blade_len / length_max / 2;
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f * v1 + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersGlowSizeBF2.value;
	coreradius = (radius * 0.4f * v2 + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersCoreSizeBF2.value;

	ignite_len = length_max * 0.30f;
	ignite_radius = effectradius * effectradius * 1.5f;
	ignite_radius -= blade_len;
	ignite_radius *= 2.2f;

	{
		saber.renderfx = rfx;
		if (blade_len - effectradius * angle_scale / 2 > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = blade_len - saber.radius / 2;
			VectorCopy(blade_muz, saber.origin);
			VectorCopy(blade_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;

		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	{
		saber.renderfx = rfx;
		if (trail_len - effectradius * angle_scale / 2 > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = trail_len - saber.radius / 2;
			VectorCopy(trail_muz, saber.origin);
			VectorCopy(trail_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(trail_muz, trail_len, trail_dir, saber.origin);
		VectorMA(trail_muz, -1, trail_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	VectorMA(blade_muz, blade_len - 0.5, blade_dir, blade_tip);
	VectorMA(trail_muz, trail_len - 0.5, trail_dir, trail_tip);

	if (base_len > 2)
	{
		saber.renderfx = rfx;
		if (base_len - effectradius * angle_scale > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = base_len - effectradius * angle_scale;
			VectorMA(blade_muz, effectradius * angle_scale / 2, base_dir, saber.origin);
			VectorCopy(base_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, base_len, base_dir, saber.origin);
		VectorMA(blade_muz, -0.1f, base_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;
		saber.saberLength = base_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	if (end_len > 1)
	{
		{
			VectorSubtract(blade_tip, cg.refdef.vieworg, dif);
			dis_tip = VectorLength(dif);

			VectorSubtract(trail_tip, cg.refdef.vieworg, dif);
			dis_muz = VectorLength(dif);

			if (dis_tip > dis_muz)
			{
				dis_dif = dis_tip - dis_muz;
			}
			else if (dis_tip < dis_muz)
			{
				dis_dif = dis_muz - dis_tip;
			}
			else
			{
				dis_dif = 0;
			}

			if (dis_dif > end_len * 0.9)
			{
				effectalpha *= 0.3f;
			}
			else if (dis_dif > end_len * 0.8)
			{
				effectalpha *= 0.5f;
			}
			else if (dis_dif > end_len * 0.7)
			{
				effectalpha *= 0.7f;
			}
		}

		saber.renderfx = rfx;
		if (end_len - effectradius * angle_scale > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = end_len - effectradius * angle_scale;
			VectorMA(blade_tip, effectradius * angle_scale / 2, end_dir, saber.origin);
			VectorCopy(end_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_tip, end_len, end_dir, saber.origin);
		VectorMA(blade_tip, -0.1f, end_dir, saber.oldorigin);

		saber.customShader = cgs.media.sfxSaberEndShader;

		saber.reType = RT_LINE;

		if (end_len > 9)
		{
			angle_scale = 5;
		}
		else if (end_len < 3)
		{
			angle_scale = 1;
		}
		else
		{
			angle_scale = end_len / 5;
		}

		{
			angle_scale -= dis_dif / end_len * (dis_dif / end_len) * angle_scale;

			if (angle_scale < 0.8)
				angle_scale = 0.8f;
		}

		saber.radius = coreradius * angle_scale;
		saber.saberLength = end_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
	}

	//Ignition Flare
	//--------------------
	//GR - Do the flares

	if (blade_len <= ignite_len && !cg_saberNoIgniteFlare)
	{
		int i = 0;
		saber.renderfx = rfx;
		saber.radius = ignite_radius;
		VectorCopy(blade_muz, saber.origin);
		saber.reType = RT_SPRITE;
		saber.customShader = ignite;

		for (i = 0; i < 3; i++)
		{
			saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}

		if (color == SABER_RGB
			|| color == SABER_PIMP
			|| color == SABER_WHITE
			|| color == SABER_SCRIPTED)
		{
			for (i = 0; i < 3; i++)
			{
				saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}
		}
		else
		{
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
		}
		if (color == SABER_BLACK)
		{
			saber.customShader = cgs.media.blackIgniteFlare;
		}
		else
		{
			saber.customShader = ignite;
			cgi_R_AddRefEntityToScene(&saber);
		}
		saber.customShader = ignite;
		saber.radius = ignite_radius * 0.25f;
		saber.shaderRGBA[0] = 0xff;
		saber.shaderRGBA[1] = 0xff;
		saber.shaderRGBA[2] = 0xff;
		saber.shaderRGBA[3] = 0xff;
		cgi_R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			saber.customShader = cgs.media.whiteIgniteFlare;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
			cgi_R_AddRefEntityToScene(&saber);
		}
	}
}

static void CG_DoEp1Saber(vec3_t blade_muz, vec3_t blade_tip, vec3_t trail_tip, vec3_t trail_muz, float length_max,
	float radius, saber_colors_t color, int rfx, qboolean do_light)
{
	vec3_t dif = {}, mid = {}, blade_dir = {}, end_dir = {}, trail_dir = {}, base_dir = {};
	float radiusmult = 0.0f;
	float effectradius = 0.0f;
	float coreradius = 0.0f;
	float effectalpha = 0.0f;
	float angle_scale = 0.0f;
	float blade_len = 0.0f, end_len = 0.0f, trail_len = 0.0f, base_len = 0.0f, dis_tip = 0.0f, dis_muz = 0.0f, dis_dif = 0.0f;
	float v1 = 0.0f, v2 = 0.0f;
	vec3_t rgb = { 1, 1, 1 };
	float ignite_len = 0.0f, ignite_radius = 0.0f;
	qhandle_t blade = 0, glow = 0, ignite = 0;
	refEntity_t saber = {};

	VectorSubtract(blade_tip, blade_muz, blade_dir);
	VectorSubtract(trail_tip, trail_muz, trail_dir);
	blade_len = VectorLength(blade_dir);
	trail_len = VectorLength(trail_dir);
	VectorNormalize(blade_dir);
	VectorNormalize(trail_dir);

	if (blade_len < MIN_SABERBLADE_DRAW_LENGTH)
	{
		return;
	}

	VectorSubtract(trail_tip, blade_tip, end_dir);
	VectorSubtract(trail_muz, blade_muz, base_dir);
	end_len = VectorLength(end_dir);
	base_len = VectorLength(base_dir);
	VectorNormalize(end_dir);
	VectorNormalize(base_dir);

	switch (color)
	{
	case SABER_RED:
		glow = cgs.media.redEp1GlowShader;
		blade = cgs.media.ep1SaberCoreShader;
		ignite = cgs.media.redIgniteFlare;
		break;
	case SABER_ORANGE:
		glow = cgs.media.orangeEp1GlowShader;
		blade = cgs.media.ep1SaberCoreShader;
		ignite = cgs.media.orangeIgniteFlare;
		break;
	case SABER_YELLOW:
		glow = cgs.media.yellowEp1GlowShader;
		blade = cgs.media.ep1SaberCoreShader;
		ignite = cgs.media.yellowIgniteFlare;
		break;
	case SABER_GREEN:
		glow = cgs.media.greenEp1GlowShader;
		blade = cgs.media.ep1SaberCoreShader;
		ignite = cgs.media.greenIgniteFlare;
		break;
	case SABER_PURPLE:
		glow = cgs.media.purpleEp1GlowShader;
		blade = cgs.media.ep1SaberCoreShader;
		ignite = cgs.media.purpleIgniteFlare;
		break;
	case SABER_BLUE:
		glow = cgs.media.blueEp1GlowShader;
		blade = cgs.media.ep1SaberCoreShader;
		ignite = cgs.media.blueIgniteFlare;
		break;
	case SABER_LIME:
		glow = cgs.media.limeSaberGlowShader;
		blade = cgs.media.ep1SaberCoreShader;
		ignite = cgs.media.greenIgniteFlare;
		break;
	case SABER_SCRIPTED:
	case SABER_WHITE:
	case SABER_PIMP:
	case SABER_RGB:
		glow = cgs.media.rgbSaberGlowShader;
		blade = cgs.media.ep1SaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare02;
		break;
	case SABER_BLACK:
		glow = cgs.media.blackSaberGlowShader;
		blade = cgs.media.blackSaberCoreShader;
		ignite = cgs.media.blackIgniteFlare;
		break;
	case SABER_CUSTOM:
		glow = cgs.media.customSaberGlowShader;
		blade = cgs.media.ep1SaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare02;
		break;
	default:
		glow = cgs.media.rgbSaberGlowShader;
		blade = cgs.media.ep1SaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare;
		break;
	}

	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);

	if (do_light)
	{
		CG_RGBForSaberColor(color, rgb);
		VectorScale(rgb, 0.66f, rgb);
		CG_AddSaberLight(mid, blade_len * 2.0f + randoms() * 10.0f, rgb);
	}

	//Distance Scale
	{
		float len = 0.0f;
		float glowscale = 0.5;
		VectorSubtract(mid, cg.refdef.vieworg, dif);
		len = VectorLength(dif);
		if (len > 4000)
		{
			len = 4000;
		}
		else if (len < 1)
		{
			len = 1;
		}

		v1 = (len + 400) / 400;
		v2 = (len + 4000) / 4000;

		if (end_len > 1 || base_len > 1)
		{
			if (end_len > base_len)
				glowscale = (end_len + 4) * 0.1;
			else
				glowscale = (base_len + 4) * 0.1;

			if (glowscale > 1.0)
				glowscale = 1.0;
		}
		effectalpha = glowscale;
	}

	//Angle Scale
	{
		VectorSubtract(blade_tip, cg.refdef.vieworg, dif);
		dis_tip = VectorLength(dif);

		VectorSubtract(blade_muz, cg.refdef.vieworg, dif);
		dis_muz = VectorLength(dif);

		if (dis_tip > dis_muz)
		{
			dis_dif = dis_tip - dis_muz;
		}
		else if (dis_tip < dis_muz)
		{
			dis_dif = dis_muz - dis_tip;
		}
		else
		{
			dis_dif = 0;
		}

		angle_scale = 1.2f - dis_dif / blade_len * (dis_dif / blade_len);

		if (angle_scale > 1.0f)
			angle_scale = 1.0f;
		if (angle_scale < 0.2f)
			angle_scale = 0.2f;

		effectalpha *= angle_scale;
		if (cg_saberSolidCore.integer > 0 && effectalpha < SABER_SOLIDCORE_MIN_GLOW) // cg_saberSolidCore: glow never fades to nothing (still / pointing at the camera)
			effectalpha = SABER_SOLIDCORE_MIN_GLOW;

		angle_scale += 0.3f;

		if (angle_scale > 1.0f)
			angle_scale = 1.0f;
		if (angle_scale < 0.4f)
			angle_scale = 0.4f;
	}

	memset(&saber, 0, sizeof(refEntity_t));

	if (blade_len < length_max)
	{
		radiusmult = 0.5 + blade_len / length_max / 2;
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f * v1 + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersGlowSizeEP1.value;
	coreradius = (radius * 0.4f * v2 + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersCoreSizeEP1.value;

	ignite_len = length_max * 0.30f;
	ignite_radius = effectradius * effectradius * 1.5f;
	ignite_radius -= blade_len;
	ignite_radius *= 2.2f;

	{
		saber.renderfx = rfx;
		if (blade_len - effectradius * angle_scale / 2 > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = blade_len - saber.radius / 2;
			VectorCopy(blade_muz, saber.origin);
			VectorCopy(blade_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;

		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	{
		saber.renderfx = rfx;
		if (trail_len - effectradius * angle_scale / 2 > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = trail_len - saber.radius / 2;
			VectorCopy(trail_muz, saber.origin);
			VectorCopy(trail_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(trail_muz, trail_len, trail_dir, saber.origin);
		VectorMA(trail_muz, -1, trail_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	VectorMA(blade_muz, blade_len - 0.5, blade_dir, blade_tip);
	VectorMA(trail_muz, trail_len - 0.5, trail_dir, trail_tip);

	if (base_len > 2)
	{
		saber.renderfx = rfx;
		if (base_len - effectradius * angle_scale > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = base_len - effectradius * angle_scale;
			VectorMA(blade_muz, effectradius * angle_scale / 2, base_dir, saber.origin);
			VectorCopy(base_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, base_len, base_dir, saber.origin);
		VectorMA(blade_muz, -0.1f, base_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;
		saber.saberLength = base_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	if (end_len > 1)
	{
		{
			VectorSubtract(blade_tip, cg.refdef.vieworg, dif);
			dis_tip = VectorLength(dif);

			VectorSubtract(trail_tip, cg.refdef.vieworg, dif);
			dis_muz = VectorLength(dif);

			if (dis_tip > dis_muz)
			{
				dis_dif = dis_tip - dis_muz;
			}
			else if (dis_tip < dis_muz)
			{
				dis_dif = dis_muz - dis_tip;
			}
			else
			{
				dis_dif = 0;
			}

			if (dis_dif > end_len * 0.9)
			{
				effectalpha *= 0.3f;
			}
			else if (dis_dif > end_len * 0.8)
			{
				effectalpha *= 0.5f;
			}
			else if (dis_dif > end_len * 0.7)
			{
				effectalpha *= 0.7f;
			}
		}

		saber.renderfx = rfx;
		if (end_len - effectradius * angle_scale > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = end_len - effectradius * angle_scale;
			VectorMA(blade_tip, effectradius * angle_scale / 2, end_dir, saber.origin);
			VectorCopy(end_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_tip, end_len, end_dir, saber.origin);
		VectorMA(blade_tip, -0.1f, end_dir, saber.oldorigin);

		saber.customShader = cgs.media.sfxSaberEndShader;

		saber.reType = RT_LINE;

		if (end_len > 9)
		{
			angle_scale = 5;
		}
		else if (end_len < 3)
		{
			angle_scale = 1;
		}
		else
		{
			angle_scale = end_len / 5;
		}

		{
			angle_scale -= dis_dif / end_len * (dis_dif / end_len) * angle_scale;

			if (angle_scale < 0.8)
				angle_scale = 0.8f;
		}

		saber.radius = coreradius * angle_scale;
		saber.saberLength = end_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
	}

	//Ignition Flare
	//--------------------
	//GR - Do the flares

	if (blade_len <= ignite_len && !cg_saberNoIgniteFlare)
	{
		int i = 0;
		saber.renderfx = rfx;
		saber.radius = ignite_radius;
		VectorCopy(blade_muz, saber.origin);
		saber.reType = RT_SPRITE;
		saber.customShader = ignite;

		for (i = 0; i < 3; i++)
		{
			saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}

		if (color == SABER_RGB
			|| color == SABER_PIMP
			|| color == SABER_WHITE
			|| color == SABER_SCRIPTED)
		{
			for (i = 0; i < 3; i++)
			{
				saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}
		}
		else
		{
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
		}
		if (color == SABER_BLACK)
		{
			saber.customShader = cgs.media.blackIgniteFlare;
		}
		else
		{
			saber.customShader = ignite;
			cgi_R_AddRefEntityToScene(&saber);
		}
		saber.customShader = ignite;
		saber.radius = ignite_radius * 0.25f;
		saber.shaderRGBA[0] = 0xff;
		saber.shaderRGBA[1] = 0xff;
		saber.shaderRGBA[2] = 0xff;
		saber.shaderRGBA[3] = 0xff;
		cgi_R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			saber.customShader = cgs.media.whiteIgniteFlare;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
			cgi_R_AddRefEntityToScene(&saber);
		}
	}
}

static void CG_DoEp2Saber(vec3_t blade_muz, vec3_t blade_tip, vec3_t trail_tip, vec3_t trail_muz, float length_max,
	float radius, saber_colors_t color, int rfx, qboolean do_light)
{
	vec3_t dif = {}, mid = {}, blade_dir = {}, end_dir = {}, trail_dir = {}, base_dir = {};
	float radiusmult = 0.0f;
	float effectradius = 0.0f;
	float coreradius = 0.0f;
	float effectalpha = 0.0f;
	float angle_scale = 0.0f;
	float blade_len = 0.0f, end_len = 0.0f, trail_len = 0.0f, base_len = 0.0f, dis_tip = 0.0f, dis_muz = 0.0f, dis_dif = 0.0f;
	float v1 = 0.0f, v2 = 0.0f;
	vec3_t rgb = { 1, 1, 1 };
	float ignite_len = 0.0f, ignite_radius = 0.0f;
	qhandle_t blade = 0, glow = 0, ignite = 0;
	refEntity_t saber = {};

	VectorSubtract(blade_tip, blade_muz, blade_dir);
	VectorSubtract(trail_tip, trail_muz, trail_dir);
	blade_len = VectorLength(blade_dir);
	trail_len = VectorLength(trail_dir);
	VectorNormalize(blade_dir);
	VectorNormalize(trail_dir);

	if (blade_len < MIN_SABERBLADE_DRAW_LENGTH)
	{
		return;
	}

	VectorSubtract(trail_tip, blade_tip, end_dir);
	VectorSubtract(trail_muz, blade_muz, base_dir);
	end_len = VectorLength(end_dir);
	base_len = VectorLength(base_dir);
	VectorNormalize(end_dir);
	VectorNormalize(base_dir);

	switch (color)
	{
	case SABER_RED:
		glow = cgs.media.redEp2GlowShader;
		blade = cgs.media.ep2SaberCoreShader;
		ignite = cgs.media.redIgniteFlare;
		break;
	case SABER_ORANGE:
		glow = cgs.media.orangeEp2GlowShader;
		blade = cgs.media.ep2SaberCoreShader;
		ignite = cgs.media.orangeIgniteFlare;
		break;
	case SABER_YELLOW:
		glow = cgs.media.yellowEp2GlowShader;
		blade = cgs.media.ep2SaberCoreShader;
		ignite = cgs.media.yellowIgniteFlare;
		break;
	case SABER_GREEN:
		glow = cgs.media.greenEp2GlowShader;
		blade = cgs.media.ep2SaberCoreShader;
		ignite = cgs.media.greenIgniteFlare;
		break;
	case SABER_PURPLE:
		glow = cgs.media.purpleEp2GlowShader;
		blade = cgs.media.ep2SaberCoreShader;
		ignite = cgs.media.purpleIgniteFlare;
		break;
	case SABER_BLUE:
		glow = cgs.media.blueEp2GlowShader;
		blade = cgs.media.ep2SaberCoreShader;
		ignite = cgs.media.blueIgniteFlare;
		break;
	case SABER_LIME:
		glow = cgs.media.limeSaberGlowShader;
		blade = cgs.media.ep2SaberCoreShader;
		ignite = cgs.media.greenIgniteFlare;
		break;
	case SABER_SCRIPTED:
	case SABER_WHITE:
	case SABER_PIMP:
	case SABER_RGB:
		glow = cgs.media.rgbSaberGlowShader;
		blade = cgs.media.ep2SaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare02;
		break;
	case SABER_BLACK:
		glow = cgs.media.blackSaberGlowShader;
		blade = cgs.media.blackSaberCoreShader;
		ignite = cgs.media.blackIgniteFlare;
		break;
	case SABER_CUSTOM:
		glow = cgs.media.customSaberGlowShader;
		blade = cgs.media.ep2SaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare02;
		break;
	default:
		glow = cgs.media.rgbSaberGlowShader;
		blade = cgs.media.ep2SaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare;
		break;
	}

	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);

	if (do_light)
	{
		CG_RGBForSaberColor(color, rgb);
		VectorScale(rgb, 0.66f, rgb);
		CG_AddSaberLight(mid, blade_len * 2.0f + randoms() * 10.0f, rgb);
	}

	//Distance Scale
	{
		float len = 0.0f;
		float glowscale = 0.5;
		VectorSubtract(mid, cg.refdef.vieworg, dif);
		len = VectorLength(dif);
		if (len > 4000)
		{
			len = 4000;
		}
		else if (len < 1)
		{
			len = 1;
		}

		v1 = (len + 400) / 400;
		v2 = (len + 4000) / 4000;

		if (end_len > 1 || base_len > 1)
		{
			if (end_len > base_len)
				glowscale = (end_len + 4) * 0.1;
			else
				glowscale = (base_len + 4) * 0.1;

			if (glowscale > 1.0)
				glowscale = 1.0;
		}
		effectalpha = glowscale;
	}

	//Angle Scale
	{
		VectorSubtract(blade_tip, cg.refdef.vieworg, dif);
		dis_tip = VectorLength(dif);

		VectorSubtract(blade_muz, cg.refdef.vieworg, dif);
		dis_muz = VectorLength(dif);

		if (dis_tip > dis_muz)
		{
			dis_dif = dis_tip - dis_muz;
		}
		else if (dis_tip < dis_muz)
		{
			dis_dif = dis_muz - dis_tip;
		}
		else
		{
			dis_dif = 0;
		}

		angle_scale = 1.2f - dis_dif / blade_len * (dis_dif / blade_len);

		if (angle_scale > 1.0f)
			angle_scale = 1.0f;
		if (angle_scale < 0.2f)
			angle_scale = 0.2f;

		effectalpha *= angle_scale;
		if (cg_saberSolidCore.integer > 0 && effectalpha < SABER_SOLIDCORE_MIN_GLOW) // cg_saberSolidCore: glow never fades to nothing (still / pointing at the camera)
			effectalpha = SABER_SOLIDCORE_MIN_GLOW;

		angle_scale += 0.3f;

		if (angle_scale > 1.0f)
			angle_scale = 1.0f;
		if (angle_scale < 0.4f)
			angle_scale = 0.4f;
	}

	memset(&saber, 0, sizeof(refEntity_t));

	if (blade_len < length_max)
	{
		radiusmult = 0.5 + blade_len / length_max / 2;
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f * v1 + Q_flrand(-1.0f, 1.0f)) * radiusmult * cg_SFXSabersGlowSizeEP2.value;
	coreradius = (radius * 0.4f * v2 + Q_flrand(-1.0f, 1.0f)) * radiusmult * cg_SFXSabersCoreSizeEP2.value;

	ignite_len = length_max * 0.30f;
	ignite_radius = effectradius * effectradius * 1.5f;
	ignite_radius -= blade_len;
	ignite_radius *= 2.2f;

	{
		saber.renderfx = rfx;
		if (blade_len - effectradius * angle_scale / 2 > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = blade_len - saber.radius / 2;
			VectorCopy(blade_muz, saber.origin);
			VectorCopy(blade_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;

		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	{
		saber.renderfx = rfx;
		if (trail_len - effectradius * angle_scale / 2 > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = trail_len - saber.radius / 2;
			VectorCopy(trail_muz, saber.origin);
			VectorCopy(trail_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(trail_muz, trail_len, trail_dir, saber.origin);
		VectorMA(trail_muz, -1, trail_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	VectorMA(blade_muz, blade_len - 0.5, blade_dir, blade_tip);
	VectorMA(trail_muz, trail_len - 0.5, trail_dir, trail_tip);

	if (base_len > 2)
	{
		saber.renderfx = rfx;
		if (base_len - effectradius * angle_scale > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = base_len - effectradius * angle_scale;
			VectorMA(blade_muz, effectradius * angle_scale / 2, base_dir, saber.origin);
			VectorCopy(base_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, base_len, base_dir, saber.origin);
		VectorMA(blade_muz, -0.1f, base_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;
		saber.saberLength = base_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	if (end_len > 1)
	{
		{
			VectorSubtract(blade_tip, cg.refdef.vieworg, dif);
			dis_tip = VectorLength(dif);

			VectorSubtract(trail_tip, cg.refdef.vieworg, dif);
			dis_muz = VectorLength(dif);

			if (dis_tip > dis_muz)
			{
				dis_dif = dis_tip - dis_muz;
			}
			else if (dis_tip < dis_muz)
			{
				dis_dif = dis_muz - dis_tip;
			}
			else
			{
				dis_dif = 0;
			}

			if (dis_dif > end_len * 0.9)
			{
				effectalpha *= 0.3f;
			}
			else if (dis_dif > end_len * 0.8)
			{
				effectalpha *= 0.5f;
			}
			else if (dis_dif > end_len * 0.7)
			{
				effectalpha *= 0.7f;
			}
		}

		saber.renderfx = rfx;
		if (end_len - effectradius * angle_scale > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = end_len - effectradius * angle_scale;
			VectorMA(blade_tip, effectradius * angle_scale / 2, end_dir, saber.origin);
			VectorCopy(end_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_tip, end_len, end_dir, saber.origin);
		VectorMA(blade_tip, -0.1f, end_dir, saber.oldorigin);

		saber.customShader = cgs.media.sfxSaberEndShader;

		saber.reType = RT_LINE;

		if (end_len > 9)
		{
			angle_scale = 5;
		}
		else if (end_len < 3)
		{
			angle_scale = 1;
		}
		else
		{
			angle_scale = end_len / 5;
		}

		{
			angle_scale -= dis_dif / end_len * (dis_dif / end_len) * angle_scale;

			if (angle_scale < 0.8)
				angle_scale = 0.8f;
		}

		saber.radius = coreradius * angle_scale;
		saber.saberLength = end_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
	}

	//Ignition Flare
	//--------------------
	//GR - Do the flares

	if (blade_len <= ignite_len && !cg_saberNoIgniteFlare)
	{
		int i = 0;
		saber.renderfx = rfx;
		saber.radius = ignite_radius;
		VectorCopy(blade_muz, saber.origin);
		saber.reType = RT_SPRITE;
		saber.customShader = ignite;

		for (i = 0; i < 3; i++)
		{
			saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}

		if (color == SABER_RGB
			|| color == SABER_PIMP
			|| color == SABER_WHITE
			|| color == SABER_SCRIPTED)
		{
			for (i = 0; i < 3; i++)
			{
				saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}
		}
		else
		{
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
		}
		if (color == SABER_BLACK)
		{
			saber.customShader = cgs.media.blackIgniteFlare;
		}
		else
		{
			saber.customShader = ignite;
			cgi_R_AddRefEntityToScene(&saber);
		}
		saber.customShader = ignite;
		saber.radius = ignite_radius * 0.25f;
		saber.shaderRGBA[0] = 0xff;
		saber.shaderRGBA[1] = 0xff;
		saber.shaderRGBA[2] = 0xff;
		saber.shaderRGBA[3] = 0xff;
		cgi_R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			saber.customShader = cgs.media.whiteIgniteFlare;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
			cgi_R_AddRefEntityToScene(&saber);
		}
	}
}

static void CG_DoEp3Saber(vec3_t blade_muz, vec3_t blade_tip, vec3_t trail_tip, vec3_t trail_muz, float length_max,
	float radius, saber_colors_t color, int rfx, qboolean do_light)
{
	vec3_t dif = {}, mid = {}, blade_dir = {}, end_dir = {}, trail_dir = {}, base_dir = {};
	float radiusmult = 0.0f;
	float effectradius = 0.0f;
	float coreradius = 0.0f;
	float effectalpha = 0.0f;
	float angle_scale = 0.0f;
	float blade_len = 0.0f, end_len = 0.0f, trail_len = 0.0f, base_len = 0.0f, dis_tip = 0.0f, dis_muz = 0.0f, dis_dif = 0.0f;
	float v1 = 0.0f, v2 = 0.0f;
	vec3_t rgb = { 1, 1, 1 };
	float ignite_len = 0.0f, ignite_radius = 0.0f;
	qhandle_t blade = 0, glow = 0, ignite = 0;
	refEntity_t saber = {};

	VectorSubtract(blade_tip, blade_muz, blade_dir);
	VectorSubtract(trail_tip, trail_muz, trail_dir);
	blade_len = VectorLength(blade_dir);
	trail_len = VectorLength(trail_dir);
	VectorNormalize(blade_dir);
	VectorNormalize(trail_dir);

	if (blade_len < MIN_SABERBLADE_DRAW_LENGTH)
	{
		return;
	}

	VectorSubtract(trail_tip, blade_tip, end_dir);
	VectorSubtract(trail_muz, blade_muz, base_dir);
	end_len = VectorLength(end_dir);
	base_len = VectorLength(base_dir);
	VectorNormalize(end_dir);
	VectorNormalize(base_dir);

	switch (color)
	{
	case SABER_RED:
		glow = cgs.media.redEp3GlowShader;
		blade = cgs.media.ep3SaberCoreShader;
		ignite = cgs.media.redIgniteFlare;
		break;
	case SABER_ORANGE:
		glow = cgs.media.orangeEp3GlowShader;
		blade = cgs.media.ep3SaberCoreShader;
		ignite = cgs.media.orangeIgniteFlare;
		break;
	case SABER_YELLOW:
		glow = cgs.media.yellowEp3GlowShader;
		blade = cgs.media.ep3SaberCoreShader;
		ignite = cgs.media.yellowIgniteFlare;
		break;
	case SABER_GREEN:
		glow = cgs.media.greenEp3GlowShader;
		blade = cgs.media.ep3SaberCoreShader;
		ignite = cgs.media.greenIgniteFlare;
		break;
	case SABER_PURPLE:
		glow = cgs.media.purpleEp3GlowShader;
		blade = cgs.media.ep3SaberCoreShader;
		ignite = cgs.media.purpleIgniteFlare;
		break;
	case SABER_BLUE:
		glow = cgs.media.blueEp3GlowShader;
		blade = cgs.media.ep3SaberCoreShader;
		ignite = cgs.media.blueIgniteFlare;
		break;
	case SABER_LIME:
		glow = cgs.media.limeSaberGlowShader;
		blade = cgs.media.ep3SaberCoreShader;
		ignite = cgs.media.greenIgniteFlare;
		break;
	case SABER_SCRIPTED:
	case SABER_WHITE:
	case SABER_PIMP:
	case SABER_RGB:
		glow = cgs.media.rgbSaberGlowShader;
		blade = cgs.media.ep3SaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare02;
		break;
	case SABER_BLACK:
		glow = cgs.media.blackSaberGlowShader;
		blade = cgs.media.blackSaberCoreShader;
		ignite = cgs.media.blackIgniteFlare;
		break;
	case SABER_CUSTOM:
		glow = cgs.media.customSaberGlowShader;
		blade = cgs.media.ep3SaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare02;
		break;
	default:
		glow = cgs.media.rgbSaberGlowShader;
		blade = cgs.media.ep3SaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare;
		break;
	}

	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);

	if (do_light)
	{
		CG_RGBForSaberColor(color, rgb);
		VectorScale(rgb, 0.66f, rgb);
		CG_AddSaberLight(mid, blade_len * 2.0f + randoms() * 10.0f, rgb);
	}

	//Distance Scale
	{
		float len = 0.0f;
		float glowscale = 0.5;
		VectorSubtract(mid, cg.refdef.vieworg, dif);
		len = VectorLength(dif);
		if (len > 4000)
		{
			len = 4000;
		}
		else if (len < 1)
		{
			len = 1;
		}

		v1 = (len + 400) / 400;
		v2 = (len + 4000) / 4000;

		if (end_len > 1 || base_len > 1)
		{
			if (end_len > base_len)
				glowscale = (end_len + 4) * 0.1;
			else
				glowscale = (base_len + 4) * 0.1;

			if (glowscale > 1.0)
				glowscale = 1.0;
		}
		effectalpha = glowscale;
	}

	//Angle Scale
	{
		VectorSubtract(blade_tip, cg.refdef.vieworg, dif);
		dis_tip = VectorLength(dif);

		VectorSubtract(blade_muz, cg.refdef.vieworg, dif);
		dis_muz = VectorLength(dif);

		if (dis_tip > dis_muz)
		{
			dis_dif = dis_tip - dis_muz;
		}
		else if (dis_tip < dis_muz)
		{
			dis_dif = dis_muz - dis_tip;
		}
		else
		{
			dis_dif = 0;
		}

		angle_scale = 1.2f - dis_dif / blade_len * (dis_dif / blade_len);

		if (angle_scale > 1.0f)
			angle_scale = 1.0f;
		if (angle_scale < 0.2f)
			angle_scale = 0.2f;

		effectalpha *= angle_scale;
		if (cg_saberSolidCore.integer > 0 && effectalpha < SABER_SOLIDCORE_MIN_GLOW) // cg_saberSolidCore: glow never fades to nothing (still / pointing at the camera)
			effectalpha = SABER_SOLIDCORE_MIN_GLOW;

		angle_scale += 0.3f;

		if (angle_scale > 1.0f)
			angle_scale = 1.0f;
		if (angle_scale < 0.4f)
			angle_scale = 0.4f;
	}

	memset(&saber, 0, sizeof(refEntity_t));

	if (blade_len < length_max)
	{
		radiusmult = 0.5 + blade_len / length_max / 2;
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f * v1 + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersGlowSizeEP3.value;
	coreradius = (radius * 0.4f * v2 + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersCoreSizeEP3.value;

	ignite_len = length_max * 0.30f;
	ignite_radius = effectradius * effectradius * 1.5f;
	ignite_radius -= blade_len;
	ignite_radius *= 2.2f;

	{
		saber.renderfx = rfx;
		if (blade_len - effectradius * angle_scale / 2 > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = blade_len - saber.radius / 2;
			VectorCopy(blade_muz, saber.origin);
			VectorCopy(blade_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;

		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	{
		saber.renderfx = rfx;
		if (trail_len - effectradius * angle_scale / 2 > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = trail_len - saber.radius / 2;
			VectorCopy(trail_muz, saber.origin);
			VectorCopy(trail_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(trail_muz, trail_len, trail_dir, saber.origin);
		VectorMA(trail_muz, -1, trail_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	VectorMA(blade_muz, blade_len - 0.5, blade_dir, blade_tip);
	VectorMA(trail_muz, trail_len - 0.5, trail_dir, trail_tip);

	if (base_len > 2)
	{
		saber.renderfx = rfx;
		if (base_len - effectradius * angle_scale > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = base_len - effectradius * angle_scale;
			VectorMA(blade_muz, effectradius * angle_scale / 2, base_dir, saber.origin);
			VectorCopy(base_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, base_len, base_dir, saber.origin);
		VectorMA(blade_muz, -0.1f, base_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;
		saber.saberLength = base_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	if (end_len > 1)
	{
		{
			VectorSubtract(blade_tip, cg.refdef.vieworg, dif);
			dis_tip = VectorLength(dif);

			VectorSubtract(trail_tip, cg.refdef.vieworg, dif);
			dis_muz = VectorLength(dif);

			if (dis_tip > dis_muz)
			{
				dis_dif = dis_tip - dis_muz;
			}
			else if (dis_tip < dis_muz)
			{
				dis_dif = dis_muz - dis_tip;
			}
			else
			{
				dis_dif = 0;
			}

			if (dis_dif > end_len * 0.9)
			{
				effectalpha *= 0.3f;
			}
			else if (dis_dif > end_len * 0.8)
			{
				effectalpha *= 0.5f;
			}
			else if (dis_dif > end_len * 0.7)
			{
				effectalpha *= 0.7f;
			}
		}

		saber.renderfx = rfx;
		if (end_len - effectradius * angle_scale > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = end_len - effectradius * angle_scale;
			VectorMA(blade_tip, effectradius * angle_scale / 2, end_dir, saber.origin);
			VectorCopy(end_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_tip, end_len, end_dir, saber.origin);
		VectorMA(blade_tip, -0.1f, end_dir, saber.oldorigin);

		saber.customShader = cgs.media.sfxSaberEndShader;

		saber.reType = RT_LINE;

		if (end_len > 9)
		{
			angle_scale = 5;
		}
		else if (end_len < 3)
		{
			angle_scale = 1;
		}
		else
		{
			angle_scale = end_len / 5;
		}

		{
			angle_scale -= dis_dif / end_len * (dis_dif / end_len) * angle_scale;

			if (angle_scale < 0.8)
				angle_scale = 0.8f;
		}

		saber.radius = coreradius * angle_scale;
		saber.saberLength = end_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
	}

	//Ignition Flare
	//--------------------
	//GR - Do the flares

	if (blade_len <= ignite_len && !cg_saberNoIgniteFlare)
	{
		int i = 0;
		saber.renderfx = rfx;
		saber.radius = ignite_radius;
		VectorCopy(blade_muz, saber.origin);
		saber.reType = RT_SPRITE;
		saber.customShader = ignite;

		for (i = 0; i < 3; i++)
		{
			saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}

		if (color == SABER_RGB
			|| color == SABER_PIMP
			|| color == SABER_WHITE
			|| color == SABER_SCRIPTED)
		{
			for (i = 0; i < 3; i++)
			{
				saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}
		}
		else
		{
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
		}
		if (color == SABER_BLACK)
		{
			saber.customShader = cgs.media.blackIgniteFlare;
		}
		else
		{
			saber.customShader = ignite;
			cgi_R_AddRefEntityToScene(&saber);
		}
		saber.customShader = ignite;
		saber.radius = ignite_radius * 0.25f;
		saber.shaderRGBA[0] = 0xff;
		saber.shaderRGBA[1] = 0xff;
		saber.shaderRGBA[2] = 0xff;
		saber.shaderRGBA[3] = 0xff;
		cgi_R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			saber.customShader = cgs.media.whiteIgniteFlare;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
			cgi_R_AddRefEntityToScene(&saber);
		}
	}
}

static void CG_DoSFXSaber(vec3_t blade_muz, vec3_t blade_tip, vec3_t trail_tip, vec3_t trail_muz, float length_max,
	float radius, saber_colors_t color, int rfx, qboolean do_light)
{
	vec3_t dif = {}, mid = {}, blade_dir = {}, end_dir = {}, trail_dir = {}, base_dir = {};
	float radiusmult = 0.0f;
	float effectradius = 0.0f;
	float coreradius = 0.0f;
	float effectalpha = 0.0f;
	float angle_scale = 0.0f;
	float blade_len = 0.0f, end_len = 0.0f, trail_len = 0.0f, base_len = 0.0f, dis_tip = 0.0f, dis_muz = 0.0f, dis_dif = 0.0f;
	float v1 = 0.0f, v2 = 0.0f;
	vec3_t rgb = { 1, 1, 1 };
	float ignite_len = 0.0f, ignite_radius = 0.0f;
	qhandle_t blade = 0, glow = 0, ignite = 0;
	refEntity_t saber = {};

	VectorSubtract(blade_tip, blade_muz, blade_dir);
	VectorSubtract(trail_tip, trail_muz, trail_dir);
	blade_len = VectorLength(blade_dir);
	trail_len = VectorLength(trail_dir);
	VectorNormalize(blade_dir);
	VectorNormalize(trail_dir);

	if (blade_len < MIN_SABERBLADE_DRAW_LENGTH)
	{
		return;
	}

	VectorSubtract(trail_tip, blade_tip, end_dir);
	VectorSubtract(trail_muz, blade_muz, base_dir);
	end_len = VectorLength(end_dir);
	base_len = VectorLength(base_dir);
	VectorNormalize(end_dir);
	VectorNormalize(base_dir);

	switch (color)
	{
	case SABER_RED:
		glow = cgs.media.redSaberGlowShader;
		blade = cgs.media.sfxSaberBladeShader;
		ignite = cgs.media.redIgniteFlare;
		break;
	case SABER_ORANGE:
		glow = cgs.media.orangeSaberGlowShader;
		blade = cgs.media.sfxSaberBladeShader;
		ignite = cgs.media.orangeIgniteFlare;
		break;
	case SABER_YELLOW:
		glow = cgs.media.yellowSaberGlowShader;
		blade = cgs.media.sfxSaberBladeShader;
		ignite = cgs.media.yellowIgniteFlare;
		break;
	case SABER_GREEN:
		glow = cgs.media.greenSaberGlowShader;
		blade = cgs.media.sfxSaberBladeShader;
		ignite = cgs.media.greenIgniteFlare;
		break;
	case SABER_PURPLE:
		glow = cgs.media.purpleSaberGlowShader;
		blade = cgs.media.sfxSaberBladeShader;
		ignite = cgs.media.purpleIgniteFlare;
		break;
	case SABER_BLUE:
		glow = cgs.media.blueSaberGlowShader;
		blade = cgs.media.sfxSaberBladeShader;
		ignite = cgs.media.blueIgniteFlare;
		break;
	case SABER_LIME:
		glow = cgs.media.limeSaberGlowShader;
		blade = cgs.media.sfxSaberBladeShader;
		ignite = cgs.media.greenIgniteFlare;
		break;
	case SABER_SCRIPTED:
	case SABER_WHITE:
	case SABER_PIMP:
	case SABER_RGB:
		glow = cgs.media.rgbSaberGlowShader;
		blade = cgs.media.sfxSaberBladeShader;
		ignite = cgs.media.whiteIgniteFlare02;
		break;
	case SABER_BLACK:
		glow = cgs.media.blackSaberGlowShader;
		blade = cgs.media.blackSaberCoreShader;
		ignite = cgs.media.blackIgniteFlare;
		break;
	case SABER_CUSTOM:
		glow = cgs.media.customSaberGlowShader;
		blade = cgs.media.sfxSaberBladeShader;
		ignite = cgs.media.whiteIgniteFlare02;
		break;
	default:
		glow = cgs.media.rgbSaberGlowShader;
		blade = cgs.media.sfxSaberBladeShader;
		ignite = cgs.media.whiteIgniteFlare;
		break;
	}

	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);

	if (do_light)
	{
		CG_RGBForSaberColor(color, rgb);
		VectorScale(rgb, 0.66f, rgb);
		CG_AddSaberLight(mid, blade_len * 2.0f + randoms() * 10.0f, rgb);
	}

	//Distance Scale
	{
		float len = 0.0f;
		float glowscale = 0.5;
		VectorSubtract(mid, cg.refdef.vieworg, dif);
		len = VectorLength(dif);
		if (len > 4000)
		{
			len = 4000;
		}
		else if (len < 1)
		{
			len = 1;
		}

		v1 = (len + 400) / 400;
		v2 = (len + 4000) / 4000;

		if (end_len > 1 || base_len > 1)
		{
			if (end_len > base_len)
				glowscale = (end_len + 4) * 0.1;
			else
				glowscale = (base_len + 4) * 0.1;

			if (glowscale > 1.0)
				glowscale = 1.0;
		}
		effectalpha = glowscale;
	}

	//Angle Scale
	{
		VectorSubtract(blade_tip, cg.refdef.vieworg, dif);
		dis_tip = VectorLength(dif);

		VectorSubtract(blade_muz, cg.refdef.vieworg, dif);
		dis_muz = VectorLength(dif);

		if (dis_tip > dis_muz)
		{
			dis_dif = dis_tip - dis_muz;
		}
		else if (dis_tip < dis_muz)
		{
			dis_dif = dis_muz - dis_tip;
		}
		else
		{
			dis_dif = 0;
		}

		angle_scale = 1.2f - dis_dif / blade_len * (dis_dif / blade_len);

		if (angle_scale > 1.0f)
			angle_scale = 1.0f;
		if (angle_scale < 0.2f)
			angle_scale = 0.2f;

		effectalpha *= angle_scale;
		if (cg_saberSolidCore.integer > 0 && effectalpha < SABER_SOLIDCORE_MIN_GLOW) // cg_saberSolidCore: glow never fades to nothing (still / pointing at the camera)
			effectalpha = SABER_SOLIDCORE_MIN_GLOW;

		angle_scale += 0.3f;

		if (angle_scale > 1.0f)
			angle_scale = 1.0f;
		if (angle_scale < 0.4f)
			angle_scale = 0.4f;
	}

	memset(&saber, 0, sizeof(refEntity_t));

	if (blade_len < length_max)
	{
		radiusmult = 0.5 + blade_len / length_max / 2;
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f * v1 + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersGlowSizeSFX.value;
	coreradius = (radius * 0.4f * v2 + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersCoreSizeSFX.value;

	ignite_len = length_max * 0.30f;
	ignite_radius = effectradius * effectradius * 1.5f;
	ignite_radius -= blade_len;
	ignite_radius *= 2.2f;

	{
		saber.renderfx = rfx;
		if (blade_len - effectradius * angle_scale / 2 > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = blade_len - saber.radius / 2;
			VectorCopy(blade_muz, saber.origin);
			VectorCopy(blade_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;

		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	{
		saber.renderfx = rfx;
		if (trail_len - effectradius * angle_scale / 2 > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = trail_len - saber.radius / 2;
			VectorCopy(trail_muz, saber.origin);
			VectorCopy(trail_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(trail_muz, trail_len, trail_dir, saber.origin);
		VectorMA(trail_muz, -1, trail_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	VectorMA(blade_muz, blade_len - 0.5, blade_dir, blade_tip);
	VectorMA(trail_muz, trail_len - 0.5, trail_dir, trail_tip);

	if (base_len > 2)
	{
		saber.renderfx = rfx;
		if (base_len - effectradius * angle_scale > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = base_len - effectradius * angle_scale;
			VectorMA(blade_muz, effectradius * angle_scale / 2, base_dir, saber.origin);
			VectorCopy(base_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, base_len, base_dir, saber.origin);
		VectorMA(blade_muz, -0.1f, base_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;
		saber.saberLength = base_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	if (end_len > 1)
	{
		{
			VectorSubtract(blade_tip, cg.refdef.vieworg, dif);
			dis_tip = VectorLength(dif);

			VectorSubtract(trail_tip, cg.refdef.vieworg, dif);
			dis_muz = VectorLength(dif);

			if (dis_tip > dis_muz)
			{
				dis_dif = dis_tip - dis_muz;
			}
			else if (dis_tip < dis_muz)
			{
				dis_dif = dis_muz - dis_tip;
			}
			else
			{
				dis_dif = 0;
			}

			if (dis_dif > end_len * 0.9)
			{
				effectalpha *= 0.3f;
			}
			else if (dis_dif > end_len * 0.8)
			{
				effectalpha *= 0.5f;
			}
			else if (dis_dif > end_len * 0.7)
			{
				effectalpha *= 0.7f;
			}
		}

		saber.renderfx = rfx;
		if (end_len - effectradius * angle_scale > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = end_len - effectradius * angle_scale;
			VectorMA(blade_tip, effectradius * angle_scale / 2, end_dir, saber.origin);
			VectorCopy(end_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_tip, end_len, end_dir, saber.origin);
		VectorMA(blade_tip, -0.1f, end_dir, saber.oldorigin);

		saber.customShader = cgs.media.sfxSaberEndShader;

		saber.reType = RT_LINE;

		if (end_len > 9)
		{
			angle_scale = 5;
		}
		else if (end_len < 3)
		{
			angle_scale = 1;
		}
		else
		{
			angle_scale = end_len / 5;
		}

		{
			angle_scale -= dis_dif / end_len * (dis_dif / end_len) * angle_scale;

			if (angle_scale < 0.8)
				angle_scale = 0.8f;
		}

		saber.radius = coreradius * angle_scale;
		saber.saberLength = end_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
	}

	//Ignition Flare
	//--------------------
	//GR - Do the flares

	if (blade_len <= ignite_len && !cg_saberNoIgniteFlare)
	{
		int i = 0;
		saber.renderfx = rfx;
		saber.radius = ignite_radius;
		VectorCopy(blade_muz, saber.origin);
		saber.reType = RT_SPRITE;
		saber.customShader = ignite;

		for (i = 0; i < 3; i++)
		{
			saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}

		if (color == SABER_RGB
			|| color == SABER_PIMP
			|| color == SABER_WHITE
			|| color == SABER_SCRIPTED)
		{
			for (i = 0; i < 3; i++)
			{
				saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}
		}
		else
		{
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
		}
		if (color == SABER_BLACK)
		{
			saber.customShader = cgs.media.blackIgniteFlare;
		}
		else
		{
			saber.customShader = ignite;
			cgi_R_AddRefEntityToScene(&saber);
		}
		saber.customShader = ignite;
		saber.radius = ignite_radius * 0.25f;
		saber.shaderRGBA[0] = 0xff;
		saber.shaderRGBA[1] = 0xff;
		saber.shaderRGBA[2] = 0xff;
		saber.shaderRGBA[3] = 0xff;
		cgi_R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			saber.customShader = cgs.media.whiteIgniteFlare;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
			cgi_R_AddRefEntityToScene(&saber);
		}
	}
}

static void CG_DoOTSaber(vec3_t blade_muz, vec3_t blade_tip, vec3_t trail_tip, vec3_t trail_muz, float length_max,
	float radius,
	saber_colors_t color, int rfx, qboolean do_light)
{
	vec3_t dif = {}, mid = {}, blade_dir = {}, end_dir = {}, trail_dir = {}, base_dir = {};
	float radiusmult = 0.0f;
	float effectradius = 0.0f;
	float coreradius = 0.0f;
	float effectalpha = 0.0f;
	float angle_scale = 0.0f;
	float blade_len = 0.0f, end_len = 0.0f, trail_len = 0.0f, base_len = 0.0f, dis_tip = 0.0f, dis_muz = 0.0f, dis_dif = 0.0f;
	float v1 = 0.0f, v2 = 0.0f;
	vec3_t rgb = { 1, 1, 1 };
	int i = 0;
	qhandle_t blade = 0, glow = 0, ignite = 0;
	float dist = 0.0f;
	int count = 0;
	float ignite_len = 0.0f, ignite_radius = 0.0f;

	refEntity_t saber = {};

	VectorSubtract(blade_tip, blade_muz, blade_dir);
	VectorSubtract(trail_tip, trail_muz, trail_dir);
	blade_len = VectorLength(blade_dir);
	trail_len = VectorLength(trail_dir);
	VectorNormalize(blade_dir);
	VectorNormalize(trail_dir);

	if (blade_len < MIN_SABERBLADE_DRAW_LENGTH)
	{
		return;
	}

	VectorSubtract(trail_tip, blade_tip, end_dir);
	VectorSubtract(trail_muz, blade_muz, base_dir);
	end_len = VectorLength(end_dir);
	base_len = VectorLength(base_dir);
	VectorNormalize(end_dir);
	VectorNormalize(base_dir);

	switch (color)
	{
	case SABER_RED:
		glow = cgs.media.redOTGlowShader;
		blade = cgs.media.otSaberCoreShader;
		ignite = cgs.media.redIgniteFlare;
		break;
	case SABER_ORANGE:
		glow = cgs.media.orangeOTGlowShader;
		blade = cgs.media.otSaberCoreShader;
		ignite = cgs.media.orangeIgniteFlare;
		break;
	case SABER_YELLOW:
		glow = cgs.media.yellowOTGlowShader;
		blade = cgs.media.otSaberCoreShader;
		ignite = cgs.media.yellowIgniteFlare;
		break;
	case SABER_GREEN:
		glow = cgs.media.greenOTGlowShader;
		blade = cgs.media.otSaberCoreShader;
		ignite = cgs.media.greenIgniteFlare;
		break;
	case SABER_PURPLE:
		glow = cgs.media.purpleOTGlowShader;
		blade = cgs.media.otSaberCoreShader;
		ignite = cgs.media.purpleIgniteFlare;
		break;
	case SABER_BLUE:
		glow = cgs.media.blueOTGlowShader;
		blade = cgs.media.otSaberCoreShader;
		ignite = cgs.media.blueIgniteFlare;
		break;
	case SABER_LIME:
		glow = cgs.media.limeSaberGlowShader;
		blade = cgs.media.otSaberCoreShader;
		ignite = cgs.media.greenIgniteFlare;
		break;
	case SABER_SCRIPTED:
	case SABER_WHITE:
	case SABER_PIMP:
	case SABER_RGB:
		glow = cgs.media.rgbSaberGlowShader;
		blade = cgs.media.otSaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare02;
		break;
	case SABER_BLACK:
		glow = cgs.media.blackSaberGlowShader;
		blade = cgs.media.blackSaberCoreShader;
		ignite = cgs.media.blackIgniteFlare;
		break;
	case SABER_CUSTOM:
		glow = cgs.media.customSaberGlowShader;
		blade = cgs.media.otSaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare02;
		break;
	default:
		glow = cgs.media.rgbSaberGlowShader;
		blade = cgs.media.otSaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare;
		break;
	}

	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);

	if (do_light)
	{
		CG_RGBForSaberColor(color, rgb);
		VectorScale(rgb, 0.66f, rgb);
		CG_AddSaberLight(mid, blade_len * 2.0f + randoms() * 10.0f, rgb);
	}

	//Distance Scale
	{
		float len = 0.0f;
		float glowscale = 0.5;
		VectorSubtract(mid, cg.refdef.vieworg, dif);
		len = VectorLength(dif);
		if (len > 4000)
		{
			len = 4000;
		}
		else if (len < 1)
		{
			len = 1;
		}

		v1 = (len + 400) / 400;
		v2 = (len + 4000) / 4000;

		if (end_len > 1 || base_len > 1)
		{
			if (end_len > base_len)
				glowscale = (end_len + 4) * 0.1;
			else
				glowscale = (base_len + 4) * 0.1;

			if (glowscale > 1.0)
				glowscale = 1.0;
		}
		effectalpha = glowscale;
	}

	//Angle Scale
	{
		VectorSubtract(blade_tip, cg.refdef.vieworg, dif);
		dis_tip = VectorLength(dif);

		VectorSubtract(blade_muz, cg.refdef.vieworg, dif);
		dis_muz = VectorLength(dif);

		if (dis_tip > dis_muz)
		{
			dis_dif = dis_tip - dis_muz;
		}
		else if (dis_tip < dis_muz)
		{
			dis_dif = dis_muz - dis_tip;
		}
		else
		{
			dis_dif = 0;
		}

		angle_scale = 1.2f - dis_dif / blade_len * (dis_dif / blade_len);

		if (angle_scale > 1.0f)
			angle_scale = 1.0f;
		if (angle_scale < 0.2f)
			angle_scale = 0.2f;

		effectalpha *= angle_scale;
		if (cg_saberSolidCore.integer > 0 && effectalpha < SABER_SOLIDCORE_MIN_GLOW) // cg_saberSolidCore: glow never fades to nothing (still / pointing at the camera)
			effectalpha = SABER_SOLIDCORE_MIN_GLOW;

		angle_scale += 0.3f;

		if (angle_scale > 1.0f)
			angle_scale = 1.0f;
		if (angle_scale < 0.4f)
			angle_scale = 0.4f;
	}

	memset(&saber, 0, sizeof(refEntity_t));

	if (blade_len < length_max)
	{
		radiusmult = 0.5 + blade_len / length_max / 2;
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f * v1 + flrand(0.3f, 1.8f)) * radiusmult * cg_SFXSabersGlowSizeOT.value;
	coreradius = (radius * 0.4f * v2 + flrand(0.1f, 1.0f)) * radiusmult * cg_SFXSabersCoreSizeOT.value;

	ignite_len = length_max * 0.30f;
	ignite_radius = effectradius * effectradius * 1.5f;
	ignite_radius -= blade_len;
	ignite_radius *= 2.2f;

	coreradius *= 0.5f;

	//Main Blade
	//--------------------
	{
		saber.radius = effectradius * angle_scale;

		dist = saber.radius / 4.0f;

		count = static_cast<int>(blade_len / dist);

		saber.renderfx = rfx;

		VectorCopy(blade_muz, saber.origin);
		saber.reType = RT_SPRITE;
		saber.customShader = glow;
		saber.shaderRGBA[0] = 0xff * effectalpha;
		saber.shaderRGBA[1] = 0xff * effectalpha;
		saber.shaderRGBA[2] = 0xff * effectalpha;
		saber.shaderRGBA[3] = 0xff * effectalpha;

		if (color >= SABER_RGB)
		{
			saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
			saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
			saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
		}
		cgi_R_AddRefEntityToScene(&saber);

		for (i = 0; i < count; i++)
		{
			VectorMA(saber.origin, dist, blade_dir, saber.origin);
			effectradius = (radius * 1.6f * v1 + flrand(0.3f, 1.8f)/* * 0.1f*/) * radiusmult;
			saber.radius = effectradius * angle_scale;
			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;
		saber.radius = coreradius;
		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	//Trail Edge
	//--------------------
	//GR - Adding this condition cuz when you look side to side quickly it looks a little funny
	if (end_len > 1)
	{
		saber.radius = effectradius * angle_scale;

		dist = saber.radius / 4.0f;

		count = static_cast<int>(trail_len / dist);

		saber.renderfx = rfx;

		VectorCopy(trail_muz, saber.origin);
		saber.reType = RT_SPRITE;
		saber.customShader = glow;
		saber.shaderRGBA[0] = 0xff * effectalpha;
		saber.shaderRGBA[1] = 0xff * effectalpha;
		saber.shaderRGBA[2] = 0xff * effectalpha;
		saber.shaderRGBA[3] = 0xff * effectalpha;

		if (color >= SABER_RGB)
		{
			saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
			saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
			saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
		}
		cgi_R_AddRefEntityToScene(&saber);

		for (i = 0; i < count; i++)
		{
			VectorMA(saber.origin, dist, trail_dir, saber.origin);
			effectradius = (radius * 1.6f * v1 + flrand(0.3f, 1.8f)/* * 0.1f*/) * radiusmult;
			saber.radius = effectradius * angle_scale;
			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(trail_muz, trail_len, trail_dir, saber.origin);
		VectorMA(trail_muz, -1, trail_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;
		saber.radius = coreradius;
		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	VectorMA(blade_muz, blade_len - 0.5, blade_dir, blade_tip);
	VectorMA(trail_muz, trail_len - 0.5, trail_dir, trail_tip);

	//Fan Base
	//--------------------
	if (end_len > 1)
	{
		saber.radius = effectradius * angle_scale;

		dist = saber.radius / 4.0f;

		count = static_cast<int>(base_len / dist);

		saber.renderfx = rfx;

		VectorCopy(blade_muz, saber.origin);
		saber.reType = RT_SPRITE;
		saber.customShader = glow;
		saber.shaderRGBA[0] = 0xff * effectalpha;
		saber.shaderRGBA[1] = 0xff * effectalpha;
		saber.shaderRGBA[2] = 0xff * effectalpha;
		saber.shaderRGBA[3] = 0xff * effectalpha;

		if (color >= SABER_RGB)
		{
			saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
			saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
			saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
		}
		cgi_R_AddRefEntityToScene(&saber);

		for (i = 0; i < count; i++)
		{
			VectorMA(saber.origin, dist, base_dir, saber.origin);
			effectradius = (radius * 1.6f * v1 + flrand(0.3f, 1.8f)) * radiusmult;
			saber.radius = effectradius * angle_scale;
			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(trail_muz, trail_len, trail_dir, saber.origin);
		VectorMA(trail_muz, -1, trail_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;
		saber.radius = coreradius;
		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	//Fan Top
	//--------------------
	if (end_len > 1)
	{
		{
			VectorSubtract(blade_tip, cg.refdef.vieworg, dif);
			dis_tip = VectorLength(dif);

			VectorSubtract(trail_tip, cg.refdef.vieworg, dif);
			dis_muz = VectorLength(dif);

			if (dis_tip > dis_muz)
			{
				dis_dif = dis_tip - dis_muz;
			}
			else if (dis_tip < dis_muz)
			{
				dis_dif = dis_muz - dis_tip;
			}
			else
			{
				dis_dif = 0;
			}

			if (dis_dif > end_len * 0.9)
			{
				effectalpha *= 0.3f;
			}
			else if (dis_dif > end_len * 0.8)
			{
				effectalpha *= 0.5;
			}
			else if (dis_dif > end_len * 0.7)
			{
				effectalpha *= 0.7f;
			}
		}

		saber.renderfx = rfx;
		if (end_len - effectradius * angle_scale > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = end_len - effectradius * angle_scale;
			VectorMA(blade_tip, effectradius * angle_scale / 2, end_dir, saber.origin);
			VectorCopy(end_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}
			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_tip, end_len, end_dir, saber.origin);
		VectorMA(blade_tip, -0.1f, end_dir, saber.oldorigin);

		saber.customShader = cgs.media.sfxSaberEndShader;
		saber.reType = RT_LINE;

		if (end_len > 9)
		{
			angle_scale = 5;
		}
		else if (end_len < 3)
		{
			angle_scale = 1;
		}
		else
		{
			angle_scale = end_len / 5;
		}

		{
			angle_scale -= dis_dif / end_len * (dis_dif / end_len) * angle_scale;

			if (angle_scale < 0.8)
				angle_scale = 0.8f;
		}

		saber.radius = coreradius * angle_scale;
		saber.saberLength = end_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
	}

	//Ignition Flare
	//--------------------
	//GR - Do the flares

	if (blade_len <= ignite_len && !cg_saberNoIgniteFlare)
	{
		saber.renderfx = rfx;
		saber.radius = ignite_radius;
		VectorCopy(blade_muz, saber.origin);
		saber.reType = RT_SPRITE;
		saber.customShader = ignite;

		for (i = 0; i < 3; i++)
		{
			saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}

		if (color == SABER_RGB
			|| color == SABER_PIMP
			|| color == SABER_WHITE
			|| color == SABER_SCRIPTED)
		{
			for (i = 0; i < 3; i++)
			{
				saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}
		}
		else
		{
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
		}
		if (color == SABER_BLACK)
		{
			saber.customShader = cgs.media.blackIgniteFlare;
		}
		else
		{
			saber.customShader = ignite;
			cgi_R_AddRefEntityToScene(&saber);
		}
		saber.customShader = ignite;
		saber.radius = ignite_radius * 0.25f;
		saber.shaderRGBA[0] = 0xff;
		saber.shaderRGBA[1] = 0xff;
		saber.shaderRGBA[2] = 0xff;
		saber.shaderRGBA[3] = 0xff;
		cgi_R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			saber.customShader = cgs.media.whiteIgniteFlare;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
			cgi_R_AddRefEntityToScene(&saber);
		}
	}
}

static void CG_DoCustomSaber(vec3_t blade_muz, vec3_t blade_tip, vec3_t trail_tip, vec3_t trail_muz, float length_max,
	float radius, saber_colors_t color, int rfx, qboolean do_light)
{
	vec3_t dif = {}, mid = {}, blade_dir = {}, end_dir = {}, trail_dir = {}, base_dir = {};
	float radiusmult = 0.0f;
	float effectradius = 0.0f;
	float coreradius = 0.0f;
	float effectalpha = 0.0f;
	float angle_scale = 0.0f;
	float blade_len = 0.0f, end_len = 0.0f, trail_len = 0.0f, base_len = 0.0f, dis_tip = 0.0f, dis_muz = 0.0f, dis_dif = 0.0f;
	float v1 = 0.0f, v2 = 0.0f;
	vec3_t rgb = { 1, 1, 1 };
	float ignite_len = 0.0f, ignite_radius = 0.0f;
	qhandle_t blade = 0, glow = 0, ignite = 0;
	refEntity_t saber = {};

	VectorSubtract(blade_tip, blade_muz, blade_dir);
	VectorSubtract(trail_tip, trail_muz, trail_dir);
	blade_len = VectorLength(blade_dir);
	trail_len = VectorLength(trail_dir);
	VectorNormalize(blade_dir);
	VectorNormalize(trail_dir);

	if (blade_len < MIN_SABERBLADE_DRAW_LENGTH)
	{
		return;
	}

	VectorSubtract(trail_tip, blade_tip, end_dir);
	VectorSubtract(trail_muz, blade_muz, base_dir);
	end_len = VectorLength(end_dir);
	base_len = VectorLength(base_dir);
	VectorNormalize(end_dir);
	VectorNormalize(base_dir);

	switch (color)
	{
	case SABER_RED:
		glow = cgs.media.redSaberGlowShader;
		blade = cgs.media.ep3SaberCoreShader;
		ignite = cgs.media.redIgniteFlare;
		break;
	case SABER_ORANGE:
		glow = cgs.media.orangeSaberGlowShader;
		blade = cgs.media.ep3SaberCoreShader;
		ignite = cgs.media.orangeIgniteFlare;
		break;
	case SABER_YELLOW:
		glow = cgs.media.yellowSaberGlowShader;
		blade = cgs.media.ep3SaberCoreShader;
		ignite = cgs.media.yellowIgniteFlare;
		break;
	case SABER_GREEN:
		glow = cgs.media.greenSaberGlowShader;
		blade = cgs.media.ep3SaberCoreShader;
		ignite = cgs.media.greenIgniteFlare;
		break;
	case SABER_PURPLE:
		glow = cgs.media.purpleSaberGlowShader;
		blade = cgs.media.ep3SaberCoreShader;
		ignite = cgs.media.purpleIgniteFlare;
		break;
	case SABER_BLUE:
		glow = cgs.media.blueSaberGlowShader;
		blade = cgs.media.ep3SaberCoreShader;
		ignite = cgs.media.blueIgniteFlare;
		break;
	case SABER_LIME:
		glow = cgs.media.limeSaberGlowShader;
		blade = cgs.media.ep3SaberCoreShader;
		ignite = cgs.media.greenIgniteFlare;
		break;
	case SABER_SCRIPTED:
	case SABER_WHITE:
	case SABER_PIMP:
	case SABER_RGB:
		glow = cgs.media.rgbSaberGlowShader;
		blade = cgs.media.ep3SaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare02;
		break;
	case SABER_BLACK:
		glow = cgs.media.blackSaberGlowShader;
		blade = cgs.media.blackSaberCoreShader;
		ignite = cgs.media.blackIgniteFlare;
		break;
	case SABER_CUSTOM:
		glow = cgs.media.customSaberGlowShader;
		blade = cgs.media.ep3SaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare02;
		break;
	default:
		glow = cgs.media.rgbSaberGlowShader;
		blade = cgs.media.ep3SaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare;
		break;
	}

	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);

	if (do_light)
	{
		CG_RGBForSaberColor(color, rgb);
		VectorScale(rgb, 0.66f, rgb);
		CG_AddSaberLight(mid, blade_len * 2.0f + randoms() * 10.0f, rgb);
	}

	//Distance Scale
	{
		float len = 0.0f;
		float glowscale = 0.5;
		VectorSubtract(mid, cg.refdef.vieworg, dif);
		len = VectorLength(dif);
		if (len > 4000)
		{
			len = 4000;
		}
		else if (len < 1)
		{
			len = 1;
		}

		v1 = (len + 400) / 400;
		v2 = (len + 4000) / 4000;

		if (end_len > 1 || base_len > 1)
		{
			if (end_len > base_len)
				glowscale = (end_len + 4) * 0.1;
			else
				glowscale = (base_len + 4) * 0.1;

			if (glowscale > 1.0)
				glowscale = 1.0;
		}
		effectalpha = glowscale;
	}

	//Angle Scale
	{
		VectorSubtract(blade_tip, cg.refdef.vieworg, dif);
		dis_tip = VectorLength(dif);

		VectorSubtract(blade_muz, cg.refdef.vieworg, dif);
		dis_muz = VectorLength(dif);

		if (dis_tip > dis_muz)
		{
			dis_dif = dis_tip - dis_muz;
		}
		else if (dis_tip < dis_muz)
		{
			dis_dif = dis_muz - dis_tip;
		}
		else
		{
			dis_dif = 0;
		}

		angle_scale = 1.2f - dis_dif / blade_len * (dis_dif / blade_len);

		if (angle_scale > 1.0f)
			angle_scale = 1.0f;
		if (angle_scale < 0.2f)
			angle_scale = 0.2f;

		effectalpha *= angle_scale;
		if (cg_saberSolidCore.integer > 0 && effectalpha < SABER_SOLIDCORE_MIN_GLOW) // cg_saberSolidCore: glow never fades to nothing (still / pointing at the camera)
			effectalpha = SABER_SOLIDCORE_MIN_GLOW;

		angle_scale += 0.3f;

		if (angle_scale > 1.0)
			angle_scale = 1.0f;
		if (angle_scale < 0.4)
			angle_scale = 0.4f;
	}

	memset(&saber, 0, sizeof(refEntity_t));

	if (blade_len < length_max)
	{
		radiusmult = 0.5 + blade_len / length_max / 2;
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f * v1 + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersGlowSizeCSM.value;
	coreradius = (radius * 0.4f * v2 + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersCoreSizeCSM.value;

	ignite_len = length_max * 0.30f;
	ignite_radius = effectradius * effectradius * 1.5f;
	ignite_radius -= blade_len;
	ignite_radius *= 2.2f;

	{
		saber.renderfx = rfx;
		if (blade_len - effectradius * angle_scale / 2 > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = blade_len - saber.radius / 2;
			VectorCopy(blade_muz, saber.origin);
			VectorCopy(blade_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;

		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	{
		saber.renderfx = rfx;
		if (trail_len - effectradius * angle_scale / 2 > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = trail_len - saber.radius / 2;
			VectorCopy(trail_muz, saber.origin);
			VectorCopy(trail_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(trail_muz, trail_len, trail_dir, saber.origin);
		VectorMA(trail_muz, -1, trail_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	VectorMA(blade_muz, blade_len - 0.5, blade_dir, blade_tip);
	VectorMA(trail_muz, trail_len - 0.5, trail_dir, trail_tip);

	if (base_len > 2)
	{
		saber.renderfx = rfx;
		if (base_len - effectradius * angle_scale > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = base_len - effectradius * angle_scale;
			VectorMA(blade_muz, effectradius * angle_scale / 2, base_dir, saber.origin);
			VectorCopy(base_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, base_len, base_dir, saber.origin);
		VectorMA(blade_muz, -0.1f, base_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;
		saber.saberLength = base_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);
	}

	if (end_len > 1)
	{
		{
			VectorSubtract(blade_tip, cg.refdef.vieworg, dif);
			dis_tip = VectorLength(dif);

			VectorSubtract(trail_tip, cg.refdef.vieworg, dif);
			dis_muz = VectorLength(dif);

			if (dis_tip > dis_muz)
			{
				dis_dif = dis_tip - dis_muz;
			}
			else if (dis_tip < dis_muz)
			{
				dis_dif = dis_muz - dis_tip;
			}
			else
			{
				dis_dif = 0;
			}

			if (dis_dif > end_len * 0.9)
			{
				effectalpha *= 0.3f;
			}
			else if (dis_dif > end_len * 0.8)
			{
				effectalpha *= 0.5f;
			}
			else if (dis_dif > end_len * 0.7)
			{
				effectalpha *= 0.7f;
			}
		}

		saber.renderfx = rfx;
		if (end_len - effectradius * angle_scale > 0)
		{
			saber.radius = effectradius * angle_scale;
			saber.saberLength = end_len - effectradius * angle_scale;
			VectorMA(blade_tip, effectradius * angle_scale / 2, end_dir, saber.origin);
			VectorCopy(end_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				saber.shaderRGBA[0] = (color & 0xff) * effectalpha;
				saber.shaderRGBA[1] = (color >> 8 & 0xff) * effectalpha;
				saber.shaderRGBA[2] = (color >> 16 & 0xff) * effectalpha;
			}

			cgi_R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_tip, end_len, end_dir, saber.origin);
		VectorMA(blade_tip, -0.1f, end_dir, saber.oldorigin);

		saber.customShader = cgs.media.sfxSaberEndShader;

		saber.reType = RT_LINE;

		if (end_len > 9)
		{
			angle_scale = 5;
		}
		else if (end_len < 3)
		{
			angle_scale = 1;
		}
		else
		{
			angle_scale = end_len / 5;
		}

		{
			angle_scale -= dis_dif / end_len * (dis_dif / end_len) * angle_scale;

			if (angle_scale < 0.8)
				angle_scale = 0.8f;
		}

		saber.radius = coreradius * angle_scale;
		saber.saberLength = end_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

		cgi_R_AddRefEntityToScene(&saber);
	}

	//Ignition Flare
	//--------------------
	//GR - Do the flares

	if (blade_len <= ignite_len && !cg_saberNoIgniteFlare)
	{
		int i = 0;
		saber.renderfx = rfx;
		saber.radius = ignite_radius;
		VectorCopy(blade_muz, saber.origin);
		saber.reType = RT_SPRITE;
		saber.customShader = ignite;

		for (i = 0; i < 3; i++)
		{
			saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}

		if (color == SABER_RGB
			|| color == SABER_PIMP
			|| color == SABER_WHITE
			|| color == SABER_SCRIPTED)
		{
			for (i = 0; i < 3; i++)
			{
				saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}
		}
		else
		{
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
		}
		if (color == SABER_BLACK)
		{
			saber.customShader = cgs.media.blackIgniteFlare;
		}
		else
		{
			saber.customShader = ignite;
			cgi_R_AddRefEntityToScene(&saber);
		}
		saber.customShader = ignite;
		saber.radius = ignite_radius * 0.25f;
		saber.shaderRGBA[0] = 0xff;
		saber.shaderRGBA[1] = 0xff;
		saber.shaderRGBA[2] = 0xff;
		saber.shaderRGBA[3] = 0xff;
		cgi_R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			saber.customShader = cgs.media.whiteIgniteFlare;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
			cgi_R_AddRefEntityToScene(&saber);
		}
	}
}

static void CG_DoCloakedSaber(vec3_t origin, vec3_t dir, float length, float length_max, float radius,
	saber_colors_t color, int rfx, qboolean do_light)
{
	vec3_t dif = {}, mid = {}, blade_dir = {}, trail_tip{}, trail_muz{}, trail_dir = {}, end_dir = {}, base_dir = {};
	qhandle_t blade = 0, glow = 0, ignite = 0;
	refEntity_t saber = {};
	float radiusmult = 0.0f;
	float effectradius = 0.0f;
	float coreradius = 0.0f;
	float effectalpha = 0.0f;
	float blade_len = 0.0f, end_len = 0.0f, base_len = 0.0f, trail_len = 0.0f;
	vec3_t rgb = { 1, 1, 1 };
	float v1 = 0.0f, v2 = 0.0f;
	float ignite_len = 0.0f, ignite_radius = 0.0f;

	float radius_range = radius * 0.075f;
	float radius_start = radius - radius_range;

	VectorSubtract(dir, origin, blade_dir);
	VectorSubtract(trail_tip, trail_muz, trail_dir);
	blade_len = VectorLength(blade_dir);
	trail_len = VectorLength(trail_dir);
	VectorNormalize(blade_dir);
	VectorNormalize(trail_dir);

	if (length < MIN_SABERBLADE_DRAW_LENGTH)
	{
		// if the thing is so short, just forget even adding me.
		return;
	}

	VectorSubtract(trail_tip, dir, end_dir);
	VectorSubtract(trail_muz, origin, base_dir);
	end_len = VectorLength(end_dir);
	base_len = VectorLength(base_dir);
	VectorNormalize(end_dir);
	VectorNormalize(base_dir);

	// Find the midpoint of the saber for lighting purposes
	VectorMA(origin, length * 0.5f, dir, mid);

	switch (color)
	{
	case SABER_RED:
		glow = cgs.media.cloakedShader;
		blade = cgs.media.cloakedShader;
		ignite = cgs.media.cloakedShader;
		break;
	case SABER_ORANGE:
		glow = cgs.media.cloakedShader;
		blade = cgs.media.cloakedShader;
		ignite = cgs.media.cloakedShader;
		break;
	case SABER_YELLOW:
		glow = cgs.media.cloakedShader;
		blade = cgs.media.cloakedShader;
		ignite = cgs.media.cloakedShader;
		break;
	case SABER_GREEN:
		glow = cgs.media.cloakedShader;
		blade = cgs.media.cloakedShader;
		ignite = cgs.media.cloakedShader;
		break;
	case SABER_BLUE:
		glow = cgs.media.cloakedShader;
		blade = cgs.media.cloakedShader;
		ignite = cgs.media.cloakedShader;
		break;
	case SABER_PURPLE:
		glow = cgs.media.cloakedShader;
		blade = cgs.media.cloakedShader;
		ignite = cgs.media.cloakedShader;
		break;
	case SABER_LIME:
		glow = cgs.media.cloakedShader;
		blade = cgs.media.cloakedShader;
		ignite = cgs.media.cloakedShader;
		break;
	case SABER_SCRIPTED:
	case SABER_WHITE:
	case SABER_PIMP:
	case SABER_RGB:
		glow = cgs.media.cloakedShader;
		blade = cgs.media.cloakedShader;
		ignite = cgs.media.cloakedShader;
		break;
	case SABER_BLACK:
		glow = cgs.media.cloakedShader;
		blade = cgs.media.cloakedShader;
		ignite = cgs.media.cloakedShader;
		break;
	case SABER_CUSTOM:
		glow = cgs.media.cloakedShader;
		blade = cgs.media.cloakedShader;
		ignite = cgs.media.cloakedShader;
		break;
	default:
		glow = cgs.media.cloakedShader;
		blade = cgs.media.cloakedShader;
		ignite = cgs.media.cloakedShader;
		break;
	}

	// always add a light because sabers cast a nice glow before they slice you in half!!  or something...
	if (do_light)
	{
		CG_RGBForSaberColor(color, rgb);
		CG_AddSaberLight(mid, length * 1.4f + randoms() * 3.0f, rgb);
	}

	//Distance Scale
	{
		float glowscale = 0.5;
		float len = 0.0f;
		VectorSubtract(mid, cg.refdef.vieworg, dif);
		len = VectorLength(dif);
		if (len > 4000)
		{
			len = 4000;
		}
		else if (len < 1)
		{
			len = 1;
		}

		v1 = (len + 400) / 400;
		v2 = (len + 4000) / 4000;

		if (end_len > 1 || base_len > 1)
		{
			if (end_len > base_len)
				glowscale = (end_len + 4) * 0.1;
			else
				glowscale = (base_len + 4) * 0.1;

			if (glowscale > 1.0)
				glowscale = 1.0;
		}
		effectalpha = glowscale;
	}

	//Angle Scale
	{
		float dis_dif = 0.0f;
		float dis_muz = 0.0f;
		float angle_scale = 0.0f;
		float dis_tip = 0.0f;
		VectorSubtract(dir, cg.refdef.vieworg, dif);
		dis_tip = VectorLength(dif);

		VectorSubtract(origin, cg.refdef.vieworg, dif);
		dis_muz = VectorLength(dif);

		if (dis_tip > dis_muz)
		{
			dis_dif = dis_tip - dis_muz;
		}
		else if (dis_tip < dis_muz)
		{
			dis_dif = dis_muz - dis_tip;
		}
		else
		{
			dis_dif = 0;
		}

		angle_scale = 1.2f - dis_dif / blade_len * (dis_dif / blade_len);

		if (angle_scale > 1.0f)
			angle_scale = 1.0f;
		if (angle_scale < 0.2f)
			angle_scale = 0.2f;

		effectalpha *= angle_scale;
		if (cg_saberSolidCore.integer > 0 && effectalpha < SABER_SOLIDCORE_MIN_GLOW) // cg_saberSolidCore: glow never fades to nothing (still / pointing at the camera)
			effectalpha = SABER_SOLIDCORE_MIN_GLOW;

		angle_scale += 0.3f;

		if (angle_scale > 1.0)
			angle_scale = 1.0f;
		if (angle_scale < 0.4)
			angle_scale = 0.4f;
	}

	memset(&saber, 0, sizeof(refEntity_t));

	// Saber glow is it's own ref type because it uses a ton of sprites, otherwise it would eat up too many
	//	refEnts to do each glow blob individually
	saber.saberLength = length;

	// Jeff, I did this because I foolishly wished to have a bright halo as the saber is unleashed.
	// It's not quite what I'd hoped tho.  If you have any ideas, go for it!  --Pat
	if (length < length_max)
	{
		radiusmult = 1.0 + 2.0 / length; // Note this creates a curve, and length cannot be < 0.5.
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f * v1 + crandoms() * 0.1f) * radiusmult;
	coreradius = (radius * 0.4f * v2 + crandoms() * 0.1f) * radiusmult;

	ignite_len = length_max * 0.30f;
	ignite_radius = effectradius * effectradius * 1.5f;
	ignite_radius -= length;
	ignite_radius *= 2.2f;

	saber.radius = (radius_start + crandoms() * radius_range) * radiusmult;

	VectorCopy(origin, saber.origin);
	VectorCopy(dir, saber.axis[0]);
	saber.reType = RT_SABER_GLOW;
	saber.customShader = glow;
	saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
	saber.renderfx = rfx;

	if (color >= SABER_RGB)
	{
		saber.shaderRGBA[0] = color & 0xff;
		saber.shaderRGBA[1] = color >> 8 & 0xff;
		saber.shaderRGBA[2] = color >> 16 & 0xff;
	}

	cgi_R_AddRefEntityToScene(&saber);

	// Do the hot core
	VectorMA(origin, length, dir, saber.origin);
	VectorMA(origin, -1, dir, saber.oldorigin);
	saber.customShader = blade;
	saber.reType = RT_LINE;
	radius_start = radius / 3.0f;
	saber.radius = (radius_start + crandoms() * radius_range) * radiusmult;

	cgi_R_AddRefEntityToScene(&saber);

	//Ignition Flare
	//--------------------
	//GR - Do the flares

	if (length <= ignite_len && !cg_saberNoIgniteFlare)
	{
		int i = 0;
		saber.renderfx = rfx;
		saber.radius = ignite_radius;
		VectorCopy(origin, saber.origin);
		saber.reType = RT_SPRITE;
		saber.customShader = ignite;

		for (i = 0; i < 3; i++)
		{
			saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			for (i = 0; i < 3; i++)
			{
				saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}
		}
		else
		{
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
		}
		if (color == SABER_BLACK)
		{
			saber.customShader = cgs.media.blackIgniteFlare;
		}
		else
		{
			saber.customShader = ignite;
			cgi_R_AddRefEntityToScene(&saber);
		}
		saber.customShader = ignite;
		saber.radius = ignite_radius * 0.25f;
		saber.shaderRGBA[0] = 0xff;
		saber.shaderRGBA[1] = 0xff;
		saber.shaderRGBA[2] = 0xff;
		saber.shaderRGBA[3] = 0xff;
		cgi_R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			saber.customShader = cgs.media.whiteIgniteFlare;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
			cgi_R_AddRefEntityToScene(&saber);
		}
	}
}

static void CG_DoSaber(vec3_t origin, vec3_t dir, float length, float length_max, float radius, saber_colors_t color,
	int rfx, qboolean do_light)
{
	vec3_t mid = {}, dif = {};
	qhandle_t blade = 0, glow = 0;
	refEntity_t saber = {};
	float radiusmult = 0.0f;
	float effectradius = 0.0f, coreradius = 0.0f;
	float v1 = 0.0f, v2 = 0.0f;
	qhandle_t ignite = 0;
	float ignite_len = 0.0f, ignite_radius = 0.0f;
	vec3_t rgb = { 1, 1, 1 };

	if (length < MIN_SABERBLADE_DRAW_LENGTH)
	{
		// if the thing is so short, just forget even adding me.
		return;
	}

	// Find the midpoint of the saber for lighting purposes
	VectorMA(origin, length * 0.5f, dir, mid);

	switch (color)
	{
	case SABER_RED:
		glow = cgs.media.redSaberGlowShader;
		blade = cgs.media.redSaberCoreShader;
		ignite = cgs.media.redIgniteFlare;
		break;
	case SABER_ORANGE:
		glow = cgs.media.orangeSaberGlowShader;
		blade = cgs.media.orangeSaberCoreShader;
		ignite = cgs.media.orangeIgniteFlare;
		break;
	case SABER_YELLOW:
		glow = cgs.media.yellowSaberGlowShader;
		blade = cgs.media.yellowSaberCoreShader;
		ignite = cgs.media.yellowIgniteFlare;
		break;
	case SABER_GREEN:
		glow = cgs.media.greenSaberGlowShader;
		blade = cgs.media.greenSaberCoreShader;
		ignite = cgs.media.greenIgniteFlare;
		break;
	case SABER_BLUE:
		glow = cgs.media.blueSaberGlowShader;
		blade = cgs.media.blueSaberCoreShader;
		ignite = cgs.media.blueIgniteFlare;
		break;
	case SABER_PURPLE:
		glow = cgs.media.purpleSaberGlowShader;
		blade = cgs.media.purpleSaberCoreShader;
		ignite = cgs.media.purpleIgniteFlare;
		break;
	case SABER_LIME:
		glow = cgs.media.limeSaberGlowShader;
		blade = cgs.media.limeSaberCoreShader;
		ignite = cgs.media.greenIgniteFlare;
		break;
	case SABER_SCRIPTED:
	case SABER_WHITE:
	case SABER_PIMP:
	case SABER_RGB:
		glow = cgs.media.rgbSaberGlowShader;
		blade = cgs.media.rgbSaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare02;
		break;
	case SABER_BLACK:
		glow = cgs.media.blackSaberGlowShader;
		blade = cgs.media.blackSaberCoreShader;
		ignite = cgs.media.blackIgniteFlare;
		break;
	case SABER_CUSTOM:
		glow = cgs.media.customSaberGlowShader;
		blade = cgs.media.customSaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare02;
		break;
	default:
		glow = cgs.media.rgbSaberGlowShader;
		blade = cgs.media.rgbSaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare;
		break;
	}

	if (do_light)
	{
		CG_RGBForSaberColor(color, rgb);
		CG_AddSaberLight(mid, length * 1.4f + Q_flrand(0.0f, 1.0f) * 3.0f, rgb);
	}

	memset(&saber, 0, sizeof(refEntity_t));

	// Saber glow is it's own ref type because it uses a ton of sprites, otherwise it would eat up too many
	//	refEnts to do each glow blob individually
	saber.saberLength = length;

	// Jeff, I did this because I foolishly wished to have a bright halo as the saber is unleashed.
	// It's not quite what I'd hoped tho.  If you have any ideas, go for it!  --Pat
	if (length < length_max)
	{
		radiusmult = 0.5 + length / length_max / 2;
	}
	else
	{
		radiusmult = 1.0;
	}

	// Distance scale
	{
		float len = 0.0f;

		VectorSubtract(mid, cg.refdef.vieworg, dif);
		len = VectorLength(dif);

		if (len > 4000.0f)
		{
			len = 4000.0f;
		}
		else if (len < 1.0f)
		{
			len = 1.0f;
		}

		v1 = (len + 400.0f) / 400.0f;
		v2 = (len + 4000.0f) / 4000.0f;
	}

	effectradius = (radius * 1.6f * v1 + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersGlowSize.value;

	coreradius = (radius * 0.4f * v2 + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersCoreSize.value;

	ignite_len = length_max * 0.30f;
	ignite_radius = effectradius * effectradius * 1.5f;
	ignite_radius -= length;
	ignite_radius *= 2.2f;

	if (ignite_radius < 0.0f)
	{
		ignite_radius = 0.0f;
	}

	// Main glow
	VectorCopy(origin, saber.origin);
	VectorCopy(dir, saber.axis[0]);
	saber.reType = RT_SABER_GLOW;
	saber.customShader = glow;
	saber.radius = effectradius;
	saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
	saber.renderfx = rfx;

	if (color >= SABER_RGB)
	{
		saber.shaderRGBA[0] = color & 0xff;
		saber.shaderRGBA[1] = color >> 8 & 0xff;
		saber.shaderRGBA[2] = color >> 16 & 0xff;
	}

	cgi_R_AddRefEntityToScene(&saber);

	// Hot core
	VectorMA(origin, length, dir, saber.origin);
	VectorMA(origin, -1.0f, dir, saber.oldorigin);

	saber.customShader = blade;
	saber.reType = RT_LINE;
	saber.radius = coreradius;
	saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
	saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

	cgi_R_AddRefEntityToScene(&saber);
	CG_AddSaberSolidCore(&saber, color);

	// Ignition flare
	if (length <= ignite_len && !cg_saberNoIgniteFlare)
	{
		int i = 0;

		saber.renderfx = rfx;
		saber.radius = ignite_radius;
		VectorCopy(origin, saber.origin);
		saber.reType = RT_SPRITE;
		saber.customShader = ignite;

		for (i = 0; i < 3; i++)
		{
			saber.shaderRGBA[i] = 255.0f * rgb[i];
		}
		saber.shaderRGBA[3] = 255;

		if (color == SABER_WHITE)
		{
			for (i = 0; i < 3; i++)
			{
				saber.shaderRGBA[i] = 255.0f * rgb[i];
			}
			saber.shaderRGBA[3] = 255;
		}
		else if (color >= SABER_RGB)
		{
			saber.shaderRGBA[0] = color & 0xff;
			saber.shaderRGBA[1] = color >> 8 & 0xff;
			saber.shaderRGBA[2] = color >> 16 & 0xff;
			saber.shaderRGBA[3] = 0xff;
		}
		else
		{
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
		}

		if (color == SABER_BLACK)
		{
			saber.customShader = cgs.media.blackIgniteFlare;
		}
		else
		{
			saber.customShader = ignite;
		}

		saber.radius = ignite_radius * 0.25f;
		saber.shaderRGBA[0] = 0xff;
		saber.shaderRGBA[1] = 0xff;
		saber.shaderRGBA[2] = 0xff;
		saber.shaderRGBA[3] = 0xff;
		cgi_R_AddRefEntityToScene(&saber);

		if (color == SABER_WHITE)
		{
			saber.customShader = cgs.media.whiteIgniteFlare;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
			cgi_R_AddRefEntityToScene(&saber);
		}
		else if (color >= SABER_RGB)
		{
			saber.customShader = ignite;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = color & 0xff;
			saber.shaderRGBA[1] = color >> 8 & 0xff;
			saber.shaderRGBA[2] = color >> 16 & 0xff;
			saber.shaderRGBA[3] = 0xff;
			cgi_R_AddRefEntityToScene(&saber);
		}
	}
}

static void CG_DoSaberUnstable(vec3_t origin, vec3_t dir, float length, float length_max, float radius,
	saber_colors_t color, int rfx, qboolean do_light)
{
	vec3_t mid = {};
	qhandle_t blade = 0, glow = 0;
	refEntity_t saber = {};
	float radiusmult = 0.0f;
	qhandle_t ignite = 0;
	float ignite_len = 0.0f, ignite_radius = 0.0f;
	vec3_t rgb = { 1, 1, 1 };

	if (length < MIN_SABERBLADE_DRAW_LENGTH)
	{
		// if the thing is so short, just forget even adding me.
		return;
	}

	// Find the midpoint of the saber for lighting purposes
	VectorMA(origin, length * 0.5f, dir, mid);

	switch (color)
	{
	case SABER_RED:
		glow = cgs.media.redSaberGlowShader;
		blade = cgs.media.unstableRedSaberCoreShader;
		ignite = cgs.media.redIgniteFlare;
		break;
	case SABER_ORANGE:
		glow = cgs.media.orangeSaberGlowShader;
		blade = cgs.media.unstableRedSaberCoreShader;
		ignite = cgs.media.orangeIgniteFlare;
		break;
	case SABER_YELLOW:
		glow = cgs.media.yellowSaberGlowShader;
		blade = cgs.media.unstableRedSaberCoreShader;
		ignite = cgs.media.yellowIgniteFlare;
		break;
	case SABER_GREEN:
		glow = cgs.media.greenSaberGlowShader;
		blade = cgs.media.unstableRedSaberCoreShader;
		ignite = cgs.media.greenIgniteFlare;
		break;
	case SABER_BLUE:
		glow = cgs.media.blueSaberGlowShader;
		blade = cgs.media.unstableRedSaberCoreShader;
		ignite = cgs.media.blueIgniteFlare;
		break;
	case SABER_PURPLE:
		glow = cgs.media.purpleSaberGlowShader;
		blade = cgs.media.unstableRedSaberCoreShader;
		ignite = cgs.media.purpleIgniteFlare;
		break;
	case SABER_WHITE:
	case SABER_RGB:
		glow = cgs.media.rgbSaberGlowShader;
		blade = cgs.media.unstableRedSaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare02;
		break;
	case SABER_BLACK:
		glow = cgs.media.blackSaberGlowShader;
		blade = cgs.media.unstableRedSaberCoreShader;
		ignite = cgs.media.blackIgniteFlare;
		break;
	case SABER_LIME:
		glow = cgs.media.limeSaberGlowShader;
		blade = cgs.media.unstableRedSaberCoreShader;
		ignite = cgs.media.greenIgniteFlare;
		break;
	default:
		glow = cgs.media.rgbSaberGlowShader;
		blade = cgs.media.unstableRedSaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare02;
		break;
	}

	if (do_light)
	{
		CG_RGBForSaberColor(color, rgb);
		CG_AddSaberLight(mid, length * 1.4f + Q_flrand(0.0f, 1.0f) * 3.0f, rgb);
	}

	memset(&saber, 0, sizeof(refEntity_t));

	// Saber glow is it's own ref type because it uses a ton of sprites, otherwise it would eat up too many
	//	refEnts to do each glow blob individually
	saber.saberLength = length;

	// Jeff, I did this because I foolishly wished to have a bright halo as the saber is unleashed.
	// It's not quite what I'd hoped tho.  If you have any ideas, go for it!  --Pat
	if (length < length_max)
	{
		radiusmult = 1.0 + 2.0 / length; // Note this creates a curve, and length cannot be < 0.5.
	}
	else
	{
		radiusmult = 1.0;
	}

	float radius_range = radius * 0.075f;
	float radius_start = radius - radius_range;

	saber.radius = (radius_start + crandoms() * radius_range) * radiusmult;

	ignite_len = length_max * 0.30f;
	ignite_radius = saber.radius * saber.radius * 1.5f;
	ignite_radius -= length;
	ignite_radius *= 2.2f;

	VectorCopy(origin, saber.origin);
	VectorCopy(dir, saber.axis[0]);
	saber.reType = RT_SABER_GLOW;
	saber.customShader = glow;
	saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
	saber.renderfx = rfx;

	if (color >= SABER_RGB)
	{
		saber.shaderRGBA[0] = color & 0xff;
		saber.shaderRGBA[1] = color >> 8 & 0xff;
		saber.shaderRGBA[2] = color >> 16 & 0xff;
	}

	cgi_R_AddRefEntityToScene(&saber);

	// Do the hot core
	VectorMA(origin, length, dir, saber.origin);
	VectorMA(origin, -1, dir, saber.oldorigin);

	saber.customShader = blade;
	saber.reType = RT_LINE;
	radius_start = radius / 3.0f;
	saber.radius = (radius_start + Q_flrand(-1.0f, 1.0f) * radius_range) * radiusmult;
	saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
	saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

	cgi_R_AddRefEntityToScene(&saber);
	CG_AddSaberSolidCore(&saber, color);

	//Ignition Flare
	if (length <= ignite_len && !cg_saberNoIgniteFlare)
	{
		int i = 0;
		saber.renderfx = rfx;
		saber.radius = ignite_radius;
		VectorCopy(origin, saber.origin);
		saber.reType = RT_SPRITE;
		saber.customShader = ignite;

		for (i = 0; i < 3; i++)
		{
			saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}

		saber.shaderRGBA[0] = 0xff;
		saber.shaderRGBA[1] = 0xff;
		saber.shaderRGBA[2] = 0xff;
		saber.shaderRGBA[3] = 0xff;

		if (color == SABER_BLACK)
		{
			saber.customShader = cgs.media.blackIgniteFlare;
		}
		else
		{
			saber.customShader = ignite;
			cgi_R_AddRefEntityToScene(&saber);
		}
		saber.customShader = ignite;
		saber.radius = ignite_radius * 0.25f;
		saber.shaderRGBA[0] = 0xff;
		saber.shaderRGBA[1] = 0xff;
		saber.shaderRGBA[2] = 0xff;
		saber.shaderRGBA[3] = 0xff;
		cgi_R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB || color == SABER_WHITE)
		{
			saber.customShader = cgs.media.whiteIgniteFlare;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
			cgi_R_AddRefEntityToScene(&saber);
		}
	}
}

constexpr auto MAX_MARK_FRAGMENTS = 128;
constexpr auto MAX_MARK_POINTS = 384;
extern markPoly_t* CG_AllocMark();

static void CG_CreateSaberMarks(const vec3_t start,
	const vec3_t end,
	const vec3_t normal)
{
	if (!cg_addMarks.integer)
	{
		return;
	}

	// ----------------------------------------------------------------------
	// 1. Build a stable orthonormal basis
	// ----------------------------------------------------------------------
	vec3_t axis[3]{};

	// axis[1] = direction of slash
	VectorSubtract(end, start, axis[1]);
	if (!VectorNormalize(axis[1]))
	{
		// Degenerate slash direction → bail
		return;
	}

	// axis[0] = surface normal (normalised)
	VectorCopy(normal, axis[0]);
	if (!VectorNormalize(axis[0]))
	{
		VectorSet(axis[0], 0, 0, 1);
	}

	// axis[2] = perpendicular vector
	CrossProduct(axis[1], axis[0], axis[2]);
	if (!VectorNormalize(axis[2]))
	{
		// If cross product collapsed, rebuild using a fallback
		PerpendicularVector(axis[2], axis[0]);
	}

	// ----------------------------------------------------------------------
	// 2. Build the quad to project
	// ----------------------------------------------------------------------
	vec3_t original_points[4]{};
	constexpr float radius = 0.65f;

	for (int i = 0; i < 3; i++)
	{
		original_points[0][i] = start[i] - radius * axis[1][i] - radius * axis[2][i];
		original_points[1][i] = end[i] + radius * axis[1][i] - radius * axis[2][i];
		original_points[2][i] = end[i] + radius * axis[1][i] + radius * axis[2][i];
		original_points[3][i] = start[i] - radius * axis[1][i] + radius * axis[2][i];
	}

	// Projection direction (into the surface)
	vec3_t projection = {};
	VectorScale(axis[0], -1, projection);

	// ----------------------------------------------------------------------
	// 3. Collect mark fragments
	// ----------------------------------------------------------------------
	vec3_t mark_points[MAX_MARK_POINTS]{};
	markFragment_t mark_frags[MAX_MARK_FRAGMENTS]{};

	int num_frags = cgi_CM_MarkFragments(
		4,
		original_points,
		projection,
		MAX_MARK_POINTS,
		mark_points[0],
		MAX_MARK_FRAGMENTS,
		mark_frags
	);

	if (num_frags <= 0)
	{
		return;
	}

	if (num_frags > MAX_MARK_FRAGMENTS)
	{
		num_frags = MAX_MARK_FRAGMENTS;
	}

	// ----------------------------------------------------------------------
	// 4. Emit marks
	// ----------------------------------------------------------------------
	for (int i = 0; i < num_frags; i++)
	{
		markFragment_t* mf = &mark_frags[i];

		if (mf->numPoints > MAX_VERTS_ON_POLY)
		{
			mf->numPoints = MAX_VERTS_ON_POLY;
		}

		polyVert_t verts[MAX_VERTS_ON_POLY]{};

		// Compute UVs without jitter (fixes shimmering artifacts)
		vec3_t mid = {};
		VectorAdd(start, end, mid);
		VectorScale(mid, 0.5f, mid);

		for (int j = 0; j < mf->numPoints; j++)
		{
			polyVert_t* v = &verts[j];
			VectorCopy(mark_points[mf->firstPoint + j], v->xyz);

			vec3_t delta = {};
			VectorSubtract(v->xyz, mid, delta);

			// Stable, non-random UV mapping
			v->st[0] = 0.5f + DotProduct(delta, axis[1]) * 0.06f;
			v->st[1] = 0.5f + DotProduct(delta, axis[2]) * 0.12f;
		}

		// ------------------------------------------------------------------
		// Burn mark
		// ------------------------------------------------------------------
		markPoly_t* mark = CG_AllocMark();
		mark->time = cg.time;
		mark->alphaFade = qtrue;
		mark->markShader = cgs.media.rivetMarkShader;
		mark->poly.numVerts = mf->numPoints;
		mark->color[0] = mark->color[1] = mark->color[2] = mark->color[3] = 255;
		memcpy(mark->verts, verts, mf->numPoints * sizeof(verts[0]));

		// ------------------------------------------------------------------
		// Glow pass
		// ------------------------------------------------------------------
		mark = CG_AllocMark();
		mark->time = cg.time - 8500;
		mark->alphaFade = qfalse;
		mark->markShader = cgs.media.bdecal_saberglow;
		mark->poly.numVerts = mf->numPoints;

		// Slight variation but no UV jitter
		mark->color[0] = 215 + Q_flrand(0.0f, 1.0f) * 40.0f;
		mark->color[1] = 96 + Q_flrand(0.0f, 1.0f) * 32.0f;
		mark->color[2] = mark->color[3] = Q_flrand(0.0f, 1.0f) * 15.0f;

		memcpy(mark->verts, verts, mf->numPoints * sizeof(verts[0]));
	}
}

extern void FX_AddPrimitive(CEffect** effect, int kill_time);
//-------------------------------------------------------
/*
==========================
CG_CheckSaberInWater

Determines whether a saber is currently submerged in water/slime
and sets SEF_INWATER accordingly. Behaviour preserved exactly.
==========================
*/
void CG_CheckSaberInWater(const centity_t* cent,
	const centity_t* scent,
	const int saberNum,
	const int modelIndex,
	vec3_t origin,
	vec3_t angles)
{
	// Validate cent
	if (cent == NULL || cent->gent == NULL || cent->gent->client == NULL)
	{
		return;
	}

	gclient_t* client = cent->gent->client;

	// Validate scent and its ghoul2 model
	if (scent == NULL ||
		scent->gent == NULL ||
		modelIndex == -1 ||
		scent->gent->ghoul2.size() <= modelIndex ||
		scent->gent->ghoul2[modelIndex].mBltlist.size() <= 0 ||
		scent->gent->ghoul2[modelIndex].mModelindex == -1)
	{
		// Camera mode or invalid model → no saber bolts
		return;
	}

	// Saber flagged as "can stay on underwater"
	if ((cent->gent->client->ps.saber[saberNum].saberFlags & SFL_ON_IN_WATER) != 0)
	{
		return;
	}

	// Check global map contents for water/slime
	if ((gi.totalMapContents() & (CONTENTS_WATER | CONTENTS_SLIME)) != 0)
	{
		vec3_t saber_org = {};
		mdxaBone_t bolt_matrix = {};

		// Get bolt matrix for saber position
		gi.G2API_GetBoltMatrix(
			scent->gent->ghoul2,
			modelIndex,
			0,
			&bolt_matrix,
			angles,
			origin,
			cg.time,
			cgs.model_draw,
			scent->currentState.modelScale
		);

		// Extract world-space origin of the bolt
		gi.G2API_GiveMeVectorFromMatrix(bolt_matrix, ORIGIN, saber_org);

		// Check contents at saber tip
		const int contents = gi.pointcontents(saber_org, cent->currentState.clientNum);

		if ((contents & (CONTENTS_WATER | CONTENTS_SLIME)) != 0)
		{
			// Saber is in water
			client->ps.saberEventFlags |= SEF_INWATER;
			return;
		}
	}

	// Not in water
	client->ps.saberEventFlags &= ~SEF_INWATER;
}

constexpr auto SABER_TRAIL_TIME = 40.0f;

// Grass cutting smoke (2026-11-03, DH, cg_grassCutSmoke): thin lines of smoke rise from the cut grass ends along the
// blade's low end from last frame (from) to now (to), one every 8 units (at most 4), each six light puffs that grow as
// they rise at different speeds (a thin column that clears the grass, 40+ units tall) and fade within 2-3 s
// (gfx/effects/jk_smoke5). At most 64 lines live at a time.
static void CG_GrassCutSmoke(const vec3_t from, const vec3_t to, const qhandle_t shader)
{
	static int lineTimes[64];
	vec3_t d = {};
	VectorSubtract(to, from, d);
	int n = static_cast<int>(VectorLength(d) / 8.0f) + 1;
	n = n > 4 ? 4 : n;
	for (int i = 0; i < n; i++)
	{
		int slot = -1;
		for (int k = 0; k < 64 && slot < 0; k++)
		{
			slot = cg.time - lineTimes[k] >= 2400 || cg.time < lineTimes[k] ? k : -1;
		}
		if (slot < 0)
		{
			return;
		}
		lineTimes[slot] = cg.time;
		vec3_t org = {};
		VectorMA(from, (i + 0.5f) / n, d, org);
		org[0] += Q_flrand(-2.0f, 2.0f);
		org[1] += Q_flrand(-2.0f, 2.0f);
		for (int k = 0; k < 6; k++)
		{
			const vec3_t vel = { Q_flrand(-1.0f, 1.0f), Q_flrand(-1.0f, 1.0f), 6.0f + k * 3.0f };
			const vec3_t accel = { 0.0f, 0.0f, 1.5f };
			const vec3_t light = { 0.8f, 0.8f, 0.77f };
			FX_AddParticle(-1, org, vel, accel, 0.0f, 1.5f + k * 0.25f, 4.0f + k * 0.6f, 0.0f, 0.4f - k * 0.04f, 0.0f, 0.0f, light, light,
				0.0f, Q_flrand(0.0f, 360.0f), Q_flrand(-20.0f, 20.0f), vec3_origin, vec3_origin, 0.0f, 0, 0, 2200 + k * 150, shader,
				FX_ALPHA_LINEAR | FX_SIZE_LINEAR | FX_USE_ALPHA);
		}
	}
}
// Grass cutting (2026-11-02): a blade that swings low through the grass (within 48 units above its owner's feet) tells
// the renderer (grass_wave type 3, rd-common tr_grasscut.h), which cuts the grass it went through down to stubble.
// cg_grassCutFx 1: the cut tips glow for 2 s and the cut-off tops fall and lie for cg_grassCutDebrisTime seconds.
// r_grassCut / r_grassCutRegrow are the renderer's. One command a frame while a blade moves through the grass.
// cg_grassCutSound 1: the saber strikes the grass (2026-11-03, DH: a random saber_strike_grass1-8, never the same one
// twice in a row, where it cuts, over ground of grass material or where the renderer saw the cut land in grass or a
// plant model, r_grassCutHit). The sounds are about 6 s long, so one plays per stroke: a new one starts when the blade
// comes back into the grass after 400 ms out of it, or when the last one has run out, on CHAN_MUSIC (no other sound
// uses it) for that cutter, so a new stroke replaces the one before instead of piling up (checked every 100 ms). cg_grassCutSmoke 1: thin lines of smoke rise from the cut ends there (CG_GrassCutSmoke).
static void CG_GrassCut(const centity_t* cent, const int saberNum, const int bladeNum, const vec3_t base, const vec3_t tip)
{
	static vmCvar_t cg_grassCutFx, cg_grassCutDebrisTime, cg_grassCutSound, cg_grassCutSmoke, r_grassCutHit;
	static qhandle_t smokeShader;
	static int lastSmoke[MAX_GENTITIES];
	static sfxHandle_t strikeSounds[8];
	static int lastSound[MAX_GENTITIES], lastSoundCheck[MAX_GENTITIES], lastGrass[MAX_GENTITIES];
	static int lastStrike = -1;
	static int registerTime = 0;
	static qboolean registered = qfalse;
	static int mediaEpoch = 0;
	static float last[MAX_GENTITIES][MAX_SABERS][MAX_BLADES][6];
	static int lastTime[MAX_GENTITIES][MAX_SABERS][MAX_BLADES];
	const int num = cent->currentState.number;

	if (!registered || cg.time < registerTime - 1000 || mediaEpoch != cg_mediaEpoch)
	{	// once, and again on a new map (SP: the clock starts again) and after a vid_restart (2026-12-20: the smoke
		// shader's old handle is another shader's then, cg_mediaEpoch)
		mediaEpoch = cg_mediaEpoch;
		for (int i = 0; i < 8; i++)
		{
			strikeSounds[i] = cgi_S_RegisterSound(va("sound/weapons/saber/saber_strike_grass%d.mp3", i + 1));
		}
		memset(lastSound, 0, sizeof(lastSound));
		memset(lastSoundCheck, 0, sizeof(lastSoundCheck));
		memset(lastGrass, 0, sizeof(lastGrass));
		registerTime = cg.time;
		cgi_Cvar_Register(&cg_grassCutFx, "cg_grassCutFx", "1", CVAR_ARCHIVE);
		cgi_Cvar_Register(&cg_grassCutDebrisTime, "cg_grassCutDebrisTime", "10", CVAR_ARCHIVE);
		cgi_Cvar_Register(&cg_grassCutSound, "cg_grassCutSound", "1", CVAR_ARCHIVE);
		cgi_Cvar_Register(&r_grassCutHit, "r_grassCutHit", "0", 0);
		cgi_Cvar_Register(&cg_grassCutSmoke, "cg_grassCutSmoke", "1", CVAR_ARCHIVE);
		smokeShader = cgi_R_RegisterShader("gfx/effects/jk_smoke5");
		memset(lastSmoke, 0, sizeof(lastSmoke));
		registered = qtrue;
	}
	if (cg.time > registerTime)
	{
		registerTime = cg.time;
	}
	if (num < 0 || num >= MAX_GENTITIES || saberNum < 0 || saberNum >= MAX_SABERS || bladeNum < 0 || bladeNum >= MAX_BLADES)
	{
		return;
	}
	float* p = last[num][saberNum][bladeNum];
	int* when = &lastTime[num][saberNum][bladeNum];
	if (*when == cg.time)
	{
		return; // drawn twice this frame
	}
	const qboolean had = *when && cg.time > *when && cg.time - *when < 150 ? qtrue : qfalse;
	vec3_t pb = {}, pt = {};
	VectorCopy(p, pb);
	VectorCopy(p + 3, pt);
	VectorCopy(base, p);
	VectorCopy(tip, p + 3);
	*when = cg.time;
	if (!had)
	{
		return;
	}
	// a swing: the tip moves 3+ units against the hilt (walking with the blade low cuts nothing)
	vec3_t swing = {};
	for (int k = 0; k < 3; k++)
	{
		swing[k] = tip[k] - pt[k] - (base[k] - pb[k]);
	}
	const float low = base[2] < tip[2] ? base[2] : tip[2];
	if (low > cent->lerpOrigin[2] - 24.0f + 48.0f || VectorLengthSquared(swing) < 9.0f)
	{
		return; // too high for grass, or not swinging
	}
	cgi_Cvar_Update(&cg_grassCutFx);
	cgi_Cvar_Update(&cg_grassCutDebrisTime);
	cgi_Cvar_Update(&cg_grassCutSound);
	cgi_Cvar_Update(&cg_grassCutSmoke);
	const bool soundDue = cg_grassCutSound.integer && (cg.time - lastSoundCheck[num] >= 100 || cg.time < lastSoundCheck[num]) ? true : false;
	const bool smokeDue = cg_grassCutSmoke.integer && smokeShader && (cg.time - lastSmoke[num] >= 100 || cg.time < lastSmoke[num])
		? true : false;
	if (soundDue || smokeDue)
	{
		if (soundDue)
		{
			lastSoundCheck[num] = cg.time;
		}
		vec3_t from = {}, down = {};
		trace_t tr;
		VectorCopy(base[2] < tip[2] ? base : tip, from);
		VectorCopy(from, down);
		down[2] -= 40.0f;
		CG_Trace(&tr, from, NULL, NULL, down, num, MASK_SOLID);
		const int material = tr.surfaceFlags & MATERIAL_MASK;
		// or the renderer saw a recent cut near the blade land in surface-sprite grass or a plant model (r_grassCutHit =
		// "time x y", tr_grasscut.h): grass on maps whose ground has no grass material
		cgi_Cvar_Update(&r_grassCutHit);
		const int hitTime = atoi(r_grassCutHit.string);
		const char* hitX = strchr(r_grassCutHit.string, ' ');
		const char* hitY = hitX ? strchr(hitX + 1, ' ') : NULL;
		const bool grassHit = hitY && cg.time >= hitTime && cg.time - hitTime < 300 && fabs(atof(hitX + 1) - from[0]) < 64.0f
			&& fabs(atof(hitY + 1) - from[1]) < 64.0f ? true : false;
		if (!tr.startsolid && (grassHit || (tr.fraction < 0.8f && (material == MATERIAL_SHORTGRASS || material == MATERIAL_LONGGRASS))))
		{	// the blade is in the grass (32 units above grass ground)
			if (soundDue)
			{	// a new stroke (back in the grass after 400 ms out of it), or the last sound has run out
				if (cg.time - lastGrass[num] > 400 || cg.time < lastGrass[num] || cg.time - lastSound[num] >= 6000
					|| cg.time < lastSound[num])
				{
					int pick = rand() % 8;
					if (pick == lastStrike)
					{
						pick = (pick + 1 + rand() % 7) % 8;
					}
					lastStrike = pick;
					if (strikeSounds[pick])
					{
						cgi_S_StartSound(tr.fraction < 1.0f ? tr.endpos : from, num, CHAN_MUSIC, strikeSounds[pick]);
					}
					lastSound[num] = cg.time;
				}
				lastGrass[num] = cg.time;
			}
			if (smokeDue)
			{	// smoke from the cut ends along the blade's low end since last frame
				vec3_t lastLow = {};
				VectorCopy(pb[2] < pt[2] ? pb : pt, lastLow);
				CG_GrassCutSmoke(lastLow, from, smokeShader);
				lastSmoke[num] = cg.time;
			}
		}
	}
	cgi_SendConsoleCommand(va("grass_wave %d %.1f %.1f %.1f 0 0 3 0 %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %d %.1f 3\n", cg.time,
		base[0], base[1], base[2], pb[0], pb[1], pb[2], pt[0], pt[1], pt[2], tip[0], tip[1], tip[2],
		cg_grassCutFx.integer, cg_grassCutDebrisTime.value));
}

static void CG_AddSaberBladeGo(const centity_t* cent, centity_t* scent, const int renderfx, const int modelIndex,
	vec3_t origin, vec3_t angles, const int saberNum, const int bladeNum)
{
	vec3_t org = {}, end = {}, axis[3] = { { 0, 0, 0 },{ 0, 0, 0 },{ 0, 0, 0 } };
	trace_t trace;
	float length = 0.0f;
	mdxaBone_t boltMatrix = {};
	qboolean tag_hack = qfalse;

	gclient_t* client = cent->gent->client;

	if (!client)
	{
		return;
	}

	// a thrown saber stuck in a wall or a body: the wall / body cuts the blade short, that's no ignition
	cg_saberNoIgniteFlare = saberNum == 0 && client->ps.saberInFlight
		&& (client->ps.saberEntityState == SES_STUCK || client->ps.saberEntityState == SES_STUCK_BODY)
		? qtrue : qfalse;

	if (true)
	{
		if (!scent ||
			modelIndex == -1 ||
			scent->gent->ghoul2.size() <= modelIndex ||
			scent->gent->ghoul2[modelIndex].mModelindex == -1)
		{
			return;
		}

		const char* tag_name = va("*blade%d", bladeNum + 1);
		int bolt = gi.G2API_AddBolt(&scent->gent->ghoul2[modelIndex], tag_name);

		if (bolt == -1)
		{
			tag_hack = qtrue; //use the hacked switch statement below to position and orient the blades
			bolt = gi.G2API_AddBolt(&scent->gent->ghoul2[modelIndex], "*flash");
			if (bolt == -1)
			{
				//no tag_flash either?!!
				bolt = 0;
			}
		}

		//if there is an effect on this blade, play it
		if (!WP_SaberBladeUseSecondBladeStyle(&cent->gent->client->ps.saber[saberNum], bladeNum)
			&& cent->gent->client->ps.saber[saberNum].bladeEffect)
		{
			CG_PlayEffectIDBolted(cent->gent->client->ps.saber[saberNum].bladeEffect, modelIndex, bolt,
				scent->currentState.clientNum, scent->lerpOrigin, -1, qfalse);
		}
		else if (WP_SaberBladeUseSecondBladeStyle(&cent->gent->client->ps.saber[saberNum], bladeNum)
			&& cent->gent->client->ps.saber[saberNum].bladeEffect2)
		{
			CG_PlayEffectIDBolted(cent->gent->client->ps.saber[saberNum].bladeEffect2, modelIndex, bolt,
				scent->currentState.clientNum, scent->lerpOrigin, -1, qfalse);
		}
		//get the boltMatrix
		gi.G2API_GetBoltMatrix(scent->gent->ghoul2, modelIndex, bolt, &boltMatrix, angles, origin, cg.time,
			cgs.model_draw, scent->currentState.modelScale);

		// work the matrix axis stuff into the original axis and origins used.
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, org);
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_X, axis[0]);
		//front (was NEGATIVE_Y, but the md3->glm exporter screws up this tag somethin' awful)
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Y, axis[1]); //right
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, POSITIVE_Z, axis[2]); //up
	}

	if (tag_hack)
	{
		switch (cent->gent->client->ps.saber[saberNum].type)
		{
		case SABER_SINGLE:
		case SABER_DAGGER:
		case SABER_LANCE:
			// custom Added sabers for specific animations
		case SABER_SINGLE_ANAKIN:
		case SABER_SINGLE_KENOBI:
		case SABER_SINGLE_KESTIS:
		case SABER_SINGLE_DARKFORCES:
		case SABER_SINGLE_DOOKU:
		case SABER_SINGLE_GALEN:
		case SABER_SINGLE_QUIGON:
		case SABER_DUAL_GRIE:
		case SABER_DUAL_GRIE4:
		case SABER_SINGLE_KOTOR:
		case SABER_SINGLE_LUKE:
		case SABER_SINGLE_WINDU:
		case SABER_SINGLE_MAUL:
		case SABER_SINGLE_MOVIEDUELS:
		case SABER_SINGLE_OBIWAN:
		case SABER_SINGLE_PALP:
		case SABER_SINGLE_KYLO_REN:
		case SABER_SINGLE_REY:
		case SABER_SINGLE_VADER:
		case SABER_SINGLE_YODA:
			// custom added sabers for specific models
		case SABER_SINGLE_BACKHAND:
		case SABER_SINGLE_ASBACKHAND:
			//Misc added sabers
		case SABER_SINGLE_CLASSIC:
		case SABER_UNSTABLE:
		case SABER_THIN:
		case SABER_SFX:
		case SABER_CUSTOMSFX:
			break;
		case SABER_STAFF:
			// custom added sabers for specific models
		case SABER_STAFF_MAUL:
		case SABER_STAFF_ELECTROSTAFF:
			//Misc added sabers
		case SABER_STAFF_UNSTABLE:
		case SABER_STAFF_THIN:
		case SABER_STAFF_SFX:
			if (bladeNum == 1)
			{
				VectorScale(axis[0], -1, axis[0]);
				VectorMA(org, 16, axis[0], org);
			}
			break;
		case SABER_BROAD:
			if (bladeNum == 0)
			{
				VectorMA(org, -1, axis[1], org);
			}
			else if (bladeNum == 1)
			{
				VectorMA(org, 1, axis[1], org);
			}
			break;
		case SABER_PRONG:
			if (bladeNum == 0)
			{
				VectorMA(org, -3, axis[1], org);
			}
			else if (bladeNum == 1)
			{
				VectorMA(org, 3, axis[1], org);
			}
			break;
		case SABER_ARC:
			VectorSubtract(axis[1], axis[2], axis[1]);
			VectorNormalizeFast(axis[1]);
			switch (bladeNum)
			{
			case 0:
				VectorMA(org, 8, axis[0], org);
				VectorScale(axis[0], 0.75f, axis[0]);
				VectorScale(axis[1], 0.25f, axis[1]);
				VectorAdd(axis[0], axis[1], axis[0]);
				break;
			case 1:
				VectorScale(axis[0], 0.25f, axis[0]);
				VectorScale(axis[1], 0.75f, axis[1]);
				VectorAdd(axis[0], axis[1], axis[0]);
				break;
			case 2:
				VectorMA(org, -8, axis[0], org);
				VectorScale(axis[0], -0.25f, axis[0]);
				VectorScale(axis[1], 0.75f, axis[1]);
				VectorAdd(axis[0], axis[1], axis[0]);
				break;
			case 3:
				VectorMA(org, -16, axis[0], org);
				VectorScale(axis[0], -0.75f, axis[0]);
				VectorScale(axis[1], 0.25f, axis[1]);
				VectorAdd(axis[0], axis[1], axis[0]);
				break;
			default:;
			}
			break;
		case SABER_SAI:
			if (bladeNum == 1)
			{
				VectorMA(org, -3, axis[1], org);
			}
			else if (bladeNum == 2)
			{
				VectorMA(org, 3, axis[1], org);
			}
			break;
		case SABER_CLAW:
			switch (bladeNum)
			{
			case 0:
				VectorMA(org, 2, axis[0], org);
				VectorMA(org, 2, axis[2], org);
				break;
			case 1:
				VectorMA(org, 2, axis[0], org);
				VectorMA(org, 2, axis[2], org);
				VectorMA(org, 2, axis[1], org);
				break;
			case 2:
				VectorMA(org, 2, axis[0], org);
				VectorMA(org, 2, axis[2], org);
				VectorMA(org, -2, axis[1], org);
				break;
			default:;
			}
			break;
		case SABER_STAR:
			switch (bladeNum)
			{
			case 0:
				VectorMA(org, 8, axis[0], org);
				break;
			case 1:
				VectorScale(axis[0], 0.33f, axis[0]);
				VectorScale(axis[2], 0.67f, axis[2]);
				VectorAdd(axis[0], axis[2], axis[0]);
				VectorMA(org, 8, axis[0], org);
				break;
			case 2:
				VectorScale(axis[0], -0.33f, axis[0]);
				VectorScale(axis[2], 0.67f, axis[2]);
				VectorAdd(axis[0], axis[2], axis[0]);
				VectorMA(org, 8, axis[0], org);
				break;
			case 3:
				VectorScale(axis[0], -1, axis[0]);
				VectorMA(org, 8, axis[0], org);
				break;
			case 4:
				VectorScale(axis[0], -0.33f, axis[0]);
				VectorScale(axis[2], -0.67f, axis[2]);
				VectorAdd(axis[0], axis[2], axis[0]);
				VectorMA(org, 8, axis[0], org);
				break;
			case 5:
				VectorScale(axis[0], 0.33f, axis[0]);
				VectorScale(axis[2], -0.67f, axis[2]);
				VectorAdd(axis[0], axis[2], axis[0]);
				VectorMA(org, 8, axis[0], org);
				break;
			default:;
			}
			break;
		case SABER_TRIDENT:
			switch (bladeNum)
			{
			case 0:
				VectorMA(org, 24, axis[0], org);
				break;
			case 1:
				VectorMA(org, -6, axis[1], org);
				VectorMA(org, 24, axis[0], org);
				break;
			case 2:
				VectorMA(org, 6, axis[1], org);
				VectorMA(org, 24, axis[0], org);
				break;
			case 3:
				VectorMA(org, -32, axis[0], org);
				VectorScale(axis[0], -1, axis[0]);
				break;
			default:;
			}
			break;
		case SABER_SITH_SWORD:
			//no blade
			break;
		default:
			break;
		}
	}

	//store where saber is this frame
	VectorCopy(org, cent->gent->client->ps.saber[saberNum].blade[bladeNum].muzzlePoint);
	VectorCopy(axis[0], cent->gent->client->ps.saber[saberNum].blade[bladeNum].muzzleDir);

	if (saberNum == 0 && bladeNum == 0)
	{
		VectorCopy(org, cent->gent->client->renderInfo.muzzlePoint);
		VectorCopy(axis[0], cent->gent->client->renderInfo.muzzleDir);
		cent->gent->client->renderInfo.mPCalcTime = cg.time;
	}
	//length for purposes of rendering and marks trace will be longer than blade so we don't damage past a wall's surface
	if (cent->gent->client->ps.saber[saberNum].blade[bladeNum].length < cent->gent->client->ps.saber[saberNum].blade[
		bladeNum].lengthMax)
	{
		if (cent->gent->client->ps.saber[saberNum].blade[bladeNum].length < cent->gent->client->ps.saber[saberNum].
			blade
			[bladeNum].lengthMax - 8)
		{
			length = cent->gent->client->ps.saber[saberNum].blade[bladeNum].length + 8;
		}
		else
		{
			length = cent->gent->client->ps.saber[saberNum].blade[bladeNum].lengthMax;
		}
	}
	else
	{
		length = cent->gent->client->ps.saber[saberNum].blade[bladeNum].length;
	}

	VectorMA(org, length, axis[0], end);
	VectorAdd(end, axis[0], end);

	if (length > 0.0f && !(cent->gent->client->ps.saberInFlight && saberNum == 0))
	{
		CG_GrassCut(cent, saberNum, bladeNum, org, end);
	}

	// If the saber is in flight we shouldn't trace from the player to the muzzle point
	if (cent->gent->client->ps.saberInFlight && saberNum == 0)
	{
		trace.fraction = 1.0f;
	}
	else
	{
		vec3_t rootOrigin = {};
		if (cent->gent->rootBone >= 0 && cent->gent->ghoul2.IsValid() && cent->gent->ghoul2[0].animModelIndexOffset)
			//If it has an animOffset it's a cinematic anim
		{
			//i might be running out of my bounding box, so get my root origin
			mdxaBone_t matrix = {};
			gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, cent->gent->rootBone,
				&matrix, angles, cent->lerpOrigin,
				cg.time, cgs.model_draw, cent->currentState.modelScale);
			gi.G2API_GiveMeVectorFromMatrix(matrix, ORIGIN, rootOrigin);
		}
		else
		{
			VectorCopy(cent->lerpOrigin, rootOrigin);
		}
		gi.trace(&trace, rootOrigin, nullptr, nullptr,
			cent->gent->client->ps.saber[saberNum].blade[bladeNum].muzzlePoint, cent->currentState.number,
			CONTENTS_SOLID, static_cast<EG2_Collision>(0), 0);
	}

	if (trace.fraction < 1.0f)
	{
		// Saber is on the other side of a wall
		cent->gent->client->ps.saber[saberNum].blade[bladeNum].length = 0.1f;
		cent->gent->client->ps.saberEventFlags &= ~SEF_INWATER;
	}
	else
	{
		extern vmCvar_t cg_saberEntMarks;
		int trace_mask = MASK_SOLID;
		qboolean no_marks = qfalse;

		if (!WP_SaberBladeUseSecondBladeStyle(&cent->gent->client->ps.saber[saberNum], bladeNum)
			&& cent->gent->client->ps.saber[saberNum].saberFlags2 & SFL2_NO_IDLE_EFFECT
			|| WP_SaberBladeUseSecondBladeStyle(&cent->gent->client->ps.saber[saberNum], bladeNum)
			&& cent->gent->client->ps.saber[saberNum].saberFlags2 & SFL2_NO_IDLE_EFFECT2)
		{
			//do no effects when idle
			if (!cent->gent->client->ps.saberInFlight
				&& !PM_SaberInAttack(cent->gent->client->ps.saberMove)
				&& !PM_SaberInTransitionAny(cent->gent->client->ps.saberMove)
				&& !PM_SaberInSpecialAttack(cent->gent->client->ps.torsoAnim))
			{
				//idle, do no marks
				no_marks = qtrue;
			}
		}
		if (cg_saberEntMarks.integer)
		{
			if (cent->gent->client->ps.saberInFlight
				|| PM_SaberInAttack(cent->gent->client->ps.saberMove)
				|| PM_SaberInSpecialAttack(cent->gent->client->ps.torsoAnim))
			{
				trace_mask |= CONTENTS_BODY | CONTENTS_CORPSE;
			}
		}

		for (int i = 0; i < 1; i++)
			//was 2 because it would go through architecture and leave saber trails on either side of the brush - but still looks bad if we hit a corner, blade is still 8 longer than hit
		{
			if (i)
			{
				//tracing from end to base
				gi.trace(&trace, end, nullptr, nullptr, org, cent->currentState.clientNum, trace_mask,
					static_cast<EG2_Collision>(0), 0);
			}
			else
			{
				//tracing from base to end
				gi.trace(&trace, org, nullptr, nullptr, end, cent->currentState.clientNum,
					trace_mask | CONTENTS_WATER | CONTENTS_SLIME, static_cast<EG2_Collision>(0), 0);
			}

			if (trace.fraction < 1.0f)
			{
				if (trace.contents & CONTENTS_WATER || trace.contents & CONTENTS_SLIME)
				{
					if (!no_marks)
					{
						if (!Q_irand(0, 10))
						{
							vec3_t spot = {};
							VectorCopy(trace.endpos, spot);
							spot[2] += 4;
							if (Q_irand(1, client->ps.saber[saberNum].numBlades) == 1)
							{
								theFxScheduler.PlayEffect("saber/boil", spot);
								cgi_S_StartSound(spot, -1, CHAN_AUTO,
									cgi_S_RegisterSound("sound/weapons/saber/hitwater.wav"));
							}
						}
					}
					i = 1;
				}
				else
				{
					if (!no_marks)
					{
						if (!WP_SaberBladeUseSecondBladeStyle(&client->ps.saber[saberNum], bladeNum) && !(client->ps.
							saber[saberNum].saberFlags2 & SFL2_NO_WALL_MARKS)
							|| WP_SaberBladeUseSecondBladeStyle(&client->ps.saber[saberNum], bladeNum) && !(client->ps
								.
								saber[saberNum].saberFlags2 & SFL2_NO_WALL_MARKS2))
						{
							if (!(trace.surfaceFlags & SURF_NOIMPACT) // never spark on sky
								&& (trace.entityNum == ENTITYNUM_WORLD || cg_entities[trace.entityNum].currentState.
									solid == SOLID_BMODEL)
								&& Q_irand(1, client->ps.saber[saberNum].numBlades) == 1)
							{
								//was "sparks/spark"
								theFxScheduler.PlayEffect("sparks/spark_nosnd", trace.endpos, trace.plane.normal);
							}
						}
						// All I need is a bool to mark whether I have a previous point to work with.
						//....come up with something better..
						if (client->ps.saber[saberNum].blade[bladeNum].trail.haveOldPos[i])
						{
							if (trace.entityNum == ENTITYNUM_WORLD || cg_entities[trace.entityNum].currentState.eFlags
								& EF_PERMANENT || cg_entities[trace.entityNum].currentState.eType == ET_TERRAIN)
							{
								//only put marks on architecture
								if (!WP_SaberBladeUseSecondBladeStyle(&client->ps.saber[saberNum], bladeNum) && !(
									client->ps.saber[saberNum].saberFlags2 & SFL2_NO_WALL_MARKS)
									|| WP_SaberBladeUseSecondBladeStyle(&client->ps.saber[saberNum], bladeNum) && !(
										client->ps.saber[saberNum].saberFlags2 & SFL2_NO_WALL_MARKS2))
								{
									// Let's do some cool burn/glowing mark bits!!!
									CG_CreateSaberMarks(client->ps.saber[saberNum].blade[bladeNum].trail.oldPos[i],
										trace.endpos, trace.plane.normal);

									if (Q_irand(1, client->ps.saber[saberNum].numBlades) == 1)
									{
										//make a sound
										if (cg.time - cent->gent->client->ps.saberHitWallSoundDebounceTime >= 100)
										{
											//ugh, need to have a real sound debouncer... or do this game-side
											cent->gent->client->ps.saberHitWallSoundDebounceTime = cg.time;
											if (PM_SaberInAttack(cent->gent->client->ps.saberMove)
												|| PM_SaberInSpecialAttack(cent->gent->client->ps.torsoAnim))
											{
												cgi_S_StartSound(cent->lerpOrigin, cent->currentState.clientNum,
													CHAN_ITEM, cgi_S_RegisterSound(
														va("sound/weapons/saber/saberstrikewall%d.mp3",
															Q_irand(1, 17))));
											}
											else
											{
												cgi_S_StartSound(cent->lerpOrigin, cent->currentState.clientNum,
													CHAN_ITEM, cgi_S_RegisterSound(
														va("sound/weapons/saber/saberhitwall%d.wav",
															Q_irand(1, 3))));
											}
										}
									}
								}
							}
							else if (!i)
							{
								//can put marks on G2 clients (but only on base to tip trace)
								gentity_t* hitEnt = &g_entities[trace.entityNum];
								vec3_t uaxis = {}, splashBackDir = {};
								VectorSubtract(client->ps.saber[saberNum].blade[bladeNum].trail.oldPos[i],
									trace.endpos, uaxis);
								VectorScale(axis[0], -1, splashBackDir);

								if (cg_com_rend2.integer == 0) //rend2 is off
								{
									CG_SaberDoWeaponHitMarks(client, scent != nullptr ? scent->gent : nullptr, hitEnt, saberNum, bladeNum, trace.endpos, axis[0], uaxis, 0.25f);
								}
								else
								{
									CG_SaberDoWeaponHitMarks_Rend2(client, (scent != NULL ? scent->gent : NULL), hitEnt, saberNum, bladeNum, trace.endpos, axis[0], uaxis, splashBackDir, 0.25f);
								}
							}
						}
						else
						{
							// if we impact next frame, we'll mark a slash mark
							client->ps.saber[saberNum].blade[bladeNum].trail.haveOldPos[i] = qtrue;
						}
					}
				}

				// stash point so we can connect-the-dots later
				VectorCopy(trace.endpos, client->ps.saber[saberNum].blade[bladeNum].trail.oldPos[i]);
				VectorCopy(trace.plane.normal, client->ps.saber[saberNum].blade[bladeNum].trail.oldNormal[i]);

				if (!i && trace.contents & (CONTENTS_SOLID | CONTENTS_TERRAIN | CONTENTS_SHOTCLIP))
				{
					//Now that we don't let the blade go through walls, we need to shorten the blade when it hits one
					cent->gent->client->ps.saber[saberNum].blade[bladeNum].length = cent->gent->client->ps.saber[
						saberNum].blade[bladeNum].length * trace.fraction;
						//this will stop damage from going through walls
						if (cent->gent->client->ps.saber[saberNum].blade[bladeNum].length <= 0.1f)
						{
							//SIGH... hack so it doesn't play the saber turn-on sound that plays when you first turn the saber on (assumed when saber is active but length is zero)
							cent->gent->client->ps.saber[saberNum].blade[bladeNum].length = 0.1f;
							//FIXME: may go through walls still??
						}
				}
			}
			else
			{
				cent->gent->client->ps.saberEventFlags &= ~SEF_INWATER;
				if (client->ps.saber[saberNum].blade[bladeNum].trail.haveOldPos[i])
				{
					if (!no_marks)
					{
						if (!WP_SaberBladeUseSecondBladeStyle(&client->ps.saber[saberNum], bladeNum) && !(client->ps.
							saber[saberNum].saberFlags2 & SFL2_NO_WALL_MARKS)
							|| WP_SaberBladeUseSecondBladeStyle(&client->ps.saber[saberNum], bladeNum) && !(client->ps
								.
								saber[saberNum].saberFlags2 & SFL2_NO_WALL_MARKS2))
						{
							// Hmmm, no impact this frame.
						}
					}
				}
				// we aren't impacting, so turn off our mark tracking mechanism
				client->ps.saber[saberNum].blade[bladeNum].trail.haveOldPos[i] = qfalse;
			}
		}
	}

	if (!client->ps.saber[saberNum].blade[bladeNum].active && client->ps.saber[saberNum].blade[bladeNum].length <= 0)
	{
		return;
	}

	qboolean no_dlight = qfalse;
	if (client->ps.saber[saberNum].numBlades >= 3 ||
		!WP_SaberBladeUseSecondBladeStyle(&client->ps.saber[saberNum], bladeNum) &&
		client->ps.saber[saberNum].saberFlags2 & SFL2_NO_DLIGHT ||
		WP_SaberBladeUseSecondBladeStyle(&client->ps.saber[saberNum], bladeNum) &&
		client->ps.saber[saberNum].saberFlags2 & SFL2_NO_DLIGHT2)
	{
		no_dlight = qtrue;
	}

	if (cg_SFXSabers.integer == 0)
	{
		if (!WP_SaberBladeUseSecondBladeStyle(&client->ps.saber[saberNum], bladeNum) &&
			client->ps.saber[saberNum].trailStyle < 2 ||
			WP_SaberBladeUseSecondBladeStyle(&client->ps.saber[saberNum], bladeNum) &&
			client->ps.saber[saberNum].trailStyle2 < 2)
		{
			//okay to draw the trail
			saberTrail_t* saber_trail = &client->ps.saber[saberNum].blade[bladeNum].trail;

			if (cent->currentState.userInt3 & 1 << FLAG_ATTACKFAKE)
			{
				//attack faking, have a longer saber trail
				saber_trail->duration *= 2.0f;
			}

			if (cent->currentState.userInt3 & 1 << FLAG_FATIGUED)
			{
				//fatigued players have slightly shorter saber trails since they're moving slower.
				saber_trail->duration *= 0.5f;
			}

			// if we happen to be timescaled or running in a high framerate situation, we don't want to flood
			//	the system with very small trail slices...but perhaps doing it by distance would yield better results?
			if (saber_trail->lastTime > cg.time)
			{
				saber_trail->lastTime = cg.time;
			}
			if (cg.time > saber_trail->lastTime + 2 && saber_trail->inAction) // 2ms
			{
				if (saber_trail->inAction && cg.time < saber_trail->lastTime + 300)
					// if we have a stale segment, don't draw until we have a fresh one
				{
					vec3_t rgb1 = { 255, 255, 255 };

					if (cent->gent->client->ps.saber[saberNum].type != SABER_SITH_SWORD &&
						(WP_SaberBladeUseSecondBladeStyle(&client->ps.saber[saberNum], bladeNum) ||
							client->ps.saber[saberNum].trailStyle != 1) &&
						(!WP_SaberBladeUseSecondBladeStyle(&client->ps.saber[saberNum], bladeNum) ||
							client->ps.saber[saberNum].trailStyle2 != 1))
					{
						switch (client->ps.saber[saberNum].blade[bladeNum].color)
						{
						case SABER_RED:
							VectorSet(rgb1, 255.0f, 0.0f, 0.0f);
							break;
						case SABER_ORANGE:
							VectorSet(rgb1, 255.0f, 64.0f, 0.0f);
							break;
						case SABER_YELLOW:
							VectorSet(rgb1, 255.0f, 255.0f, 0.0f);
							break;
						case SABER_GREEN:
							VectorSet(rgb1, 0.0f, 255.0f, 0.0f);
							break;
						case SABER_BLUE:
							VectorSet(rgb1, 0.0f, 64.0f, 255.0f);
							break;
						case SABER_PURPLE:
							VectorSet(rgb1, 220.0f, 0.0f, 255.0f);
							break;
						case SABER_LIME:
							VectorSet(rgb1, 0.0f, 255.0f, 0.0f);
							break;
						case SABER_BLACK:
							VectorSet(rgb1, 0.0f, 0.0f, 0.0f);
							break;
						case SABER_WHITE:
							VectorSet(rgb1, 1.0f, 1.0f, 1.0f);
							break;
						default: //SABER_RGB
							VectorSet(rgb1, client->ps.saber[saberNum].blade[bladeNum].color & 0xff,
								client->ps.saber[saberNum].blade[bladeNum].color >> 8 & 0xff,
								client->ps.saber[saberNum].blade[bladeNum].color >> 16 & 0xff);
							break;
						}
					}

					const float diff = cg.time - saber_trail->lastTime;

					// I'm not sure that clipping this is really the best idea
					if (diff <= SABER_TRAIL_TIME * 2)
					{
						// build a quad
						auto fx = new CTrail;

						float duration = 0.0f;

						if (cent->gent->client->ps.saber[saberNum].type == SABER_SITH_SWORD ||
							!WP_SaberBladeUseSecondBladeStyle(&client->ps.saber[saberNum], bladeNum) &&
							client->ps.saber[saberNum].trailStyle == 1 ||
							WP_SaberBladeUseSecondBladeStyle(&client->ps.saber[saberNum], bladeNum) &&
							client->ps.saber[saberNum].trailStyle2 == 1)
						{
							fx->mShader = cgs.media.swordTrailShader;
							duration = saber_trail->duration / 2.0f; // stay around twice as long
							VectorSet(rgb1, 32.0f, 32.0f, 32.0f); // make the sith sword trail pretty faint
						}
						else if (client->ps.saber[saberNum].blade[bladeNum].color == SABER_BLACK)
						{
							fx->mShader = cgs.media.blackSaberBlurShader;
							duration = saber_trail->duration / (PM_InKataAnim(cg.snap->ps.torsoAnim) ? 20.0f : 5.0f);
						}
						else if (cent->gent->client->ps.saber[saberNum].type == SABER_UNSTABLE
							|| cent->gent->client->ps.saber[saberNum].type == SABER_STAFF_UNSTABLE
							|| cent->gent->client->ps.saber[saberNum].type == SABER_STAFF_ELECTROSTAFF
							|| cent->gent->client->ps.saber[saberNum].type == SABER_SINGLE_KYLO_REN)
						{
							fx->mShader = cgs.media.unstableBlurShader;
							duration = saber_trail->duration / (PM_InKataAnim(cg.snap->ps.torsoAnim) ? 20.0f : 5.0f);
						}
						else
						{
							fx->mShader = cgs.media.saberBlurShader;
							duration = saber_trail->duration / (PM_InKataAnim(cg.snap->ps.torsoAnim) ? 20.0f : 5.0f);
						}

						const float old_alpha = 1.0f - diff / duration;

						// Go from new muzzle to new end...then to old end...back down to old muzzle...finally
						//	connect back to the new muzzle...this is our trail quad
						VectorCopy(org, fx->mVerts[0].origin);
						VectorMA(end, 3.0f, axis[0], fx->mVerts[1].origin);

						VectorCopy(saber_trail->tip, fx->mVerts[2].origin);
						VectorCopy(saber_trail->base, fx->mVerts[3].origin);

						// New muzzle
						VectorCopy(rgb1, fx->mVerts[0].rgb);
						fx->mVerts[0].alpha = 255.0f;

						fx->mVerts[0].ST[0] = 0.0f;
						fx->mVerts[0].ST[1] = 0.99f;
						fx->mVerts[0].destST[0] = 0.99f;
						fx->mVerts[0].destST[1] = 0.99f;

						// new tip
						VectorCopy(rgb1, fx->mVerts[1].rgb);
						fx->mVerts[1].alpha = 255.0f;

						fx->mVerts[1].ST[0] = 0.0f;
						fx->mVerts[1].ST[1] = 0.0f;
						fx->mVerts[1].destST[0] = 0.99f;
						fx->mVerts[1].destST[1] = 0.0f;

						// old tip
						VectorCopy(rgb1, fx->mVerts[2].rgb);
						fx->mVerts[2].alpha = 255.0f;

						fx->mVerts[2].ST[0] = 0.99f - old_alpha; // NOTE: this just happens to contain the value I want
						fx->mVerts[2].ST[1] = 0.0f;
						fx->mVerts[2].destST[0] = 0.99f + fx->mVerts[2].ST[0];
						fx->mVerts[2].destST[1] = 0.0f;

						// old muzzle
						VectorCopy(rgb1, fx->mVerts[3].rgb);
						fx->mVerts[3].alpha = 255.0f;

						fx->mVerts[3].ST[0] = 0.99f - old_alpha; // NOTE: this just happens to contain the value I want
						fx->mVerts[3].ST[1] = 0.99f;
						fx->mVerts[3].destST[0] = 0.99f + fx->mVerts[2].ST[0];
						fx->mVerts[3].destST[1] = 0.99f;
						CEffect* base_fx = fx;
						FX_AddPrimitive(&base_fx, duration);
					}
				}

				// we must always do this, even if we aren't active..otherwise we won't know where to pick up from
				VectorCopy(org, saber_trail->base);
				VectorMA(end, 3.0f, axis[0], saber_trail->tip);
				saber_trail->lastTime = cg.time;
			}
		}

		if (cent->gent->client->ps.saber[saberNum].type == SABER_SITH_SWORD)
		{
			// don't need to do nuthin else
			return;
		}

		if (!WP_SaberBladeUseSecondBladeStyle(&client->ps.saber[saberNum], bladeNum) &&
			client->ps.saber[saberNum].saberFlags2 & SFL2_NO_BLADE ||
			WP_SaberBladeUseSecondBladeStyle(&client->ps.saber[saberNum], bladeNum) &&
			client->ps.saber[saberNum].saberFlags2 & SFL2_NO_BLADE2)
		{
			//don't draw a blade
			if (!no_dlight)
			{
				//but still do dlight
				CG_DoSaberLight(&client->ps.saber[saberNum]);
			}
			return;
		}

		if (cent->gent->client->ps.saber[saberNum].type == SABER_UNSTABLE ||
			cent->gent->client->ps.saber[saberNum].type == SABER_STAFF_UNSTABLE ||
			cent->gent->client->ps.saber[saberNum].type == SABER_STAFF_ELECTROSTAFF ||
			cent->gent->client->ps.saber[saberNum].type == SABER_SINGLE_KYLO_REN)
		{
			CG_DoSaberUnstable(org, axis[0], length, client->ps.saber[saberNum].blade[bladeNum].lengthMax,
				client->ps.saber[saberNum].blade[bladeNum].radius,
				client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
				static_cast<qboolean>(no_dlight == qfalse));
		}
		else if (cent->currentState.powerups & 1 << PW_CLOAKED ||
			cent->currentState.powerups & 1 << PW_UNCLOAKING)
		{
			CG_DoCloakedSaber(org, axis[0], length, client->ps.saber[saberNum].blade[bladeNum].lengthMax,
				client->ps.saber[saberNum].blade[bladeNum].radius,
				client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
				static_cast<qboolean>(no_dlight == qfalse));
		}
		else
		{
			CG_DoSaber(org, axis[0], length, client->ps.saber[saberNum].blade[bladeNum].lengthMax,
				client->ps.saber[saberNum].blade[bladeNum].radius,
				client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
				static_cast<qboolean>(no_dlight == qfalse));
		}
	}
	else
	{
		saberTrail_t* saber_trail = &client->ps.saber[saberNum].blade[bladeNum].trail;
		saber_trail->duration = 0;

		if (saber_trail->lastTime > cg.time)
		{
			saber_trail->lastTime = cg.time;
		}

		if (!saber_trail->base || !saber_trail->tip || !saber_trail->dualtip || !saber_trail->dualbase || !saber_trail->lastTime)
		{
			VectorCopy(org, saber_trail->base);
			VectorMA(end, -1.5f, axis[0], saber_trail->tip);
			VectorCopy(saber_trail->tip, saber_trail->dualtip);
			VectorCopy(saber_trail->base, saber_trail->dualbase);
			saber_trail->lastTime = cg.time;
			saber_trail->inAction = cg.time;
			return;
		}
		if (cg.time > saber_trail->lastTime)
		{
			vec3_t dir0 = {}, dir1 = {}, dir2 = {};

			VectorCopy(saber_trail->base, saber_trail->dualbase);
			VectorCopy(saber_trail->tip, saber_trail->dualtip);

			VectorCopy(org, saber_trail->base);
			VectorMA(end, -1.5f, axis[0], saber_trail->tip);

			VectorSubtract(saber_trail->dualtip, saber_trail->tip, dir0);
			VectorSubtract(saber_trail->dualbase, saber_trail->base, dir1);
			VectorSubtract(saber_trail->dualtip, saber_trail->dualbase, dir2);

			float dirlen0 = VectorLength(dir0);
			float dirlen1 = VectorLength(dir1);
			const float dirlen2 = VectorLength(dir2);

			if (saberMoveData[client->ps.saberMove].trailLength == 0)
			{
				dirlen0 *= 0.5f;
				dirlen1 *= 0.3f;
			}
			else
			{
				dirlen0 *= 1.0f;
				dirlen1 *= 0.5f;
			}

			float lagscale = cg.time - saber_trail->lastTime;
			lagscale = 1 - lagscale * 3 / 200;

			if (lagscale < 0.1f)
				lagscale = 0.1f;

			VectorNormalize(dir0);
			VectorNormalize(dir1);

			VectorMA(saber_trail->tip, dirlen0 * lagscale, dir0, saber_trail->dualtip);
			VectorMA(saber_trail->base, dirlen1 * lagscale, dir1, saber_trail->dualbase);
			VectorSubtract(saber_trail->dualtip, saber_trail->dualbase, dir1);
			VectorNormalize(dir1);

			VectorMA(saber_trail->dualbase, dirlen2, dir1, saber_trail->dualtip);

			saber_trail->lastTime = cg.time;
		}

		vec3_t rgb1 = { 255.0f, 255.0f, 255.0f };

		switch (client->ps.saber[saberNum].blade[bladeNum].color)
		{
		case SABER_RED:
			VectorSet(rgb1, 255.0f, 0.0f, 0.0f);
			break;
		case SABER_ORANGE:
			VectorSet(rgb1, 253.0f, 125.0f, 80.0f);
			break;
		case SABER_YELLOW:
			VectorSet(rgb1, 250.0f, 250.0f, 160.0f);
			break;
		case SABER_GREEN:
			VectorSet(rgb1, 100.0f, 240.0f, 100.0f);
			break;
		case SABER_PURPLE:
			VectorSet(rgb1, 196.0f, 0.0f, 196.0f);
			break;
		case SABER_BLUE:
			VectorSet(rgb1, 0.0f, 0.0f, 255.0f);
			break;
		case SABER_CUSTOM:
			VectorSet(rgb1, 0.92f, 0.24f, 0.72f);
			break;
		case SABER_LIME:
			VectorSet(rgb1, 100.0f, 240.0f, 100.0f);
			break;
		case SABER_BLACK:
			VectorSet(rgb1, 255.0f, 255.0f, 255.0f);
			break;
		default: //SABER_RGB
			VectorSet(rgb1, client->ps.saber[saberNum].blade[bladeNum].color & 0xff,
				client->ps.saber[saberNum].blade[bladeNum].color >> 8 & 0xff,
				client->ps.saber[saberNum].blade[bladeNum].color >> 16 & 0xff);
			break;
		}

		auto fx = new CTrail;

		VectorCopy(saber_trail->base, fx->mVerts[0].origin);
		VectorCopy(saber_trail->tip, fx->mVerts[1].origin);
		VectorCopy(saber_trail->dualtip, fx->mVerts[2].origin);
		VectorCopy(saber_trail->dualbase, fx->mVerts[3].origin);

		if (cg_SFXSabers.integer < 1)
		{
			if (cent->gent->client->ps.saber[saberNum].type == SABER_UNSTABLE ||
				cent->gent->client->ps.saber[saberNum].type == SABER_STAFF_UNSTABLE ||
				cent->gent->client->ps.saber[saberNum].type == SABER_STAFF_ELECTROSTAFF ||
				cent->gent->client->ps.saber[saberNum].type == SABER_SINGLE_KYLO_REN)
			{
				CG_DoSaberUnstable(org, axis[0], length, client->ps.saber[saberNum].blade[bladeNum].lengthMax,
					client->ps.saber[saberNum].blade[bladeNum].radius,
					client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
					static_cast<qboolean>(no_dlight == qfalse));
			}
			else if (cent->currentState.powerups & 1 << PW_CLOAKED ||
				cent->currentState.powerups & 1 << PW_UNCLOAKING)
			{
				CG_DoCloakedSaber(org, axis[0], length, client->ps.saber[saberNum].blade[bladeNum].lengthMax,
					client->ps.saber[saberNum].blade[bladeNum].radius,
					client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
					static_cast<qboolean>(no_dlight == qfalse));
			}
			else
			{
				CG_DoSaber(org, axis[0], length, client->ps.saber[saberNum].blade[bladeNum].lengthMax,
					client->ps.saber[saberNum].blade[bladeNum].radius,
					client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
					static_cast<qboolean>(!no_dlight));
			}
		}
		else if (!(cent->gent->client->ps.saber[saberNum].type == SABER_SITH_SWORD || client->ps.saber[saberNum].saberFlags2 & SFL2_NO_BLADE))
		{
			switch (cg_SFXSabers.integer)
			{
			case 1:
				if (cent->gent->client->ps.saber[saberNum].type == SABER_UNSTABLE ||
					cent->gent->client->ps.saber[saberNum].type == SABER_STAFF_UNSTABLE ||
					cent->gent->client->ps.saber[saberNum].type == SABER_STAFF_ELECTROSTAFF ||
					cent->gent->client->ps.saber[saberNum].type == SABER_SINGLE_KYLO_REN)
				{
					CG_DoTFASaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_THIN || cent->gent->client->ps.saber[
					saberNum].type == SABER_STAFF_THIN)
				{
					CG_DoEp3Saber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_SFX || cent->gent->client->ps.saber[
					saberNum].type == SABER_STAFF_SFX)
				{
					CG_DoSFXSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_CUSTOMSFX)
				{
					CG_DoCustomSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->currentState.powerups & 1 << PW_CLOAKED || cent->currentState.powerups & 1 <<
					PW_UNCLOAKING)
				{
					CG_DoCloakedSaber(org, axis[0], length, client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_DUAL_GRIE || cent->gent->client->ps.saber[
					saberNum].type == SABER_DUAL_GRIE4)
				{
					CG_DoBattlefrontSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip,
						saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else
				{
					CG_DoBattlefrontSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip,
						saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				break;
			case 2:
				if (cent->gent->client->ps.saber[saberNum].type == SABER_UNSTABLE ||
					cent->gent->client->ps.saber[saberNum].type == SABER_STAFF_UNSTABLE ||
					cent->gent->client->ps.saber[saberNum].type == SABER_STAFF_ELECTROSTAFF ||
					cent->gent->client->ps.saber[saberNum].type == SABER_SINGLE_KYLO_REN)
				{
					CG_DoTFASaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_THIN || cent->gent->client->ps.saber[
					saberNum].type == SABER_STAFF_THIN)
				{
					CG_DoEp3Saber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_SFX || cent->gent->client->ps.saber[
					saberNum].type == SABER_STAFF_SFX)
				{
					CG_DoSFXSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_CUSTOMSFX)
				{
					CG_DoCustomSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->currentState.powerups & 1 << PW_CLOAKED || cent->currentState.powerups & 1 <<
					PW_UNCLOAKING)
				{
					CG_DoCloakedSaber(org, axis[0], length, client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_DUAL_GRIE || cent->gent->client->ps.saber[
					saberNum].type == SABER_DUAL_GRIE4)
				{
					CG_DoBattlefrontSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip,
						saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else
				{
					CG_DoSFXSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				break;
			case 3:
				if (cent->gent->client->ps.saber[saberNum].type == SABER_UNSTABLE ||
					cent->gent->client->ps.saber[saberNum].type == SABER_STAFF_UNSTABLE ||
					cent->gent->client->ps.saber[saberNum].type == SABER_STAFF_ELECTROSTAFF ||
					cent->gent->client->ps.saber[saberNum].type == SABER_SINGLE_KYLO_REN)
				{
					CG_DoTFASaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_THIN || cent->gent->client->ps.saber[
					saberNum].type == SABER_STAFF_THIN)
				{
					CG_DoEp3Saber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_SFX || cent->gent->client->ps.saber[
					saberNum].type == SABER_STAFF_SFX)
				{
					CG_DoSFXSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_CUSTOMSFX)
				{
					CG_DoCustomSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->currentState.powerups & 1 << PW_CLOAKED || cent->currentState.powerups & 1 <<
					PW_UNCLOAKING)
				{
					CG_DoCloakedSaber(org, axis[0], length, client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_DUAL_GRIE || cent->gent->client->ps.saber[
					saberNum].type == SABER_DUAL_GRIE4)
				{
					CG_DoBattlefrontSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip,
						saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else
				{
					CG_DoEp1Saber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				break;
			case 4:
				if (cent->gent->client->ps.saber[saberNum].type == SABER_UNSTABLE ||
					cent->gent->client->ps.saber[saberNum].type == SABER_STAFF_UNSTABLE ||
					cent->gent->client->ps.saber[saberNum].type == SABER_STAFF_ELECTROSTAFF ||
					cent->gent->client->ps.saber[saberNum].type == SABER_SINGLE_KYLO_REN)
				{
					CG_DoTFASaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_THIN || cent->gent->client->ps.saber[
					saberNum].type == SABER_STAFF_THIN)
				{
					CG_DoEp3Saber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_SFX || cent->gent->client->ps.saber[
					saberNum].type == SABER_STAFF_SFX)
				{
					CG_DoSFXSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_CUSTOMSFX)
				{
					CG_DoCustomSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->currentState.powerups & 1 << PW_CLOAKED || cent->currentState.powerups & 1 <<
					PW_UNCLOAKING)
				{
					CG_DoCloakedSaber(org, axis[0], length, client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_DUAL_GRIE || cent->gent->client->ps.saber[
					saberNum].type == SABER_DUAL_GRIE4)
				{
					CG_DoBattlefrontSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip,
						saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else
				{
					CG_DoEp2Saber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				break;
			case 5:
				if (cent->gent->client->ps.saber[saberNum].type == SABER_UNSTABLE ||
					cent->gent->client->ps.saber[saberNum].type == SABER_STAFF_UNSTABLE ||
					cent->gent->client->ps.saber[saberNum].type == SABER_STAFF_ELECTROSTAFF ||
					cent->gent->client->ps.saber[saberNum].type == SABER_SINGLE_KYLO_REN)
				{
					CG_DoTFASaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_THIN || cent->gent->client->ps.saber[
					saberNum].type == SABER_STAFF_THIN)
				{
					CG_DoEp3Saber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_SFX || cent->gent->client->ps.saber[
					saberNum].type == SABER_STAFF_SFX)
				{
					CG_DoSFXSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_CUSTOMSFX)
				{
					CG_DoCustomSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->currentState.powerups & 1 << PW_CLOAKED || cent->currentState.powerups & 1 <<
					PW_UNCLOAKING)
				{
					CG_DoCloakedSaber(org, axis[0], length, client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_DUAL_GRIE || cent->gent->client->ps.saber[
					saberNum].type == SABER_DUAL_GRIE4)
				{
					CG_DoBattlefrontSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip,
						saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else
				{
					CG_DoEp3Saber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				break;
			case 6:
				if (cent->gent->client->ps.saber[saberNum].type == SABER_UNSTABLE ||
					cent->gent->client->ps.saber[saberNum].type == SABER_STAFF_UNSTABLE ||
					cent->gent->client->ps.saber[saberNum].type == SABER_STAFF_ELECTROSTAFF ||
					cent->gent->client->ps.saber[saberNum].type == SABER_SINGLE_KYLO_REN)
				{
					CG_DoTFASaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_THIN || cent->gent->client->ps.saber[
					saberNum].type == SABER_STAFF_THIN)
				{
					CG_DoEp3Saber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_SFX || cent->gent->client->ps.saber[
					saberNum].type == SABER_STAFF_SFX)
				{
					CG_DoSFXSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_CUSTOMSFX)
				{
					CG_DoCustomSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->currentState.powerups & 1 << PW_CLOAKED || cent->currentState.powerups & 1 <<
					PW_UNCLOAKING)
				{
					CG_DoCloakedSaber(org, axis[0], length, client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_DUAL_GRIE || cent->gent->client->ps.saber[
					saberNum].type == SABER_DUAL_GRIE4)
				{
					CG_DoBattlefrontSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip,
						saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else
				{
					CG_DoOTSaber(fx->mVerts[0].origin, fx->mVerts[1].origin, fx->mVerts[2].origin, fx->mVerts[3].origin,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(client->ps.saber[saberNum].numBlades < 3 && !(client->ps.saber[
							saberNum].saberFlags2 &
							SFL2_NO_DLIGHT)));
				}
				break;
			case 7:
				if (cent->gent->client->ps.saber[saberNum].type == SABER_UNSTABLE ||
					cent->gent->client->ps.saber[saberNum].type == SABER_STAFF_UNSTABLE ||
					cent->gent->client->ps.saber[saberNum].type == SABER_STAFF_ELECTROSTAFF ||
					cent->gent->client->ps.saber[saberNum].type == SABER_SINGLE_KYLO_REN)
				{
					CG_DoTFASaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_THIN || cent->gent->client->ps.saber[
					saberNum].type == SABER_STAFF_THIN)
				{
					CG_DoEp3Saber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_SFX || cent->gent->client->ps.saber[
					saberNum].type == SABER_STAFF_SFX)
				{
					CG_DoSFXSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_CUSTOMSFX)
				{
					CG_DoCustomSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->currentState.powerups & 1 << PW_CLOAKED || cent->currentState.powerups & 1 <<
					PW_UNCLOAKING)
				{
					CG_DoCloakedSaber(org, axis[0], length, client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_DUAL_GRIE || cent->gent->client->ps.saber[
					saberNum].type == SABER_DUAL_GRIE4)
				{
					CG_DoBattlefrontSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip,
						saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else
				{
					CG_DoTFASaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				break;
			case 8:
				if (cent->gent->client->ps.saber[saberNum].type == SABER_UNSTABLE ||
					cent->gent->client->ps.saber[saberNum].type == SABER_STAFF_UNSTABLE ||
					cent->gent->client->ps.saber[saberNum].type == SABER_STAFF_ELECTROSTAFF ||
					cent->gent->client->ps.saber[saberNum].type == SABER_SINGLE_KYLO_REN)
				{
					CG_DoTFASaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_THIN || cent->gent->client->ps.saber[
					saberNum].type == SABER_STAFF_THIN)
				{
					CG_DoEp3Saber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_SFX || cent->gent->client->ps.saber[
					saberNum].type == SABER_STAFF_SFX)
				{
					CG_DoSFXSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_CUSTOMSFX)
				{
					CG_DoCustomSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->currentState.powerups & 1 << PW_CLOAKED || cent->currentState.powerups & 1 <<
					PW_UNCLOAKING)
				{
					CG_DoCloakedSaber(org, axis[0], length, client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else if (cent->gent->client->ps.saber[saberNum].type == SABER_DUAL_GRIE || cent->gent->client->ps.saber[
					saberNum].type == SABER_DUAL_GRIE4)
				{
					CG_DoBattlefrontSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip,
						saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				else
				{
					CG_DoCustomSaber(saber_trail->base, saber_trail->tip, saber_trail->dualtip, saber_trail->dualbase,
						client->ps.saber[saberNum].blade[bladeNum].lengthMax,
						client->ps.saber[saberNum].blade[bladeNum].radius,
						client->ps.saber[saberNum].blade[bladeNum].color, renderfx,
						static_cast<qboolean>(no_dlight == qfalse));
				}
				break;
			default:;
			}
		}

		if (cg.time > saber_trail->inAction)
		{
			saber_trail->inAction = cg.time;

			if (cent->gent->client->ps.saber[saberNum].type == SABER_SITH_SWORD || client->ps.saber[saberNum].trailStyle == 1)
			{
				fx->mShader = cgs.media.swordTrailShader;
				VectorSet(rgb1, 32.0f, 32.0f, 32.0f); // make the sith sword trail pretty faint
			}
			else
			{
				fx->mShader = cgs.media.sfxSaberTrailShader;
			}
			fx->SetFlags(FX_USE_ALPHA);

			// New muzzle
			VectorCopy(rgb1, fx->mVerts[0].rgb);
			fx->mVerts[0].alpha = 255.0f;

			fx->mVerts[0].ST[0] = 0.0f;
			fx->mVerts[0].ST[1] = 4.0f;
			fx->mVerts[0].destST[0] = 4.0f;
			fx->mVerts[0].destST[1] = 4.0f;

			// new tip
			VectorCopy(rgb1, fx->mVerts[1].rgb);
			fx->mVerts[1].alpha = 255.0f;

			fx->mVerts[1].ST[0] = 0.0f;
			fx->mVerts[1].ST[1] = 0.0f;
			fx->mVerts[1].destST[0] = 4.0f;
			fx->mVerts[1].destST[1] = 0.0f;

			// old tip
			VectorCopy(rgb1, fx->mVerts[2].rgb);
			fx->mVerts[2].alpha = 255.0f;

			fx->mVerts[2].ST[0] = 4.0f;
			fx->mVerts[2].ST[1] = 0.0f;
			fx->mVerts[2].destST[0] = 4.0f;
			fx->mVerts[2].destST[1] = 0.0f;

			// old muzzle
			VectorCopy(rgb1, fx->mVerts[3].rgb);
			fx->mVerts[3].alpha = 255.0f;

			fx->mVerts[3].ST[0] = 4.0f;
			fx->mVerts[3].ST[1] = 4.0f;
			fx->mVerts[3].destST[0] = 4.0f;
			fx->mVerts[3].destST[1] = 4.0f;

			CEffect* base_fx = fx;
			FX_AddPrimitive(&base_fx, 0);
		}

		if (client->ps.saber[saberNum].saberFlags2 & SFL2_NO_BLADE)
		{
			if (!no_dlight)
			{
				CG_DoSaberLight(&client->ps.saber[saberNum]);
			}
		}
	}
}

void CG_AddSaberBlade(const centity_t* cent, centity_t* scent, const int renderfx, const int modelIndex,
	vec3_t origin, vec3_t angles)
{
	//FIXME: if this is a dropped saber, it could be possible that it's the second saber?
	if (cent->gent->client)
	{
		for (int i = 0; i < cent->gent->client->ps.saber[0].numBlades; i++)
		{
			CG_AddSaberBladeGo(cent, scent, renderfx, modelIndex, origin, angles, 0, i);
		}
		if (cent->gent->client->ps.saber[0].numBlades > 2)
		{
			// add blended light
			CG_DoSaberLight(&cent->gent->client->ps.saber[0]);
		}
	}
}

//--------------- END SABER STUFF --------

/*
 ================
 CG_GetSelfLegAnimPoint
 ================
 */
 //Get the point in the leg animation and return a percentage of the current point in the anim between 0 and the total anim length (0.0f - 1.0f)
// the view entity may have no gent / ghoul2 model (cameras, right after loading)
static bool CG_ViewEntityHasModel()
{
	if (!cg.snap || cg.snap->ps.viewEntity < 0 || cg.snap->ps.viewEntity >= MAX_GENTITIES)
	{
		return false;
	}
	const gentity_t* gent = cg_entities[cg.snap->ps.viewEntity].gent;
	return gent && gent->playerModel >= 0 && gent->playerModel < gent->ghoul2.size();
}

/*
================
CG_GetSelfLegAnimPoint
================
*/
//Get the point in the leg animation and return a percentage of the current point in the anim between 0 and the total anim length (0.0f - 1.0f)
static float CG_GetSelfLegAnimPoint()
{
	float current = 0.0f;
	int end = 0;
	int start = 0;
	if (!CG_ViewEntityHasModel())
	{
		return 0.0f;
	}
	if (!!gi.G2API_GetBoneAnimIndex(&
		cg_entities[cg.snap->ps.viewEntity].gent->ghoul2[cg_entities[cg.snap->ps.viewEntity]
		.gent->playerModel],
		cg_entities[cg.snap->ps.viewEntity].gent->rootBone,
		level.time,
		&current,
		&start,
		&end,
		nullptr,
		nullptr,
		nullptr))
	{
		const float percent_complete = end != start ? (current - start) / (end - start) : 0.0f;

		return percent_complete;
	}

	return 0.0f;
}

/*
================
CG_GetSelfTorsoAnimPoint

================
*/
//Get the point in the torso animation and return a percentage of the current point in the anim between 0 and the total anim length (0.0f - 1.0f)
static float CG_GetSelfTorsoAnimPoint()
{
	float current = 0.0f;
	int end = 0;
	int start = 0;
	if (!CG_ViewEntityHasModel())
	{
		return 0.0f;
	}
	if (!!gi.G2API_GetBoneAnimIndex(&
		cg_entities[cg.snap->ps.viewEntity].gent->ghoul2[cg_entities[cg.snap->ps.viewEntity]
		.gent->playerModel],
		cg_entities[cg.snap->ps.viewEntity].gent->lowerLumbarBone,
		level.time,
		&current,
		&start,
		&end,
		nullptr,
		nullptr,
		nullptr))
	{
		const float percent_complete = end != start ? (current - start) / (end - start) : 0.0f;

		return percent_complete;
	}

	return 0.0f;
}

/*
===============
SmoothTrueView

Purpose:  Uses the currently setup model-based First Person View to calculation the final viewangles.  Features the
following:
1.  Simulates allowable eye movement by makes a deadzone around the inputed viewangles vs the desired
viewangles of cg.refdef.viewangles
2.  Prevents the sudden view flipping during moves where your camera is suppose to flip 360 on the pitch (x)
pitch (x) axis.
===============
*/

static void SmoothTrueView(vec3_t eye_angles)
{
	const float leg_anim_point = CG_GetSelfLegAnimPoint();
	const float torso_anim_point = CG_GetSelfTorsoAnimPoint();

	qboolean eye_range = qtrue;
	qboolean use_ref_def = qfalse;
	qboolean did_special = qfalse;

	//Rolls
	if (cg_trueroll.integer)
	{
		if (cg.snap->ps.legsAnim == BOTH_WALL_RUN_LEFT
			|| cg.snap->ps.legsAnim == BOTH_WALL_RUN_RIGHT
			|| cg.snap->ps.legsAnim == BOTH_WALL_RUN_LEFT_STOP
			|| cg.snap->ps.legsAnim == BOTH_WALL_RUN_RIGHT_STOP
			|| cg.snap->ps.legsAnim == BOTH_WALL_RUN_LEFT_FLIP
			|| cg.snap->ps.legsAnim == BOTH_WALL_RUN_RIGHT_FLIP
			|| cg.snap->ps.legsAnim == BOTH_WALL_FLIP_LEFT
			|| cg.snap->ps.legsAnim == BOTH_WALL_FLIP_RIGHT)
		{
			//Roll moves that look good with eye range
			eye_range = qtrue;
			did_special = qtrue;
		}
		else if (cg_trueroll.integer == 1)
		{
			//Use simple roll for the more complicated rolls
			if (cg.snap->ps.legsAnim == BOTH_FLIP_L
				|| cg.snap->ps.legsAnim == BOTH_ROLL_L)
			{
				//Left rolls
				VectorCopy(cg.refdefViewAngles, eye_angles);
				eye_angles[2] += AngleNormalize180(360 - 360 * leg_anim_point);
				AngleNormalize180(eye_angles[2]);
				eye_range = qfalse;
				did_special = qtrue;
			}
			else if (cg.snap->ps.legsAnim == BOTH_FLIP_R
				|| cg.snap->ps.legsAnim == BOTH_ROLL_R)
			{
				//Right rolls
				VectorCopy(cg.refdefViewAngles, eye_angles);
				eye_angles[2] += AngleNormalize180(360 * leg_anim_point);
				AngleNormalize180(eye_angles[2]);
				eye_range = qfalse;
				did_special = qtrue;
			}
		}
		else
		{
			//You're here because you're using cg_trueroll.integer == 2
			if (cg.snap->ps.legsAnim == BOTH_FLIP_L
				|| cg.snap->ps.legsAnim == BOTH_ROLL_L
				|| cg.snap->ps.legsAnim == BOTH_FLIP_R
				|| cg.snap->ps.legsAnim == BOTH_ROLL_R)
			{
				//Roll animation, lock the eyemovement
				eye_range = qfalse;
				did_special = qtrue;
			}
		}
	}
	else if (cg.snap->ps.legsAnim == BOTH_WALL_RUN_LEFT
		|| cg.snap->ps.legsAnim == BOTH_WALL_RUN_RIGHT
		|| cg.snap->ps.legsAnim == BOTH_WALL_RUN_LEFT_STOP
		|| cg.snap->ps.legsAnim == BOTH_WALL_RUN_RIGHT_STOP
		|| cg.snap->ps.legsAnim == BOTH_WALL_RUN_LEFT_FLIP
		|| cg.snap->ps.legsAnim == BOTH_WALL_RUN_RIGHT_FLIP
		|| cg.snap->ps.legsAnim == BOTH_WALL_FLIP_LEFT
		|| cg.snap->ps.legsAnim == BOTH_WALL_FLIP_RIGHT
		|| cg.snap->ps.legsAnim == BOTH_FLIP_L
		|| cg.snap->ps.legsAnim == BOTH_ROLL_L
		|| cg.snap->ps.legsAnim == BOTH_FLIP_R
		|| cg.snap->ps.legsAnim == BOTH_ROLL_R)
	{
		//you don't want rolling so use cg.refdef.viewangles as the view
		use_ref_def = qtrue;
	}

	//Flips
	if (cg_trueflip.integer)
	{
		if (cg.snap->ps.legsAnim == BOTH_WALL_FLIP_BACK1)
		{
			//Flip moves that look good with the eyemovement locked
			eye_range = qfalse;
			did_special = qtrue;
		}
		else if (cg_trueflip.integer == 1)
		{
			//Use simple flip for the more complicated flips
			if (cg.snap->ps.legsAnim == BOTH_FLIP_F
				|| cg.snap->ps.legsAnim == BOTH_FLIP_F2
				|| cg.snap->ps.legsAnim == BOTH_ROLL_F
				|| cg.snap->ps.legsAnim == BOTH_ROLL_F1
				|| cg.snap->ps.legsAnim == BOTH_ROLL_F2)
			{
				//forward flips
				VectorCopy(cg.refdefViewAngles, eye_angles);
				eye_angles[0] += AngleNormalize180(360 * leg_anim_point);
				AngleNormalize180(eye_angles[0]);
				eye_range = qfalse;
				did_special = qtrue;
			}
			else if (cg.snap->ps.legsAnim == BOTH_FLIP_B
				|| cg.snap->ps.legsAnim == BOTH_ROLL_B
				|| cg.snap->ps.legsAnim == BOTH_FLIP_BACK1
				|| cg.snap->ps.legsAnim == BOTH_FLIP_BACK2)
			{
				//back flips
				VectorCopy(cg.refdefViewAngles, eye_angles);
				eye_angles[0] += AngleNormalize180(360 - 360 * leg_anim_point);
				AngleNormalize180(eye_angles[0]);
				eye_range = qfalse;
				did_special = qtrue;
			}
		}
		else
		{
			//You're here because you're using cg_trueflip.integer = 2
			if (cg.snap->ps.legsAnim == BOTH_FLIP_F
				|| cg.snap->ps.legsAnim == BOTH_FLIP_F2
				|| cg.snap->ps.legsAnim == BOTH_ROLL_F
				|| cg.snap->ps.legsAnim == BOTH_ROLL_F1
				|| cg.snap->ps.legsAnim == BOTH_ROLL_F2
				|| cg.snap->ps.legsAnim == BOTH_FLIP_B
				|| cg.snap->ps.legsAnim == BOTH_ROLL_B
				|| cg.snap->ps.legsAnim == BOTH_FLIP_BACK1
				|| cg.snap->ps.legsAnim == BOTH_FLIP_BACK2
				|| cg.snap->ps.legsAnim == BOTH_FLIP_BACK3)
			{
				//Flip animation and using cg_trueflip.integer = 2, lock the eyemovement
				eye_range = qfalse;
				did_special = qtrue;
			}
		}
	}
	else if (cg.snap->ps.legsAnim == BOTH_WALL_FLIP_BACK1
		|| cg.snap->ps.legsAnim == BOTH_FLIP_F
		|| cg.snap->ps.legsAnim == BOTH_FLIP_F2
		|| cg.snap->ps.legsAnim == BOTH_ROLL_F
		|| cg.snap->ps.legsAnim == BOTH_ROLL_F1
		|| cg.snap->ps.legsAnim == BOTH_ROLL_F2
		|| cg.snap->ps.legsAnim == BOTH_FLIP_B
		|| cg.snap->ps.legsAnim == BOTH_ROLL_B
		|| cg.snap->ps.legsAnim == BOTH_FLIP_BACK1
		|| cg.snap->ps.legsAnim == BOTH_FLIP_BACK2
		|| cg.snap->ps.legsAnim == BOTH_FLIP_BACK3)
	{
		//you don't want flipping so use cg.refdef.viewangles as the view
		use_ref_def = qtrue;
	}

	if (cg_truespin.integer)
	{
		if (cg_truespin.integer == 1)
		{
			//Do a simulated Spin for the more complicated spins
			if (cg.snap->ps.torsoAnim == BOTH_T1_TL_BR
				|| cg.snap->ps.torsoAnim == BOTH_T1__L_BR
				|| cg.snap->ps.torsoAnim == BOTH_T1__L__R
				|| cg.snap->ps.torsoAnim == BOTH_T1_BL_BR
				|| cg.snap->ps.torsoAnim == BOTH_T1_BL__R
				|| cg.snap->ps.torsoAnim == BOTH_T1_BL_TR
				|| cg.snap->ps.torsoAnim == BOTH_T2__L_BR
				|| cg.snap->ps.torsoAnim == BOTH_T2_BL_BR
				|| cg.snap->ps.torsoAnim == BOTH_T2_BL__R
				|| cg.snap->ps.torsoAnim == BOTH_T3__L_BR
				|| cg.snap->ps.torsoAnim == BOTH_T3_BL_BR
				|| cg.snap->ps.torsoAnim == BOTH_T3_BL__R
				|| cg.snap->ps.torsoAnim == BOTH_T4__L_BR
				|| cg.snap->ps.torsoAnim == BOTH_T4_BL_BR
				|| cg.snap->ps.torsoAnim == BOTH_T4_BL__R
				|| cg.snap->ps.torsoAnim == BOTH_T5_TL_BR
				|| cg.snap->ps.torsoAnim == BOTH_T5__L_BR
				|| cg.snap->ps.torsoAnim == BOTH_T5__L__R
				|| cg.snap->ps.torsoAnim == BOTH_T5_BL_BR
				|| cg.snap->ps.torsoAnim == BOTH_T5_BL__R
				|| cg.snap->ps.torsoAnim == BOTH_T5_BL_TR
				|| cg.snap->ps.torsoAnim == BOTH_ATTACK_BACK
				|| cg.snap->ps.torsoAnim == BOTH_CROUCHATTACKBACK1
				|| cg.snap->ps.torsoAnim == BOTH_BUTTERFLY_LEFT
				//This technically has 2 spins and seems to have been labeled wrong
				|| cg.snap->ps.legsAnim == BOTH_FJSS_TR_BL)
			{
				//Left Spins
				VectorCopy(cg.refdefViewAngles, eye_angles);
				eye_angles[1] += AngleNormalize180(360 - 360 * torso_anim_point);
				AngleNormalize180(eye_angles[1]);
				eye_range = qfalse;
				did_special = qtrue;
			}
			else if (cg.snap->ps.torsoAnim == BOTH_T1_BR_BL
				|| cg.snap->ps.torsoAnim == BOTH_T1__R__L
				|| cg.snap->ps.torsoAnim == BOTH_T1__R_BL
				|| cg.snap->ps.torsoAnim == BOTH_T1_TR_BL
				|| cg.snap->ps.torsoAnim == BOTH_T1_BR_TL
				|| cg.snap->ps.torsoAnim == BOTH_T1_BR__L
				|| cg.snap->ps.torsoAnim == BOTH_T2_BR__L
				|| cg.snap->ps.torsoAnim == BOTH_T2_BR_BL
				|| cg.snap->ps.torsoAnim == BOTH_T2__R_BL
				|| cg.snap->ps.torsoAnim == BOTH_T3_BR__L
				|| cg.snap->ps.torsoAnim == BOTH_T3_BR_BL
				|| cg.snap->ps.torsoAnim == BOTH_T3__R_BL
				|| cg.snap->ps.torsoAnim == BOTH_T4_BR__L
				|| cg.snap->ps.torsoAnim == BOTH_T4_BR_BL
				|| cg.snap->ps.torsoAnim == BOTH_T4__R_BL
				|| cg.snap->ps.torsoAnim == BOTH_T5_BR_BL
				|| cg.snap->ps.torsoAnim == BOTH_T5__R__L
				|| cg.snap->ps.torsoAnim == BOTH_T5__R_BL
				|| cg.snap->ps.torsoAnim == BOTH_T5_TR_BL
				|| cg.snap->ps.torsoAnim == BOTH_T5_BR_TL
				|| cg.snap->ps.torsoAnim == BOTH_T5_BR__L
				//This technically has 2 spins
				|| cg.snap->ps.legsAnim == BOTH_BUTTERFLY_RIGHT
				//This technically has 2 spins and seems to have been labeled wrong
				|| cg.snap->ps.legsAnim == BOTH_FJSS_TL_BR)
			{
				//Right Spins
				VectorCopy(cg.refdefViewAngles, eye_angles);
				eye_angles[1] += AngleNormalize180(360 * torso_anim_point);
				AngleNormalize180(eye_angles[1]);
				eye_range = qfalse;
				did_special = qtrue;
			}
		}
		else
		{
			//You're here because you're using cg_truespin.integer == 2
			if (PM_SpinningSaberAnim(cg.snap->ps.torsoAnim)
				&& cg.snap->ps.torsoAnim != BOTH_JUMPFLIPSLASHDOWN1
				&& cg.snap->ps.torsoAnim != BOTH_JUMPFLIPSTABDOWN)
			{
				//Flip animation and using cg_trueflip.integer = 2, lock the eyemovement
				eye_range = qfalse;
				did_special = qtrue;
			}
		}
	}
	else if (PM_SpinningSaberAnim(cg.snap->ps.torsoAnim)
		&& cg.snap->ps.torsoAnim != BOTH_JUMPFLIPSLASHDOWN1
		&& cg.snap->ps.torsoAnim != BOTH_JUMPFLIPSTABDOWN)
	{
		//you don't want spinning so use cg.refdef.viewangles as the view
		use_ref_def = qtrue;
	}
	else if (cg.snap->ps.legsAnim == BOTH_JUMPATTACK6)
	{
		use_ref_def = qtrue;
	}
	else if (cg.snap->ps.legsAnim == BOTH_GRIEVOUS_LUNGE)
	{
		use_ref_def = qtrue;
	}

	//Prevent camera flicker while landing.
	if ((cg.snap->ps.legsAnim == BOTH_LAND1 || cg.snap->ps.legsAnim == BOTH_LAND1_MAUL || cg.snap->ps.legsAnim == BOTH_LAND1_VADER || cg.snap->ps.legsAnim == BOTH_LAND1_YODA)
		|| cg.snap->ps.legsAnim == BOTH_LAND2
		|| cg.snap->ps.legsAnim == BOTH_LAND3
		|| cg.snap->ps.legsAnim == BOTH_LANDBACK1
		|| cg.snap->ps.legsAnim == BOTH_LANDLEFT1
		|| cg.snap->ps.legsAnim == BOTH_LANDRIGHT1)
	{
		use_ref_def = qtrue;
	}

	//Prevent the camera flicker while switching to the saber.
	if ((cg.snap->ps.torsoAnim == BOTH_STAND2TO1 || cg.snap->ps.torsoAnim == BOTH_STAND2TO1_CAL || cg.snap->ps.torsoAnim == BOTH_STAND2TO1_MAUL || cg.snap->ps.torsoAnim == BOTH_STAND2TO1_VADER || cg.snap->ps.torsoAnim == BOTH_STAND2TO1_YODA)
		|| (cg.snap->ps.torsoAnim == BOTH_STAND1TO2 || cg.snap->ps.torsoAnim == BOTH_S1_S6_GRIEV || cg.snap->ps.torsoAnim == BOTH_STAND1TO2_CAL || cg.snap->ps.torsoAnim == BOTH_STAND1TO2_MAUL || cg.snap->ps.torsoAnim == BOTH_STAND1TO2_VADER || cg.snap->ps.torsoAnim == BOTH_STAND1TO2_YODA)
		|| (cg.snap->ps.torsoAnim == BOTH_S1_S7 || cg.snap->ps.torsoAnim == BOTH_S1_S7_CAL || cg.snap->ps.torsoAnim == BOTH_S1_S7_MAUL)
		|| (cg.snap->ps.torsoAnim == BOTH_S7_S1 || cg.snap->ps.torsoAnim == BOTH_S7_S1_MAUL)
		|| (cg.snap->ps.torsoAnim == BOTH_S1_S6 || cg.snap->ps.torsoAnim == BOTH_S1_S6_MAUL)
		|| (cg.snap->ps.torsoAnim == BOTH_S6_S1 || cg.snap->ps.torsoAnim == BOTH_S6_S1_MAUL)
		|| cg.snap->ps.torsoAnim == BOTH_DOOKU_FULLDRAW
		|| cg.snap->ps.torsoAnim == BOTH_DOOKU_SMALLDRAW
		|| cg.snap->ps.torsoAnim == BOTH_SABER_IGNITION
		|| cg.snap->ps.torsoAnim == BOTH_SABER_IGNITION_JFA
		|| cg.snap->ps.torsoAnim == BOTH_SABER_BACKHAND_IGNITION
		|| cg.snap->ps.torsoAnim == BOTH_GRIEVOUS_SABERON)
	{
		use_ref_def = qtrue;
	}

	//special camera view for blue backstab
	if (cg.snap->ps.torsoAnim == BOTH_A2_STABBACK1 || cg.snap->ps.torsoAnim == BOTH_A2_STABBACK1B)
	{
		eye_range = qfalse;
		did_special = qtrue;
	}

	if (cg.snap->ps.torsoAnim == BOTH_JUMPFLIPSLASHDOWN1
		|| cg.snap->ps.torsoAnim == BOTH_JUMPFLIPSTABDOWN)
	{
		eye_range = qfalse;
		did_special = qtrue;
	}

	if (use_ref_def)
	{
		VectorCopy(cg.refdefViewAngles, eye_angles);
	}
	else
	{
		//Movement Roll dampener
		if (!did_special)
		{
			if (!cg_truemoveroll.integer)
			{
				eye_angles[2] = cg.refdefViewAngles[2];
			}
			else if (cg_truemoveroll.integer == 1)
			{
				//dampen the movement leaning
				eye_angles[2] *= .5;
			}
		}

		//eye movement
		if (eye_range)
		{
			//allow eye motion
			for (int i = 0; i < 2; i++)
			{
				int fov = 0;
				if (cg_truefov.integer)
				{
					fov = cg_truefov.value;
				}
				else
				{
					fov = cg_fov.value;
				}

				float ang_diff = eye_angles[i] - cg.refdefViewAngles[i];

				ang_diff = AngleNormalize180(ang_diff);
				if (fabs(ang_diff) > fov)
				{
					if (ang_diff < 0)
					{
						eye_angles[i] += fov;
					}
					else
					{
						eye_angles[i] -= fov;
					}
				}
				else
				{
					eye_angles[i] = cg.refdefViewAngles[i];
				}
				AngleNormalize180(eye_angles[i]);
			}
		}
	}
}

/*
===============
CG_Player

  FIXME: Extend this to be a render func for all multiobject entities in the game such that:

	You can have and stack multiple animated pieces (not just legs and torso)
	You can attach "bolt-ons" that either animate or don't (weapons, heads, borg pieces)
	You can attach any object to any tag on any object (weapon on the head, etc.)

	Basically, keep a list of objects:
		Root object (in this case, the legs) with this info:
			model
			skin
			effects
			scale
			if animated, frame or anim number
			drawn at origin and angle of master entity
		Animated objects, with this info:
			model
			skin
			effects
			scale
			frame or anim number
			object it's attached to
			tag to attach it's tag_parent to
			angle offset to attach it with
		Non-animated objects, with this info:
			model
			skin
			effects
			scale
			object it's attached to
			tag to attach it's tag_parent to
			angle offset to attach it with

  ALSO:
	Move the auto angle setting back up to the game
	Implement 3-axis scaling
	Implement alpha
	Implement tint
	Implement other effects (generic call effect at org and dir (or tag), with parms?)

===============
*/
extern qboolean G_GetRootSurfNameWithVariant(gentity_t* ent, const char* rootSurfName, char* return_surf_name,
	int return_size);
extern qboolean G_RagDoll(gentity_t* ent, vec3_t forcedAngles);
int cg_saberOnSoundTime[MAX_GENTITIES] = { 0 };
extern void CG_AddRadarEnt(const centity_t* cent);
extern qboolean CG_InFighter();
extern void CG_AddBracketedEnt(const centity_t* cent);
extern float CG_MachinegunSpinAngle(centity_t* cent);
extern vmCvar_t cg_SpinningBarrels;

// The Z6 rotary cannon in the hand of a Ghoul2 character (models/weapons2/z6_rotary/model.glm, G_CreateG2AttachedWeaponModel):
// its barrel bone spins while he fires and coasts down after (as MovieDuels; only the Z6 - the repeater never spins)
static void CG_Z6SpinBarrel(centity_t* cent)
{
	gentity_t* gent = cent->gent;
	if (!gent || cent->currentState.weapon != WP_Z6_ROTARY_CANNON || gent->weaponModel[0] < 0
		|| gent->weaponModel[0] >= gent->ghoul2.size())
	{
		return;
	}
	vec3_t angles = { 0.0f, 0.0f, 0.0f };
	// with these orientations YAW turns bone_barrel around the length of the barrels
	angles[YAW] = cg_SpinningBarrels.integer ? CG_MachinegunSpinAngle(cent) : 0.0f;
	gi.G2API_SetBoneAngles(&gent->ghoul2[gent->weaponModel[0]], "bone_barrel", angles, BONE_ANGLES_POSTMULT,
		POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, cg.time);

	// In first person true view (cg_trueguns 1) the hand pose holds the gun lower down: turn it 90 degrees and move it
	// so it lies in the palm like the other rifles (third person and other characters keep it as it is)
	CGhoul2Info* g2 = &gent->ghoul2[gent->weaponModel[0]];
	const qboolean trueView = cent->currentState.number == 0 && !cg.renderingThirdPerson && cg_trueguns.integer
		? qtrue : qfalse;
	static int rootSet = -1; // the weapon model that has the model_root override
	if (trueView)
	{
		rootSet = gent->weaponModel[0];
		constexpr vec3_t ang = { 90.0f, 0.0f, 0.0f };
		constexpr vec3_t ofs = { 3.0f, 0.0f, 2.0f };
		vec3_t axis[3] = {};
		AnglesToAxis(ang, axis);
		mdxaBone_t matrix = {};
		for (int i = 0; i < 3; i++)
		{
			matrix.matrix[i][0] = axis[0][i];
			matrix.matrix[i][1] = axis[1][i];
			matrix.matrix[i][2] = axis[2][i];
			matrix.matrix[i][3] = ofs[i];
		}
		gi.G2API_SetBoneAnglesMatrix(g2, "model_root", matrix, BONE_ANGLES_PREMULT, nullptr, 0, cg.time);
	}
	else if (cent->currentState.number == 0 && rootSet == gent->weaponModel[0])
	{
		rootSet = -1;
		gi.G2API_StopBoneAngles(g2, "model_root");
	}
}

// Dead droid wreck fx (DH 2026-11-12, item 353, cg_droidWreckFx 1, 0 = off): a dead remote or saber droid keeps
// smoking where it lies: a column of grey smoke puffs (particles with gfx/effects/jk_smoke5, the grass cut smoke's
// image) that grow as they rise, thick at first and thinner later, gone after 60 s; the first 30 s it also throws
// sparks. When the body is first seen dead it gets scorch marks (saber burn glow + burn mark, ghoul2 marks)
// that last as long as the smoke and a bit. cg_droidWreckFx 2 also prints debug lines (class, health) to the console.
// Called for every player/NPC body CG_Player draws (ghoul2 or not), right after G_RagDoll.
// Cheap: only dead droids of those classes in view (and within 3000 units), 4 particles about every 0.3-0.9 s each,
// one floor trace per puff. (2026-11-12 v2: the first version used blaster/smoke_bolton, which DH could not see.)
constexpr int DROID_WRECK_SMOKE_TIME = 60000;
constexpr int DROID_WRECK_SPARK_TIME = 30000; // DH 11:13: more sparks (was 10 s, one every 1.2-2.8 s)

// every droid class (DH 2026-11-16, was remote + saber droid only); same list as the game's G_IsDroidClass (NPC.cpp)
extern qboolean G_IsDroidClass(int npc_class);

static bool CG_DroidWreckClass(const int npc_class)
{
	return G_IsDroidClass(npc_class) != qfalse;
}
static void CG_DroidWreckMarks(gentity_t* gent, const vec3_t center, const float radius, const int count, const int life)
{
	for (int i = 0; i < count; i++)
	{
		// rays from above (a little off to the sides), so the marks land on the side the player sees
		vec3_t dir = { Q_flrand(-0.6f, 0.6f), Q_flrand(-0.6f, 0.6f), 1.0f };
		VectorNormalize(dir);
		vec3_t hit = {}, ray = {};
		VectorMA(center, radius, dir, hit);
		hit[0] += Q_flrand(-radius, radius) * 0.5f;
		hit[1] += Q_flrand(-radius, radius) * 0.5f;
		VectorScale(dir, -1.0f, ray);
		const qhandle_t shader = i & 1 ? cgs.media.bdecal_burnmark1 : cgs.media.bdecal_saberglowmark;
		if (!shader)
		{
			continue;
		}
		const float size = Q_flrand(0.3f, 0.45f) * radius;
		if (cg_com_rend2.integer == 0)
		{
			CG_AddGhoul2Mark(shader, size, hit, ray, gent->s.number, gent->client->ps.origin,
				gent->client->renderInfo.legsYaw, gent->ghoul2, gent->s.modelScale, life, 0, nullptr);
		}
		else
		{
			CG_AddGhoul2Mark_rend2(shader, size, hit, ray, gent->s.number, gent->client->ps.origin,
				gent->client->renderInfo.legsYaw, gent->ghoul2, gent->s.modelScale, life, 0, nullptr);
		}
	}
}

static void CG_DroidWreckFx(const centity_t* cent, const vec3_t origin)
{
	static vmCvar_t cg_droidWreckFx;
	static qboolean registered = qfalse;
	static int deadSince[MAX_GENTITIES], nextSmoke[MAX_GENTITIES], nextSpark[MAX_GENTITIES], nextDark[MAX_GENTITIES];
	static qboolean marked[MAX_GENTITIES];
	static int reported[MAX_GENTITIES]; // cg_droidWreckFx 2: last state printed, 0 none, 1 alive, 2 dead
	static qhandle_t smokeShader = 0;

	const int num = cent->currentState.number;
	gentity_t* gent = cent->gent;
	if (num <= 0 || num >= MAX_GENTITIES || !gent || !gent->client)
	{
		return;
	}
	static int mediaEpoch = 0;
	if (!registered)
	{
		cgi_Cvar_Register(&cg_droidWreckFx, "cg_droidWreckFx", "1", CVAR_ARCHIVE);
		registered = qtrue;
	}
	if (mediaEpoch != cg_mediaEpoch)
	{	// (2026-12-20) at the first use and again after a vid_restart: the old handle is another shader's then - the
		// smoke of every wreck was drawn with a lamp texture of the map, opaque squares, till the map was loaded anew
		mediaEpoch = cg_mediaEpoch;
		smokeShader = cgi_R_RegisterShader("gfx/effects/jk_smoke5");
	}
	static int cvarCheck = 0;
	if (cg.time - cvarCheck >= 500 || cg.time < cvarCheck)
	{
		cvarCheck = cg.time;
		cgi_Cvar_Update(&cg_droidWreckFx);
	}
	const bool wreck_class = CG_DroidWreckClass(gent->client->NPC_class);
	if (cg_droidWreckFx.integer > 1)
	{
		// debug: say what this body is whenever a droid of those classes, or any dead body, changes state
		const int state = gent->health > 0 ? 1 : 2;
		if ((wreck_class || state == 2) && reported[num] != state)
		{
			reported[num] = state;
			CG_Printf("droid wreck fx: entity %d class %d health %d ghoul2 %d %s\n", num, gent->client->NPC_class,
				gent->health, static_cast<int>(gent->ghoul2.size()), wreck_class ? "(remote/saber droid)" : "");
		}
	}
	if (!wreck_class)
	{
		return;
	}
	if (gent->health > 0 || deadSince[num] > cg.time)
	{
		// alive (or a save loaded back in time): forget the last body in this slot
		deadSince[num] = 0;
		marked[num] = qfalse;
		if (gent->health > 0)
		{
			return;
		}
	}
	if (!cg_droidWreckFx.integer)
	{
		return;
	}
	if (!deadSince[num])
	{
		deadSince[num] = cg.time;
		nextSmoke[num] = cg.time + Q_irand(100, 400);
		nextSpark[num] = cg.time + Q_irand(300, 900);
		nextDark[num] = cg.time + Q_irand(100, 300);
		if (cg_droidWreckFx.integer > 1)
		{
			CG_Printf("droid wreck fx: entity %d starts smoking\n", num);
		}
	}
	const int age = cg.time - deadSince[num];
	if (age > DROID_WRECK_SMOKE_TIME)
	{
		return;
	}

	if (DistanceSquared(origin, cg.refdef.vieworg) > 3000.0f * 3000.0f)
	{
		return;
	}
	const bool remote = gent->client->NPC_class == CLASS_REMOTE;
	const float radius = remote ? 10.0f : 24.0f;

	// where it lies: the floor below the model origin, the smoke starts a little above it
	vec3_t start = {}, end = {}, spot = {};
	VectorCopy(origin, start);
	start[2] += 8.0f;
	VectorCopy(start, end);
	end[2] -= 96.0f;
	trace_t tr;
	CG_Trace(&tr, start, vec3_origin, vec3_origin, end, num, MASK_SOLID);
	VectorCopy(tr.endpos, spot);
	spot[2] += remote ? 6.0f : 10.0f;

	if (!marked[num] && gent->ghoul2.size())
	{
		marked[num] = qtrue;
		CG_DroidWreckMarks(gent, spot, radius, remote ? 2 : 4, DROID_WRECK_SMOKE_TIME - age + 15000);
	}

	if (smokeShader && cg.time >= nextSmoke[num])
	{
		// a puff every 0.3 s at first, every 0.9 s at the end; each puff is 4 particles that rise at different
		// speeds and grow, so together they make a soft column
		nextSmoke[num] = cg.time + 300 + age / 100 + Q_irand(0, 150);
		const float thick = 1.0f - 0.6f * static_cast<float>(age) / DROID_WRECK_SMOKE_TIME;
		const float scale = remote ? 0.6f : 1.0f;
		vec3_t puff = {};
		VectorCopy(spot, puff);
		puff[0] += Q_flrand(-0.4f, 0.4f) * radius;
		puff[1] += Q_flrand(-0.4f, 0.4f) * radius;
		for (int k = 0; k < 4; k++)
		{
			const vec3_t vel = { Q_flrand(-3.0f, 3.0f), Q_flrand(-3.0f, 3.0f), 14.0f + k * 5.0f };
			const vec3_t accel = { 0.0f, 0.0f, 3.0f };
			const vec3_t grey = { 0.32f, 0.31f, 0.3f };
			FX_AddParticle(-1, puff, vel, accel, 0.0f, (4.0f + k) * scale, (16.0f + k * 4.0f) * scale, 0.0f,
				(0.55f - k * 0.07f) * thick, 0.0f, 0.0f, grey, grey, 0.0f, Q_flrand(0.0f, 360.0f), Q_flrand(-25.0f, 25.0f),
				vec3_origin, vec3_origin, 0.0f, 0, 0, 3000 + k * 300, smokeShader,
				FX_ALPHA_LINEAR | FX_SIZE_LINEAR | FX_USE_ALPHA);
		}
	}
	if (cg.time >= nextDark[num])
	{
		// darker smoke in the column (DH 2026-11-12 11:05: the grey puffs alone were hard to see): the black
		// volumetric smoke the Deadly Sight head smoke uses, about every 1-2 s
		nextDark[num] = cg.time + 900 + age / 60 + Q_irand(0, 300);
		const vec3_t up = { 0.0f, 0.0f, 1.0f };
		theFxScheduler.PlayEffect("volumetric/black_smoke", spot, up);
	}
	if (age < DROID_WRECK_SPARK_TIME && cg.time >= nextSpark[num])
	{
		// sparks every 0.3-0.8 s at first, every 0.9-1.4 s by the end, 1-3 at a time from different spots
		nextSpark[num] = cg.time + Q_irand(300, 800) + age / 50;
		const int count = Q_irand(1, 3);
		for (int k = 0; k < count; k++)
		{
			vec3_t spark = {}, dir = { Q_flrand(-1.0f, 1.0f), Q_flrand(-1.0f, 1.0f), Q_flrand(0.3f, 1.0f) };
			VectorNormalize(dir);
			VectorMA(spot, radius * Q_flrand(0.3f, 0.7f), dir, spark);
			theFxScheduler.PlayEffect("sparks/spark_nosnd", spark, dir);
		}
	}
}

// ---------------------------------------------------------------------------------------------------------------
// FOOT IK (DH 2026-12-01): a figure's feet sit on the ground under them.
//   cg_footIK 1 (0 = off: Raven's five slope poses as before), cg_footIKMove 1 (also while he walks / runs),
//   cg_footIKTilt 1 (the foot lies along a slope), cg_footIKRange, cg_footIKDebug.
// The animation takes the ground to be flat, at the bottom of the bounding box. On stairs, a slope or a ledge the
// box rests on its highest point and the feet hang in the air over the lower ground - or stick in the higher.
// (Raven's answer, bg_pmove.cpp PM_AdjustStandAnimForSlope, picks one of five pre-made leg poses - standing only,
// for a few stand clips, not for the gun stances.) Here, every frame: the ground under each foot is traced (world
// and things that stand still, no bodies), and the renderer is given numbers (BONE_FOOT_IK, CBoneCache in
// tr_ghoul2.cpp): how far the pelvis comes down - to the lower ground; arms, guns, the saber and the cloth's bones
// hang on it and come along, the figure's origin and box stay - how far each ankle is raised against the
// animation - by what its own ground is higher - and the ground's normal under each foot. The renderer bends the
// legs on the animation's own pose (a solver here would only see the bones of the last render, its own correction
// in them). Eased in and out (160 ms), smoothed; the numbers die 300 ms after they were given, nothing stays on a
// body, a saved game or a cut-off limb.
//   STANDING (a stand / stance clip, still): the ground is looked for at spots held while he stands. A foot whose
//     ground changes by a step (an NPC turning on a step's edge) takes a small step: an arc on top of the change.
//     The pelvis comes down to the lower ground, but not so far that the foot on the higher ground had to be raised
//     by more than FOOTIK_STAND_MAX_LIFT (cg_footIKStandLift; a step's height: both feet stand - with less the
//     lower foot hangs the rest in the air). The pelvis rolls towards the foot that stands higher
//     (at most FOOTIK_MAX_HIP_ROLL degrees), the spine takes the roll back.
//   A stand clip while he still slides (he has just stopped) counts as moving - or the IK went out and came in again
//     within a third of a second: up he came and sank back.
//   LEAN (walking / running, cg_footIKLean): he leans into the slope under his way, forward up a flight of stairs or
//     a slope, back down it - running more than walking (cg_footIKLeanScale for trying).
//   WALKING / RUNNING (cg_footIKMove): every frame. The pelvis goes to the ground under his MIDDLE - the foot that
//     passes under him carries him; taken as the mean of five places along his way, a flight of steps is the ramp
//     he climbs then and not a saw - lower when the ground falls away ahead of him (down a flight of stairs), and
//     never so low that a foot that stands had to be raised by more than FOOTIK_MOVE_MAX_LIFT: no leg folds. The
//     pelvis' height is kept in the WORLD - a step up of the box does not reach it. An ankle is raised by what its
//     ground - under it and a little ahead of it - is higher. Up and down only - no foot is held in its place.
//     cg_footIKRunDrop 0 .. 1: how much of the pelvis' way down he takes while he RUNS; cg_footIKMoveLift: the most
//     an ankle is raised while he walks / runs.
// In SP the game shares the model with the drawing: hits on the legs, kicks and the saber's place follow the pose.
// Off: first-person view of the player, cutscenes, the dead and ragdolls, held / gripped / riding / frozen figures,
// ducking, standing on something that moves, clips that are neither a stand nor a walk / run, skeletons of their
// own (rancor, wampa, droids ...).
// ---------------------------------------------------------------------------------------------------------------
extern qboolean PM_StandingAnim(int anim);
extern qboolean PM_StandingidleAnim(int anim);
extern qboolean PM_StandingAtReadyAnim(int anim);
extern qboolean PM_GunStancePoseAnim(int anim);
extern qboolean PM_GunStanceTimedAnim(int anim);
extern qboolean PM_InSlopeAnim(int anim);
extern qboolean PM_SaberStanceAnim(int anim);
extern qboolean PM_WalkingAnim(int anim);
extern qboolean PM_RunningAnim(int anim);
extern qboolean g_standard_humanoid(gentity_t* self);
extern qboolean G_ClassHasBadBones(int npc_class);

static vmCvar_t cg_footIK;
static vmCvar_t cg_footIKMove;
static vmCvar_t cg_footIKTilt;
static vmCvar_t cg_footIKRange;
static vmCvar_t cg_footIKDebug;
static vmCvar_t cg_footIKRunDrop;
static vmCvar_t cg_footIKMoveLift;
static vmCvar_t cg_footIKStandLift;
static vmCvar_t cg_footIKLean;
static vmCvar_t cg_footIKLeanScale;

constexpr float FOOTIK_MAX_DROP = 18.0f;        // the pelvis comes down by at most this (a step is 18)
constexpr float FOOTIK_MAX_LIFT = 18.0f;        // an ankle is never raised by more than this
constexpr float FOOTIK_STAND_MAX_LIFT = 18.0f;  // standing: an ankle is raised by at most this. (10 for an hour on 2.12.: the lower leg then
// hung straight in the air over a step of 16 - DH: "streckt das rechte Bein zu sehr durch".)
constexpr float FOOTIK_TRACE_UP = 20.0f;        // the ground is looked for from this far above the box's bottom
constexpr float FOOTIK_RATE = 10.0f;            // standing: how fast drop and lift follow, per second
constexpr float FOOTIK_SETTLE_RATE = 20.0f;     // ... in the first moment after he has stopped ...
constexpr int FOOTIK_SETTLE_MS = 300;           // ... this long: he settles while he stops, not after it
constexpr float FOOTIK_HIP_ROLL = 0.8f;         // standing: degrees the pelvis rolls per unit one ankle is raised more than the other
constexpr float FOOTIK_MAX_HIP_ROLL = 8.0f;     // ... at most
constexpr float FOOTIK_LEAN_PER_SLOPE = 28.0f;  // walking / running: degrees he leans into a slope of 1 (45 degrees)
constexpr float FOOTIK_MAX_LEAN = 15.0f;        // ... forward (up the slope) at most
constexpr float FOOTIK_MAX_LEAN_BACK = 8.0f;    // ... back (down it) at most
constexpr float FOOTIK_LEAN_SPEED = 220.0f;     // ... in full from this speed over the ground (running; walking has about 40 %)
constexpr float FOOTIK_LEAN_RATE = 6.0f;        // how fast roll and lean follow, per second
constexpr float FOOTIK_MOVE_DROP_RATE = 9.0f;   // walking / running: the pelvis coming up again
constexpr float FOOTIK_MOVE_DOWN_RATE = 12.0f;  // walking / running: the pelvis going down to lower ground
constexpr float FOOTIK_DOWN_SPEED = 90.0f;       // ... times his speed over the ground / this (at least 1: walking as it was) ...
constexpr float FOOTIK_DOWN_SPEED_MOST = 3.0f;   // ... at most this many times as fast (running down a flight of stairs)
constexpr float FOOTIK_MOVE_UP_RATE = 28.0f;    // walking / running: the pelvis coming up (in world height) ...
constexpr float FOOTIK_MOVE_UP_FAST = 40.0f;    // ... when it is lower than the feet allow
constexpr float FOOTIK_MOVE_LIFT_RATE = 45.0f;  // walking / running: an ankle going up
constexpr float FOOTIK_MOVE_SINK_RATE = 14.0f;  // walking / running: an ankle coming down again
constexpr float FOOTIK_LEAD_TIME = 0.07f;       // walking / running: a foot's ground is also looked for this far ahead of it (seconds)
constexpr float FOOTIK_LEAD_MAX = 14.0f;        // ... at most this far
constexpr float FOOTIK_SWING_SPEED = 30.0f;     // walking / running: a foot this much faster over the ground than the other swings
constexpr float FOOTIK_MOVE_RISE_RATE = 30.0f;  // walking / running: the pelvis coming up when it is lower than the feet allow
constexpr float FOOTIK_MOVE_MAX_LIFT = 9.0f;    // walking / running: an ankle is raised by at most this (with 18 the leg folds)
constexpr float FOOTIK_MOVE_RISE_SPEED = 0.7f;  // walking / running: the pelvis comes up at least this fast, times his speed over the ground ...
constexpr float FOOTIK_MOVE_RISE_MIN = 40.0f;   // ... and at least this, units per second
constexpr float FOOTIK_MOVE_SAG = 4.0f;         // walking / running: a step up leaves the pelvis at most this much under what the feet allow
constexpr float FOOTIK_LINE_STEP = 6.4f;        // walking / running: the ground under his middle is the mean of five places this far apart, along his way
constexpr float FOOTIK_LINE_AHEAD = 12.0f;      // walking / running: ground that falls away ahead of him counts as from this far ahead
constexpr float FOOTIK_TILT_RATE = 12.0f;       // how fast a foot's tilt follows
constexpr float FOOTIK_MAX_TILT = 35.0f;        // degrees
constexpr float FOOTIK_BLEND_MS = 160.0f;       // easing in / out
constexpr float FOOTIK_STILL_SPEED = 15.0f;     // "stands": slower than this
constexpr int FOOTIK_EDGE_MS = 80;              // standing: another ground height counts once it has held this long
constexpr int FOOTIK_AIR_GRACE_MS = 150;        // walking: this long in the air is still "on the ground"
constexpr float FOOTIK_STEP_JUMP = 6.0f;        // standing: a change of the ground of this much is a step ...
constexpr int FOOTIK_STEP_MS = 300;             // ... taken in this time ...
constexpr float FOOTIK_STEP_ARC = 4.0f;         // ... with the foot this much higher on the way

struct cgFootIK_t
{
	const void* info;	// the model instance this state belongs to
	int wantTime;		// cg.time it last qualified
	int lastTime;		// cg.time of the last update
	int debugTime;
	int groundTime;		// cg.time he last had ground under him
	float weight;		// 0 .. 1
	float drop;			// pelvis shift in use (<= 0)
	float lift[2];		// ankle lift in use (>= 0): left, right
	vec3_t normal[2];	// each foot's ground normal in use (world)
	int stepTime[2];	// standing: when this foot's ground last changed by a step
	float prevFoot[2][2];	// walking: where each foot was a frame ago (its own speed over the ground)
	int prevFootTime;
	float lastOriginZ;	// walking: his height a frame ago (a step up moves the box at once)
	int lastOriginTime;
	int lastMode;		// what the IK was for him a frame ago
	int standTime;		// cg.time he came to stand (from walking / running)
	float hipRoll;		// degrees in use: the pelvis' roll (the left hip up) ...
	float leanPitch;	// ... his lean forward ...
	float leanSide;		// ... and to his right
	float pelvisWorld;	// walking / running: the pelvis' height in the WORLD (the box's bottom + drop)
	float pelvisAim;	// ... and the first step of its smoothing
	qboolean worldKnown;
	qboolean sent;		// the renderer holds numbers of ours
	// the ground under each foot as accepted
	qboolean groundKnown;
	float spot[2][2];	// where each foot's ground is looked for (standing: held - the idle sway carries a foot over a step's edge and back)
	vec3_t spotOrigin;
	float spotYaw;
	int spotAnim;
	float ground[2];
	qboolean groundOk[2];
	vec3_t groundNormal[2];
	float cand[2];
	qboolean candOk[2];
	int candTime[2];
	qboolean groundBody[2];
	qboolean candBody[2];
	float rise;
};
static cgFootIK_t cg_footIkState[MAX_GENTITIES];
static const char* const cg_footIkAnkle[2] = { "ltalus", "rtalus" };
static const char* const cg_footIkPelvis = "pelvis";

static vec3_t cg_footIkBodyAngles[MAX_GENTITIES];
static vec3_t cg_footIkBodyOrigin[MAX_GENTITIES];
static int cg_footIkBodyDrawn[MAX_GENTITIES];
constexpr float FOOTIK_BODY_RISE = 16.0f;
constexpr float FOOTIK_BODY_RISE_RATE = 8.0f;
constexpr float FOOTIK_BODY_REACH = 56.0f;
constexpr float FOOTIK_BODY_FOOT = 2.0f;
constexpr int FOOTIK_BODY_MAX = 24;
constexpr int FOOTIK_BODY_BONES = 15;
constexpr int FOOTIK_BODY_PIECES = 13;

static const char* const cg_footIkBodyBone[FOOTIK_BODY_BONES] = {
	"pelvis", "thoracic", "cranium", "rhumerus", "rradius", "rhand", "lhumerus", "lradius", "lhand",
	"rfemurYZ", "rtibia", "rtalus", "lfemurYZ", "ltibia", "ltalus" };
extern int G_RagGoneEffectors(const gentity_t* ent);
static const int cg_footIkBodyEffector[FOOTIK_BODY_BONES] = {
	CRagDollParams::RE_PELVIS, CRagDollParams::RE_THORACIC, CRagDollParams::RE_CRANIUM, CRagDollParams::RE_RHUMEROUS,
	CRagDollParams::RE_RRADIUS, CRagDollParams::RE_RHAND, CRagDollParams::RE_LHUMEROUS, CRagDollParams::RE_LRADIUS,
	CRagDollParams::RE_LHAND, CRagDollParams::RE_RFEMURYZ, CRagDollParams::RE_RTIBIA, CRagDollParams::RE_RTALUS,
	CRagDollParams::RE_LFEMURYZ, CRagDollParams::RE_LTIBIA, CRagDollParams::RE_LTALUS };
static const struct
{
	int from, to;
	float radius;
} cg_footIkBodyPiece[FOOTIK_BODY_PIECES] = {
	{ 0, 1, 6.0f },{ 1, 2, 5.5f },{ 3, 6, 4.5f },
	{ 3, 4, 3.0f },{ 4, 5, 2.5f },{ 6, 7, 3.0f },{ 7, 8, 2.5f },
	{ 9, 10, 4.5f },{ 10, 11, 3.0f },{ 12, 13, 4.5f },{ 13, 14, 3.0f },
	{ 0, 9, 5.0f },{ 0, 12, 5.0f } };

struct cgFootIKBody_t
{
	int num;
	qboolean built;
	int pieces;
	float piece[FOOTIK_BODY_PIECES][7];
};
static cgFootIKBody_t cg_footIkBody[FOOTIK_BODY_MAX];
static int cg_footIkBodies = 0;
static int cg_footIkBodyTime = -1;

static void CG_FootIKBodyKeep(const int n, const vec3_t angles, const vec3_t origin)
{
	if (n >= 0 && n < MAX_GENTITIES)
	{
		VectorCopy(angles, cg_footIkBodyAngles[n]);
		VectorCopy(origin, cg_footIkBodyOrigin[n]);
		cg_footIkBodyDrawn[n] = cg.time;
	}
}

static void CG_FootIKBodyList()
{
	if (cg_footIkBodyTime == cg.time)
	{
		return;
	}
	cg_footIkBodyTime = cg.time;
	cg_footIkBodies = 0;
	for (int n = 0; n < MAX_GENTITIES && cg_footIkBodies < FOOTIK_BODY_MAX; n++)
	{
		const gentity_t* body = &g_entities[n];
		if (!body->inuse || !body->client || body->health > 0 || !body->ghoul2.IsValid()
			|| body->playerModel < 0 || body->playerModel >= static_cast<int>(body->ghoul2.size())
			|| cg_footIkBodyDrawn[n] <= 0 || cg.time < cg_footIkBodyDrawn[n] || cg.time - cg_footIkBodyDrawn[n] > 200)
		{
			continue;
		}
		cg_footIkBody[cg_footIkBodies].num = n;
		cg_footIkBody[cg_footIkBodies].built = qfalse;
		cg_footIkBodies++;
	}
}

static void CG_FootIKBodyBuild(cgFootIKBody_t& b)
{
	b.built = qtrue;
	b.pieces = 0;
	gentity_t* body = &g_entities[b.num];
	vec3_t bone[FOOTIK_BODY_BONES] = {};
	qboolean have[FOOTIK_BODY_BONES] = {};
	const int gone = G_RagGoneEffectors(body);
	for (int i = 0; i < FOOTIK_BODY_BONES; i++)
	{
		const int bolt = gi.G2API_AddBolt(&body->ghoul2[body->playerModel], cg_footIkBodyBone[i]);
		if (bolt < 0 || gone & cg_footIkBodyEffector[i])
		{
			continue;
		}
		mdxaBone_t m = {};
		gi.G2API_GetBoltMatrix(body->ghoul2, body->playerModel, bolt, &m, cg_footIkBodyAngles[b.num], cg_footIkBodyOrigin[b.num],
			cg.time, cgs.model_draw, body->s.modelScale);
		gi.G2API_GiveMeVectorFromMatrix(m, ORIGIN, bone[i]);
		have[i] = qtrue;
	}
	const float scale = body->s.modelScale[2] > 0.0f ? body->s.modelScale[2] : 1.0f;
	for (const auto& p : cg_footIkBodyPiece)
	{
		if (!have[p.from] || !have[p.to])
		{
			continue;
		}
		float* piece = b.piece[b.pieces++];
		VectorCopy(bone[p.from], piece);
		VectorCopy(bone[p.to], piece + 3);
		piece[6] = p.radius * scale;
	}
}

static qboolean CG_FootIKBodyTop(const int self, const float x, const float y, const float high, float* top)
{
	CG_FootIKBodyList();
	qboolean found = qfalse;
	for (int i = 0; i < cg_footIkBodies; i++)
	{
		cgFootIKBody_t& b = cg_footIkBody[i];
		if (b.num == self || fabsf(x - cg_footIkBodyOrigin[b.num][0]) > FOOTIK_BODY_REACH
			|| fabsf(y - cg_footIkBodyOrigin[b.num][1]) > FOOTIK_BODY_REACH)
		{
			continue;
		}
		if (!b.built)
		{
			CG_FootIKBodyBuild(b);
		}
		for (int k = 0; k < b.pieces; k++)
		{
			const float* piece = b.piece[k];
			const float dx = piece[3] - piece[0], dy = piece[4] - piece[1];
			const float len2 = dx * dx + dy * dy;
			float along = len2 > 0.01f ? ((x - piece[0]) * dx + (y - piece[1]) * dy) / len2 : 0.0f;
			along = along < 0.0f ? 0.0f : (along > 1.0f ? 1.0f : along);
			const float ox = x - (piece[0] + dx * along), oy = y - (piece[1] + dy * along);
			const float off = sqrtf(ox * ox + oy * oy) - FOOTIK_BODY_FOOT;
			const float radius = piece[6];
			if (off >= radius)
			{
				continue;
			}
			const float h = piece[2] + (piece[5] - piece[2]) * along + (off > 0.0f ? sqrtf(radius * radius - off * off) : radius);
			if (h > *top && h <= high)
			{
				*top = h;
				found = qtrue;
			}
		}
	}
	return found;
}

static void CG_FootIKGround(trace_t& tr, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end,
	const int num, qboolean& on_body)
{
	CG_Trace(&tr, start, mins, maxs, end, num, MASK_SOLID);
	on_body = qfalse;
	if (tr.startsolid || tr.allsolid)
	{
		return;
	}
	float top = tr.fraction < 1.0f ? tr.endpos[2] : end[2];
	if (CG_FootIKBodyTop(num, start[0], start[1], start[2], &top))
	{
		tr.fraction = start[2] > end[2] ? (start[2] - top) / (start[2] - end[2]) : 0.0f;
		tr.endpos[0] = start[0];
		tr.endpos[1] = start[1];
		tr.endpos[2] = top;
		VectorSet(tr.plane.normal, 0.0f, 0.0f, 1.0f);
		on_body = qtrue;
	}
}

// bg_pmove.cpp asks: does the foot IK put this figure's feet on the ground? (then no slope pose)
qboolean CG_FootIKActive(const int ent_num)
{
	if (ent_num < 0 || ent_num >= MAX_GENTITIES || !cg_footIK.integer)
	{
		return qfalse;
	}
	const cgFootIK_t& st = cg_footIkState[ent_num];
	return st.wantTime > 0 && cg.time >= st.wantTime && cg.time - st.wantTime < 250 ? qtrue : qfalse;
}

// the numbers for the renderer (z and the normals in model space; weight 0 = nothing from now on)
static void CG_FootIKSend(gentity_t* gent, const float weight, const float drop, const float lift_l, const float lift_r,
	const vec3_t normal_l, const vec3_t normal_r, const float hip_roll = 0.0f, const float lean_forward = 0.0f, const float lean_side = 0.0f,
	const qboolean debug_knee = qfalse)
{
	CGhoul2Info* info = &gent->ghoul2[gent->playerModel];
	mdxaBone_t m = {};
	m.matrix[0][0] = weight;
	m.matrix[1][0] = static_cast<float>(cg.time);
	m.matrix[2][3] = drop;
	m.matrix[0][2] = hip_roll; // degrees: the pelvis rolls (the left hip up), the spine takes it back
	m.matrix[1][2] = lean_forward;
	m.matrix[2][2] = lean_side; // to his right
	m.matrix[0][1] = debug_knee ? 1.0f : 0.0f; // the renderer prints a KNIE line per solved leg
	gi.G2API_SetBoneAnglesMatrix(info, cg_footIkPelvis, m, BONE_FOOT_IK, cgs.model_draw, 0, cg.time);
	m.matrix[0][2] = m.matrix[1][2] = m.matrix[2][2] = m.matrix[0][1] = 0.0f;
	m.matrix[2][0] = 1.0f; // an offset from the animation's ankle
	m.matrix[2][3] = lift_l;
	m.matrix[0][1] = normal_l[0];
	m.matrix[1][1] = normal_l[1];
	m.matrix[2][1] = normal_l[2];
	gi.G2API_SetBoneAnglesMatrix(info, cg_footIkAnkle[0], m, BONE_FOOT_IK, cgs.model_draw, 0, cg.time);
	m.matrix[2][3] = lift_r;
	m.matrix[0][1] = normal_r[0];
	m.matrix[1][1] = normal_r[1];
	m.matrix[2][1] = normal_r[2];
	gi.G2API_SetBoneAnglesMatrix(info, cg_footIkAnkle[1], m, BONE_FOOT_IK, cgs.model_draw, 0, cg.time);
}

// What is the foot IK for this figure now: 0 nothing, 1 he stands, 2 he walks / runs
static int CG_FootIKMode(const centity_t* cent, const cgFootIK_t& st)
{
	if (!cg_footIK.integer)
	{
		return 0;
	}
	gentity_t* gent = cent->gent;
	const gclient_t* client = gent->client;
	const playerState_t* ps = &client->ps;
	if (in_camera || gent->health <= 0 || client->isRagging || gent->s.eFlags & EF_NODRAW)
	{
		return 0; // cutscenes pose their figures on purpose; the dead lie
	}
	if (cent->currentState.number == 0 && !cg.renderingThirdPerson)
	{
		return 0; // his own eyes: the body under the camera stays as it is (the slope poses are off there too)
	}
	if (gent->flags & FL_NO_ANGLES || ps->stasisTime > cg.time || ps->stasisJediTime > cg.time)
	{
		return 0; // frozen
	}
	if (ps->pm_type != PM_NORMAL || ps->pm_flags & PMF_DUCKED)
	{
		return 0;
	}
	// (held, locked to a gun and riding figures are "on the ground" for the move code)
	if (ps->eFlags & EF_FORCE_GRIPPED || ps->eFlags & EF_FORCE_GRASPED || ps->eFlags & EF_HELD_BY_RANCOR
		|| ps->eFlags & EF_HELD_BY_WAMPA || ps->eFlags & EF_HELD_BY_SAND_CREATURE || ps->eFlags & EF_LOCKED_TO_WEAPON
		|| ps->eFlags & EF_IN_ATST || G_IsRidingVehicle(gent))
	{
		return 0;
	}
	if (gent->NPC && gent->NPC->behaviorState == BS_CINEMATIC)
	{
		return 0;
	}
	// rancor, wampa, droids, AT-ST ...: their own skeletons (some of them pass as "humanoid" by their file's name)
	if (!g_standard_humanoid(gent) || G_ClassHasBadBones(client->NPC_class) || client->NPC_class == CLASS_ATST
		|| client->NPC_class == CLASS_GALAKMECH || client->NPC_class == CLASS_VEHICLE)
	{
		return 0;
	}
	if (gent->footLBolt == -1 || gent->footRBolt == -1 || gent->ghoul2[gent->playerModel].animModelIndexOffset)
	{
		return 0; // no foot tags; a cutscene's own animation file (its root wanders out of the box)
	}
	if (cent->currentState.number != 0 && cg_footIKRange.value > 0.0f
		&& DistanceSquared(cg.refdef.vieworg, cent->lerpOrigin) > cg_footIKRange.value * cg_footIKRange.value)
	{
		return 0;
	}
	// A body lies still; it is ground for the foot IK.
	const int ground = ps->groundEntityNum;
	if (ground != ENTITYNUM_NONE && ground != ENTITYNUM_WORLD && ground >= 0 && ground < MAX_GENTITIES
		&& !(g_entities[ground].client && g_entities[ground].health <= 0))
	{
		const entityState_t* under = &cg_entities[ground].currentState;
		if (under->pos.trType != TR_STATIONARY || under->apos.trType != TR_STATIONARY)
		{
			return 0;
		}
	}
	const int legs = ps->legsAnim;
	const float speed_sq = ps->velocity[0] * ps->velocity[0] + ps->velocity[1] * ps->velocity[1];
	const qboolean stand_clip = PM_StandingAnim(legs) || PM_StandingidleAnim(legs) || PM_StandingAtReadyAnim(legs) || PM_SaberStanceAnim(legs)
		|| PM_GunStancePoseAnim(legs) || PM_GunStanceTimedAnim(legs) || PM_InSlopeAnim(legs) ? qtrue : qfalse;
	if (ground != ENTITYNUM_NONE && speed_sq <= FOOTIK_STILL_SPEED * FOOTIK_STILL_SPEED && fabsf(ps->velocity[2]) <= FOOTIK_STILL_SPEED
		&& stand_clip)
	{
		return 1;
	}
	// (a stand clip while he still slides: he has just stopped. With nothing for it the IK went out and came in again
	// within a third of a second - up he came to the box's height and sank back: "Wenn man auf Treppen laeuft und
	// stehen bleibt, sackt er ab", DH.)
	if (cg_footIKMove.integer && (PM_WalkingAnim(legs) || PM_RunningAnim(legs) || stand_clip))
	{
		// (down a flight of stairs he is in the air for a moment at every step)
		if (ground != ENTITYNUM_NONE
			|| st.groundTime > 0 && cg.time >= st.groundTime && cg.time - st.groundTime < FOOTIK_AIR_GRACE_MS && ps->velocity[2] > -300.0f)
		{
			return 2;
		}
		// DH 2026-12-02 ("Rueckwaerts die Treppe runterrennen: ... beide Fuesse in der Luft" - "mach das alles"): RUNNING
		// down a flight the box flies from step to step and is in the air longer than that. The IK went out and the
		// figure hung over the steps in its run clip (forward down the Mustafar stairs: both feet in the air in 40 % of
		// the frames, up to a quarter of a second at a time). In a walk / run clip, not rising and not falling fast, he
		// is still led down for as long as there is ground within the pelvis' reach under the box. (Off a real edge
		// there is none; a jump has its own clip.)
		if (ground == ENTITYNUM_NONE && ps->velocity[2] > -300.0f && ps->velocity[2] <= 20.0f && (PM_WalkingAnim(legs) || PM_RunningAnim(legs)))
		{
			const float bottom = cent->lerpOrigin[2] + gent->mins[2];
			const vec3_t start = { cent->lerpOrigin[0], cent->lerpOrigin[1], bottom + 2.0f };
			const vec3_t end = { cent->lerpOrigin[0], cent->lerpOrigin[1], bottom - FOOTIK_MAX_DROP - 6.0f };
			const vec3_t mins = { -4.0f, -4.0f, 0.0f }, maxs = { 4.0f, 4.0f, 1.0f };
			trace_t tr;
			CG_Trace(&tr, start, mins, maxs, end, cent->currentState.number, MASK_SOLID);
			if (!tr.startsolid && !tr.allsolid && tr.fraction < 1.0f)
			{
				return 2;
			}
		}
	}
	return 0;
}

static void CG_FootIK(const centity_t* cent, const float legs_yaw)
{
	static qboolean registered = qfalse;
	if (!registered)
	{
		cgi_Cvar_Register(&cg_footIK, "cg_footIK", "1", CVAR_ARCHIVE);
		cgi_Cvar_Register(&cg_footIKMove, "cg_footIKMove", "1", CVAR_ARCHIVE);
		cgi_Cvar_Register(&cg_footIKTilt, "cg_footIKTilt", "1", CVAR_ARCHIVE);
		cgi_Cvar_Register(&cg_footIKRange, "cg_footIKRange", "1500", CVAR_ARCHIVE);
		cgi_Cvar_Register(&cg_footIKDebug, "cg_footIKDebug", "0", 0);
		cgi_Cvar_Register(&cg_footIKRunDrop, "cg_footIKRunDrop", "1", 0);
		cgi_Cvar_Register(&cg_footIKMoveLift, "cg_footIKMoveLift", "9", 0);
		cgi_Cvar_Register(&cg_footIKStandLift, "cg_footIKStandLift", "18", 0);
		cgi_Cvar_Register(&cg_footIKLean, "cg_footIKLean", "1", CVAR_ARCHIVE);
		cgi_Cvar_Register(&cg_footIKLeanScale, "cg_footIKLeanScale", "1", 0);
		registered = qtrue;
	}
	if (!cent || !cent->gent || !cent->gent->client || !cent->gent->ghoul2.IsValid())
	{
		return;
	}
	gentity_t* gent = cent->gent;
	const int num = cent->currentState.number;
	if (num < 0 || num >= MAX_GENTITIES || gent->playerModel < 0 || gent->playerModel >= static_cast<int>(gent->ghoul2.size()))
	{
		return;
	}
	if (num == 0)
	{
		cgi_Cvar_Update(&cg_footIK);
		cgi_Cvar_Update(&cg_footIKMove);
		cgi_Cvar_Update(&cg_footIKTilt);
		cgi_Cvar_Update(&cg_footIKRange);
		cgi_Cvar_Update(&cg_footIKDebug);
		cgi_Cvar_Update(&cg_footIKRunDrop);
		cgi_Cvar_Update(&cg_footIKMoveLift);
		cgi_Cvar_Update(&cg_footIKStandLift);
		cgi_Cvar_Update(&cg_footIKLean);
		cgi_Cvar_Update(&cg_footIKLeanScale);
	}
	const vec3_t up = { 0.0f, 0.0f, 1.0f };
	cgFootIK_t& st = cg_footIkState[num];
	const void* info = &gent->ghoul2[gent->playerModel];
	if (st.info != info)
	{
		memset(&st, 0, sizeof(st)); // another model instance in this slot (new figure, new model, a loaded game)
		st.info = info;
	}
	if (gent->health <= 0 || gent->client->isRagging)
	{
		if (st.sent)
		{
			CG_FootIKSend(gent, 0.0f, 0.0f, 0.0f, 0.0f, up, up); // dead: at once
			st.sent = qfalse;
		}
		st.weight = st.drop = st.lift[0] = st.lift[1] = st.hipRoll = st.leanPitch = st.leanSide = st.rise = 0.0f;
		st.groundKnown = qfalse;
		st.lastTime = cg.time;
		return;
	}
	int dt = cg.time - st.lastTime;
	if (st.lastTime == 0 || dt < 0 || dt > 250)
	{
		dt = 0;
		st.weight = st.drop = st.lift[0] = st.lift[1] = st.hipRoll = st.leanPitch = st.leanSide = st.rise = 0.0f; // not updated for a while: start over
		st.groundKnown = qfalse;
		st.stepTime[0] = st.stepTime[1] = 0;
		st.groundTime = 0;
	}
	st.lastTime = cg.time;
	const playerState_t* ps = &gent->client->ps;
	if (ps->groundEntityNum != ENTITYNUM_NONE)
	{
		st.groundTime = cg.time;
	}
	for (int leg = 0; leg < 2; leg++)
	{
		if (VectorLengthSquared(st.normal[leg]) < 0.25f)
		{
			VectorCopy(up, st.normal[leg]);
		}
	}

	const int mode = CG_FootIKMode(cent, st);
	const qboolean want = mode != 0 ? qtrue : qfalse;
	if (mode == 1 || mode == 2 && !PM_WalkingAnim(ps->legsAnim) && !PM_RunningAnim(ps->legsAnim))
	{
		st.wantTime = cg.time; // (Raven's slope poses are standing poses: they stand back for the IK of a stand clip only)
	}
	if (mode == 1 && st.lastMode == 2)
	{
		st.standTime = cg.time; // he has just stopped
	}
	st.lastMode = mode;
	const float stand_rate = st.standTime > 0 && cg.time >= st.standTime && cg.time - st.standTime < FOOTIK_SETTLE_MS ? FOOTIK_SETTLE_RATE : FOOTIK_RATE;
	st.weight += (want ? 1.0f : -1.0f) * static_cast<float>(dt) / FOOTIK_BLEND_MS;
	if (st.weight > 1.0f)
	{
		st.weight = 1.0f;
	}
	else if (st.weight < 0.0f)
	{
		st.weight = 0.0f;
	}
	const qboolean debug = cg_footIKDebug.integer && cg.time - st.debugTime >= (cg_footIKDebug.integer > 1 ? 0 : 200) && g_standard_humanoid(gent)
		&& !G_ClassHasBadBones(gent->client->NPC_class) && gent->footLBolt != -1 && gent->footRBolt != -1 ? qtrue : qfalse;
	if (!want && st.weight <= 0.0f && !debug)
	{
		if (st.sent)
		{
			CG_FootIKSend(gent, 0.0f, 0.0f, 0.0f, 0.0f, up, up);
			st.sent = qfalse;
		}
		st.drop = st.lift[0] = st.lift[1] = st.hipRoll = st.leanPitch = st.leanSide = st.rise = 0.0f;
		st.groundKnown = qfalse;
		return;
	}

	// where the feet are (as last drawn: the tags' places, taken a little later in CG_Player every frame)
	vec3_t foot[2] = {};
	VectorCopy(gent->client->renderInfo.footLPoint, foot[0]);
	VectorCopy(gent->client->renderInfo.footRPoint, foot[1]);
	for (int leg = 0; leg < 2; leg++)
	{
		for (int i = 0; i < 3; i++)
		{
			if (Q_isnan(foot[leg][i]))
			{
				// (2026-12-04) the feet cannot be read / are far from the body (a jump, a dash: the feet the IK held on
				// the ground stay behind): the foot IK goes off. Left on, its last knee / ankle angles froze the lower legs
				if (st.sent)
				{
					CG_FootIKSend(gent, 0.0f, 0.0f, 0.0f, 0.0f, up, up);
					st.sent = qfalse;
				}
				st.weight = 0.0f;
				return;
			}
		}
		// (before the tags were read the first time they hold the origin: no feet 40 units apart from it then)
		if (DistanceSquared(foot[leg], cent->lerpOrigin) > 48.0f * 48.0f)
		{
			if (st.sent)
			{
				CG_FootIKSend(gent, 0.0f, 0.0f, 0.0f, 0.0f, up, up);
				st.sent = qfalse;
			}
			st.weight = 0.0f;
			return;
		}
	}

	// the ground under each foot, as a height over the plane the animation stands on (the box's bottom)
	const float feet_plane = cent->lerpOrigin[2] + gent->mins[2];
	const float seconds = static_cast<float>(dt) * 0.001f;
	const qboolean running = mode == 2 && PM_RunningAnim(ps->legsAnim) ? qtrue : qfalse;
	float lead[2][2] = { { 0.0f, 0.0f },{ 0.0f, 0.0f } };
	float foot_speed[2] = { 0.0f, 0.0f };
	if (mode == 2)
	{
		// walking / running: a foot that swings is ahead of itself, one that stands is not - its own speed over the
		// ground, from its place a frame ago
		if (st.prevFootTime > 0 && cg.time > st.prevFootTime && cg.time - st.prevFootTime < 100)
		{
			const float per_second = 1000.0f / static_cast<float>(cg.time - st.prevFootTime);
			for (int leg = 0; leg < 2; leg++)
			{
				lead[leg][0] = (foot[leg][0] - st.prevFoot[leg][0]) * per_second * FOOTIK_LEAD_TIME;
				lead[leg][1] = (foot[leg][1] - st.prevFoot[leg][1]) * per_second * FOOTIK_LEAD_TIME;
				const float far_ahead = sqrtf(lead[leg][0] * lead[leg][0] + lead[leg][1] * lead[leg][1]);
				foot_speed[leg] = far_ahead / FOOTIK_LEAD_TIME;
				if (far_ahead > FOOTIK_LEAD_MAX)
				{
					lead[leg][0] *= FOOTIK_LEAD_MAX / far_ahead;
					lead[leg][1] *= FOOTIK_LEAD_MAX / far_ahead;
				}
			}
		}
		for (int leg = 0; leg < 2; leg++)
		{
			st.spot[leg][0] = foot[leg][0];
			st.spot[leg][1] = foot[leg][1];
		}
		st.groundKnown = qfalse; // (standing again takes its spots anew)
	}
	else if (!st.groundKnown || DistanceSquared(st.spotOrigin, cent->lerpOrigin) > 4.0f || fabsf(AngleSubtract(st.spotYaw, legs_yaw)) > 8.0f
		|| st.spotAnim != ps->legsAnim
		|| (foot[0][0] - st.spot[0][0]) * (foot[0][0] - st.spot[0][0]) + (foot[0][1] - st.spot[0][1]) * (foot[0][1] - st.spot[0][1]) > 36.0f
		|| (foot[1][0] - st.spot[1][0]) * (foot[1][0] - st.spot[1][0]) + (foot[1][1] - st.spot[1][1]) * (foot[1][1] - st.spot[1][1]) > 36.0f)
	{
		// standing: the spots are taken anew when he has moved, turned, changed his clip, or a foot is far from its spot
		for (int leg = 0; leg < 2; leg++)
		{
			st.spot[leg][0] = foot[leg][0];
			st.spot[leg][1] = foot[leg][1];
		}
		VectorCopy(cent->lerpOrigin, st.spotOrigin);
		st.spotYaw = legs_yaw;
		st.spotAnim = ps->legsAnim;
	}
	for (int leg = 0; leg < 2; leg++)
	{
		st.prevFoot[leg][0] = foot[leg][0];
		st.prevFoot[leg][1] = foot[leg][1];
	}
	st.prevFootTime = cg.time;
	float lift_ground[2] = { 0.0f, 0.0f }; // the ground a foot has to clear: under it and (walking) a little ahead of it
	for (int leg = 0; leg < 2; leg++)
	{
		const vec3_t start = { st.spot[leg][0], st.spot[leg][1], feet_plane + FOOTIK_TRACE_UP };
		const vec3_t end = { st.spot[leg][0], st.spot[leg][1], feet_plane - FOOTIK_MAX_DROP - 6.0f };
		const vec3_t mins = { -2.0f, -2.0f, 0.0f }, maxs = { 2.0f, 2.0f, 1.0f };
		trace_t tr;
		qboolean on_body;
		CG_FootIKGround(tr, start, mins, maxs, end, num, on_body);
		const qboolean ok = !tr.startsolid && !tr.allsolid && tr.fraction < 1.0f ? qtrue : qfalse;
		float raw = ok ? tr.endpos[2] - feet_plane : 0.0f;
		if (raw > FOOTIK_MAX_LIFT)
		{
			raw = FOOTIK_MAX_LIFT;
		}
		vec3_t nrm = { 0.0f, 0.0f, 1.0f };
		if (ok && tr.plane.normal[2] > 0.7f && tr.plane.normal[2] <= 1.0f)
		{
			VectorCopy(tr.plane.normal, nrm);
		}
		if (mode == 2 || !st.groundKnown)
		{
			st.ground[leg] = raw;
			st.groundOk[leg] = ok;
			st.groundBody[leg] = on_body;
			VectorCopy(nrm, st.groundNormal[leg]);
			st.candTime[leg] = 0;
		}
		else if (ok == st.groundOk[leg] && fabsf(raw - st.ground[leg]) < 2.0f)
		{
			st.ground[leg] = raw; // the same ground, a little higher or lower
			st.groundBody[leg] = on_body;
			VectorCopy(nrm, st.groundNormal[leg]);
			st.candTime[leg] = 0;
		}
		else if (st.candTime[leg] == 0 || ok != st.candOk[leg] || fabsf(raw - st.cand[leg]) >= 2.0f)
		{
			st.cand[leg] = raw; // another height: it has to hold a moment
			st.candOk[leg] = ok;
			st.candBody[leg] = on_body;
			st.candTime[leg] = cg.time;
		}
		else if (cg.time - st.candTime[leg] >= FOOTIK_EDGE_MS)
		{
			if (mode == 1 && ok && st.groundOk[leg] && fabsf(raw - st.ground[leg]) >= FOOTIK_STEP_JUMP)
			{
				st.stepTime[leg] = cg.time; // onto another step: the foot takes it as a step
			}
			st.ground[leg] = raw;
			st.groundOk[leg] = ok;
			st.groundBody[leg] = on_body;
			VectorCopy(nrm, st.groundNormal[leg]);
			st.candTime[leg] = 0;
		}
		lift_ground[leg] = st.ground[leg];
		if (mode == 2 && (fabsf(lead[leg][0]) > 0.5f || fabsf(lead[leg][1]) > 0.5f))
		{
			// the step a swinging foot is about to reach: it has to be over it before it is there
			const vec3_t start2 = { foot[leg][0] + lead[leg][0], foot[leg][1] + lead[leg][1], feet_plane + FOOTIK_TRACE_UP };
			const vec3_t end2 = { start2[0], start2[1], feet_plane - FOOTIK_MAX_DROP - 6.0f };
			qboolean ahead_body;
			CG_FootIKGround(tr, start2, mins, maxs, end2, num, ahead_body);
			if (!tr.startsolid && !tr.allsolid && tr.fraction < 1.0f)
			{
				float ahead = tr.endpos[2] - feet_plane;
				if (ahead > FOOTIK_MAX_LIFT)
				{
					ahead = FOOTIK_MAX_LIFT;
				}
				if (!st.groundOk[leg] || ahead > lift_ground[leg])
				{
					lift_ground[leg] = ahead;
				}
			}
		}
	}
	if (mode != 2)
	{
		st.groundKnown = qtrue;
	}
	// the pelvis comes down to the lower ground; a foot with no ground in reach (over an edge) is left as animated
	float want_drop = 0.0f;
	float centre_ground = 0.0f, floor_drop = -FOOTIK_MAX_DROP;
	float line_slope = 0.0f, move_dir[2] = { 0.0f, 0.0f };
	float body_rise = 0.0f;
	qboolean both_folded = qfalse;
	int swing = -1;
	const float max_lift = mode == 2
		? (cg_footIKMoveLift.value >= 1.0f && cg_footIKMoveLift.value <= FOOTIK_MAX_LIFT ? cg_footIKMoveLift.value : FOOTIK_MOVE_MAX_LIFT)
		: (cg_footIKStandLift.value >= 1.0f && cg_footIKStandLift.value <= FOOTIK_MAX_LIFT ? cg_footIKStandLift.value : FOOTIK_STAND_MAX_LIFT);
	const float speed = sqrtf(ps->velocity[0] * ps->velocity[0] + ps->velocity[1] * ps->velocity[1]);
	if (mode == 2)
	{
		// walking / running. The box rides on the step ahead of him: up a flight of small steps the foot that pushes off
		// is two steps down. With the pelvis on the ground of the foot that stands (or the lower of the two) he ran up
		// such a flight in a squat, one leg folded - "die Knie knicken weg" (DH). So: the pelvis goes to the ground
		// under his MIDDLE; the foot that passes under him carries him. The mean of five places along his way: a flight
		// of steps is a saw under him - the pelvis hopped with every step - and its mean is the ramp he climbs ...
		float dir[2] = { cosf(DEG2RAD(legs_yaw)), sinf(DEG2RAD(legs_yaw)) };
		if (speed > 20.0f)
		{
			dir[0] = ps->velocity[0] / speed;
			dir[1] = ps->velocity[1] / speed;
		}
		float sum = 0.0f, sum_along = 0.0f;
		int found = 0;
		for (int i = -2; i <= 2; i++)
		{
			const float along = static_cast<float>(i) * FOOTIK_LINE_STEP;
			const vec3_t start = { cent->lerpOrigin[0] + dir[0] * along, cent->lerpOrigin[1] + dir[1] * along, feet_plane + FOOTIK_TRACE_UP };
			const vec3_t end = { start[0], start[1], feet_plane - FOOTIK_MAX_DROP - 6.0f };
			const vec3_t mins = { -2.0f, -2.0f, 0.0f }, maxs = { 2.0f, 2.0f, 1.0f };
			trace_t tr;
			qboolean on_body;
			CG_FootIKGround(tr, start, mins, maxs, end, num, on_body);
			if (!tr.startsolid && !tr.allsolid && tr.fraction < 1.0f)
			{
				const float height = tr.endpos[2] - feet_plane;
				sum += height;
				sum_along += height * along;
				found++;
				if (on_body && height > 0.0f)
				{
					body_rise += height / 5.0f;
				}
			}
		}
		if (found > 0)
		{
			centre_ground = sum / static_cast<float>(found);
			want_drop = centre_ground;
			if (found == 5)
			{
				// ... and lower when the ground falls away ahead of him (down a flight of stairs, down a slope: he lets
				// himself down onto the foot that leads) ...
				const float slope = sum_along / (10.0f * FOOTIK_LINE_STEP * FOOTIK_LINE_STEP);
				if (slope < 0.0f)
				{
					want_drop += slope * FOOTIK_LINE_AHEAD;
				}
				line_slope = slope;
				move_dir[0] = dir[0];
				move_dir[1] = dir[1];
			}
			if (want_drop > 0.0f)
			{
				want_drop = 0.0f;
			}
		}
		if (want_drop < -FOOTIK_MAX_DROP)
		{
			want_drop = -FOOTIK_MAX_DROP;
		}
		if (running)
		{
			want_drop *= cg_footIKRunDrop.value < 0.0f ? 0.0f : (cg_footIKRunDrop.value > 1.0f ? 1.0f : cg_footIKRunDrop.value);
		}
		// ... and never so low that a foot that stands had to be raised by more than max_lift. (The foot that swings -
		// clearly the faster of the two over the ground - does not count.)
		if (fabsf(foot_speed[0] - foot_speed[1]) > FOOTIK_SWING_SPEED)
		{
			swing = foot_speed[0] > foot_speed[1] ? 0 : 1;
		}
		for (int leg = 0; leg < 2; leg++)
		{
			if (leg != swing && st.groundOk[leg] && st.ground[leg] - max_lift > floor_drop)
			{
				floor_drop = st.ground[leg] - max_lift;
			}
		}
		if (floor_drop > 0.0f)
		{
			floor_drop = 0.0f;
		}
		if (want_drop < floor_drop)
		{
			want_drop = floor_drop;
		}
		both_folded = st.drop < floor_drop - 0.5f ? qtrue : qfalse;
	}
	else
	{
		// standing: down to the lower ground ...
		qboolean any = qfalse;
		float highest = 0.0f;
		for (int leg = 0; leg < 2; leg++)
		{
			if (!st.groundOk[leg])
			{
				continue;
			}
			if (st.ground[leg] < want_drop)
			{
				want_drop = st.ground[leg];
			}
			if (!any || st.ground[leg] > highest)
			{
				highest = st.ground[leg];
			}
			any = qtrue;
		}
		// ... but not so far that the foot on the higher ground had to be raised by more than max_lift: with one foot a
		// high step lower he sank a whole step and sat on a folded leg (DH: "sinkt der Character ein"). The lower
		// foot hangs the rest.
		if (any && want_drop < highest - max_lift)
		{
			want_drop = highest - max_lift;
		}
		if (want_drop > 0.0f)
		{
			want_drop = 0.0f;
		}
		if (want_drop < -FOOTIK_MAX_DROP)
		{
			want_drop = -FOOTIK_MAX_DROP;
		}
	}
	if (!want)
	{
		want_drop = 0.0f;
	}
	if (mode == 1)
	{
		body_rise = st.groundOk[0] && st.groundOk[1] && st.groundBody[0] && st.groundBody[1]
			? (st.ground[0] < st.ground[1] ? st.ground[0] : st.ground[1]) : 0.0f;
	}
	if (!want || body_rise < 0.0f)
	{
		body_rise = 0.0f;
	}
	else if (body_rise > FOOTIK_BODY_RISE)
	{
		body_rise = FOOTIK_BODY_RISE;
	}
	if (dt > 0)
	{
		st.rise += (body_rise - st.rise) * (1.0f - expf(-(mode == 2 ? FOOTIK_BODY_RISE_RATE : stand_rate) * seconds));
	}
	// The pelvis follows. Walking / running: in WORLD height - the ground under his way is where it is, whatever the
	// box does. (Step 4 kept the pelvis' shift against the box, took a step up of the box off it and gave it back at
	// a speed: up a flight of 16-unit steps the pelvis rose in a stutter, +3 a frame, 0, +3 ... - "das Model laggt so
	// beim Hochlaufen", DH. Engines keep the drawn figure apart from the collision capsule the same way.)
	if (mode == 2)
	{
		if (!st.worldKnown || dt <= 0)
		{
			st.pelvisWorld = st.pelvisAim = feet_plane + st.drop; // from where the pelvis is
			st.worldKnown = qtrue;
		}
		// (two steps of smoothing, each twice as fast: the same delay as one, but the mean of five places moves in
		// jumps of a fifth of a step and one step of smoothing lets more of them through)
		const float target = feet_plane + want_drop;
		// (down: faster the faster he goes - at 12 per second the pelvis is about 80 ms behind, and a flight of stairs he
		// RUNS down falls away under him at about 100 units a second: it had come down 3 - 5 units with the steps 14
		// lower. Walking as it was. DH 2026-12-02)
		const float down_by_speed = speed / FOOTIK_DOWN_SPEED < 1.0f ? 1.0f : (speed / FOOTIK_DOWN_SPEED > FOOTIK_DOWN_SPEED_MOST ? FOOTIK_DOWN_SPEED_MOST : speed / FOOTIK_DOWN_SPEED);
		const float rate = 2.0f * (target > st.pelvisWorld ? (both_folded ? FOOTIK_MOVE_UP_FAST : FOOTIK_MOVE_UP_RATE) : FOOTIK_MOVE_DOWN_RATE * down_by_speed);
		const float follow = dt > 0 ? 1.0f - expf(-rate * seconds) : 0.0f;
		st.pelvisAim += (target - st.pelvisAim) * follow;
		st.pelvisWorld += (st.pelvisAim - st.pelvisWorld) * follow;
		st.drop = st.pelvisWorld - feet_plane;
		if (st.drop > 0.0f)
		{
			st.drop = 0.0f;
		}
		else if (st.drop < -FOOTIK_MAX_DROP)
		{
			st.drop = -FOOTIK_MAX_DROP;
		}
		st.pelvisWorld = feet_plane + st.drop;
		if (st.pelvisAim > feet_plane)
		{
			st.pelvisAim = feet_plane;
		}
	}
	else
	{
		st.worldKnown = qfalse;
		if (dt > 0)
		{
			st.drop += (want_drop - st.drop) * (1.0f - expf(-stand_rate * seconds));
		}
	}
	st.lastOriginZ = cent->lerpOrigin[2];
	st.lastOriginTime = cg.time;
	// each ankle up by what its ground is higher than the pelvis has come down. (Walking: against where the pelvis IS,
	// not where it is going - or a foot is in the step while the pelvis is still on its way.)
	for (int leg = 0; leg < 2; leg++)
	{
		float want_lift = st.groundOk[leg] || mode == 2 ? lift_ground[leg] - (mode == 2 ? st.drop + st.rise : want_drop + body_rise) : 0.0f;
		if (!want || want_lift < 0.0f)
		{
			want_lift = 0.0f;
		}
		else if (want_lift > max_lift)
		{
			want_lift = max_lift;
		}
		const float lift_rate = mode == 2 ? (want_lift > st.lift[leg] ? FOOTIK_MOVE_LIFT_RATE : FOOTIK_MOVE_SINK_RATE) : stand_rate;
		st.lift[leg] += (want_lift - st.lift[leg]) * (dt > 0 ? 1.0f - expf(-lift_rate * seconds) : 0.0f);
	}
	const float follow_tilt = dt > 0 ? 1.0f - expf(-FOOTIK_TILT_RATE * seconds) : 0.0f;
	const float on = cg_footIK.integer ? st.weight : 0.0f;
	const float use_drop = (st.drop + st.rise) * on;
	float use_lift[2] = { st.lift[0] * on, st.lift[1] * on };
	vec3_t fwd = {}, right = {};
	const vec3_t yaw_angles = { 0.0f, legs_yaw, 0.0f };
	AngleVectors(yaw_angles, fwd, right, nullptr);
	vec3_t model_normal[2] = { { 0.0f, 0.0f, 1.0f },{ 0.0f, 0.0f, 1.0f } };
	qboolean tilted = qfalse;
	const float min_z = cosf(DEG2RAD(FOOTIK_MAX_TILT));
	for (int leg = 0; leg < 2; leg++)
	{
		// a foot that changes to another step while he stands: a small arc on the way
		if (st.stepTime[leg] > 0 && cg.time >= st.stepTime[leg] && cg.time - st.stepTime[leg] < FOOTIK_STEP_MS)
		{
			use_lift[leg] += FOOTIK_STEP_ARC * sinf(M_PI * static_cast<float>(cg.time - st.stepTime[leg]) / static_cast<float>(FOOTIK_STEP_MS)) * on;
		}
		// the foot along its ground
		const float* target = want && cg_footIKTilt.integer && st.groundOk[leg] ? st.groundNormal[leg] : up;
		for (int i = 0; i < 3; i++)
		{
			st.normal[leg][i] += (target[i] - st.normal[leg][i]) * follow_tilt;
		}
		if (VectorNormalize(st.normal[leg]) < 0.01f)
		{
			VectorCopy(up, st.normal[leg]);
		}
		vec3_t n = { st.normal[leg][0] * on, st.normal[leg][1] * on, 1.0f + (st.normal[leg][2] - 1.0f) * on };
		if (VectorNormalize(n) < 0.01f)
		{
			VectorCopy(up, n);
		}
		if (n[2] < min_z)
		{
			// not steeper than FOOTIK_MAX_TILT
			const float flat = sqrtf(n[0] * n[0] + n[1] * n[1]);
			const float keep = flat > 0.0001f ? sqrtf(1.0f - min_z * min_z) / flat : 0.0f;
			n[0] *= keep;
			n[1] *= keep;
			n[2] = min_z;
		}
		// (model space: forward, left, up)
		model_normal[leg][0] = DotProduct(n, fwd);
		model_normal[leg][1] = -DotProduct(n, right);
		model_normal[leg][2] = n[2];
		if (n[2] < 0.9999f)
		{
			tilted = qtrue;
		}
	}
	// the lean. Standing: the pelvis rolls towards the foot that stands higher (the spine takes the roll back - he
	// stays upright). Walking / running: he leans into the slope under his way - forward up a flight of stairs or a
	// slope, back down it; along his way, so to the side when he strafes up a slope.
	float want_roll = 0.0f, want_pitch = 0.0f, want_side = 0.0f;
	if (want && cg_footIKLean.integer)
	{
		if (mode == 1)
		{
			want_roll = FOOTIK_HIP_ROLL * (st.lift[0] - st.lift[1]);
			want_roll = want_roll > FOOTIK_MAX_HIP_ROLL ? FOOTIK_MAX_HIP_ROLL : (want_roll < -FOOTIK_MAX_HIP_ROLL ? -FOOTIK_MAX_HIP_ROLL : want_roll);
		}
		else
		{
			float lean = line_slope * FOOTIK_LEAN_PER_SLOPE * (speed >= FOOTIK_LEAN_SPEED ? 1.0f : speed / FOOTIK_LEAN_SPEED);
			lean = lean > FOOTIK_MAX_LEAN ? FOOTIK_MAX_LEAN : (lean < -FOOTIK_MAX_LEAN_BACK ? -FOOTIK_MAX_LEAN_BACK : lean);
			lean *= cg_footIKLeanScale.value < 0.0f ? 0.0f : (cg_footIKLeanScale.value > 2.0f ? 2.0f : cg_footIKLeanScale.value);
			want_pitch = lean * (move_dir[0] * fwd[0] + move_dir[1] * fwd[1]);
			want_side = lean * (move_dir[0] * right[0] + move_dir[1] * right[1]);
		}
	}
	const float follow_lean = dt > 0 ? 1.0f - expf(-FOOTIK_LEAN_RATE * seconds) : 0.0f;
	st.hipRoll += (want_roll - st.hipRoll) * follow_lean;
	st.leanPitch += (want_pitch - st.leanPitch) * follow_lean;
	st.leanSide += (want_side - st.leanSide) * follow_lean;
	const float use_roll = st.hipRoll * on, use_pitch = st.leanPitch * on, use_side = st.leanSide * on;
	// given to the renderer
	const float model_scale = cent->currentState.modelScale[2] > 0.0f ? cent->currentState.modelScale[2] : 1.0f;
	if (fabsf(use_drop) > 0.02f || use_lift[0] > 0.02f || use_lift[1] > 0.02f || tilted || fabsf(use_roll) > 0.05f || fabsf(use_pitch) > 0.05f
		|| fabsf(use_side) > 0.05f)
	{
		CG_FootIKSend(gent, 1.0f, use_drop / model_scale, use_lift[0] / model_scale, use_lift[1] / model_scale, model_normal[0], model_normal[1],
			use_roll, use_pitch, use_side, cg_footIKDebug.integer > 1 && num == 0 ? qtrue : qfalse);
		st.sent = qtrue;
	}
	else if (st.sent)
	{
		CG_FootIKSend(gent, 0.0f, 0.0f, 0.0f, 0.0f, up, up);
		st.sent = qfalse;
	}

	if (debug)
	{
		st.debugTime = cg.time;
		// ("under foot": the ground straight under each foot tag as it was last drawn, traced for this line alone)
		float under[2] = { 99.0f, 99.0f };
		for (int leg = 0; leg < 2; leg++)
		{
			const vec3_t start = { foot[leg][0], foot[leg][1], feet_plane + FOOTIK_TRACE_UP + 8.0f };
			const vec3_t end = { foot[leg][0], foot[leg][1], feet_plane - 64.0f };
			const vec3_t mins = { -2.0f, -2.0f, 0.0f }, maxs = { 2.0f, 2.0f, 1.0f };
			trace_t tr;
			CG_Trace(&tr, start, mins, maxs, end, num, MASK_SOLID);
			if (!tr.startsolid && !tr.allsolid && tr.fraction < 1.0f)
			{
				under[leg] = foot[leg][2] - tr.endpos[2];
			}
		}
		// (the feet as they were last drawn: how high each foot tag is over its own ground - on flat ground under 1)
		Com_Printf("FUSSIK t %d ent %d %s want %d w %.2f legs %s | ground L %.1f%s%s R %.1f%s%s | drop %.1f (body rise %.1f) lift %.1f %.1f | drawn foot over its ground L %.1f R %.1f | tilt z %.2f %.2f | under foot L %.1f R %.1f | org %.0f %.0f %.0f yaw %.0f feet %.0f %.0f / %.0f %.0f | mid %.1f floor %.1f swing %d | lean roll %.1f fwd %.1f side %.1f\n",
			cg.time, num, num == 0 ? "player" : (gent->NPC_type ? gent->NPC_type : "?"), mode, st.weight,
			animTable[ps->legsAnim].name,
			st.ground[0], st.groundOk[0] ? "" : "(none)", st.groundBody[0] ? "(body)" : "", st.ground[1], st.groundOk[1] ? "" : "(none)",
			st.groundBody[1] ? "(body)" : "", use_drop, st.rise * on, use_lift[0], use_lift[1],
			foot[0][2] - feet_plane - st.ground[0], foot[1][2] - feet_plane - st.ground[1], model_normal[0][2], model_normal[1][2],
			under[0], under[1], cent->lerpOrigin[0], cent->lerpOrigin[1], cent->lerpOrigin[2], legs_yaw, st.spot[0][0], st.spot[0][1], st.spot[1][0], st.spot[1][1],
			centre_ground, floor_drop, swing, use_roll, use_pitch, use_side);
	}
}

extern qboolean BG_LedgePullAnim(int anim);
extern void BG_LedgeClimbDrawOffset(int anim, float q, float scale, float* up, float* fwd);

// modern ledge grab (g_ledgeGrabModern, bg_pmove.cpp PM_LedgeMoveModern): in a pull up the box goes up, then over the
// edge, while the clip moves the body itself - draw the model off the box by the difference, so the hands and feet stay
// on the ledge and the last frame is drawn where the stand pose after it is
static void CG_LedgeClimbOffset(const centity_t* cent, const float yaw, vec3_t origin)
{
	extern cvar_t* g_ledgeGrabModern;
	const gentity_t* gent = cent->gent;
	float frame = 0.0f, up = 0.0f, fwd = 0.0f;
	int first = 0, last = 0;
	vec3_t yaw_angles = {}, dir = {};

	if (!g_ledgeGrabModern || !g_ledgeGrabModern->integer || !gent || !gent->client || gent->rootBone < 0
		|| gent->playerModel < 0 || !BG_LedgePullAnim(gent->client->ps.legsAnim)
		|| !ValidAnimFileIndex(gent->client->clientInfo.animFileIndex)
		|| !gi.G2API_GetBoneAnimIndex(&const_cast<gentity_t*>(gent)->ghoul2[gent->playerModel], gent->rootBone, cg.time,
			&frame, &first, &last, nullptr, nullptr, cgs.model_draw)
		|| last - first < 2)
	{
		return;
	}
	const float scale = gent->s.modelScale[2] > 0.0f && gent->s.modelScale[2] != 1.0f
		? Com_Clamp(0.1f, 4.0f, gent->s.modelScale[2]) : 1.0f;
	BG_LedgeClimbDrawOffset(gent->client->ps.legsAnim, Com_Clamp(0.0f, 1.0f, (frame - first) / (last - first - 1)), scale,
		&up, &fwd);
	VectorSet(yaw_angles, 0, yaw, 0);
	AngleVectors(yaw_angles, dir, nullptr, nullptr);
	VectorMA(origin, fwd, dir, origin);
	origin[2] += up;
}

extern void G_JoltRagDraw(gentity_t* ent, float* origin, const float* angles);
extern qboolean G_RagGripSwingPlace(const gentity_t* ent, vec3_t place);
extern qboolean PM_KickingAnim(int anim);

void CG_Player(centity_t* cent)
{
	clientInfo_t* ci = nullptr;
	qboolean shadow = qfalse, static_scale = qfalse;
	float shadowPlane = 0.0f;
	const weaponData_t* w_data = nullptr;

	if (cent->currentState.eFlags & EF_NODRAW)
	{
		return;
	}

	//make sure this thing has a gent and client
	if (!cent->gent)
	{
		return;
	}

	if (!cent->gent->client)
	{
		return;
	}

	if (cent->gent->s.number == 0 && cg.weaponSelect == WP_NONE && cg.zoomMode == 1)
	{
		// HACK
		return;
	}

	calcedMp = qfalse;

	//Get the player's light level for stealth calculations
	CG_GetPlayerLightLevel(cent);

	if (in_camera && cent->currentState.clientNum == 0) // If player in camera then no need for shadow
	{
		return;
	}

	if (cent->currentState.number == 0 && !cg.renderingThirdPerson && (!cg_trueguns.integer || cg.zoomMode))
	{
		calcedMp = qtrue;
	}

	ci = &cent->gent->client->clientInfo;

	if (!ci->infoValid)
	{
		return;
	}

	if (cent->currentState.vehicleModel != 0) // vehicle
	{//Using an alternate (md3 for now) model
		refEntity_t			ent = {};
		vec3_t				tempAngles = { 0, 0, 0 }, velocity = { 0, 0, 0 };
		float				speed = 0.0f;
		memset(&ent, 0, sizeof(ent));

		if (!cg.renderingThirdPerson)
		{
			gi.SendConsoleCommand("cg_thirdperson 1\n");
			return;
		}

		ent.renderfx = 0;
		if (cent->currentState.number == cg.snap->ps.clientNum)
		{//player
			if (!cg.renderingThirdPerson)
			{
				ent.renderfx = RF_THIRD_PERSON;			// only draw in mirrors
			}
		}

		// add the shadow
		shadow = CG_PlayerShadow(cent, &shadowPlane);

		if ((cg_shadows.integer == 2) || (cg_shadows.integer == 3 && shadow))
		{
			ent.renderfx |= RF_SHADOW_PLANE;
		}
		ent.renderfx |= RF_LIGHTING_ORIGIN;			// use the same origin for all
		if (cent->gent->NPC && cent->gent->NPC->scriptFlags & SCF_MORELIGHT)
		{
			ent.renderfx |= RF_MORELIGHT;			//bigger than normal min light
		}

		VectorCopy(cent->lerpOrigin, ent.origin);
		VectorCopy(cent->lerpOrigin, ent.oldorigin);

		VectorSet(tempAngles, 0, cent->lerpAngles[1], 0);
		VectorCopy(tempAngles, cg.refdefViewAngles);

		tempAngles[0] = cent->lerpAngles[0];
		if (tempAngles[0] > 30)
		{
			tempAngles[0] = 30;
		}
		else if (tempAngles[0] < -30)
		{
			tempAngles[0] = -30;
		}
		VectorCopy(cent->gent->client->ps.velocity, velocity);
		speed = VectorNormalize(velocity);

		if (speed)
		{
			vec3_t	rt = {};
			float	side = 0.0f;

			// Magic number fun!  Speed is used for banking, so modulate the speed by a sine wave
			speed *= sin((static_cast<double>(cg.frametime) + 200) * 0.003);

			// Clamp to prevent harsh rolling
			if (speed > 60)
				speed = 60;

			AngleVectors(tempAngles, NULL, rt, NULL);
			side = speed * DotProduct(velocity, rt);
			tempAngles[2] -= side;
		}

		AnglesToAxis(tempAngles, ent.axis);
		ScaleModelAxis(&ent);

		VectorCopy(ent.origin, ent.lightingOrigin);

		VectorCopy(cent->lerpOrigin, cent->gent->client->renderInfo.muzzlePoint);
		AngleVectors(cent->lerpAngles, cent->gent->client->renderInfo.muzzleDir, NULL, NULL);
		cent->gent->client->renderInfo.mPCalcTime = cg.time;
		VectorCopy(cent->lerpOrigin, cent->gent->client->renderInfo.eyePoint);
		VectorCopy(cent->lerpAngles, cent->gent->client->renderInfo.eyeAngles);
		ent.hModel = cgs.model_draw[cent->currentState.vehicleModel];
		cgi_R_AddRefEntityToScene(&ent);
		return;
	}

	CG_AddRadarEnt(cent);

	if (cent->gent && cent->gent->client && cent->gent->client->NPC_class == CLASS_VEHICLE)
	{
		CG_VehicleEffects(cent);

		// vehicles are already on the radar (CG_AddRadarEnt above adds every entity)
		if (CG_InFighter())
		{
			//this is a vehicle, bracket it
			if (cg.predictedPlayerState.m_iVehicleNum != cent->currentState.clientNum)
			{
				//don't add the vehicle I'm in... :)
				CG_AddBracketedEnt(cent);
			}
		}
	}

	G_RagDoll(cent->gent, cent->lerpAngles);
	CG_DroidWreckFx(cent, cent->lerpOrigin); // dead remote / saber droid smoke + scorch marks (item 353)

	if (cent->currentState.weapon)
	{
		w_data = &weaponData[cent->currentState.weapon];
	}

	if (cent->gent->ghoul2.size()) //do we have ghoul models attached?
	{
		refEntity_t ent = {};
		vec3_t tempAngles = {};
		memset(&ent, 0, sizeof ent);

		//FIXME: if at all possible, do all our sets before our gets to do only *1* G2 skeleton transform per render frame
		CG_SetGhoul2Info(&ent, cent);

		// Weapon sounds may need to be stopped, so check now
		CG_StopWeaponSounds(cent);

		// add powerups floating behind the player
		CG_PlayerPowerups(cent);

		// add the shadow
		//FIXME: funcs that modify our origin below will cause the shadow to be in the wrong spot
		shadow = CG_PlayerShadow(cent, &shadowPlane);

		// add a water splash if partially in and out of water
		CG_PlayerSplash(cent);

		// get the player model information
		ent.renderfx = 0;
		if (!cg.renderingThirdPerson || cg.zoomMode)
		{
			//in first person or zoomed in
			if (cg.snap->ps.viewEntity <= 0 || cg.snap->ps.viewEntity >= ENTITYNUM_WORLD)
			{
				//no viewentity
				if (cent->currentState.number == cg.snap->ps.clientNum)
				{
					//I am the player
					if (cg.zoomMode || !cg_trueguns.integer && cg.snap->ps.weapon != WP_SABER &&
						cg.snap->ps.weapon != WP_MELEE || cg.snap->ps.weapon == WP_SABER && cg_truesaberonly.integer)
					{
						//not using saber or fists
						ent.renderfx = RF_THIRD_PERSON; // only draw in mirrors
					}
				}
			}
			else if (cent->currentState.number == cg.snap->ps.viewEntity)
			{
				//I am the view entity
				if (cg.zoomMode || !cg_trueguns.integer && cg.snap->ps.weapon != WP_SABER && cg.snap->ps.weapon !=
					WP_MELEE || cg.snap->ps.weapon == WP_SABER && cg_truesaberonly.integer)
				{
					//not using first person saber test or, if so, not using saber
					ent.renderfx = RF_THIRD_PERSON; // only draw in mirrors
				}
			}
		}

		if (cent->gent->client->ps.powerups[PW_DISINT_2] > cg.time)
		{
			//ghost!
			ent.renderfx = RF_THIRD_PERSON; // only draw in mirrors
		}
		else if (cg_shadows.integer == 2 && (ent.renderfx & RF_THIRD_PERSON))
		{
			//show stencil shadow in first person now because we can -rww
			ent.renderfx |= RF_SHADOW_ONLY;
		}

		if ((cg_shadows.integer == 2) || (cg_shadows.integer == 3 && shadow))
		{
			ent.renderfx |= RF_SHADOW_PLANE;
		}
		ent.shadowPlane = shadowPlane;
		ent.renderfx |= RF_LIGHTING_ORIGIN; // use the same origin for all
		if (cent->gent->health <= 0)
		{
			// DH 2026-12-03 (MD9 PR #27): a dead body lies or falls - no standing column that pushes the cloth of others
			// (r_meshClothOthers; a body in its ragdoll or cut was left out already, one in its death animation was not)
			ent.renderfx |= RF_DEADBODY;
		}
		if (cent->gent->NPC && cent->gent->NPC->scriptFlags & SCF_MORELIGHT)
		{
			ent.renderfx |= RF_MORELIGHT; //bigger than normal min light
		}

		CG_RegisterWeapon(cent->currentState.weapon);

		//---------------
		Vehicle_t* p_veh = nullptr;

		if (cent->currentState.eFlags & EF_LOCKED_TO_WEAPON && cent->gent && cent->gent->health > 0 && cent->gent->
			owner)
		{
			centity_t* chair = &cg_entities[cent->gent->owner->s.number];
			if (chair && chair->gent)
			{
				vec3_t temp = {};
				mdxaBone_t boltMatrix = {};

				//NOTE: call this so it updates on the server and client
				if (chair->gent->bounceCount)
				{
					//EWeb
					// We'll set the turret angles directly
					VectorClear(temp);
					VectorClear(chair->gent->pos1);

					temp[PITCH] = cent->lerpAngles[PITCH];
					chair->gent->pos1[YAW] = AngleSubtract(cent->lerpAngles[YAW], chair->gent->s.angles[YAW]);
					//remember which dir our turret is facing for later
					cent->lerpAngles[ROLL] = 0;

					BG_G2SetBoneAngles(chair, chair->gent->lowerLumbarBone, chair->gent->pos1, BONE_ANGLES_POSTMULT,
						POSITIVE_Z, NEGATIVE_X, NEGATIVE_Y, cgs.model_draw);
					BG_G2SetBoneAngles(chair, chair->gent->upperLumbarBone, temp, BONE_ANGLES_POSTMULT, POSITIVE_Z,
						NEGATIVE_X, NEGATIVE_Y, cgs.model_draw);
				}
				else
				{
					// We'll set the turret yaw directly
					VectorClear(chair->gent->s.apos.trBase);
					VectorClear(temp);

					chair->gent->s.apos.trBase[YAW] = cent->lerpAngles[YAW];
					temp[PITCH] = -cent->lerpAngles[PITCH];
					cent->lerpAngles[ROLL] = 0;
					BG_G2SetBoneAngles(chair, chair->gent->lowerLumbarBone, temp, BONE_ANGLES_POSTMULT, POSITIVE_Y,
						POSITIVE_Z, POSITIVE_X, cgs.model_draw);
				}
				//gi.G2API_SetBoneAngles( &chair->gent->ghoul2[0], "swivel_bone", temp, BONE_ANGLES_POSTMULT, POSITIVE_Y, POSITIVE_Z, POSITIVE_X, cgs.model_draw );
				VectorCopy(temp, chair->gent->lastAngles);

				gi.G2API_StopBoneAnimIndex(&cent->gent->ghoul2[cent->gent->playerModel], cent->gent->hipsBone);

				// Getting the seat bolt here
				gi.G2API_GetBoltMatrix(chair->gent->ghoul2, chair->gent->playerModel, chair->gent->headBolt,
					&boltMatrix, chair->gent->s.apos.trBase, chair->gent->currentOrigin, cg.time,
					cgs.model_draw, chair->currentState.modelScale);

				if (chair->gent->bounceCount)
				{
					//put behind it, not in chair
					gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, ent.origin);
					gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Y, chair->gent->pos3);
					chair->gent->pos3[2] = 0;
					VectorNormalizeFast(chair->gent->pos3);
					VectorMA(ent.origin, -44.0f, chair->gent->pos3, ent.origin);
					ent.origin[2] = cent->lerpOrigin[2];
					cent->lerpAngles[YAW] = vectoyaw(chair->gent->pos3);
					cent->lerpAngles[ROLL] = 0;
					CG_G2PlayerAngles(cent, ent.axis, tempAngles);
					calcedMp = qtrue;
				}
				else
				{
					//sitting in it
					// Storing ent position, bolt position, and bolt axis
					gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, ent.origin);
					VectorCopy(ent.origin, chair->gent->pos2);
					gi.G2API_GiveMeVectorFromMatrix(boltMatrix, POSITIVE_Y, chair->gent->pos3);
					gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Z, chair->gent->pos4);

					AnglesToAxis(cent->lerpAngles, ent.axis);
					VectorCopy(cent->lerpAngles, tempAngles); //tempAngles is needed a lot below
				}

				VectorCopy(ent.origin, ent.oldorigin);
				VectorCopy(ent.origin, ent.lightingOrigin);
			}
		}
		else if ((p_veh = G_IsRidingVehicle(cent->gent)) != nullptr)
		{
			//rider
			CG_G2PlayerAngles(cent, ent.axis, tempAngles);
			//Deal with facial expressions
			CG_G2PlayerHeadAnims(cent);

			centity_t* vehEnt = &cg_entities[cent->gent->owner->s.number];
			CG_CalcEntityLerpPositions(vehEnt);
			// Get the driver tag. The droid unit (R2/R5) has a socket of its own: it was put on the driver tag, which a
			// closed ship does not have, and was drawn nowhere.
			mdxaBone_t boltMatrix = {};
			int rider_bolt = vehEnt->gent->crotchBolt;
			if (p_veh->m_pDroidUnit == cent->gent && p_veh->m_iDroidUnitTag != -1)
			{
				rider_bolt = p_veh->m_iDroidUnitTag;
			}
			gi.G2API_GetBoltMatrix(vehEnt->gent->ghoul2, vehEnt->gent->playerModel, rider_bolt,
				&boltMatrix, vehEnt->lerpAngles, vehEnt->lerpOrigin,
				cg.time ? cg.time : level.time, nullptr, vehEnt->currentState.modelScale);
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, ent.origin);

			float savPitch = cent->lerpAngles[PITCH];
			VectorCopy(vehEnt->lerpAngles, cent->lerpAngles);
			AnglesToAxis(cent->lerpAngles, ent.axis);

			VectorCopy(ent.origin, ent.oldorigin);
			VectorCopy(ent.origin, ent.lightingOrigin);

			VectorCopy(cent->lerpAngles, tempAngles); //tempAngles is needed a lot below
			VectorCopy(ent.origin, cent->lerpOrigin);
			VectorCopy(ent.origin, cent->gent->client->ps.origin);
			//bah, keep our pitch!
			cent->lerpAngles[PITCH] = savPitch;
		}
		else if ((cent->gent->client->ps.eFlags & EF_HELD_BY_RANCOR || cent->gent->client->ps.eFlags &
			EF_HELD_BY_WAMPA)
			&& cent->gent && cent->gent->activator)
		{
			centity_t* monster = &cg_entities[cent->gent->activator->s.number];
			if (monster && monster->gent && monster->gent->inuse && monster->gent->health > 0)
			{
				mdxaBone_t boltMatrix = {};
				// Getting the bolt here
				//in mouth
				int boltIndex = monster->gent->gutBolt;
				if (monster->gent->count == 1)
				{
					//in hand
					boltIndex = monster->gent->handRBolt;
				}
				vec3_t ranc_angles = { 0 };
				ranc_angles[YAW] = monster->lerpAngles[YAW];
				gi.G2API_GetBoltMatrix(monster->gent->ghoul2, monster->gent->playerModel, boltIndex,
					&boltMatrix, ranc_angles, monster->lerpOrigin, cg.time,
					cgs.model_draw, monster->currentState.modelScale);
				// Storing ent position, bolt position, and bolt axis
				gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, ent.origin);
				if (cent->gent->client->ps.eFlags & EF_HELD_BY_WAMPA)
				{
					gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Y, ent.axis[0]);
					gi.G2API_GiveMeVectorFromMatrix(boltMatrix, POSITIVE_X, ent.axis[1]);
					gi.G2API_GiveMeVectorFromMatrix(boltMatrix, POSITIVE_Z, ent.axis[2]);
				}
				else if (monster->gent->count == 1)
				{
					gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Y, ent.axis[0]);
					gi.G2API_GiveMeVectorFromMatrix(boltMatrix, POSITIVE_X, ent.axis[1]);
					gi.G2API_GiveMeVectorFromMatrix(boltMatrix, POSITIVE_Z, ent.axis[2]);
				}
				else
				{
					gi.G2API_GiveMeVectorFromMatrix(boltMatrix, POSITIVE_Z, ent.axis[0]);
					gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Y, ent.axis[1]);
					gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_X, ent.axis[2]);
				}
				//FIXME: this is messing up our axis and turning us inside-out
				if (cent->gent->client->isRagging)
				{
					//hack, ragdoll has you way at bottom of bounding box
					VectorMA(ent.origin, 32, ent.axis[2], ent.origin);
				}
				VectorCopy(ent.origin, ent.oldorigin);
				VectorCopy(ent.origin, ent.lightingOrigin);

				vectoangles(ent.axis[0], cent->lerpAngles);
				vec3_t temp = {};
				vectoangles(ent.axis[2], temp);
				cent->lerpAngles[ROLL] = -temp[PITCH];

				VectorCopy(cent->lerpAngles, tempAngles); //tempAngles is needed a lot below
				VectorCopy(ent.origin, cent->lerpOrigin);
				VectorCopy(ent.origin, cent->gent->client->ps.origin);
				//	if ( (cent->gent->client->ps.eFlags&EF_HELD_BY_WAMPA) )
				//	{
				vectoangles(ent.axis[0], cent->lerpAngles);
				VectorCopy(cent->lerpAngles, tempAngles); //tempAngles is needed a lot below
			}
			else
			{
				//wtf happened to the guy holding me?  Better get out
				cent->gent->activator = nullptr;
				cent->gent->client->ps.eFlags &= ~(EF_HELD_BY_WAMPA | EF_HELD_BY_RANCOR);
			}
		}
		else if (cent->gent->client->ps.eFlags & EF_HELD_BY_SAND_CREATURE
			&& cent->gent
			&& cent->gent->activator)
		{
			centity_t* sand_creature = &cg_entities[cent->gent->activator->s.number];
			if (sand_creature && sand_creature->gent)
			{
				mdxaBone_t boltMatrix = {};
				// Getting the bolt here
				//in hand
				vec3_t sc_angles = { 0 };
				sc_angles[YAW] = sand_creature->lerpAngles[YAW];
				gi.G2API_GetBoltMatrix(sand_creature->gent->ghoul2, sand_creature->gent->playerModel,
					sand_creature->gent->gutBolt,
					&boltMatrix, sc_angles, sand_creature->lerpOrigin, cg.time,
					cgs.model_draw, sand_creature->currentState.modelScale);
				// Storing ent position, bolt position, and bolt axis
				gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, ent.origin);
				gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Y, ent.axis[0]);
				gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_X, ent.axis[1]);
				gi.G2API_GiveMeVectorFromMatrix(boltMatrix, POSITIVE_Z, ent.axis[2]);
				//FIXME: this is messing up our axis and turning us inside-out
				if (cent->gent->client->isRagging)
				{
					//hack, ragdoll has you way at bottom of bounding box
					VectorMA(ent.origin, 32, ent.axis[2], ent.origin);
				}
				VectorCopy(ent.origin, ent.oldorigin);
				VectorCopy(ent.origin, ent.lightingOrigin);

				vectoangles(ent.axis[0], cent->lerpAngles);
				vec3_t temp = {};
				vectoangles(ent.axis[2], temp);
				cent->lerpAngles[ROLL] = -temp[PITCH];

				VectorCopy(cent->lerpAngles, tempAngles); //tempAngles is needed a lot below
				VectorCopy(ent.origin, cent->lerpOrigin);
				VectorCopy(ent.origin, cent->gent->client->ps.origin);
				cent->gent->client->ps.viewangles[YAW] = cent->lerpAngles[YAW];
			}
		}
		else
		{
			//---------------
			CG_G2PlayerAngles(cent, ent.axis, tempAngles);
			//Deal with facial expressions
			CG_G2PlayerHeadAnims(cent);
			{
				// a ragdoll of the physics world (g_ragphys.cpp, DH 2026-12-11): its bones are turned as its parts lie now,
				// and the model is drawn where its pelvis is on the hips part
				G_JoltRagDraw(cent->gent, cent->lerpOrigin, tempAngles);
			}
			VectorCopy(cent->lerpOrigin, ent.origin);
			// DH 2026-12-02: a held body that swings is drawn where its ragdoll was put (g_main.cpp G_RagGripSwing) -
			// the ragdoll's bones are kept against that place, not against the entity's origin
			G_RagGripSwingPlace(cent->gent, ent.origin);
			CG_LedgeClimbOffset(cent, tempAngles[YAW], ent.origin); // modern ledge grab: a pull up's own root motion (MD9 f0b67d6)

			if (ent.modelScale[2] && ent.modelScale[2] != 1.0f)
			{
				ent.origin[2] += 24 * (ent.modelScale[2] - 1);
			}
			VectorCopy(ent.origin, ent.oldorigin);
			VectorCopy(ent.origin, ent.lightingOrigin);
		}

		if (cent->gent && cent->gent->client)
		{
			cent->gent->client->ps.legsYaw = tempAngles[YAW];
		}
		ScaleModelAxis(&ent);
		// the feet of a standing figure onto the ground under them (cg_footIK)
		CG_FootIK(cent, tempAngles[YAW]);

		//extern vmCvar_t	cg_thirdPersonAlpha;

		/*if ((cent->gent->s.number == 0 || G_ControlledByPlayer(cent->gent)))
		{
			float alpha = 1.0f;
			if ((cg.overrides.active & CG_OVERRIDE_3RD_PERSON_APH))
			{
				alpha = cg.overrides.thirdPersonAlpha;
			}
			else
			{
				alpha = cg_thirdPersonAlpha.value;
			}

			if (alpha < 1.0f)
			{
				ent.renderfx |= RF_ALPHA_FADE;
				ent.shaderRGBA[3] = (unsigned char)(alpha * 255.0f);
			}
		}*/

		if (cg_debugHealthBars.integer)
		{
			if (cent->gent && cent->gent->health > 0 && cent->gent->max_health > 0)
			{
				//draw a health bar over them
				CG_AddHealthBarEnt(cent->currentState.clientNum);
			}
		}
		if (cg_drawblockpointbar.integer)
		{
			if (cent->gent && cent->gent->client->ps.blockPoints > 0)
			{
				//draw a bp bar over them
				CG_AddBlockPointBarEnt(cent->currentState.clientNum);
			}
		}
		CG_SaberSliceApply(cent->gent, &ent); // saber cuts (g_combat.cpp G_SaberSlice)
		CG_AddRefEntityWithPowerups(&ent, cent->currentState.powerups, cent);
		CG_MPPowerupVisuals(cent); // MP map powerups in SP (2026-12-03)
		VectorCopy(tempAngles, cent->renderAngles);

		//Initialize all these to *some* valid data
		VectorCopy(ent.origin, cent->gent->client->renderInfo.headPoint);
		VectorCopy(ent.origin, cent->gent->client->renderInfo.handRPoint);
		VectorCopy(ent.origin, cent->gent->client->renderInfo.handLPoint);
		VectorCopy(ent.origin, cent->gent->client->renderInfo.footRPoint);
		VectorCopy(ent.origin, cent->gent->client->renderInfo.footLPoint);
		VectorCopy(ent.origin, cent->gent->client->renderInfo.torsoPoint);
		VectorCopy(cent->lerpAngles, cent->gent->client->renderInfo.torsoAngles);
		VectorCopy(ent.origin, cent->gent->client->renderInfo.crotchPoint);
		// SS_BLASTER pistol muzzle as drawn this frame (item 404): the charge glow follows the gun while he moves (the
		// game's own bolt position is a game frame behind and uses another yaw)
		cg_saberBlasterMuzzleTime[cent->currentState.number] = 0;
		if (cent->gent->client->ps.saberAnimLevel == SS_BLASTER
			&& cent->gent->weaponModel[1] > 0 && cent->gent->weaponModel[1] < static_cast<int>(cent->gent->ghoul2.size()))
		{
			const int flash_bolt = gi.G2API_AddBolt(&cent->gent->ghoul2[cent->gent->weaponModel[1]], "*flash");
			if (flash_bolt >= 0)
			{
				mdxaBone_t flash_matrix = {};
				gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->weaponModel[1], flash_bolt, &flash_matrix, tempAngles,
					ent.origin, cg.time, cgs.model_draw, cent->currentState.modelScale);
				gi.G2API_GiveMeVectorFromMatrix(flash_matrix, ORIGIN, cg_saberBlasterMuzzle[cent->currentState.number]);
				cg_saberBlasterMuzzleTime[cent->currentState.number] = cg.time;
			}
		}

		if (cent->currentState.number != 0
			|| cg.renderingThirdPerson
			|| cg.snap->ps.stats[STAT_HEALTH] <= 0
			|| cg_trueguns.integer && !cg.zoomMode
			|| !cg.renderingThirdPerson && (cg.snap->ps.weapon == WP_SABER || cg.snap->ps.weapon == WP_MELEE))
			//First person saber
		{
			//in some third person mode or NPC
			//we don't override thes in pure 1st person because they will be set before this func
			VectorCopy(ent.origin, cent->gent->client->renderInfo.eyePoint);
			VectorCopy(cent->lerpAngles, cent->gent->client->renderInfo.eyeAngles);
			if (!cent->gent->client->ps.saberInFlight)
			{
				VectorCopy(ent.origin, cent->gent->client->renderInfo.muzzlePoint);
				VectorCopy(ent.axis[0], cent->gent->client->renderInfo.muzzleDir);
			}
		}
		//now try to get the right data

		mdxaBone_t boltMatrix = {};
		vec3_t G2Angles = { 0, tempAngles[YAW], 0 };

		// the guns he carries but is not holding, on his body (holster.cfg)
		CG_HolsteredWeapons(cent, G2Angles, ent.origin, ent.renderfx, ent.shadowPlane);

		// the barrel of the Z6 rotary cannon in his hand spins
		CG_Z6SpinBarrel(cent);

		if (cent->gent->handRBolt != -1)
		{
			//Get handRPoint
			gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, cent->gent->handRBolt,
				&boltMatrix, G2Angles, ent.origin, cg.time,
				cgs.model_draw, cent->currentState.modelScale);
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, cent->gent->client->renderInfo.handRPoint);
		}
		if (cent->gent->handLBolt != -1)
		{
			//always get handLPoint too...?
			gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, cent->gent->handLBolt,
				&boltMatrix, G2Angles, ent.origin, cg.time,
				cgs.model_draw, cent->currentState.modelScale);
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, cent->gent->client->renderInfo.handLPoint);
		}
		if (cent->gent->footLBolt != -1)
		{
			//get the feet
			gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, cent->gent->footLBolt,
				&boltMatrix, G2Angles, ent.origin, cg.time,
				cgs.model_draw, cent->currentState.modelScale);
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, cent->gent->client->renderInfo.footLPoint);
		}

		if (cent->gent->footRBolt != -1)
		{
			gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, cent->gent->footRBolt,
				&boltMatrix, G2Angles, ent.origin, cg.time,
				cgs.model_draw, cent->currentState.modelScale);
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, cent->gent->client->renderInfo.footRPoint);
		}
		if (cent->gent->health <= 0)
		{
			CG_FootIKBodyKeep(cent->currentState.number, G2Angles, ent.origin);
		}

		//Restrict True View Model changes to the player and do the True View camera view work.
		if (cg.snap && cent->currentState.number == cg.snap->ps.viewEntity && cg_truebobbing.integer)
		{
			// this model's eye position from trueview.cfg (looked up again when the model changes)
			CG_TrueViewCheckModel(cent->gent && cent->gent->client ? cent->gent->client->renderInfo.legsModelName : "");

			if (!cg.renderingThirdPerson && (cg_trueguns.integer || cent->currentState.weapon == WP_SABER
				|| cent->currentState.weapon == WP_MELEE) && !cg.zoomMode)
			{
				//<True View varibles
				mdxaBone_t eye_matrix = {};
				vec3_t eye_angles{};
				vec3_t eye_axis[3]{};
				vec3_t oldeye_origin = {};
				qhandle_t eyes_bolt = 0;
				qboolean bone_based = qfalse;

				//make the player's be based on the ghoul2 model

				//grab the location data for the "*head_eyes" tag surface
				eyes_bolt = gi.G2API_AddBolt(&cent->gent->ghoul2[cent->gent->playerModel], "*head_eyes");
				if (!gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, eyes_bolt, &eye_matrix,
					tempAngles, cent->lerpOrigin,
					cg.time, cgs.model_draw, cent->currentState.modelScale))
				{
					//Something prevented you from getting the "*head_eyes" information.  The model probably doesn't have a
					//*head_eyes tag surface.  Try using *head_front instead

					eyes_bolt = gi.G2API_AddBolt(&cent->gent->ghoul2[cent->gent->playerModel], "*head_front");
					if (!gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, eyes_bolt, &eye_matrix,
						tempAngles, cent->lerpOrigin,
						cg.time, cgs.model_draw, cent->currentState.modelScale))
					{
						eyes_bolt = gi.G2API_AddBolt(&cent->gent->ghoul2[cent->gent->playerModel], "reye");
						bone_based = qtrue;
						if (!gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, eyes_bolt, &eye_matrix,
							tempAngles, cent->lerpOrigin,
							cg.time, cgs.model_draw, cent->currentState.modelScale))
						{
							goto SkipTrueView;
						}
					}
				}

				//Set the original eye Origin
				VectorCopy(cg.refdef.vieworg, oldeye_origin);

				//set the player's view origin
				gi.G2API_GiveMeVectorFromMatrix(eye_matrix, ORIGIN, cg.refdef.vieworg);

				//Find the orientation of the eye tag surface
				//I based this on coordsys.h that I found at http://www.xs4all.nl/~hkuiper/cwmtx/html/coordsys_8h-source.html
				//According to the file, Harry Kuiper, Will DeVore deserve credit for making that file that I based this on.

				if (bone_based)
				{
					//the eye bone has different default axis orientation than the tag surfaces.
					eye_axis[0][0] = eye_matrix.matrix[0][1];
					eye_axis[1][0] = eye_matrix.matrix[1][1];
					eye_axis[2][0] = eye_matrix.matrix[2][1];

					eye_axis[0][1] = eye_matrix.matrix[0][0];
					eye_axis[1][1] = eye_matrix.matrix[1][0];
					eye_axis[2][1] = eye_matrix.matrix[2][0];

					eye_axis[0][2] = -eye_matrix.matrix[0][2];
					eye_axis[1][2] = -eye_matrix.matrix[1][2];
					eye_axis[2][2] = -eye_matrix.matrix[2][2];
				}
				else
				{
					eye_axis[0][0] = eye_matrix.matrix[0][0];
					eye_axis[1][0] = eye_matrix.matrix[1][0];
					eye_axis[2][0] = eye_matrix.matrix[2][0];

					eye_axis[0][1] = eye_matrix.matrix[0][1];
					eye_axis[1][1] = eye_matrix.matrix[1][1];
					eye_axis[2][1] = eye_matrix.matrix[2][1];

					eye_axis[0][2] = eye_matrix.matrix[0][2];
					eye_axis[1][2] = eye_matrix.matrix[1][2];
					eye_axis[2][2] = eye_matrix.matrix[2][2];
				}

				eye_angles[YAW] = atan2(eye_axis[1][0], eye_axis[0][0]) * 180 / M_PI;

				//I want asin but it's not setup in the libraries so I'm useing the statement asin x = (M_PI / 2) - acos x
				eye_angles[PITCH] = (M_PI / 2 - acos(-eye_axis[2][0])) * 180 / M_PI;
				eye_angles[ROLL] = atan2(eye_axis[2][1], eye_axis[2][2]) * 180 / M_PI;

				//END Find the orientation of the eye tag surface

				//Shift the camera origin by cg_trueeyeposition
				AngleVectors(eye_angles, eye_axis[0], nullptr, nullptr);
				VectorMA(cg.refdef.vieworg, cg_trueeyeposition.value, eye_axis[0], cg.refdef.vieworg);

				//Trace to see if the bolt eye origin is ok to move to.  If it's not, place it at the last safe position.
				CheckCameraLocation(oldeye_origin);

				//Singleplayer TrueView fix (ghoul2 axes calculated differently to in MP!)
				eye_angles[YAW] -= 90;

				//Do all the Eye "movement" and simplified moves here.
				SmoothTrueView(eye_angles);

				//set the player view angles
				VectorCopy(eye_angles, cg.refdefViewAngles);

				//set the player view axis
				AnglesToAxis(eye_angles, cg.refdef.viewaxis);
			}
		}
	SkipTrueView:

		//Handle saber
		if (cent->gent
			&& cent->gent->client
			&& (cent->currentState.weapon == WP_SABER || cent->gent->client->ps.saberInFlight)
			&& cent->gent->client->NPC_class != CLASS_ATST)
		{
			//FIXME: somehow saberactive is getting lost over the network
			//loop this and do for both sabers
			int num_sabers = 1;
			if (cent->gent->client->ps.dualSabers)
			{
				num_sabers = 2;
			}
			for (int saberNum = 0; saberNum < num_sabers; saberNum++)
			{
				if (cent->gent->client->ps.saberEventFlags & SEF_INWATER)
				{
					cent->gent->client->ps.saber[saberNum].Deactivate();
				}
				//loop this and do for both blades
				for (int bladeNum = 0; bladeNum < cent->gent->client->ps.saber[saberNum].numBlades; bladeNum++)
				{
					if (!cent->gent->client->ps.saber[saberNum].blade[bladeNum].active ||
						cent->gent->client->ps.saber[saberNum].blade[bladeNum].length > cent->gent->client->ps.saber[
							saberNum].blade[bladeNum].lengthMax) //hack around network lag for now
					{
						//saber blade is off
						if (cent->gent->client->ps.saber[saberNum].blade[bladeNum].length > 0)
						{
							if (cent->gent->client->ps.stats[STAT_HEALTH] <= 0)
							{
								//dead, didn't actively turn it off
								cent->gent->client->ps.saber[saberNum].blade[bladeNum].length -= cent->gent->client->
									ps.
									saber[saberNum].blade[bladeNum].lengthMax / 10 * cg.frametime / 100 *
									cg_ignitionSpeed.value;
							}
							else if (cent->gent->client->NPC_class == CLASS_DESANN)
							{
								cent->gent->client->ps.saber[saberNum].blade[bladeNum].length -= cent->gent->client->
									ps.
									saber[saberNum].blade[bladeNum].lengthMax / 10 * cg.frametime / 100 *
									cg_ignitionSpeedvader.value;
							}
							else if (cent->gent->client->NPC_class == CLASS_VADER)
							{
								cent->gent->client->ps.saber[saberNum].blade[bladeNum].length -= cent->gent->client->
									ps.
									saber[saberNum].blade[bladeNum].lengthMax / 10 * cg.frametime / 300 *
									cg_ignitionSpeedvader.value;
							}
							else
							{
								//actively turned it off, shrink faster
								cent->gent->client->ps.saber[saberNum].blade[bladeNum].length -= cent->gent->client->
									ps.
									saber[saberNum].blade[bladeNum].lengthMax / 10 * cg.frametime / 100 *
									cg_ignitionSpeed.value;
							}
						}
					}
					else
					{
						//saber blade is on
						if (cent->gent->client->ps.saber[saberNum].blade[bladeNum].length < cent->gent->client->ps.
							saber
							[saberNum].blade[bladeNum].lengthMax)
						{
							if (!cent->gent->client->ps.saber[saberNum].blade[bladeNum].length)
							{
								qhandle_t saber_on_sound = cgs.sound_precache[g_entities[cent->currentState.clientNum].
									client->ps.saber[saberNum].soundOn];
								if (!cent->gent->client->ps.weaponTime
									&& !saberNum //first saber only
									&& !bladeNum) //first blade only
								{
									//make us play the turn on anim
									cent->gent->client->ps.weaponstate = WEAPON_RAISING;
									cent->gent->client->ps.weaponTime = 250;
								}
								if (cent->gent->client->ps.saberInFlight && saberNum == 0)
								{
									//play it on the saber
									if (cg_saberOnSoundTime[cent->currentState.number] < cg.time)
									{
										cgi_S_UpdateEntityPosition(cent->gent->client->ps.saberEntityNum,
											g_entities[cent->gent->client->ps.saberEntityNum].
											currentOrigin);
										cgi_S_StartSound(nullptr, cent->gent->client->ps.saberEntityNum, CHAN_AUTO,
											saber_on_sound);
										cg_saberOnSoundTime[cent->currentState.number] = cg.time;
										//so we don't play multiple on sounds at one time
									}
								}
								else
								{
									if (cg_saberOnSoundTime[cent->currentState.number] < cg.time)
									{
										cgi_S_StartSound(nullptr, cent->currentState.number, CHAN_AUTO, saber_on_sound);
										cg_saberOnSoundTime[cent->currentState.number] = cg.time;
										//so we don't play multiple on sounds at one time
									}
								}
							}
							if (cg.frametime > 0)
							{
								if (PM_SuperBreakWinAnim(cent->gent->client->ps.torsoAnim))
								{
									//just keep it full length!
									//NOTE: does this mean it will go through walls now...?
									cent->gent->client->ps.saber[saberNum].blade[bladeNum].length = cent->gent->client
										->
										ps.saber[saberNum].blade[bladeNum].lengthMax;
								}
								else if (cent->gent->client->NPC_class == CLASS_DESANN)
								{
									cent->gent->client->ps.saber[saberNum].blade[bladeNum].length += cent->gent->
										client
										->ps.saber[saberNum].blade[bladeNum].lengthMax / 10 * cg.frametime / 300 *
										cg_ignitionSpeedvader.value;
								}
								else if (cent->gent->client->NPC_class == CLASS_VADER)
								{
									cent->gent->client->ps.saber[saberNum].blade[bladeNum].length += cent->gent->
										client
										->ps.saber[saberNum].blade[bladeNum].lengthMax / 10 * cg.frametime / 300 *
										cg_ignitionSpeedvader.value;
								}
								else
								{
									switch (cent->gent->client->ps.saberAnimLevel)
									{
									case SS_FAST:
										cent->gent->client->ps.saber[saberNum].blade[bladeNum].length += cent->gent->
											client->ps.saber[saberNum].blade[bladeNum].lengthMax / 5 * cg.frametime /
											50
											* cg_ignitionSpeed.value;
										break;
									case SS_STRONG:
										cent->gent->client->ps.saber[saberNum].blade[bladeNum].length += cent->gent->
											client->ps.saber[saberNum].blade[bladeNum].lengthMax / 10 * cg.frametime /
											250 * cg_ignitionSpeed.value;
										break;
									case SS_MEDIUM:
										cent->gent->client->ps.saber[saberNum].blade[bladeNum].length += cent->gent->
											client->ps.saber[saberNum].blade[bladeNum].lengthMax / 10 * cg.frametime /
											100 * cg_ignitionSpeed.value;
										break;
									case SS_DESANN:
									case SS_BLASTER: // SS_BLASTER (2026-10-14)
										cent->gent->client->ps.saber[saberNum].blade[bladeNum].length += cent->gent->
											client->ps.saber[saberNum].blade[bladeNum].lengthMax / 10 * cg.frametime /
											300 * cg_ignitionSpeed.value;
										break;
									case SS_TAVION:
										cent->gent->client->ps.saber[saberNum].blade[bladeNum].length += cent->gent->
											client->ps.saber[saberNum].blade[bladeNum].lengthMax / 10 * cg.frametime /
											125 * cg_ignitionSpeed.value;
										break;
									case SS_DUAL:
										cent->gent->client->ps.saber[saberNum].blade[bladeNum].length += cent->gent->
											client->ps.saber[saberNum].blade[bladeNum].lengthMax / 10 * cg.frametime /
											200 * cg_ignitionSpeed.value;
										break;
									case SS_STAFF:
										cent->gent->client->ps.saber[saberNum].blade[bladeNum].length += cent->gent->
											client->ps.saber[saberNum].blade[bladeNum].lengthMax / 10 * cg.frametime /
											350 * cg_ignitionSpeedstaff.value;
										break;
									default:
										cent->gent->client->ps.saber[saberNum].blade[bladeNum].length += cent->gent->
											client->ps.saber[saberNum].blade[bladeNum].lengthMax / 10 * cg.frametime /
											100 * cg_ignitionSpeed.value;
										break;
									}
								}
							}
							if (cent->gent->client->ps.saber[saberNum].blade[bladeNum].length > cent->gent->client->ps.saber[saberNum].blade[bladeNum].lengthMax)
							{
								cent->gent->client->ps.saber[saberNum].blade[bladeNum].length = cent->gent->client->ps.saber[saberNum].blade[bladeNum].lengthMax;
							}
						}
					}

					if (cent->gent->client->ps.saber[saberNum].blade[bladeNum].length > 0)
					{
						if (!cent->gent->client->ps.saberInFlight || saberNum != 0)
						{
							//holding the saber in-hand
							char handName[MAX_QPATH] = {};
							if (saberNum == 0)
							{
								//this returns qfalse if it doesn't exist or isn't being rendered
								if (G_GetRootSurfNameWithVariant(cent->gent, "r_hand", handName, sizeof handName))
								{
									CG_AddSaberBladeGo(cent, cent, ent.renderfx, cent->gent->weaponModel[saberNum], ent.origin, tempAngles, saberNum, bladeNum);
								} //else, the limb will draw the blade itself
							}
							else if (saberNum == 1)
							{
								//this returns qfalse if it doesn't exist or isn't being rendered
								if (G_GetRootSurfNameWithVariant(cent->gent, "l_hand", handName, sizeof handName))
								{
									CG_AddSaberBladeGo(cent, cent, ent.renderfx, cent->gent->weaponModel[saberNum], ent.origin, tempAngles, saberNum, bladeNum);
								} //else, the limb will draw the blade itself
							}
						} //in-flight saber draws it's own blade
					}
					else
					{
						if (cent->gent->client->ps.saber[saberNum].blade[bladeNum].length < 0)
						{
							cent->gent->client->ps.saber[saberNum].blade[bladeNum].length = 0;
						}
						CG_CheckSaberInWater(cent, cent, saberNum, cent->gent->weaponModel[saberNum], ent.origin, tempAngles);
					}
					if (cent->currentState.weapon == WP_SABER
						&& (cent->gent->client->ps.saber[saberNum].blade[bladeNum].length > 0 || cent->gent->client->ps.saberInFlight))
					{
						calcedMp = qtrue;
					}
				}
			}
			//add the light
			if (cent->gent->client->ps.dualSabers)
			{
				if (cent->gent->client->ps.saber[0].Length() > 0.0f
					&& !cent->gent->client->ps.saberInFlight)
				{
					if (cent->gent->client->ps.saber[0].numBlades > 2)
					{
						// add blended light
						CG_DoSaberLight(&cent->gent->client->ps.saber[0]);
					}
				}
				if (cent->gent->client->ps.saber[1].Length() > 0.0f)
				{
					if (cent->gent->client->ps.saber[1].numBlades > 2)
					{
						// add blended light
						CG_DoSaberLight(&cent->gent->client->ps.saber[1]);
					}
				}
			}
			else if (cent->gent->client->ps.saber[0].Length() > 0.0f
				&& !cent->gent->client->ps.saberInFlight)
			{
				if (cent->gent->client->ps.saber[0].numBlades > 2)
				{
					// add blended light
					CG_DoSaberLight(&cent->gent->client->ps.saber[0]);
				}
			}
		}

		if (cent->currentState.number != 0
			|| cg.renderingThirdPerson
			|| cg.snap->ps.stats[STAT_HEALTH] <= 0
			|| !cg.renderingThirdPerson && (cg.snap->ps.weapon == WP_SABER || cg.snap->ps.weapon == WP_MELEE)
			//First person saber
			|| cg_trueguns.integer && !cg.zoomMode)
		{
			vec3_t temp_axis = {};
			//if NPC, third person, or dead, unless using saber
			if (cent->gent->headBolt == -1)
			{
				//no headBolt
				VectorCopy(ent.origin, cent->gent->client->renderInfo.eyePoint);
				VectorCopy(tempAngles, cent->gent->client->renderInfo.eyeAngles);
				VectorCopy(ent.origin, cent->gent->client->renderInfo.headPoint);
			}
			else
			{
				//FIXME: if head is missing, we should let the dismembered head set our eyePoint...
				gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, cent->gent->headBolt, &boltMatrix,
					tempAngles, ent.origin, cg.time, cgs.model_draw, cent->currentState.modelScale);
				gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, cent->gent->client->renderInfo.eyePoint);
				if (cent->gent->client->NPC_class == CLASS_RANCOR)
				{
					//temp hack
					gi.G2API_GiveMeVectorFromMatrix(boltMatrix, POSITIVE_X, temp_axis);
				}
				else
				{
					gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Y, temp_axis);
				}
				vectoangles(temp_axis, cent->gent->client->renderInfo.eyeAngles);
				//estimate where the neck would be...
				gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Z, temp_axis); //go down to find neck
				VectorMA(cent->gent->client->renderInfo.eyePoint, 8, temp_axis,
					cent->gent->client->renderInfo.headPoint);

				// Play the breath puffs (or not).
				CG_BreathPuffs(cent, tempAngles, ent.origin);
				CG_JetpackFlames(cent, tempAngles, ent.origin); // SJE 2026-12-03: jetpack flames / hover loop
				CG_BreathPuffsSith(cent, tempAngles, ent.origin);
			}
			//Get torsoPoint & torsoAngles
			if (cent->gent->chestBolt >= 0)
			{
				gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, cent->gent->chestBolt, &boltMatrix,
					tempAngles, ent.origin, cg.time, cgs.model_draw, cent->currentState.modelScale);
				gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, cent->gent->client->renderInfo.torsoPoint);
				gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Z, temp_axis);
				vectoangles(temp_axis, cent->gent->client->renderInfo.torsoAngles);
			}
			else
			{
				VectorCopy(ent.origin, cent->gent->client->renderInfo.torsoPoint);
				VectorClear(cent->gent->client->renderInfo.torsoAngles);
			}
			//get crotchPoint
			if (cent->gent->crotchBolt >= 0)
			{
				gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, cent->gent->crotchBolt,
					&boltMatrix,
					tempAngles, ent.origin, cg.time, cgs.model_draw, cent->currentState.modelScale);
				gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, cent->gent->client->renderInfo.crotchPoint);
			}
			else
			{
				VectorCopy(ent.origin, cent->gent->client->renderInfo.crotchPoint);
			}
			//NOTE: these are used for any case where an NPC fires and the next shot needs to come out
			//		of a new barrel/point.  That way the muzzleflash will draw on the old barrel/point correctly
			//NOTE: I'm only doing this for the saboteur right now - AT-STs might need this... others?
			vec3_t old_mp = { 0, 0, 0 };
			vec3_t old_md = { 0, 0, 0 };

			if (!calcedMp)
			{
				if (cent->gent && cent->gent->client && cent->gent->client->NPC_class == CLASS_ATST)
				{
					//FIXME: different for the three different weapon positions
					mdxaBone_t matrix = {};
					int bolt = 0;
					entityState_t* es = nullptr;

					es = &cent->currentState;

					// figure out where the actual model muzzle is
					if (es->weapon == WP_ATST_MAIN)
					{
						if (!es->number)
						{
							//player, just use left one, I guess
							if (cent->gent->alt_fire)
							{
								bolt = cent->gent->handRBolt;
							}
							else
							{
								bolt = cent->gent->handLBolt;
							}
						}
						else if (cent->gent->count > 0)
						{
							cent->gent->count = 0;
							bolt = cent->gent->handLBolt;
						}
						else
						{
							cent->gent->count = 1;
							bolt = cent->gent->handRBolt;
						}
					}
					else // ATST SIDE weapons
					{
						if (cent->gent->alt_fire)
						{
							bolt = cent->gent->genericBolt2;
						}
						else
						{
							bolt = cent->gent->genericBolt1;
						}
					}

					gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, bolt, &matrix, tempAngles,
						ent.origin, cg.time, cgs.model_draw, cent->currentState.modelScale);

					// work the matrix axis stuff into the original axis and origins used.
					gi.G2API_GiveMeVectorFromMatrix(matrix, ORIGIN, cent->gent->client->renderInfo.muzzlePoint);
					gi.G2API_GiveMeVectorFromMatrix(matrix, NEGATIVE_Y, cent->gent->client->renderInfo.muzzleDir);
				}
				else if (cent->gent && cent->gent->client && cent->gent->client->NPC_class == CLASS_GALAKMECH)
				{
					int bolt = -1;
					if (cent->gent->lockCount)
					{
						//using the big laser beam
						bolt = cent->gent->handLBolt;
					}
					else //repeater
					{
						if (cent->gent->alt_fire)
						{
							//fire from the lower barrel (not that anyone will ever notice this, but...)
							bolt = cent->gent->genericBolt3;
						}
						else
						{
							bolt = cent->gent->handRBolt;
						}
					}

					if (bolt == -1)
					{
						VectorCopy(ent.origin, cent->gent->client->renderInfo.muzzlePoint);
						AngleVectors(tempAngles, cent->gent->client->renderInfo.muzzleDir, nullptr, nullptr);
					}
					else
					{
						gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel, bolt, &boltMatrix,
							tempAngles, ent.origin, cg.time, cgs.model_draw,
							cent->currentState.modelScale);

						// work the matrix axis stuff into the original axis and origins used.
						gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN,
							cent->gent->client->renderInfo.muzzlePoint);
						gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Y,
							cent->gent->client->renderInfo.muzzleDir);
					}
				}
				// Set the Vehicle Muzzle Point and Direction.
				else if (cent->gent && cent->gent->client && cent->gent->client->NPC_class == CLASS_VEHICLE)
				{
					// Get the Position and Direction of the Tag and use that as our Muzzles Properties.
					mdxaBone_t matrix = {};
					vec3_t velocity = {};
					vec3_t muzzle_angles = {};
					VectorCopy(cent->gent->client->ps.velocity, velocity);
					velocity[2] = 0;
					VectorCopy(cent->lerpAngles, muzzle_angles);
					if (cent->gent->m_pVehicle->m_pVehicleInfo && cent->gent->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
					{
						//a walker's model stands level, its guns get their pitch from the head bone (as in MP)
						muzzle_angles[PITCH] = muzzle_angles[ROLL] = 0.0f;
					}
					for (int i = 0; i < MAX_VEHICLE_MUZZLES; i++)
					{
						if (cent->gent->m_pVehicle->m_iMuzzleTag[i] != -1)
						{
							gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->playerModel,
								cent->gent->m_pVehicle->m_iMuzzleTag[i], &matrix,
								muzzle_angles, ent.origin, cg.time, cgs.model_draw,
								cent->currentState.modelScale);
							gi.G2API_GiveMeVectorFromMatrix(matrix, ORIGIN,
								cent->gent->m_pVehicle->m_Muzzles[i].m_vMuzzlePos);
							gi.G2API_GiveMeVectorFromMatrix(matrix, NEGATIVE_Y,
								cent->gent->m_pVehicle->m_Muzzles[i].m_vMuzzleDir);
							VectorMA(cent->gent->m_pVehicle->m_Muzzles[i].m_vMuzzlePos, 0.075f, velocity,
								cent->gent->m_pVehicle->m_Muzzles[i].m_vMuzzlePos);
						}
						else
						{
							break;
						}
					}
				}
				else if (cent->gent->client && cent->gent->NPC
					&& cent->gent->s.weapon == WP_BLASTER_PISTOL //using blaster pistol
					&& cent->gent->weaponModel[1]) //one in each hand
				{
					qboolean get_both = qfalse;
					int old_one = 0;
					if (cent->muzzleFlashTime > 0 && w_data && !(cent->currentState.eFlags & EF_LOCKED_TO_WEAPON))
					{
						//we need to get both muzzles since we're toggling and we fired recently
						get_both = qtrue;
						old_one = cent->gent->count ? 0 : 1;
					}
					if (cent->gent->weaponModel[cent->gent->count] != -1
						&& cent->gent->ghoul2.size() > cent->gent->weaponModel[cent->gent->count]
						&& cent->gent->ghoul2[cent->gent->weaponModel[cent->gent->count]].mModelindex != -1)
					{
						//get whichever one we're using now
						mdxaBone_t matrix = {};
						// figure out where the actual model muzzle is
						gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->weaponModel[cent->gent->count], 0,
							&matrix, tempAngles, ent.origin, cg.time, cgs.model_draw,
							cent->currentState.modelScale);
						// work the matrix axis stuff into the original axis and origins used.
						gi.G2API_GiveMeVectorFromMatrix(matrix, ORIGIN,
							cent->gent->client->renderInfo.muzzlePoint);
						gi.G2API_GiveMeVectorFromMatrix(matrix, NEGATIVE_Y,
							cent->gent->client->renderInfo.muzzleDir);
					}
					//get the old one too, if needbe, and store it in muzzle2
					if (get_both
						&& cent->gent->weaponModel[old_one] != -1 //have a second weapon
						&& cent->gent->ghoul2.size() > cent->gent->weaponModel[old_one]
						//have a valid ghoul model index
						&& cent->gent->ghoul2[cent->gent->weaponModel[old_one]].mModelindex != -1)
						//model exists and was loaded
					{
						//saboteur commando, toggle the muzzle point back and forth between the two pistols each time he fires
						mdxaBone_t matrix = {};
						// figure out where the actual model muzzle is
						gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->weaponModel[old_one], 0, &matrix,
							tempAngles, ent.origin, cg.time, cgs.model_draw,
							cent->currentState.modelScale);
						// work the matrix axis stuff into the original axis and origins used.
						gi.G2API_GiveMeVectorFromMatrix(matrix, ORIGIN, old_mp);
						gi.G2API_GiveMeVectorFromMatrix(matrix, NEGATIVE_Y, old_md);
					}
				}
				else if (cent->gent->client
					&& cent->gent->s.weapon == WP_BLASTER_PISTOL //using blaster pistol
					&& cent->currentState.eFlags & EF2_DUAL_WEAPONS
					&& !G_IsRidingVehicle(cent->gent) //PM_WeaponOkOnVehicle
					&& cent->gent->weaponModel[1]) //one in each hand
				{
					qboolean get_both = qfalse;
					int old_one = 0;
					if (cent->muzzleFlashTime > 0 && w_data && !(cent->currentState.eFlags & EF_LOCKED_TO_WEAPON))
					{
						//we need to get both muzzles since we're toggling and we fired recently
						get_both = qtrue;
						old_one = cent->gent->count ? 0 : 1;
					}
					if (cent->gent->weaponModel[cent->gent->count] != -1
						&& cent->gent->ghoul2.size() > cent->gent->weaponModel[cent->gent->count]
						&& cent->gent->ghoul2[cent->gent->weaponModel[cent->gent->count]].mModelindex != -1)
					{
						//get whichever one we're using now
						mdxaBone_t matrix = {};
						// figure out where the actual model muzzle is
						gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->weaponModel[cent->gent->count], 0,
							&matrix, tempAngles, ent.origin, cg.time, cgs.model_draw,
							cent->currentState.modelScale);
						// work the matrix axis stuff into the original axis and origins used.
						gi.G2API_GiveMeVectorFromMatrix(matrix, ORIGIN,
							cent->gent->client->renderInfo.muzzlePoint);
						gi.G2API_GiveMeVectorFromMatrix(matrix, NEGATIVE_Y,
							cent->gent->client->renderInfo.muzzleDir);
					}
					//get the old one too, if needbe, and store it in muzzle2
					if (get_both
						&& cent->gent->weaponModel[old_one] != -1 //have a second weapon
						&& cent->gent->ghoul2.size() > cent->gent->weaponModel[old_one]
						//have a valid ghoul model index
						&& cent->gent->ghoul2[cent->gent->weaponModel[old_one]].mModelindex != -1)
						//model exists and was loaded
					{
						//saboteur commando, toggle the muzzle point back and forth between the two pistols each time he fires
						mdxaBone_t matrix = {};
						// figure out where the actual model muzzle is
						gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->weaponModel[old_one], 0, &matrix,
							tempAngles, ent.origin, cg.time, cgs.model_draw,
							cent->currentState.modelScale);
						// work the matrix axis stuff into the original axis and origins used.
						gi.G2API_GiveMeVectorFromMatrix(matrix, ORIGIN, old_mp);
						gi.G2API_GiveMeVectorFromMatrix(matrix, NEGATIVE_Y, old_md);
					}
				}
				else if (cent->gent->client
					&& cent->gent->s.weapon == WP_DROIDEKA
					&& !G_IsRidingVehicle(cent->gent) //PM_WeaponOkOnVehicle
					&& cent->gent->weaponModel[1]) //one in each hand
				{
					qboolean get_both = qfalse;
					int old_one = 0;
					if (cent->muzzleFlashTime > 0 && w_data && !(cent->currentState.eFlags & EF_LOCKED_TO_WEAPON))
					{
						//we need to get both muzzles since we're toggling and we fired recently
						get_both = qtrue;
						old_one = cent->gent->count ? 0 : 1;
					}
					if (cent->gent->weaponModel[cent->gent->count] != -1
						&& cent->gent->ghoul2.size() > cent->gent->weaponModel[cent->gent->count]
						&& cent->gent->ghoul2[cent->gent->weaponModel[cent->gent->count]].mModelindex != -1)
					{
						//get whichever one we're using now
						mdxaBone_t matrix = {};
						// figure out where the actual model muzzle is
						gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->weaponModel[cent->gent->count], 0,
							&matrix, tempAngles, ent.origin, cg.time, cgs.model_draw,
							cent->currentState.modelScale);
						// work the matrix axis stuff into the original axis and origins used.
						gi.G2API_GiveMeVectorFromMatrix(matrix, ORIGIN,
							cent->gent->client->renderInfo.muzzlePoint);
						gi.G2API_GiveMeVectorFromMatrix(matrix, NEGATIVE_Y,
							cent->gent->client->renderInfo.muzzleDir);
					}
					//get the old one too, if needbe, and store it in muzzle2
					if (get_both
						&& cent->gent->weaponModel[old_one] != -1 //have a second weapon
						&& cent->gent->ghoul2.size() > cent->gent->weaponModel[old_one]
						//have a valid ghoul model index
						&& cent->gent->ghoul2[cent->gent->weaponModel[old_one]].mModelindex != -1)
						//model exists and was loaded
					{
						//saboteur commando, toggle the muzzle point back and forth between the two pistols each time he fires
						mdxaBone_t matrix = {};
						// figure out where the actual model muzzle is
						gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->weaponModel[old_one], 0, &matrix,
							tempAngles, ent.origin, cg.time, cgs.model_draw,
							cent->currentState.modelScale);
						// work the matrix axis stuff into the original axis and origins used.
						gi.G2API_GiveMeVectorFromMatrix(matrix, ORIGIN, old_mp);
						gi.G2API_GiveMeVectorFromMatrix(matrix, NEGATIVE_Y, old_md);
					}
				}
				else if (cent->gent->weaponModel[0] != -1 &&
					cent->gent->ghoul2.size() > cent->gent->weaponModel[0] &&
					cent->gent->ghoul2[cent->gent->weaponModel[0]].mModelindex != -1)
				{
					mdxaBone_t matrix = {};
					// figure out where the actual model muzzle is
					gi.G2API_GetBoltMatrix(cent->gent->ghoul2, cent->gent->weaponModel[0], 0, &matrix, tempAngles,
						ent.origin, cg.time, cgs.model_draw, cent->currentState.modelScale);
					// work the matrix axis stuff into the original axis and origins used.
					gi.G2API_GiveMeVectorFromMatrix(matrix, ORIGIN, cent->gent->client->renderInfo.muzzlePoint);
					gi.G2API_GiveMeVectorFromMatrix(matrix, NEGATIVE_Y, cent->gent->client->renderInfo.muzzleDir);
					if (BG_GetWeaponVariant(cent->gent->client->ps.weaponVariant, cent->gent->client->ps.weapon))
					{
						// an SJE gun (weapon variant, 2026-10-31): its *flash tag lies at another angle than the stock
						// guns' (the flash went out sideways), so the flash points along his aim, as the original gun code does
						AngleVectors(cent->gent->client->ps.viewangles, cent->gent->client->renderInfo.muzzleDir, nullptr,
							nullptr);
					}
				}
				else
				{
					VectorCopy(cent->gent->client->renderInfo.eyePoint, cent->gent->client->renderInfo.muzzlePoint);
					AngleVectors(cent->gent->client->renderInfo.eyeAngles, cent->gent->client->renderInfo.muzzleDir,
						nullptr, nullptr);
				}
				cent->gent->client->renderInfo.mPCalcTime = cg.time;
			}

			// Draw Vehicle Muzzle Flashs.
			if (cent->gent && cent->gent->client && cent->gent->client->NPC_class == CLASS_VEHICLE)
			{
				for (int i = 0; i < MAX_VEHICLE_MUZZLES; i++)
				{
					if (cent->gent->m_pVehicle->m_Muzzles[i].m_bFired)
					{
						const char* effect = &weaponData[cent->gent->m_pVehicle->m_pVehicleInfo->weapMuzzle[i]].
							mMuzzleEffect[0];
						if (effect)
						{
							theFxScheduler.PlayEffect(effect, cent->gent->m_pVehicle->m_Muzzles[i].m_vMuzzlePos,
								cent->gent->m_pVehicle->m_Muzzles[i].m_vMuzzleDir);
						}
						cent->gent->m_pVehicle->m_Muzzles[i].m_bFired = false;
					}
				}
			}
			// Pick the right effect for the type of weapon we are, defaults to no effect unless explicitly specified
			else if (cent->muzzleFlashTime > 0 && w_data && !(cent->currentState.eFlags & EF_LOCKED_TO_WEAPON))
			{
				const char* effect = nullptr;

				cent->muzzleFlashTime = 0;

				// Try and get a default muzzle so we have one to fall back on
				if (w_data->mMuzzleEffect[0])
				{
					effect = &w_data->mMuzzleEffect[0];
				}

				if (cent->alt_fire)
				{
					// We're alt-firing, so see if we need to override with a custom alt-fire effect
					if (w_data->mAltMuzzleEffect[0])
					{
						effect = &w_data->mAltMuzzleEffect[0];
					}
				}
				{
					const char* variant_fx = CG_WeaponVariantMuzzleFx(&cent->currentState, cent->alt_fire); // an SJE gun's own (2026-10-31)
					if (variant_fx)
					{
						effect = variant_fx;
					}
				}

				if (effect && effect[0]) // "" = an SJE gun whose own flash is missing: no stock flash (2026-11-26)
				{
					if (cent->gent && (cent->gent->NPC ||
						cent->gent->s.weapon == WP_BLASTER_PISTOL && cent->currentState.eFlags &
						EF2_DUAL_WEAPONS
						&& !G_IsRidingVehicle(cent->gent))) //PM_WeaponOkOnVehicle)
					{
						if (!VectorCompare(old_mp, vec3_origin)
							&& !VectorCompare(old_md, vec3_origin))
						{
							//we have an old muzzlePoint we want to use
							theFxScheduler.PlayEffect(effect, old_mp, old_md);
						}
						else
						{
							//use the current one
							theFxScheduler.PlayEffect(effect, cent->gent->client->renderInfo.muzzlePoint,
								cent->gent->client->renderInfo.muzzleDir);
						}
					}
					else if (cent->gent->s.weapon == WP_DROIDEKA && !G_IsRidingVehicle(cent->gent)) //PM_WeaponOkOnVehicle)
					{
						if (!VectorCompare(old_mp, vec3_origin) && !VectorCompare(old_md, vec3_origin))
						{
							//we have an old muzzlePoint we want to use
							theFxScheduler.PlayEffect(effect, old_mp, old_md);
						}
						else
						{
							//use the current one
							theFxScheduler.PlayEffect(effect, cent->gent->client->renderInfo.muzzlePoint,
								cent->gent->client->renderInfo.muzzleDir);
						}
					}
					else
					{
						// We got an effect and we're firing, so let 'er rip.
						theFxScheduler.PlayEffect(effect, cent->currentState.clientNum);
					}
				}
			}

			if (!in_camera && cent->muzzleOverheatTime > 0 && w_data)
			{
				if (!cg.renderingThirdPerson && cg_trueguns.integer)
				{
				}
				else
				{
					const char* effect = nullptr;

					if (w_data->mOverloadMuzzleEffect[0])
					{
						effect = &w_data->mOverloadMuzzleEffect[0];
					}

					if (effect)
					{
						if (cent->gent && (cent->gent->NPC ||
							cent->gent->s.weapon == WP_BLASTER_PISTOL &&
							cent->currentState.eFlags & EF2_DUAL_WEAPONS &&
							!G_IsRidingVehicle(cent->gent))) //PM_WeaponOkOnVehicle)
						{
							if (!VectorCompare(old_mp, vec3_origin) && !VectorCompare(old_md, vec3_origin))
							{
								//we have an old muzzlePoint we want to use
								theFxScheduler.PlayEffect(effect, old_mp, old_md);
							}
							else
							{
								//use the current one
								theFxScheduler.PlayEffect(effect, cent->gent->client->renderInfo.muzzlePoint,
									cent->gent->client->renderInfo.muzzleDir);
							}
						}
						else if (cent->gent->s.weapon == WP_DROIDEKA && !G_IsRidingVehicle(cent->gent)) //PM_WeaponOkOnVehicle)
						{
							if (!VectorCompare(old_mp, vec3_origin) && !VectorCompare(old_md, vec3_origin))
							{
								//we have an old muzzlePoint we want to use
								theFxScheduler.PlayEffect(effect, old_mp, old_md);
							}
							else
							{
								//use the current one
								theFxScheduler.PlayEffect(effect, cent->gent->client->renderInfo.muzzlePoint,
									cent->gent->client->renderInfo.muzzleDir);
							}
						}
						else
						{
							// We got an effect and we're firing, so let 'er rip.
							theFxScheduler.PlayEffect(effect, cent->currentState.clientNum);
						}
					}
					cent->muzzleOverheatTime = 0;
				}
			}

			//play special force effects

			if (cent->gent->NPC && (cent->gent->NPC->confusionTime > cg.time || cent->gent->NPC->charmedTime > cg.time
				|| cent->gent->NPC->controlledTime > cg.time))
			{
				// we are currently confused, so play an effect at the headBolt position
				if (TIMER_Done(cent->gent, "confusionEffectDebounce"))
				{
					//ARGH!!!
					theFxScheduler.PlayEffect(cgs.effects.forceConfusion, cent->gent->client->renderInfo.eyePoint);
					TIMER_Set(cent->gent, "confusionEffectDebounce", 1000);
				}
			}

			if (cent->gent->client && cent->gent->forcePushTime > cg.time)
			{
				//being pushed
				CG_ForcePushBodyBlur(cent, ent.origin, tempAngles);
			}

			if (cent->gent->client->ps.forcePowersActive & 1 << FP_DEADLYSIGHT)
			{
				//doing the gripping
				CG_ForceDeadlySightBlur(cent->gent->client->renderInfo.headPoint);
			}

			if (cent->gent->client->ps.forcePowersActive & 1 << FP_GRIP)
			{
				//doing the gripping
				CG_ForcePushBlur(cent->gent->client->renderInfo.handLPoint, qtrue);
			}
			if (cent->gent->client->ps.forcePowersActive & 1 << FP_GRASP)
			{
				//doing the gripping
				CG_ForceGrabBlur(cent->gent->client->renderInfo.handLPoint);
			}

			if (cent->gent->client->ps.eFlags & EF_FORCE_GRIPPED)
			{
				//being gripped
				CG_ForcePushBlur(cent->gent->client->renderInfo.headPoint, qtrue);
			}

			if (cent->gent->client && cent->gent->client->ps.powerups[PW_SHOCKED] > cg.time && CG_ContinuousFxReady(cent->currentState.number, CFX_SHOCKED))
			{
				//being electrocuted
				CG_ForceElectrocution(cent, ent.origin, tempAngles, cgs.media.boltShader);
			}

			if (cent->gent->client && cent->gent->client->ps.powerups[PW_STUNNED] > cg.time && CG_ContinuousFxReady(cent->currentState.number, CFX_STUNNED))
			{
				//being electrocuted
				CG_ForceElectrocution(cent, ent.origin, tempAngles, cgs.media.shockShader);
			}

			if ((cent->gent->client->ps.eFlags & EF_FORCE_DRAINED
				|| cent->currentState.powerups & 1 << PW_DRAINED) && CG_ContinuousFxReady(cent->currentState.number, CFX_DRAINED))
			{
				//being drained
				//do red electricity lines off them and red drain shell on them
				CG_ForceElectrocution(cent, ent.origin, tempAngles, cgs.media.drainShader, qtrue);
			}

			// scorch marks where the lightning hits (DH 2026-11-02)
			if (cent->gent->client->ps.forcePowersActive & 1 << FP_LIGHTNING)
			{
				CG_LightningScorch(cent, cent->gent->client->ps.forcePowerLevel[FP_LIGHTNING], 0);
			}
			if (cent->gent->client->ps.forcePowersActive & 1 << FP_LIGHTNING_STRIKE)
			{
				CG_LightningScorch(cent, cent->gent->client->ps.forcePowerLevel[FP_LIGHTNING_STRIKE], 1);
			}

			if (cent->gent->client->ps.forcePowersActive & 1 << FP_LIGHTNING_STRIKE && CG_ContinuousFxReady(cent->currentState.number, CFX_LIGHTNING_STRIKE))
			{
				//doing the electrocuting
				vec3_t t_ang = {};
				VectorCopy(cent->lerpAngles, t_ang);
				if (cent->gent->client->ps.forcePowerLevel[FP_LIGHTNING_STRIKE] > FORCE_LEVEL_2)
				{
					//arc
					vec3_t fx_axis[3] = {};
					AnglesToAxis(t_ang, fx_axis);
					theFxScheduler.PlayEffect(cgs.effects.yellowlightningwide,
						cent->gent->client->renderInfo.handLPoint, fx_axis);
				}
				else
				{
					vec3_t fx_dir = {};
					//line
					AngleVectors(t_ang, fx_dir, nullptr, nullptr);
					theFxScheduler.PlayEffect(cgs.effects.yellowlightning, cent->gent->client->renderInfo.handLPoint,
						fx_dir);
				}
			}

			if (cent->gent->client->ps.forcePowersActive & 1 << FP_LIGHTNING && CG_ContinuousFxReady(cent->currentState.number, CFX_LIGHTNING))
			{
				//doing the electrocuting
				vec3_t t_ang = {};
				VectorCopy(cent->lerpAngles, t_ang);
				if (cent->gent->client->ps.forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_2)
				{
					//arc
					vec3_t fxAxis[3] = {};
					AnglesToAxis(t_ang, fxAxis);

					if (cent->gent->client->NPC_class == CLASS_DESANN)
					{
						if (cg_com_outcast.integer == 2) //jko version
						{
							theFxScheduler.PlayEffect(cgs.effects.redlightningwide,
								cent->gent->client->renderInfo.handLPoint, fxAxis);
						}
						else
						{
							theFxScheduler.PlayEffect(cgs.effects.forceLightningWide,
								cent->gent->client->renderInfo.handLPoint, fxAxis);
						}
					}
					else if (cent->gent->client->NPC_class == CLASS_ALORA)
					{
						if (cg_com_outcast.integer == 2) //jko version
						{
							theFxScheduler.PlayEffect(cgs.effects.purplelightningwide,
								cent->gent->client->renderInfo.handLPoint, fxAxis);
						}
						else
						{
							theFxScheduler.PlayEffect(cgs.effects.forceLightningWide,
								cent->gent->client->renderInfo.handLPoint, fxAxis);
						}
					}
					else if (cent->gent->client->NPC_class == CLASS_TAVION)
					{
						if (cg_com_outcast.integer == 2) //jko version
						{
							theFxScheduler.PlayEffect(cgs.effects.purplelightningwide,
								cent->gent->client->renderInfo.handLPoint, fxAxis);
						}
						else
						{
							theFxScheduler.PlayEffect(cgs.effects.forceLightningWide,
								cent->gent->client->renderInfo.handLPoint, fxAxis);
						}
					}
					else if (cent->gent->client->NPC_class == CLASS_KYLE || (cg_com_outcast.integer == 1 || cg_com_outcast.integer == 4) && cent->gent->client->NPC_class == CLASS_PLAYER)
					{
						theFxScheduler.PlayEffect(cgs.effects.yellowlightningwide,
							cent->gent->client->renderInfo.handLPoint, fxAxis);
					}
					else if (cent->gent->client->NPC_class == CLASS_SHADOWTROOPER)
					{
						theFxScheduler.PlayEffect(cgs.effects.greenlightningwide,
							cent->gent->client->renderInfo.handLPoint, fxAxis);
					}
					else
					{
						theFxScheduler.PlayEffect(cgs.effects.forceLightningWide,
							cent->gent->client->renderInfo.handLPoint, fxAxis);
					}

					if (cent->gent->client->ps.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING
						|| cent->gent->client->ps.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_NEW
						|| cent->gent->client->ps.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_OLD
						|| cent->gent->client->ps.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_START
						|| cent->gent->client->ps.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_HOLD
						|| cent->gent->client->ps.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_RELEASE)
					{
						//jackin' 'em up, Palpatine-style
						if (cent->gent->client->NPC_class == CLASS_DESANN)
						{
							if (cg_com_outcast.integer == 2) //jko version
							{
								theFxScheduler.PlayEffect(cgs.effects.redlightningwide,
									cent->gent->client->renderInfo.handRPoint, fxAxis);
							}
							else
							{
								theFxScheduler.PlayEffect(cgs.effects.forceLightningWide,
									cent->gent->client->renderInfo.handRPoint, fxAxis);
							}
						}
						else if (cent->gent->client->NPC_class == CLASS_ALORA)
						{
							if (cg_com_outcast.integer == 2) //jko version
							{
								theFxScheduler.PlayEffect(cgs.effects.purplelightningwide,
									cent->gent->client->renderInfo.handRPoint, fxAxis);
							}
							else
							{
								theFxScheduler.PlayEffect(cgs.effects.forceLightningWide,
									cent->gent->client->renderInfo.handRPoint, fxAxis);
							}
						}
						else if (cent->gent->client->NPC_class == CLASS_TAVION)
						{
							if (cg_com_outcast.integer == 2) //jko version
							{
								theFxScheduler.PlayEffect(cgs.effects.purplelightningwide,
									cent->gent->client->renderInfo.handRPoint, fxAxis);
							}
							else
							{
								theFxScheduler.PlayEffect(cgs.effects.forceLightningWide,
									cent->gent->client->renderInfo.handRPoint, fxAxis);
							}
						}
						else if (cent->gent->client->NPC_class == CLASS_KYLE || (cg_com_outcast.integer == 1 || cg_com_outcast.integer == 4) && cent->gent->client->NPC_class == CLASS_PLAYER)
						{
							theFxScheduler.PlayEffect(cgs.effects.yellowlightningwide,
								cent->gent->client->renderInfo.handRPoint, fxAxis);
						}
						else if (cent->gent->client->NPC_class == CLASS_SHADOWTROOPER)
						{
							theFxScheduler.PlayEffect(cgs.effects.greenlightningwide,
								cent->gent->client->renderInfo.handRPoint, fxAxis);
						}
						else
						{
							theFxScheduler.PlayEffect(cgs.effects.forceLightningWide,
								cent->gent->client->renderInfo.handRPoint, fxAxis);
						}
					}
				}
				else
				{
					vec3_t fx_dir = {};
					//line
					if (cent->gent->client->ps.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING
						|| cent->gent->client->ps.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_NEW
						|| cent->gent->client->ps.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_OLD
						|| cent->gent->client->ps.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_START
						|| cent->gent->client->ps.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_HOLD
						|| cent->gent->client->ps.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_RELEASE)
					{
						//jackin' 'em up, Palpatine-style
						AngleVectors(t_ang, fx_dir, nullptr, nullptr);

						if (cent->gent->client->NPC_class == CLASS_DESANN)
						{
							if (cg_com_outcast.integer == 2) //jko version
							{
								theFxScheduler.PlayEffect(cgs.effects.redlightning,
									cent->gent->client->renderInfo.handRPoint, fx_dir);
							}
							else
							{
								theFxScheduler.PlayEffect(cgs.effects.forceLightning,
									cent->gent->client->renderInfo.handRPoint, fx_dir);
							}
						}
						else if (cent->gent->client->NPC_class == CLASS_ALORA)
						{
							if (cg_com_outcast.integer == 2) //jko version
							{
								theFxScheduler.PlayEffect(cgs.effects.purplelightning,
									cent->gent->client->renderInfo.handRPoint, fx_dir);
							}
							else
							{
								theFxScheduler.PlayEffect(cgs.effects.forceLightning,
									cent->gent->client->renderInfo.handRPoint, fx_dir);
							}
						}
						else if (cent->gent->client->NPC_class == CLASS_TAVION)
						{
							if (cg_com_outcast.integer == 2) //jko version
							{
								theFxScheduler.PlayEffect(cgs.effects.purplelightning,
									cent->gent->client->renderInfo.handRPoint, fx_dir);
							}
							else
							{
								theFxScheduler.PlayEffect(cgs.effects.forceLightning,
									cent->gent->client->renderInfo.handRPoint, fx_dir);
							}
						}
						else if (cent->gent->client->NPC_class == CLASS_KYLE || (cg_com_outcast.integer == 1 || cg_com_outcast.integer == 4) && cent->gent->client->NPC_class == CLASS_PLAYER)
						{
							theFxScheduler.PlayEffect(cgs.effects.yellowlightning,
								cent->gent->client->renderInfo.handRPoint, fx_dir);
						}
						else if (cent->gent->client->NPC_class == CLASS_SHADOWTROOPER)
						{
							theFxScheduler.PlayEffect(cgs.effects.greenlightning,
								cent->gent->client->renderInfo.handRPoint, fx_dir);
						}
						else
						{
							theFxScheduler.PlayEffect(cgs.effects.forceLightning,
								cent->gent->client->renderInfo.handRPoint, fx_dir);
						}
					}
					AngleVectors(t_ang, fx_dir, nullptr, nullptr);

					if (cent->gent->client->NPC_class == CLASS_DESANN)
					{
						if (cg_com_outcast.integer == 2) //jko version
						{
							theFxScheduler.PlayEffect(cgs.effects.redlightning,
								cent->gent->client->renderInfo.handLPoint, fx_dir);
						}
						else
						{
							theFxScheduler.PlayEffect(cgs.effects.forceLightning,
								cent->gent->client->renderInfo.handLPoint, fx_dir);
						}
					}
					else if (cent->gent->client->NPC_class == CLASS_ALORA)
					{
						if (cg_com_outcast.integer == 2) //jko version
						{
							theFxScheduler.PlayEffect(cgs.effects.purplelightning,
								cent->gent->client->renderInfo.handLPoint, fx_dir);
						}
						else
						{
							theFxScheduler.PlayEffect(cgs.effects.forceLightning,
								cent->gent->client->renderInfo.handLPoint, fx_dir);
						}
					}
					else if (cent->gent->client->NPC_class == CLASS_TAVION)
					{
						if (cg_com_outcast.integer == 2) //jko version
						{
							theFxScheduler.PlayEffect(cgs.effects.purplelightning,
								cent->gent->client->renderInfo.handLPoint, fx_dir);
						}
						else
						{
							theFxScheduler.PlayEffect(cgs.effects.forceLightning,
								cent->gent->client->renderInfo.handLPoint, fx_dir);
						}
					}
					else if (cent->gent->client->NPC_class == CLASS_KYLE || (cg_com_outcast.integer == 1 || cg_com_outcast.integer == 4) && cent->gent->client->NPC_class == CLASS_PLAYER)
					{
						theFxScheduler.PlayEffect(cgs.effects.yellowlightning,
							cent->gent->client->renderInfo.handLPoint, fx_dir);
					}
					else if (cent->gent->client->NPC_class == CLASS_SHADOWTROOPER)
					{
						theFxScheduler.PlayEffect(cgs.effects.greenlightning, cent->gent->client->renderInfo.handLPoint,
							fx_dir);
					}
					else
					{
						theFxScheduler.PlayEffect(cgs.effects.forceLightning, cent->gent->client->renderInfo.handLPoint,
							fx_dir);
					}
				}
			}

			if (cent->gent->client->ps.eFlags & EF_POWERING_ROSH && CG_ContinuousFxReady(cent->currentState.number, CFX_ROSH))
			{
				vec3_t t_ang = {}, fx_dir = {};
				VectorCopy(cent->lerpAngles, t_ang);
				AngleVectors(t_ang, fx_dir, nullptr, nullptr);
				theFxScheduler.PlayEffect(cgs.effects.forceDrain, cent->gent->client->renderInfo.handLPoint, fx_dir);
				//theFxScheduler.RegisterEffect( "force/dr1" )
			}

			if (cent->gent->client->ps.forcePowersActive & 1 << FP_DRAIN
				&& cent->gent->client->ps.forceDrainentity_num >= ENTITYNUM_WORLD && CG_ContinuousFxReady(cent->currentState.number, CFX_DRAIN))
			{
				//doing the draining and not on a single person
				vec3_t t_ang = {};
				VectorCopy(cent->lerpAngles, t_ang);
				if (cent->gent->client->ps.forcePowerLevel[FP_DRAIN] > FORCE_LEVEL_2)
				{
					//arc
					vec3_t fx_axis[3] = {};
					AnglesToAxis(t_ang, fx_axis);
					theFxScheduler.PlayEffect(cgs.effects.forceDrainWide, cent->gent->client->renderInfo.handLPoint,
						fx_axis);
				}
				else
				{
					vec3_t fx_dir = {};
					//line
					AngleVectors(t_ang, fx_dir, nullptr, nullptr);
					theFxScheduler.PlayEffect(cgs.effects.forceDrain, cent->gent->client->renderInfo.handLPoint,
						fx_dir);
				}
			}
			//spotlight?
			if (cent->currentState.eFlags & EF_SPOTLIGHT)
			{
				//FIXME: player's view should glare/flare if look at this... maybe build into the effect?
				// hack for the spotlight
				vec3_t org = {}, eye_fwd = {};

				AngleVectors(cent->gent->client->renderInfo.eyeAngles, eye_fwd, nullptr, nullptr);
				theFxScheduler.PlayEffect("rockettrooper/light_cone", cent->gent->client->renderInfo.eyePoint, eye_fwd);
				// stay a bit back from the server-side's trace impact point...this may not be enough?
				VectorMA(cent->gent->client->renderInfo.eyePoint, cent->gent->speed - 5, eye_fwd, org);
				float radius = cent->gent->speed;
				if (radius < 128.0f)
				{
					radius = 128.0f;
				}
				else if (radius > 1024.0f)
				{
					radius = 1024.0f;
				}
				cgi_R_AddLightToScene(org, radius, 1.0f, 1.0f, 1.0f);
			}
		}
		CG_ClothForcePush(cent);
		CG_GrassForceWave(cent);
		//"refraction" effect -rww
		if (cent->gent->client->ps.powerups[PW_FORCE_PUSH] > cg.time)
		{
			if ((cent->gent->client->ps.weapon == WP_NONE || cent->gent->client->ps.weapon == WP_MELEE) && cent->gent->
				client->ps.groundEntityNum == ENTITYNUM_NONE)
			{
				vec3_t blue = {};
				VectorScale(colorTable[CT_LTBLUE1], 255.0f, blue);
				CG_ForcePushRefraction(cent->gent->client->renderInfo.crotchPoint, cent, 2.0f, blue);
			}
			else
			{
				CG_ForcePushBlur(cent->gent->client->renderInfo.handLPoint);

				if (cent->gent->client->ps.weapon == WP_NONE || cent->gent->client->ps.weapon == WP_MELEE || cent->
					currentState.weapon == WP_SABER && !cent->gent->client->ps.SaberActive())
				{
					CG_ForcePushBlur(cent->gent->client->renderInfo.handRPoint);
				}
			}
		}
		else if (cent->gent->client->ps.powerups[PW_FORCE_REPULSE] > cg.time)
		{
			vec3_t blue = {};
			VectorScale(colorTable[CT_LTBLUE1], 255.0f, blue);
			cgi_R_AddLightToScene(cent->lerpOrigin, 200 + (rand() & 31), 0.2f, 0.2f, 1.0f);

			CG_ForceRepulseRefraction(cent->gent->client->renderInfo.crotchPoint, cent, 2.0f, blue);
		}
		else if (cent->gent->client->ps.powerups[PW_FORCE_PUSH_RHAND] > cg.time)
		{
			if ((cent->gent->client->ps.weapon == WP_NONE || cent->gent->client->ps.weapon == WP_MELEE) && cent->gent->
				client->ps.groundEntityNum == ENTITYNUM_NONE)
			{
				vec3_t blue = {};
				VectorScale(colorTable[CT_LTBLUE1], 255.0f, blue);
				CG_ForcePushRefraction(cent->gent->client->renderInfo.crotchPoint, cent, 2.0f, blue);
			}
			else
			{
				CG_ForcePushBlur(cent->gent->client->renderInfo.handLPoint);

				if (cent->gent->client->ps.weapon == WP_NONE || cent->gent->client->ps.weapon == WP_MELEE || cent->
					currentState.weapon == WP_SABER && !cent->gent->client->ps.SaberActive())
				{
					CG_ForcePushBlur(cent->gent->client->renderInfo.handRPoint);
				}
			}
		}
		else
		{
			cent->gent->client->ps.forcePowersActive &= ~(1 << FP_PULL);
		}

		//bolted effects
		CG_BoltedEffects(cent);
		//As good a place as any, I suppose, to do this keyframed sound thing
		CGG2_AnimEvents(cent);
		//setup old system for gun to look at
		if (cent->gent && cent->gent->client && cent->gent->client->ps.weapon == WP_SABER)
		{
			if (!PM_KickingAnim(cent->gent->client->ps.torsoAnim)
				|| cent->gent->client->ps.torsoAnim == BOTH_A7_KICK_S)
			{
				//not kicking (unless it's the spinning kick)
				if (cg_timescale.value < 1.0f && cent->gent->client->ps.forcePowersActive & 1 << FP_SPEED)
				{
					int wait = floor(static_cast<float>(FRAMETIME) / 2.0f);
					//sanity check
					if (cent->gent->client->ps.saberDamageDebounceTime - cg.time > wait)
					{
						//when you unpause the game with force speed on, the time gets *really* wiggy...
						cent->gent->client->ps.saberDamageDebounceTime = cg.time + wait;
					}
					if (cent->gent->client->ps.saberDamageDebounceTime <= cg.time)
					{
						//FIXME: this causes an ASSLOAD of effects
						WP_SabersDamageTrace(cent->gent, qtrue);
						wp_saber_update_old_blade_data(cent->gent);
						cent->gent->client->ps.saberDamageDebounceTime = cg.time + floor(
							static_cast<float>(wait) * cg_timescale.value);
					}
				}
			}
		}
	}
	else
	{
		refEntity_t legs = {};
		refEntity_t torso = {};
		refEntity_t head = {};
		refEntity_t gun = {};
		refEntity_t flash = {};
		refEntity_t flashlight = {};
		int renderfx = 0;

		/*
		Ghoul2 Insert End
		*/

		memset(&legs, 0, sizeof legs);
		memset(&torso, 0, sizeof torso);
		memset(&head, 0, sizeof head);
		memset(&gun, 0, sizeof gun);
		memset(&flash, 0, sizeof flash);
		memset(&flashlight, 0, sizeof flashlight);

		// Weapon sounds may need to be stopped, so check now
		CG_StopWeaponSounds(cent);

		//FIXME: pass in the axis/angles offset between the tag_torso and the tag_head?
		// get the rotation information
		CG_PlayerAngles(cent, legs.axis, torso.axis, head.axis);
		if (cent->gent && cent->gent->client)
		{
			cent->gent->client->ps.legsYaw = cent->lerpAngles[YAW];
		}

		// get the animation state (after rotation, to allow feet shuffle)
		// NB: Also plays keyframed animSounds (Bob- hope you dont mind, I was here late and at about 5:30 Am i needed to do something to keep me awake and i figured you wouldn't mind- you might want to check it, though, to make sure I wasn't smoking crack and missed something important, it is pretty late and I'm getting pretty close to being up for 24 hours here, so i wouldn't doubt if I might have messed something up, but i tested it and it looked right.... noticed in old code base i was doing it wrong too, whic            h explains why I was getting so many damn sounds all the time!  I had to lower the probabilities because it seemed like i was getting way too many sounds, and that was the problem!  Well, should be fixed now I think...)
		CG_PlayerAnimation(cent, &legs.oldframe, &legs.frame, &legs.backlerp,
			&torso.oldframe, &torso.frame, &torso.backlerp);

		cent->gent->client->renderInfo.legsFrame = cent->pe.legs.frame;
		cent->gent->client->renderInfo.torsoFrame = cent->pe.torso.frame;

		// add powerups floating behind the player
		CG_PlayerPowerups(cent);

		// add the shadow
		shadow = CG_PlayerShadow(cent, &shadowPlane);

		// add a water splash if partially in and out of water
		CG_PlayerSplash(cent);

		// if we've been hit, display proper fullscreen fx
		CG_PlayerHitFX(cent); //

		// get the player model information
		renderfx = 0;

		if (!cg.renderingThirdPerson || cg.zoomMode)
		{
			if (cg.snap->ps.viewEntity <= 0 || cg.snap->ps.viewEntity >= ENTITYNUM_WORLD)
			{
				//no viewentity
				if (cent->currentState.number == cg.snap->ps.clientNum)
				{
					//I am the player
					if (cg.zoomMode || !cg_trueguns.integer && cg.snap->ps.weapon != WP_SABER && cg.snap->ps.weapon !=
						WP_MELEE || cg.snap->ps.weapon == WP_SABER && cg_truesaberonly.integer)
					{
						//not using saber or fists
						renderfx = RF_THIRD_PERSON; // only draw in mirrors
					}
				}
			}
			else if (cent->currentState.number == cg.snap->ps.viewEntity)
			{
				//I am the view entity
				if (cg.zoomMode || !cg_trueguns.integer && cg.snap->ps.weapon != WP_SABER && cg.snap->ps.weapon !=
					WP_MELEE || cg.snap->ps.weapon == WP_SABER && cg_truesaberonly.integer)
				{
					//not using saber or fists
					renderfx = RF_THIRD_PERSON; // only draw in mirrors
				}
			}
		}

		if ((cg_shadows.integer == 2) || (cg_shadows.integer == 3 && shadow))
		{
			renderfx |= RF_SHADOW_PLANE;
		}
		renderfx |= RF_LIGHTING_ORIGIN; // use the same origin for all
		if (cent->gent->NPC && cent->gent->NPC->scriptFlags & SCF_MORELIGHT)
		{
			renderfx |= RF_MORELIGHT; //bigger than normal min light
		}

		if (cent->gent && cent->gent->client)
		{
			VectorCopy(cent->lerpOrigin, cent->gent->client->renderInfo.headPoint);
			VectorCopy(cent->lerpOrigin, cent->gent->client->renderInfo.handRPoint);
			VectorCopy(cent->lerpOrigin, cent->gent->client->renderInfo.handLPoint);
			VectorCopy(cent->lerpOrigin, cent->gent->client->renderInfo.footRPoint);
			VectorCopy(cent->lerpOrigin, cent->gent->client->renderInfo.footLPoint);
			VectorCopy(cent->lerpOrigin, cent->gent->client->renderInfo.torsoPoint);
			VectorCopy(cent->lerpAngles, cent->gent->client->renderInfo.torsoAngles);
			VectorCopy(cent->lerpOrigin, cent->gent->client->renderInfo.crotchPoint);
		}
		if (cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD && cg.snap->ps.viewEntity == cent->
			currentState.clientNum)
		{
			//player is in an entity camera view, ME
			VectorCopy(cent->lerpOrigin, cent->gent->client->renderInfo.eyePoint);
			VectorCopy(cent->lerpAngles, cent->gent->client->renderInfo.eyeAngles);
			VectorCopy(cent->lerpOrigin, cent->gent->client->renderInfo.headPoint);
		}
		//
		// add the legs
		//
		legs.hModel = ci->legsModel;
		legs.customSkin = ci->legsSkin;

		VectorCopy(cent->lerpOrigin, legs.origin);

		//Scale applied to a refEnt will apply to any models attached to it...
		//This seems to copy the scale to every piece attached, kinda cool, but doesn't
		//allow the body to be scaled up without scaling a bolt on or whatnot...
		//Only apply scale if it's not 100% scale...
		if (cent->currentState.modelScale[0] != 0.0f)
		{
			VectorScale(legs.axis[0], cent->currentState.modelScale[0], legs.axis[0]);
			legs.nonNormalizedAxes = qtrue;
		}

		if (cent->currentState.modelScale[1] != 0.0f)
		{
			VectorScale(legs.axis[1], cent->currentState.modelScale[1], legs.axis[1]);
			legs.nonNormalizedAxes = qtrue;
		}

		if (cent->currentState.modelScale[2] != 0.0f)
		{
			VectorScale(legs.axis[2], cent->currentState.modelScale[2], legs.axis[2]);
			legs.nonNormalizedAxes = qtrue;
			if (!static_scale)
			{
				//FIXME:? need to know actual height of leg model bottom to origin, not hardcoded
				legs.origin[2] += 24 * (cent->currentState.modelScale[2] - 1);
			}
		}

		VectorCopy(legs.origin, legs.lightingOrigin);
		legs.shadowPlane = shadowPlane;
		legs.renderfx = renderfx;
		VectorCopy(legs.origin, legs.oldorigin); // don't positionally lerp at all

		CG_AddRefEntityWithPowerups(&legs, cent->currentState.powerups, cent);

		// if the model failed, allow the default nullmodel to be displayed
		if (!legs.hModel)
		{
			return;
		}

		//
		// add the torso
		//
		torso.hModel = ci->torsoModel;
		if (torso.hModel)
		{
			const weaponInfo_t* weapon = nullptr;
			orientation_t tag_torso = {};

			torso.customSkin = ci->torsoSkin;

			VectorCopy(cent->lerpOrigin, torso.lightingOrigin);

			CG_PositionRotatedEntityOnTag(&torso, &legs, legs.hModel, "tag_torso", &tag_torso);
			VectorCopy(torso.origin, cent->gent->client->renderInfo.torsoPoint);
			vectoangles(tag_torso.axis[0], cent->gent->client->renderInfo.torsoAngles);

			torso.shadowPlane = shadowPlane;
			torso.renderfx = renderfx;

			CG_AddRefEntityWithPowerups(&torso, cent->currentState.powerups, cent);

			//
			// add the head
			//
			head.hModel = ci->headModel;
			if (head.hModel)
			{
				orientation_t tag_head = {};

				//Deal with facial expressions
				//CG_PlayerHeadExtension( cent, &head );

				VectorCopy(cent->lerpOrigin, head.lightingOrigin);

				CG_PositionRotatedEntityOnTag(&head, &torso, torso.hModel, "tag_head", &tag_head);
				VectorCopy(head.origin, cent->gent->client->renderInfo.headPoint);
				vectoangles(tag_head.axis[0], cent->gent->client->renderInfo.headAngles);

				head.shadowPlane = shadowPlane;
				head.renderfx = renderfx;

				CG_AddRefEntityWithPowerups(&head, cent->currentState.powerups, cent);

				if (cent->gent && cent->gent->NPC && (cent->gent->NPC->confusionTime > cg.time || cent->gent->NPC->
					charmedTime > cg.time || cent->gent->NPC->controlledTime > cg.time))
				{
					// we are currently confused, so play an effect
					if (TIMER_Done(cent->gent, "confusionEffectDebounce"))
					{
						//ARGH!!!
						theFxScheduler.PlayEffect(cgs.effects.forceConfusion, head.origin);
						TIMER_Set(cent->gent, "confusionEffectDebounce", 1000);
					}
				}

				if (!calcedMp)
				{
					//First person player's eyePoint and eyeAngles should be copies from cg.refdef...
					//Calc this client's eyepoint
					VectorCopy(head.origin, cent->gent->client->renderInfo.eyePoint);
					// race is gone, eyepoint should refer to the tag/bolt on the model... if this breaks something let me know - dmv
					//	VectorMA( cent->gent->client->renderInfo.eyePoint, CG_EyePointOfsForRace[cent->gent->client->race][1]*scaleFactor[2], head.axis[2], cent->gent->client->renderInfo.eyePoint );//up
					//	VectorMA( cent->gent->client->renderInfo.eyePoint, CG_EyePointOfsForRace[cent->gent->client->race][0]*scaleFactor[0], head.axis[0], cent->gent->client->renderInfo.eyePoint );//forward
					//Calc this client's eyeAngles
					vectoangles(head.axis[0], cent->gent->client->renderInfo.eyeAngles);
				}
			}
			else
			{
				VectorCopy(torso.origin, cent->gent->client->renderInfo.eyePoint);
				cent->gent->client->renderInfo.eyePoint[2] += cent->gent->maxs[2] - 4;
				vectoangles(torso.axis[0], cent->gent->client->renderInfo.eyeAngles);
			}

			//
			// add the gun
			//
			CG_RegisterWeapon(cent->currentState.weapon);
			weapon = &cg_weapons[cent->currentState.weapon];

			gun.hModel = weapon->weaponWorldModel;
			if (gun.hModel)
			{
				qboolean draw_gun = qtrue;
				//FIXME: allow scale, animation and angle offsets
				VectorCopy(cent->lerpOrigin, gun.lightingOrigin);

				//FIXME: allow it to be put anywhere and move this out of if(torso.hModel)
				//Will have to call CG_PositionRotatedEntityOnTag

				CG_PositionEntityOnTag(&gun, &torso, torso.hModel, "tag_weapon");

				gun.shadowPlane = shadowPlane;
				gun.renderfx = renderfx;

				if (draw_gun)
				{
					CG_AddRefEntityWithPowerups(&gun,
						cent->currentState.powerups & (1 << PW_CLOAKED | 1 <<
							PW_BATTLESUIT),
						cent);
				}

				//
				// add the flash (even if invisible)
				//

				// impulse flash
				if (cent->muzzleFlashTime > 0 && w_data && !(cent->currentState.eFlags & EF_LOCKED_TO_WEAPON))
				{
					int effect = 0;

					cent->muzzleFlashTime = 0;

					CG_PositionEntityOnTag(&flash, &gun, gun.hModel, "tag_flash");

					// Try and get a default muzzle so we have one to fall back on
					if (w_data->mMuzzleEffectID)
					{
						effect = w_data->mMuzzleEffectID;
					}

					if (cent->currentState.eFlags & EF_ALT_FIRING)
					{
						// We're alt-firing, so see if we need to override with a custom alt-fire effect
						if (w_data->mAltMuzzleEffectID)
						{
							effect = w_data->mAltMuzzleEffectID;
						}
					}

					if ((cent->currentState.eFlags & EF_FIRING || cent->currentState.eFlags & EF_ALT_FIRING) && effect)
					{
						vec3_t up = { 0, 0, 1 }, ax[3]{};

						VectorCopy(flash.axis[0], ax[0]);

						CrossProduct(up, ax[0], ax[1]);
						CrossProduct(ax[0], ax[1], ax[2]);

						if (cent->gent && cent->gent->NPC || cg.renderingThirdPerson)
						{
							theFxScheduler.PlayEffect(effect, flash.origin, ax);
						}
						else
						{
							// We got an effect and we're firing, so let 'er rip.
							theFxScheduler.PlayEffect(effect, flash.origin, ax);
						}
					}
				}

				if (!in_camera && cent->muzzleOverheatTime > 0 && w_data)
				{
					if (!cg.renderingThirdPerson && cg_trueguns.integer)
					{
					}
					else
					{
						int effect = 0;

						if (w_data->mOverloadMuzzleEffectID)
						{
							effect = w_data->mOverloadMuzzleEffectID;
						}

						if (effect)
						{
							vec3_t up = { 0, 0, 1 }, ax[3]{};

							VectorCopy(flash.axis[0], ax[0]);

							CrossProduct(up, ax[0], ax[1]);
							CrossProduct(ax[0], ax[1], ax[2]);

							if (cent->gent && cent->gent->NPC || cg.renderingThirdPerson)
							{
								theFxScheduler.PlayEffect(effect, flash.origin, ax);
							}
							else
							{
								// We got an effect and we're firing, so let 'er rip.
								theFxScheduler.PlayEffect(effect, flash.origin, ax);
							}
						}
						cent->muzzleOverheatTime = 0;
					}
				}

				if (!calcedMp && !(cent->currentState.eFlags & EF_LOCKED_TO_WEAPON))
				{
					int i = 0;
					// Set the muzzle point
					orientation_t orientation = {};

					cgi_R_LerpTag(&orientation, weapon->weaponModel, gun.oldframe, gun.frame,
						1.0f - gun.backlerp, "tag_flash");

					// FIXME: allow origin offsets along tag?
					VectorCopy(gun.origin, cent->gent->client->renderInfo.muzzlePoint);
					for (i = 0; i < 3; i++)
					{
						VectorMA(cent->gent->client->renderInfo.muzzlePoint, orientation.origin[i], gun.axis[i],
							cent->gent->client->renderInfo.muzzlePoint);
					}

					cent->gent->client->renderInfo.mPCalcTime = cg.time;
				}
			}
		}
		else
		{
			VectorCopy(legs.origin, cent->gent->client->renderInfo.eyePoint);
			cent->gent->client->renderInfo.eyePoint[2] += cent->gent->maxs[2] - 4;
			vectoangles(legs.axis[0], cent->gent->client->renderInfo.eyeAngles);
		}
	}

	// add the talk baloon or disconnect icon
	CG_PlayerSprites(cent);

	if (cg_DebugSaberCombat.integer)
	{
		vec3_t bmins = { -15, -15, DEFAULT_MINS_2 }, bmaxs = { 15, 15, DEFAULT_MAXS_2 };

		if (cent->currentState.solid)
		{
			int zu = 0;
			int zd = 0;
			int x = 0;
			x = cent->currentState.solid & 255;
			zd = cent->currentState.solid >> 8 & 255;
			zu = (cent->currentState.solid >> 16 & 255) - 32;

			bmins[0] = bmins[1] = -x;
			bmaxs[0] = bmaxs[1] = x;
			bmins[2] = -zd;
			bmaxs[2] = zu;
		}

		if (!(cent->currentState.powerups & 1 << PW_CLOAKED))
		{
			vec3_t absmax = {};
			vec3_t absmin = {};
			VectorAdd(cent->lerpOrigin, bmins, absmin);
			VectorAdd(cent->lerpOrigin, bmaxs, absmax);
			CG_CubeOutline(absmin, absmax, 1, COLOR_RED);
		}
	}

	//FIXME: for debug, allow to draw a cone of the NPC's FOV...
	if (cent->currentState.number == 0 && (cg.renderingThirdPerson || cg_trueguns.integer && !cg.zoomMode))
	{
		playerState_t* ps = &cg.predictedPlayerState;

		if (ps->weaponstate == WEAPON_CHARGING_ALT && ps->weapon == WP_BRYAR_PISTOL
			|| ps->weaponstate == WEAPON_CHARGING_ALT && ps->weapon == WP_BLASTER_PISTOL
			|| ps->weaponstate == WEAPON_CHARGING_ALT && ps->weapon == WP_SBD_PISTOL
			|| ps->weapon == WP_BOWCASTER && ps->weaponstate == WEAPON_CHARGING
			|| ps->weapon == WP_DEMP2 && ps->weaponstate == WEAPON_CHARGING_ALT)
		{
			int shader = 0;
			float val = 0.0f, scale = 1.0f;
			vec3_t WHITE = { 1.0f, 1.0f, 1.0f };

			if (ps->weapon == WP_BRYAR_PISTOL || ps->weapon == WP_BLASTER_PISTOL || ps->weapon == WP_SBD_PISTOL)
			{
				// Hardcoded max charge time of 1 second
				val = (cg.time - ps->weaponChargeTime) * 0.001f;
				shader = cgi_R_RegisterShader("gfx/effects/bryarFrontFlash");
			}
			else if (ps->weapon == WP_BOWCASTER)
			{
				// Hardcoded max charge time of 1 second
				val = (cg.time - ps->weaponChargeTime) * 0.001f;
				shader = cgi_R_RegisterShader("gfx/effects/greenFrontFlash");
			}
			else if (ps->weapon == WP_DEMP2)
			{
				// Hardcoded max charge time of 1 second
				val = (cg.time - ps->weaponChargeTime) * 0.001f;
				shader = cgi_R_RegisterShader("gfx/misc/lightningFlash");
				scale = 1.75f;
			}

			if (val < 0.0f)
			{
				val = 0.0f;
			}
			else if (val > 1.0f)
			{
				val = 1.0f;
				CGCam_Shake(0.1f, 100);
			}
			else
			{
				CGCam_Shake(val * val * 0.3f, 100);
			}

			val += Q_flrand(0.0f, 1.0f) * 0.5f;

			FX_AddSprite(cent->gent->client->renderInfo.muzzlePoint, nullptr, nullptr, 3.0f * val * scale, 0.7f, 0.7f,
				WHITE, WHITE, Q_flrand(0.0f, 1.0f) * 360, 0.0f, 1.0f, shader, FX_USE_ALPHA);
		}
	}

	// SS_BLASTER charged shot (2026-10-31): the bryar charge glow on the left hand pistol while walk + dash are held
	// past SABERBLASTER_CHARGE_START (game/wp_saber.cpp), full at SABERBLASTER_CHARGE_FULL
	if (cent->gent && cent->gent->client && cent->gent->client->ps.saberAnimLevel == SS_BLASTER)
	{
		vec3_t muzzle = {};
		float val = 0.0f;

		if (WP_SaberBlasterChargeState(cent->gent, muzzle, &val, nullptr))
		{
			if (cg_saberBlasterMuzzleTime[cent->currentState.number] == cg.time)
			{
				VectorCopy(cg_saberBlasterMuzzle[cent->currentState.number], muzzle); // the gun as drawn (item 404)
			}
			vec3_t WHITE = { 1.0f, 1.0f, 1.0f };

			if (cent->currentState.number == 0)
			{
				CGCam_Shake(val >= 1.0f ? 0.1f : val * val * 0.3f, 100);
			}
			val = 0.3f + val * 0.7f + Q_flrand(0.0f, 1.0f) * 0.5f;
			FX_AddSprite(muzzle, nullptr, nullptr, 3.0f * val, 0.7f, 0.7f, WHITE, WHITE, Q_flrand(0.0f, 1.0f) * 360, 0.0f,
				1.0f, cgi_R_RegisterShader("gfx/effects/bryarFrontFlash"), FX_USE_ALPHA);
		}
	}
}

//=====================================================================

/*
===============
CG_ResetPlayerEntity

A player just came into view or teleported, so reset all animation info

FIXME: We do not need to do this, we can remember the last anim and frame they were
on and coontinue from there.
===============
*/
void CG_ResetPlayerEntity(centity_t* cent)
{
	if (cent->gent && cent->gent->ghoul2.size())
	{
		if (cent->currentState.clientNum < MAX_CLIENTS)
		{
			CG_ClearLerpFrame(&cgs.clientinfo[cent->currentState.clientNum], &cent->pe.legs,
				cent->currentState.legsAnim);
			CG_ClearLerpFrame(&cgs.clientinfo[cent->currentState.clientNum], &cent->pe.torso,
				cent->currentState.torsoAnim);
		}
		else if (cent->gent && cent->gent->client)
		{
			CG_ClearLerpFrame(&cent->gent->client->clientInfo, &cent->pe.legs, cent->currentState.legsAnim);
			CG_ClearLerpFrame(&cent->gent->client->clientInfo, &cent->pe.torso, cent->currentState.torsoAnim);
		}
	}
	//else????

	EvaluateTrajectory(&cent->currentState.pos, cg.time, cent->lerpOrigin);
	EvaluateTrajectory(&cent->currentState.apos, cg.time, cent->lerpAngles);

	// Removed by BTO (VV) - These values are crap anyway. Also changed below to use lerp instead
	//	VectorCopy( cent->lerpOrigin, cent->rawOrigin );
	//	VectorCopy( cent->lerpAngles, cent->rawAngles );

	memset(&cent->pe.legs, 0, sizeof cent->pe.legs);
	cent->pe.legs.yawAngle = cent->lerpAngles[YAW];
	cent->pe.legs.yawing = qfalse;
	cent->pe.legs.pitchAngle = 0;
	cent->pe.legs.pitching = qfalse;

	memset(&cent->pe.torso, 0, sizeof cent->pe.legs);
	cent->pe.torso.yawAngle = cent->lerpAngles[YAW];
	cent->pe.torso.yawing = qfalse;
	cent->pe.torso.pitchAngle = cent->lerpAngles[PITCH];
	cent->pe.torso.pitching = qfalse;
}