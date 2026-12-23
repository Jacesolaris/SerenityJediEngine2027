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

// cg_players.c -- handle the media and animation for player entities
#include "cg_local.h"
#include "ghoul2/G2.h"
#include "game/bg_saga.h"
#include <qcommon\q_shared.h>
#include <game\anims.h>
#include <qcommon\q_math.h>
#include <game\bg_public.h>
#include <qcommon\q_platform.h>
#include <qcommon\qfiles.h>
#include <stdlib.h>
#include <game\bg_weapons.h>
#include <game\teams.h>
#include <assert.h>
#include "game/bg_sliceowned.h" // a saber cut's owners (BG_SliceOwnedModes)

// saber-only light (DH 2026-10-27): cg_saberLightRadius / cg_saberLightIntensity scale only lightsaber light, on top of r_dlightRadius / r_dlightIntensity.
// In rend2 with r_hdr 1 a light colour above 1 is cut back to 1, so cg_saberLightIntensity stops getting
// brighter at about 1.5 there (the blade colour is already scaled to 0.66)
static void CG_AddSaberLight(const vec3_t org, const float radius, const vec3_t rgb)
{
	float radiusScale = cg_saberLightRadius.value > 0.0f ? cg_saberLightRadius.value : 1.0f;
	float intensity = cg_saberLightIntensity.value > 0.0f ? cg_saberLightIntensity.value : 1.0f;
	// cg_saberLightClassic (changelog 375): saber light ignores the global rend2 boosts r_dlightIntensity / r_dlightRadius
	// (2.5 / 2 by default since 2026-10-26), so the blade light is as strong as in SJE2026 / MD Build 7 and does not
	// flood the blade and the body; shots and explosions keep the boost. Vanilla renderer: those cvars do nothing anyway.
	if (cg_saberLightClassic.integer)
	{
		char buf[64] = { 0 };
		trap->Cvar_VariableStringBuffer("cl_renderer", buf, sizeof buf);
		if (strstr(buf, "rend2"))
		{
			float globalIntensity = 0, globalRadius = 0;
			trap->Cvar_VariableStringBuffer("r_dlightIntensity", buf, sizeof buf);
			globalIntensity = atof(buf);
			trap->Cvar_VariableStringBuffer("r_dlightRadius", buf, sizeof buf);
			globalRadius = atof(buf);
			if (globalIntensity > 0.0f)
			{
				intensity /= globalIntensity;
			}
			if (globalRadius > 0.0f)
			{
				radiusScale /= globalRadius;
			}
		}
	}
	trap->R_AddLightToScene(org, radius * radiusScale, rgb[0] * intensity, rgb[1] * intensity, rgb[2] * intensity);
}

extern void CheckCameraLocation(vec3_t oldeye_origin);
extern vmCvar_t cg_thirdPersonAlpha;
extern int cgSiegeTeam1PlShader;
extern int cgSiegeTeam2PlShader;
extern void CG_AddRadarEnt(const centity_t* cent); //cg_ents.c
extern void CG_AddBracketedEnt(const centity_t* cent); //cg_ents.c
extern qboolean CG_InFighter(void);
extern qboolean WP_SaberBladeUseSecondBladeStyle(const saberInfo_t* saber, int bladeNum);
extern qboolean PM_WalkingAnim(int anim);
extern qboolean manual_saberreadyanim(int anim);
extern qboolean PM_SaberStanceAnim(int anim);
extern qboolean PM_RunningAnim(int anim);
extern qboolean PM_WindAnim(int anim);
extern qboolean PM_InKataAnim(const int anim);
extern qboolean PM_StandingAtReadyAnim(int anim);
extern qboolean PM_WalkingOrRunningAnim(int anim);
extern qboolean PM_SaberInnonblockableAttack(int anim);
extern qboolean G_DrawSaberTrailForAnimation(int anim);
extern qboolean PM_SaberInTransitionDamageMove(const playerState_t* ps);
extern qboolean PM_SaberInNonIdleDamageMove(const playerState_t* ps, int AnimIndex);
extern qboolean BG_SaberInPartialDamageMove(const playerState_t* ps, const int AnimIndex);

#define MIN_SABERBLADE_DRAW_LENGTH 0.5f

//for g2 surface routines
#define TURN_ON				0x00000000
#define TURN_OFF			0x00000100

extern stringID_table_t animTable[MAX_ANIMATIONS + 1];
extern int cg_allyMarkTime[MAX_GENTITIES];

char* cg_customSoundNames[MAX_CUSTOM_SOUNDS] = {
	"*death1",
	"*death2",
	"*death3",
	"*jump1",
	"*pain25",
	"*pain50",
	"*pain75",
	"*pain100",
	"*falling1",
	"*choke1",
	"*choke2",
	"*choke3",
	"*gasp",
	"*land1",
	"*taunt",
	"*pushed1", //Say when force-pushed
	"*pushed2",
	"*pushed3",
	"*anger1", //Say when acquire an enemy when didn't have one before
	"*anger2",
	"*anger3",
	"*victory1", //Say when killed an enemy
	"*victory2",
	"*victory3",
	"*taunt1",
	"*taunt2",
	"*taunt3",
	"*deflect1",
	"*deflect2",
	"*deflect3",
	"*gloat1",
	"*gloat2",
	"*gloat3",
	NULL
};

//NPC sounds:
//Used as a supplement to the basic set for enemies and hazard team
// (keep numbers in ascending order in order for variant-capping to work)
const char* cg_customCombatSoundNames[MAX_CUSTOM_COMBAT_SOUNDS] =
{
	"*anger1", //Say when acquire an enemy when didn't have one before
	"*anger2",
	"*anger3",
	"*victory1", //Say when killed an enemy
	"*victory2",
	"*victory3",
	"*confuse1", //Say when confused
	"*confuse2",
	"*confuse3",
	"*choke1",
	"*choke2",
	"*choke3",
	"*ffwarn",
	"*ffturn",
	"*chase1",
	"*chase2",
	"*chase3",
	"*look1",
	"*look2",
	NULL
};

//Used as a supplement to the basic set for stormtroopers
// (keep numbers in ascending order in order for variant-capping to work)
const char* cg_customExtraSoundNames[MAX_CUSTOM_EXTRA_SOUNDS] =
{
	"*chase1",
	"*chase2",
	"*chase3",
	"*cover1",
	"*cover2",
	"*cover3",
	"*cover4",
	"*cover5",
	"*detected1",
	"*detected2",
	"*detected3",
	"*detected4",
	"*detected5",
	"*lost1",
	"*outflank1",
	"*outflank2",
	"*escaping1",
	"*escaping2",
	"*escaping3",
	"*giveup1",
	"*giveup2",
	"*giveup3",
	"*giveup4",
	"*look1",
	"*look2",
	"*sight1",
	"*sight2",
	"*sight3",
	"*sound1",
	"*sound2",
	"*sound3",
	"*suspicious1",
	"*suspicious2",
	"*suspicious3",
	"*suspicious4",
	"*suspicious5",
	NULL
};

//Used as a supplement to the basic set for jedi
// (keep numbers in ascending order in order for variant-capping to work)
const char* cg_customJediSoundNames[MAX_CUSTOM_JEDI_SOUNDS] =
{
	"*combat1",
	"*combat2",
	"*combat3",
	"*jdetected1",
	"*jdetected2",
	"*jdetected3",
	"*taunt",
	"*taunt1",
	"*taunt2",
	"*taunt3",
	"*jchase1",
	"*jchase2",
	"*jchase3",
	"*jlost1",
	"*jlost2",
	"*jlost3",
	"*deflect1",
	"*deflect2",
	"*deflect3",
	"*gloat1",
	"*gloat2",
	"*gloat3",
	"*pushfail",
	NULL
};

//Used for DUEL taunts
const char* cg_customDuelSoundNames[MAX_CUSTOM_DUEL_SOUNDS] =
{
	"*anger1", //Say when acquire an enemy when didn't have one before
	"*anger2",
	"*anger3",
	"*victory1", //Say when killed an enemy
	"*victory2",
	"*victory3",
	"*taunt",
	"*taunt1",
	"*taunt2",
	"*taunt3",
	"*deflect1",
	"*deflect2",
	"*deflect3",
	"*gloat1",
	"*gloat2",
	"*gloat3",
	NULL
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
	NULL
};

void CG_Disintegration(centity_t* cent, refEntity_t* ent);

/*
================
CG_CustomSound

================
*/
sfxHandle_t CG_CustomSound(int clientNum, const char* sound_name)
{
	clientInfo_t* ci = NULL;
	int i = 0;
	int num_c_sounds = 0;
	int num_c_com_sounds = 0;
	int num_c_ex_sounds = 0;
	int num_c_jedi_sounds = 0;
	int num_c_siege_sounds = 0;
	int num_c_duel_sounds = 0;
	int num_c_call_sounds = 0;
	char l_sound_name[MAX_QPATH] = { 0 };

	if (sound_name[0] != '*')
	{
		return trap->S_RegisterSound(sound_name);
	}

	COM_StripExtension(sound_name, l_sound_name, sizeof l_sound_name);

	if (clientNum < 0)
	{
		clientNum = 0;
	}

	if (clientNum >= MAX_CLIENTS)
	{
		ci = cg_entities[clientNum].npcClient;
	}
	else
	{
		ci = &cgs.clientinfo[clientNum];
	}

	if (!ci)
	{
		return 0;
	}

	for (i = 0; i < MAX_CUSTOM_SOUNDS; i++)
	{
		if (!cg_customSoundNames[i])
		{
			num_c_sounds = i;
			break;
		}
	}

	for (i = 0; i < MAX_CUSTOM_SOUNDS; i++)
	{
		if (!cg_customCalloutSoundNames[i])
		{
			num_c_call_sounds = i;
			break;
		}
	}

	if (clientNum >= MAX_CLIENTS)
	{
		//these are only for npc's
		for (i = 0; i < MAX_CUSTOM_SOUNDS; i++)
		{
			if (!cg_customCombatSoundNames[i])
			{
				num_c_com_sounds = i;
				break;
			}
		}

		for (i = 0; i < MAX_CUSTOM_SOUNDS; i++)
		{
			if (!cg_customExtraSoundNames[i])
			{
				num_c_ex_sounds = i;
				break;
			}
		}

		for (i = 0; i < MAX_CUSTOM_SOUNDS; i++)
		{
			if (!cg_customJediSoundNames[i])
			{
				num_c_jedi_sounds = i;
				break;
			}
		}

		for (i = 0; i < MAX_CUSTOM_SOUNDS; i++)
		{
			if (!cg_customCalloutSoundNames[i])
			{
				num_c_call_sounds = i;
				break;
			}
		}
	}

	if (cgs.gametype >= GT_TEAM || com_buildScript.integer)
	{
		//siege only
		for (i = 0; i < MAX_CUSTOM_SIEGE_SOUNDS; i++)
		{
			if (!bg_customSiegeSoundNames[i])
			{
				num_c_siege_sounds = i;
				break;
			}
		}
	}

	if (cgs.gametype >= GT_FFA || com_buildScript.integer)
	{
		//Duel only
		for (i = 0; i < MAX_CUSTOM_SOUNDS; i++)
		{
			if (!cg_customDuelSoundNames[i])
			{
				num_c_duel_sounds = i;
				break;
			}
		}

		for (i = 0; i < MAX_CUSTOM_SOUNDS; i++)
		{
			if (!cg_customCombatSoundNames[i])
			{
				num_c_com_sounds = i;
				break;
			}
		}

		for (i = 0; i < MAX_CUSTOM_SOUNDS; i++)
		{
			if (!cg_customJediSoundNames[i])
			{
				num_c_jedi_sounds = i;
				break;
			}
		}
	}

	for (i = 0; i < MAX_CUSTOM_SOUNDS; i++)
	{
		if (i < num_c_sounds && strcmp(l_sound_name, cg_customSoundNames[i]) == 0)
		{
			return ci->sounds[i];
		}
		if (i < num_c_siege_sounds && strcmp(l_sound_name, bg_customSiegeSoundNames[i]) == 0)
		{
			//siege only
			return ci->siegeSounds[i];
		}
		if (i < num_c_duel_sounds && strcmp(l_sound_name, cg_customDuelSoundNames[i]) == 0)
		{
			//siege only
			return ci->duelSounds[i];
		}
		if (i < num_c_com_sounds && strcmp(l_sound_name, cg_customCombatSoundNames[i]) == 0)
		{
			//npc only
			return ci->combatSounds[i];
		}
		if (clientNum >= MAX_CLIENTS && i < num_c_ex_sounds && strcmp(l_sound_name, cg_customExtraSoundNames[i]) == 0)
		{
			//npc only
			return ci->extraSounds[i];
		}
		if (i < num_c_jedi_sounds && strcmp(l_sound_name, cg_customJediSoundNames[i]) == 0)
		{
			//npc only
			return ci->jediSounds[i];
		}
		if (clientNum >= MAX_CLIENTS && i < num_c_call_sounds && strcmp(l_sound_name, cg_customCalloutSoundNames[i]) ==
			0)
		{
			//npc only
			return ci->calloutSounds[i];
		}
	}

#ifndef FINAL_BUILD
	Com_Printf("Unknown custom sound: %s\n", l_sound_name);
#endif
	return 0;
}

/*
=============================================================================

CLIENT INFO

=============================================================================
*/
#define MAX_SURF_LIST_SIZE	1024

static qboolean CG_ParseSurfsFile(const char* modelName, const char* skin_name, char* surf_off, char* surf_on)
{
	const char* text_p = NULL;
	const char* value = NULL;
	static char text[20000];
	char sfilename[MAX_QPATH] = { 0 };
	fileHandle_t f = 0;
	int i = 0;

	while (skin_name && skin_name[i])
	{
		if (skin_name[i] == '|')
		{
			//this is a multi-part skin, said skins do not support .surf files
			return qfalse;
		}

		i++;
	}

	// Load and parse .surf file
	Com_sprintf(sfilename, sizeof sfilename, "models/players/%s/model_%s.surf", modelName, skin_name);

	// load the file
	const int len = trap->FS_Open(sfilename, &f, FS_READ);
	if (len <= 0)
	{
		//no file
		return qfalse;
	}
	if (len >= sizeof text - 1)
	{
		Com_Printf("File %s too long\n", sfilename);
		trap->FS_Close(f);
		return qfalse;
	}

	trap->FS_Read(text, len, f);
	text[len] = 0;
	trap->FS_Close(f);

	// parse the text
	text_p = text;

	surf_off[0] = '\0';
	surf_on[0] = '\0';

	COM_BeginParseSession("CG_ParseSurfsFile");

	// read information for surfOff and surfOn
	while (1)
	{
		const char* token = COM_ParseExt(&text_p, qtrue);
		if (!token || !token[0])
		{
			break;
		}

		// surfOff
		if (!Q_stricmp(token, "surfOff"))
		{
			if (COM_ParseString(&text_p, &value))
			{
				continue;
			}
			if (surf_off && surf_off[0])
			{
				Q_strcat(surf_off, MAX_SURF_LIST_SIZE, ",");
				Q_strcat(surf_off, MAX_SURF_LIST_SIZE, value);
			}
			else
			{
				Q_strncpyz(surf_off, value, MAX_SURF_LIST_SIZE);
			}
			continue;
		}

		// surfOn
		if (!Q_stricmp(token, "surfOn"))
		{
			if (COM_ParseString(&text_p, &value))
			{
				continue;
			}
			if (surf_on && surf_on[0])
			{
				Q_strcat(surf_on, MAX_SURF_LIST_SIZE, ",");
				Q_strcat(surf_on, MAX_SURF_LIST_SIZE, value);
			}
			else
			{
				Q_strncpyz(surf_on, value, MAX_SURF_LIST_SIZE);
			}
		}
	}
	return qtrue;
}

/*
==========================
CG_RegisterClientModelname
==========================
*/
qboolean BG_IsValidCharacterModel(const char* modelName, const char* skin_name);
qboolean BG_ValidateSkinForTeam(const char* modelName, char* skin_name, int team, float* colors);

static qboolean CG_RegisterClientModelname(clientInfo_t* ci, const char* modelName, const char* skin_name,
	const char* team_name, const int clientNum)
{
	char afilename[MAX_QPATH] = { 0 };
	char GLAName[MAX_QPATH] = { 0 };
	const vec3_t temp_vec = { 0, 0, 0 };
	qboolean bad_model = qfalse;
	char surf_off[MAX_SURF_LIST_SIZE] = { 0 };
	char surf_on[MAX_SURF_LIST_SIZE] = { 0 };
	char* use_skin_name = NULL;

retryModel:
	if (bad_model)
	{
		if (modelName && modelName[0])
		{
			Com_Printf(
				"WARNING: Attempted to load an unsupported multi player model %s! (bad or missing bone, or missing animation sequence)\n",
				modelName);
		}

		modelName = DEFAULT_MODEL;
		skin_name = "default";

		bad_model = qfalse;
	}

	// First things first.  If this is a ghoul2 model, then let's make sure we demolish this first.
	if (ci->ghoul2Model && trap->G2_HaveWeGhoul2Models(ci->ghoul2Model))
	{
		trap->G2API_CleanGhoul2Models(&ci->ghoul2Model);
	}

	if (!BG_IsValidCharacterModel(modelName, skin_name))
	{
		modelName = DEFAULT_MODEL;
		skin_name = "default";
	}

	// no team skin or team colour in team games, for anyone: everybody keeps their own model and skin (bots: DH
	// 2026-10-13, players too after DH's test); the crosshair shows friend / enemy
	ci->colorOverride[0] = ci->colorOverride[1] = ci->colorOverride[2] = 0.0f;

	// fix for transparent custom skin parts
	if (strchr(skin_name, '|')
		&& strstr(skin_name, "head")
		&& strstr(skin_name, "torso")
		&& strstr(skin_name, "lower"))
	{
		//three part skin
		use_skin_name = va("models/players/%s/|%s", modelName, skin_name);
	}
	else
	{
		use_skin_name = va("models/players/%s/model_%s.skin", modelName, skin_name);
	}

	const int check_skin = trap->R_RegisterSkin(use_skin_name);

	if (check_skin)
	{
		ci->torsoSkin = check_skin;
	}
	else
	{
		//fallback to the default skin
		ci->torsoSkin = trap->R_RegisterSkin(va("models/players/%s/model_default.skin", modelName, skin_name));
	}
	Com_sprintf(afilename, sizeof afilename, "models/players/%s/model.glm", modelName);
	const int handle = trap->G2API_InitGhoul2Model(&ci->ghoul2Model, afilename, 0, ci->torsoSkin, 0, 0, 0);

	if (handle < 0)
	{
		return qfalse;
	}

	// The model is now loaded.

	trap->G2API_SetSkin(ci->ghoul2Model, 0, ci->torsoSkin, ci->torsoSkin);

	GLAName[0] = 0;

	trap->G2API_GetGLAName(ci->ghoul2Model, 0, GLAName);
	if (GLAName[0] == 0)
	{
		bad_model = qtrue;
		goto retryModel;
	}

	// SJE: like SP, a model may use the skeleton its model.glm names (rockettrooper.gla, _humanoid_yoda...), when that
	// skeleton has its animation.cfg and what the player code needs. The server uses the same rule
	// (BG_ModelOwnSkeletonGLA), so both sides use the same animation set. Anything else must be on _humanoid.
	// SJE: a creature/droid skeleton (no full set of humanoid bolts) is accepted too: the server only lets a player use
	// one when the player's class needs nothing the skeleton lacks (BG_ClassSkeletonOk), else it resets the model.
	// Siege keeps the old rule (full humanoid bolts only).
	ci->creatureSkel = qfalse;
	ci->noHandBolt = qfalse;
	if (!strstr(GLAName, "players/_humanoid/"))
	{
		const int skelFlags = BG_ModelSkeletonFlags(modelName);

		if (!skelFlags || !(skelFlags & SKELF_FULL) && cgs.gametype == GT_SIEGE)
		{
			//Bad!
			bad_model = qtrue;
			goto retryModel;
		}
		ci->creatureSkel = skelFlags & SKELF_FULL ? qfalse : qtrue;
	}

	// the master _humanoid set is always loaded first (slot 0), whatever skeleton this model uses
	if (!bgpa_ftext_loaded)
	{
		if (bg_parse_animation_file("models/players/_humanoid/animation.cfg", bgHumanoidAnimations, qtrue) == -1)
		{
			Com_Printf("Failed to load animation file models/players/_humanoid/animation.cfg\n");
			return qfalse;
		}

		BG_ParseAnimationEvtFile("models/players/_humanoid/", 0, -1); //get the sounds for the humanoid anims
	}
	else if (!bgAllEvents[0].eventsParsed)
	{
		//make sure the player anim sounds are loaded even if the anims already are
		BG_ParseAnimationEvtFile("models/players/_humanoid/", 0, -1);
	}

	if (CG_ParseSurfsFile(modelName, skin_name, surf_off, surf_on))
	{
		//turn on/off any surfs
		const char* token = NULL;
		const char* p = NULL;

		//Now turn on/off any surfaces
		if (surf_off[0])
		{
			p = surf_off;
			COM_BeginParseSession("CG_RegisterClientModelname: surfOff");
			while (1)
			{
				token = COM_ParseExt(&p, qtrue);
				if (!token[0])
				{
					//reached end of list
					break;
				}
				//turn off this surf
				trap->G2API_SetSurfaceOnOff(ci->ghoul2Model, token, 0x00000002/*G2SURFACEFLAG_OFF*/);
			}
		}
		if (surf_on[0])
		{
			p = surf_on;
			COM_BeginParseSession("CG_RegisterClientModelname: surfOn");
			while (1)
			{
				token = COM_ParseExt(&p, qtrue);
				if (!token[0])
				{
					//reached end of list
					break;
				}
				//turn on this surf
				trap->G2API_SetSurfaceOnOff(ci->ghoul2Model, token, 0);
			}
		}
	}

	ci->bolt_rhand = trap->G2API_AddBolt(ci->ghoul2Model, 0, "*r_hand");

	if (!trap->G2API_SetBoneAnim(ci->ghoul2Model, 0, "model_root", 0, 12, BONE_ANIM_OVERRIDE_LOOP, 1.0f, cg.time, -1,
		-1))
	{
		bad_model = qtrue;
	}

	if (!ci->creatureSkel)
	{
		// (creature / droid skeletons may lack these bones; the humanoid look code skips them anyway)
		if (!trap->G2API_SetBoneAngles(ci->ghoul2Model, 0, "upper_lumbar", temp_vec, BONE_ANGLES_POSTMULT, POSITIVE_X,
			NEGATIVE_Y, NEGATIVE_Z, NULL, 0, cg.time))
		{
			bad_model = qtrue;
		}

		if (!trap->G2API_SetBoneAngles(ci->ghoul2Model, 0, "cranium", temp_vec, BONE_ANGLES_POSTMULT, POSITIVE_Z,
			NEGATIVE_Y,
			POSITIVE_X, NULL, 0, cg.time))
		{
			bad_model = qtrue;
		}
	}

	ci->bolt_lhand = trap->G2API_AddBolt(ci->ghoul2Model, 0, "*l_hand");

	//rhand must always be first bolt. lhand always second. Whichever you want the
	//jetpack bolted to must always be third.
	trap->G2API_AddBolt(ci->ghoul2Model, 0, "*chestg");

	//claw bolts
	trap->G2API_AddBolt(ci->ghoul2Model, 0, "*r_hand_cap_r_arm");
	trap->G2API_AddBolt(ci->ghoul2Model, 0, "*l_hand_cap_l_arm");

	ci->bolt_head = trap->G2API_AddBolt(ci->ghoul2Model, 0, "*head_top");
	if (ci->bolt_head == -1)
	{
		ci->bolt_head = trap->G2API_AddBolt(ci->ghoul2Model, 0, "ceyebrow");
	}

	ci->bolt_motion = trap->G2API_AddBolt(ci->ghoul2Model, 0, "Motion");

	//We need a lower lumbar bolt for footsteps
	ci->bolt_llumbar = trap->G2API_AddBolt(ci->ghoul2Model, 0, "lower_lumbar");

	//Initialize the holster bolts
	ci->holster_saber = trap->G2API_AddBolt(ci->ghoul2Model, 0, "*holster_saber");
	ci->saberHolstered = qfalse;

	ci->holster_saber2 = trap->G2API_AddBolt(ci->ghoul2Model, 0, "*holster_saber2");
	ci->saber2_holstered = qfalse;

	ci->holster_staff = trap->G2API_AddBolt(ci->ghoul2Model, 0, "*holster_staff");
	ci->staff_holstered = qfalse;

	ci->holster_blaster = trap->G2API_AddBolt(ci->ghoul2Model, 0, "*holster_blaster");
	ci->blaster_holstered = 0;

	ci->holster_blaster2 = trap->G2API_AddBolt(ci->ghoul2Model, 0, "*holster_blaster2");
	ci->blaster2_holstered = 0;

	ci->holster_golan = trap->G2API_AddBolt(ci->ghoul2Model, 0, "*holster_golan");
	ci->golan_holstered = qfalse;

	ci->holster_launcher = trap->G2API_AddBolt(ci->ghoul2Model, 0, "*holster_launcher");
	ci->launcher_holstered = 0;

	//offset holster bolts
	ci->bolt_rfemurYZ = trap->G2API_AddBolt(ci->ghoul2Model, 0, "rfemurYZ");
	ci->bolt_lfemurYZ = trap->G2API_AddBolt(ci->ghoul2Model, 0, "lfemurYZ");

	if (ci->creatureSkel)
	{
		// SJE: creature / droid skeleton: the bolts it lacks point at ones it has, so effects that use them (force
		// hands, head effects, footstep / holster spots) stay on the body instead of going to the map origin.
		// No weapon model is put on a model without a right hand (noHandBolt, CG_CopyG2WeaponInstance).
		int fallback = 0;

		ci->noHandBolt = ci->bolt_rhand == -1 ? qtrue : qfalse;
		if (ci->bolt_head == -1)
		{
			ci->bolt_head = trap->G2API_AddBolt(ci->ghoul2Model, 0, "*head_t");
		}
		if (ci->bolt_head == -1)
		{
			ci->bolt_head = trap->G2API_AddBolt(ci->ghoul2Model, 0, "*head_eyes");
		}
		if (ci->bolt_head == -1)
		{
			ci->bolt_head = trap->G2API_AddBolt(ci->ghoul2Model, 0, "cranium");
		}
		fallback = ci->bolt_llumbar != -1 ? ci->bolt_llumbar : trap->G2API_AddBolt(ci->ghoul2Model, 0, "model_root");
		if (ci->bolt_head == -1)
		{
			ci->bolt_head = fallback;
		}
		if (ci->bolt_rhand == -1)
		{
			ci->bolt_rhand = ci->bolt_head;
		}
		if (ci->bolt_lhand == -1)
		{
			ci->bolt_lhand = ci->bolt_rhand;
		}
		if (ci->bolt_motion == -1)
		{
			ci->bolt_motion = fallback;
		}
		if (ci->bolt_llumbar == -1)
		{
			ci->bolt_llumbar = fallback;
		}
		if (ci->bolt_head == -1)
		{
			bad_model = qtrue; // not even model_root
		}
	}
	else if (ci->bolt_rhand == -1 || ci->bolt_lhand == -1 || ci->bolt_head == -1 || ci->bolt_motion == -1 || ci->bolt_llumbar
		== -1)
	{
		bad_model = qtrue;
	}

	if (bad_model)
	{
		goto retryModel;
	}

	if (!Q_stricmp(modelName, "boba_fett"))
	{
		//special case, turn off the jetpack surfs
		trap->G2API_SetSurfaceOnOff(ci->ghoul2Model, "torso_rjet", TURN_OFF);
		trap->G2API_SetSurfaceOnOff(ci->ghoul2Model, "torso_cjet", TURN_OFF);
		trap->G2API_SetSurfaceOnOff(ci->ghoul2Model, "torso_ljet", TURN_OFF);
	}

	if (clientNum != -1)
	{
		cg_entities[clientNum].ghoul2weapon = NULL;
	}

	Q_strncpyz(ci->teamName, team_name, sizeof ci->teamName);

	// Model icon for drawing the portrait on screen
	ci->modelIcon = trap->R_RegisterShaderNoMip(va("models/players/%s/icon_%s", modelName, skin_name));
	if (!ci->modelIcon)
	{
		int i = 0;
		char icon_name[2048] = { 0 };
		strcpy(icon_name, "icon_");
		int j = strlen(icon_name);
		while (skin_name[i] && skin_name[i] != '|' && j < 1024)
		{
			icon_name[j] = skin_name[i];
			j++;
			i++;
		}
		icon_name[j] = 0;
		if (skin_name[i] == '|')
		{
			//looks like it actually may be a custom model skin, let's try getting the icon...
			ci->modelIcon = trap->R_RegisterShaderNoMip(va("models/players/%s/%s", modelName, icon_name));
		}
	}
	return qtrue;
}

/*
====================
CG_ColorFromString
====================
*/
static void CG_ColorFromString(const char* v, vec3_t color)
{
	VectorClear(color);

	const int val = atoi(v);

	if (val < 1 || val > 7)
	{
		VectorSet(color, 1, 1, 1);
		return;
	}

	if (val & 1)
	{
		color[2] = 1.0f;
	}
	if (val & 2)
	{
		color[1] = 1.0f;
	}
	if (val & 4)
	{
		color[0] = 1.0f;
	}
}

/*
====================
CG_ColorFromInt
====================
*/
static void CG_ColorFromInt(const int val, vec3_t color)
{
	VectorClear(color);

	if (val < 1 || val > 7)
	{
		VectorSet(color, 1, 1, 1);
		return;
	}

	if (val & 1)
	{
		color[2] = 1.0f;
	}
	if (val & 2)
	{
		color[1] = 1.0f;
	}
	if (val & 4)
	{
		color[0] = 1.0f;
	}
}

//load anim info
static int CG_G2SkelForModel(void* g2)
{
	int AnimIndex = -1;
	char GLAName[MAX_QPATH] = { 0 };

	GLAName[0] = 0;
	trap->G2API_GetGLAName(g2, 0, GLAName);

	// SJE: the animation.cfg next to the model's own GLA (slot 0 for _humanoid); also notes if it is a humanoid skeleton
	AnimIndex = BG_ParseAnimationFileForGLA(GLAName);

	return AnimIndex;
}

//get the appropriate anim events file index
static int CG_G2EvIndexForModel(void* g2, const int AnimIndex)
{
	int evt_index = -1;
	char GLAName[MAX_QPATH] = { 0 };

	if (AnimIndex == -1)
	{
		assert(!"shouldn't happen, bad animIndex");
		return -1;
	}

	GLAName[0] = 0;
	trap->G2API_GetGLAName(g2, 0, GLAName);

	char* slash = Q_strrchr(GLAName, '/');
	if (slash)
	{
		slash++;
		*slash = 0;

		evt_index = BG_ParseAnimationEvtFile(GLAName, AnimIndex, bgNumAnimEvents);
	}

	return evt_index;
}

// An entity's animation set must belong to the skeleton (GLA) of the ghoul2 instance it is drawn with: frame numbers of
// another set (e.g. _humanoid's on gonk.gla, 41 frames) hit the Debug assert in G2_Get_Bone_Anim (startFrame >=
// numFrames, via CG_TriggerAnimSounds) and read past the GLA in Release. The instance and localAnimIndex can get out of
// step: map restart / CG_KillCEntityInstances reset the index to 0 while keeping the player's instance; a model change
// duplicates a new clientinfo instance; a corpse copies the player's instance but takes its frames from the player's
// set at that moment. So, for players and corpses, every frame: the set is worked out from the instance's own GLA (a
// lookup of the loaded sets); when it differs from localAnimIndex, localAnimIndex follows the GLA, the root bones are
// put on a safe frame of that set (so nothing reads the old frames) and the lerp frames restart.
static void CG_PlayerCheckAnimIndex(centity_t* cent)
{
	if (!cent->ghoul2)
	{
		return;
	}
	const int animIndex = CG_G2SkelForModel(cent->ghoul2);
	if (animIndex < 0 || animIndex >= MAX_ANIM_FILES || !bgAllAnims[animIndex].anims)
	{
		return;
	}
	if (cent->localAnimIndex == animIndex)
	{
		if (cent->animIndexGhoul2 != cent->ghoul2)
		{
			// right set, new instance (respawn, model change): a player sets its animation again, a corpse keeps the
			// death pose the body queue copy gave it
			cent->animIndexGhoul2 = cent->ghoul2;
			if (cent->currentState.number < MAX_CLIENTS)
			{
				cent->pe.legs.animationNumber = -1;
				cent->pe.torso.animationNumber = -1;
			}
		}
		return;
	}
	Com_Printf(S_COLOR_YELLOW "SJE: animation set fixed for entity %d (%d -> %d, its skeleton's)\n",
		cent->currentState.number, cent->localAnimIndex, animIndex);
	cent->localAnimIndex = animIndex;
	cent->eventAnimIndex = CG_G2EvIndexForModel(cent->ghoul2, animIndex);
	cent->animIndexGhoul2 = cent->ghoul2;

	// a frame every set has (the first one of its standing anim, else 0), held until the lerp code sets the real anim
	const animation_t* stand = &bgAllAnims[animIndex].anims[BOTH_STAND1];
	const int frame = stand->numFrames > 0 ? stand->firstFrame : 0;
	trap->G2API_SetBoneAnim(cent->ghoul2, 0, "model_root", frame, frame + 1, BONE_ANIM_OVERRIDE_FREEZE, 1.0f, cg.time, -1, 0);
	trap->G2API_SetBoneAnim(cent->ghoul2, 0, "lower_lumbar", frame, frame + 1, BONE_ANIM_OVERRIDE_FREEZE, 1.0f, cg.time, -1, 0);
	trap->G2API_SetBoneAnim(cent->ghoul2, 0, "Motion", frame, frame + 1, BONE_ANIM_OVERRIDE_FREEZE, 1.0f, cg.time, -1, 0);
	cent->pe.legs.animationNumber = -1;
	cent->pe.torso.animationNumber = -1;
	cent->pe.legs.frame = cent->pe.torso.frame = frame;
}

#define DEFAULT_FEMALE_sound_path "chars/mp_generic_female/misc"//"chars/tavion/misc"
#define DEFAULT_MALE_sound_path "chars/mp_generic_male/misc"//"chars/kyle/misc"

void CG_LoadCISounds(clientInfo_t* ci, const qboolean modelloaded)
{
	fileHandle_t f = 0;
	qboolean is_female = qfalse;
	int i = 0;
	int f_len = 0;
	char sound_path[MAX_QPATH] = { 0 };
	char sound_name[1024] = { 0 };
	const char* s = NULL;

	const char* dir = ci->modelName;

	if (!ci->skinName[0] || !Q_stricmp("default", ci->skinName))
	{
		//try default sounds.cfg first
		f_len = trap->FS_Open(va("models/players/%s/sounds.cfg", dir), &f, FS_READ);
		if (!f)
		{
			//no?  Look for _default sounds.cfg
			f_len = trap->FS_Open(va("models/players/%s/sounds_default.cfg", dir), &f, FS_READ);
		}
	}
	else
	{
		//use the .skin associated with this skin
		f_len = trap->FS_Open(va("models/players/%s/sounds_%s.cfg", dir, ci->skinName), &f, FS_READ);
		if (!f)
		{
			//fall back to default sounds
			f_len = trap->FS_Open(va("models/players/%s/sounds.cfg", dir), &f, FS_READ);
		}
	}

	sound_path[0] = 0;

	if (f)
	{
		// SJE: a sounds.cfg longer than the buffer (e.g. rebel_commando's 324-byte multi-skin sounds.cfg) overran this
		// stack buffer and crashed the client (/GS fast fail) as soon as such a model was loaded: read at most what fits
		if (f_len < 0)
		{
			f_len = 0;
		}
		if (f_len >= (int)sizeof sound_path)
		{
			f_len = (int)sizeof sound_path - 1;
		}
		trap->FS_Read(sound_path, f_len, f);
		sound_path[f_len] = 0;

		i = f_len;

		while (i >= 0 && sound_path[i] != '\n')
		{
			if (sound_path[i] == 'f')
			{
				is_female = qtrue;
				sound_path[i] = 0;
			}
			i--;
		}

		i = 0;

		while (sound_path[i] && sound_path[i] != '\r' && sound_path[i] != '\n')
		{
			i++;
		}
		sound_path[i] = 0;

		trap->FS_Close(f);

		if (is_female)
		{
			ci->gender = GENDER_FEMALE;
		}
		else
		{
			ci->gender = GENDER_MALE;
		}
	}
	else
	{
		if (cgs.gametype != GT_SIEGE)
			is_female = ci->gender == GENDER_FEMALE;
		else
			is_female = qfalse;
	}

	trap->S_Shutup(qtrue);

	int own_sounds = 0;
	for (i = 0; i < MAX_CUSTOM_SOUNDS; i++)
	{
		s = cg_customSoundNames[i];
		if (!s)
		{
			break;
		}

		Com_sprintf(sound_name, sizeof sound_name, "%s", s + 1);
		COM_StripExtension(sound_name, sound_name, sizeof sound_name);
		//strip the extension because we might want .mp3's

		ci->sounds[i] = 0;
		// if the model didn't load use the sounds of the default model
		if (sound_path[0])
		{
			ci->sounds[i] = trap->S_RegisterSound(va("sound/chars/%s/misc/%s", sound_path, sound_name));
		}
		else
		{
			if (modelloaded)
			{
				ci->sounds[i] = trap->S_RegisterSound(va("sound/chars/%s/misc/%s", dir, sound_name));
			}
		}
		if (ci->sounds[i])
		{
			own_sounds++;
		}
	}

	// DH 2026-10-26: a sound the model has no file for stays silent (R2-D2 jumped and took pain with the generic human
	// voice). Only a humanoid model without a single sound of its own still borrows the generic voice; creatures and
	// droids never do. cg_missingSoundsSilent 0 = the old fallback for every missing sound.
	const qboolean generic_voice = !cg_missingSoundsSilent.integer || !own_sounds && !ci->creatureSkel ? qtrue : qfalse;

	for (i = 0; i < MAX_CUSTOM_SOUNDS && generic_voice; i++)
	{
		s = cg_customSoundNames[i];
		if (!s)
		{
			break;
		}

		Com_sprintf(sound_name, sizeof sound_name, "%s", s + 1);
		COM_StripExtension(sound_name, sound_name, sizeof sound_name);

		if (!ci->sounds[i])
		{
			//failed the load, try one out of the generic path
			if (is_female)
			{
				ci->sounds[i] = trap->S_RegisterSound(va("sound/%s/%s", DEFAULT_FEMALE_sound_path, sound_name));
			}
			else
			{
				ci->sounds[i] = trap->S_RegisterSound(va("sound/%s/%s", DEFAULT_MALE_sound_path, sound_name));
			}
		}
	}

	for (i = 0; i < MAX_CUSTOM_COMBAT_SOUNDS; i++)
	{
		s = cg_customCombatSoundNames[i];
		if (!s)
		{
			break;
		}
		if (ci->combatSounds[i] || (Q_stricmpn(s, "*chase", 6) && Q_stricmpn(s, "*anger", 6) && Q_stricmpn(s, "*look", 5)))
		{
			continue;
		}
		Com_sprintf(sound_name, sizeof sound_name, "%s", s + 1);
		COM_StripExtension(sound_name, sound_name, sizeof sound_name);
		if (sound_path[0])
		{
			ci->combatSounds[i] = trap->S_RegisterSound(va("sound/chars/%s/misc/%s", sound_path, sound_name));
		}
		else if (modelloaded)
		{
			ci->combatSounds[i] = trap->S_RegisterSound(va("sound/chars/%s/misc/%s", dir, sound_name));
		}
	}

	if (cgs.gametype >= GT_TEAM || com_buildScript.integer)
	{
		//load the siege sounds then
		for (i = 0; i < MAX_CUSTOM_SIEGE_SOUNDS; i++)
		{
			s = bg_customSiegeSoundNames[i];
			if (!s)
			{
				break;
			}

			Com_sprintf(sound_name, sizeof sound_name, "%s", s + 1);
			COM_StripExtension(sound_name, sound_name, sizeof sound_name);
			//strip the extension because we might want .mp3's

			ci->siegeSounds[i] = 0;
			// if the model didn't load use the sounds of the default model
			if (sound_path[0])
			{
				ci->siegeSounds[i] = trap->S_RegisterSound(va("sound/chars/%s/misc/%s", sound_path, sound_name));
				if (!ci->siegeSounds[i])
					ci->siegeSounds[i] = trap->S_RegisterSound(va("sound/%s/%s", sound_path, sound_name));
			}
			else
			{
				if (modelloaded)
				{
					ci->siegeSounds[i] = trap->S_RegisterSound(va("sound/chars/%s/misc/%s", dir, sound_name));
				}
			}

			if (!ci->siegeSounds[i] && generic_voice)
			{
				//failed the load, try one out of the generic path
				if (is_female)
				{
					ci->siegeSounds[i] = trap->S_RegisterSound(va("sound/%s/%s", DEFAULT_FEMALE_sound_path, sound_name));
				}
				else
				{
					ci->siegeSounds[i] = trap->S_RegisterSound(va("sound/%s/%s", DEFAULT_MALE_sound_path, sound_name));
				}
			}
		}
	}

	if (cgs.gametype >= GT_FFA || com_buildScript.integer)
	{
		//load the Duel sounds then
		for (i = 0; i < MAX_CUSTOM_DUEL_SOUNDS; i++)
		{
			s = cg_customDuelSoundNames[i];
			if (!s)
			{
				break;
			}

			Com_sprintf(sound_name, sizeof sound_name, "%s", s + 1);
			COM_StripExtension(sound_name, sound_name, sizeof sound_name);
			//strip the extension because we might want .mp3's

			ci->duelSounds[i] = 0;
			// if the model didn't load use the sounds of the default model
			if (sound_path[0])
			{
				ci->duelSounds[i] = trap->S_RegisterSound(va("sound/chars/%s/misc/%s", sound_path, sound_name));
			}
			else
			{
				if (modelloaded)
				{
					ci->duelSounds[i] = trap->S_RegisterSound(va("sound/chars/%s/misc/%s", dir, sound_name));
				}
			}

			if (!ci->duelSounds[i] && generic_voice)
			{
				//failed the load, try one out of the generic path
				if (is_female)
				{
					ci->duelSounds[i] = trap->S_RegisterSound(va("sound/%s/%s", DEFAULT_FEMALE_sound_path, sound_name));
				}
				else
				{
					ci->duelSounds[i] = trap->S_RegisterSound(va("sound/%s/%s", DEFAULT_MALE_sound_path, sound_name));
				}
			}
		}
	}

	trap->S_Shutup(qfalse);
}

/*
===================
CG_LoadClientInfo

Load it now, taking the disk hits.
This will usually be deferred to a safe time
===================
*/
void CG_LoadHolsterData(clientInfo_t* ci);

static void CG_LoadClientInfo(clientInfo_t* ci)
{
	char teamname[MAX_QPATH] = { 0 };
	char* fallback_model = DEFAULT_MODEL;

	if (ci->gender == GENDER_FEMALE)
		fallback_model = DEFAULT_MODEL_FEMALE;

	int clientNum = ci - cgs.clientinfo;

	if (clientNum < 0 || clientNum >= MAX_CLIENTS)
	{
		clientNum = -1;
	}

	ci->deferred = qfalse;

	teamname[0] = 0;
	if (cgs.gametype >= GT_TEAM)
	{
		if (ci->team == TEAM_BLUE)
		{
			Q_strncpyz(teamname, DEFAULT_BLUETEAM_NAME, sizeof teamname);
		}
		else
		{
			Q_strncpyz(teamname, DEFAULT_REDTEAM_NAME, sizeof teamname);
		}
	}
	if (teamname[0])
	{
		strcat(teamname, "/");
	}
	qboolean modelloaded = qtrue;
	if (cgs.gametype == GT_SIEGE &&
		(ci->team == TEAM_SPECTATOR || ci->siegeIndex == -1))
	{
		//yeah.. kind of a hack I guess. Don't care until they are actually ingame with a valid class.
		if (!CG_RegisterClientModelname(ci, fallback_model, "default", teamname, -1))
		{
			trap->Error(ERR_DROP, "DEFAULT_MODEL (%s) failed to register", fallback_model);
		}
	}
	else
	{
		if (!CG_RegisterClientModelname(ci, ci->modelName, ci->skinName, teamname, clientNum))
		{
			//trap->Error( ERR_DROP, "CG_RegisterClientModelname( %s, %s, %s, %s %s ) failed", ci->modelName, ci->skinName, ci->headModelName, ci->headSkinName, teamname );
			//rww - DO NOT error out here! Someone could just type in a nonsense model name and crash everyone's client.
			//Give it a chance to load default model for this client instead.

			// fall back to default team name
			if (cgs.gametype >= GT_TEAM)
			{
				// keep skin name
				if (ci->team == TEAM_BLUE)
				{
					Q_strncpyz(teamname, DEFAULT_BLUETEAM_NAME, sizeof teamname);
				}
				else
				{
					Q_strncpyz(teamname, DEFAULT_REDTEAM_NAME, sizeof teamname);
				}
				if (!CG_RegisterClientModelname(ci, fallback_model, ci->skinName, teamname, -1))
				{
					trap->Error(ERR_DROP, "DEFAULT_MODEL / skin (%s/%s) failed to register", fallback_model,
						ci->skinName);
				}
			}
			else
			{
				if (!CG_RegisterClientModelname(ci, fallback_model, "default", teamname, -1))
				{
					trap->Error(ERR_DROP, "DEFAULT_MODEL (%s) failed to register", fallback_model);
				}
			}
			modelloaded = qfalse;
		}
	}

	if (clientNum != -1)
	{
		trap->G2API_ClearAttachedInstance(clientNum);
	}

	if (clientNum != -1 && ci->ghoul2Model && trap->G2_HaveWeGhoul2Models(ci->ghoul2Model))
	{
		if (cg_entities[clientNum].ghoul2 && trap->G2_HaveWeGhoul2Models(cg_entities[clientNum].ghoul2))
		{
			trap->G2API_CleanGhoul2Models(&cg_entities[clientNum].ghoul2);
		}
		trap->G2API_DuplicateGhoul2Instance(ci->ghoul2Model, &cg_entities[clientNum].ghoul2);

		//Attach the instance to this entity num so we can make use of client-server
		//shared operations if possible.
		trap->G2API_AttachInstanceToEntNum(cg_entities[clientNum].ghoul2, clientNum, qfalse);

		if (trap->G2API_AddBolt(cg_entities[clientNum].ghoul2, 0, "face") == -1)
		{
			//check now to see if we have this bone for setting anims and such
			cg_entities[clientNum].noFace = qtrue;
		}

		cg_entities[clientNum].localAnimIndex = CG_G2SkelForModel(cg_entities[clientNum].ghoul2);
		cg_entities[clientNum].eventAnimIndex = CG_G2EvIndexForModel(cg_entities[clientNum].ghoul2,
			cg_entities[clientNum].localAnimIndex);
	}

	ci->newAnims = qfalse;
	if (ci->torsoModel)
	{
		orientation_t tag = { 0 };
		// if the torso model has the "tag_flag"
		if (trap->R_LerpTag(&tag, ci->torsoModel, 0, 0, 1, "tag_flag"))
		{
			ci->newAnims = qtrue;
		}
	}

	// sounds
	if (cgs.gametype == GT_SIEGE && (ci->team == TEAM_SPECTATOR || ci->siegeIndex == -1))
	{
		//don't need to load sounds
	}
	else
	{
		CG_LoadCISounds(ci, modelloaded);
		CG_LoadHolsterData(ci); //initialize our manual holster offset data.
	}

	ci->deferred = qfalse;

	// reset any existing players and bodies, because they might be in bad
	// frames for this new model
	clientNum = ci - cgs.clientinfo;
	for (int i = 0; i < MAX_GENTITIES; i++)
	{
		if (cg_entities[i].currentState.clientNum == clientNum
			&& cg_entities[i].currentState.eType == ET_PLAYER)
		{
			CG_ResetPlayerEntity(&cg_entities[i]);
		}
	}
}

// the saber builder (from JA Enhanced): a built hilt gets the skin of its parts ("sk1" / "sk2" in the configstring)
static void CG_SetBuiltSaberSkin(clientInfo_t* ci, const int saberNum)
{
	char skin[MAX_QPATH] = { 0 };
	const char* saberName = saberNum ? ci->saber2Name : ci->saber_name;

	if (BG_SaberBuiltSkin(saberName, ci->saber[saberNum].model, ci->saberSkinParts[saberNum], skin, sizeof skin))
	{
		ci->saber[saberNum].skin = trap->R_RegisterSkin(skin);
	}
}

//Take care of initializing all the ghoul2 saber stuff based on clientinfo data. -rww
static void CG_InitG2SaberData(const int saberNum, clientInfo_t* ci)
{
	// ------------------------------------------------------------
	// Initialize the active saber model
	// ------------------------------------------------------------
	trap->G2API_InitGhoul2Model(
		&ci->ghoul2Weapons[saberNum],
		ci->saber[saberNum].model,
		0,
		ci->saber[saberNum].skin,
		0,
		0,
		0
	);

	if (ci->ghoul2Weapons[saberNum])
	{
		// Apply skin if present
		if (ci->saber[saberNum].skin)
		{
			trap->G2API_SetSkin(
				ci->ghoul2Weapons[saberNum],
				0,
				ci->saber[saberNum].skin,
				ci->saber[saberNum].skin
			);
		}

		// Bolt saber to wrist or standard bolt
		if (ci->saber[saberNum].saberFlags & SFL_BOLT_TO_WRIST)
		{
			trap->G2API_SetBoltInfo(ci->ghoul2Weapons[saberNum], 0, 3 + saberNum);
		}
		else
		{
			trap->G2API_SetBoltInfo(ci->ghoul2Weapons[saberNum], 0, saberNum);
		}

		// --------------------------------------------------------
		// Add blade bolts
		// --------------------------------------------------------
		for (int k = 0; k < ci->saber[saberNum].numBlades; k++)
		{
			const char* tagName = va("*blade%i", k + 1);
			int tagBolt = trap->G2API_AddBolt(ci->ghoul2Weapons[saberNum], 0, tagName);

			if (tagBolt == -1)
			{
				// Fallback for old sabers using "*flash"
				if (k == 0)
				{
					tagBolt = trap->G2API_AddBolt(ci->ghoul2Weapons[saberNum], 0, "*flash");

					if (tagBolt == -1)
					{
#ifdef _DEBUG
						Com_Printf("CG_InitG2SaberData: ERROR — missing blade tag '%s' and fallback '*flash' for saber %d\n",
							tagName, saberNum);
#endif
					}
				}
				else
				{
#ifdef _DEBUG
					Com_Printf("CG_InitG2SaberData: ERROR — missing blade tag '%s' for saber %d\n",
						tagName, saberNum);
#endif
				}

				break; // Stop processing further blades
			}
		}
	}

	// ------------------------------------------------------------
	// Initialize holstered saber model
	// ------------------------------------------------------------
	trap->G2API_InitGhoul2Model(
		&ci->ghoul2HolsterWeapons[saberNum],
		ci->saber[saberNum].model,
		0,
		ci->saber[saberNum].skin,
		0,
		0,
		0
	);

	if (ci->ghoul2HolsterWeapons[saberNum])
	{
		if (ci->saber[saberNum].skin)
		{
			trap->G2API_SetSkin(
				ci->ghoul2HolsterWeapons[saberNum],
				0,
				ci->saber[saberNum].skin,
				ci->saber[saberNum].skin
			);
		}
	}
}

void WP_SetSaber(int entNum, saberInfo_t* sabers, int saberNum, const char* saber_name);

static qboolean CG_NPCSetSaber(const int entNum, saberInfo_t* sabers, const int saberNum, const char* cs)
{
	char name[128];
	const char* bar = strchr(cs, '|');
	const int len = bar ? (int)(bar - cs) : (int)strlen(cs);

	Q_strncpyz(name, cs, len + 1 < (int)sizeof name ? len + 1 : (int)sizeof name);
	WP_SetSaber(entNum, sabers, saberNum, name);
	if (!bar)
	{
		return qfalse;
	}
	const char* p = bar + 1;
	for (int n = 0; n < MAX_BLADES && *p; n++)
	{
		unsigned int value = 0;
		while (*p && *p != ',')
		{
			const char c = *p++;
			value = value << 4 | (unsigned int)(c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : 0);
		}
		if (*p == ',')
		{
			p++;
		}
		sabers[saberNum].blade[n].color = (saber_colors_t)value;
	}
	return qtrue;
}

// breakable saber staffs: an NPC's staff breaks into its pieces on the server (s.npcSaber1/2 change), so load them here
static int cg_npcSaberLast[MAX_GENTITIES][2];
static qboolean cg_npcSaberKnown[MAX_GENTITIES];

static void CG_NPCSaberRecord(const centity_t* cent)
{
	const int num = cent->currentState.number;
	cg_npcSaberLast[num][0] = cent->currentState.npcSaber1;
	cg_npcSaberLast[num][1] = cent->currentState.npcSaber2;
	cg_npcSaberKnown[num] = qtrue;
}

static void CG_NPCSaberRefresh(centity_t* cent)
{
	const int num = cent->currentState.number;
	clientInfo_t* ci = cent->npcClient;

	if (!ci || !cg_npcSaberKnown[num] || cent->currentState.NPC_class == CLASS_VEHICLE || !cent->currentState.npcSaber1)
	{
		return;
	}
	if (cent->currentState.npcSaber1 == cg_npcSaberLast[num][0] && cent->currentState.npcSaber2 == cg_npcSaberLast[num][1])
	{
		return;
	}
	const saber_colors_t color1 = ci->saber[0].blade[0].color;
	const saber_colors_t color2 = ci->saber[0].numBlades > 1 ? ci->saber[0].blade[1].color : color1;
	qboolean colorsSent = qfalse;
	CG_NPCSaberRecord(cent);

	for (int j = 0; j < MAX_SABERS; j++)
	{
		const int index = j ? cent->currentState.npcSaber2 : cent->currentState.npcSaber1;
		const char* saber = index ? CG_ConfigString(CS_MODELS + index) : NULL;

		if (saber && saber[0] == '@')
		{
			colorsSent |= CG_NPCSetSaber(num, ci->saber, j, saber + 1);
		}
		else if (j)
		{
			WP_SetSaber(num, ci->saber, j, "none");
		}
	}
	for (int j = 0; j < MAX_BLADES && !colorsSent; j++)
	{
		ci->saber[0].blade[j].color = color1;
		ci->saber[1].blade[j].color = color2;
	}
	for (int j = 0; j < MAX_SABERS; j++)
	{
		if (ci->ghoul2Weapons[j])
		{
			trap->G2API_CleanGhoul2Models(&ci->ghoul2Weapons[j]);
			ci->ghoul2Weapons[j] = 0;
		}
		if (ci->ghoul2HolsterWeapons[j])
		{
			trap->G2API_CleanGhoul2Models(&ci->ghoul2HolsterWeapons[j]);
			ci->ghoul2HolsterWeapons[j] = 0;
		}
		if (ci->saber[j].model[0])
		{
			CG_InitG2SaberData(j, ci);
		}
	}
	cent->weapon = 0;
	cent->ghoul2weapon = NULL; //force a refresh
}

/*
======================
CG_CopyClientInfoModel
======================
*/
static void CG_CopyClientInfoModel(const clientInfo_t* from, clientInfo_t* to)
{
	VectorCopy(from->headOffset, to->headOffset);
	to->gender = from->gender;

	to->legsModel = from->legsModel;
	to->legsSkin = from->legsSkin;
	to->torsoModel = from->torsoModel;
	to->torsoSkin = from->torsoSkin;
	to->modelIcon = from->modelIcon;

	to->newAnims = from->newAnims;

	assert(to->ghoul2Model != from->ghoul2Model);

	if (to->ghoul2Model && trap->G2_HaveWeGhoul2Models(to->ghoul2Model))
	{
		trap->G2API_CleanGhoul2Models(&to->ghoul2Model);
	}
	if (from->ghoul2Model && trap->G2_HaveWeGhoul2Models(from->ghoul2Model))
	{
		trap->G2API_DuplicateGhoul2Instance(from->ghoul2Model, &to->ghoul2Model);
	}

	to->bolt_head = from->bolt_head;
	to->bolt_lhand = from->bolt_lhand;
	to->bolt_rhand = from->bolt_rhand;
	to->bolt_motion = from->bolt_motion;
	to->bolt_llumbar = from->bolt_llumbar;
	to->creatureSkel = from->creatureSkel;
	to->noHandBolt = from->noHandBolt;

	to->siegeIndex = from->siegeIndex;

	to->holster_saber = from->holster_saber;
	to->saberHolstered = from->saberHolstered;

	to->holster_saber2 = from->holster_saber2;
	to->saber2_holstered = from->saber2_holstered;

	to->holster_staff = from->holster_staff;
	to->staff_holstered = from->staff_holstered;

	to->holster_blaster = from->holster_blaster;
	to->blaster_holstered = from->blaster_holstered;

	to->holster_blaster2 = from->holster_blaster2;
	to->blaster2_holstered = from->blaster2_holstered;

	to->holster_golan = from->holster_golan;
	to->golan_holstered = from->golan_holstered;

	to->holster_launcher = from->holster_launcher;
	to->launcher_holstered = from->launcher_holstered;

	//offset bolts
	to->bolt_rfemurYZ = from->bolt_rfemurYZ;
	to->bolt_lfemurYZ = from->bolt_lfemurYZ;

	memcpy(to->holsterData, from->holsterData, sizeof to->holsterData);
	memcpy(to->sounds, from->sounds, sizeof to->sounds);
	memcpy(to->siegeSounds, from->siegeSounds, sizeof to->siegeSounds);
	memcpy(to->duelSounds, from->duelSounds, sizeof to->duelSounds);
}

/*
======================
CG_ScanForExistingClientInfo
======================
*/
static qboolean CG_ScanForExistingClientInfo(clientInfo_t* ci, const int clientNum)
{
	for (int i = 0; i < cgs.maxclients; i++)
	{
		const clientInfo_t* match = &cgs.clientinfo[i];
		if (!match->infoValid)
		{
			continue;
		}
		if (match->deferred)
		{
			continue;
		}
		if (!Q_stricmp(ci->modelName, match->modelName)
			&& !Q_stricmp(ci->skinName, match->skinName)
			&& !Q_stricmp(ci->saber_name, match->saber_name)
			&& !Q_stricmp(ci->saber2Name, match->saber2Name)
			&& (cgs.gametype < GT_TEAM || ci->team == match->team)
			&& ci->siegeIndex == match->siegeIndex
			&& match->ghoul2Model
			&& match->bolt_head) //if the bolts haven't been initialized, this "match" is useless to us
		{
			// this clientinfo is identical, so use it's handles

			ci->deferred = qfalse;

			//rww - Filthy hack. If this is actually the info already belonging to us, just reassign the pointer.
			//Switching instances when not necessary produces small animation glitches.
			//Actually, before, were we even freeing the instance attached to the old clientinfo before copying
			//this new clientinfo over it? Could be a nasty leak possibility. (though this should remedy it in theory)
			if (clientNum == i)
			{
				if (match->ghoul2Model && trap->G2_HaveWeGhoul2Models(match->ghoul2Model))
				{
					//The match has a valid instance (if it didn't, we'd probably already be fudged (^_^) at this state)
					if (ci->ghoul2Model && trap->G2_HaveWeGhoul2Models(ci->ghoul2Model))
					{
						//First kill the copy we have if we have one. (but it should be null)
						trap->G2API_CleanGhoul2Models(&ci->ghoul2Model);
					}

					VectorCopy(match->headOffset, ci->headOffset);
					//					ci->footsteps = match->footsteps;
					ci->gender = match->gender;

					ci->legsModel = match->legsModel;
					ci->legsSkin = match->legsSkin;
					ci->torsoModel = match->torsoModel;
					ci->torsoSkin = match->torsoSkin;
					ci->modelIcon = match->modelIcon;

					ci->newAnims = match->newAnims;

					ci->bolt_head = match->bolt_head;
					ci->bolt_lhand = match->bolt_lhand;
					ci->bolt_rhand = match->bolt_rhand;
					ci->bolt_motion = match->bolt_motion;
					ci->bolt_llumbar = match->bolt_llumbar;
					ci->creatureSkel = match->creatureSkel;
					ci->noHandBolt = match->noHandBolt;
					ci->siegeIndex = match->siegeIndex;

					ci->holster_saber = match->holster_saber;
					ci->saberHolstered = match->saberHolstered;

					ci->holster_saber2 = match->holster_saber2;
					ci->saber2_holstered = match->saber2_holstered;

					ci->holster_staff = match->holster_staff;
					ci->staff_holstered = match->staff_holstered;

					ci->holster_blaster = match->holster_blaster;
					ci->blaster_holstered = match->blaster_holstered;

					ci->holster_blaster2 = match->holster_blaster2;
					ci->blaster2_holstered = match->blaster2_holstered;

					ci->holster_golan = match->holster_golan;
					ci->golan_holstered = match->golan_holstered;

					ci->holster_launcher = match->holster_launcher;
					ci->launcher_holstered = match->launcher_holstered;

					ci->bolt_rfemurYZ = match->bolt_rfemurYZ;
					ci->bolt_lfemurYZ = match->bolt_lfemurYZ;

					memcpy(ci->holsterData, match->holsterData, sizeof ci->holsterData);
					memcpy(ci->sounds, match->sounds, sizeof ci->sounds);
					memcpy(ci->siegeSounds, match->siegeSounds, sizeof ci->siegeSounds);
					memcpy(ci->duelSounds, match->duelSounds, sizeof ci->duelSounds);

					//We can share this pointer, because it already belongs to this client.
					//The pointer itself and the ghoul2 instance is never actually changed, just passed between
					//clientinfo structures.
					ci->ghoul2Model = match->ghoul2Model;

					//Don't need to do this I guess, whenever this function is called the saber stuff should
					//already be taken care of in the new info.
					/*
					while (k < MAX_SABERS)
					{
						if (match->ghoul2Weapons[k] && match->ghoul2Weapons[k] != ci->ghoul2Weapons[k])
						{
							if (ci->ghoul2Weapons[k])
							{
								trap->G2API_CleanGhoul2Models(&ci->ghoul2Weapons[k]);
							}
							ci->ghoul2Weapons[k] = match->ghoul2Weapons[k];
						}
						k++;
					}
					*/
				}
			}
			else
			{
				CG_CopyClientInfoModel(match, ci);
			}

			return qtrue;
		}
	}

	// nothing matches, so defer the load
	return qfalse;
}

// when the last player was deferred (cg.time); CG_AutoLoadDeferredPlayers waits a moment from there
static int cg_deferredSince = 0;

/*
======================
CG_SetDeferredClientInfo

We aren't going to load it now, so grab some other
client's info to use until we have some spare time.
======================
*/
static void CG_SetDeferredClientInfo(clientInfo_t* ci)
{
	int i = 0;
	clientInfo_t* match = NULL;

	// if someone else is already the same models and skins we
	// can just load the client info
	for (i = 0; i < cgs.maxclients; i++)
	{
		match = &cgs.clientinfo[i];
		if (!match->infoValid || match->deferred)
		{
			continue;
		}
		if (Q_stricmp(ci->skinName, match->skinName) ||
			Q_stricmp(ci->modelName, match->modelName) ||
			cgs.gametype >= GT_TEAM && ci->team != match->team && ci->team != TEAM_SPECTATOR)
		{
			continue;
		}

		// just load the real info cause it uses the same models and skins
		CG_LoadClientInfo(ci);
		return;
	}

	// if we are in teamplay, only grab a model if the skin is correct
	if (cgs.gametype >= GT_TEAM)
	{
		for (i = 0; i < cgs.maxclients; i++)
		{
			match = &cgs.clientinfo[i];
			if (!match->infoValid || match->deferred)
			{
				continue;
			}
			if (ci->team != TEAM_SPECTATOR &&
				(Q_stricmp(ci->skinName, match->skinName) ||
					cgs.gametype >= GT_TEAM && ci->team != match->team))
			{
				continue;
			}

			ci->deferred = qtrue;
			CG_CopyClientInfoModel(match, ci);
			return;
		}
		// load the full model, because we don't ever want to show
		// an improper team skin.  This will cause a hitch for the first
		// player, when the second enters.  Combat shouldn't be going on
		// yet, so it shouldn't matter
		CG_LoadClientInfo(ci);
		return;
	}

	// find the first valid clientinfo and grab its stuff
	for (i = 0; i < cgs.maxclients; i++)
	{
		match = &cgs.clientinfo[i];
		if (!match->infoValid)
		{
			continue;
		}

		if (match->deferred)
		{
			//no deferring off of deferred info. Because I said so.
			continue;
		}

		ci->deferred = qtrue;
		CG_CopyClientInfoModel(match, ci);
		return;
	}

	CG_LoadClientInfo(ci);
}

/*
======================
CG_NewClientInfo
======================
*/
void ParseRGBSaber(char* str, vec3_t c);
void CG_ParseScriptedSaber(char* script, clientInfo_t* ci, int snum);
void WP_SetSaber(int entNum, saberInfo_t* sabers, int saberNum, const char* saber_name);
extern void* CG_G2WeaponInstance2(const centity_t* cent, int weapon);

void CG_NewClientInfo(int clientNum, qboolean entities_initialized)
{
	clientInfo_t* ci = NULL;
	clientInfo_t new_info = { 0 };
	const char* configstring = NULL;
	const char* v = NULL;
	char* slash = NULL;
	char* yo = NULL, * yo2 = NULL;
	void* old_ghoul2 = NULL;
	void* old_g2_weapons[MAX_SABERS] = { 0 };
	void* old_g2_holstered_weapons[MAX_SABERS] = { 0 };
	int i = 0;
	int k = 0;
	qboolean saber_update[MAX_SABERS] = { 0 };

	ci = &cgs.clientinfo[clientNum];

	old_ghoul2 = ci->ghoul2Model;

	while (k < MAX_SABERS)
	{
		old_g2_weapons[k] = ci->ghoul2Weapons[k];
		old_g2_holstered_weapons[k] = ci->ghoul2HolsterWeapons[k];
		k++;
	}

	configstring = CG_ConfigString(clientNum + CS_PLAYERS);
	if (!configstring[0])
	{
		if (ci->ghoul2Model && trap->G2_HaveWeGhoul2Models(ci->ghoul2Model))
		{
			//clean this stuff up first
			trap->G2API_CleanGhoul2Models(&ci->ghoul2Model);
		}
		k = 0;
		while (k < MAX_SABERS)
		{
			if (ci->ghoul2Weapons[k] && trap->G2_HaveWeGhoul2Models(ci->ghoul2Weapons[k]))
			{
				trap->G2API_CleanGhoul2Models(&ci->ghoul2Weapons[k]);
			}
			//racc - kill holster saber ghoul 2 instances
			if (ci->ghoul2HolsterWeapons[k] && trap->G2_HaveWeGhoul2Models(ci->ghoul2HolsterWeapons[k]))
			{
				trap->G2API_CleanGhoul2Models(&ci->ghoul2HolsterWeapons[k]);
			}
			k++;
		}

		memset(ci, 0, sizeof * ci);
		return; // player just left
	}

	// build into a temp buffer so the defer checks can use
	// the old value
	memset(&new_info, 0, sizeof new_info);

	// isolate the player's name
	v = Info_ValueForKey(configstring, "n");
	Q_strncpyz(new_info.name, v, sizeof new_info.name);
	Q_strncpyz(new_info.cleanname, v, sizeof new_info.cleanname);
	Q_StripColor(new_info.cleanname);

	// colors
	v = Info_ValueForKey(configstring, "c1");
	CG_ColorFromString(v, new_info.color1);

	new_info.icolor1 = atoi(v);

	v = Info_ValueForKey(configstring, "c2");
	CG_ColorFromString(v, new_info.color2);

	new_info.icolor2 = atoi(v);

	// bot skill
	v = Info_ValueForKey(configstring, "skill");
	// players have -1 skill so you can determine the bots from the scoreboard code
	if (v && v[0])
		new_info.botSkill = atoi(v);
	else
		new_info.botSkill = -1;

	// handicap
	v = Info_ValueForKey(configstring, "hc");
	new_info.handicap = atoi(v);

	// the guns he doesn't carry on his body (g_client.c "hh", from his cg_holsterHide)
	v = Info_ValueForKey(configstring, "hh");
	new_info.holsterHide = (unsigned int)strtoul(v, NULL, 16);

	// wins
	v = Info_ValueForKey(configstring, "w");
	new_info.wins = atoi(v);

	// losses
	v = Info_ValueForKey(configstring, "l");
	new_info.losses = atoi(v);

	// team
	v = Info_ValueForKey(configstring, "t");
	new_info.team = atoi(v);

	//copy team info out to menu
	if (clientNum == cg.clientNum) //this is me
	{
		trap->Cvar_Set("ui_team", v);
	}

	// Gender hints
	if ((v = Info_ValueForKey(configstring, "ds")))
	{
		if (*v == 'f')
		{
			new_info.gender = GENDER_FEMALE;
		}
		else
		{
			new_info.gender = GENDER_MALE;
		}
	}

	yo = Info_ValueForKey(configstring, "tc1");
	ParseRGBSaber(yo, new_info.rgb1);

	yo = Info_ValueForKey(configstring, "tc2");
	ParseRGBSaber(yo, new_info.rgb2);

	yo = Info_ValueForKey(configstring, "ss1");
	if (yo[0] != ':')
	{
		CG_ParseScriptedSaber(":255,0,255:500:0,0,255:500", &new_info, 0);
	}
	else
	{
		CG_ParseScriptedSaber(yo, &new_info, 0);
	}

	yo2 = Info_ValueForKey(configstring, "ss2");
	if (yo2[0] != ':')
	{
		CG_ParseScriptedSaber(":0,255,255:500:0,0,255:500", &new_info, 1);
	}
	else
	{
		CG_ParseScriptedSaber(yo2, &new_info, 1);
	}

	// team task
	v = Info_ValueForKey(configstring, "tt");
	new_info.teamTask = atoi(v);

	// team leader
	v = Info_ValueForKey(configstring, "tl");
	new_info.teamLeader = atoi(v);

	// model
	v = Info_ValueForKey(configstring, "model");
	if (cg_forceModel.integer)
	{
		// forcemodel makes everyone use a single model
		// to prevent load hitches
		char model_str[MAX_QPATH] = { 0 };
		char* skin = NULL;

		trap->Cvar_VariableStringBuffer("model", model_str, sizeof model_str);
		if ((skin = strchr(model_str, '/')) == NULL)
		{
			skin = "default";
		}
		else
		{
			*skin++ = 0;
		}
		Q_strncpyz(new_info.skinName, skin, sizeof new_info.skinName);
		Q_strncpyz(new_info.modelName, model_str, sizeof new_info.modelName);

		if (cgs.gametype >= GT_TEAM)
		{
			// keep skin name
			slash = strchr(v, '/');
			if (slash)
			{
				Q_strncpyz(new_info.skinName, slash + 1, sizeof new_info.skinName);
			}
		}
	}
	else
	{
		Q_strncpyz(new_info.modelName, v, sizeof new_info.modelName);

		slash = strchr(new_info.modelName, '/');
		if (!slash)
		{
			// modelName didn not include a skin name
			Q_strncpyz(new_info.skinName, "default", sizeof new_info.skinName);
		}
		else
		{
			Q_strncpyz(new_info.skinName, slash + 1, sizeof new_info.skinName);
			// truncate modelName
			*slash = 0;
		}
	}

	if (cgs.gametype == GT_SIEGE)
	{
		//entries only sent in siege mode
		//siege desired team
		v = Info_ValueForKey(configstring, "sdt");
		if (v && v[0])
		{
			new_info.siegeDesiredTeam = atoi(v);
		}
		else
		{
			new_info.siegeDesiredTeam = 0;
		}

		//siege classname
		v = Info_ValueForKey(configstring, "siegeclass");
		new_info.siegeIndex = -1;

		if (v)
		{
			siegeClass_t* siege_class = BG_SiegeFindClassByName(v);

			if (siege_class)
			{
				//See if this class forces a model, if so, then use it. Same for skin.
				new_info.siegeIndex = BG_SiegeFindClassIndexByName(v);

				if (siege_class->forcedModel[0])
				{
					Q_strncpyz(new_info.modelName, siege_class->forcedModel, sizeof new_info.modelName);
				}

				if (siege_class->forcedSkin[0])
				{
					Q_strncpyz(new_info.skinName, siege_class->forcedSkin, sizeof new_info.skinName);
				}

				if (siege_class->hasForcedSaberColor)
				{
					new_info.icolor1 = siege_class->forcedSaberColor;

					CG_ColorFromInt(new_info.icolor1, new_info.color1);
				}
				if (siege_class->hasForcedSaber2Color)
				{
					new_info.icolor2 = siege_class->forcedSaber2Color;

					CG_ColorFromInt(new_info.icolor2, new_info.color2);
				}
			}
		}
	}

	saber_update[0] = qfalse;
	saber_update[1] = qfalse;

	//saber being used
	v = Info_ValueForKey(configstring, "st");
	// the saber builder: a built hilt's parts (a change of parts reloads the saber too)
	Q_strncpyz(new_info.saberSkinParts[0], Info_ValueForKey(configstring, "sk1"), sizeof new_info.saberSkinParts[0]);

	if (v && (Q_stricmp(v, ci->saber_name) || Q_stricmp(new_info.saberSkinParts[0], ci->saberSkinParts[0])))
	{
		Q_strncpyz(new_info.saber_name, v, 64);
		WP_SetSaber(clientNum, new_info.saber, 0, new_info.saber_name);
		CG_SetBuiltSaberSkin(&new_info, 0);
		saber_update[0] = qtrue;
	}
	else
	{
		Q_strncpyz(new_info.saber_name, ci->saber_name, 64);
		memcpy(&new_info.saber[0], &ci->saber[0], sizeof new_info.saber[0]);
		new_info.ghoul2Weapons[0] = ci->ghoul2Weapons[0];
		//copy our first ghoul2 holstered saber to the new info file.
		new_info.ghoul2HolsterWeapons[0] = ci->ghoul2HolsterWeapons[0];
	}

	v = Info_ValueForKey(configstring, "st2");
	Q_strncpyz(new_info.saberSkinParts[1], Info_ValueForKey(configstring, "sk2"), sizeof new_info.saberSkinParts[1]);

	if (v && (Q_stricmp(v, ci->saber2Name) || Q_stricmp(new_info.saberSkinParts[1], ci->saberSkinParts[1])))
	{
		Q_strncpyz(new_info.saber2Name, v, 64);
		WP_SetSaber(clientNum, new_info.saber, 1, new_info.saber2Name);
		CG_SetBuiltSaberSkin(&new_info, 1);
		saber_update[1] = qtrue;
	}
	else
	{
		Q_strncpyz(new_info.saber2Name, ci->saber2Name, 64);
		memcpy(&new_info.saber[1], &ci->saber[1], sizeof new_info.saber[1]);
		new_info.ghoul2Weapons[1] = ci->ghoul2Weapons[1];
		//copy our first ghoul2 holstered saber to the new info file.
		new_info.ghoul2HolsterWeapons[1] = ci->ghoul2HolsterWeapons[1];
	}

	if (saber_update[0] || saber_update[1])
	{
		int j = 0;

		while (j < MAX_SABERS)
		{
			if (saber_update[j])
			{
				if (new_info.saber[j].model[0])
				{
					if (old_g2_weapons[j])
					{
						//free the old instance(s)
						trap->G2API_CleanGhoul2Models(&old_g2_weapons[j]);
						old_g2_weapons[j] = 0;
					}
					if (old_g2_holstered_weapons[j])
					{
						//free the old instance(s)
						trap->G2API_CleanGhoul2Models(&old_g2_holstered_weapons[j]);
						old_g2_holstered_weapons[j] = 0;
					}
					CG_InitG2SaberData(j, &new_info);
				}
				else
				{
					if (old_g2_weapons[j])
					{
						//free the old instance(s)
						trap->G2API_CleanGhoul2Models(&old_g2_weapons[j]);
						old_g2_weapons[j] = 0;
					}
					//racc - delete the old holstered saber instance since we don't have this saber anymore.
					if (old_g2_holstered_weapons[j])
					{
						//free the old instance(s)
						trap->G2API_CleanGhoul2Models(&old_g2_holstered_weapons[j]);
						old_g2_holstered_weapons[j] = 0;
					}
				}
				cg_entities[clientNum].weapon = 0;
				cg_entities[clientNum].ghoul2weapon = NULL; //force a refresh
			}
			j++;
		}
	}

	//Check for any sabers that didn't get set again, if they didn't, then reassign the pointers for the new ci
	k = 0;
	while (k < MAX_SABERS)
	{
		if (old_g2_weapons[k])
		{
			new_info.ghoul2Weapons[k] = old_g2_weapons[k];
			new_info.ghoul2HolsterWeapons[k] = old_g2_holstered_weapons[k];
		}
		k++;
	}

	//duel team
	v = Info_ValueForKey(configstring, "dt");

	if (v)
	{
		new_info.duelTeam = atoi(v);
	}
	else
	{
		new_info.duelTeam = 0;
	}

	// force powers
	v = Info_ValueForKey(configstring, "forcepowers");
	Q_strncpyz(new_info.forcePowers, v, sizeof new_info.forcePowers);

	// no team skin or team colour in team games, for anyone: everybody keeps their own model and skin (bots: DH
	// 2026-10-13, players too after DH's test); the crosshair shows friend / enemy
	new_info.colorOverride[0] = new_info.colorOverride[1] = new_info.colorOverride[2] = 0.0f;

	// scan for an existing clientinfo that matches this modelname
	// so we can avoid loading checks if possible
	if (!CG_ScanForExistingClientInfo(&new_info, clientNum))
	{
		// if we are defering loads, just have it pick the first valid
		if (cg.snap && cg.snap->ps.clientNum == clientNum)
		{
			//rww - don't defer your own client info ever
			CG_LoadClientInfo(&new_info);
		}
		else if (cg_deferPlayers.integer && cgs.gametype != GT_SIEGE && !com_buildScript.integer && !cg.loading)
		{
			// keep whatever they had if it won't violate team skins
			CG_SetDeferredClientInfo(&new_info);
			cg_deferredSince = cg.time;
		}
		else
		{
			CG_LoadClientInfo(&new_info);
		}
	}

	if (cg.snap && cg.snap->ps.clientNum == clientNum)
	{
		//adjust our True View position for this new model since this model is for this client
		//Set the eye position based on the trueviewmodel.cfg if it has a position for this model.
		CG_AdjustEyePos(new_info.modelName);
	}

	// replace whatever was there with the new one
	new_info.infoValid = qtrue;
	if (ci->ghoul2Model &&
		ci->ghoul2Model != new_info.ghoul2Model &&
		trap->G2_HaveWeGhoul2Models(ci->ghoul2Model))
	{
		//We must kill this instance before we remove our only pointer to it from the cgame.
		//Otherwise we will end up with extra instances all over the place, I think.
		trap->G2API_CleanGhoul2Models(&ci->ghoul2Model);
	}
	*ci = new_info;

	//force a weapon change anyway, for all clients being rendered to the current client
	while (i < MAX_CLIENTS)
	{
		cg_entities[i].ghoul2weapon = NULL;
		i++;
	}

	if (clientNum != -1)
	{
		//don't want it using an invalid pointer to share
		trap->G2API_ClearAttachedInstance(clientNum);
	}

	// Check if the ghoul2 model changed in any way. This is safer than assuming we have a legal cent
// while loading info.
	if (entities_initialized && ci->ghoul2Model && old_ghoul2 != ci->ghoul2Model)
	{
		centity_t* cent = &cg_entities[clientNum];

		// SJE: frames from the new model's own animation set (its skeleton may not be _humanoid)
		const int newAnimSet = CG_G2SkelForModel(ci->ghoul2Model);
		animation_t* newAnims = newAnimSet >= 0 && newAnimSet < MAX_ANIM_FILES && bgAllAnims[newAnimSet].anims
			? bgAllAnims[newAnimSet].anims
			: bgHumanoidAnimations;

		// -------------------------
		// Re-apply legs animation
		// -------------------------
		{
			const int legsAnimIndex = cent->currentState.legsAnim;
			animation_t* anim = &newAnims[legsAnimIndex];

			if (anim != NULL)
			{
				int   flags = BONE_ANIM_OVERRIDE_FREEZE;
				const int first_frame = anim->firstFrame;
				int   setFrame = -1;
				const float animSpeed = 50.0f / anim->frameLerp;

				if (anim->loopFrames != -1)
				{
					flags = BONE_ANIM_OVERRIDE_LOOP;
				}

				if (cent->pe.legs.frame >= anim->firstFrame &&
					cent->pe.legs.frame <= anim->firstFrame + anim->numFrames)
				{
					setFrame = cent->pe.legs.frame;
				}

				// Set the animation again because it just got reset due to the model change.
				trap->G2API_SetBoneAnim(
					ci->ghoul2Model,
					0,
					"model_root",
					first_frame,
					anim->firstFrame + anim->numFrames,
					flags,
					animSpeed,
					cg.time,
					setFrame,
					150);

				// Reset legsAnim state (was 0.0f, which is an int/float mismatch).
				cent->currentState.legsAnim = 0;
			}
		}

		// --------------------------
		// Re-apply torso animation
		// --------------------------
		{
			const int torsoAnimIndex = cent->currentState.torsoAnim;
			animation_t* anim = &newAnims[torsoAnimIndex];

			if (anim != NULL)
			{
				int   flags = BONE_ANIM_OVERRIDE_FREEZE;
				const int first_frame = anim->firstFrame;
				int   setFrame = -1;
				const float animSpeed = 50.0f / anim->frameLerp;

				if (anim->loopFrames != -1)
				{
					flags = BONE_ANIM_OVERRIDE_LOOP;
				}

				if (cent->pe.torso.frame >= anim->firstFrame &&
					cent->pe.torso.frame <= anim->firstFrame + anim->numFrames)
				{
					setFrame = cent->pe.torso.frame;
				}

				// Set the animation again because it just got reset due to the model change.
				trap->G2API_SetBoneAnim(
					ci->ghoul2Model,
					0,
					"lower_lumbar",
					first_frame,
					anim->firstFrame + anim->numFrames,
					flags,
					animSpeed,
					cg.time,
					setFrame,
					150);

				cent->currentState.torsoAnim = 0;
			}
		}

		// --------------------------
		// Refresh ghoul2 instance
		// --------------------------
		if (cent->ghoul2 && trap->G2_HaveWeGhoul2Models(cent->ghoul2))
		{
			trap->G2API_CleanGhoul2Models(&cent->ghoul2);
		}

		trap->G2API_DuplicateGhoul2Instance(ci->ghoul2Model, &cent->ghoul2);

		if (clientNum != -1)
		{
			// Attach the instance to this entity num so we can make use of client-server
			// shared operations if possible.
			trap->G2API_AttachInstanceToEntNum(cent->ghoul2, clientNum, qfalse);
		}

		// Check for a "face" bolt; if missing, mark noFace.
		if (trap->G2API_AddBolt(cent->ghoul2, 0, "face") == -1)
		{
			cent->noFace = qtrue;
		}

		cent->localAnimIndex = CG_G2SkelForModel(cent->ghoul2);
		cent->eventAnimIndex = CG_G2EvIndexForModel(cent->ghoul2, cent->localAnimIndex);

		// Rebuild saber ghoul2 instances for non-local saber users.
		if (cent->currentState.number != cg.predictedPlayerState.clientNum &&
			cent->currentState.weapon == WP_SABER)
		{
			cent->weapon = cent->currentState.weapon;

			if (cent->ghoul2 && ci->ghoul2Model)
			{
				CG_CopyG2WeaponInstance(cent, cent->currentState.weapon, cent->ghoul2);
				cent->ghoul2weapon = CG_G2WeaponInstance(cent, cent->currentState.weapon);

				if ((cent->currentState.eFlags & EF3_DUAL_WEAPONS) &&
					cent->currentState.weapon == WP_BRYAR_PISTOL)
				{
					cent->ghoul2weapon2 = CG_G2WeaponInstance2(cent, cent->currentState.weapon);
				}
				else
				{
					cent->ghoul2weapon2 = NULL;
				}
			}

			if (!cent->currentState.saberHolstered)
			{
				// If not holstered, set length and desired length for both sabers to full.
				int i = 0;

				BG_SI_SetDesiredLength(&ci->saber[0], 0, -1);
				BG_SI_SetDesiredLength(&ci->saber[1], 0, -1);

				while (i < MAX_SABERS)
				{
					int j = 0;

					while (j < ci->saber[i].numBlades)
					{
						ci->saber[i].blade[j].length = ci->saber[i].blade[j].lengthMax;
						j++;
					}
					i++;
				}
			}
		}
	}
}

qboolean cgQueueLoad = qfalse;
/*
======================
CG_ActualLoadDeferredPlayers

Called at the beginning of CG_Player if cgQueueLoad is set.
======================
*/
void CG_ActualLoadDeferredPlayers(void)
{
	int i = 0;
	clientInfo_t* ci = NULL;

	// scan for a deferred player to load
	for (i = 0, ci = cgs.clientinfo; i < cgs.maxclients; i++, ci++)
	{
		if (ci->infoValid && ci->deferred)
		{
			CG_LoadClientInfo(ci);
			//			break;
		}
	}
}

/*
======================
CG_LoadDeferredPlayers

Called each frame when a player is dead
and the scoreboard is up
so deferred players can be loaded
======================
*/
void CG_LoadDeferredPlayers(void)
{
	cgQueueLoad = qtrue;
}

/*
======================
CG_AutoLoadDeferredPlayers

Called each frame. A player who picks another character while the game runs is deferred (cg_deferPlayers) and
used to stay a copy of somebody else's model until the viewer opened the scoreboard - everybody else kept
seeing the wrong character. Load them without being asked: a quarter second after the change (so somebody
flipping through characters loads once) and one player a frame (several changes at once are spread out).
======================
*/
#define DEFERRED_AUTOLOAD_DELAY 250

void CG_AutoLoadDeferredPlayers(void)
{
	int i = 0;
	clientInfo_t* ci = NULL;

	if (cg.time >= cg_deferredSince && cg.time - cg_deferredSince < DEFERRED_AUTOLOAD_DELAY)
	{
		return;
	}

	for (i = 0, ci = cgs.clientinfo; i < cgs.maxclients; i++, ci++)
	{
		if (ci->infoValid && ci->deferred)
		{
			CG_LoadClientInfo(ci);
			return;
		}
	}
}

/*
=============================================================================

PLAYER ANIMATION

=============================================================================
*/

#define	FOOTSTEP_DISTANCE	32

static void player_foot_step(const vec3_t origin,
	const float orientation,
	const float radius,
	const centity_t* cent,
	const footstepType_t foot_step_type)
{
	vec3_t      end = { 0 };
	const vec3_t maxs = { 7, 7, 2 };
	const vec3_t mins = { -7, -7, 0 };
	trace_t     trace = { 0 };
	footstep_t  sound_type = FOOTSTEP_STONEWALK; // safe default, will be overridden
	qboolean    b_mark = qfalse;
	qhandle_t   footMarkShader = 0;
	int         effect_id = -1;

	// Trace downward to find the ground surface
	VectorCopy(origin, end);
	end[2] -= FOOTSTEP_DISTANCE;

	// TaystJK fix: CG_Trace also hits func_ entities (lifts, doors, bridges), the world-only CM_Trace missed them
	CG_Trace(&trace, origin, mins, maxs, end, cent->currentState.number, MASK_PLAYERSOLID);

	// No ground hit → no footstep
	if (trace.fraction >= 1.0f)
	{
		return;
	}

	// Special SBD footsteps (ignore material, use SBD-specific sounds)
	if (foot_step_type == FOOTSTEP_HEAVY_SBD_R || foot_step_type == FOOTSTEP_HEAVY_SBD_L)
	{
		sound_type = FOOTSTEP_SBDRUN;
	}
	else if (foot_step_type == FOOTSTEP_SBD_R || foot_step_type == FOOTSTEP_SBD_L)
	{
		sound_type = FOOTSTEP_SBDWALK;
	}
	else
	{
		// Determine material type for normal footsteps
		switch (trace.surfaceFlags & MATERIAL_MASK)
		{
		case MATERIAL_MUD:
			b_mark = qtrue;
			sound_type = (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
				? FOOTSTEP_MUDRUN : FOOTSTEP_MUDWALK;
			effect_id = cgs.effects.footstepMud;
			break;

		case MATERIAL_DIRT:
			b_mark = qtrue;
			sound_type = (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
				? FOOTSTEP_DIRTRUN : FOOTSTEP_DIRTWALK;
			effect_id = cgs.effects.footstepSand;
			break;

		case MATERIAL_SAND:
			b_mark = qtrue;
			sound_type = (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
				? FOOTSTEP_SANDRUN : FOOTSTEP_SANDWALK;
			effect_id = cgs.effects.footstepSand;
			break;

		case MATERIAL_SNOW:
			b_mark = qtrue;
			sound_type = (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
				? FOOTSTEP_SNOWRUN : FOOTSTEP_SNOWWALK;
			effect_id = cgs.effects.footstepSnow;
			break;

		case MATERIAL_SHORTGRASS:
		case MATERIAL_LONGGRASS:
			sound_type = (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
				? FOOTSTEP_GRASSRUN : FOOTSTEP_GRASSWALK;
			break;

		case MATERIAL_SOLIDMETAL:
			sound_type = (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
				? FOOTSTEP_METALRUN : FOOTSTEP_METALWALK;
			break;

		case MATERIAL_HOLLOWMETAL:
			sound_type = (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
				? FOOTSTEP_PIPERUN : FOOTSTEP_PIPEWALK;
			break;

		case MATERIAL_GRAVEL:
			b_mark = qtrue;
			sound_type = (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
				? FOOTSTEP_GRAVELRUN : FOOTSTEP_GRAVELWALK;
			effect_id = cgs.effects.footstepGravel;
			break;

		case MATERIAL_LAVA:
			// Lava uses dirt footsteps
			sound_type = (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
				? FOOTSTEP_DIRTRUN : FOOTSTEP_DIRTWALK;
			effect_id = cgs.effects.footstepSand;
			break;

		case MATERIAL_CARPET:
		case MATERIAL_FABRIC:
		case MATERIAL_CANVAS:
		case MATERIAL_RUBBER:
		case MATERIAL_PLASTIC:
			sound_type = (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
				? FOOTSTEP_RUGRUN : FOOTSTEP_RUGWALK;
			break;

		case MATERIAL_SOLIDWOOD:
		case MATERIAL_HOLLOWWOOD:
			sound_type = (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
				? FOOTSTEP_WOODRUN : FOOTSTEP_WOODWALK;
			break;

			// Default and all remaining materials fall back to stone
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
		case MATERIAL_CONCRETE:
		case MATERIAL_ROCK:
		case MATERIAL_ICE:
		case MATERIAL_MARBLE:
		default:
			sound_type = (foot_step_type == FOOTSTEP_HEAVY_R || foot_step_type == FOOTSTEP_HEAVY_L)
				? FOOTSTEP_STONERUN : FOOTSTEP_STONEWALK;
			break;
		}
	}

	// Play footstep sound (safety check against out-of-range enum)
	if (sound_type < FOOTSTEP_TOTAL)
	{
		trap->S_StartSound(
			NULL,
			cent->currentState.clientNum,
			CHAN_BODY,
			cgs.media.footsteps[sound_type][rand() & 3]
		);
	}

	// Footstep effects disabled?
	if (cg_footsteps.integer < 2)
	{
		return;
	}

	// Play particle effect if one was selected
	if (effect_id != -1)
	{
		trap->FX_PlayEffectID(effect_id, trace.endpos, trace.plane.normal, -1, -1, qfalse);
	}

	// Footstep marks disabled or material doesn't leave marks?
	if ((b_mark == qfalse) || cg_footsteps.integer < 3)
	{
		return;
	}

	// Select correct foot mark shader
	switch (foot_step_type)
	{
	case FOOTSTEP_HEAVY_R:
	case FOOTSTEP_HEAVY_SBD_R:
		footMarkShader = cgs.media.fshrMarkShader;
		break;

	case FOOTSTEP_HEAVY_L:
	case FOOTSTEP_HEAVY_SBD_L:
		footMarkShader = cgs.media.fshlMarkShader;
		break;

	case FOOTSTEP_R:
	case FOOTSTEP_SBD_R:
		footMarkShader = cgs.media.fsrMarkShader;
		break;

	default:
	case FOOTSTEP_L:
	case FOOTSTEP_SBD_L:
		footMarkShader = cgs.media.fslMarkShader;
		break;
	}

	// Add temporary impact mark directly to renderer if we have a valid plane normal
	if (trace.plane.normal[0] != 0.0f ||
		trace.plane.normal[1] != 0.0f ||
		trace.plane.normal[2] != 0.0f)
	{
		CG_ImpactMark(
			footMarkShader,
			trace.endpos,
			trace.plane.normal,
			orientation,
			1.0f, 1.0f, 1.0f, 1.0f,
			qfalse,
			radius,
			qfalse
		);
	}
}

static void CG_PlayerFootsteps(centity_t* cent, const footstepType_t foot_step_type)
{
	if (!cg_footsteps.integer)
	{
		return;
	}

	//FIXME: make this a feature of NPCs in the NPCs.cfg? Specify a footstep shader, if any?
	if (cent->currentState.NPC_class != CLASS_ATST
		&& cent->currentState.NPC_class != CLASS_CLAW
		&& cent->currentState.NPC_class != CLASS_FISH
		&& cent->currentState.NPC_class != CLASS_FLIER2
		&& cent->currentState.NPC_class != CLASS_GLIDER
		&& cent->currentState.NPC_class != CLASS_INTERROGATOR
		&& cent->currentState.NPC_class != CLASS_MURJJ
		&& cent->currentState.NPC_class != CLASS_PROBE
		&& cent->currentState.NPC_class != CLASS_R2D2
		&& cent->currentState.NPC_class != CLASS_R5D2
		&& cent->currentState.NPC_class != CLASS_REMOTE
		&& cent->currentState.NPC_class != CLASS_SEEKER
		&& cent->currentState.NPC_class != CLASS_SENTRY
		&& cent->currentState.NPC_class != CLASS_SWAMP)
	{
		mdxaBone_t boltMatrix = { 0 };
		vec3_t temp_angles = { 0 }, sideOrigin = { 0 };
		int foot_bolt = 0;

		temp_angles[PITCH] = 0;
		temp_angles[YAW] = cent->pe.legs.yawAngle;
		temp_angles[ROLL] = 0;

		switch (foot_step_type)
		{
		case FOOTSTEP_R:
		case FOOTSTEP_HEAVY_R:
		case FOOTSTEP_SBD_R:
		case FOOTSTEP_HEAVY_SBD_R:
			foot_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "*r_leg_foot"); //cent->gent->footRBolt;
			break;
		case FOOTSTEP_L:
		case FOOTSTEP_HEAVY_L:
		case FOOTSTEP_SBD_L:
		case FOOTSTEP_HEAVY_SBD_L:
		default:
			foot_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "*l_leg_foot"); //cent->gent->footLBolt;
			break;
		}

		trap->G2API_GetBoltMatrix(cent->ghoul2, 0, foot_bolt, &boltMatrix, temp_angles, cent->lerpOrigin,
			cg.time, cgs.game_models, cent->modelScale);
		BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, sideOrigin);
		sideOrigin[2] += 15; //fudge up a bit for coplanar
		// SP 29d630c: the print points where the foot points: the foot tag's +Z axis runs along the foot (heel -> toes) -
		// in a side step the feet point to the side while the legs face the front. The legs' yaw if that axis stands up
		// or down, or lies more than 120 degrees off the legs (a model whose tag lies otherwise).
		vec3_t foot_dir = { 0 };
		BG_GiveMeVectorFromMatrix(&boltMatrix, POSITIVE_Z, foot_dir);
		float print_yaw = cent->pe.legs.yawAngle;
		if (foot_dir[0] * foot_dir[0] + foot_dir[1] * foot_dir[1] > 0.04f)
		{
			const float foot_yaw = vectoyaw(foot_dir);
			if (fabsf(AngleDelta(foot_yaw, print_yaw)) <= 120.0f)
			{
				print_yaw = foot_yaw;
			}
		}
		player_foot_step(sideOrigin, print_yaw, 6, cent, foot_step_type);
	}
}

// A Darksaber (saberType SABER_CUSTOMSFX) or a sword (SABER_SITH_SWORD) makes no saber swing sound: the saber moves'
// "sound/weapons/saber/lowswing%d" animevents (animevents.cfg) play silent with it, the moves themselves as before.
static qboolean CG_NoSaberSwingSounds(const centity_t* cent)
{
	const clientInfo_t* ci = NULL;

	if (cent->currentState.weapon != WP_SABER)
	{
		return qfalse;
	}
	if (cent->currentState.eType == ET_NPC)
	{
		ci = cent->npcClient;
	}
	else
	{
		ci = cent->currentState.clientNum < MAX_CLIENTS ? &cgs.clientinfo[cent->currentState.clientNum] : NULL;
	}
	if (!ci)
	{
		return qfalse;
	}
	return ci->saber[0].type == SABER_CUSTOMSFX || ci->saber[0].type == SABER_SITH_SWORD ? qtrue : qfalse;
}

// the animevent sound is a saber swing (lowswing1-7; the same handles the animevents registered)
static qboolean CG_IsSaberSwingSound(const int snd)
{
	static qhandle_t lowswing[8];
	static qboolean registered = qfalse;

	if (!registered)
	{
		for (int i = 1; i < 8; i++)
		{
			lowswing[i] = trap->S_RegisterSound(va("sound/weapons/saber/lowswing%d.wav", i));
		}
		registered = qtrue;
	}
	for (int i = 1; i < 8; i++)
	{
		if (snd == lowswing[i])
		{
			return qtrue;
		}
	}
	return qfalse;
}

static void CG_PlayerAnimEventDo(centity_t* cent, animevent_t* anim_event)
{
	soundChannel_t channel = CHAN_AUTO;
	const clientInfo_t* client = NULL;
	qhandle_t swing_sound = 0;
	qhandle_t spin_sound = 0;

	if (!cent || !anim_event)
	{
		return;
	}

	switch (anim_event->eventType)
	{
	case AEV_SOUNDCHAN:
	case AEV_AMBIENT:
		channel = (soundChannel_t)anim_event->eventData[AED_SOUNDCHANNEL];
	case AEV_SOUND:
	{
		// are there variations on the sound?
		if (anim_event->eventData[AED_SOUNDINDEX_START] == 0)
		{
			const int n = Q_irand(anim_event->eventData[AED_CSOUND_RANDSTART], anim_event->eventData[AED_CSOUND_RANDSTART] + anim_event->eventData[AED_SOUND_NUMRANDOMSNDS]);

			if (anim_event->stringData && anim_event->stringData[0])
			{
				const char* soundName = va(anim_event->stringData, n);
				if (CG_NoSaberSwingSounds(cent) && strstr(anim_event->stringData, "saber/lowswing"))
				{
					break; // (no swing sound with a Darksaber / sword)
				}
				trap->S_StartSound(NULL, cent->currentState.number, channel, CG_CustomSound(cent->currentState.number, soundName));
			}
			else
			{
				// Fallback: skip, log or use a default sound index
				// e.g., trap->S_StartSound(NULL, cent->currentState.number, channel, defaultSoundHandle);
			}
		}
		else
		{
			const int hold_snd = anim_event->eventData[AED_SOUNDINDEX_START + Q_irand(0, anim_event->eventData[AED_SOUND_NUMRANDOMSNDS])];
			if (hold_snd > 0 && !(CG_NoSaberSwingSounds(cent) && CG_IsSaberSwingSound(hold_snd)))
			{
				trap->S_StartSound(NULL, cent->currentState.number, channel, hold_snd);
			}
		}
	}
	break;
	case AEV_SABER_SWING:
		if (cent->currentState.eType == ET_NPC)
		{
			client = cent->npcClient;
			assert(client);
		}
		else
		{
			client = &cgs.clientinfo[cent->currentState.clientNum];
		}
		if (client && client->infoValid && client->saber[anim_event->eventData[AED_SABER_SWING_saber_num]].swingSound[
			0])
		{
			//custom swing sound
			swing_sound = client->saber[0].swingSound[Q_irand(0, 2)];
		}
		else
		{
			int random_swing = 0;
			switch (anim_event->eventData[AED_SABER_SWING_TYPE])
			{
			default:
			case 0: //SWING_FAST
				random_swing = Q_irand(1, 3);
				break;
			case 1: //SWING_MEDIUM
				random_swing = Q_irand(4, 6);
				break;
			case 2: //SWING_STRONG
				random_swing = Q_irand(7, 9);
				break;
			}
			swing_sound = trap->S_RegisterSound(va("sound/weapons/saber/saberhup%i.wav", random_swing));
		}
		trap->S_StartSound(cent->currentState.pos.trBase, cent->currentState.number, CHAN_AUTO, swing_sound);
		break;
	case AEV_SABER_SPIN:
		if (cent->currentState.eType == ET_NPC)
		{
			client = cent->npcClient;
			assert(client);
		}
		else
		{
			client = &cgs.clientinfo[cent->currentState.clientNum];
		}
		if (client
			&& client->infoValid
			&& client->saber[AED_SABER_SPIN_saber_num].spinSound)
		{
			//use override
			spin_sound = client->saber[AED_SABER_SPIN_saber_num].spinSound;
		}
		else
		{
			switch (anim_event->eventData[AED_SABER_SPIN_TYPE])
			{
			case 0: //saberspinoff
				spin_sound = trap->S_RegisterSound("sound/weapons/saber/saberspinoff.wav");
				break;
			case 1: //saberspin
				spin_sound = trap->S_RegisterSound("sound/weapons/saber/saberspin.wav");
				break;
			case 2: //saberspin1
				spin_sound = trap->S_RegisterSound("sound/weapons/saber/saberspin1.wav");
				break;
			case 3: //saberspin2
				spin_sound = trap->S_RegisterSound("sound/weapons/saber/saberspin2.wav");
				break;
			case 4: //saberspin3
				spin_sound = trap->S_RegisterSound("sound/weapons/saber/saberspin3.wav");
				break;
			default: //random saberspin1-3
				spin_sound = trap->S_RegisterSound(va("sound/weapons/saber/saberspin%d.wav", Q_irand(1, 3)));
				break;
			}
		}
		if (spin_sound)
		{
			trap->S_StartSound(NULL, cent->currentState.clientNum, CHAN_AUTO, spin_sound);
		}
		break;
	case AEV_FOOTSTEP:
		CG_PlayerFootsteps(cent, anim_event->eventData[AED_FOOTSTEP_TYPE]);
		break;
	case AEV_EFFECT:
#if 0 //SP method
		//add bolt, play effect
		if (animEvent->stringData != NULL && cent && cent->gent && cent->gent->ghoul2.size())
		{//have a bolt name we want to use
			animEvent->eventData[AED_BOLTINDEX] = gi.G2API_AddBolt(&cent->gent->ghoul2[cent->gent->playerModel], animEvent->stringData);
			animEvent->stringData = NULL;//so we don't try to do this again
		}
		if (animEvent->eventData[AED_BOLTINDEX] != -1)
		{//have a bolt we want to play the effect on
			G_PlayEffect(animEvent->eventData[AED_EFFECTINDEX], cent->gent->playerModel, animEvent->eventData[AED_BOLTINDEX], cent->currentState.clientNum);
		}
		else
		{//play at origin?  FIXME: maybe allow a fwd/rt/up offset?
			theFxScheduler.PlayEffect(animEvent->eventData[AED_EFFECTINDEX], cent->lerpOrigin, qfalse);
		}
#else //my method
		// The bolt is looked up on THIS entity's model each time. It was looked up once and stored in the animevent (and the
		// bolt name cleared), which is shared by every model using the same animation file, so other models got the first
		// model's bolt index (wrong bolt or an invalid one).
		{
			int model_index = anim_event->eventData[AED_model_index];
			int bolt_index = anim_event->eventData[AED_BOLTINDEX];
			if (anim_event->stringData && anim_event->stringData[0] && cent && cent->ghoul2)
			{
				model_index = 0;
				if (Q_stricmpn("*blade", anim_event->stringData, 6) == 0
					|| Q_stricmp("*flash", anim_event->stringData) == 0)
				{
					//must be a weapon, try weapon 0?
					bolt_index = trap->G2API_AddBolt(cent->ghoul2, 1, anim_event->stringData);
					if (bolt_index != -1)
					{
						//found it!
						model_index = 1;
					}
					else
					{
						//hmm, just try on the player model, then?
						bolt_index = trap->G2API_AddBolt(cent->ghoul2, 0, anim_event->stringData);
					}
				}
				else
				{
					bolt_index = trap->G2API_AddBolt(cent->ghoul2, 0, anim_event->stringData);
				}
			}
			if (bolt_index != -1)
			{
				vec3_t l_angles = { 0 };
				vec3_t b_point = { 0 }, bAngle = { 0 };
				mdxaBone_t matrix = { 0 };

				VectorSet(l_angles, 0, cent->lerpAngles[YAW], 0);

				trap->G2API_GetBoltMatrix(cent->ghoul2, model_index,
					bolt_index, &matrix, l_angles,
					cent->lerpOrigin, cg.time, cgs.game_models, cent->modelScale);
				BG_GiveMeVectorFromMatrix(&matrix, ORIGIN, b_point);
				VectorSet(bAngle, 0, 1, 0);

				trap->FX_PlayEffectID(anim_event->eventData[AED_EFFECTINDEX], b_point, bAngle, -1, -1, qfalse);
			}
			else
			{
				vec3_t bAngle = { 0 };

				VectorSet(bAngle, 0, 1, 0);
				trap->FX_PlayEffectID(anim_event->eventData[AED_EFFECTINDEX], cent->lerpOrigin, bAngle, -1, -1, qfalse);
			}
		}
#endif
		break;
		//Would have to keep track of this on server to for these, it's not worth it.
	case AEV_FIRE:
	case AEV_MOVE:
		break;
	default:
		return;
	}
}

/*
void CG_PlayerAnimEvents( int animFileIndex, int eventFileIndex, qboolean torso, int oldFrame, int frame, const vec3_t org, int entNum )

play any keyframed sounds - only when start a new frame
This func is called once for legs and once for torso
*/
static void CG_PlayerAnimEvents(const int animFileIndex, const int eventFileIndex, const qboolean torso,
	const int old_frame, const int frame, const int entNum)
{
	int first_frame = 0, last_frame = 0;
	qboolean do_event = qfalse, in_same_anim = qfalse, loop_anim = qfalse, anim_backward = qfalse;
	animevent_t* anim_events = NULL;

	if (torso)
	{
		anim_events = bgAllEvents[eventFileIndex].torsoAnimEvents;
	}
	else
	{
		anim_events = bgAllEvents[eventFileIndex].legsAnimEvents;
	}
	if (fabs((float)(old_frame - frame)) > 1.0f)
	{
		//given a range, see if keyFrame falls in that range
		int old_anim = 0, anim = 0;
		if (torso)
		{
			old_anim = cg_entities[entNum].currentState.torsoAnim;
			anim = cg_entities[entNum].nextState.torsoAnim;
		}
		else
		{
			old_anim = cg_entities[entNum].currentState.legsAnim;
			anim = cg_entities[entNum].nextState.legsAnim;
		}
		// the frames too, as SP: at a change of anims both snapshots may name the new one already while old_frame is still one
		// of the old anim's - a step of each was played at once (2026-12-21)
		const animation_t* table = CG_EntAnims(&cg_entities[entNum]);
		if (!table)
		{
			table = bgAllAnims[animFileIndex].anims;
		}
		const animation_t* range = table && anim >= 0 && anim < MAX_ANIMATIONS ? &table[anim] : NULL; // (NULL: no anims loaded)
		const qboolean old_in = range && old_frame >= range->firstFrame && old_frame < range->firstFrame + range->numFrames ? qtrue : qfalse;
		const qboolean new_in = range && frame >= range->firstFrame && frame < range->firstFrame + range->numFrames ? qtrue : qfalse;
		if (!range || anim != old_anim || old_in != new_in)
		{
			//not in same anim
			in_same_anim = qfalse;
			//FIXME: we *could* see if the oldFrame was *just about* to play the keyframed sound...
		}
		else
		{
			//still in same anim, check for looping anim
			in_same_anim = qtrue;
			const animation_t* animation = range;
			anim_backward = animation->frameLerp < 0;
			if (animation->loopFrames != -1)
			{
				//a looping anim!
				loop_anim = qtrue;
				first_frame = animation->firstFrame;
				last_frame = animation->firstFrame + animation->numFrames;
			}
		}
	}

	// Check for anim sound
	for (int i = 0; i < MAX_ANIM_EVENTS; ++i)
	{
		if (anim_events[i].eventType == AEV_NONE) // No event, end of list
		{
			break;
		}

		qboolean match = qfalse;
		if (anim_events[i].keyFrame == frame)
		{
			//exact match
			match = qtrue;
		}
		else if (fabs((float)(old_frame - frame)) > 1.0f)
		{
			//given a range, see if keyFrame falls in that range
			if (in_same_anim)
			{
				//if changed anims altogether, sorry, the sound is lost
				if (fabs((float)(old_frame - anim_events[i].keyFrame)) <= 3.0f
					|| fabs((float)(frame - anim_events[i].keyFrame)) <= 3.0f)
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
			case AEV_SOUND:
			case AEV_SOUNDCHAN:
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
			case AEV_AMBIENT:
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
		}
	}
}

extern int CheckAnimFrameForEventType(const animevent_t* anim_events, int key_frame, animEventType_t event_type);
//Checks for and plays Ambient model sounds
static void CG_PlayerAmbientEvents(centity_t* cent)
{
	animevent_t* anim_events = NULL;
	int event_num = 0;

	if (cent->currentState.eFlags & EF_DEAD || cent->currentState.eType == ET_PLAYER &&
		(cg.predictedPlayerState.pm_type == PM_INTERMISSION || cgs.clientinfo[cent->currentState.clientNum].team ==
			TEAM_SPECTATOR))
	{
		//Shouldn't play ambient sounds when dead; in intermission; or a spectator.
		return;
	}

	//Torso Ambient
	if (cg.time > cent->AmbTorsoTimer)
	{
		anim_events = bgAllEvents[cent->eventAnimIndex].torsoAnimEvents;
		event_num = CheckAnimFrameForEventType(anim_events, 0, AEV_AMBIENT);
		if (event_num != -1)
		{
			//Find the Ambient event.
			if (!anim_events[event_num].eventData[AED_SOUND_PROBABILITY] || anim_events[event_num].eventData[
				AED_SOUND_PROBABILITY] > Q_irand(0, 99))
			{
				CG_PlayerAnimEventDo(cent, &anim_events[event_num]);
			}

			//Ok, now reset the timer.
			cent->AmbTorsoTimer = cg.time + (anim_events[event_num].ambtime - anim_events[event_num].ambrandom) +
				Q_irand(
					0, anim_events[event_num].ambrandom + anim_events[event_num].ambrandom);
		}
	}
	if (cg.time > cent->AmbLegsTimer)
	{
		anim_events = bgAllEvents[cent->eventAnimIndex].legsAnimEvents;
		event_num = CheckAnimFrameForEventType(anim_events, 0, AEV_AMBIENT);
		if (event_num != -1)
		{
			//Find the Ambient event.
			if (!anim_events[event_num].eventData[AED_SOUND_PROBABILITY] || anim_events[event_num].eventData[
				AED_SOUND_PROBABILITY] > Q_irand(0, 99))
			{
				CG_PlayerAnimEventDo(cent, &anim_events[event_num]);
			}
			//Ok, now reset the timer.
			cent->AmbLegsTimer = cg.time + (anim_events[event_num].ambtime - anim_events[event_num].ambrandom) +
				Q_irand(
					0, anim_events[event_num].ambrandom + anim_events[event_num].ambrandom);
		}
	}
}

static void CG_TriggerAnimSounds(centity_t* cent)
{
	//this also sets the lerp frames, so I suggest you keep calling it regardless of if you want anim sounds.
	int cur_frame = 0;
	float currentFrame = 0;

	assert(cent->localAnimIndex >= 0);

	const int s_file_index = cent->eventAnimIndex;
	// SJE: no event slot (should not happen any more) -> no anim events instead of reading bgAllEvents[-1]
	const qboolean has_events = s_file_index >= 0 && s_file_index < MAX_ANIM_FILES ? qtrue : qfalse;

	if (trap->G2API_GetBoneFrame(cent->ghoul2, "model_root", cg.time, &currentFrame, cgs.game_models, 0))
	{
		// the above may have failed, not sure what to do about it, current frame will be zero in that case
		cur_frame = floor(currentFrame);
	}
	if (has_events && cur_frame != cent->pe.legs.frame)
	{
		CG_PlayerAnimEvents(cent->localAnimIndex, s_file_index, qfalse, cent->pe.legs.frame, cur_frame,
			cent->currentState.number);
	}
	cent->pe.legs.oldFrame = cent->pe.legs.frame;
	cent->pe.legs.frame = cur_frame;

	if (cent->noLumbar)
	{
		//probably a droid or something.
		cent->pe.torso.oldFrame = cent->pe.legs.oldFrame;
		cent->pe.torso.frame = cent->pe.legs.frame;
		return;
	}

	if (trap->G2API_GetBoneFrame(cent->ghoul2, "lower_lumbar", cg.time, &currentFrame, cgs.game_models, 0))
	{
		cur_frame = floor(currentFrame);
	}
	if (has_events && cur_frame != cent->pe.torso.frame)
	{
		CG_PlayerAnimEvents(cent->localAnimIndex, s_file_index, qtrue, cent->pe.torso.frame, cur_frame,
			cent->currentState.number);
	}
	cent->pe.torso.oldFrame = cent->pe.torso.frame;
	cent->pe.torso.frame = cur_frame;
	cent->pe.torso.backlerp = 1.0f - (currentFrame - (float)cur_frame);
	if (has_events)
	{
		CG_PlayerAmbientEvents(cent);
	}
}

/*
===============
CG_SetLerpFrameAnimation
===============
*/
#define GUN_TORSO_BLEND_TIME	250 // msec: blend between a gun's torso poses (CG_SetLerpFrameAnimation)
// SJE 2026-12-02 (as SP): walking with the saber on, the torso going from the walk into the block pose (block pressed)
// blends over SP's saberMoveData[LS_READY].blendTime, and back to the walk (block let go) over SP's 100 ms
// saberBlockingTime hold + its 100 ms blend
#define SABER_WALK_TO_BLOCK_BLEND_TIME	350
#define SABER_BLOCK_TO_WALK_BLEND_TIME	200

// SP PM_RightFootStepFrame: the frame of the first right-foot step event (AEV_FOOTSTEP, right foot) of the legs events of
// the character's animation set within the frames first .. end - 1, or -1
static int CG_RightFootStepFrame(const centity_t* cent, const int first, const int end)
{
	if (cent->eventAnimIndex < 0 || cent->eventAnimIndex >= MAX_ANIM_FILES)
	{
		return -1;
	}
	const animevent_t* events = bgAllEvents[cent->eventAnimIndex].legsAnimEvents;
	int best = -1;
	for (int i = 0; i < MAX_ANIM_EVENTS; i++)
	{
		if (events[i].eventType == AEV_FOOTSTEP && events[i].keyFrame >= first && events[i].keyFrame < end
			&& (events[i].eventData[AED_FOOTSTEP_TYPE] == FOOTSTEP_R || events[i].eventData[AED_FOOTSTEP_TYPE] == FOOTSTEP_HEAVY_R)
			&& (best < 0 || events[i].keyFrame < best))
		{
			best = events[i].keyFrame;
		}
	}
	return best;
}

// SP PM_SideStepReversal: a side step into the side step to the other side (D <-> A) - the hips turn round
static qboolean CG_SideStepReversal(const int old_anim, const int new_anim)
{
	return old_anim >= 0 && BG_StrafeAnim(old_anim) && BG_StrafeAnim(new_anim)
		&& !BG_StrafeLeftAnim(old_anim) != !BG_StrafeLeftAnim(new_anim) ? qtrue : qfalse;
}

static qboolean CG_GaitCycleAnim(const int anim)
{
	return PM_WalkingAnim(anim) || PM_RunningAnim(anim) ? qtrue : qfalse;
}

// (2026-12-22) What was set last on the legs [0] and the upper body [1] of each: taking a ragdoll off
// (G2API_SetRagDoll NULL) clears all of the model's bone anims, and an anim is only set when it changes - the body stood
// in the skeleton's own pose, the T pose, until the next one. One killed by a knockback: his ragdoll began in the snapshot
// he died in, the next one said that the server's physics takes him when his death anim is over (JRP_MARK_WAIT), the
// ragdoll was taken off again and the death anim, which the ragdoll's bones had not taken, never played.
typedef struct
{
	const void* g2; // the model it was set on
	int first, last, flags;
	int time; // cg.time it was set at ...
	float begin; // ... on this frame
	float speed;
} cgBoneAnimSet_t;

static cgBoneAnimSet_t cg_boneAnimSet[MAX_GENTITIES][2];

static void CG_NoteBoneAnim(const centity_t* cent, const int part, const int first, const int last, const int flags,
	const float speed, const float begin)
{
	const int n = cent->currentState.number;
	if (n < 0 || n >= MAX_GENTITIES)
	{
		return;
	}
	cgBoneAnimSet_t* s = &cg_boneAnimSet[n][part];
	s->g2 = cent->ghoul2;
	s->first = first;
	s->last = last;
	s->flags = flags & ~(BONE_ANIM_BLEND | BONE_ANIM_BLEND_RUNNING);
	s->time = cg.time;
	s->begin = begin >= 0.0f ? begin : (float)first;
	s->speed = speed;
}

// a bone without an anim plays what was set last again, from where it would be now. 'was': the frame it stood at with the
// ragdoll (-1: not known), if nothing is known of the anim
static void CG_BoneAnimAgain(centity_t* cent, const char* bone, const int part, const int was)
{
	const int n = cent->currentState.number;
	float frame = 0.0f, speed = 0.0f;
	int first = 0, last = 0, flags = 0;
	if (trap->G2API_GetBoneAnim(cent->ghoul2, bone, cg.time, &frame, &first, &last, &flags, &speed, cgs.game_models, 0))
	{
		return; // (it has one)
	}
	const cgBoneAnimSet_t* s = n >= 0 && n < MAX_GENTITIES ? &cg_boneAnimSet[n][part] : NULL;
	if (!s || s->g2 != cent->ghoul2 || s->first == s->last)
	{
		if (was >= 0)
		{
			trap->G2API_SetBoneAnim(cent->ghoul2, 0, bone, was, was + 1, BONE_ANIM_OVERRIDE_FREEZE, 1.0f, cg.time, (float)was, 0);
		}
		return;
	}
	frame = -1.0f; // (one that plays backwards: from its start)
	if (s->last > s->first && s->speed > 0.0f)
	{
		const float length = (float)(s->last - s->first);
		frame = s->begin - (float)s->first + (float)(cg.time - s->time) / 50.0f * s->speed;
		if (frame < 0.0f)
		{
			frame = 0.0f;
		}
		if (s->flags & BONE_ANIM_OVERRIDE_LOOP)
		{
			frame = fmodf(frame, length);
		}
		else if (frame > length - 1.0f)
		{
			frame = length - 1.0f;
		}
		frame += (float)s->first;
	}
	trap->G2API_SetBoneAnim(cent->ghoul2, 0, bone, s->first, s->last, s->flags, s->speed, cg.time, frame, 0);
}

// takes the client's own ragdoll off a player or NPC: his animation goes on
void CG_RagDollStop(centity_t* cent)
{
	float frame = 0.0f, speed = 0.0f;
	int first = 0, last = 0, flags = 0, was = -1;
	if (!cent->ghoul2)
	{
		return;
	}
	if (trap->G2API_GetBoneAnim(cent->ghoul2, "model_root", cg.time, &frame, &first, &last, &flags, &speed, cgs.game_models, 0)
		&& frame >= 0.0f)
	{
		was = (int)frame;
	}
	trap->G2API_SetRagDoll(cent->ghoul2, NULL); //calling with null parms resets to no ragdoll.
	if (!BG_AnimSetIsHumanoidLike(cent->localAnimIndex))
	{
		return;
	}
	CG_BoneAnimAgain(cent, "model_root", 0, was);
	if (!cent->noLumbar)
	{
		CG_BoneAnimAgain(cent, "lower_lumbar", 1, was);
	}
	CG_BoneAnimAgain(cent, "Motion", cent->noLumbar ? 0 : 1, was);
}

// SP pm_legsBlendEnd / pm_torsoBlendEnd: until when a bone's blend into a new anim runs, per entity (legs = model_root,
// torso = lower_lumbar). Ghoul2 drops a running blend whenever the anim is set again: the same anim is not set again (a
// playback speed change, g_noFootSlide) before this time
static int cg_legsBlendEnd[MAX_GENTITIES];
static int cg_torsoBlendEnd[MAX_GENTITIES];

static void CG_SetLerpFrameAnimation(centity_t* cent, clientInfo_t* ci, lerpFrame_t* lf, const int new_animation,
	const float anim_speed_mult, const qboolean torso_only, const qboolean flip_state)
{
	float animSpeed = 0.0f;
	int flags = BONE_ANIM_OVERRIDE_FREEZE;
	const float old_speed = lf->animationSpeed;

	const qboolean is_holding_block_button = ((cent->currentState.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0) ? qtrue : qfalse;
	const qboolean is_holding_block_button_and_attack = ((cent->currentState.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK) != 0) ? qtrue : qfalse;

	if (!BG_AnimSetIsHumanoid(cent->localAnimIndex))
	{
		//rockettroopers can't have broken arms, nor can anything else but humanoids
		ci->brokenLimbs = cent->currentState.brokenLimbs;
	}

	const int old_anim = lf->animationNumber;

	if (new_animation < 0 || new_animation >= MAX_TOTALANIMATIONS)
	{
		// (2026-12-22) this dropped every client out of the game: he keeps his anim, or stands if he has none yet
		if (lf->animation || new_animation == BOTH_STAND1)
		{
			return;
		}
		CG_SetLerpFrameAnimation(cent, ci, lf, BOTH_STAND1, anim_speed_mult, torso_only, flip_state);
		return;
	}

	lf->animationNumber = new_animation;

	animation_t* anim = &bgAllAnims[cent->localAnimIndex].anims[new_animation];

	if (anim->numFrames <= 0 && cent->localAnimIndex <= 1)
	{
		// (DH 2026-12-10) a humanoid set without frames for this anim (a cutscene's BOTH_CIN_* on a model that lacks it)
		// played frame 0 of the skeleton, the T pose: the anim it plays goes on, or it stands
		if (lf->animation && lf->animation->numFrames > 0)
		{
			anim = lf->animation;
		}
		else if (bgAllAnims[cent->localAnimIndex].anims[BOTH_STAND1].numFrames > 0)
		{
			anim = &bgAllAnims[cent->localAnimIndex].anims[BOTH_STAND1];
		}
	}

	const animation_t* old_animation = lf->animation; // (the gait change below needs the old cycle's frames)
	lf->animation = anim;
	lf->animationTime = lf->frameTime + abs(anim->frameLerp);

	if (cent->localAnimIndex > 1 &&
		anim->firstFrame == 0 &&
		anim->numFrames == 0)
	{
		//We'll allow this for non-humanoids.
		return;
	}

	if (cg_debugAnim.integer && (cg_debugAnim.integer < 0 || cg_debugAnim.integer == cent->currentState.clientNum))
	{
		if (lf == &cent->pe.legs)
		{
			trap->Print("%d: %d LEGS Anim: %i, '%s'\n", cg.time, cent->currentState.clientNum, new_animation,
				GetStringForID(animTable, new_animation));
		}
		else
		{
			trap->Print("%d: %d TORSO Anim: %i, '%s'\n", cg.time, cent->currentState.clientNum, new_animation,
				GetStringForID(animTable, new_animation));
		}
	}

	// SP PM_SetAnimFinal: a walk / run loop that is set again goes on. MP's restart flag (flip) on it is no wish to start
	// the loop again: the server raises it when an anim went to another one and back within one server frame
	// (BG_StartTorsoAnim / BG_StartLegsAnim) - the in-air pose for one move over a step or a bump, a stop against a wall.
	// The upper body started the run again from its first frame while the legs went on, up to half a step beside them
	// until the next new speed, where the legs jumped to its frame (DH 2026-12-08)
	const qboolean gait_goes_on = new_animation == old_anim && old_animation && anim->loopFrames != -1
		&& CG_GaitCycleAnim(new_animation) ? qtrue : qfalse;

	const int blend_ent = cent->currentState.number;
	if (cent->ghoul2 && new_animation == old_anim && (flip_state == lf->lastFlip || gait_goes_on) && blend_ent >= 0 && blend_ent < MAX_GENTITIES
		&& cg.time < (torso_only ? cg_torsoBlendEnd[blend_ent] : cg_legsBlendEnd[blend_ent]))
	{// SP PM_SetAnimFinal: the same anim (a new playback speed) is not set again while the blend into it runs - Ghoul2
	 // would drop the blend and the pose would jump into the new anim. It is set once the blend is over
		return;
	}

	if (cent->ghoul2)
	{
		int blendTime = 100;
		qboolean resume_frame = qfalse;
		// (a float: an anim set again at a new speed goes on from the exact frame it is at; cut to a whole frame it
		// stepped back by up to a frame at every new walk / run speed)
		float begin_frame = -1.0f;
		float gait_frame = -1.0f; // SP: the frame a new walk / run cycle starts on (the same point of the step)
		int first_frame = 0;
		int last_frame = 0;
#if 0 //disabled for now
		float unused;
#endif

		animSpeed = 50.0f / anim->frameLerp;
		if (lf->animation->loopFrames != -1)
		{
			flags = BONE_ANIM_OVERRIDE_LOOP;
		}

		if (animSpeed < 0)
		{
			last_frame = anim->firstFrame;
			// SJE: its own last frame. firstFrame + numFrames is the frame after it, past the end of the GLA when the anim is the
			// skeleton's last one (gonk's BOTH_RUNBACK1, frames 2-40 of 41: Debug assert in G2_Get_Bone_Anim, a bad frame in Release)
			first_frame = anim->numFrames > 0 ? anim->firstFrame + anim->numFrames - 1 : anim->firstFrame;
		}
		else
		{
			first_frame = anim->firstFrame;
			last_frame = anim->firstFrame + anim->numFrames;
		}

		if (cg_animBlend.integer)
		{
			flags |= BONE_ANIM_BLEND;
		}

		// kjk Q-0009: a death now blends in from the pose it started from (it snapped); only leaving a death
		// (a respawn) still snaps.
		if (old_anim != -1 &&
			BG_InDeathAnim(old_anim))
		{
			flags &= ~BONE_ANIM_BLEND;
		}

		// modern ledge grab: the pull up's last frame is drawn where the next stand pose is (CG_LedgeClimbOffset), a
		// blend from it would slide the body back over the ledge
		// (a climb of the two sets ends on its origin, crouched or standing: that one blends)
		if (g_ledgeGrabModern.integer && old_anim >= 0 && BG_LedgePullAnim(old_anim) && !BG_LedgeSetClimbAnim(old_anim)
			&& !BG_LedgePullAnim(new_animation))
		{
			flags &= ~BONE_ANIM_BLEND;
		}
		// the two ledge sets: longer blends where 100 msec show a jump (the old grab's end to the WALL hang pose, the
		// FREE set's clips, out of a climb)
		if (flags & BONE_ANIM_BLEND && old_anim >= 0 && BG_LedgeSetBlend(old_anim, new_animation) > blendTime)
		{
			blendTime = BG_LedgeSetBlend(old_anim, new_animation);
		}

		if (flags & BONE_ANIM_BLEND)
		{
			if (PM_FlippingAnim(new_animation))
			{
				blendTime = 200;
			}
			else if (old_anim != -1 &&
				PM_FlippingAnim(old_anim))
			{
				blendTime = 200;
			}
		}

		// (Jace 2026-11-04) a gun's torso poses (fire, aim, ready, idle) blend over GUN_TORSO_BLEND_TIME msec instead of
		// 100: going from one to the next snapped. Not a restart of the same anim (each shot's recoil stays sharp).
		if (flags & BONE_ANIM_BLEND && torso_only && old_anim != -1 && new_animation != old_anim
			&& cent->currentState.weapon > WP_SABER && cent->currentState.weapon != WP_EMPLACED_GUN
			&& cent->currentState.weapon != WP_TURRET && cent->currentState.NPC_class != CLASS_VEHICLE
			&& !BG_InDeathAnim(new_animation) && !PM_FlippingAnim(new_animation) && !PM_FlippingAnim(old_anim)
			// (not a torso taking the walk / run the legs play: it blends as the legs do, as in SP - with its own longer
			// blend its speed followed the move 150 ms after the legs', and it was behind them from the first step)
			&& !(new_animation == cent->currentState.legsAnim && CG_GaitCycleAnim(new_animation)))
		{
			blendTime = GUN_TORSO_BLEND_TIME;
		}

		if (!PM_WalkingOrRunningAnim(cent->currentState.legsAnim) && !PM_InKataAnim(cent->currentState.torsoAnim))
		{
			//make smooth animations
			if ((is_holding_block_button_and_attack || is_holding_block_button) && cent->currentState.saberMove == LS_READY)
			{
				blendTime *= 1.8f;
			}
		}

		// SP 4cfc168 (DH 2026-11-27): from one walk / run cycle into another (forward, backward, sideways, walk, run) the legs
		// and the upper body blend over cg_gaitBlend ms instead of 100, from a side step into the one to the other side
		// over cg_gaitBlendSide (the hips turn round), and the legs' new cycle starts at the same point of the step: as
		// far after its right-foot step as the old one was after its own (cg_gaitFootMatch; by share the feet jumped)
		if (flags & BONE_ANIM_BLEND && old_anim >= 0 && old_anim < MAX_ANIMATIONS && new_animation != old_anim
			&& CG_GaitCycleAnim(new_animation) && CG_GaitCycleAnim(old_anim) && lf->animation->loopFrames != -1)
		{
			if (cg_gaitBlend.integer > blendTime)
			{
				blendTime = cg_gaitBlend.integer;
			}
			if (cg_gaitBlendSide.integer > blendTime && CG_SideStepReversal(old_anim, new_animation))
			{
				blendTime = cg_gaitBlendSide.integer;
			}
			if (!torso_only && old_animation && old_animation->numFrames > 1 && anim->numFrames > 1 && animSpeed > 0.0f
				&& old_animation->frameLerp > 0)
			{
				const int body_start = old_animation->firstFrame, body_end = old_animation->firstFrame + old_animation->numFrames;
				const int anim_start = anim->firstFrame, anim_end = anim->firstFrame + anim->numFrames;
				float body_current = 0.0f;
				trap->G2API_GetBoneFrame(cent->ghoul2, "model_root", cg.time, &body_current, NULL, 0);
				float cycle = (body_current - (float)body_start) / (float)(body_end - body_start);
				if (cycle < 0.0f || cycle >= 1.0f)
				{
					cycle = 0.0f;
				}
				else if (cg_gaitFootMatch.integer)
				{
					const int old_step = CG_RightFootStepFrame(cent, body_start, body_end);
					const int new_step = CG_RightFootStepFrame(cent, anim_start, anim_end);
					if (old_step >= 0 && new_step >= 0)
					{
						cycle = (body_current - (float)old_step) / (float)(body_end - body_start)
							+ (float)(new_step - anim_start) / (float)(anim_end - anim_start);
						cycle -= floorf(cycle);
					}
				}
				gait_frame = (float)anim_start + cycle * (float)(anim_end - anim_start);
				if (gait_frame >= (float)anim_end)
				{
					gait_frame = (float)anim_start;
				}
			}
			// SP addc17c / fe07e86: ... and the cycle it comes from keeps running during the blend (Ghoul2 held it on one
			// frame: the legs mixed a frozen pose into the moving one) - cg_gaitBlendRunning
			if (cg_gaitBlendRunning.integer)
			{
				flags |= BONE_ANIM_BLEND_RUNNING;
			}
		}

		animSpeed *= anim_speed_mult;

		// dying in water: the death anim plays 25% slower, then the body ragdolls and floats (DH 2026-10-25)
		if (BG_InDeathAnim(new_animation) && (CG_PointContents(cent->lerpOrigin, -1) & CONTENTS_WATER))
		{
			animSpeed *= 0.75f;
		}

		PM_SaberStartTransAnim(cent->currentState.number, cent->currentState.fireflag, cent->currentState.weapon, new_animation, &animSpeed, cent->currentState.userInt3);

		if (torso_only)
		{
			if ((lf->animationTorsoSpeed != anim_speed_mult && new_animation == old_anim &&
				flip_state == lf->lastFlip) || gait_goes_on)
			{
				//same animation, but changing speed, so we will want to resume off the frame we're on.
				resume_frame = qtrue;
			}
			lf->animationTorsoSpeed = anim_speed_mult;
			//make smooth animations
			if ((is_holding_block_button_and_attack || is_holding_block_button) && cent->currentState.saberMove == LS_READY)
			{
				blendTime *= 1.8f;
			}
			// SJE 2026-12-02: the saber walk <-> block pose, as SP (SABER_WALK_TO_BLOCK_BLEND_TIME)
			if (flags & BONE_ANIM_BLEND && old_anim != -1 && new_animation != old_anim
				&& cent->currentState.weapon == WP_SABER && cent->currentState.saberMove == LS_READY
				&& PM_WalkingAnim(cent->currentState.legsAnim))
			{
				if (PM_WalkingAnim(old_anim) && !PM_WalkingAnim(new_animation))
				{
					blendTime = SABER_WALK_TO_BLOCK_BLEND_TIME;
				}
				else if (!PM_WalkingAnim(old_anim) && PM_WalkingAnim(new_animation))
				{
					blendTime = SABER_BLOCK_TO_WALK_BLEND_TIME;
				}
			}
		}
		else
		{
			if ((lf->animationSpeed != anim_speed_mult && new_animation == old_anim &&
				flip_state == lf->lastFlip) || gait_goes_on)
			{
				//same animation, but changing speed, so we will want to resume off the frame we're on.
				resume_frame = qtrue;
			}
			lf->animationSpeed = anim_speed_mult;
		}

		// SP PM_SetAnimFinal: the same anim set again at a new playback speed (resume_frame, the walk / run speed follows
		// the move) goes on from the frame it is at without a blend - with one, every speed change started a new 100 ms
		// blend, and a walk / run change right after it kept that blend's frozen source instead of its own
		if (resume_frame)
		{
			flags &= ~(BONE_ANIM_BLEND | BONE_ANIM_BLEND_RUNNING);
		}

		//vehicles may have torso etc but we only want to animate the root bone
		if (cent->currentState.NPC_class == CLASS_VEHICLE)
		{
			trap->G2API_SetBoneAnim(cent->ghoul2, 0, "model_root", first_frame, last_frame, flags, animSpeed, cg.time,
				begin_frame, blendTime);
			return;
		}

		if (torso_only && cent->noLumbar)
		{
			// DH 2026-10-26: a whole-body creature / droid player (wampa, rancor...): only the legs anim moves its bones;
			// a torso anim on model_root bent the wampa double
			// 2026-12-08: an NPC of that kind as well, as on the server (G_UpdateClientAnims gives a torso anim to the
			// lumbar bone only) and in SP. Its torso anim had gone onto model_root over the legs anim: a sand creature
			// that attacked (legs) showed the surfacing its torso was still in and stayed under the sand, while the
			// server, with the attack, lifted its victim into the air (the team, 2026-12-08)
			cent->pe.torso.frame = first_frame;
			if (ci)
			{
				ci->torsoAnim = new_animation;
			}
		}
		else if (torso_only && !cent->noLumbar)
		{
			//rww - The guesswork based on the lerp frame figures is usually BS, so I've resorted to a call to get the frame of the bone directly.
			float gb_ac_frame = 0;
			if (resume_frame)
			{
				//we already checked, and this is the same anim, same flip state, but different speed, so we want to resume with the new speed off of the same frame.
				trap->G2API_GetBoneFrame(cent->ghoul2, "lower_lumbar", cg.time, &gb_ac_frame, NULL, 0);
				begin_frame = gb_ac_frame;
			}

			//even if resuming, also be sure to check if we are running the same frame on the legs. If so, we want to use their frame no matter what.
			trap->G2API_GetBoneFrame(cent->ghoul2, "model_root", cg.time, &gb_ac_frame, NULL, 0);

			if (cent->currentState.torsoAnim == cent->currentState.legsAnim && gb_ac_frame >= anim->firstFrame &&
				gb_ac_frame <= anim->firstFrame + anim->numFrames)
			{
				//if the legs are already running this anim, pick up on the exact same frame to avoid the "wobbly spine" problem.
				begin_frame = gb_ac_frame;
			}

			if (first_frame > last_frame || (ci->torsoAnim == new_animation && !resume_frame))
			{
				//don't resume on backwards playing animations.. I guess.
				//a speed change on the same anim (no foot slide scaling) must resume, or the torso - and the legs,
				//which pick up the torso's frame - restart at frame 0 every time the speed steps while speeding up
				begin_frame = -1;
			}

			// a resumed frame (read off the lumbar bone) can belong to the model's previous animation set - e.g. a bot whose own
			// model (JK2 skeleton, fewer frames) was just loaded: only resume inside this anim's frames, as the legs do
			// (Debug assert in G2_Set_Bone_Anim, a bad frame in Release) (2026-10-13)
			if (begin_frame != -1 && (begin_frame < first_frame || begin_frame > last_frame))
			{
				begin_frame = -1;
			}

			trap->G2API_SetBoneAnim(cent->ghoul2, 0, "lower_lumbar", first_frame, last_frame, flags, animSpeed,
				cg.time,
				begin_frame, blendTime);
			CG_NoteBoneAnim(cent, 1, first_frame, last_frame, flags, animSpeed, begin_frame);
			if (!resume_frame && flags & BONE_ANIM_BLEND && blend_ent >= 0 && blend_ent < MAX_GENTITIES)
			{
				cg_torsoBlendEnd[blend_ent] = cg.time + blendTime;
			}

			// Update the torso frame with the new animation
			cent->pe.torso.frame = first_frame;

			if (ci)
			{
				ci->torsoAnim = new_animation;
			}
		}
		else
		{
			if (resume_frame)
			{
				//we already checked, and this is the same anim, same flip state, but different speed, so we want to resume with the new speed off of the same frame.
				float gb_ac_frame = 0;
				trap->G2API_GetBoneFrame(cent->ghoul2, "model_root", cg.time, &gb_ac_frame, NULL, 0);
				begin_frame = gb_ac_frame;
			}

			if (begin_frame < first_frame || begin_frame > last_frame)
			{
				//out of range, don't use it then.
				begin_frame = -1;
			}

			// (not on a model without that bone, 2026-12-08: the frame read stayed 0, and an anim that starts at frame 0 -
			// the mark1 droid's walk - began again at every new walk speed: it slid along in its first frame; the team)
			if (!cent->noLumbar && cent->currentState.torsoAnim == cent->currentState.legsAnim &&
				(ci->legsAnim != new_animation || old_speed != animSpeed))
			{
				//alright, we are starting an anim on the legs, and that same anim is already playing on the toro, so pick up the frame.
				float gb_ac_frame = 0;
				const float old_begin_frame = begin_frame;

				trap->G2API_GetBoneFrame(cent->ghoul2, "lower_lumbar", cg.time, &gb_ac_frame, NULL, 0);
				begin_frame = gb_ac_frame;
				if (begin_frame < first_frame || begin_frame > last_frame)
				{
					//out of range, don't use it then.
					begin_frame = old_begin_frame;
				}
			}

			if (gait_frame >= (float)first_frame && gait_frame < (float)last_frame)
			{// SP: the new walk / run cycle starts at the same point of the step (above)
				begin_frame = gait_frame;
			}
			trap->G2API_SetBoneAnim(cent->ghoul2, 0, "model_root", first_frame, last_frame, flags, animSpeed, cg.time,
				begin_frame, blendTime);
			CG_NoteBoneAnim(cent, 0, first_frame, last_frame, flags, animSpeed, begin_frame);
			if (!resume_frame && flags & BONE_ANIM_BLEND && blend_ent >= 0 && blend_ent < MAX_GENTITIES)
			{
				cg_legsBlendEnd[blend_ent] = cg.time + blendTime;
			}

			if (ci)
			{
				ci->legsAnim = new_animation;
			}
		}

		if (BG_AnimSetIsHumanoidLike(cent->localAnimIndex) && cent->currentState.torsoAnim == new_animation && !cent->noLumbar)
		{
			//make sure we're humanoid before we access the motion bone
			trap->G2API_SetBoneAnim(cent->ghoul2, 0, "Motion", first_frame, last_frame, flags, animSpeed, cg.time,
				begin_frame, blendTime);
		}

#if 0 //disabled for now
		if (BG_AnimSetIsHumanoidLike(cent->localAnimIndex) && cent->currentState.brokenLimbs &&
			(cent->currentState.brokenLimbs & (1 << BROKENLIMB_LARM)))
		{ //broken left arm
			char* brokenBone = "lhumerus";
			animation_t* armAnim;
			int armFirstFrame;
			int armLastFrame;
			int armFlags = 0;
			float armAnimSpeed;

			armAnim = &bgAllAnims[cent->localAnimIndex].anims[BOTH_DEAD21];
			ci->brokenLimbs = cent->currentState.brokenLimbs;

			armFirstFrame = armAnim->firstFrame;
			armLastFrame = armAnim->firstFrame + armAnim->numFrames;
			armAnimSpeed = 50.0f / armAnim->frameLerp;
			armFlags = BONE_ANIM_OVERRIDE_LOOP;

			if (cg_animBlend.integer)
			{
				armFlags |= BONE_ANIM_BLEND;
			}

			trap->G2API_SetBoneAnim(cent->ghoul2, 0, brokenBone, armFirstFrame, armLastFrame, armFlags, armAnimSpeed, cg.time, -1, blendTime);
		}
		else if (BG_AnimSetIsHumanoidLike(cent->localAnimIndex) && cent->currentState.brokenLimbs &&
			(cent->currentState.brokenLimbs & (1 << BROKENLIMB_RARM)))
		{ //broken right arm
			char* brokenBone = "rhumerus";
			char* supportBone = "lhumerus";

			ci->brokenLimbs = cent->currentState.brokenLimbs;

			//Only put the arm in a broken pose if the anim is such that we
			//want to allow it.
			if ((//cent->currentState.weapon == WP_MELEE ||
				cent->currentState.weapon != WP_SABER ||
				PM_SaberStanceAnim(newAnimation) ||
				PM_RunningAnim(newAnimation)) &&
				cent->currentState.torsoAnim == newAnimation &&
				(!ci->saber[1].model[0] || cent->currentState.weapon != WP_SABER))
			{
				int armFirstFrame;
				int armLastFrame;
				int armFlags = 0;
				float armAnimSpeed;
				animation_t* armAnim;

				if (cent->currentState.weapon == WP_MELEE || cent->currentState.weapon == WP_SABER)
				{ //don't affect this arm if holding a gun, just make the other arm support it
					armAnim = &bgAllAnims[cent->localAnimIndex].anims[BOTH_ATTACK2];

					//armFirstFrame = armAnim->firstFrame;
					armFirstFrame = armAnim->firstFrame + armAnim->numFrames;
					armLastFrame = armAnim->firstFrame + armAnim->numFrames;
					armAnimSpeed = 50.0f / armAnim->frameLerp;
					armFlags = BONE_ANIM_OVERRIDE_LOOP;

					//No blend on the broken arm

					trap->G2API_SetBoneAnim(cent->ghoul2, 0, brokenBone, armFirstFrame, armLastFrame, armFlags, armAnimSpeed, cg.time, -1, 0);
				}
				else
				{ //we want to keep the broken bone updated for some cases
					trap->G2API_SetBoneAnim(cent->ghoul2, 0, brokenBone, firstFrame, lastFrame, flags, animSpeed, cg.time, beginFrame, blendTime);
				}

				if (newAnimation != BOTH_MELEE1 &&
					newAnimation != BOTH_MELEE2 &&
					newAnimation != BOTH_MELEE3 &&
					newAnimation != BOTH_MELEE4 &&
					newAnimation != BOTH_MELEE5 &&
					newAnimation != BOTH_MELEE6 &&
					newAnimation != BOTH_MELEE_L &&
					newAnimation != BOTH_MELEE_R &&
					newAnimation != BOTH_MELEEUP &&
					newAnimation != BOTH_WOOKIE_SLAP &&
					((newAnimation == TORSO_WEAPONREADY2 || newAnimation == TORSO_WEAPONREADY2_CLO || newAnimation == TORSO_WEAPONREADY2_JANGO) || (newAnimation == BOTH_ATTACK2 || newAnimation == BOTH_ATTACK2_CLO || newAnimation == BOTH_ATTACK2_JANGO) || cent->currentState.weapon < WP_BRYAR_PISTOL))
				{
					//Now set the left arm to "support" the right one
					armAnim = &bgAllAnims[cent->localAnimIndex].anims[BOTH_STAND2];
					armFirstFrame = armAnim->firstFrame;
					armLastFrame = armAnim->firstFrame + armAnim->numFrames;
					armAnimSpeed = 50.0f / armAnim->frameLerp;
					armFlags = BONE_ANIM_OVERRIDE_LOOP;

					if (cg_animBlend.integer)
					{
						armFlags |= BONE_ANIM_BLEND;
					}

					trap->G2API_SetBoneAnim(cent->ghoul2, 0, supportBone, armFirstFrame, armLastFrame, armFlags, armAnimSpeed, cg.time, -1, 150);
				}
				else
				{ //we want to keep the support bone updated for some cases
					trap->G2API_SetBoneAnim(cent->ghoul2, 0, supportBone, firstFrame, lastFrame, flags, animSpeed, cg.time, beginFrame, blendTime);
				}
			}
			else if (cent->currentState.torsoAnim == newAnimation)
			{ //otherwise, keep it set to the same as the torso
				trap->G2API_SetBoneAnim(cent->ghoul2, 0, brokenBone, firstFrame, lastFrame, flags, animSpeed, cg.time, beginFrame, blendTime);
				trap->G2API_SetBoneAnim(cent->ghoul2, 0, supportBone, firstFrame, lastFrame, flags, animSpeed, cg.time, beginFrame, blendTime);
			}
		}
		else if (ci && !cent->saberBlasterArmState // not the SS_BLASTER gun arm (item 404)
			&& (ci->brokenLimbs ||
				trap->G2API_GetBoneFrame(cent->ghoul2, "lhumerus", cg.time, &unused, cgs.game_models, 0) ||
				trap->G2API_GetBoneFrame(cent->ghoul2, "rhumerus", cg.time, &unused, cgs.game_models, 0)))
			//rwwFIXMEFIXME: brokenLimbs gets stomped sometimes, but it shouldn't.
		{ //remove the bone now so it can be set again
			char* brokenBone = NULL;
			int broken = 0;

			//Warning: Don't remove bones that you've added as bolts unless you want to invalidate your bolt index
			//(well, in theory, I haven't actually run into the problem)
			if (ci->brokenLimbs & (1 << BROKENLIMB_LARM))
			{
				brokenBone = "lhumerus";
				broken |= (1 << BROKENLIMB_LARM);
			}
			else if (ci->brokenLimbs & (1 << BROKENLIMB_RARM))
			{ //can only have one arm broken at once.
				brokenBone = "rhumerus";
				broken |= (1 << BROKENLIMB_RARM);

				//want to remove the support bone too then
				trap->G2API_SetBoneAnim(cent->ghoul2, 0, "lhumerus", 0, 1, 0, 0, cg.time, -1, 0);
				if (!trap->G2API_RemoveBone(cent->ghoul2, "lhumerus", 0))
				{
					assert(0);
					Com_Printf("WARNING: Failed to remove lhumerus\n");
				}
			}

			if (!brokenBone)
			{
				trap->G2API_SetBoneAnim(cent->ghoul2, 0, "lhumerus", 0, 1, 0, 0, cg.time, -1, 0);
				trap->G2API_SetBoneAnim(cent->ghoul2, 0, "rhumerus", 0, 1, 0, 0, cg.time, -1, 0);
				trap->G2API_RemoveBone(cent->ghoul2, "lhumerus", 0);
				trap->G2API_RemoveBone(cent->ghoul2, "rhumerus", 0);
				ci->brokenLimbs = 0;
			}
			else
			{
				//Set the flags and stuff to 0, so that the remove will succeed
				trap->G2API_SetBoneAnim(cent->ghoul2, 0, brokenBone, 0, 1, 0, 0, cg.time, -1, 0);

				//Now remove it
				if (!trap->G2API_RemoveBone(cent->ghoul2, brokenBone, 0))
				{
					assert(0);
					Com_Printf("WARNING: Failed to remove %s\n", brokenBone);
				}
				ci->brokenLimbs &= ~broken;
			}
		}
#endif
	}
}

/*
===============
CG_FirstAnimFrame

Returns true if the lerpframe is on its first frame of animation.
Otherwise false.

This is used to scale an animation into higher-speed without restarting
the animation before it completes at normal speed, in the case of a looping
animation (such as the leg running anim).
===============
*/
static qboolean CG_FirstAnimFrame(const lerpFrame_t* lf, const qboolean torso_only, const float speed_scale)
{
	if (torso_only)
	{
		if (lf->animationTorsoSpeed == speed_scale)
		{
			return qfalse;
		}
	}
	else
	{
		if (lf->animationSpeed == speed_scale)
		{
			return qfalse;
		}
	}

	return qtrue;
}

/*
===============
CG_RunLerpFrame

Sets cg.snap, cg.oldFrame, and cg.backlerp
cg.time should be between oldFrameTime and frameTime after exit
===============
*/
static void CG_RunLerpFrame(centity_t* cent, clientInfo_t* ci, lerpFrame_t* lf, const qboolean flip_state,
	const int new_animation,
	const float speed_scale, const qboolean torso_only)
{
	// debugging tool to get no animations
	if (cg_animSpeed.integer == 0)
	{
		lf->oldFrame = lf->frame = lf->backlerp = 0;
		return;
	}

	// see if the animation sequence is switching
	if (cent->currentState.forceFrame)
	{
		if (lf->lastForcedFrame != cent->currentState.forceFrame)
		{
			const int flags = BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND;
			const float animSpeed = 1.0f;
			trap->G2API_SetBoneAnim(cent->ghoul2, 0, "lower_lumbar", cent->currentState.forceFrame,
				cent->currentState.forceFrame + 1, flags, animSpeed, cg.time, -1, 150);
			trap->G2API_SetBoneAnim(cent->ghoul2, 0, "model_root", cent->currentState.forceFrame,
				cent->currentState.forceFrame + 1, flags, animSpeed, cg.time, -1, 150);
			trap->G2API_SetBoneAnim(cent->ghoul2, 0, "Motion", cent->currentState.forceFrame,
				cent->currentState.forceFrame + 1, flags, animSpeed, cg.time, -1, 150);
		}

		lf->lastForcedFrame = cent->currentState.forceFrame;

		lf->animationNumber = 0;
	}
	else
	{
		lf->lastForcedFrame = -1;

		if (new_animation != lf->animationNumber || cent->currentState.brokenLimbs != ci->brokenLimbs || lf->lastFlip !=
			flip_state || !lf->animation || CG_FirstAnimFrame(lf, torso_only, speed_scale))
		{
			CG_SetLerpFrameAnimation(cent, ci, lf, new_animation, speed_scale, torso_only, flip_state);
		}
	}

	lf->lastFlip = flip_state;

	if (lf->frameTime > cg.time + 200)
	{
		lf->frameTime = cg.time;
	}

	if (lf->oldFrameTime > cg.time)
	{
		lf->oldFrameTime = cg.time;
	}

	if (lf->frameTime)
	{
		// calculate current lerp value
		if (lf->frameTime == lf->oldFrameTime)
			lf->backlerp = 0.0f;
		else
			lf->backlerp = 1.0f - (float)(cg.time - lf->oldFrameTime) / (lf->frameTime - lf->oldFrameTime);
	}
}

/*
===============
CG_ClearLerpFrame
===============
*/
static void CG_ClearLerpFrame(centity_t* cent, clientInfo_t* ci, lerpFrame_t* lf, const int animation_number,
	const qboolean torso_only)
{
	lf->frameTime = lf->oldFrameTime = cg.time;
	CG_SetLerpFrameAnimation(cent, ci, lf, animation_number, 1, torso_only, qfalse);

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

// the speed of every other figure in its last two snapshots ([0] the current one, [1] the one before), CG_FootSlideSpeed
static float cg_snapSpeed[MAX_GENTITIES][2];
static int cg_snapSpeedTime[MAX_GENTITIES];

// The speed a walk / run animation plays at (CG_NoFootSlideScale): the own predicted move, the snapshot's for the others.
// A change from one walk / run cycle into another blends with the playback speed it starts with: the speed is not set
// again while the blend runs (CG_SetLerpFrameAnimation; 400 ms at a side-step reversal). The player's own client starts
// it at the speed of the move whose keys changed the anim - the speed he had. The snapshot that brings the new anim to the
// other clients has the speed of the moves after it, up to a snapshot later: at a side-step reversal near 0, and their
// legs stood still through the whole blend while his own stepped on. So for the others such a change starts at the speed
// of the snapshot before it (the move the keys changed in came after that one). lf: the legs or torso about to get anim.
static float CG_FootSlideSpeed(const centity_t* cent, const lerpFrame_t* lf, const int anim)
{
	const int n = cent->currentState.number;
	const float* velocity = cent->currentState.pos.trDelta;
	float speed;

	if (n == cg.predictedPlayerState.clientNum && !cg.demoPlayback)
	{
		velocity = cg.predictedPlayerState.velocity;
		return sqrtf(velocity[0] * velocity[0] + velocity[1] * velocity[1]);
	}
	speed = sqrtf(velocity[0] * velocity[0] + velocity[1] * velocity[1]);
	if (n < 0 || n >= MAX_GENTITIES || !cg.snap)
	{
		return speed;
	}
	if (cg_snapSpeedTime[n] != cg.snap->serverTime)
	{
		cg_snapSpeed[n][1] = cg_snapSpeedTime[n] ? cg_snapSpeed[n][0] : speed;
		cg_snapSpeed[n][0] = speed;
		cg_snapSpeedTime[n] = cg.snap->serverTime;
	}
	if (lf && lf->animation && anim != lf->animationNumber && lf->animationNumber >= 0 && lf->animationNumber < MAX_ANIMATIONS
		&& CG_GaitCycleAnim(anim) && CG_GaitCycleAnim(lf->animationNumber))
	{
		return cg_snapSpeed[n][1];
	}
	return speed;
}

// SP g_noFootSlide (code/game/bg_panimate.cpp PM_SetAnimFinal): a walk / run animation plays at the speed the
// character really moves, so the feet don't slide over the floor (SP: on by default). 1.0 for other anims.
static float CG_NoFootSlideScale(const centity_t* cent, const lerpFrame_t* lf, const int anim)
{
	const qboolean crouchWalk = anim == BOTH_CROUCH1WALK || anim == BOTH_CROUCH1WALKBACK ? qtrue : qfalse;
	const int npcClass = cent->currentState.NPC_class;
	const int saberStyle = cent->currentState.fireflag; // MP keeps the saber style here
	const float speed = CG_FootSlideSpeed(cent, lf, anim);
	float moveSpeedOfAnim = 0.0f;
	float scale = 0.0f;

	if (!crouchWalk && !PM_WalkingAnim(anim) && !PM_RunningAnim(anim))
	{
		return 1.0f;
	}
	if (npcClass == CLASS_HOWLER || npcClass == CLASS_WAMPA || npcClass == CLASS_GONK || npcClass == CLASS_MOUSE ||
		npcClass == CLASS_PROBE || npcClass == CLASS_PROTOCOL || npcClass == CLASS_R2D2 || npcClass == CLASS_R5D2 ||
		npcClass == CLASS_SEEKER)
	{
		return 1.0f;
	}
	if (npcClass == CLASS_MARK2 && (anim == BOTH_RUN1START || anim == BOTH_RUN1STOP))
	{// its kneeling down and getting up use the run start / stop slots: no run, it stands while they play (as SP)
		return 1.0f;
	}

	if (crouchWalk)
	{
		moveSpeedOfAnim = 75.0f;
	}
	else if (npcClass == CLASS_HAZARD_TROOPER)
	{
		moveSpeedOfAnim = 50.0f;
	}
	else if (npcClass == CLASS_RANCOR)
	{
		moveSpeedOfAnim = 173.0f;
	}
	else if (PM_WalkingAnim(anim))
	{
		moveSpeedOfAnim = saberStyle == SS_DUAL || saberStyle == SS_STAFF ? 100.0f : 50.0f;
	}
	else
	{
		moveSpeedOfAnim = saberStyle == SS_STAFF ? 250.0f : 150.0f;
	}

	// SP: playback = (50 / frameLerp) * speed / moveSpeedOfAnim, and that WHOLE playback speed is kept between
	// 0.01 and 1.5 (1.5 = 30 frames a second), so a 45 fps sprint anim plays slower than its file rate. The anim
	// code here multiplies the anim's own 50 / frameLerp by the value returned, so return playback / base.
	{
		const animation_t* anims = CG_EntAnims(cent);
		const float frameLerp = anims ? fabsf((float)anims[anim].frameLerp) : 50.0f;
		const float base = 50.0f / (frameLerp > 0.0f ? frameLerp : 50.0f);
		// force speed: SP runs the world slower (the player's anims faster by 1 / timescale), MP the player 1.7x
		const float maxPlayback = cent->currentState.forcePowersActive & 1 << FP_SPEED ? 1.5f * 1.7f : 1.5f;
		float playback = base * speed / moveSpeedOfAnim;

		if (playback < 0.01f)
		{
			playback = 0.01f;
		}
		if (playback > maxPlayback)
		{
			playback = maxPlayback;
		}
		// in steps of 0.05: a new speed makes the animation code resume the anim at the new speed
		playback = floorf(playback * 20.0f + 0.5f) / 20.0f;
		if (playback < 0.01f)
		{
			playback = 0.01f;
		}
		scale = playback / base;
	}
	return scale;
}

/*
===============
CG_PlayerAnimation
===============
*/
static void CG_PlayerAnimation(centity_t* cent, int* legs_old, int* legs, float* legs_back_lerp, int* torso_old,
	int* torso,
	float* torso_back_lerp)
{
	clientInfo_t* ci = NULL;
	float speed_scale = 0.0f;

	const int clientNum = cent->currentState.clientNum;

	if (cg_noPlayerAnims.integer)
	{
		*legs_old = *legs = *torso_old = *torso = 0;
		return;
	}

	// walk / run anims at the speed the character moves (SP g_noFootSlide), everything else at standard speed
	speed_scale = CG_NoFootSlideScale(cent, &cent->pe.legs, cent->currentState.legsAnim);
	if (cent->currentState.userFloat3 > 0.0f)
	{// a script's anim speed for the legs (SET_ANIM_SPEED_LOWER_FORCED, SP ps.forceLowerAnimSpeed)
		speed_scale *= cent->currentState.userFloat3;
	}

	if (cent->currentState.eType == ET_NPC)
	{
		ci = cent->npcClient;
		assert(ci);
	}
	else
	{
		ci = &cgs.clientinfo[clientNum];
	}

	CG_RunLerpFrame(cent, ci, &cent->pe.legs, cent->currentState.legsFlip, cent->currentState.legsAnim, speed_scale,
		qfalse);

	// the torso at standard speed, but a torso playing the same walk / run as the legs keeps step with them (SP
	// scales every walk / run anim it sets, torso included)
	speed_scale = cent->currentState.torsoAnim == cent->currentState.legsAnim
		? CG_NoFootSlideScale(cent, &cent->pe.torso, cent->currentState.torsoAnim) : 1.0f;

	*legs_old = cent->pe.legs.oldFrame;
	*legs = cent->pe.legs.frame;
	*legs_back_lerp = cent->pe.legs.backlerp;

	// If this is not a vehicle, you may lerp the frame (since vehicles never have a torso anim). -AReis
	if (cent->currentState.NPC_class != CLASS_VEHICLE)
	{
		if (cent->currentState.userFloat2 > 0.0f)
		{// a script's anim speed for the torso (SET_ANIM_SPEED_UPPER_FORCED, SP ps.forceUpperAnimSpeed)
			speed_scale *= cent->currentState.userFloat2;
		}

		// SS_BLASTER shot / charge anims: the body keeps its legs anim, the gun arm is CG_SaberBlasterArmPose (item 404)
		const int torso_anim = BG_SaberBlasterTorsoAnim(cent->currentState.torsoAnim, cent->currentState.legsAnim,
			cent->currentState.weapon, cent->currentState.fireflag,
			cent->currentState.number == cg.predictedPlayerState.clientNum
			? cg.predictedPlayerState.weaponChargeTime : cent->currentState.constantLight);
		CG_RunLerpFrame(cent, ci, &cent->pe.torso, cent->currentState.torsoFlip, torso_anim, speed_scale, qtrue);

		*torso_old = cent->pe.torso.oldFrame;
		*torso = cent->pe.torso.frame;
		*torso_back_lerp = cent->pe.torso.backlerp;
	}
}

/*
=============================================================================

PLAYER ANGLES

=============================================================================
*/

#if 0
typedef struct boneAngleParms_s {
	void* ghoul2;
	int modelIndex;
	char* boneName;
	vec3_t angles;
	int flags;
	int up;
	int right;
	int forward;
	qhandle_t* modelList;
	int blendTime;
	int currentTime;

	qboolean refreshSet;
} boneAngleParms_t;

boneAngleParms_t cgBoneAnglePostSet;
#endif

static void CG_G2SetBoneAngles(void* ghoul2, int modelIndex, const char* boneName, const vec3_t angles, const int flags,
	const int up, const int right, const int forward, qhandle_t* modelList,
	const int blendTime, const int currentTime)
{
	//we want to hold off on setting the bone angles until the end of the frame, because every time we set
	//them the entire skeleton has to be reconstructed.
#if 0
	//This function should ONLY be called from CG_Player() or a function that is called only within CG_Player().
	//At the end of the frame we will check to use this information to call SetBoneAngles
	memset(&cgBoneAnglePostSet, 0, sizeof(cgBoneAnglePostSet));
	cgBoneAnglePostSet.ghoul2 = ghoul2;
	cgBoneAnglePostSet.modelIndex = modelIndex;
	cgBoneAnglePostSet.boneName = (char*)boneName;

	cgBoneAnglePostSet.angles[0] = angles[0];
	cgBoneAnglePostSet.angles[1] = angles[1];
	cgBoneAnglePostSet.angles[2] = angles[2];

	cgBoneAnglePostSet.flags = flags;
	cgBoneAnglePostSet.up = up;
	cgBoneAnglePostSet.right = right;
	cgBoneAnglePostSet.forward = forward;
	cgBoneAnglePostSet.modelList = modelList;
	cgBoneAnglePostSet.blendTime = blendTime;
	cgBoneAnglePostSet.currentTime = currentTime;

	cgBoneAnglePostSet.refreshSet = qtrue;
#endif
	//We don't want to go with the delayed approach, we want out bolt points and everything to be updated in realtime.
	//We'll just take the reconstructs and live with them.
	trap->G2API_SetBoneAngles(ghoul2, modelIndex, boneName, angles, flags, up, right, forward, modelList,
		blendTime, currentTime);
}

/*
================
CG_Rag_Trace

Variant on CG_Trace. Doesn't trace for ents because ragdoll engine trace code has no entity
trace access. Maybe correct this sometime, so bmodel col. at least works with ragdoll.
But I don't want to slow it down..
================
*/
static void CG_Rag_Trace(trace_t* result, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end,
	const int mask)
{
	trap->CM_Trace(result, start, end, mins, maxs, 0, mask, 0);
	result->entityNum = result->fraction != 1.0 ? ENTITYNUM_WORLD : ENTITYNUM_NONE;
	if (result->fraction == 1.0f && !result->startsolid && !result->allsolid)
	{
		trace_t thing_tr;
		CG_Trace(&thing_tr, start, mins, maxs, end, ENTITYNUM_NONE, CONTENTS_THINGBOX);
		if (thing_tr.fraction != 1.0f || thing_tr.startsolid || thing_tr.allsolid)
		{
			*result = thing_tr;
		}
	}
}

#ifdef _RAG_BOLT_TESTING
static void CG_TempTestFunction(centity_t* cent, vec3_t forcedAngles)
{
	mdxaBone_t boltMatrix;
	vec3_t tAngles;
	vec3_t bOrg;
	vec3_t bDir;
	vec3_t uOrg;

	VectorSet(tAngles, 0, cent->lerpAngles[YAW], 0);

	trap->G2API_GetBoltMatrix(cent->ghoul2, 1, 0, &boltMatrix, tAngles, cent->lerpOrigin,
		cg.time, cgs.game_models, cent->modelScale);
	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, bOrg);
	BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, bDir);

	VectorMA(bOrg, 40, bDir, uOrg);

	CG_TestLine(bOrg, uOrg, 50, 0x0000ff, 1);

	cent->turAngles[YAW] = forcedAngles[YAW];
}
#endif

//list of valid ragdoll effectors
static const char* cg_effectorStringTable[] =
{
	//commented out the ones I don't want dragging to affect
	//	"thoracic",
	//	"rhand",
	"lhand",
	"rtibia",
	"ltibia",
	"rtalus",
	"ltalus",
	//	"rradiusX",
	"lradiusX",
	"rfemurX",
	"lfemurX",
	//	"ceyebrow",
	NULL //always terminate
};

//we want to see which way the pelvis is facing to get a relatively oriented base settling frame
//this is to avoid the arms stretching in opposite directions on the body trying to reach the base
//pose if the pelvis is flipped opposite of the base pose or something -rww
static int CG_RagAnimForPositioning(centity_t* cent)
{
	vec3_t dir = { 0 };
	mdxaBone_t matrix = { 0 };

	assert(cent->ghoul2);
	const int bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "pelvis");
	assert(bolt > -1);

	trap->G2API_GetBoltMatrix(cent->ghoul2, 0, bolt, &matrix, cent->turAngles, cent->lerpOrigin,
		cg.time, cgs.game_models, cent->modelScale);
	BG_GiveMeVectorFromMatrix(&matrix, NEGATIVE_Z, dir);

	if (dir[2] > 0.0f)
	{
		//facing up
		return BOTH_DEADFLOP2;
	}
	//facing down
	return BOTH_DEADFLOP1;
}

static qboolean G_RagDollDisallowedClass(const bclass_t botclass)
{
	switch (botclass)
	{
	case BCLASS_GONK:
	case BCLASS_INTERROGATOR:
	case BCLASS_MARK1:
	case BCLASS_MARK2:
	case BCLASS_MOUSE:
	case BCLASS_PROBE:
	case BCLASS_PROTOCOL:
	case BCLASS_R2D2:
	case BCLASS_R5D2:
	case BCLASS_SEEKER:
	case BCLASS_SENTRY:
	case BCLASS_SBD:
	case BCLASS_BATTLEDROID:
	case BCLASS_DROIDEKA:
	case BCLASS_OBJECT:
	case BCLASS_ASSASSIN_DROID:
	case BCLASS_SABER_DROID:
		return qtrue;

	default:
		return qfalse;
	}
}

//rww - cgame interface for the ragdoll stuff.
//Returns qtrue if the entity is now in a ragdoll state, otherwise qfalse.
// a thrown saber stuck in the body ent (server: EF_MISSILE_STICK, otherentityNum2 = the body, angles2 = the throw)
static qboolean CG_SaberStuckInBody(const int ent)
{
	if (!cg.snap)
	{
		return qfalse;
	}
	for (int i = 0; i < cg.snap->numEntities; i++)
	{
		const entityState_t* es = &cg.snap->entities[i];
		if (es->eType != ET_PLAYER && es->eType != ET_NPC && es->eType != ET_BODY
			&& es->weapon == WP_SABER && es->eFlags & EF_MISSILE_STICK && es->otherentityNum2 == ent
			&& !VectorCompare(es->angles2, vec3_origin))
		{
			return qtrue;
		}
	}
	return qfalse;
}

// DH 2026-12-03 (as single player 47db5c2 + d0a5572, G_RagGoneEffectors): the ragdoll's collision points (effectors)
// that lie beyond this body's cuts - a limb that has been cut off is not drawn any more, but the body still lay on it.
// By the cut slot of each saber slice (the far side of the cut is gone) and by the classic limbs this client has made
// (torsoBolt). Named to the solver with RP_DISABLE_EFFECTORS (cg_ragCutLimbs 0 = as before), and the points of a held
// body's swing on those limbs are not led (CG_RagGripSwing).
#define RAG_OWNED_BONES 18
static const char* const s_ragOwnedNames[RAG_OWNED_BONES] = { "cranium", "ceyebrow", "thoracic", "upper_lumbar", "rhumerus", "lhumerus",
	"rradius", "lradius", "rradiusX", "lradiusX", "rhand", "lhand", "rtibia", "ltibia", "rtalus", "ltalus", "rtarsal", "ltarsal" };
static const int s_ragOwnedEffector[RAG_OWNED_BONES] = { RE_CRANIUM, RE_CEYEBROW, RE_THORACIC, RE_UPPER_LUMBAR, RE_RHUMEROUS, RE_LHUMEROUS,
	RE_RRADIUS, RE_LRADIUS, RE_RRADIUSX, RE_LRADIUSX, RE_RHAND, RE_LHAND, RE_RTIBIA, RE_LTIBIA, RE_RTALUS, RE_LTALUS, RE_RTARSAL, RE_LTARSAL };
static void CG_FootIKBodyKeep(int n, const vec3_t angles, const vec3_t origin);
static int CG_RagGoneEffectors(const centity_t* cent)
{
	const int head = RE_CRANIUM | RE_CEYEBROW;
	const int arm_r = RE_RRADIUS | RE_RHAND | RE_RRADIUSX;
	const int arm_l = RE_LRADIUS | RE_LHAND | RE_LRADIUSX;
	const int leg_r = RE_RTIBIA | RE_RTALUS | RE_RTARSAL;
	const int leg_l = RE_LTIBIA | RE_LTALUS | RE_LTARSAL;
	const int chest = RE_THORACIC | RE_RHUMEROUS | RE_LHUMEROUS | arm_r | arm_l | head;
	int gone = 0;

	if (cent->saberSliceGhoul2 == cent->ghoul2)
	{
		for (int i = 0; i < cent->saberSliceCount && i < MAX_SABER_SLICES; i++)
		{
			int by_slot = 0;
			signed char modes[RAG_OWNED_BONES] = { 0 };
			if (cent->saberSliceInvert & 1 << i)
			{
				continue; // (a piece's own cut: the body is on the far side)
			}
			switch (cent->saberSliceBone[i])
			{
			case SABERSLICE_BONE_RHUMERUS: by_slot |= arm_r; break; // through the upper arm: the elbow and what hangs on it
			case SABERSLICE_BONE_LHUMERUS: by_slot |= arm_l; break;
			case SABERSLICE_BONE_RRADIUS: by_slot |= RE_RHAND; break; // through the forearm: the hand
			case SABERSLICE_BONE_LRADIUS: by_slot |= RE_LHAND; break;
			case SABERSLICE_BONE_RFEMUR: by_slot |= leg_r; break; // through the thigh: the knee and what hangs on it
			case SABERSLICE_BONE_LFEMUR: by_slot |= leg_l; break;
			case SABERSLICE_BONE_RTIBIA: by_slot |= RE_RTALUS | RE_RTARSAL; break;
			case SABERSLICE_BONE_LTIBIA: by_slot |= RE_LTALUS | RE_LTARSAL; break;
			case SABERSLICE_BONE_CERVICAL:
			case SABERSLICE_BONE_NECK2:
			case SABERSLICE_BONE_THORACIC: by_slot |= head; break; // through the neck, or between chest and neck
			case SABERSLICE_BONE_UPPER_LUMBAR: by_slot |= chest; break; // through the trunk: the chest with arms and head
			case SABERSLICE_BONE_LOWER_LUMBAR: by_slot |= chest | RE_UPPER_LUMBAR; break;
			default: break;
			}
			// a cut whose owners the server decided as it cut (as single player 689b78e, G_SaberSliceBoneModes): a bone
			// that went with the piece is gone and one that stayed is there, whatever the slot says in general - the arm
			// below a slanted cut through the chest stays on the body and lies on the floor with it, a forearm that went
			// with the head is not lain on any more. (A bone the plane itself cuts: as the slot says.)
			if (CG_SaberSliceOwnedModes(cent, i, s_ragOwnedNames, RAG_OWNED_BONES, modes))
			{
				for (int k = 0; k < RAG_OWNED_BONES; k++)
				{
					if (modes[k] == BG_SLICEOWNED_GONE)
					{
						by_slot |= s_ragOwnedEffector[k];
					}
					else if (modes[k] == BG_SLICEOWNED_KEEP)
					{
						by_slot &= ~s_ragOwnedEffector[k];
					}
				}
			}
			gone |= by_slot;
		}
	}
	// The classic limbs: a bit is set only when this client made the limb (cg_ents.c), not for the place a blow
	// was booked on - single player has to ignore its hit locations on a sliced body (d0a5572), MP needs not.
	if (cent->torsoBolt & 1 << (G2_MODELPART_HEAD - 10)) gone |= head;
	if (cent->torsoBolt & 1 << (G2_MODELPART_WAIST - 10)) gone |= chest | RE_UPPER_LUMBAR;
	if (cent->torsoBolt & 1 << (G2_MODELPART_RARM - 10)) gone |= arm_r | RE_RHUMEROUS;
	if (cent->torsoBolt & 1 << (G2_MODELPART_LARM - 10)) gone |= arm_l | RE_LHUMEROUS;
	if (cent->torsoBolt & 1 << (G2_MODELPART_RHAND - 10)) gone |= RE_RHAND;
	if (cent->torsoBolt & 1 << (G2_MODELPART_RLEG - 10)) gone |= leg_r | RE_RFEMURX | RE_RFEMURYZ;
	if (cent->torsoBolt & 1 << (G2_MODELPART_LLEG - 10)) gone |= leg_l | RE_LFEMURX | RE_LFEMURYZ;
	return gone;
}

// ---------------------------------------------------------------------------------------------------------------------
// A HELD BODY HANGS AND SWINGS (DH 2026-12-03, as single player b811e6f + ff4e2e2; cg_ragGripSwing 1, 0 = as before)
// A dead body held by Force Grip or Force Grasp (the server's FLAG_RAGHELD, w_force.c DoGripCorpse) hangs by its head.
// The engine's ragdoll has no momentum, and in the air it keeps a body almost in the pose it lay in: it puts the pelvis
// where the entity is and lets every point it moves by itself fall by a rule of its own - a held body hung like a plank.
// Here points of our own carry the body while it is held: the head goes with the entity - straight over where the pelvis
// hangs at rest -, the pelvis hangs on the head by a stick of the trunk's length and swings as a pendulum; knees and
// ankles hang on the pelvis, elbows and hands on the chest, each on a stick of its bone's length. They fall, swing, lose
// a part each second and are stopped by the world. The engine's ragdoll bends the skeleton to our points - the pelvis
// through the place it is given, every point it moves by itself ("effector") as a goal - and the body is drawn at that
// place (CG_RagGripSwingPlace). Let go, the body's place goes back to the entity's over RAGSWING_BACK_MS and the
// engine's ragdoll has it again. A limb that is cut off - before the grip or while the body hangs - is not led.
// ---------------------------------------------------------------------------------------------------------------------
#define RAGSWING_POINTS 9 // the pelvis; the knees, the ankles, the elbows, the hands (right, left)
#define RAGSWING_BODIES 8
#define RAGSWING_STEP 0.012f // seconds: the longest step
#define RAGSWING_LEAD_RATE 8.0f // per second: how fast the head goes from where it lay to its place over the entity
#define RAGSWING_DRAG 1.6f // per second: what a swing loses (the points' way against the head's)
#define RAGSWING_DRAG_FAST 150.0f // ... and as much again for every so many units a second it is fast
#define RAGSWING_RUB 8.0f // per second: what a point loses that lies on the world
#define RAGSWING_FAST 1500.0f // no point is faster
#define RAGSWING_CHEST 0.25f // the chest's place on the way from head to pelvis, if the skeleton does not say
#define RAGSWING_TRUNK 22.0f // the least the stick from head to pelvis is long (a body that lies bent)
#define RAGSWING_FIT 6.0f // per second: how fast the place the ragdoll is given is set right by its real pelvis
#define RAGSWING_BACK_MS 300

typedef struct ragSwing_s
{
	int entNum; // the entity's number + 1; 0: free
	int lastTime; // of the last step
	qboolean has[RAGSWING_POINTS];
	vec3_t head; // where the head is led (world)
	vec3_t headOff; // ... against its place over the entity: where it was when the grip began, going to nothing
	float chestPart; // the chest's place on the way from head to pelvis
	float midPart[4]; // where on its limb the solver's point between two of ours is: the thighs, the forearms (right, left)
	vec3_t pos[RAGSWING_POINTS], vel[RAGSWING_POINTS];
	float len[RAGSWING_POINTS]; // of the stick each point hangs on
	float apart[3]; // the least the knees, the ankles, the elbows are from each other
	vec3_t toOrigin; // the place the ragdoll is given against its pelvis
	vec3_t place; // where the ragdoll was put in the last frame: the body is drawn there
	int placeTime;
	int backTime; // since when it has been let go (0: held)
	vec3_t back; // ... and how far its place was from the entity's then
} ragSwing_t;
static ragSwing_t s_ragSwing[RAGSWING_BODIES];
static const char* const s_ragSwingBone[RAGSWING_POINTS] = { "pelvis", "rtibia", "ltibia", "rtalus", "ltalus", "rradius", "lradius", "rhand", "lhand" };
// what each point hangs on: a point of ours; -1 the head, -2 the chest
static const signed char s_ragSwingOn[RAGSWING_POINTS] = { -1, 0, 0, 1, 2, -2, -2, 5, 6 };
static const float s_ragSwingSize[RAGSWING_POINTS] = { 5.0f, 3.0f, 3.0f, 3.0f, 3.0f, 2.5f, 2.5f, 2.0f, 2.0f }; // half the box the world stops
// (a point whose bone is beyond a cut is not led: the solver's name for it, CG_RagGoneEffectors)
static const int s_ragSwingGone[RAGSWING_POINTS] = { 0, RE_RTIBIA, RE_LTIBIA, RE_RTALUS, RE_LTALUS, RE_RRADIUS, RE_LRADIUS, RE_RHAND, RE_LHAND };
// the hang by the head (single player G_RagGripHang): taken on the first frame it is held
static qboolean s_ragGripHang[MAX_GENTITIES];
static vec3_t s_ragGripHead[MAX_GENTITIES];

static qboolean CG_RagGripped(const centity_t* cent)
{
	return cent->currentState.userInt3 & 1 << FLAG_RAGHELD ? qtrue : qfalse;
}

// DH 2026-12-04: a ragdoll begins: nothing of an earlier body with this number (its hang, its swing) is kept
static void CG_RagSwingForget(const int num)
{
	int i;
	if (num < 0 || num >= MAX_GENTITIES)
	{
		return;
	}
	s_ragGripHang[num] = qfalse;
	for (i = 0; i < RAGSWING_BODIES; i++)
	{
		if (s_ragSwing[i].entNum == num + 1)
		{
			memset(&s_ragSwing[i], 0, sizeof s_ragSwing[i]);
		}
	}
}

static ragSwing_t* CG_RagSwingOf(const centity_t* cent, const qboolean make)
{
	ragSwing_t* free_one = NULL;
	int i;
	for (i = 0; i < RAGSWING_BODIES; i++)
	{
		if (s_ragSwing[i].entNum == cent->currentState.number + 1)
		{
			return &s_ragSwing[i];
		}
		if (!s_ragSwing[i].entNum && !free_one)
		{
			free_one = &s_ragSwing[i];
		}
	}
	if (!make)
	{
		return NULL;
	}
	if (!free_one)
	{
		// (all in use: the one that was stepped longest ago)
		free_one = &s_ragSwing[0];
		for (i = 0; i < RAGSWING_BODIES; i++)
		{
			if (s_ragSwing[i].lastTime < free_one->lastTime)
			{
				free_one = &s_ragSwing[i];
			}
		}
	}
	memset(free_one, 0, sizeof * free_one);
	free_one->entNum = cent->currentState.number + 1;
	return free_one;
}

static qboolean CG_RagSwingBolt(const centity_t* cent, const char* bone, const vec3_t ragAngles, const vec3_t origin, vec3_t out)
{
	mdxaBone_t bolt_matrix = { 0 };
	const int bolt = trap->G2API_AddBolt(cent->ghoul2, 0, bone);
	if (bolt < 0)
	{
		return qfalse;
	}
	vec3_t scale;
	VectorCopy(cent->modelScale, scale); // (the call takes a non-const scale; cent is const here)
	trap->G2API_GetBoltMatrix(cent->ghoul2, 0, bolt, &bolt_matrix, ragAngles, origin, cg.time, cgs.game_models, scale);
	BG_GiveMeVectorFromMatrix(&bolt_matrix, ORIGIN, out);
	return qtrue;
}

// 'from' holds 'point' by a stick of 'len'
static void CG_RagSwingHold(const vec3_t from, vec3_t point, const float len)
{
	vec3_t way = { 0 };
	float is;
	VectorSubtract(point, from, way);
	is = VectorLength(way);
	if (is < 0.01f)
	{
		VectorCopy(from, point);
		point[2] -= len;
	}
	else
	{
		VectorMA(from, len / is, way, point);
	}
}

// two points are no nearer to each other than 'least' ('aside': the way they part if they are in one place)
static void CG_RagSwingApart(vec3_t right_one, vec3_t left_one, const float least, const vec3_t aside)
{
	vec3_t way = { 0 };
	float is, each;
	VectorSubtract(right_one, left_one, way);
	is = VectorLength(way);
	if (is >= least)
	{
		return;
	}
	if (is < 0.01f)
	{
		VectorCopy(aside, way);
		is = 1.0f;
	}
	each = (least - is) * 0.5f / is;
	VectorMA(right_one, each, way, right_one);
	VectorMA(left_one, -each, way, left_one);
}

// The world stops a point on its way from 'from' to 'to' (a box of 'size'): 'to' becomes where it gets to - along the
// wall or the floor it met, if it met one. qtrue: it met the world. 'anchor': a place that is free (what the point
// hangs on) - a point that is inside the world is taken back to the way from there
static qboolean CG_RagSwingWorld(const centity_t* cent, const vec3_t from, vec3_t to, const float size, const vec3_t anchor)
{
	const vec3_t mins = { -size, -size, -size }, maxs = { size, size, size };
	trace_t tr, slide;
	vec3_t rest = { 0 }, along = { 0 };
	CG_Trace(&tr, from, mins, maxs, to, cent->currentState.number, MASK_SOLID);
	if (tr.startsolid || tr.allsolid)
	{
		CG_Trace(&tr, anchor, mins, maxs, to, cent->currentState.number, MASK_SOLID);
		if (tr.startsolid || tr.allsolid)
		{
			return qfalse; // (what it hangs on is inside the world too: left alone)
		}
		VectorCopy(tr.endpos, to);
		return tr.fraction < 1.0f ? qtrue : qfalse;
	}
	if (tr.fraction >= 1.0f)
	{
		return qfalse;
	}
	// the rest of the way, without what goes into the wall
	VectorSubtract(to, tr.endpos, rest);
	VectorMA(rest, -DotProduct(rest, tr.plane.normal), tr.plane.normal, rest);
	VectorMA(tr.endpos, 0.1f, tr.plane.normal, to);
	VectorAdd(to, rest, along);
	CG_Trace(&slide, to, mins, maxs, along, cent->currentState.number, MASK_SOLID);
	if (!slide.startsolid && !slide.allsolid)
	{
		VectorCopy(slide.endpos, to);
	}
	return qtrue;
}

// The engine's solver follows goals only as far as its joints' limits and its own pace allow. While a body is held, its
// turn as a whole is free - the root and the pelvis are no joints, and their limits kept a body that lay from hanging -
// and every joint follows its goals faster (cg_ragGripSwingPace). Let go, the pace is the solver's own again; the body's
// turn stays free (it lands as it comes down: put back into its limits, the whole body would jump round in one frame).
static const char* const s_ragSwingJoint[] = { "model_root", "pelvis", "lower_lumbar", "upper_lumbar", "thoracic", "cranium",
	"rhumerus", "lhumerus", "rradius", "lradius", "rfemurYZ", "lfemurYZ", "rtibia", "ltibia" };
static void CG_RagGripSwingLoose(const centity_t* cent, const qboolean held)
{
	int i;
	if (held)
	{
		vec3_t low = { -180.0f, -180.0f, -180.0f }, high = { 180.0f, 180.0f, 180.0f };
		trap->G2API_RagPCJConstraint(cent->ghoul2, "model_root", low, high);
		trap->G2API_RagPCJConstraint(cent->ghoul2, "pelvis", low, high);
	}
	for (i = 0; i < (int)ARRAY_LEN(s_ragSwingJoint); i++)
	{
		trap->G2API_RagPCJGradientSpeed(cent->ghoul2, s_ragSwingJoint[i], held ? cg_ragGripSwingPace.value : 0.0f);
	}
}

// EVERY point of the ragdoll the solver moves by itself ("effector") is given its place from our points: one that has no
// goal falls by the solver's own rule and the solver turns the body to let it fall (a held body hung head down over its
// pelvis). 'from' / 'to': a point of ours (0 - 8), 9 the chest, 10 the head; 'mid': which of the measured places
// between the two (-1: at 'to')
typedef struct ragSwingGoal_s
{
	const char* bone;
	int from, to, mid;
} ragSwingGoal_t;
static const ragSwingGoal_t s_ragSwingGoal[] = {
	{ "ceyebrow", 10, 10, -1 },{ "thoracic", 9, 9, -1 },
	{ "rfemurX", 0, 1, 0 },{ "rtibia", 1, 1, -1 },{ "rtalus", 3, 3, -1 },
	{ "lfemurX", 0, 2, 1 },{ "ltibia", 2, 2, -1 },{ "ltalus", 4, 4, -1 },
	{ "rradiusX", 5, 7, 2 },{ "rhand", 7, 7, -1 },
	{ "lradiusX", 6, 8, 3 },{ "lhand", 8, 8, -1 } };
static void CG_RagGripSwingGoals(const centity_t* cent, const ragSwing_t* sw, const qboolean on)
{
	vec3_t at[RAGSWING_POINTS + 2] = { { 0 } };
	int k;
	for (k = 0; k < RAGSWING_POINTS; k++)
	{
		VectorCopy(sw->pos[k], at[k]);
	}
	VectorSubtract(sw->pos[0], sw->head, at[9]);
	VectorMA(sw->head, sw->chestPart, at[9], at[9]);
	VectorCopy(sw->head, at[10]);
	for (k = 0; k < (int)ARRAY_LEN(s_ragSwingGoal); k++)
	{
		const ragSwingGoal_t* goal = &s_ragSwingGoal[k];
		vec3_t way = { 0 }, to = { 0 };
		// (a limb that has been cut off is left to the solver)
		if (!on || (goal->to < RAGSWING_POINTS && !sw->has[goal->to]) || (goal->from < RAGSWING_POINTS && !sw->has[goal->from]))
		{
			trap->G2API_RagEffectorGoal(cent->ghoul2, goal->bone, NULL);
			continue;
		}
		VectorSubtract(at[goal->to], at[goal->from], way);
		VectorMA(at[goal->from], goal->mid >= 0 ? sw->midPart[goal->mid] : 1.0f, way, to);
		trap->G2API_RagEffectorGoal(cent->ghoul2, goal->bone, to);
	}
}

// where on the way from 'from' to 'to' the point 'at' is (0 - 1, kept inside 'least' - 'most')
static float CG_RagSwingPart(const vec3_t from, const vec3_t to, const vec3_t at, const float least, const float most)
{
	vec3_t way = { 0 }, off = { 0 };
	float all, part;
	VectorSubtract(to, from, way);
	VectorSubtract(at, from, off);
	all = DotProduct(way, way);
	part = all > 0.01f ? DotProduct(off, way) / all : 0.5f;
	return part < least ? least : part > most ? most : part;
}

// Called in CG_RagDoll before the ragdoll is given its place: 'used_org' is the entity's drawn origin and becomes the
// place the ragdoll is put at (its swinging pelvis, or on its way back after the grip)
static void CG_RagGripSwing(centity_t* cent, const vec3_t ragAngles, vec3_t used_org)
{
	const int num = cent->currentState.number;
	const int now = cg.time;
	// (from the frame after the grip began: CG_RagGripHang has taken the head by then)
	const qboolean held = cg_ragGripSwing.integer && s_ragGripHang[num] && CG_RagGripped(cent) ? qtrue : qfalse;
	ragSwing_t* sw = CG_RagSwingOf(cent, held);
	vec3_t drawn_org = { 0 }, chest = { 0 };
	float scale, dt;
	int k;

	if (!sw)
	{
		return;
	}
	VectorCopy(used_org, drawn_org);
	if (!held)
	{
		// let go: the goals are taken off, and the body's place goes back to the entity's
		float left;
		if (!sw->backTime)
		{
			CG_RagGripSwingGoals(cent, sw, qfalse);
			CG_RagGripSwingLoose(cent, qfalse);
			if (!sw->placeTime || now < sw->placeTime || now - sw->placeTime > 100)
			{
				// DH 2026-12-04: the place is not where this body was drawn a moment ago (a body of an earlier life with
				// this number - its player came back and died elsewhere -, or one that was out of sight): nothing to
				// go back from. (It was put at the old hold point and slid back from there over RAGSWING_BACK_MS.)
				sw->entNum = 0;
				return;
			}
			sw->backTime = now;
			VectorSubtract(sw->place, drawn_org, sw->back);
		}
		left = 1.0f - (float)(now - sw->backTime) / (float)RAGSWING_BACK_MS;
		if (left <= 0.0f || now < sw->backTime)
		{
			sw->entNum = 0;
			return;
		}
		VectorMA(drawn_org, left, sw->back, used_org);
		VectorCopy(used_org, sw->place);
		sw->placeTime = now;
		return;
	}

	scale = cent->modelScale[2] > 0.0f ? cent->modelScale[2] : 1.0f;
	if (sw->backTime || !sw->lastTime || now < sw->lastTime || now - sw->lastTime > 500)
	{
		// the grip has just begun: the points are where the body's joints are DRAWN - its bones against the place it is
		// drawn at (the entity's drawn origin, or still on its way back from an earlier grip) -, the sticks as long as
		// its bones are
		vec3_t start = { 0 }, joint = { 0 };
		float hip_off[2] = { 0 }, shoulder_off[2] = { 0 };
		int side;
		VectorCopy(drawn_org, start);
		if (sw->placeTime && now >= sw->placeTime && now - sw->placeTime <= 100)
		{
			VectorCopy(sw->place, start);
		}
		if (!CG_RagSwingBolt(cent, "ceyebrow", ragAngles, start, sw->head)
			|| !CG_RagSwingBolt(cent, s_ragSwingBone[0], ragAngles, start, sw->pos[0]))
		{
			sw->entNum = 0;
			return;
		}
		sw->has[0] = qtrue;
		for (k = 1; k < RAGSWING_POINTS; k++)
		{
			sw->has[k] = CG_RagSwingBolt(cent, s_ragSwingBone[k], ragAngles, start, sw->pos[k]);
		}
		sw->len[0] = Distance(sw->head, sw->pos[0]);
		sw->len[0] = sw->len[0] < RAGSWING_TRUNK * scale ? RAGSWING_TRUNK * scale : sw->len[0];
		sw->chestPart = CG_RagSwingBolt(cent, "thoracic", ragAngles, start, joint)
			? CG_RagSwingPart(sw->head, sw->pos[0], joint, 0.1f, 0.6f) : RAGSWING_CHEST;
		VectorSubtract(sw->pos[0], sw->head, chest);
		VectorMA(sw->head, sw->chestPart, chest, chest);
		for (side = 0; side < 2; side++)
		{
			const int knee = 1 + side, ankle = 3 + side, elbow = 5 + side, hand = 7 + side;
			// (the thigh hangs on the hip's joint, beside the pelvis' middle; the upper arm on the shoulder's, beside
			// the chest's: the stick from the middle is as long as the limb hangs from there)
			float bone_len = Distance(sw->pos[0], sw->pos[knee]);
			hip_off[side] = 6.0f * scale;
			if (CG_RagSwingBolt(cent, side ? "lfemurYZ" : "rfemurYZ", ragAngles, start, joint))
			{
				hip_off[side] = Distance(sw->pos[0], joint);
				bone_len = Distance(joint, sw->pos[knee]);
			}
			sw->len[knee] = sqrtf(bone_len * bone_len + hip_off[side] * hip_off[side]);
			sw->len[ankle] = Distance(sw->pos[knee], sw->pos[ankle]);
			bone_len = Distance(chest, sw->pos[elbow]);
			shoulder_off[side] = 8.0f * scale;
			if (CG_RagSwingBolt(cent, side ? "lhumerus" : "rhumerus", ragAngles, start, joint))
			{
				shoulder_off[side] = Distance(chest, joint);
				bone_len = Distance(joint, sw->pos[elbow]);
			}
			sw->len[elbow] = sqrtf(bone_len * bone_len + shoulder_off[side] * shoulder_off[side]);
			sw->len[hand] = Distance(sw->pos[elbow], sw->pos[hand]);
			sw->midPart[side] = CG_RagSwingBolt(cent, side ? "lfemurX" : "rfemurX", ragAngles, start, joint)
				? CG_RagSwingPart(sw->pos[0], sw->pos[knee], joint, 0.1f, 0.9f) : 0.5f;
			sw->midPart[2 + side] = CG_RagSwingBolt(cent, side ? "lradiusX" : "rradiusX", ragAngles, start, joint)
				? CG_RagSwingPart(sw->pos[elbow], sw->pos[hand], joint, 0.1f, 0.9f) : 0.5f;
		}
		for (k = 1; k < RAGSWING_POINTS; k++)
		{
			sw->len[k] = sw->len[k] < 4.0f * scale ? 4.0f * scale : sw->len[k];
		}
		sw->apart[0] = (hip_off[0] + hip_off[1]) * 0.8f;
		sw->apart[1] = sw->apart[0] * 0.6f;
		sw->apart[2] = (shoulder_off[0] + shoulder_off[1]) * 0.8f;
		VectorSubtract(start, sw->pos[0], sw->toOrigin);
		// (the head's place over the entity: straight over where the pelvis hangs at rest)
		VectorSubtract(drawn_org, sw->toOrigin, joint);
		joint[2] += sw->len[0];
		VectorSubtract(sw->head, joint, sw->headOff);
		// no point begins inside the world (a hand that lies on the floor): taken back to the way from the entity's
		// middle, which is free
		for (k = 0; k < RAGSWING_POINTS; k++)
		{
			VectorClear(sw->vel[k]);
			if (sw->has[k])
			{
				vec3_t to = { 0 };
				VectorCopy(sw->pos[k], to);
				CG_RagSwingWorld(cent, drawn_org, to, s_ragSwingSize[k], drawn_org);
				VectorCopy(to, sw->pos[k]);
			}
		}
		sw->backTime = 0;
		sw->lastTime = now;
	}
	// (a limb that is cut off - before the grip or while the body hangs - is not led: its points go, and those on them)
	{
		const int gone = CG_RagGoneEffectors(cent);
		for (k = 1; k < RAGSWING_POINTS; k++)
		{
			if (sw->has[k] && ((gone & s_ragSwingGone[k]) || (s_ragSwingOn[k] >= 0 && !sw->has[s_ragSwingOn[k]])))
			{
				sw->has[k] = qfalse;
			}
		}
	}
	dt = (float)(now - sw->lastTime) * 0.001f;
	dt = dt > 0.05f ? 0.05f : dt;
	sw->lastTime = now;
	if (dt > 0.0f)
	{
		vec3_t real = { 0 }, goal = { 0 }, head_from = { 0 }, head_way = { 0 }, head_vel = { 0 }, aside = { 0 };
		const float stays = 1.0f - RAGSWING_LEAD_RATE * dt;
		const int steps = (int)ceilf(dt / RAGSWING_STEP);
		const float h = dt / (float)steps;
		const float gravity = cg.predictedPlayerState.gravity > 0 ? (float)cg.predictedPlayerState.gravity : 800.0f;
		int step;
		// the place the ragdoll is given is set right by where its pelvis really was in the last frame: the engine's
		// own rule for the pelvis' place is not ours to know
		if (CG_RagSwingBolt(cent, s_ragSwingBone[0], ragAngles, sw->place, real))
		{
			const float part = RAGSWING_FIT * dt > 1.0f ? 1.0f : RAGSWING_FIT * dt;
			VectorSubtract(sw->pos[0], real, real);
			VectorMA(sw->toOrigin, part, real, sw->toOrigin);
		}
		// the head goes with the entity: its place is straight over where the pelvis hangs at rest (the engine's own
		// place for it under the entity's origin), and it comes there from where it lay when the grip began
		VectorSubtract(drawn_org, sw->toOrigin, goal);
		goal[2] += sw->len[0];
		VectorScale(sw->headOff, stays < 0.0f ? 0.0f : stays, sw->headOff);
		VectorAdd(goal, sw->headOff, goal);
		VectorCopy(sw->head, head_from);
		VectorSubtract(goal, sw->head, head_way);
		VectorScale(head_way, 1.0f / dt, head_vel);
		AngleVectors(ragAngles, NULL, aside, NULL);

		for (step = 0; step < steps; step++)
		{
			vec3_t before[RAGSWING_POINTS] = { { 0 } };
			int round;
			VectorMA(head_from, (float)(step + 1) / (float)steps, head_way, sw->head);
			for (k = 0; k < RAGSWING_POINTS; k++)
			{
				vec3_t against = { 0 };
				float loses;
				if (!sw->has[k])
				{
					continue;
				}
				VectorCopy(sw->pos[k], before[k]);
				// (what the swing loses: its way against the head's - carried evenly, the body does not trail)
				VectorSubtract(sw->vel[k], head_vel, against);
				loses = (RAGSWING_DRAG + VectorLength(against) / RAGSWING_DRAG_FAST) * h;
				VectorMA(head_vel, loses < 1.0f ? 1.0f - loses : 0.0f, against, sw->vel[k]);
				sw->vel[k][2] -= gravity * h;
				VectorMA(sw->pos[k], h, sw->vel[k], sw->pos[k]);
			}
			for (round = 0; round < 3; round++)
			{
				int pair;
				CG_RagSwingHold(sw->head, sw->pos[0], sw->len[0]);
				VectorSubtract(sw->pos[0], sw->head, chest);
				VectorMA(sw->head, sw->chestPart, chest, chest);
				for (k = 1; k < RAGSWING_POINTS; k++)
				{
					if (sw->has[k])
					{
						CG_RagSwingHold(s_ragSwingOn[k] == -2 ? chest : sw->pos[s_ragSwingOn[k]], sw->pos[k], sw->len[k]);
					}
				}
				// (legs and arms hang beside each other, not in one place: they all hang on the body's middle here)
				for (pair = 0; pair < 3; pair++)
				{
					const int right_one = 1 + pair * 2;
					if (sw->has[right_one] && sw->has[right_one + 1])
					{
						CG_RagSwingApart(sw->pos[right_one], sw->pos[right_one + 1], sw->apart[pair], aside);
					}
				}
			}
			for (k = 0; k < RAGSWING_POINTS; k++)
			{
				qboolean met;
				float fast;
				if (!sw->has[k])
				{
					continue;
				}
				met = CG_RagSwingWorld(cent, before[k], sw->pos[k], s_ragSwingSize[k],
					s_ragSwingOn[k] == -1 ? sw->head : s_ragSwingOn[k] == -2 ? chest : sw->pos[s_ragSwingOn[k]]);
				VectorSubtract(sw->pos[k], before[k], sw->vel[k]);
				VectorScale(sw->vel[k], 1.0f / h, sw->vel[k]);
				if (met)
				{
					const float keeps = 1.0f - RAGSWING_RUB * h;
					VectorScale(sw->vel[k], keeps < 0.0f ? 0.0f : keeps, sw->vel[k]);
				}
				fast = VectorLength(sw->vel[k]);
				if (fast > RAGSWING_FAST)
				{
					VectorScale(sw->vel[k], RAGSWING_FAST / fast, sw->vel[k]);
				}
			}
		}
	}
	VectorAdd(sw->pos[0], sw->toOrigin, sw->place);
	sw->placeTime = now;
	VectorCopy(sw->place, used_org);
	// the ragdoll's step of this frame bends the body to the points
	CG_RagGripSwingLoose(cent, qtrue);
	CG_RagGripSwingGoals(cent, sw, qtrue);
}

// where a held body's ragdoll was put in this frame - the body, and what sits on its bones, is drawn there ('place'
// comes in as the entity's drawn origin and is left alone when the body does not swing)
qboolean CG_RagGripSwingPlace(const centity_t* cent, vec3_t place)
{
	const ragSwing_t* sw = cent && cent->isRagging ? CG_RagSwingOf(cent, qfalse) : NULL; // (a ragdoll's: never a living one)
	if (!sw || !sw->placeTime || cg.time < sw->placeTime || cg.time - sw->placeTime > 100)
	{
		return qfalse;
	}
	VectorCopy(sw->place, place);
	return qtrue;
}

// A held body hangs by the head (single player G_RagGripHang): the head (the ceyebrow effector) stays where it was when
// the grip took it, moving with the body, or where the swing leads it; the rest of the body dangles. Let go, the head
// is let go and it falls as a normal ragdoll.
static void CG_RagGripHang(centity_t* cent, const vec3_t ragAngles)
{
	const int num = cent->currentState.number;
	vec3_t goal = { 0 };
	const ragSwing_t* sw = NULL;

	if (!cg_ragGripSwing.integer || !CG_RagGripped(cent))
	{
		if (s_ragGripHang[num])
		{
			trap->G2API_RagEffectorGoal(cent->ghoul2, "ceyebrow", NULL);
			trap->G2API_RagForceSolve(cent->ghoul2, qfalse);
			s_ragGripHang[num] = qfalse;
		}
		return;
	}
	if (!s_ragGripHang[num])
	{
		vec3_t head = { 0 };
		if (!CG_RagSwingBolt(cent, "ceyebrow", ragAngles, cent->lerpOrigin, head))
		{
			return;
		}
		VectorSubtract(head, cent->lerpOrigin, s_ragGripHead[num]);
		s_ragGripHang[num] = qtrue;
	}
	VectorAdd(cent->lerpOrigin, s_ragGripHead[num], goal);
	sw = CG_RagSwingOf(cent, qfalse);
	if (sw && !sw->backTime && sw->lastTime)
	{
		VectorCopy(sw->head, goal); // a body that swings: the head is where the swing leads it
	}
	trap->G2API_RagEffectorGoal(cent->ghoul2, "ceyebrow", goal);
	trap->G2API_RagForceSolve(cent->ghoul2, qtrue);
}

#define RAGFALL_WATCH_LEAST_MS 1200
#define RAGFALL_WATCH_STILL_MS 600
#define RAGFALL_WATCH_STILL_SPEED 30.0f

typedef struct ragFallWatch_s
{
	int start;
	int seen;
	vec3_t pelvis;
	int still;
	float yaw;
	qboolean told;
} ragFallWatch_t;

static ragFallWatch_t s_ragFallWatch[MAX_GENTITIES];

static qboolean CG_RagFallen(const centity_t* cent)
{
	return cent->currentState.eType == ET_NPC && cent->currentState.number >= MAX_CLIENTS
		&& cent->currentState.number < MAX_GENTITIES && !(cent->currentState.eFlags & EF_DEAD)
		&& (cent->currentState.eFlags & EF_RAG) ? qtrue : qfalse;
}

static void CG_RagFallForget(const int n)
{
	if (n >= 0 && n < MAX_GENTITIES)
	{
		memset(&s_ragFallWatch[n], 0, sizeof s_ragFallWatch[n]);
	}
}

static void CG_RagFallEnded(centity_t* cent)
{
	if (cent->currentState.eType != ET_NPC || cent->currentState.number >= MAX_GENTITIES
		|| !s_ragFallWatch[cent->currentState.number].start)
	{
		return;
	}
	CG_RagFallForget(cent->currentState.number);
	cent->pe.legs.yawAngle = cent->pe.torso.yawAngle = cent->lerpAngles[YAW];
	cent->pe.legs.yawing = cent->pe.torso.yawing = qfalse;
}

static float CG_RagFallYaw(const centity_t* cent, const float yaw)
{
	ragFallWatch_t* w = &s_ragFallWatch[cent->currentState.number];
	if (!w->start || cg.time < w->seen || cg.time - w->seen > 500)
	{
		memset(w, 0, sizeof * w);
		w->start = cg.time;
		w->seen = cg.time;
		w->yaw = yaw;
	}
	return w->yaw;
}

static void CG_RagFallWatch(const centity_t* cent, const vec3_t angles, const vec3_t origin)
{
	ragFallWatch_t* w = &s_ragFallWatch[cent->currentState.number];
	vec3_t pelvis = { 0 }, chest = { 0 }, right_hip = { 0 }, left_hip = { 0 };
	vec3_t right_shoulder = { 0 }, left_shoulder = { 0 }, spine = { 0 }, across = { 0 }, front = { 0 }, head = { 0 };
	qboolean face_up = qfalse;
	float yaw = 0.0f;
	int i = 0;
	if (!w->start || !CG_RagSwingBolt(cent, "pelvis", angles, origin, pelvis))
	{
		return;
	}
	if (w->seen && cg.time > w->seen && !VectorCompare(w->pelvis, vec3_origin))
	{
		const float most = RAGFALL_WATCH_STILL_SPEED * (float)(cg.time - w->seen) * 0.001f;
		if (Distance(pelvis, w->pelvis) >= most)
		{
			w->still = 0;
		}
		else if (!w->still)
		{
			w->still = cg.time;
		}
	}
	w->seen = cg.time;
	VectorCopy(pelvis, w->pelvis);
	if (w->told || cg.demoPlayback || cg.time - w->start < RAGFALL_WATCH_LEAST_MS || !w->still
		|| cg.time - w->still < RAGFALL_WATCH_STILL_MS)
	{
		return;
	}
	if (!CG_RagSwingBolt(cent, "thoracic", angles, origin, chest)
		|| !CG_RagSwingBolt(cent, "rfemurYZ", angles, origin, right_hip)
		|| !CG_RagSwingBolt(cent, "lfemurYZ", angles, origin, left_hip)
		|| !CG_RagSwingBolt(cent, "rhumerus", angles, origin, right_shoulder)
		|| !CG_RagSwingBolt(cent, "lhumerus", angles, origin, left_shoulder))
	{
		return;
	}
	VectorSubtract(chest, pelvis, spine);
	for (i = 0; i < 3; i++)
	{
		across[i] = right_hip[i] - left_hip[i] + right_shoulder[i] - left_shoulder[i];
	}
	CrossProduct(spine, across, front);
	face_up = front[2] > 0.0f ? qtrue : qfalse;
	VectorSet(head, spine[0], spine[1], 0.0f);
	yaw = AngleNormalize360(vectoyaw(head) + (face_up ? 180.0f : 0.0f));
	trap->SendClientCommand(va("ragrest %d %d %.0f", cent->currentState.number, face_up ? 1 : 0, yaw));
	w->told = qtrue;
}
// ---------------------------------------------------------------------------------------------------------------------
// THE LIVING STEP THROUGH A BODY (as single player G_RagStepPush; DH 2026-12-11: "wenn ich ueber die leiche laufe ... dann
// rutscht die zwar aber es bewegt sich nicht. die leiche reagiert nicht sondern sie rutscht einfach nur. Bei modernen
// spielen bewegt sie sich")
// One who walks or runs through a body pushes what his feet go through: each point of its ragdoll that is led by itself
// (an "effector": chest, head, hands, forearms, thighs, knees, feet) and lies at his feet, within RAGSTEP_REACH of his
// middle across, is led a bit along his way (as far as he goes in RAGSTEP_PUSH_TIME, the nearer the farther, at most
// RAGSTEP_PUSH_MAX), half that aside from his way and RAGSTEP_LIFT up (not over RAGSTEP_LIFT_TOP above his soles: a foot
// pushes a limb aside, it does not lift it) (G2API_RagEffectorGoal - a kick, G2API_RagEffectorKick, is lost on a body
// lying on the floor: the solver takes its points for ones in solid there), every RAGSTEP_EVERY ms anew while he is over
// it, let go RAGSTEP_HOLD ms after; the ragdoll is solved on meanwhile and RAGSTEP_SOLVE_MS after (one at rest is not),
// its arm and leg joints turning RAGSTEP_GRAD_SPEED fast (the solver's own speed, 0.4, takes a limb some 40 degrees a
// second: 1 - 2 units while a foot goes over it; the drag takes 1.5 so). A cut-off limb is left out (CG_RagGoneEffectors).
// The whole body slides a bit as well (the game's G_CorpseTouchPush).
// ---------------------------------------------------------------------------------------------------------------------
#define RAGSTEP_REACH 20.0f // units across from his middle (his box: 15 to each side)
#define RAGSTEP_HIGH 30.0f // how far over his soles a point may be (a body lies lower; one on a crate is not at his feet)
#define RAGSTEP_SPEED 40.0f // units / s: he has to go at least so fast
#define RAGSTEP_PUSH_TIME 0.1f // s
#define RAGSTEP_PUSH_MAX 16.0f
#define RAGSTEP_LIFT 2.0f
#define RAGSTEP_LIFT_TOP 8.0f
#define RAGSTEP_EVERY 100
#define RAGSTEP_HOLD 200
#define RAGSTEP_SOLVE_MS 800
#define RAGSTEP_GRAD_SPEED 1.5f
#define RAGSTEP_POINTS 12
static const char* const s_ragStepJoints[] = { "rhumerus", "rradius", "lhumerus", "lradius", "rfemurYZ", "rtibia", "lfemurYZ",
	"ltibia" };
static const char* const s_ragStepBone[RAGSTEP_POINTS] = { "thoracic", "ceyebrow", "rhand", "lhand", "rradiusX", "lradiusX",
	"rfemurX", "lfemurX", "rtibia", "ltibia", "rtalus", "ltalus" };
static const int s_ragStepEffector[RAGSTEP_POINTS] = { RE_THORACIC, RE_CEYEBROW, RE_RHAND, RE_LHAND, RE_RRADIUSX, RE_LRADIUSX,
	RE_RFEMURX, RE_LFEMURX, RE_RTIBIA, RE_LTIBIA, RE_RTALUS, RE_LTALUS };
static int s_ragStepNext[MAX_GENTITIES]; // the next push not before
static int s_ragStepLed[MAX_GENTITIES]; // the points led by us (bit i: s_ragStepBone[i])
static int s_ragStepLetGo[MAX_GENTITIES]; // ... until
static int s_ragStepSolve[MAX_GENTITIES]; // solved on until (0: not by us)

// the arm and leg joints turn so fast (0: the solver's own speed)
static void CG_RagStepJointSpeed(centity_t* cent, const float speed)
{
	int i;
	for (i = 0; i < (int)(sizeof s_ragStepJoints / sizeof s_ragStepJoints[0]); i++)
	{
		trap->G2API_RagPCJGradientSpeed(cent->ghoul2, s_ragStepJoints[i], speed);
	}
}

static void CG_RagStepLetGo(centity_t* cent)
{
	const int n = cent->currentState.number;
	int i;
	for (i = 0; i < RAGSTEP_POINTS; i++)
	{
		if (s_ragStepLed[n] & 1 << i)
		{
			trap->G2API_RagEffectorGoal(cent->ghoul2, s_ragStepBone[i], NULL);
		}
	}
	s_ragStepLed[n] = 0;
}

// one living at 'origin' going 'velocity' (soles 'soles') pushes the points of the body at his feet: qtrue if any
static qboolean CG_RagStepBy(centity_t* cent, const vec3_t angles, const vec3_t origin, const int gone, const vec3_t where,
	const vec3_t velocity, const float soles)
{
	const int n = cent->currentState.number;
	qboolean pushed = qfalse;
	vec3_t way = { 0 };
	float speed;
	int k;
	VectorSet(way, velocity[0], velocity[1], 0.0f);
	speed = VectorNormalize(way);
	if (speed < RAGSTEP_SPEED)
	{
		return qfalse;
	}
	for (k = 0; k < RAGSTEP_POINTS; k++)
	{
		vec3_t at = { 0 }, off = { 0 }, aside = { 0 }, goal = { 0 };
		float across, push;
		if (gone & s_ragStepEffector[k] || !CG_RagSwingBolt(cent, s_ragStepBone[k], angles, origin, at)
			|| at[2] > soles + RAGSTEP_HIGH || at[2] < soles - 16.0f)
		{
			continue;
		}
		VectorSet(off, at[0] - where[0], at[1] - where[1], 0.0f);
		across = VectorLength(off);
		if (across > RAGSTEP_REACH)
		{
			continue;
		}
		// aside: the part of 'off' square to his way
		VectorMA(off, -DotProduct(off, way), way, aside);
		if (VectorNormalize(aside) < 0.5f)
		{
			VectorClear(aside);
		}
		push = speed * RAGSTEP_PUSH_TIME;
		if (push > RAGSTEP_PUSH_MAX)
		{
			push = RAGSTEP_PUSH_MAX;
		}
		push *= 1.0f - 0.5f * across / RAGSTEP_REACH;
		VectorMA(at, push, way, goal);
		VectorMA(goal, 0.5f * push, aside, goal);
		goal[2] = at[2] + RAGSTEP_LIFT;
		if (goal[2] > soles + RAGSTEP_LIFT_TOP)
		{
			goal[2] = at[2] > soles + RAGSTEP_LIFT_TOP ? at[2] : soles + RAGSTEP_LIFT_TOP;
		}
		trap->G2API_RagEffectorGoal(cent->ghoul2, s_ragStepBone[k], goal);
		s_ragStepLed[n] |= 1 << k;
		pushed = qtrue;
	}
	return pushed;
}

static void CG_RagStepPush(centity_t* cent, const vec3_t angles, const vec3_t origin)
{
	const int n = cent->currentState.number;
	qboolean pushed = qfalse;
	if (n < 0 || n >= MAX_GENTITIES)
	{
		return;
	}
	if (CG_RagGripped(cent) || cent->currentState.ragAttach || cent->overridingBones)
	{ // held or dragged: CG_RagGripHang, CG_RagGripSwing, the drag below lead it now
		CG_RagStepLetGo(cent);
		if (s_ragStepSolve[n])
		{
			s_ragStepSolve[n] = 0;
			CG_RagStepJointSpeed(cent, 0.0f);
		}
		return;
	}
	if (cg.time >= s_ragStepNext[n] || cg.time < s_ragStepNext[n] - 1000) // (cg.time goes back with a new map)
	{
		const int gone = CG_RagGoneEffectors(cent);
		int i;
		// the living: this client's own (predicted) and those in the snapshot
		if (cg.snap && cg.predictedPlayerState.stats[STAT_HEALTH] > 0 && cg.predictedPlayerState.pm_type != PM_DEAD
			&& cg.predictedPlayerState.pm_type != PM_SPECTATOR && cg.predictedPlayerState.clientNum != n
			&& fabsf(cg.predictedPlayerState.origin[0] - origin[0]) < 64.0f && fabsf(cg.predictedPlayerState.origin[1] - origin[1]) < 64.0f)
		{
			pushed |= CG_RagStepBy(cent, angles, origin, gone, cg.predictedPlayerState.origin, cg.predictedPlayerState.velocity,
				cg.predictedPlayerState.origin[2] + DEFAULT_MINS_2);
		}
		for (i = 0; cg.snap&& i < cg.snap->numEntities; i++)
		{
			const entityState_t* es = &cg.snap->entities[i];
			const centity_t* other;
			if (es->number == n || es->number == cg.predictedPlayerState.clientNum || es->eType != ET_PLAYER && es->eType != ET_NPC
				|| es->eFlags & EF_DEAD || es->eType == ET_NPC && es->NPC_class == CLASS_VEHICLE)
			{
				continue;
			}
			other = &cg_entities[es->number];
			if (fabsf(other->lerpOrigin[0] - origin[0]) >= 64.0f || fabsf(other->lerpOrigin[1] - origin[1]) >= 64.0f)
			{
				continue;
			}
			pushed |= CG_RagStepBy(cent, angles, origin, gone, other->lerpOrigin, es->pos.trDelta,
				other->lerpOrigin[2] + DEFAULT_MINS_2 * (other->modelScale[2] > 0.0f ? other->modelScale[2] : 1.0f));
		}
		if (pushed)
		{
			s_ragStepNext[n] = cg.time + RAGSTEP_EVERY;
			s_ragStepLetGo[n] = cg.time + RAGSTEP_HOLD;
			if (!s_ragStepSolve[n])
			{
				CG_RagStepJointSpeed(cent, RAGSTEP_GRAD_SPEED);
			}
			s_ragStepSolve[n] = cg.time + RAGSTEP_SOLVE_MS;
			trap->G2API_RagForceSolve(cent->ghoul2, qtrue);
		}
	}
	if (s_ragStepLed[n] && (cg.time >= s_ragStepLetGo[n] || cg.time < s_ragStepLetGo[n] - 1000))
	{
		CG_RagStepLetGo(cent);
	}
	if (s_ragStepSolve[n] && (cg.time >= s_ragStepSolve[n] || cg.time < s_ragStepSolve[n] - 2000))
	{
		s_ragStepSolve[n] = 0;
		CG_RagStepJointSpeed(cent, 0.0f);
		trap->G2API_RagForceSolve(cent->ghoul2, qfalse);
	}
}
// DH 2026-12-12: a body the server's physics moves (cg_joltrag.c; game g_ragphys.c, bg_joltpose.h)
int CG_JoltRagState(const centity_t* cent);
qboolean CG_JoltRagDraw(centity_t* cent, vec3_t forced_angles);
qboolean CG_JoltRagPlace(const centity_t* cent, vec3_t origin);
void CG_JoltRagAfterFootIK(centity_t* cent);
void CG_JoltRagUndraw(centity_t* cent);

qboolean CG_RagDoll(centity_t* cent, vec3_t forced_angles)
{
	vec3_t   used_org = { 0 };
	qboolean in_something = qfalse;
	{
		const int jolt = CG_JoltRagState(cent);
		if (jolt == 1 && CG_JoltRagDraw(cent, forced_angles))
		{
			return qtrue;
		}
		CG_JoltRagUndraw(cent);
		if (jolt == 2)
		{
			if (cent->isRagging)
			{
				cent->isRagging = qfalse;
				CG_RagDollStop(cent); // (his animation goes on)
			}
			return qfalse;
		}
	}

	// -----------------------------------------------------------------
	// 0. Basic validation and early outs
	// -----------------------------------------------------------------

	// Ragdoll system disabled
	if (!broadsword.integer)
	{
		return qfalse;
	}

	// Class explicitly disallowed from ragdoll
	if (G_RagDollDisallowedClass(cent->currentState.botclass))
	{
		return qfalse;
	}

	// DH 2026-10-26: a body still in a wampa's / rancor's hand or mouth hangs there (BG_AttachToRancor): no ragdoll
	// until it is let go (it fell to the floor while the server still held it)
	if (cent->currentState.eFlags2 & EF2_HELD_BY_MONSTER)
	{
		cent->isRagging = qfalse;
		return qfalse;
	}

	// DH 2026-11-01: a thrown saber sticks in this body: a normal death, never a ragdoll (also after it falls out).
	// DH 2026-12-03 (as single player 02b2c22, cg_saberStuckRag 1): a ragdoll all the same - lifted with Force Grip or
	// Grasp and killed by the throw it was carried stiff in its death animation, a plank in the air, fell stiff and
	// stayed stiff. The stuck saber is drawn on the body's chest bone every frame (CG_SaberBodyStickPlace): it follows
	// the ragdoll.
	if (!cg_saberStuckRag.integer && (cent->saberStuckNoRag || CG_SaberStuckInBody(cent->currentState.number)))
	{
		cent->saberStuckNoRag = qtrue;
		if (cent->isRagging)
		{
			cent->isRagging = qfalse;
			CG_RagDollStop(cent); // (his animation goes on)
		}
		return qfalse;
	}

	// Non-humanoids (SJE: sets without a humanoid skeleton) do not ragdoll
	if (!BG_AnimSetIsHumanoid(cent->localAnimIndex))
	{
		return qfalse;
	}

	// SJE: and the skeleton actually drawn must be one (the anim index can lag behind a model change, e.g. the kill on
	// a class change): never start a ragdoll on a GLA without the ragdoll bones (rockettrooper, creatures, droids)
	// (also while ragging: the instance may have been replaced by one of another model since the ragdoll started)
	if (cent->ghoul2)
	{
		char glaName[MAX_QPATH] = { 0 };

		glaName[0] = 0;
		trap->G2API_GetGLAName(cent->ghoul2, 0, glaName);
		if (!glaName[0] ||
			!strstr(glaName, "players/_humanoid/") && !BG_AnimSetIsHumanoid(BG_ParseAnimationFileForGLA(glaName)))
		{
			cent->isRagging = qfalse;
			return qfalse;
		}
	}

	if (CG_RagFallen(cent))
	{
		forced_angles[YAW] = CG_RagFallYaw(cent, forced_angles[YAW]);
	}

	// Working origin for ragdoll
	VectorCopy(cent->lerpOrigin, used_org);

	// -----------------------------------------------------------------
	// 1. Decide whether to ENTER ragdoll
	// -----------------------------------------------------------------
	if (!cent->isRagging)
	{
		// 1.1: Explicit EF_RAG flag forces ragdoll
		if (cent->currentState.eFlags & EF_RAG)
		{
			in_something = qtrue;
		}
		// 1.2: High-speed airborne ragdoll trigger
		else if (cent->currentState.groundEntityNum == ENTITYNUM_NONE)
		{
			vec3_t c_vel = { 0 };

			VectorCopy(cent->currentState.pos.trDelta, c_vel);

			if (VectorNormalize(c_vel) > 400.0f)
			{
				// Flying fast enough through the air → ragdoll
				in_something = qtrue;
			}
		}

		// 1.3: Body entities inherit rag state from owner
		if (cent->currentState.eType == ET_BODY)
		{
			if (cent->ownerRagging)
			{
				// Owner was ragging when this body spawned
				CG_RagSwingForget(cent->currentState.number);
				cent->isRagging = qtrue;
				return qfalse;
			}
		}

		// 1.4: broadsword > 1 forces ragdoll (if class allowed)
		if (broadsword.integer > 1 && !G_RagDollDisallowedClass(cent->currentState.botclass))
		{
			in_something = qtrue;
		}

		// 1.5: If still not ragging, run collision-based activation
		if (!in_something)
		{
			const int anim = cent->currentState.legsAnim;
			const animation_t* legs_anim = &bgAllAnims[cent->localAnimIndex].anims[anim];

			const int dur = (legs_anim->numFrames - 1) *
				(int)fabs(legs_anim->frameLerp);

			qboolean death_done = qfalse;

			if (cent->pe.legs.animationTime > 50 &&
				(cg.time - cent->pe.legs.animationTime) > dur)
			{
				// Death animation finished
				death_done = qtrue;
			}

			// Bolt indices and positions
			int    bolt_checks[5] = { 0 };
			vec3_t bolt_points[5] = { { 0,0,0 } };
			vec3_t t_ang = { 0 };

			trace_t     tr = { 0 };
			mdxaBone_t  boltMatrix = { 0 };
			int         i = 0;

			VectorSet(t_ang,
				cent->turAngles[PITCH],
				cent->turAngles[YAW],
				cent->turAngles[ROLL]);

			// If death anim is done, include hands; otherwise start at head
			if (death_done == qtrue)
			{
				bolt_checks[0] = trap->G2API_AddBolt(cent->ghoul2, 0, "rhand");
				bolt_checks[1] = trap->G2API_AddBolt(cent->ghoul2, 0, "lhand");
			}
			else
			{
				i = 2;
			}

			// Head and feet
			bolt_checks[2] = trap->G2API_AddBolt(cent->ghoul2, 0, "cranium");
			bolt_checks[3] = trap->G2API_AddBolt(cent->ghoul2, 0, "rtalus");
			bolt_checks[4] = trap->G2API_AddBolt(cent->ghoul2, 0, "ltalus");

			// Precompute head bolt (index 2)
			trap->G2API_GetBoltMatrix(cent->ghoul2, 0, bolt_checks[2],
				&boltMatrix, t_ang, cent->lerpOrigin, cg.time,
				cgs.game_models, cent->modelScale);
			BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, bolt_points[2]);

			// Trace from hands/head/feet to either head or origin
			while (i < 5)
			{
				vec3_t tr_start = { 0 };
				vec3_t tr_end = { 0 };

				if (i < 2)
				{
					// Hands trace to head
					trap->G2API_GetBoltMatrix(cent->ghoul2, 0, bolt_checks[i],
						&boltMatrix, t_ang, cent->lerpOrigin, cg.time,
						cgs.game_models, cent->modelScale);
					BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, bolt_points[i]);

					VectorCopy(bolt_points[i], tr_start);
					VectorCopy(bolt_points[2], tr_end);
				}
				else
				{
					// Head/feet trace to origin
					if (i > 2)
					{
						trap->G2API_GetBoltMatrix(cent->ghoul2, 0, bolt_checks[i],
							&boltMatrix, t_ang, cent->lerpOrigin, cg.time,
							cgs.game_models, cent->modelScale);
						BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, bolt_points[i]);
					}

					VectorCopy(bolt_points[i], tr_start);
					VectorCopy(cent->lerpOrigin, tr_end);
				}

				// Trace between the two points
				CG_Rag_Trace(&tr, tr_start, NULL, NULL, tr_end, MASK_SOLID);

				if (tr.fraction != 1.0f || tr.startsolid || tr.allsolid)
				{
					// Hit something or started in solid → ragdoll
					in_something = qtrue;
					break;
				}

				i++;
			}
			if (!in_something && death_done && cent->currentState.groundEntityNum >= 0
				&& cent->currentState.groundEntityNum < ENTITYNUM_WORLD)
			{
				const entityState_t* under = &cg_entities[cent->currentState.groundEntityNum].currentState;
				if (under->eType == ET_GENERAL && under->solid && under->solid != SOLID_BMODEL)
				{
					in_something = qtrue;
				}
			}
		}

		// 1.6: If we decided to enter ragdoll, flag it
		if (in_something == qtrue)
		{
			CG_RagSwingForget(cent->currentState.number); // (DH 2026-12-04: a new ragdoll, a new hang)
			cent->isRagging = qtrue;
#if 0
			VectorClear(cent->lerpOriginOffset);
#endif
		}
	}

	// -----------------------------------------------------------------
	// 2. If still not ragging, nothing more to do
	// -----------------------------------------------------------------
	if (!cent->isRagging)
	{
		return qfalse;
	}

	// -----------------------------------------------------------------
	// 3. Ragdoll update / setup
	// -----------------------------------------------------------------
	{
		int rag_anim = 0;
		sharedRagDollParams_t       t_parms = { 0 };
		sharedRagDollUpdateParams_t tu_parms = { 0 };

		memset(&t_parms, 0, sizeof(t_parms));
		memset(&tu_parms, 0, sizeof(tu_parms));

		rag_anim = CG_RagAnimForPositioning(cent);

		// IK must be reset before ragdoll starts
		if (cent->ikStatus)
		{
			trap->G2API_SetBoneIKState(cent->ghoul2, cg.time, NULL, IKS_NONE, NULL);
			cent->ikStatus = qfalse;
		}

		// Base frames for ragdoll settling
		t_parms.startFrame = bgAllAnims[cent->localAnimIndex].anims[rag_anim].firstFrame;
		t_parms.endFrame = bgAllAnims[cent->localAnimIndex].anims[rag_anim].firstFrame +
			bgAllAnims[cent->localAnimIndex].anims[rag_anim].numFrames;

#if 1 // Continue current anim and lock it for ragdoll base
		{
			float currentFrame = 0.0f;
			int   startFrame = 0;
			int   endFrame = 0;
			int   flags = 0;
			float animSpeed = 0.0f;

			if (trap->G2API_GetBoneAnim(cent->ghoul2, "model_root",
				cg.time, &currentFrame, &startFrame, &endFrame,
				&flags, &animSpeed, cgs.game_models, 0))
			{
				const int blendTime = 500;
				animation_t* cur_anim =
					&bgAllAnims[cent->localAnimIndex].anims[cent->currentState.legsAnim];
				// (2026-12-20, Jace: "FP_BLAST at an NPC: T pose when being killed") The bones may still play the animation
				// from before the death: a thrown body has EF_RAG in the very snapshot it dies in, and this runs before
				// the death animation is put on the bones. That frame was measured against the death animation's - any
				// frame number above it (stand, walk, run: nearly all) counted as "past its end", and the body was locked
				// in the death animation's last pose: lying, stiff and spread, in the air where it had stood. Only the
				// animation the bones really play is the measure (single player locks the current frame as it is).
				const qboolean plays_legs = startFrame >= cur_anim->firstFrame
					&& startFrame < cur_anim->firstFrame + cur_anim->numFrames ? qtrue : qfalse;

				if (plays_legs)
				{
					if (currentFrame >= cur_anim->firstFrame + cur_anim->numFrames - 1)
					{
						// Clamp to last valid frame
						currentFrame = (float)(cur_anim->firstFrame + cur_anim->numFrames - 2);
					}
				}
				else if (endFrame > startFrame && currentFrame >= endFrame - 1)
				{
					// (another animation: the last frame of its own that has one after it)
					currentFrame = (float)(endFrame - 2 >= startFrame ? endFrame - 2 : startFrame);
				}

				trap->G2API_SetBoneAnim(cent->ghoul2, 0, "lower_lumbar",
					currentFrame, currentFrame + 1, flags,
					animSpeed, cg.time, currentFrame, blendTime);

				trap->G2API_SetBoneAnim(cent->ghoul2, 0, "model_root",
					currentFrame, currentFrame + 1, flags,
					animSpeed, cg.time, currentFrame, blendTime);

				trap->G2API_SetBoneAnim(cent->ghoul2, 0, "Motion",
					currentFrame, currentFrame + 1, flags,
					animSpeed, cg.time, currentFrame, blendTime);
			}
		}
#endif

		// Zero out spine rotations so ragdoll can take over cleanly
		CG_G2SetBoneAngles(cent->ghoul2, 0, "upper_lumbar", vec3_origin,
			BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z,
			cgs.game_models, 0, cg.time);

		CG_G2SetBoneAngles(cent->ghoul2, 0, "lower_lumbar", vec3_origin,
			BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z,
			cgs.game_models, 0, cg.time);

		CG_G2SetBoneAngles(cent->ghoul2, 0, "thoracic", vec3_origin,
			BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z,
			cgs.game_models, 0, cg.time);

		CG_G2SetBoneAngles(cent->ghoul2, 0, "cervical", vec3_origin,
			BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z,
			cgs.game_models, 0, cg.time);

		// DH 2026-12-03 (as single player b811e6f): a held body swings - the place its ragdoll is put at
		CG_RagGripSwing(cent, forced_angles, used_org);

		// Fill ragdoll creation params
		VectorCopy(forced_angles, t_parms.angles);
		VectorCopy(used_org, t_parms.position);
		VectorCopy(cent->modelScale, t_parms.scale);

		t_parms.me = cent->currentState.number;
		t_parms.collisionType = 1;
		t_parms.RagPhase = RP_DEATH_COLLISION;
		t_parms.fShotStrength = 4.0f;

		trap->G2API_SetRagDoll(cent->ghoul2, &t_parms);
		{
			// DH 2026-12-03 (as single player 47db5c2): the collision points of limbs that have been cut off are switched
			// off (every frame: the solver sets its bones up when the ragdoll begins, and a cut can come later)
			const int gone_effectors = cg_ragCutLimbs.integer ? CG_RagGoneEffectors(cent) : 0;
			if (gone_effectors)
			{
				sharedRagDollParams_t off_parms = { 0 };
				off_parms.me = cent->currentState.number;
				off_parms.RagPhase = RP_DISABLE_EFFECTORS;
				off_parms.effectorsToTurnOff = gone_effectors;
				trap->G2API_SetRagDoll(cent->ghoul2, &off_parms);
			}
		}

		// Fill ragdoll update params
		VectorCopy(forced_angles, tu_parms.angles);
		VectorCopy(used_org, tu_parms.position);
		VectorCopy(cent->modelScale, tu_parms.scale);

		tu_parms.me = cent->currentState.number;
		tu_parms.settleFrame = t_parms.endFrame - 1;

		if (cent->currentState.groundEntityNum != ENTITYNUM_NONE)
		{
			VectorClear(tu_parms.velocity);
		}
		else
		{
			VectorScale(cent->currentState.pos.trDelta, 2.0f, tu_parms.velocity);
		}

		trap->G2API_AnimateG2Models(cent->ghoul2, cg.time, &tu_parms);

		// DH 2026-12-03 (as single player b811e6f + ff4e2e2): a body held by Force Grip or Grasp hangs by the head
		CG_RagGripHang(cent, forced_angles);
		CG_FootIKBodyKeep(cent->currentState.number, forced_angles, used_org);
		if (CG_RagFallen(cent))
		{
			CG_RagFallWatch(cent, forced_angles, used_org); // one knocked down: the server is told when his ragdoll lies still
		}
		else
		{
			CG_RagStepPush(cent, forced_angles, used_org); // the living step through it: its limbs give (DH 2026-12-11)
		}

		// Keep yaw in sync with forced_angles
		cent->turAngles[YAW] =
			cent->lerpAngles[YAW] =
			cent->pe.torso.yawAngle =
			cent->pe.legs.yawAngle = forced_angles[YAW];
	}

	// -----------------------------------------------------------------
	// 4. Handle ragAttach (being held / dragged by another entity)
	// -----------------------------------------------------------------
	if (cent->currentState.ragAttach &&
		(cent->currentState.eType != ET_NPC ||
			cent->currentState.NPC_class != CLASS_VEHICLE))
	{
		centity_t* grabEnt = NULL;

		if (cent->currentState.ragAttach == ENTITYNUM_NONE)
		{
			// ENTITYNUM_NONE used as "0" special case
			grabEnt = &cg_entities[0];
		}
		else
		{
			grabEnt = &cg_entities[cent->currentState.ragAttach];
		}

		if (grabEnt->ghoul2)
		{
			mdxaBone_t matrix = { 0 };
			vec3_t     b_org = { 0 };
			vec3_t     this_hand = { 0 };
			vec3_t     hands = { 0 };
			vec3_t     pcj_min = { 0 }, pcj_max = { 0 };
			vec3_t     p_dif = { 0 };
			vec3_t     thor_point = { 0 };
			int        thor_bolt = 0;

			// Get holder's hand position
			trap->G2API_GetBoltMatrix(grabEnt->ghoul2, 0, 0,
				&matrix, grabEnt->turAngles, grabEnt->lerpOrigin,
				cg.time, cgs.game_models, grabEnt->modelScale);
			BG_GiveMeVectorFromMatrix(&matrix, ORIGIN, b_org);

			// Get our hand position
			trap->G2API_GetBoltMatrix(cent->ghoul2, 0, 0,
				&matrix, cent->turAngles, cent->lerpOrigin,
				cg.time, cgs.game_models, cent->modelScale);
			BG_GiveMeVectorFromMatrix(&matrix, ORIGIN, this_hand);

			// Get thoracic position for later velocity hint
			thor_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "thoracic");
			trap->G2API_GetBoltMatrix(cent->ghoul2, 0, thor_bolt,
				&matrix, cent->turAngles, cent->lerpOrigin,
				cg.time, cgs.game_models, cent->modelScale);
			BG_GiveMeVectorFromMatrix(&matrix, ORIGIN, thor_point);

			VectorSubtract(b_org, this_hand, hands);

			if (VectorLength(hands) < 3.0f)
			{
				trap->G2API_RagForceSolve(cent->ghoul2, qfalse);
			}
			else
			{
				trap->G2API_RagForceSolve(cent->ghoul2, qtrue);
			}

			// Drive our arm toward the holder's hand
			trap->G2API_RagEffectorGoal(cent->ghoul2, "rhand", b_org);
			trap->G2API_RagEffectorGoal(cent->ghoul2, "rradius", b_org);
			trap->G2API_RagEffectorGoal(cent->ghoul2, "rradiusX", b_org);
			trap->G2API_RagEffectorGoal(cent->ghoul2, "rhumerusX", b_org);
			trap->G2API_RagEffectorGoal(cent->ghoul2, "rhumerus", b_org);

			// Make these solve quickly
			trap->G2API_RagPCJGradientSpeed(cent->ghoul2, "rhumerus", 1.5f);
			trap->G2API_RagPCJGradientSpeed(cent->ghoul2, "rradius", 1.5f);

			// Break constraints on these joints
			VectorSet(pcj_min, -999.0f, -999.0f, -999.0f);
			VectorSet(pcj_max, 999.0f, 999.0f, 999.0f);
			trap->G2API_RagPCJConstraint(cent->ghoul2, "rhumerus", pcj_min, pcj_max);
			trap->G2API_RagPCJConstraint(cent->ghoul2, "rradius", pcj_min, pcj_max);

			cent->overridingBones = cg.time + 2000;

			// Kick thoracic toward the hand
			VectorSubtract(b_org, thor_point, hands);
			VectorNormalize(hands);
			VectorScale(hands, 2048.0f, hands);
			trap->G2API_RagEffectorKick(cent->ghoul2, "thoracic", hands);
			trap->G2API_RagEffectorKick(cent->ghoul2, "ceyebrow", hands);

			// Dragging kick logic
			VectorSubtract(cent->ragLastOrigin, cent->lerpOrigin, p_dif);
			VectorCopy(cent->lerpOrigin, cent->ragLastOrigin);

			if (cent->ragLastOriginTime >= cg.time &&
				cent->currentState.groundEntityNum != ENTITYNUM_NONE)
			{
				float dif_len = VectorLength(p_dif);

				if (dif_len > 0.0f)
				{
					vec3_t d_vel = { 0 };
					int    i = 0;

					if (dif_len < 12.0f)
					{
						VectorScale(p_dif, 12.0f / dif_len, p_dif);
						dif_len = 12.0f;
					}

					while (cg_effectorStringTable[i])
					{
						vec3_t r_vel = { 0 };

						VectorCopy(p_dif, d_vel);
						d_vel[2] = 0.0f;

						// Add some random velocity
						VectorSet(r_vel,
							flrand(-0.1f, 0.1f),
							flrand(-0.1f, 0.1f),
							flrand(0.1f, 0.5f));
						VectorScale(r_vel, 8.0f, r_vel);

						VectorAdd(d_vel, r_vel, d_vel);
						VectorScale(d_vel, 10.0f, d_vel);

						trap->G2API_RagEffectorKick(cent->ghoul2, cg_effectorStringTable[i], d_vel);

#if 0
						{
							mdxaBone_t bm;
							vec3_t     borg;
							vec3_t     vorg;
							int        b = trap->G2API_AddBolt(cent->ghoul2, 0, cg_effectorStringTable[i]);

							trap->G2API_GetBoltMatrix(cent->ghoul2, 0, b,
								&bm, cent->turAngles, cent->lerpOrigin,
								cg.time, cgs.game_models, cent->modelScale);
							BG_GiveMeVectorFromMatrix(&bm, ORIGIN, borg);

							VectorMA(borg, 1.0f, d_vel, vorg);

							CG_TestLine(borg, vorg, 50, 0x0000ff, 1);
						}
#endif
						i++;
					}
				}
			}

			cent->ragLastOriginTime = cg.time + 1000;
		}
	}
	else if (cent->overridingBones)
	{
		// -----------------------------------------------------------------
		// 5. Reset overridden bones back to normal rag state
		// -----------------------------------------------------------------
		vec3_t pcj_min = { 0 }, pcj_max = { 0 };
		vec3_t d_vel = { 0 };

		// Clear effector goals
		trap->G2API_RagEffectorGoal(cent->ghoul2, "rhand", NULL);
		trap->G2API_RagEffectorGoal(cent->ghoul2, "rradius", NULL);
		trap->G2API_RagEffectorGoal(cent->ghoul2, "rradiusX", NULL);
		trap->G2API_RagEffectorGoal(cent->ghoul2, "rhumerusX", NULL);
		trap->G2API_RagEffectorGoal(cent->ghoul2, "rhumerus", NULL);

		// Small downward kick to settle the hand
		VectorSet(d_vel, 0.0f, 0.0f, -64.0f);
		trap->G2API_RagEffectorKick(cent->ghoul2, "rhand", d_vel);

		// Restore gradient speeds
		trap->G2API_RagPCJGradientSpeed(cent->ghoul2, "rhumerus", 0.0f);
		trap->G2API_RagPCJGradientSpeed(cent->ghoul2, "rradius", 0.0f);

		// Restore constraints
		VectorSet(pcj_min, -100.0f, -40.0f, -15.0f);
		VectorSet(pcj_max, -15.0f, 80.0f, 15.0f);
		trap->G2API_RagPCJConstraint(cent->ghoul2, "rhumerus", pcj_min, pcj_max);

		VectorSet(pcj_min, -25.0f, -20.0f, -20.0f);
		VectorSet(pcj_max, 90.0f, 20.0f, -20.0f);
		trap->G2API_RagPCJConstraint(cent->ghoul2, "rradius", pcj_min, pcj_max);

		// Stop forcing solve after timeout
		if (cent->overridingBones < cg.time)
		{
			trap->G2API_RagForceSolve(cent->ghoul2, qfalse);
			cent->overridingBones = 0;
		}
		else
		{
			trap->G2API_RagForceSolve(cent->ghoul2, qtrue);
		}
	}

	return qtrue;
}

//set the bone angles of this client entity based on data from the server -rww
void CG_G2ServerBoneAngles(const centity_t* cent)
{
	int i = 0;
	int bone = cent->currentState.boneIndex1;
	vec3_t bone_angles = { 0 };

	VectorCopy(cent->currentState.boneAngles1, bone_angles);

	while (i < 4)
	{
		//cycle through the 4 bone index values on the entstate
		if (bone)
		{
			//if it's non-0 then it could have something in it.
			const char* boneName = CG_ConfigString(CS_G2BONES + bone);

			if (boneName && boneName[0])
			{
				//got the bone, now set the angles from the corresponding entitystate boneangles value.
				const int flags = BONE_ANGLES_POSTMULT;

				//get the orientation out of our bit field
				const int forward = cent->currentState.boneOrient & 7; //3 bits from bit 0
				const int right = cent->currentState.boneOrient >> 3 & 7; //3 bits from bit 3
				const int up = cent->currentState.boneOrient >> 6 & 7; //3 bits from bit 6

				trap->G2API_SetBoneAngles(cent->ghoul2, 0, boneName, bone_angles, flags, up, right, forward,
					cgs.game_models, 100, cg.time);
			}
		}

		switch (i)
		{
		case 0:
			bone = cent->currentState.boneIndex2;
			VectorCopy(cent->currentState.boneAngles2, bone_angles);
			break;
		case 1:
			bone = cent->currentState.boneIndex3;
			VectorCopy(cent->currentState.boneAngles3, bone_angles);
			break;
		case 2:
			bone = cent->currentState.boneIndex4;
			VectorCopy(cent->currentState.boneAngles4, bone_angles);
			break;
		default:
			break;
		}

		i++;
	}
}

/*
-------------------------
CG_G2SetHeadBlink
-------------------------
*/
static void CG_G2SetHeadBlink(const centity_t* cent, const qboolean b_start)
{
	vec3_t desired_angles = { 0 };
	int blendTime = 80;
	qboolean b_wink = qfalse;
	const int h_reye = trap->G2API_AddBolt(cent->ghoul2, 0, "reye");
	const int h_leye = trap->G2API_AddBolt(cent->ghoul2, 0, "leye");

	if (h_leye == -1)
	{
		return;
	}

	VectorClear(desired_angles);

	if (b_start)
	{
		desired_angles[YAW] = -50;
		if (Q_flrand(0.0f, 1.0f) > 0.95f)
		{
			b_wink = qtrue;
			blendTime /= 3;
		}
	}
	trap->G2API_SetBoneAngles(cent->ghoul2, 0, "leye", desired_angles,
		BONE_ANGLES_POSTMULT, POSITIVE_Y, POSITIVE_Z, POSITIVE_X, NULL, blendTime, cg.time);

	if (h_reye == -1)
	{
		return;
	}

	if (!b_wink)
	{
		trap->G2API_SetBoneAngles(cent->ghoul2, 0, "reye", desired_angles,
			BONE_ANGLES_POSTMULT, POSITIVE_Y, POSITIVE_Z, POSITIVE_X, NULL, blendTime, cg.time);
	}
}

/*
-------------------------
CG_G2SetHeadAnims
-------------------------
*/
static void CG_G2SetHeadAnim(const centity_t* cent, const int anim)
{
	const animation_t* animations = bgAllAnims[cent->localAnimIndex].anims;
	int anim_flags = BONE_ANIM_OVERRIDE;
	const float time_scale_mod = timescale.value ? 1.0 / timescale.value : 1.0;
	const float animSpeed = 50.0f / animations[anim].frameLerp * time_scale_mod;
	int first_frame = 0;
	int last_frame = 0;

	if (animations[anim].numFrames <= 0)
	{
		return;
	}
	if (anim == FACE_DEAD)
	{
		anim_flags |= BONE_ANIM_OVERRIDE_FREEZE;
	}
	// animSpeed is 1.0 if the frameLerp (ms/frame) is 50 (20 fps).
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
		const int blendTime = 50;
		//	gi.G2API_SetBoneAnimIndex(&gent->ghoul2[gent->playerModel], cent->gent->faceBone,
		//		firstFrame, lastFrame, animFlags, animSpeed, cg.time, -1, blendTime);
		trap->G2API_SetBoneAnim(cent->ghoul2, 0, "face", first_frame, last_frame, anim_flags, animSpeed,
			cg.time, -1, blendTime);
	}
}

static qboolean CG_G2PlayerHeadAnims(const centity_t* cent)
{
	clientInfo_t* ci = NULL;
	int anim = -1;

	if (!BG_AnimSetIsHumanoidLike(cent->localAnimIndex))
	{
		//only do this for humanoids
		return qfalse;
	}

	if (cent->noFace)
	{
		// i don't have a face
		return qfalse;
	}

	if (cent->currentState.number < MAX_CLIENTS)
	{
		ci = &cgs.clientinfo[cent->currentState.number];
	}
	else
	{
		ci = cent->npcClient;
	}

	if (!ci)
	{
		return qfalse;
	}

	if (cent->currentState.eFlags & EF_DEAD)
	{
		//Dead people close their eyes and don't make faces!
		anim = FACE_DEAD;
		ci->facial_blink = -1;
	}
	else
	{
		if (!ci->facial_blink)
		{
			// set the timers
			ci->facial_blink = cg.time + flrand(4000.0, 8000.0);
			ci->facial_frown = cg.time + flrand(6000.0, 10000.0);
			ci->facial_aux = cg.time + flrand(6000.0, 10000.0);
		}

		//are we blinking?
		if (ci->facial_blink < 0)
		{
			// yes, check if we are we done blinking ?
			if (-ci->facial_blink < cg.time)
			{
				// yes, so reset blink timer
				ci->facial_blink = cg.time + flrand(4000.0, 8000.0);
				CG_G2SetHeadBlink(cent, qfalse); //stop the blink
			}
		}
		else // no we aren't blinking
		{
			if (ci->facial_blink < cg.time) // but should we start ?
			{
				CG_G2SetHeadBlink(cent, qtrue);
				if (ci->facial_blink == 1)
				{
					//requested to stay shut by SET_FACEEYESCLOSED
					ci->facial_blink = -(cg.time + 99999999.0f); // set blink timer
				}
				else
				{
					ci->facial_blink = -(cg.time + 300.0f); // set blink timer
				}
			}
		}

		const int voice_volume = trap->S_GetVoiceVolume(cent->currentState.number);

		if (voice_volume > 0) // if we aren't talking, then it will be 0, -1 for talking but paused
		{
			anim = FACE_TALK1 + voice_volume - 1;
		}
		else if (voice_volume == 0) //don't do aux if in a slient part of speech
		{
			//not talking
			if (ci->facial_aux < 0) // are we auxing ?
			{
				//yes
				if (-ci->facial_aux < cg.time) // are we done auxing ?
				{
					// yes, reset aux timer
					ci->facial_aux = cg.time + flrand(7000.0, 10000.0);
				}
				else
				{
					// not yet, so choose aux
					anim = FACE_ALERT;
				}
			}
			else // no we aren't auxing
			{
				// but should we start ?
				if (ci->facial_aux < cg.time)
				{
					//yes
					anim = FACE_ALERT;
					// set aux timer
					ci->facial_aux = -(cg.time + 2000.0);
				}
			}

			if (anim != -1) //we we are auxing, see if we should override with a frown
			{
				if (ci->facial_frown < 0) // are we frowning ?
				{
					// yes,
					if (-ci->facial_frown < cg.time) //are we done frowning ?
					{
						// yes, reset frown timer
						ci->facial_frown = cg.time + flrand(7000.0, 10000.0);
					}
					else
					{
						// not yet, so choose frown
						anim = FACE_FROWN;
					}
				}
				else // no we aren't frowning
				{
					// but should we start ?
					if (ci->facial_frown < cg.time)
					{
						anim = FACE_FROWN;
						// set frown timer
						ci->facial_frown = -(cg.time + 2000.0);
					}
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
==============================================================================
Turn in place (DH 2026-12-02; cg_turnInPlace 1, 0 = as before, 2 = the own figure only) - as in single player
(code/cgame/cg_players.cpp CG_TurnInPlace):

Standing still, a figure's legs swung after the view at once: its feet slid round on the floor. Now the legs stay
where they stand while he looks round - the trunk twists by view against legs, as it does when the legs lag in a run -
and when the view is cg_turnInPlaceStart degrees (60) off the legs, the legs step round: one of the Master set's
90-degree turn clips (game/turn_in_place.h: one per leg placement, found by the stance's frames) plays on the pelvis
bone, and the legs' yaw follows the clip's own curve, so the foot that stands does not slide. He stops looking round
before 90 degrees: the step ends where he looks (the curve is scaled, 60 .. 90). He turns faster than the clips: past
cg_turnInPlaceMax degrees (80) the legs are dragged along.

The client's drawing only (called from BG_G2PlayerAngles in the cgame): the animation the server sends stays the
stance, and the server's own pose of a figure is as before. A set that does not have the clips (an older Master, a
model with a skeleton of its own): as before.
==============================================================================
*/
typedef struct turnStance_s
{
	short stance, left, right;
} turnStance_t;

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
typedef struct turnSteps_s
{
	short clip, frameA, footA, frameB, footB;
} turnSteps_t;
static const turnSteps_t cg_turnSteps[] = {
#define TURN_STEPS(clip, frame_a, foot_a, frame_b, foot_b) { clip, frame_a, foot_a, frame_b, foot_b },
#include "game/turn_in_place.h"
#undef TURN_STEPS
};

typedef struct turnState_s
{
	int callTime; // the time of the last frame this figure was looked at
	int lastTime; // the time of the last frame its legs were held (0: not in use)
	float legsYaw; // where the legs stand
	int dir; // a step is on: 1 to the left, -1 to the right
	float fromYaw; // the legs' yaw when it began
	float total; // how far it goes (degrees)
	int clipFirst, clipFrames;
	short stepFrame[2], stepFoot[2]; // DH: the clip's two footsteps (frame in the clip, FOOTSTEP_R / _L; -1: none)
	int stepAt; // ... the last frame of the clip they were looked at for (-1: the step has just begun)
	qboolean ending; // a step has just reached its clip's last frame: the pelvis still holds that pose
	int outUntil; // the pelvis is blended back into the legs' own animation until then (0: not)
	int outFirst; // ... which began at this frame
	// the stance's clips, looked up when the stance or the table changes
	const animation_t* forTable;
	int forAnim, forFirstFrame;
	short left, right;
} turnState_t;
static turnState_t cg_turnState[MAX_GENTITIES];
// Into a step and out of it the pose is BLENDED (as in single player; DH's video 2026-12-02 19:31, "Das popt so am
// ende"): a clip's last pose is not every stance's pose - an idle moves the legs - and taking the clip off in one frame
// made the legs jump. cg_turnInPlaceBlend 0: in one frame, as it first was.
#define TURN_BLEND_IN_MS 150 // the stance into the step's clip
#define TURN_BLEND_OUT_MS 220 // the clip's last pose back into the legs' own animation

// The pelvis bone takes the legs' own animation (the root bone's) as it stands right now, frame for frame. 'blend_ms' 0:
// at once - a blend needs an animation to blend FROM; else blended from what the pelvis plays. qfalse: could not be read
// (2026-12-04) the pelvis bone back to the legs' animation. G2API_RemoveBone alone does nothing to a bone that still
// plays an animation of its own (G2_Remove_Bone_Index keeps a bone with flags): the turn clip / the copy of the stance
// stayed on the pelvis and the legs stood frozen in it when he walked off (SP stops the bone first: StopBoneAnimIndex).
// The MP cgame has no StopBoneAnim: an animation with no flags takes the old one's flags off, then it can go.
static void CG_TurnReleasePelvis(void* ghoul2, const int time)
{
	trap->G2API_SetBoneAnim(ghoul2, 0, "pelvis", 0, 1, 0, 1.0f, time, -1, 0);
	trap->G2API_RemoveBone(ghoul2, "pelvis", 0);
}

static qboolean CG_TurnPelvisToLegs(void* ghoul2, const int time, const int blend_ms, int* first_out)
{
	float frame = 0.0f, speed = 0.0f;
	int first = 0, last = 0, flags = 0;
	if (!trap->G2API_GetBoneAnim(ghoul2, "model_root", time, &frame, &first, &last, &flags, &speed, NULL, 0) || last <= first)
	{
		return qfalse;
	}
	frame = frame < (float)first ? (float)first : frame >(float)(last - 1) ? (float)(last - 1) : frame;
	// only the root's animation flags. G2API_GetBoneAnim gives all of the bone's flags, and G2API_SetBoneAnim keeps
	// whatever it is given: the root's BONE_ANGLES_POSTMULT on the pelvis made the renderer use the pelvis matrix as a
	// rotation - and that matrix holds the foot IK numbers (BONE_FOOT_IK, CG_FootIK: weight, game time...), not a
	// rotation. The pelvis then had no size in two directions and the bones below it were thrown far away (10^5 - 10^6
	// units); the robes and capes on them were drawn as long flat strips, or the figure vanished
	flags &= BONE_ANIM_TOTAL & ~BONE_ANIM_BLEND;
	trap->G2API_SetBoneAnim(ghoul2, 0, "pelvis", first, last, blend_ms > 0 ? flags | BONE_ANIM_BLEND : flags, speed, time, frame, blend_ms);
	if (first_out)
	{
		*first_out = first;
	}
	return qtrue;
}

// (2026-12-12) g_vehicleModernControls: how far a walker's head is turned from its legs toward its pilot's view, as far
// as lookYaw (BG_WalkerHeadYaw, WalkerNPC.c) - its model's head (below) and the crosshair (cg_draw.c); the game turns
// the head on its model the same way (w_saber.c), so the guns fire where this one shows. 0: the old (no pilot, cvar 0)
extern float BG_WalkerHeadYaw(const vehicleInfo_t* info, float viewYaw, float bodyYaw);
float CG_WalkerHeadYaw(const centity_t* veh)
{
	const int owner = veh->currentState.owner;

	if (!g_vehicleModernControls.integer || !veh->m_pVehicle || !veh->m_pVehicle->m_pVehicleInfo
		|| veh->m_pVehicle->m_pVehicleInfo->type != VH_WALKER || owner < 0 || owner >= MAX_CLIENTS)
	{
		return 0.0f;
	}
	return BG_WalkerHeadYaw(veh->m_pVehicle->m_pVehicleInfo, owner == cg.predictedPlayerState.clientNum
		? cg.predictedPlayerState.viewangles[YAW] : cg_entities[owner].lerpAngles[YAW], veh->lerpAngles[YAW]);
}

// the turn clips of the stance a figure's legs are in. qfalse: it has none
static qboolean CG_TurnClips(const entityState_t* es, const int animIndex, turnState_t* st)
{
	const int anim = es->legsAnim;
	if (animIndex < 0 || animIndex >= MAX_ANIM_FILES || !bgAllAnims[animIndex].anims || anim < 0 || anim >= MAX_ANIMATIONS
		|| !BG_IsHumanoidAnims(bgAllAnims[animIndex].anims))
	{
		return qfalse; // a model with a skeleton of its own
	}
	// (a character with a style plays that style's copy of the Master set, in which the base stance has the style's
	// frames: the table's row - a NAME in the Master set - is found by the frames)
	const animation_t* mine = bgAllAnims[animIndex].anims;
	if (!mine || mine[anim].numFrames <= 0)
	{
		return qfalse;
	}
	if (st->forTable == mine && st->forAnim == anim && st->forFirstFrame == mine[anim].firstFrame)
	{
		return st->left >= 0 ? qtrue : qfalse;
	}
	st->forTable = mine;
	st->forAnim = anim;
	st->forFirstFrame = mine[anim].firstFrame;
	st->left = st->right = -1;

	// SP 1a9d7ed: a gun stance's shot, reload and recharge clips (bg_gunStance) begin and end in the stance and stand as
	// it stands - they take the stance's turn clips (they were no stances here: while he fired, his legs slid round with
	// the view)
	const int gun_stance = BG_GunStanceOfClip(anim);
	const int stands_as = gun_stance >= 0 && gun_stance < MAX_ANIMATIONS && mine[gun_stance].numFrames > 0 ? gun_stance : anim;

	const turnStance_t* found = NULL;
	for (size_t i = 0; i < sizeof(cg_turnStances) / sizeof(cg_turnStances[0]); i++)
	{
		const turnStance_t* row = &cg_turnStances[i];
		if (row->stance < 0 || row->stance >= MAX_TOTALANIMATIONS)
		{
			continue;
		}
		if (bgHumanoidAnimations[row->stance].numFrames > 0 && bgHumanoidAnimations[row->stance].firstFrame == mine[stands_as].firstFrame
			&& bgHumanoidAnimations[row->stance].numFrames == mine[stands_as].numFrames)
		{
			found = row;
			if (row->stance == stands_as)
			{
				break;
			}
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
	const int count = (int)(dir > 0 ? sizeof(cg_turnCurveLeft) / sizeof(cg_turnCurveLeft[0]) : sizeof(cg_turnCurveRight) / sizeof(cg_turnCurveRight[0]));
	if (count < 2 || !curve[count - 1])
	{
		return 1.0f;
	}
	const float f = frame < 0.0f ? 0.0f : frame > count - 1 ? (float)(count - 1) : frame;
	const int i = (int)f;
	const int j = i + 1 < count ? i + 1 : i;
	return (curve[i] + (curve[j] - curve[i]) * (f - (float)i)) / curve[count - 1];
}

// Called from BG_G2PlayerAngles (bg_pmove.c) in the cgame, once the legs' yaw is found. qtrue: the figure stands and
// its legs are held - '*legsYaw' is where they stand
qboolean CG_TurnInPlace(void* ghoul2, const entityState_t* es, const int time, const float viewYaw, float* legsYaw, const int animIndex)
{
	const int num = es->number;
	if (!ghoul2 || num < 0 || num >= MAX_GENTITIES)
	{
		return qfalse;
	}
	turnState_t* st = &cg_turnState[num];
	if (!st->callTime || time < st->callTime || time - st->callTime > 250)
	{
		// this figure was not looked at a moment ago (a new map, out of sight, another figure with this number): what is
		// remembered is not its own
		if (st->dir || st->ending || st->outUntil)
		{
			CG_TurnReleasePelvis(ghoul2, time);
		}
		st->dir = 0;
		st->lastTime = 0;
		st->forTable = NULL;
		st->ending = qfalse;
		st->outUntil = 0;
	}
	st->callTime = time;
	const int blend_in = cg_turnInPlaceBlend.integer ? TURN_BLEND_IN_MS : 0;
	const int blend_out = cg_turnInPlaceBlend.integer ? TURN_BLEND_OUT_MS : 0;
	if (st->outUntil)
	{
		// a blend back into the legs' animation: when it is over the pelvis plays what the legs play, and is given back.
		// (The legs' animation has changed meanwhile: given back at once.)
		float frame = 0.0f, speed = 0.0f;
		int first = 0, last = 0, flags = 0;
		const qboolean same = trap->G2API_GetBoneAnim(ghoul2, "model_root", time, &frame, &first, &last, &flags, &speed, NULL, 0)
			&& first == st->outFirst ? qtrue : qfalse;
		if (!same || time >= st->outUntil || time + 2000 < st->outUntil)
		{
			CG_TurnReleasePelvis(ghoul2, time);
			st->outUntil = 0;
		}
	}

	const qboolean own = cg.snap && num == cg.snap->ps.clientNum ? qtrue : qfalse;
	const qboolean stands = cg_turnInPlace.integer && (cg_turnInPlace.integer != 2 || own) && !(es->eFlags & EF_DEAD)
		&& es->groundEntityNum != ENTITYNUM_NONE && fabsf(es->pos.trDelta[0]) < 1.0f && fabsf(es->pos.trDelta[1]) < 1.0f
		&& !es->forceFrame && !es->heldByClient && es->weapon != WP_EMPLACED_GUN && CG_TurnClips(es, animIndex, st) ? qtrue : qfalse;
	if (!stands)
	{
		if (st->dir || st->ending)
		{
			// he walks off in the middle of a step: the pelvis goes back to the legs' animation - blended from the step's pose
			if (blend_out && !(es->eFlags & EF_DEAD) && CG_TurnPelvisToLegs(ghoul2, time, blend_out, &st->outFirst))
			{
				st->outUntil = time + blend_out + 30;
			}
			else
			{
				CG_TurnReleasePelvis(ghoul2, time);
			}
		}
		st->dir = 0;
		st->ending = qfalse;
		st->lastTime = 0;
		return qfalse;
	}

	if (!st->lastTime || time < st->lastTime || time - st->lastTime > 250)
	{
		// he has just come to stand: the legs stay as they were drawn last
		if (st->dir || st->ending)
		{
			CG_TurnReleasePelvis(ghoul2, time);
		}
		st->legsYaw = *legsYaw;
		st->dir = 0;
		st->ending = qfalse;
	}

	if (st->dir)
	{
		// where the clip is: its frame, read back from the pelvis bone
		float frame = 0.0f, speed = 0.0f;
		int first = 0, last = 0, flags = 0;
		if (trap->G2API_GetBoneAnim(ghoul2, "pelvis", time, &frame, &first, &last, &flags, &speed, NULL, 0) && first == st->clipFirst)
		{
			const float at = frame - (float)st->clipFirst;
			// DH 2026-12-03 (Jace: "it's only missing quiet footsteps when the playermodels are turning"): the step's clip
			// plays on the pelvis bone only - the legs' animation stays the stance - so a turn had no footsteps. The clip's two
			// landings (TURN_STEPS, measured in each clip: the first frame a foot stands again after its swing) are played
			// as its frames pass them, quiet ones (FOOTSTEP_R / _L: the walk sounds). Not through animevents.cfg: single
			// player keeps 1000 events per block (the size is in the saved games), and the Master's LOWEREVENTS with a
			// style's own lines are about there already - 476 lines more would have been dropped.
			const int step_at = (int)floorf(at);
			if (step_at != st->stepAt)
			{
				for (int k = 0; k < 2; k++)
				{
					if (st->stepFrame[k] > st->stepAt && st->stepFrame[k] <= step_at)
					{
						CG_PlayerFootsteps(&cg_entities[num], (footstepType_t)st->stepFoot[k]);
						if (cg_turnInPlaceDebug.integer && own)
						{
							Com_Printf("turn in place: footstep %s at frame %d of the clip\n", st->stepFoot[k] == FOOTSTEP_L ? "left" : "right", st->stepFrame[k]);
						}
					}
				}
				st->stepAt = step_at;
			}
			// how far the step goes: as far as he has looked round since it began, at most 90 degrees - never less
			// than it was going to be
			const float looked = AngleSubtract(viewYaw, st->fromYaw) * (float)st->dir;
			if (looked > st->total)
			{
				st->total = looked > 90.0f ? 90.0f : looked;
			}
			st->legsYaw = st->fromYaw + (float)st->dir * st->total * CG_TurnCurve(st->dir, at);
			if (at >= (float)(st->clipFrames - 1) - 0.01f)
			{
				// the clip's last frame: the step is done. The pelvis still holds its pose - the next step is blended from
				// it, or (below) it is blended back into the stance
				st->legsYaw = st->fromYaw + (float)st->dir * st->total;
				st->dir = 0;
				st->ending = qtrue;
				if (cg_turnInPlaceDebug.integer && own)
				{
					Com_Printf("turn in place: step done, legs %.0f view %.0f\n", st->legsYaw, viewYaw);
				}
			}
		}
		else
		{
			st->dir = 0; // (something else took the pelvis bone: the legs stay where they have come to)
		}
	}

	float start_at = cg_turnInPlaceStart.value;
	start_at = start_at < 20.0f ? 20.0f : start_at > 90.0f ? 90.0f : start_at;
	if (!st->dir)
	{
		const float off = AngleSubtract(viewYaw, st->legsYaw);
		if (fabsf(off) > start_at)
		{
			const int clip = off > 0.0f ? st->left : st->right;
			const animation_t* anim = &st->forTable[clip];
			if (anim->numFrames >= 2 && anim->frameLerp)
			{
				st->dir = off > 0.0f ? 1 : -1;
				st->fromYaw = st->legsYaw;
				st->total = fabsf(off) > 90.0f ? 90.0f : fabsf(off);
				st->clipFirst = anim->firstFrame;
				st->clipFrames = anim->numFrames;
				st->stepAt = -1;
				st->stepFrame[0] = st->stepFrame[1] = -1;
				for (size_t k = 0; k < sizeof(cg_turnSteps) / sizeof(cg_turnSteps[0]); k++)
				{
					const turnSteps_t* row = &cg_turnSteps[k];
					if (row->clip == clip)
					{
						st->stepFrame[0] = row->frameA;
						st->stepFoot[0] = row->footA;
						st->stepFrame[1] = row->frameB;
						st->stepFoot[1] = row->footB;
						break;
					}
				}
				if (blend_in && !st->ending && !st->outUntil)
				{
					// (the pelvis plays nothing of its own yet, and a blend needs an animation to blend FROM: it takes the
					// legs' own animation first, as it stands right now)
					CG_TurnPelvisToLegs(ghoul2, time, 0, NULL);
				}
				trap->G2API_SetBoneAnim(ghoul2, 0, "pelvis", anim->firstFrame, anim->firstFrame + anim->numFrames,
					blend_in ? BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND : BONE_ANIM_OVERRIDE_FREEZE, 50.0f / fabsf((float)anim->frameLerp), time, -1, blend_in);
				st->ending = qfalse;
				st->outUntil = 0;
				if (cg_turnInPlaceDebug.integer && own)
				{
					Com_Printf("turn in place: step %s, legs %.0f view %.0f, clip %d (%d frames)\n", st->dir > 0 ? "left" : "right", st->legsYaw, viewYaw,
						clip, anim->numFrames);
				}
			}
		}
	}

	if (st->ending)
	{
		// the step is done and no other follows it: the pelvis goes back into the legs' own animation, blended
		if (blend_out && CG_TurnPelvisToLegs(ghoul2, time, blend_out, &st->outFirst))
		{
			st->outUntil = time + blend_out + 30;
		}
		else
		{
			CG_TurnReleasePelvis(ghoul2, time);
		}
		st->ending = qfalse;
	}

	// he turns faster than the legs step: they are dragged along
	{
		float most = cg_turnInPlaceMax.value;
		most = most < start_at + 5.0f ? start_at + 5.0f : most;
		const float off = AngleSubtract(viewYaw, st->legsYaw);
		if (fabsf(off) > most)
		{
			const float pull = off > 0.0f ? off - most : off + most;
			st->legsYaw += pull;
			st->fromYaw += pull;
		}
	}
	st->legsYaw = AngleNormalize360(st->legsYaw);
	st->fromYaw = AngleNormalize360(st->fromYaw);
	*legsYaw = st->legsYaw;
	st->lastTime = time;
	return qtrue;
}

static void CG_G2PlayerAngles(centity_t* cent, matrix3_t legs, vec3_t legs_angles)
{
	clientInfo_t* ci = NULL;

	if (!(cent->currentState.eFlags & EF_DEAD) && !(cent->currentState.eFlags & EF_RAG))
	{// alive (respawned): a saber that was stuck in the last body no longer stops the ragdoll
		cent->saberStuckNoRag = qfalse;
	}
	//rww - now do ragdoll stuff
	if (cent->currentState.eFlags & EF_DEAD || cent->currentState.eFlags & EF_RAG)
	{
		vec3_t forced_angles = { 0 };

		VectorClear(forced_angles);
		forced_angles[YAW] = cent->lerpAngles[YAW];

		if (CG_RagDoll(cent, forced_angles))
		{
			//if we managed to go into the rag state, give our ent axis the forced angles and return.
			AnglesToAxis(forced_angles, legs);
			VectorCopy(forced_angles, legs_angles);
			return;
		}
	}
	else if (cent->isRagging)
	{
		CG_JoltRagUndraw(cent);
		cent->isRagging = qfalse;
		CG_RagDollStop(cent); // (his animation goes on)
		CG_RagFallEnded(cent);
	}

	if (cent->currentState.eType == ET_NPC)
	{
		ci = cent->npcClient;
		assert(ci);
	}
	else
	{
		ci = &cgs.clientinfo[cent->currentState.number];
	}

	//rww - Quite possibly the most arguments for a function ever.
	if (BG_AnimSetIsHumanoidLike(cent->localAnimIndex))
	{
		//don't do these things on non-humanoids
		vec3_t look_angles = { 0 };
		const entityState_t* emplaced = NULL;

		if (cent->currentState.hasLookTarget)
		{
			VectorSubtract(cg_entities[cent->currentState.lookTarget].lerpOrigin, cent->lerpOrigin, look_angles);
			vectoangles(look_angles, look_angles);
			ci->lookTime = cg.time + 1000;
		}
		else
		{
			VectorCopy(cent->lerpAngles, look_angles);
		}
		look_angles[PITCH] = 0;

		if (cent->currentState.otherentityNum2)
		{
			emplaced = &cg_entities[cent->currentState.otherentityNum2].currentState;
		}

		BG_G2PlayerAngles(cent->ghoul2, ci->bolt_motion, &cent->currentState, cg.time,
			cent->lerpOrigin, cent->lerpAngles, legs, legs_angles, &cent->pe.torso.yawing,
			&cent->pe.torso.pitching,
			&cent->pe.legs.yawing, &cent->pe.torso.yawAngle, &cent->pe.torso.pitchAngle,
			&cent->pe.legs.yawAngle,
			cg.frametime, cent->turAngles, cent->modelScale, ci->legsAnim, ci->torsoAnim, &ci->corrTime,
			look_angles, ci->lastHeadAngles, ci->lookTime, emplaced, &ci->superSmoothTime,
			cent->currentState.ManualBlockingFlags, cent->localAnimIndex);

		if (cent->currentState.heldByClient && cent->currentState.heldByClient <= MAX_CLIENTS)
		{
			//then put our arm in this client's hand
			//is index+1 because index 0 is valid.
			const int held_by_index = cent->currentState.heldByClient - 1;
			centity_t* other = &cg_entities[held_by_index];

			if (other && other->ghoul2 && ci->bolt_lhand)
			{
				mdxaBone_t boltMatrix = { 0 };
				vec3_t bolt_org = { 0 };

				trap->G2API_GetBoltMatrix(other->ghoul2, 0, ci->bolt_lhand, &boltMatrix, other->turAngles,
					other->lerpOrigin, cg.time, cgs.game_models, other->modelScale);
				BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, bolt_org);

				BG_IK_MoveArm(cent->ghoul2, ci->bolt_lhand, cg.time, &cent->currentState,
					cent->currentState.torsoAnim/*BOTH_DEAD1*/, bolt_org, &cent->ikStatus, cent->lerpOrigin,
					cent->lerpAngles, cent->modelScale, 500, qfalse);
			}
		}
		else if (cent->ikStatus)
		{
			//make sure we aren't IKing if we don't have anyone to hold onto us.
			BG_IK_MoveArm(cent->ghoul2, ci->bolt_lhand, cg.time, &cent->currentState,
				cent->currentState.torsoAnim/*BOTH_DEAD1*/, vec3_origin, &cent->ikStatus, cent->lerpOrigin,
				cent->lerpAngles, cent->modelScale, 500, qtrue);
		}
	}
	else if (cent->m_pVehicle && cent->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
	{
		vec3_t look_angles = { 0 };

		VectorCopy(cent->lerpAngles, legs_angles);
		legs_angles[PITCH] = 0;
		AnglesToAxis(legs_angles, legs);

		VectorCopy(cent->lerpAngles, look_angles);
		look_angles[YAW] = look_angles[ROLL] = 0;
		//(2026-12-12) g_vehicleModernControls: the head also turns toward the pilot's view (as the game, w_saber.c)
		look_angles[YAW] = CG_WalkerHeadYaw(cent);

		BG_G2ATSTAngles(cent->ghoul2, cg.time, look_angles);
	}
	else
	{
		if (cent->currentState.eType == ET_NPC &&
			cent->currentState.NPC_class == CLASS_VEHICLE &&
			cent->m_pVehicle &&
			cent->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
		{
			//fighters actually want to take pitch and roll into account for the axial angles
			VectorCopy(cent->lerpAngles, legs_angles);
			AnglesToAxis(legs_angles, legs);
		}
		else if (cent->currentState.eType == ET_NPC &&
			cent->currentState.m_iVehicleNum &&
			cent->currentState.NPC_class != CLASS_VEHICLE)
		{
			//an NPC bolted to a vehicle should use the full angles
			VectorCopy(cent->lerpAngles, legs_angles);
			AnglesToAxis(legs_angles, legs);
		}
		else
		{
			vec3_t nh_angles = { 0 };

			if (cent->currentState.eType == ET_NPC &&
				cent->currentState.NPC_class == CLASS_VEHICLE &&
				cent->m_pVehicle &&
				cent->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER)
			{
				//yeah, a hack, sorry.
				VectorSet(nh_angles, 0, cent->lerpAngles[YAW], cent->lerpAngles[ROLL]);
			}
			else
			{
				VectorSet(nh_angles, 0, cent->lerpAngles[YAW], 0);
			}
			AnglesToAxis(nh_angles, legs);
		}
	}

	//See if we have any bone angles sent from the server
	CG_G2ServerBoneAngles(cent);
}

//==========================================================================

/*
===============
CG_TrailItem
===============
*/
#if 0
static void CG_TrailItem(centity_t* cent, qhandle_t hModel) {
	refEntity_t		ent;
	vec3_t			angles;
	matrix3_t		axis;

	VectorCopy(cent->lerpAngles, angles);
	angles[PITCH] = 0;
	angles[ROLL] = 0;
	AnglesToAxis(angles, axis);

	memset(&ent, 0, sizeof(ent));
	VectorMA(cent->lerpOrigin, -16, axis[0], ent.origin);
	ent.origin[2] += 16;
	angles[YAW] += 90;
	AnglesToAxis(angles, ent.axis);

	ent.hModel = hModel;
	trap->R_AddRefEntityToScene(&ent);
}
#endif

/*
===============
CG_PlayerFlag
===============
*/
static void CG_PlayerFlag(centity_t* cent, const qhandle_t h_model)
{
	refEntity_t ent = { 0 };
	vec3_t angles = { 0 };
	matrix3_t axis = { 0 };
	vec3_t bolt_org = { 0 }, t_ang = { 0 }, get_ang = { 0 }, right = { 0 };
	mdxaBone_t boltMatrix = { 0 };
	clientInfo_t* ci = NULL;

	if (cent->currentState.number == cg.snap->ps.clientNum
		&& !cg.renderingThirdPerson && !cg_trueguns.integer
		&& cg.snap->ps.weapon != WP_SABER)
	{
		return;
	}

	if (!cent->ghoul2)
	{
		return;
	}

	if (cent->currentState.eType == ET_NPC)
	{
		ci = cent->npcClient;
		assert(ci);
	}
	else
	{
		ci = &cgs.clientinfo[cent->currentState.number];
	}

	VectorSet(t_ang, cent->turAngles[PITCH], cent->turAngles[YAW], cent->turAngles[ROLL]);

	trap->G2API_GetBoltMatrix(cent->ghoul2, 0, ci->bolt_llumbar, &boltMatrix, t_ang, cent->lerpOrigin, cg.time,
		cgs.game_models, cent->modelScale);
	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, bolt_org);

	BG_GiveMeVectorFromMatrix(&boltMatrix, POSITIVE_X, t_ang);
	vectoangles(t_ang, t_ang);

	VectorCopy(cent->lerpAngles, angles);

	bolt_org[2] -= 12;
	VectorSet(get_ang, 0, cent->lerpAngles[1], 0);
	AngleVectors(get_ang, 0, right, 0);
	bolt_org[0] += right[0] * 8;
	bolt_org[1] += right[1] * 8;
	bolt_org[2] += right[2] * 8;

	angles[PITCH] = -cent->lerpAngles[PITCH] / 2 - 30;
	angles[YAW] = t_ang[YAW] + 270;

	AnglesToAxis(angles, axis);

	memset(&ent, 0, sizeof ent);
	VectorMA(bolt_org, 24, axis[0], ent.origin);

	angles[ROLL] += 20;
	AnglesToAxis(angles, ent.axis);

	ent.hModel = h_model;

	ent.modelScale[0] = 0.5;
	ent.modelScale[1] = 0.5;
	ent.modelScale[2] = 0.5;
	ScaleModelAxis(&ent);

	/*
	if (cent->currentState.number == cg.snap->ps.clientNum)
	{ //If we're the current client (in third person), render the flag on our back transparently
		ent.renderfx |= RF_FORCE_ENT_ALPHA;
		ent.shaderRGBA[3] = 100;
	}
	*/
	//FIXME: Not doing this at the moment because sorting totally messes up

	trap->R_AddRefEntityToScene(&ent);
}

/*
===============
CG_PlayerPowerups
===============
*/
#define ARMOR_EFFECT_TIMES	500

static void CG_PlayerPowerups(centity_t* cent)
{
	const int powerups = cent->currentState.powerups;
	const int health = cg.snap->ps.stats[STAT_HEALTH];

	if (!powerups)
	{
		return;
	}

	if (health < 1)
	{
		return;
	}
	// quad gives a dlight
	if (powerups & 1 << PW_MEDITATE)
	{
		if (cg.snap->ps.fd.forcePower < 50)
		{
			trap->R_AddLightToScene(cent->lerpOrigin, 200 + (rand() & 31), 1, 0.2f, 0.2f);
		}
		else
		{
			trap->R_AddLightToScene(cent->lerpOrigin, 200 + (rand() & 31), 0.2f, 0.2f, 1);
		}
	}

	if (cent->currentState.eType == ET_NPC)
		assert(cent->npcClient);

	// redflag
	if (powerups & 1 << PW_REDFLAG)
	{
		CG_PlayerFlag(cent, cgs.media.redFlagModel);
		trap->R_AddLightToScene(cent->lerpOrigin, 200 + (rand() & 31), 1.0, 0.2f, 0.2f);
	}

	// blueflag
	if (powerups & 1 << PW_BLUEFLAG)
	{
		CG_PlayerFlag(cent, cgs.media.blueFlagModel);
		trap->R_AddLightToScene(cent->lerpOrigin, 200 + (rand() & 31), 0.2f, 0.2f, 1.0);
	}

	// neutralflag
	if (powerups & 1 << PW_NEUTRALFLAG)
	{
		trap->R_AddLightToScene(cent->lerpOrigin, 200 + (rand() & 31), 1.0, 1.0, 1.0);
	}

	// Personal Shields
	//------------------------
	if (powerups & 1 << PW_BATTLESUIT)
	{
		//float diff = cent->ps.powerups[PW_BATTLESUIT] - cg.time;
		//float t;
		//refEntity_t		ent;

		//memset(&ent, 0, sizeof(ent));

		//if (diff > 0)
		//{
		//	t = 1.0f - (diff / (ARMOR_EFFECT_TIMES * 2.0f));
		//	// Only display when we have damage
		//	if (t < 0.0f || t > 1.0f)
		//	{
		//	}
		//	else
		//	{
		//		ent->shaderRGBA[0] = ent->shaderRGBA[1] = ent->shaderRGBA[2] = 255.0f * t;
		//		ent->shaderRGBA[3] = 255;
		//		ent->renderfx &= ~RF_ALPHA_FADE;
		//		ent->renderfx |= RF_RGB_TINT;
		//		ent->customShader = cgs.media.playerShieldDamage;

		//		cgi_R_AddRefEntityToScene(ent);
		//	}
		//}
	}

	// Galak Mech shield bubble
	//------------------------------------------------------
	if (powerups & 1 << PW_GALAK_SHIELD)
	{
		refEntity_t tent = { 0 };

		assert(cent->ghoul2);
		const int bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "thoracic");
		//assert(bolt > -1);

		memset(&tent, 0, sizeof(refEntity_t));

		tent.reType = RT_LATHE;

		// Setting up the 2d control points, these get swept around to make a 3D lathed model
		VectorSet2(tent.axis[0], 0.5, 0); // start point of curve
		VectorSet2(tent.axis[1], 50, 85); // control point 1
		VectorSet2(tent.axis[2], 135, -100); // control point 2
		VectorSet2(tent.oldorigin, 0, -90); // end point of curve

		/*if (cent->currentState.poisonTime && cent->poisonTime + 1000 > cg.time)
		{
			VectorCopy(cent->pos4, tent.lightingOrigin);
			tent.frame = cent->client->poisonTime;
		}*/

		mdxaBone_t boltMatrix = { 0 };
		const vec3_t angles = { 0, 0, 0 };

		trap->G2API_GetBoltMatrix(cent->ghoul2, 0, bolt, &boltMatrix, angles, cent->lerpOrigin, cg.time,
			cgs.game_models,
			cent->modelScale);
		BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, tent.origin); // pass in the emitter origin here

		tent.endTime = cent->fx_time + 1000;
		// if you want the shell to build around the guy, pass in a time that is 1000ms after the start of the turn-on-effect
		tent.customShader = trap->R_RegisterShader("gfx/effects/irid_shield");

		trap->R_AddRefEntityToScene(&tent);
	}
	if (powerups & 1 << PW_FORCE_PUSH)
	{
		if (cg.snap->ps.fd.forcePower < 50)
		{
			trap->R_AddLightToScene(cent->lerpOrigin, 200 + (rand() & 31), 1, 0.2f, 0.2f);
		}
		else
		{
			trap->R_AddLightToScene(cent->lerpOrigin, 200 + (rand() & 31), 0.2f, 0.2f, 1);
		}
	}
	if (powerups & 1 << PW_PULL)
	{
		if (cg.snap->ps.fd.forcePower < 50)
		{
			trap->R_AddLightToScene(cent->lerpOrigin, 200 + (rand() & 31), 1, 0.2f, 0.2f);
		}
		else
		{
			trap->R_AddLightToScene(cent->lerpOrigin, 200 + (rand() & 31), 0.2f, 0.2f, 1);
		}
	}

	if (powerups & 1 << PW_FORCE_PROJECTILE)
	{
		trap->R_AddLightToScene(cent->lerpOrigin, 125, 1.0f, 0.25f, 0.75f);
	}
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
	refEntity_t ent = { 0 };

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
	trap->R_AddRefEntityToScene(&ent);
}

/*
===============
CG_PlayerFloatSprite

Same as above but allows custom RGBA values
===============
*/
#if 0
static void CG_PlayerFloatSpriteRGBA(centity_t* cent, qhandle_t shader, vec4_t rgba) {
	int				rf;
	refEntity_t		ent;

	if (cent->currentState.number == cg.snap->ps.clientNum && !cg.renderingThirdPerson) {
		rf = RF_THIRD_PERSON;		// only show in mirrors
	}
	else {
		rf = 0;
	}

	memset(&ent, 0, sizeof(ent));
	VectorCopy(cent->lerpOrigin, ent.origin);
	ent.origin[2] += 48;
	ent.reType = RT_SPRITE;
	ent.customShader = shader;
	ent.radius = 10;
	ent.renderfx = rf;
	ent.shaderRGBA[0] = rgba[0];
	ent.shaderRGBA[1] = rgba[1];
	ent.shaderRGBA[2] = rgba[2];
	ent.shaderRGBA[3] = rgba[3];
	trap->R_AddRefEntityToScene(&ent);
}
#endif

/*
===============
CG_PlayerSprites

Float sprites over the player's head
===============
*/
static void CG_PlayerSprites(const centity_t* cent)
{
	//	int		team;

	if (cg.snap &&
		CG_IsMindTricked(cent->currentState.trickedentindex,
			cent->currentState.trickedentindex2,
			cent->currentState.trickedentindex3,
			cent->currentState.trickedentindex4,
			cg.snap->ps.clientNum))
	{
		return; //this entity is mind-tricking the current client, so don't render it
	}

	if (cent->currentState.eFlags & EF_CONNECTION)
	{
		CG_PlayerFloatSprite(cent, cgs.media.connectionShader);
		return;
	}

	// (DH 2026-12-07) voice chat: the icon over everyone who talks, but not over the player our camera follows (the
	// third person camera sits right behind his head, the icon would fill the middle of the screen; the list on the
	// left shows him)
	if (cent->vChatTime > cg.time
		|| cent->currentState.eType != ET_NPC && cg.snap && cent->currentState.number != cg.snap->ps.clientNum
		&& CG_VoipSpeaking(cent->currentState.number))
	{
		CG_PlayerFloatSprite(cent, cgs.media.vchatShader);
	}
	else if (cent->currentState.eType != ET_NPC && //don't draw talk balloons on NPCs
		cent->currentState.eFlags & EF_TALK)
	{
		CG_PlayerFloatSprite(cent, cgs.media.balloonShader);
	}
}

/*
===============
CG_PlayerShadow

Returns the Z component of the surface being shadowed

  should it return a full plane instead of a Z?
===============
*/
#define	SHADOW_DISTANCE		128

static qboolean CG_PlayerShadow(centity_t* const cent, float* const shadowPlane)
{
	vec3_t end = { 0 };
	const vec3_t maxs = { 15, 15, 2 };
	const vec3_t mins = { -15, -15, 0 };
	trace_t trace = { 0 };
	float radius = 24.0f;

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

	if (cent->currentState.eFlags & EF_DEAD)
	{
		return qfalse;
	}

	if (CG_IsMindTricked(cent->currentState.trickedentindex,
		cent->currentState.trickedentindex2,
		cent->currentState.trickedentindex3,
		cent->currentState.trickedentindex4,
		cg.snap->ps.clientNum))
	{
		return qfalse; //this entity is mind-tricking the current client, so don't render it
	}
	if (cent->currentState.NPC_class == CLASS_SAND_CREATURE)
	{
		//sand creatures have no shadow
		return qfalse;
	}

	if (cg_shadows.integer == 1)
	{
		//dropshadow
		if (cent->currentState.m_iVehicleNum &&
			cent->currentState.NPC_class != CLASS_VEHICLE)
		{
			//riding a vehicle, no dropshadow
			return qfalse;
		}
	}
	// send a trace down from the player to the ground
	VectorCopy(cent->lerpOrigin, end);
	if (cg_shadows.integer == 2)
	{
		//stencil
		end[2] -= 4096.0f;

		trap->CM_Trace(&trace, cent->lerpOrigin, end, mins, maxs, 0, MASK_PLAYERSOLID, 0);

		if (trace.fraction == 1.0 || trace.startsolid || trace.allsolid)
		{
			trace.endpos[2] = cent->lerpOrigin[2] - 25.0f;
		}
	}
	else
	{
		end[2] -= SHADOW_DISTANCE;

		trap->CM_Trace(&trace, cent->lerpOrigin, end, mins, maxs, 0, MASK_PLAYERSOLID, 0);

		// no shadow if too high
		if (trace.fraction == 1.0 || trace.startsolid || trace.allsolid)
		{
			return qfalse;
		}
	}

	if (cg_shadows.integer == 2)
	{
		//stencil shadows need plane to be on ground
		*shadowPlane = trace.endpos[2];
	}
	else
	{
		*shadowPlane = trace.endpos[2] + 1;
	}

	if (cg_shadows.integer != 1)
	{
		// no mark for stencil or projection shadows
		return qtrue;
	}

	// fade the shadow out with height
	const float alpha = 1.0 - trace.fraction;

	// bk0101022 - hack / FPE - bogus planes?
	//assert( DotProduct( trace.plane.normal, trace.plane.normal ) != 0.0f )

	// add the mark as a temporary, so it goes directly to the renderer
	// without taking a spot in the cg_marks array
	if (cent->currentState.NPC_class == CLASS_REMOTE
		|| cent->currentState.NPC_class == CLASS_SEEKER)
	{
		radius = 8.0f;
	}
	CG_ImpactMark(cgs.media.shadowMarkShader, trace.endpos, trace.plane.normal,
		cent->pe.legs.yawAngle, alpha, alpha, alpha, 1, qfalse, radius, qtrue);

	return qtrue;
}

/*
===============
CG_PlayerSplash

Draw a mark at the water surface
===============
*/
/*
==========================
CG_PlayerSplash

Creates a water‑surface wake mark when a player’s feet enter water
but their head remains above it.

Behaviour preserved exactly.
==========================
*/
static void CG_PlayerSplash(const centity_t* cent)
{
	vec3_t      start = { 0 };
	vec3_t      end = { 0 };
	trace_t     trace = { 0 };
	polyVert_t  verts[4] = { 0 };

	// Explicitly zero-initialize verts to avoid uninitialized memory warnings.
	memset(verts, 0, sizeof(verts));

	// Splash marks require shadows to be enabled.
	if (cg_shadows.integer == 0)
	{
		return;
	}

	// Check feet position (24 units below origin)
	VectorCopy(cent->lerpOrigin, end);
	end[2] -= 24.0f;

	// If feet are not in liquid, no splash.
	int contents = CG_PointContents(end, 0);
	if ((contents & (CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA)) == 0)
	{
		return;
	}

	// Check head position (32 units above origin)
	VectorCopy(cent->lerpOrigin, start);
	start[2] += 32.0f;

	// If head is still submerged, no splash.
	contents = CG_PointContents(start, 0);
	if ((contents & (CONTENTS_SOLID | CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA)) != 0)
	{
		return;
	}

	// Trace downward to find the liquid surface.
	trap->CM_Trace(
		&trace,
		start,
		end,
		NULL,
		NULL,
		0,
		CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA,
		0);

	if (trace.fraction == 1.0f)
	{
		return;
	}

	// -----------------------------
	// Build a 64×64 quad on surface
	// -----------------------------
	const float halfSize = 32.0f;

	// Vertex 0
	VectorCopy(trace.endpos, verts[0].xyz);
	verts[0].xyz[0] -= halfSize;
	verts[0].xyz[1] -= halfSize;
	verts[0].st[0] = 0.0f;
	verts[0].st[1] = 0.0f;
	verts[0].modulate[0] = 255;
	verts[0].modulate[1] = 255;
	verts[0].modulate[2] = 255;
	verts[0].modulate[3] = 255;

	// Vertex 1
	VectorCopy(trace.endpos, verts[1].xyz);
	verts[1].xyz[0] -= halfSize;
	verts[1].xyz[1] += halfSize;
	verts[1].st[0] = 0.0f;
	verts[1].st[1] = 1.0f;
	verts[1].modulate[0] = 255;
	verts[1].modulate[1] = 255;
	verts[1].modulate[2] = 255;
	verts[1].modulate[3] = 255;

	// Vertex 2
	VectorCopy(trace.endpos, verts[2].xyz);
	verts[2].xyz[0] += halfSize;
	verts[2].xyz[1] += halfSize;
	verts[2].st[0] = 1.0f;
	verts[2].st[1] = 1.0f;
	verts[2].modulate[0] = 255;
	verts[2].modulate[1] = 255;
	verts[2].modulate[2] = 255;
	verts[2].modulate[3] = 255;

	// Vertex 3
	VectorCopy(trace.endpos, verts[3].xyz);
	verts[3].xyz[0] += halfSize;
	verts[3].xyz[1] -= halfSize;
	verts[3].st[0] = 1.0f;
	verts[3].st[1] = 0.0f;
	verts[3].modulate[0] = 255;
	verts[3].modulate[1] = 255;
	verts[3].modulate[2] = 255;
	verts[3].modulate[3] = 255;

	// Submit the quad to the renderer.
	trap->R_AddPolysToScene(cgs.media.wakeMarkShader, 4, verts, 1);
}

#define REFRACT_EFFECT_DURATION		500

// A force push / pull just started (PW_DISINT_4 came on, PW_PULL with it for a pull; not grip, which also uses it):
// tell the renderer, whose mesh cloth then blows the capes and robes in front of the user (renderer command
// meshcloth_push). Each client works it out from the snapshot, so nothing new is sent over the network.
// cg_clothForcePush scales it, 0 = off.
static void CG_ClothForcePush(const centity_t* cent)
{
	static qboolean wasOn[MAX_GENTITIES];
	const int num = cent->currentState.number;
	if (num < 0 || num >= MAX_GENTITIES)
	{
		return;
	}
	const qboolean on = (cent->currentState.powerups & 1 << PW_DISINT_4) && !(cent->currentState.forcePowersActive & 1 << FP_GRIP) ? qtrue : qfalse;
	const qboolean started = on && !wasOn[num] ? qtrue : qfalse;
	wasOn[num] = on;
	if (!started || cg_clothForcePush.value <= 0.0f)
	{
		return;
	}
	vec3_t fwd = { 0 }, org = { 0 };
	AngleVectors(cent->lerpAngles, fwd, NULL, NULL);
	VectorCopy(cent->lerpOrigin, org);
	org[2] += 32.0f;
	const float strength = (cent->currentState.powerups & 1 << PW_PULL ? -500.0f : 800.0f) * cg_clothForcePush.value;
	trap->SendConsoleCommand(va("meshcloth_push %.0f %.0f %.0f %.3f %.3f %.3f %.0f 400\n",
		org[0], org[1], org[2], fwd[0], fwd[1], fwd[2], strength));
}

// SJE cg_clothFans (1 = on, other values scale how far the stream runs ahead of the push, 0 = off), as SP: the map's
// pushers - trigger_push (jump pads, air streams, fans) and the triggers that fire a target_push - blow the capes and
// robes of the characters in them: a stream of air in the push direction (renderer commands meshcloth_windzone /
// meshcloth_windzones_clear; the renderer keeps it on a character for a moment after a push threw it out of the
// trigger). The game lists the active pushers in CS_CLOTH_ZONES (G_ClothWindZones: box and push velocity, nine whole
// numbers each). The stream moves with the push and runs ahead of it by 1.6 times its speed, at most CG_FAN_AHEAD
// units/s, so cloth carried along by the push still streams its way: a jump pad blows the cape up, not down. Sent
// again when the list or cg_clothFans changes and at CG_Init (a new map, a new renderer).
#define CG_FAN_AHEAD 1800.0f
static qboolean cg_clothZonesUp = qfalse;	// the world is loaded (cg_clothFans' update also runs when it is registered)

void CG_ClothWindZonesUp(void)
{
	cg_clothZonesUp = qtrue;
	CG_ClothWindZones();
}

void CG_ClothWindZones(void)
{
	if (!cg_clothZonesUp)
	{
		return;
	}
	trap->SendConsoleCommand("meshcloth_windzones_clear\n");
	if (cg_clothFans.value <= 0.0f)
	{
		return;
	}
	const char* p = CG_ConfigString(CS_CLOTH_ZONES);
	for (;;)
	{
		float v[9];
		int k = 0;
		while (k < 9)
		{
			while (*p == ' ')
			{
				p++;
			}
			if (!*p)
			{
				break;
			}
			v[k++] = atof(p);
			while (*p && *p != ' ')
			{
				p++;
			}
		}
		if (k < 9)
		{
			break;
		}
		vec3_t dir, air;
		VectorCopy(v + 6, dir);
		const float speed = VectorNormalize(dir);
		if (speed < 1.0f)
		{
			continue;
		}
		float ahead = speed * 1.6f;
		if (ahead > CG_FAN_AHEAD)
		{
			ahead = CG_FAN_AHEAD;
		}
		VectorScale(dir, speed + ahead * cg_clothFans.value, air);
		trap->SendConsoleCommand(va("meshcloth_windzone %.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f\n", v[0], v[1], v[2],
			v[3], v[4], v[5], air[0], air[1], air[2], speed));
	}
}

// Grass force waves (2026-10-27): when someone's force push or pull starts (PW_DISINT_4 came on, PW_PULL with it for a
// pull; not grip) or their repulse blast goes off, tell the renderer (renderer command grass_wave), which sends a wave
// through the grass in front of them (all round for repulse). r_grassForceWave in the renderer scales it, 0 = off.
static void CG_GrassForceWave(const centity_t* cent)
{
	static qboolean pushWasOn[MAX_GENTITIES];
	static qboolean repulseWasOn[MAX_GENTITIES];
	const int num = cent->currentState.number;
	if (num < 0 || num >= MAX_GENTITIES)
	{
		return;
	}
	const qboolean push = (cent->currentState.powerups & 1 << PW_DISINT_4) && !(cent->currentState.forcePowersActive & 1 << FP_GRIP) ? qtrue : qfalse;
	const qboolean repulse = cent->currentState.eFlags & EF_BODYPUSH && cent->currentState.torsoAnim == BOTH_SUPERPUSH ? qtrue : qfalse;
	const qboolean pushStarted = push && !pushWasOn[num] ? qtrue : qfalse;
	const qboolean repulseStarted = repulse && !repulseWasOn[num] ? qtrue : qfalse;
	pushWasOn[num] = push;
	repulseWasOn[num] = repulse;
	if (!pushStarted && !repulseStarted)
	{
		return;
	}
	vec3_t fwd = { 0 };
	AngleVectors(cent->lerpAngles, fwd, NULL, NULL);
	int type = 0;		// push
	float range = 640.0f;
	if (repulseStarted)
	{
		type = 2;
		range = 448.0f;
	}
	else if (cent->currentState.powerups & 1 << PW_PULL)
	{
		type = 1;
		range = 512.0f;
	}
	trap->SendConsoleCommand(va("grass_wave %d %.0f %.0f %.0f %.3f %.3f %d %.0f\n", cg.time,
		cent->lerpOrigin[0], cent->lerpOrigin[1], cent->lerpOrigin[2], fwd[0], fwd[1], type, range));
}

static void CG_ForcePushBlur(vec3_t org, centity_t* cent)
{
	if (com_outcast.integer == 2) // NO EFFECT
	{
		//no effect
		return;
	}

	if (!cent || !cg_renderToTextureFX.integer)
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
		ex->refEntity.customShader = trap->R_RegisterShader("gfx/effects/forcePush");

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
		ex->refEntity.customShader = trap->R_RegisterShader("gfx/effects/forcePush");
	}
	else if (com_outcast.integer == 1)
	{
		localEntity_t* ex = CG_AllocLocalEntity();
		ex->leType = LE_PUFF;
		ex->refEntity.reType = RT_SPRITE;

		if (cent->currentState.powerups & 1 << PW_FORCE_PUSH_RHAND)
		{
			ex->radius = 8.0f;
		}
		else
		{
			ex->radius = 2.0f;
		}
		ex->startTime = cg.time;
		ex->endTime = ex->startTime + 120;
		VectorCopy(org, ex->pos.trBase);
		ex->pos.trTime = cg.time;
		ex->pos.trType = TR_LINEAR;

		if (cent->currentState.powerups & 1 << PW_FORCE_PUSH_RHAND)
		{
			VectorScale(cg.refdef.viewaxis[1], 255, ex->pos.trDelta);
		}
		else
		{
			VectorScale(cg.refdef.viewaxis[1], 55, ex->pos.trDelta);
		}

		ex->color[0] = 24;
		ex->color[1] = 32;
		ex->color[2] = 40;
		ex->refEntity.customShader = trap->R_RegisterShader("gfx/effects/forcePush");

		ex = CG_AllocLocalEntity();
		ex->leType = LE_PUFF;
		ex->refEntity.reType = RT_SPRITE;
		ex->refEntity.rotation = 180.0f;

		if (cent->currentState.powerups & 1 << PW_FORCE_PUSH_RHAND)
		{
			ex->radius = 8.0f;
		}
		else
		{
			ex->radius = 2.0f;
		}
		ex->startTime = cg.time;
		ex->endTime = ex->startTime + 120;
		VectorCopy(org, ex->pos.trBase);
		ex->pos.trTime = cg.time;
		ex->pos.trType = TR_LINEAR;

		if (cent->currentState.powerups & 1 << PW_FORCE_PUSH_RHAND)
		{
			VectorScale(cg.refdef.viewaxis[1], -255, ex->pos.trDelta);
		}
		else
		{
			VectorScale(cg.refdef.viewaxis[1], -55, ex->pos.trDelta);
		}

		ex->color[0] = 24;
		ex->color[1] = 32;
		ex->color[2] = 40;
		ex->refEntity.customShader = trap->R_RegisterShader("gfx/effects/forcePush");
	}
	else
	{
		//superkewl "refraction" (well sort of) effect -rww
		refEntity_t ent = { 0 };
		vec3_t ang = { 0 };
		float scale = 0.0f;

		if (!cent->bodyFadeTime)
		{
			//the duration for the expansion and fade
			cent->bodyFadeTime = cg.time + REFRACT_EFFECT_DURATION;
		}

		//closer tDif is to 0, the closer we are to
		//being "done"
		const int t_dif = cent->bodyFadeTime - cg.time;

		if (REFRACT_EFFECT_DURATION - t_dif < 200)
		{
			//stop following the hand after a little and stay in a fixed spot
			//save the initial spot of the effect
			VectorCopy(org, cent->pushEffectOrigin);
		}

		//scale from 1.0f to 0.1f then hold at 0.1 for the rest of the duration
		if (cent->currentState.powerups & 1 << PW_PULL)
		{
			scale = (float)(REFRACT_EFFECT_DURATION - t_dif) * 0.003f;
		}
		else
		{
			scale = (float)t_dif * 0.003f;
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
		float alpha = (float)t_dif * 0.488f;

		if (alpha > 244.0f)
		{
			alpha = 244.0f;
		}
		else if (alpha < 0.0f)
		{
			alpha = 0.0f;
		}

		memset(&ent, 0, sizeof ent);
		ent.shaderTime = (cent->bodyFadeTime - REFRACT_EFFECT_DURATION) / 1000.0f;

		VectorCopy(cent->pushEffectOrigin, ent.origin);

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

		VectorScale(ent.axis[0], scale, ent.axis[0]);
		VectorScale(ent.axis[1], scale, ent.axis[1]);
		VectorScale(ent.axis[2], scale, ent.axis[2]);

		ent.hModel = cgs.media.halfShieldModel;
		ent.customShader = cgs.media.refractionShader; //cgs.media.cloakedShader;
		ent.nonNormalizedAxes = qtrue;

		//make it partially transparent so it blends with the background
		ent.renderfx = RF_DISTORTION | RF_FORCE_ENT_ALPHA;
		ent.shaderRGBA[0] = 255.0f;
		ent.shaderRGBA[1] = 255.0f;
		ent.shaderRGBA[2] = 255.0f;
		ent.shaderRGBA[3] = alpha;

		trap->R_AddRefEntityToScene(&ent);
	}
}

static void CG_ForceRepulseRefraction(vec3_t org, centity_t* cent, vec3_t colour)
{
	if (!cent || !cg_renderToTextureFX.integer)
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
		ex->refEntity.customShader = trap->R_RegisterShader("gfx/effects/forcePush");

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
		ex->refEntity.customShader = trap->R_RegisterShader("gfx/effects/forcePush");
	}
	else
	{
		//superkewl "refraction" (well sort of) effect -rww
		refEntity_t ent = { 0 };
		vec3_t ang = { 0 };
		float scale = 0.0f;
		float alpha = 0.0f;

		if (!cent->bodyFadeTime)
		{
			//the duration for the expansion and fade
			cent->bodyFadeTime = cg.time + REFRACT_EFFECT_DURATION;
		}

		//closer tDif is to 0, the closer we are to
		//being "done"
		const int t_dif = cent->bodyFadeTime - cg.time;

		if (REFRACT_EFFECT_DURATION - t_dif < 200)
		{
			//stop following the hand after a little and stay in a fixed spot
			//save the initial spot of the effect
			VectorCopy(org, cent->pushEffectOrigin);
		}

		//scale from 1.0f to 0.1f then hold at 0.1 for the rest of the duration
		if ((cent->currentState.weapon == WP_NONE || cent->currentState.weapon == WP_MELEE)
			&& cent->currentState.forcePowersActive & 1 << FP_PUSH && cent->currentState.groundEntityNum ==
			ENTITYNUM_NONE)
		{
			scale = 1.0f;
		}
		else if (cent->currentState.powerups & 1 << PW_PULL)
		{
			scale = (float)(REFRACT_EFFECT_DURATION - t_dif) * 0.003f;
		}
		else
		{
			scale = (float)t_dif * 0.003f;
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
		if ((cent->currentState.weapon == WP_NONE || cent->currentState.weapon == WP_MELEE)
			&& cent->currentState.forcePowersActive & 1 << FP_PUSH && cent->currentState.groundEntityNum ==
			ENTITYNUM_NONE)
		{
			alpha = 244.0f;
		}
		else
		{
			alpha = (float)t_dif * 0.488f;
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
		ent.shaderTime = (cent->bodyFadeTime - REFRACT_EFFECT_DURATION) / 1000.0f;

		VectorCopy(cent->pushEffectOrigin, ent.origin);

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

		VectorScale(ent.axis[0], scale, ent.axis[0]);
		VectorScale(ent.axis[1], scale, ent.axis[1]);
		VectorScale(ent.axis[2], scale, ent.axis[2]);

		ent.hModel = cgs.media.halfShieldModel;
		ent.customShader = cgs.media.refractionShader; //cgs.media.cloakedShader;
		ent.nonNormalizedAxes = qtrue;

		//make it partially transparent so it blends with the background
		ent.renderfx = RF_DISTORTION | RF_FORCE_ENT_ALPHA;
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

		trap->R_AddRefEntityToScene(&ent);
	}
}

static const char* cg_pushBoneNames[] =
{
	"cranium",
	"lower_lumbar",
	"rhand",
	"lhand",
	"ltibia",
	"rtibia",
	"lradius",
	"rradius",
	NULL
};

static void CG_ForcePushBodyBlur(centity_t* cent)
{
	mdxaBone_t boltMatrix = { 0 };

	if (!BG_AnimSetIsHumanoidLike(cent->localAnimIndex))
	{
		//Sorry, the humanoid IS IN ANOTHER CASTLE.
		return;
	}

	if (cg.snap &&
		CG_IsMindTricked(cent->currentState.trickedentindex,
			cent->currentState.trickedentindex2,
			cent->currentState.trickedentindex3,
			cent->currentState.trickedentindex4,
			cg.snap->ps.clientNum))
	{
		return; //this entity is mind-tricking the current client, so don't render it
	}

	assert(cent->ghoul2);

	for (int i = 0; cg_pushBoneNames[i]; i++)
	{
		vec3_t fx_org = { 0 };
		//go through all the bones we want to put a blur effect on
		const int bolt = trap->G2API_AddBolt(cent->ghoul2, 0, cg_pushBoneNames[i]);

		if (cent->currentState.NPC_class == CLASS_HAZARD_TROOPER
			|| cent->currentState.NPC_class == CLASS_ROCKETTROOPER
			|| cent->currentState.NPC_class == CLASS_SABER_DROID
			|| cent->currentState.NPC_class == CLASS_WAMPA
			|| cent->currentState.NPC_class == CLASS_ASSASSIN_DROID
			|| cent->currentState.NPC_class == CLASS_RANCOR)
		{
			if (bolt == -1)
			{
				//don't use bones
			}
		}
		else
		{
			if (bolt == -1)
			{
				assert(!"You've got an invalid bone/bolt name in cg_pushBoneNames");
				continue;
			}
		}

		trap->G2API_GetBoltMatrix(cent->ghoul2, 0, bolt, &boltMatrix, cent->turAngles, cent->lerpOrigin, cg.time,
			cgs.game_models, cent->modelScale);
		BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, fx_org);

		if ((cent->currentState.weapon == WP_NONE || cent->currentState.weapon == WP_MELEE)
			&& cent->currentState.forcePowersActive & 1 << FP_PUSH && cent->currentState.groundEntityNum ==
			ENTITYNUM_NONE)
		{
			vec3_t blue = { 0 };
			VectorScale(colorTable[CT_LTBLUE1], 255.0f, blue);
			CG_ForceRepulseRefraction(fx_org, NULL, blue);
		}
		else
		{
			if (com_outcast.integer == 0) //JKA
			{
				//standard effect, don't be refractive (for now)
				CG_ForcePushBlur(fx_org, NULL);
			}
			else if (com_outcast.integer == 1) //JKO
			{
				//standard effect, don't be refractive (for now)
				CG_ForcePushBlur(fx_org, NULL);
			}
			else if (com_outcast.integer == 2) // NO EFFECT
			{
				//no effect
			}
			else // BACKUP
			{
				//standard effect, don't be refractive (for now)
				CG_ForcePushBlur(fx_org, NULL);
			}
		}
	}
}

static void CG_ForceBlurSP(const vec3_t org, const qboolean dark)
{
	for (int k = 0; k < 2; k++)
	{
		localEntity_t* ex = CG_AllocLocalEntity();
		ex->leType = LE_PUFF;
		ex->refEntity.reType = RT_SPRITE;
		ex->refEntity.rotation = k ? 180.0f : 0.0f;
		ex->radius = 2.0f;
		ex->startTime = cg.time;
		ex->endTime = ex->startTime + 120;
		VectorCopy(org, ex->pos.trBase);
		ex->pos.trTime = cg.time;
		ex->pos.trType = TR_LINEAR;
		VectorScale(cg.refdef.viewaxis[1], k ? -55 : 55, ex->pos.trDelta);
		ex->color[0] = dark ? 60 : 24;
		ex->color[1] = dark ? 8 : 32;
		ex->color[2] = dark ? 8 : 40;
		ex->refEntity.customShader = trap->R_RegisterShader("gfx/effects/forcePush");
	}
}

/*
===============
Saber slice (Jedi Survivor style cuts, see g_combat.c G_SaberSlice)

The server sends each cut on the flying piece (G2_MODELPART_SLICE), with who
goes with its cut-away side (the cut's owners, decided by the server at the
cut: rd-common/tr_types.h "A cut's OWNERS"). The first
time we see a piece we copy the body for it and add the cut to both. The cuts
are kept per centity in bone space; CG_SaberSliceApply turns them into the
world space planes the renderer wants (RF_SABERSLICE), draws the glowing cut
faces for the vanilla renderer and puffs embers while a cut is still hot.
===============
*/
void CG_SaberSliceClear(centity_t* cent)
{
	cent->saberSliceCount = 0;
	cent->saberSliceInvert = 0;
	cent->saberSliceGhoul2 = NULL;
}

// reads the start of a file for the skeletons of bg_sliceowned.cpp
static int CG_SaberSliceReadFile(const char* path, void* buffer, const int max_len)
{
	fileHandle_t file = 0;
	int len = trap->FS_Open(path, &file, FS_READ);
	if (!file)
	{
		return -1;
	}
	len = len > max_len ? max_len : len;
	if (len > 0)
	{
		trap->FS_Read(buffer, len, file);
	}
	trap->FS_Close(file);
	return len;
}

// what the cut 'cut' of 'cent' does to each of 'bones' (names that stay where they are), by the cut's owners as the
// server decided them (as single player g_combat.cpp G_SaberSliceBoneModes): BG_SLICEOWNED_KEEP / PLANE / GONE, -1 the
// skeleton has no such bone. qfalse: the cut has no owners (an older server, g_saberSliceOwned 0) - judged as before.
qboolean CG_SaberSliceOwnedModes(const centity_t* cent, const int cut, const char* const* bones, const int count, signed char* modes)
{
	char gla[MAX_QPATH] = { 0 };
	if (!cent || cut < 0 || cut >= cent->saberSliceCount || cut >= MAX_SABER_SLICES || !cent->ghoul2 || cent->saberSliceOwned[cut][0] == 0.0f)
	{
		return qfalse;
	}
	trap->G2API_GetGLAName(cent->ghoul2, 0, gla);
	return BG_SliceOwnedModes(gla, CG_SaberSliceReadFile, cent->saberSliceBone[cut], cent->saberSliceOwned[cut], bones, count, modes);
}

// ircg: the body queue copy of a dead player keeps the player's cuts
void CG_SaberSliceTransfer(centity_t* body, centity_t* from)
{
	if (body && from && from->saberSliceCount > 0)
	{
		body->saberSliceCount = from->saberSliceCount;
		body->saberSliceInvert = 0;
		memcpy(body->saberSliceBone, from->saberSliceBone, sizeof body->saberSliceBone);
		memcpy(body->saberSlicePlane, from->saberSlicePlane, sizeof body->saberSlicePlane);
		memcpy(body->saberSliceOwned, from->saberSliceOwned, sizeof body->saberSliceOwned);
		memcpy(body->saberSliceOrder, from->saberSliceOrder, sizeof body->saberSliceOrder);
		memcpy(body->saberSliceTime, from->saberSliceTime, sizeof body->saberSliceTime);
		body->saberSliceGhoul2 = body->ghoul2;
		body->saberSliceFxTime = 0;
	}
	else if (body)
	{
		CG_SaberSliceClear(body);
	}
	if (from)
	{
		CG_SaberSliceClear(from);
	}
}

static qboolean CG_SaberSliceUseCaps(void)
{
	char renderer[64] = { 0 };
	if (cg_saberSliceCaps.integer <= 0)
	{
		return qfalse;
	}
	if (cg_saberSliceCaps.integer >= 2)
	{
		return qtrue;
	}
	// rend2 draws the inside of the body as molten metal by itself
	trap->Cvar_VariableStringBuffer("cl_renderer", renderer, sizeof renderer);
	return strstr(renderer, "rend2") ? qfalse : qtrue;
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

static qboolean CG_SaberSliceBoneModel(void* ghoul2, const char* bone, mdxaBone_t* m, int* bolt_out)
{
	vec3_t no_scale = { 0, 0, 0 };
	const int bolt = trap->G2API_AddBolt(ghoul2, 0, bone);
	if (bolt_out)
	{
		*bolt_out = bolt;
	}
	if (bolt < 0)
	{
		return qfalse;
	}
	// no angles, no origin, no scale: the model space the renderer skins the vertices in
	return trap->G2API_GetBoltMatrix(ghoul2, 0, bolt, m, vec3_origin, vec3_origin, cg.time, cgs.game_models, no_scale);
}

// the cut table asks whether the model's skeleton has a bone
static int CG_SaberSliceHasBone(void* ghoul2, const char* name)
{
	return trap->G2API_AddBolt(ghoul2, 0, name) >= 0;
}

// the bone segment a cut slot uses on this model's skeleton (tr_types.h SaberSlice_Seg), NULL if none
static const saberSliceSeg_t* CG_SaberSliceSeg(void* ghoul2, const int slot)
{
	return ghoul2 ? SaberSlice_FindSeg(slot, CG_SaberSliceHasBone, ghoul2) : NULL;
}

// DH 2026-12-03 (as SP): the middle of a cut's face on the drawn model - where the bone line of slot b crosses the cut's
// plane (world) - with the bone's direction u and how straight the plane stands on it (nu, at least 0.3). qfalse: no
// such segment on this skeleton.
static qboolean CG_SaberSliceFaceCenter(const centity_t* cent, const refEntity_t* ent, const int b, const float* world_plane, vec3_t center,
	vec3_t u, float* nu_out)
{
	mdxaBone_t m_joint = { 0 }, m_child = { 0 };
	vec3_t joint = { 0 }, child = { 0 }, j = { 0 }, c = { 0 };
	float nu = 0, t = 0, seg = 0;
	const saberSliceSeg_t* slice_seg = CG_SaberSliceSeg(cent->ghoul2, b);
	if (!slice_seg || !CG_SaberSliceBoneModel(cent->ghoul2, slice_seg->bone, &m_joint, NULL)
		|| !CG_SaberSliceBoneModel(cent->ghoul2, slice_seg->child, &m_child, NULL))
	{
		return qfalse;
	}
	VectorSet(j, m_joint.matrix[0][3], m_joint.matrix[1][3], m_joint.matrix[2][3]);
	VectorSet(c, m_child.matrix[0][3], m_child.matrix[1][3], m_child.matrix[2][3]);
	CG_SaberSliceModelToWorld(ent, j, joint);
	CG_SaberSliceModelToWorld(ent, c, child);
	VectorSubtract(child, joint, u);
	seg = VectorNormalize(u);
	if (seg < 0.5f)
	{
		return qfalse;
	}
	nu = DotProduct(world_plane, u);
	if (fabs(nu) < 0.3f)
	{
		nu = nu < 0.0f ? -0.3f : 0.3f;
	}
	// where the bone line crosses the plane
	t = (world_plane[3] - DotProduct(world_plane, joint)) / nu;
	if (t < -seg)
	{
		t = -seg;
	}
	else if (t > seg * 2.0f)
	{
		t = seg * 2.0f;
	}
	VectorMA(joint, t, u, center);
	*nu_out = nu;
	return qtrue;
}

/*
Which of the entity's cuts have their face on it (DH 2026-12-03, as SP g_combat.cpp G_SaberSliceFaces). A body and each
piece are the WHOLE model and the renderer leaves out what the cuts took; a cut's glowing face was drawn on every entity
that has the cut in its list - also on the body whose stump a later cut gave to a piece (a disc at the unseen bone beside
the body). Cuts with their owners (all of them, as single player) decide by those: what a cut does to a segment's bone is
what is drawn (CG_SaberSliceOwnedModes). Without owners each cut's slot decides, as for the saber's hits in the game
(g_combat.c G_SaberSliceFleshAt): the cut's own segment, and the spine after a trunk cut, by the plane; a limb's later
segments go with the cut's piece; after a trunk cut every other limb with the side its first joint is on. Asked where
the bone line crosses the cut - the middle of the face, where CG_SaberSliceDrawCap lays it. Bit s: cut s. All bits when
the cuts cannot be judged; cg_saberSliceGone 0: all bits.
*/
#define CG_SLICEHAS_KEEP	0
#define CG_SLICEHAS_PLANE	1
#define CG_SLICEHAS_GONE	2

// is 'later' on the same limb as 'slot', further out (a forearm after its upper arm)? One segment's child bone is the
// next one's anchor bone.
static qboolean CG_SaberSliceLater(const saberSliceSeg_t* const* seg, const int slot, const int later)
{
	const saberSliceSeg_t* at = slot >= 0 && slot < SABERSLICE_SLOT_COUNT ? seg[slot] : NULL;
	for (int guard = 0; at && guard < 4; guard++)
	{
		const saberSliceSeg_t* next = NULL;
		for (int b = 0; b < SABERSLICE_SLOT_COUNT && !next; b++)
		{
			if (seg[b] && seg[b] != at && !SaberSlice_IsTorso(b) && !Q_stricmp(seg[b]->bone, at->child))
			{
				if (b == later)
				{
					return qtrue;
				}
				next = seg[b];
			}
		}
		at = next;
	}
	return qfalse;
}

// the first segment of the limb 'slot' is on (the upper arm for a forearm)
static int CG_SaberSliceFirst(const saberSliceSeg_t* const* seg, int slot)
{
	for (int guard = 0; guard < 4; guard++)
	{
		int before = -1;
		for (int b = 0; b < SABERSLICE_SLOT_COUNT && before < 0; b++)
		{
			if (seg[b] && b != slot && !SaberSlice_IsTorso(b) && !SaberSlice_IsNeck(b) && !Q_stricmp(seg[b]->child, seg[slot]->bone))
			{
				before = b;
			}
		}
		if (before < 0)
		{
			break;
		}
		slot = before;
	}
	return slot;
}

// what the cut at 'cut_slot' (its plane in model space) leaves of the segment 'slot' to the side the body keeps
static int CG_SaberSliceRel(void* ghoul2, const saberSliceSeg_t* const* seg, const int cut_slot, const int slot, const float* plane)
{
	if (slot == cut_slot)
	{
		return CG_SLICEHAS_PLANE;
	}
	if (SaberSlice_IsTorso(cut_slot))
	{
		mdxaBone_t m = { 0 };
		if (SaberSlice_IsTorso(slot) || SaberSlice_IsNeck(slot))
		{
			return CG_SLICEHAS_PLANE; // the whole spine is cut by the plane
		}
		// a limb goes with the side its first joint is on
		return CG_SaberSliceBoneModel(ghoul2, seg[CG_SaberSliceFirst(seg, slot)]->bone, &m, NULL)
			&& m.matrix[0][3] * plane[0] + m.matrix[1][3] * plane[1] + m.matrix[2][3] * plane[2] - plane[3] > 0.0f
			? CG_SLICEHAS_GONE : CG_SLICEHAS_KEEP;
	}
	return CG_SaberSliceLater(seg, cut_slot, slot) ? CG_SLICEHAS_GONE : CG_SLICEHAS_KEEP;
}

static int CG_SaberSliceFaces(const centity_t* cent, const int count)
{
	// asked every frame the entity is drawn: kept a while (a face comes or goes with a new cut, hardly with the pose)
	static struct
	{
		void* ghoul2;
		int count;
		int newest;
		int invert;
		int time;
		int faces;
	} s_faces[MAX_GENTITIES];
	const saberSliceSeg_t* seg[SABERSLICE_SLOT_COUNT] = { NULL };
	const char* seg_bone[SABERSLICE_SLOT_COUNT] = { NULL };
	signed char cut_owned[MAX_SABER_SLICES][SABERSLICE_SLOT_COUNT] = { { 0 } };
	qboolean by_owners = qtrue;
	float plane[MAX_SABER_SLICES][4] = { { 0 } };
	const int all = (1 << count) - 1;
	const int num = cent->currentState.number;
	int faces = 0;
	if (!cg_saberSliceGone.integer || count <= 1 || num < 0 || num >= MAX_GENTITIES)
	{
		return all; // (one cut: its face is always the entity's)
	}
	if (s_faces[num].ghoul2 == cent->ghoul2 && s_faces[num].count == count && s_faces[num].newest == cent->saberSliceTime[count - 1]
		&& s_faces[num].invert == cent->saberSliceInvert && cg.time >= s_faces[num].time && cg.time < s_faces[num].time + 500)
	{
		return s_faces[num].faces;
	}
	s_faces[num].ghoul2 = cent->ghoul2;
	s_faces[num].count = count;
	s_faces[num].newest = cent->saberSliceTime[count - 1];
	s_faces[num].invert = cent->saberSliceInvert;
	s_faces[num].time = cg.time;
	s_faces[num].faces = all;
	for (int b = 0; b < SABERSLICE_SLOT_COUNT; b++)
	{
		seg[b] = CG_SaberSliceSeg(cent->ghoul2, b);
		seg_bone[b] = seg[b] ? seg[b]->bone : NULL;
	}
	for (int k = 0; k < count && by_owners; k++)
	{
		by_owners = CG_SaberSliceOwnedModes(cent, k, seg_bone, SABERSLICE_SLOT_COUNT, cut_owned[k]);
	}
	// the cuts' planes in model space
	for (int k = 0; k < count; k++)
	{
		mdxaBone_t m = { 0 };
		const int slot = cent->saberSliceBone[k];
		if (slot < 0 || slot >= SABERSLICE_SLOT_COUNT || !seg[slot] || !CG_SaberSliceBoneModel(cent->ghoul2, seg[slot]->bone, &m, NULL)
			|| !SaberSlice_PlaneFromBone((const float(*)[4])m.matrix, cent->saberSlicePlane[k], plane[k]))
		{
			return all;
		}
	}
	for (int s = 0; s < count; s++)
	{
		const int slot = cent->saberSliceBone[s];
		mdxaBone_t m_joint = { 0 }, m_child = { 0 };
		vec3_t joint = { 0 }, child = { 0 }, u = { 0 }, center = { 0 };
		qboolean owned = qtrue;
		float len = 0, nu = 0, t = 0;
		if (!CG_SaberSliceBoneModel(cent->ghoul2, seg[slot]->bone, &m_joint, NULL) || !CG_SaberSliceBoneModel(cent->ghoul2, seg[slot]->child, &m_child, NULL))
		{
			faces |= 1 << s;
			continue;
		}
		VectorSet(joint, m_joint.matrix[0][3], m_joint.matrix[1][3], m_joint.matrix[2][3]);
		VectorSet(child, m_child.matrix[0][3], m_child.matrix[1][3], m_child.matrix[2][3]);
		VectorSubtract(child, joint, u);
		len = VectorNormalize(u);
		nu = DotProduct(plane[s], u);
		if (fabs(nu) < 0.3f)
		{
			nu = nu < 0.0f ? -0.3f : 0.3f;
		}
		t = (plane[s][3] - DotProduct(plane[s], joint)) / nu;
		t = t < -len ? -len : t > len * 2.0f ? len * 2.0f : t;
		VectorMA(joint, t, u, center);
		for (int k = 0; k < count && owned; k++)
		{
			const float sign = (cent->saberSliceInvert & 1 << k) ? 1.0f : -1.0f; // a piece has its own cut's far side
			int rel = 0;
			if (k == s)
			{
				continue;
			}
			rel = by_owners ? (cut_owned[k][slot] == BG_SLICEOWNED_GONE ? CG_SLICEHAS_GONE : cut_owned[k][slot] == BG_SLICEOWNED_PLANE ? CG_SLICEHAS_PLANE
				: CG_SLICEHAS_KEEP) : CG_SaberSliceRel(cent->ghoul2, seg, cent->saberSliceBone[k], slot, plane[k]);
			if (rel == CG_SLICEHAS_PLANE)
			{
				owned = (DotProduct(plane[k], center) - plane[k][3]) * sign >= -1.0f ? qtrue : qfalse;
			}
			else
			{
				owned = (rel == CG_SLICEHAS_GONE) == (sign > 0.0f) ? qtrue : qfalse;
			}
		}
		if (owned)
		{
			faces |= 1 << s;
		}
	}
	s_faces[num].faces = faces;
	return faces;
}

// the glowing cut face: the bone's cross section (ellipse) laid on the cut plane
static void CG_SaberSliceDrawCap(const centity_t* cent, const refEntity_t* ent, const int b, const float* world_plane, const float heat, const float side)
{
	vec3_t u = { 0 }, n = { 0 }, center = { 0 }, a = { 0 }, c2 = { 0 };
	polyVert_t verts[16] = { 0 };
	byte col[4] = { 0 };
	float nu = 0, r = 0, rx = 0, ry = 0, scale = 1.0f, h = 0;
	const saberSliceSeg_t* slice_seg = CG_SaberSliceSeg(cent->ghoul2, b);
	if (!slice_seg || !CG_SaberSliceFaceCenter(cent, ent, b, world_plane, center, u, &nu))
	{
		return;
	}
	VectorCopy(world_plane, n);
	if (cent->modelScale[2] > 0.0f)
	{
		scale = cent->modelScale[2];
	}
	r = slice_seg->radius * scale * 0.95f;
	rx = r;
	ry = r;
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
	h = heat < 0.0f ? 0.0f : heat > 1.0f ? 1.0f : heat;
	col[0] = (byte)(110 + 145 * h);
	col[1] = (byte)(18 + 170 * h * h);
	col[2] = (byte)(6 + 70 * h * h * h);
	col[3] = (byte)(200 + 55 * h);

	for (int i = 0; i < 16; i++)
	{
		const float ang = 6.2831853f * i / 16;
		const float cs = cos(ang), sn = sin(ang);
		vec3_t p = { 0 };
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
	trap->R_AddPolysToScene(cgs.media.saberSliceCapShader ? cgs.media.saberSliceCapShader : cgs.media.whiteShader, 16, verts, 1);
}

/*
CG_SaberSliceApply: call on the final refEntity of a sliced body or piece, just
before it is added to the scene. Returns qfalse when a piece can't be placed
this frame (don't draw it, or the whole body would show).
*/
// a droid (NPC or bot, or a piece of one) is cut metal: hot metal cut face and sparks, no flesh (DH 2026-10-31)
static qboolean CG_SaberSliceIsMetal(const centity_t* cent)
{
	const centity_t* body = cent;
	if (cent->saberSliceInvert && cent->currentState.modelIndex >= 0 && cent->currentState.modelIndex < ENTITYNUM_WORLD)
	{
		body = &cg_entities[cent->currentState.modelIndex]; // a flying piece: its body (CG_SaberSlicePiece)
	}
	switch (body->currentState.NPC_class)
	{
	case CLASS_SBD: case CLASS_BATTLEDROID: case CLASS_GONK: case CLASS_INTERROGATOR: case CLASS_MARK1:
	case CLASS_MARK2: case CLASS_MOUSE: case CLASS_PROBE: case CLASS_PROTOCOL: case CLASS_R2D2: case CLASS_R5D2:
	case CLASS_SEEKER: case CLASS_REMOTE: case CLASS_SENTRY: case CLASS_DROIDEKA: case CLASS_ASSASSIN_DROID:
	case CLASS_SABER_DROID: case CLASS_GALAKMECH:
		return qtrue;
	default:
		break;
	}
	switch (body->currentState.botclass)
	{
	case BCLASS_SBD: case BCLASS_BATTLEDROID: case BCLASS_GONK: case BCLASS_INTERROGATOR: case BCLASS_MARK1:
	case BCLASS_MARK2: case BCLASS_MOUSE: case BCLASS_PROBE: case BCLASS_PROTOCOL: case BCLASS_R2D2: case BCLASS_R5D2:
	case BCLASS_SEEKER: case BCLASS_SENTRY: case BCLASS_DROIDEKA: case BCLASS_ASSASSIN_DROID: case BCLASS_SABER_DROID:
	case BCLASS_GALAKMECH:
		return qtrue;
	default:
		return qfalse;
	}
}

qboolean CG_SaberSliceApply(centity_t* cent, refEntity_t* ent)
{
	int count = 0;
	qboolean caps = qfalse;
	int cool_time = 0;
	float hottest = 0.0f;
	qboolean metal = qfalse;
	static fxHandle_t sparks_fx = 0;
	// which cuts have their face on this entity, and where the newest cut's face is for its embers (DH 2026-12-03)
	qboolean gone_on = qfalse, ember_at_face = qfalse;
	int faces = -1;
	vec3_t ember_at = { 0 }, ember_dir = { 0 };

	if (!cent || cent->saberSliceCount <= 0 || !ent || !ent->ghoul2 || !cent->ghoul2)
	{
		return qtrue;
	}
	if (cent->saberSliceGhoul2 != cent->ghoul2
		|| ((cent->currentState.eType == ET_PLAYER || cent->currentState.eType == ET_NPC) && !(cent->currentState.eFlags & EF_DEAD)))
	{
		// a new model or alive again: the cuts belonged to the old body
		CG_SaberSliceClear(cent);
		return qtrue;
	}
	if (!cg_dismember.integer)
	{
		return cent->saberSliceInvert ? qfalse : qtrue; // this client doesn't want to see dismemberment
	}

	count = cent->saberSliceCount < MAX_SABER_SLICES ? cent->saberSliceCount : MAX_SABER_SLICES;
	caps = CG_SaberSliceUseCaps();
	cool_time = cg_saberSliceCoolTime.integer > 100 ? cg_saberSliceCoolTime.integer : 100;
	metal = CG_SaberSliceIsMetal(cent);
	gone_on = cg_saberSliceGone.integer ? qtrue : qfalse;
	faces = gone_on ? CG_SaberSliceFaces(cent, count) : -1;

	ent->sliceCount = 0;
	ent->sliceInvert = 0;
	for (int s = 0; s < count; s++)
	{
		mdxaBone_t m = { 0 };
		float model_plane[4] = { 0 };
		const qboolean piece = (cent->saberSliceInvert & 1 << s) ? qtrue : qfalse;
		const saberSliceSeg_t* seg = CG_SaberSliceSeg(cent->ghoul2, cent->saberSliceBone[s]);
		if (!seg || !CG_SaberSliceBoneModel(cent->ghoul2, seg->bone, &m, NULL)
			|| !SaberSlice_PlaneFromBone((const float(*)[4])m.matrix, cent->saberSlicePlane[s], model_plane))
		{
			if (piece)
			{
				ent->renderfx &= ~RF_SABERSLICE;
				ent->sliceCount = 0;
				return qfalse; // the piece would show the whole body
			}
			continue; // the body just skips this cut for a frame
		}
		{
			const int n = ent->sliceCount++;
			const float heat = 1.0f - (float)(cg.time - cent->saberSliceTime[s]) / cool_time;
			CG_SaberSlicePlaneToWorld(ent, model_plane, ent->slicePlane[n]);
			ent->sliceBone[n] = cent->saberSliceBone[s];
			if (piece)
			{
				ent->sliceInvert |= 1 << n;
			}
			if (heat > hottest)
			{
				hottest = heat;
			}
			// only a face the entity has: a cut whose stump went with another piece has none here (its disc hung at the
			// unseen bone beside the body, DH 2026-12-03)
			if (caps && (faces & 1 << s) != 0)
			{
				// the body keeps the negative side, the piece the positive side
				CG_SaberSliceDrawCap(cent, ent, cent->saberSliceBone[s], ent->slicePlane[n], heat, piece ? 1.0f : -1.0f);
			}
			if (gone_on && s == count - 1 && heat > (metal ? 0.6f : 0.25f) && cent->saberSliceFxTime <= cg.time)
			{
				// the embers come from the newest cut's face itself, not from its anchor joint: on a piece that joint is
				// in its unseen rest - they hung beside the piece (DH 2026-12-03). Out of the face, away from the entity.
				vec3_t u = { 0 };
				float nu = 0.0f;
				ember_at_face = CG_SaberSliceFaceCenter(cent, ent, cent->saberSliceBone[s], ent->slicePlane[n], ember_at, u, &nu);
				VectorScale(ent->slicePlane[n], piece ? -1.0f : 1.0f, ember_dir);
			}
			// the renderer places the cut on the skeleton it draws (smoothed, ragdoll), so it gets the bone space
			// plane; the world plane above was only for the cap disc. Our bolt matrices are unsmoothed: a falling
			// ragdoll could show a cut off head on the body again (DH video 2026-10-31)
			memcpy(ent->slicePlane[n], cent->saberSlicePlane[s], sizeof(float) * 4);
			// ... and who goes with the cut-away side, as the server decided when it cut (0 0: not decided - the renderer
			// decides then when it first draws the cut, as before)
			ent->sliceOwned[n][0] = cent->saberSliceOwned[s][0];
			ent->sliceOwned[n][1] = cent->saberSliceOwned[s][1];
			ent->sliceBone[n] |= SABERSLICE_PLANE_LOCAL | (metal ? SABERSLICE_METAL : 0);
		}
	}
	if (ent->sliceCount <= 0)
	{
		ent->renderfx &= ~RF_SABERSLICE;
		return qtrue;
	}
	ent->renderfx |= RF_SABERSLICE;
	ent->sliceHeat = hottest < 0.0f ? 0.0f : hottest > 1.0f ? 1.0f : hottest;

	// embers and smoke from a hot cut (sparks from hot metal)
	if (hottest > (metal ? 0.6f : 0.25f) && cent->saberSliceFxTime <= cg.time)
	{
		int bolt = -1;
		mdxaBone_t m = { 0 };
		const saberSliceSeg_t* seg = CG_SaberSliceSeg(cent->ghoul2, cent->saberSliceBone[count - 1]);
		cent->saberSliceFxTime = cg.time + 700;
		if (metal && !sparks_fx)
		{
			sparks_fx = trap->FX_RegisterEffect("sparks/spark_nosnd");
		}
		if (ember_at_face)
		{
			trap->FX_PlayEffectID(metal && sparks_fx ? sparks_fx : cgs.effects.mSaberlimb_Bolton, ember_at, ember_dir, -1, -1, qfalse);
		}
		else if (seg && CG_SaberSliceBoneModel(cent->ghoul2, seg->bone, &m, &bolt) && bolt >= 0)
		{
			trap->FX_PlayBoltedEffectID(metal && sparks_fx ? sparks_fx : cgs.effects.mSaberlimb_Bolton, ent->origin, cent->ghoul2, bolt,
				cent->currentState.number, 0, 0, qtrue);
		}
	}
	return qtrue;
}

// pause every animating bone of the piece's copy where it is now
static void CG_SaberSliceFreeze(void* ghoul2, const char* bone)
{
	float frame = 0.0f;
	if (trap->G2API_GetBoneFrame(ghoul2, bone, cg.time, &frame, cgs.game_models, 0))
	{
		trap->G2API_SetBoneAnim(ghoul2, 0, bone, (int)frame, (int)frame + 1, BONE_ANIM_OVERRIDE_FREEZE, 1.0f, cg.time, frame, 0);
	}
}

// SJE 2026-12-02: the piece's model scale (CG_General sets cent->modelScale after this)
static void CG_SaberSlicePieceScale(const centity_t* cent, vec3_t scale)
{
	const float s = cent->currentState.iModelScale ? cent->currentState.iModelScale / 100.0f : 1.0f;
	VectorSet(scale, s, s, s);
}

// SJE 2026-12-02: puts the cut bone on lerpOrigin (as G2API_SetNewOrigin did): the model's origin goes back by the
// bone's model space position, turned with the piece
static void CG_SaberSlicePieceOrigin(centity_t* cent)
{
	mdxaBone_t m = { 0 };
	vec3_t no_scale = { 0, 0, 0 };
	vec3_t axis[3] = { { 0 } };
	vec3_t scale = { 0 };
	if (cent->saberSliceAnchorBolt < 0
		|| !trap->G2API_GetBoltMatrix(cent->ghoul2, 0, cent->saberSliceAnchorBolt, &m, vec3_origin, vec3_origin, cg.time,
			cgs.game_models, no_scale))
	{
		return;
	}
	AnglesToAxis(cent->lerpAngles, axis);
	CG_SaberSlicePieceScale(cent, scale);
	for (int i = 0; i < 3; i++)
	{
		VectorMA(cent->lerpOrigin, -m.matrix[i][3] * scale[i], axis[i], cent->lerpOrigin);
	}
}

// SJE 2026-12-02 (as SP item 565): a piece that has come to rest ragdolls like a corpse (broadsword), settling towards
// BOTH_DEADFLOP1 / 2, instead of lying in the stiff pose it was cut in. qfalse = no ragdoll for it.
static qboolean CG_SaberSlicePieceRagStart(centity_t* cent, const centity_t* body)
{
	mdxaBone_t m = { 0 };
	vec3_t scale = { 0 };
	int rag_anim = BOTH_DEADFLOP1;
	int pelvis = 0;
	const animation_t* anim = NULL;

	if (!broadsword.integer || !body || body->localAnimIndex < 0 || body->localAnimIndex >= MAX_ANIM_FILES
		|| !bgAllAnims[body->localAnimIndex].anims || !BG_AnimSetIsHumanoid(body->localAnimIndex)
		|| G_RagDollDisallowedClass(body->currentState.botclass))
	{
		return qfalse;
	}
	CG_SaberSlicePieceScale(cent, scale);
	pelvis = trap->G2API_AddBolt(cent->ghoul2, 0, "pelvis");
	if (pelvis >= 0 && trap->G2API_GetBoltMatrix(cent->ghoul2, 0, pelvis, &m, cent->lerpAngles, cent->lerpOrigin, cg.time,
		cgs.game_models, scale))
	{
		vec3_t dir = { 0 };
		BG_GiveMeVectorFromMatrix(&m, NEGATIVE_Z, dir);
		if (dir[2] > 0.1f)
		{
			rag_anim = BOTH_DEADFLOP2; // facing up
		}
	}
	anim = &bgAllAnims[body->localAnimIndex].anims[rag_anim];
	if (anim->numFrames <= 0)
	{
		return qfalse;
	}
	cent->saberSliceRagStart = anim->firstFrame;
	cent->saberSliceRagEnd = anim->firstFrame + anim->numFrames;
	VectorCopy(cent->lerpOrigin, cent->saberSliceRagOrg);
	VectorCopy(cent->lerpAngles, cent->saberSliceRagAngles);

	// the spine angles would fight the ragdoll, as CG_RagDoll
	CG_G2SetBoneAngles(cent->ghoul2, 0, "upper_lumbar", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
		NEGATIVE_Z, cgs.game_models, 0, cg.time);
	CG_G2SetBoneAngles(cent->ghoul2, 0, "lower_lumbar", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
		NEGATIVE_Z, cgs.game_models, 0, cg.time);
	CG_G2SetBoneAngles(cent->ghoul2, 0, "thoracic", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
		NEGATIVE_Z, cgs.game_models, 0, cg.time);
	CG_G2SetBoneAngles(cent->ghoul2, 0, "cervical", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
		NEGATIVE_Z, cgs.game_models, 0, cg.time);
	cent->saberSliceRagTime = cg.time;
	return qtrue;
}

// every frame once it ragdolls: it stays where it came to rest
static void CG_SaberSlicePieceRagDoll(centity_t* cent)
{
	sharedRagDollParams_t t_parms;
	sharedRagDollUpdateParams_t tu_parms;
	vec3_t scale = { 0 };

	memset(&t_parms, 0, sizeof t_parms);
	memset(&tu_parms, 0, sizeof tu_parms);
	CG_SaberSlicePieceScale(cent, scale);
	VectorCopy(cent->saberSliceRagOrg, cent->lerpOrigin);
	VectorCopy(cent->saberSliceRagAngles, cent->lerpAngles);

	t_parms.startFrame = cent->saberSliceRagStart;
	t_parms.endFrame = cent->saberSliceRagEnd;
	VectorCopy(cent->lerpAngles, t_parms.angles);
	VectorCopy(cent->lerpOrigin, t_parms.position);
	VectorCopy(scale, t_parms.scale);
	t_parms.me = cent->currentState.number;
	t_parms.collisionType = 1;
	t_parms.RagPhase = RP_DEATH_COLLISION;
	t_parms.fShotStrength = 4.0f;
	trap->G2API_SetRagDoll(cent->ghoul2, &t_parms);

	VectorCopy(cent->lerpAngles, tu_parms.angles);
	VectorCopy(cent->lerpOrigin, tu_parms.position);
	VectorCopy(scale, tu_parms.scale);
	tu_parms.me = cent->currentState.number;
	tu_parms.settleFrame = t_parms.endFrame - 1;
	VectorClear(tu_parms.velocity);
	trap->G2API_AnimateG2Models(cent->ghoul2, cg.time, &tu_parms);
}

/*
The order of a body's cuts (DH 2026-12-04). A piece inherits the cuts its body had before it. A client that sees a cut
body's pieces only later - it joined later, or the body was out of its sight when it was cut - gets them all at once,
in the order of their entity numbers, not of the cuts: a later piece took no earlier cut (an arm or head that had gone
with another piece was drawn on it too), an earlier piece took a later cut as one of its own. The server says which of
the body's cuts a piece is (s.frame: the cuts before it + 1, g_combat.c G_SaberSlice); the cuts of a body and of a piece
are kept in that order. An older server does not say (0): in the order this client sees them, as before.
*/
static int CG_SaberSliceOrderOf(const centity_t* piece)
{
	return piece->currentState.frame > 0 && piece->currentState.frame <= MAX_SABER_SLICES ? piece->currentState.frame - 1 : -1;
}

static qboolean CG_SaberSliceHasOrder(const centity_t* cent, const int order)
{
	for (int i = 0; i < cent->saberSliceCount && i < MAX_SABER_SLICES; i++)
	{
		if (cent->saberSliceOrder[i] == order)
		{
			return qtrue;
		}
	}
	return qfalse;
}

// the piece of the body's cut 'order' is in this snapshot but not taken yet: it is taken first
static qboolean CG_SaberSliceWaitFor(const centity_t* body, const int order)
{
	for (int i = 0; cg.snap && i < cg.snap->numEntities; i++)
	{
		const entityState_t* es = &cg.snap->entities[i];
		const centity_t* other = &cg_entities[es->number];
		if (es->eType == ET_GENERAL && es->weapon == G2_MODEL_PART && es->modelGhoul2 == G2_MODELPART_SLICE
			&& es->modelIndex == body->currentState.number && es->frame == order + 1 && (!other->ghoul2 || other->saberSliceGhoul2 != other->ghoul2))
		{
			return qtrue;
		}
	}
	return qfalse;
}

static void CG_SaberSliceCopyCut(centity_t* to, const int n, const centity_t* from, const int i)
{
	to->saberSliceBone[n] = from->saberSliceBone[i];
	memcpy(to->saberSlicePlane[n], from->saberSlicePlane[i], sizeof to->saberSlicePlane[n]);
	to->saberSliceOwned[n][0] = from->saberSliceOwned[i][0];
	to->saberSliceOwned[n][1] = from->saberSliceOwned[i][1];
	to->saberSliceTime[n] = from->saberSliceTime[i];
	to->saberSliceOrder[n] = from->saberSliceOrder[i];
}

// room for a cut at its place by order: the later ones move up one. Returns the place (the count has gone up)
static int CG_SaberSliceMakeRoom(centity_t* cent, const int order)
{
	int n = cent->saberSliceCount++;
	for (; n > 0 && cent->saberSliceOrder[n - 1] > order; n--)
	{
		CG_SaberSliceCopyCut(cent, n, cent, n - 1);
	}
	return n;
}

// a cut of the body that came before the piece's own, but that this client learnt only after it took the piece (that
// cut's piece was out of its sight): the piece gets it too
static void CG_SaberSliceCatchUp(centity_t* cent, const centity_t* body)
{
	int own = -1;
	if (CG_SaberSliceOrderOf(cent) < 0 || body->saberSliceGhoul2 != body->ghoul2)
	{
		return;
	}
	for (int s = 0; s < cent->saberSliceCount && s < MAX_SABER_SLICES; s++)
	{
		if (cent->saberSliceInvert & 1 << s)
		{
			own = s;
		}
	}
	for (int i = 0; own >= 0 && i < body->saberSliceCount && i < MAX_SABER_SLICES && cent->saberSliceCount < MAX_SABER_SLICES; i++)
	{
		const int order = body->saberSliceOrder[i];
		if (order < cent->saberSliceOrder[own] && !CG_SaberSliceHasOrder(cent, order))
		{
			const int n = CG_SaberSliceMakeRoom(cent, order);
			CG_SaberSliceCopyCut(cent, n, body, i);
			own += n <= own ? 1 : 0;
			cent->saberSliceInvert = 1 << own;
		}
	}
}

/*
CG_SaberSlicePiece: CG_General for a G2_MODELPART_SLICE piece, before the
model is set up. Returns qfalse when it must not be drawn (yet).
*/
qboolean CG_SaberSlicePiece(centity_t* cent)
{
	centity_t* body = NULL;
	const int bone = cent->currentState.generic1;

	if (!cg_dismember.integer || bone < 0 || bone >= SABERSLICE_SLOT_COUNT
		|| cent->currentState.modelIndex < 0 || cent->currentState.modelIndex >= ENTITYNUM_WORLD)
	{
		return qfalse;
	}
	body = &cg_entities[cent->currentState.modelIndex];

	if (!cent->ghoul2 || cent->saberSliceGhoul2 != cent->ghoul2)
	{
		int anchor_bolt = 0;
		mdxaBone_t m = { 0 }; // (SJE: the anchor is read here, CG_SaberSlicePieceOrigin moves the origin)
		const int order = CG_SaberSliceOrderOf(cent); // which of the body's cuts this is (-1: an older server)
		if (!body->ghoul2 || !trap->G2_HaveWeGhoul2Models(body->ghoul2))
		{
			return qfalse;
		}
		if ((body->currentState.eType == ET_PLAYER || body->currentState.eType == ET_NPC) && !(body->currentState.eFlags & EF_DEAD))
		{
			return qfalse; // the death hasn't made it through yet: wait, or the living body would be cut
		}
		if (body->saberSliceGhoul2 != body->ghoul2)
		{
			CG_SaberSliceClear(body);
		}
		if (body->saberSliceCount >= MAX_SABER_SLICES)
		{
			return qfalse;
		}
		// the pieces of the body's earlier cuts that this client gets in the same snapshot are taken first (the order of a
		// body's cuts, above): this one waits a frame for them
		for (int k = 0; k < order; k++)
		{
			if (!CG_SaberSliceHasOrder(body, k) && CG_SaberSliceWaitFor(body, k))
			{
				return qfalse;
			}
		}

		// the piece: a copy of the body, frozen in the pose it was cut in, turning around the cut bone
		if (cent->ghoul2 && trap->G2_HaveWeGhoul2Models(cent->ghoul2))
		{
			trap->G2API_CleanGhoul2Models(&cent->ghoul2);
		}
		CG_LimbBodyForget(cent); // (a new model: not the old piece's body)
		trap->G2API_DuplicateGhoul2Instance(body->ghoul2, &cent->ghoul2);
		if (!cent->ghoul2)
		{
			return qfalse;
		}
		trap->G2API_SetRagDoll(cent->ghoul2, NULL);
		CG_SaberSliceFreeze(cent->ghoul2, "model_root");
		CG_SaberSliceFreeze(cent->ghoul2, "lower_lumbar");
		CG_SaberSliceFreeze(cent->ghoul2, "Motion");
		{
			// SJE 2026-12-02: the piece turns around the cut bone by moving its origin (CG_SaberSlicePieceOrigin), not
			// with G2API_SetNewOrigin, which can't be taken off again for the ragdoll
			const saberSliceSeg_t* seg = CG_SaberSliceSeg(cent->ghoul2, bone);
			cent->saberSliceAnchorBolt = -1;
			if (seg && CG_SaberSliceBoneModel(cent->ghoul2, seg->bone, &m, &anchor_bolt) && anchor_bolt >= 0)
			{
				cent->saberSliceAnchorBolt = anchor_bolt;
			}
		}
		cent->saberSliceRagTime = 0;
		cent->saberSliceRestTime = cg.time;
		VectorCopy(cent->lerpOrigin, cent->saberSliceRestOrg);

		// the piece keeps the body's earlier cuts, plus the new one the other way round
		cent->saberSliceCount = 0;
		for (int i = 0; i < body->saberSliceCount && cent->saberSliceCount < MAX_SABER_SLICES - 1; i++)
		{
			if (order < 0 || body->saberSliceOrder[i] < order) // (not a later cut whose piece this client saw first)
			{
				CG_SaberSliceCopyCut(cent, cent->saberSliceCount++, body, i);
			}
		}
		{
			const int n = cent->saberSliceCount++;
			cent->saberSliceOrder[n] = order >= 0 ? order : body->saberSliceCount;
			cent->saberSliceBone[n] = bone;
			VectorCopy(cent->currentState.origin2, cent->saberSlicePlane[n]);
			cent->saberSlicePlane[n][3] = cent->currentState.angles2[0];
			// who goes with the cut-away side, as the server decided at the cut (g_combat.c G_SaberSliceOwners; 0 0 from an
			// older server: not decided)
			cent->saberSliceOwned[n][0] = cent->currentState.angles2[1];
			cent->saberSliceOwned[n][1] = cent->currentState.angles2[2];
			cent->saberSliceTime[n] = cg.time;
			cent->saberSliceInvert = 1 << n;
		}
		cent->saberSliceGhoul2 = cent->ghoul2;
		cent->saberSliceFxTime = 0;

		// the body: hide the cut away side (once: a piece taken again - a new model - finds its cut there)
		if (order < 0 || !CG_SaberSliceHasOrder(body, order))
		{
			const int n = CG_SaberSliceMakeRoom(body, order >= 0 ? order : body->saberSliceCount);
			body->saberSliceOrder[n] = order >= 0 ? order : n;
			body->saberSliceBone[n] = bone;
			VectorCopy(cent->currentState.origin2, body->saberSlicePlane[n]);
			body->saberSlicePlane[n][3] = cent->currentState.angles2[0];
			body->saberSliceOwned[n][0] = cent->currentState.angles2[1];
			body->saberSliceOwned[n][1] = cent->currentState.angles2[2];
			body->saberSliceTime[n] = cg.time;
			body->saberSliceGhoul2 = body->ghoul2;
		}
		cent->saberSliceSpawnTime = cg.time;
		VectorCopy(cent->lerpOrigin, cent->turAngles);
	}
	else
	{
		CG_SaberSliceCatchUp(cent, body);
	}

	// SJE 2026-12-02: ragdolling: it stays where it came to rest
	if (cent->saberSliceRagTime)
	{
		CG_SaberSlicePieceRagDoll(cent);
		return qtrue;
	}

	// ExPhys moves the piece in steps: smooth it like the old limbs
	if (DistanceSquared(cent->turAngles, cent->lerpOrigin) > 18000.0f)
	{
		VectorCopy(cent->lerpOrigin, cent->turAngles);
	}
	{
		const float smooth_factor = 0.5f * timescale.value;
		vec3_t pos_dif = { 0 };
		VectorSubtract(cent->lerpOrigin, cent->turAngles, pos_dif);
		for (int k = 0; k < 3; k++)
		{
			cent->turAngles[k] = cent->turAngles[k] + pos_dif[k] * smooth_factor;
			cent->lerpOrigin[k] = cent->turAngles[k];
		}
	}

	// tumble a little while it flies off - only where the server does not turn the piece itself (g_limbPhysics 0: it
	// keeps the angles it was cut with). DH 2026-12-04: since 33d1ac5 the server tumbles the piece and lays it flat;
	// this tilt came on top of the server's angles and never went away (up to 112 degrees on a limb piece, 28 on a
	// trunk piece): a piece the server had laid flat was drawn on end or half in the floor, and the limp joints
	// (cg_limbbody.c) started from the tilted pose.
	if (cent->currentState.apos.trType == TR_STATIONARY)
	{
		const float t = (cg.time - cent->saberSliceSpawnTime) * 0.001f;
		const float tumble = t < 0.7f ? t : 0.7f;
		const int seed = cent->currentState.number * 7 + bone * 13;
		const float spin = SaberSlice_IsTorso(bone) ? 40.0f : 160.0f;
		cent->lerpAngles[PITCH] += spin * tumble * ((seed % 5) - 2) * 0.5f;
		cent->lerpAngles[ROLL] += spin * tumble * (((seed / 5) % 5) - 2) * 0.5f;
	}

	// SJE 2026-12-02: come to rest (not moved for 250 ms, the tumble done): ragdoll from here on
	if (DistanceSquared(cent->lerpOrigin, cent->saberSliceRestOrg) > 1.0f)
	{
		VectorCopy(cent->lerpOrigin, cent->saberSliceRestOrg);
		cent->saberSliceRestTime = cg.time;
	}
	CG_SaberSlicePieceOrigin(cent);
	if (cg.time - cent->saberSliceSpawnTime > 800 && cg.time - cent->saberSliceRestTime > 250
		&& CG_SaberSlicePieceRagStart(cent, body))
	{
		CG_SaberSlicePieceRagDoll(cent);
	}
	return qtrue;
}

/*
===============
CG_AddRefEntityWithPowerups

Adds a piece with modifications or duplications for powerups
Also called by CG_Missile for quad rockets, but nobody can tell...
===============
*/
void CG_AddRefEntityWithPowerups(const refEntity_t* ent, const entityState_t* state)
{
	if (CG_IsMindTricked(state->trickedentindex,
		state->trickedentindex2,
		state->trickedentindex3,
		state->trickedentindex4,
		cg.snap->ps.clientNum))
	{
		return; //this entity is mind-tricking the current client, so don't render it
	}

	trap->R_AddRefEntityToScene(ent);
}

#define MAX_SHIELD_TIME	2000.0
#define MIN_SHIELD_TIME	2000.0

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
	refEntity_t ent = { 0 };

	// Don't draw the shield when the player is dead.
	if (cent->currentState.eFlags & EF_DEAD)
	{
		return;
	}

	memset(&ent, 0, sizeof ent);

	VectorCopy(origin, ent.origin);
	ent.origin[2] += 10.0;
	AnglesToAxis(cent->damageAngles, ent.axis);

	int alpha = 255.0f * (((double)cent->damageTime - cg.time) / MIN_SHIELD_TIME) + Q_flrand(0.1f, 1.0f) * 16;
	if (alpha > 255)
		alpha = 255;

	// Make it bigger, but tighter if more solid
	const float scale = 1.4 - (float)alpha * (0.4 / 255.0); // Range from 1.0 to 1.4
	VectorScale(ent.axis[0], scale, ent.axis[0]);
	VectorScale(ent.axis[1], scale, ent.axis[1]);
	VectorScale(ent.axis[2], scale, ent.axis[2]);

	ent.hModel = cgs.media.halfShieldModel;
	ent.customShader = cgs.media.halfShieldShader;
	ent.shaderRGBA[0] = alpha;
	ent.shaderRGBA[1] = alpha;
	ent.shaderRGBA[2] = alpha;
	ent.shaderRGBA[3] = 255;
	trap->R_AddRefEntityToScene(&ent);
}

static void CG_PlayerHitFX(centity_t* cent)
{
	// only do the below fx if the cent in question is...uh...me, and it's first person.
	if (cent->currentState.clientNum != cg.predictedPlayerState.clientNum || cg.renderingThirdPerson)
	{
		if (cent->damageTime > cg.time && cent->currentState.NPC_class != CLASS_VEHICLE
			&& cent->currentState.NPC_class != CLASS_SEEKER
			&& cent->currentState.NPC_class != CLASS_REMOTE)
		{
			CG_DrawPlayerShield(cent, cent->lerpOrigin);
		}
	}
}

/*
=================
CG_LightVerts
=================
*/
static int CG_LightVerts(vec3_t normal, const int numVerts, polyVert_t* verts)
{
	vec3_t ambient_light = { 0 };
	vec3_t lightDir = { 0 };
	vec3_t directed_light = { 0 };

	trap->R_LightForPoint(verts[0].xyz, ambient_light, directed_light, lightDir);

	for (int i = 0; i < numVerts; i++)
	{
		const float incoming = DotProduct(normal, lightDir);
		if (incoming <= 0)
		{
			verts[i].modulate[0] = ambient_light[0];
			verts[i].modulate[1] = ambient_light[1];
			verts[i].modulate[2] = ambient_light[2];
			verts[i].modulate[3] = 255;
			continue;
		}
		int j = ambient_light[0] + incoming * directed_light[0];
		if (j > 255)
		{
			j = 255;
		}
		verts[i].modulate[0] = j;

		j = ambient_light[1] + incoming * directed_light[1];
		if (j > 255)
		{
			j = 255;
		}
		verts[i].modulate[1] = j;

		j = ambient_light[2] + incoming * directed_light[2];
		if (j > 255)
		{
			j = 255;
		}
		verts[i].modulate[2] = j;

		verts[i].modulate[3] = 255;
	}
	return qtrue;
}

static void RGB_LerpColor(vec3_t from, vec3_t to, const float frac, vec3_t out)
{
	vec3_t diff = { 0 };

	VectorSubtract(to, from, diff);

	VectorCopy(from, out);

	for (int i = 0; i < 3; i++)
	{
		out[i] += diff[i] * frac;
	}
}

static int getint(char** buf)
{
	const double temp = strtod(*buf, buf);
	return (int)temp;
}

void ParseRGBSaber(char* str, vec3_t c)
{
	char* p = str;

	for (int i = 0; i < 3; i++)
	{
		c[i] = getint(&p);
		p++;
	}
}

void CG_ParseScriptedSaber(char* script, clientInfo_t* ci, const int snum)
{
	int n = 0;
	char* p = script;

	const int l = strlen(p);
	if (l == 0)
	{
		ci->ScriptedNum[snum] = 0;
		return;
	}
	p++; //skip the 1st ':'

	// Never step past the terminator: the old loop skipped the ':' after the last time value
	// even when it was the end of the string, then read p[0] beyond it.
	while (p - script < l && p[0] && n < 10)
	{
		ParseRGBSaber(p, ci->ScriptedColors[n][snum]);
		while (p[0] && p[0] != ':')
			p++;
		if (!p[0])
			break;
		p++; //skipped 1st point

		ci->ScriptedTimes[n][snum] = getint(&p);

		if (p[0] == ':')
			p++;
		n++;
	}
	ci->ScriptedNum[snum] = n;
}

static void rgb_adjust_scipted_saber_color(clientInfo_t* ci, vec3_t color, const int n)
{
	int actual = 0;

	if (!ci->ScriptedStartTime[n])
	{
		ci->ScriptedActualNum[n] = 0;
		ci->ScriptedStartTime[n] = cg.time;
		ci->ScriptedEndTime[n] = cg.time + ci->ScriptedTimes[0][n];
	}
	else if (ci->ScriptedEndTime[n] < cg.time)
	{
		ci->ScriptedActualNum[n] = (ci->ScriptedActualNum[n] + 1) % ci->ScriptedNum[n];
		actual = ci->ScriptedActualNum[n];
		ci->ScriptedStartTime[n] = cg.time;
		ci->ScriptedEndTime[n] = cg.time + ci->ScriptedTimes[actual][n];
	}

	actual = ci->ScriptedActualNum[n];

	const float frac = (float)(cg.time - ci->ScriptedStartTime[n]) / (float)(ci->ScriptedEndTime[n] - ci->
		ScriptedStartTime[
			n]);

	if (actual + 1 != ci->ScriptedNum[n])
		RGB_LerpColor(ci->ScriptedColors[actual][n], ci->ScriptedColors[actual + 1][n], frac, color);
	else
		RGB_LerpColor(ci->ScriptedColors[actual][n], ci->ScriptedColors[0][n], frac, color);
}

#define PIMP_MIN_INTESITY 120

static void RGB_RandomRGB(vec3_t c)
{
	int i = 0;
	for (i = 0; i < 3; i++)
		c[i] = 0;

	while (c[0] + c[1] + c[2] < PIMP_MIN_INTESITY)
		for (i = 0; i < 3; i++)
			c[i] = rand() % 255;
}

static void RGB_AdjustPimpSaberColor(clientInfo_t* ci, vec3_t color, const int n)
{
	int time = 0;

	if (!ci->PimpStartTime[n])
	{
		ci->PimpStartTime[n] = cg.time;
		RGB_RandomRGB(ci->PimpColorFrom[n]);
		RGB_RandomRGB(ci->PimpColorTo[n]);
		time = 250 + rand() % 250;
		//		time = 500 + rand()%250;
		ci->PimpEndTime[n] = cg.time + time;
	}
	else if (ci->PimpEndTime[n] < cg.time)
	{
		VectorCopy(ci->PimpColorTo[n], ci->PimpColorFrom[n]);
		RGB_RandomRGB(ci->PimpColorTo[n]);
		time = 250 + rand() % 250;
		ci->PimpStartTime[n] = cg.time;
		ci->PimpEndTime[n] = cg.time + time;
	}

	const float frac = (float)(cg.time - ci->PimpStartTime[n]) / (float)(ci->PimpEndTime[n] - ci->PimpStartTime[n]);

	//	Com_Printf("frac : %f\n",frac);

	RGB_LerpColor(ci->PimpColorFrom[n], ci->PimpColorTo[n], frac, color);
}

static void CG_RGBForSaberColor(const saber_colors_t color, vec3_t rgb, const int cnum, const int bnum)
{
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
	case SABER_LIME:
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
		break;
	case SABER_RGB:
	{
		if (cnum < MAX_CLIENTS)
		{
			const clientInfo_t* ci = &cgs.clientinfo[cnum];

			if (bnum == 0)
				VectorCopy(ci->rgb1, rgb);
			else
				VectorCopy(ci->rgb2, rgb);
			for (int i = 0; i < 3; i++)
				rgb[i] /= 255;
		}
		else
			VectorSet(rgb, 0.2f, 0.4f, 1.0f);
	}
	break;
	case SABER_PIMP:
	{
		if (cnum < MAX_CLIENTS)
		{
			clientInfo_t* ci = &cgs.clientinfo[cnum];

			RGB_AdjustPimpSaberColor(ci, rgb, bnum);

			for (int i = 0; i < 3; i++)
				rgb[i] /= 255;
		}
		else
			VectorSet(rgb, 0.2f, 0.4f, 1.0f);
	}
	break;
	case SABER_SCRIPTED:
	{
		if (cnum < MAX_CLIENTS)
		{
			clientInfo_t* ci = &cgs.clientinfo[cnum];

			rgb_adjust_scipted_saber_color(ci, rgb, bnum);

			for (int i = 0; i < 3; i++)
				rgb[i] /= 255;
		}
		else
			VectorSet(rgb, 0.2f, 0.4f, 1.0f);
	}
	break;
	case SABER_BLACK:
		VectorSet(rgb, 0.0f, 0.0f, 0.0f);
		break;
	case SABER_WHITE:
		VectorSet(rgb, 1.0f, 1.0f, 1.0f);
		break;
	default:;
	}
}

void CG_DoSaberLight(const saberInfo_t* saber, const int cnum, const int bnum)
{
	vec3_t positions[MAX_BLADES * 2] = { 0 }, mid = { 0 }, rgbs[MAX_BLADES * 2] = { 0 }, rgb = { 0 };
	float lengths[MAX_BLADES * 2] = { 0 }, totallength = 0, numpositions = 0, diameter = 0;
	int i = 0;

	//RGB combine all the colors of the sabers you're using into one averaged color!
	if (!saber)
	{
		return;
	}

	if (saber->saberFlags2 & SFL2_NO_DLIGHT)
	{
		//no dlight!
		return;
	}

	for (i = 0; i < saber->numBlades; i++)
	{
		if (saber->blade[i].length >= 0.5f)
		{
			//FIXME: make RGB sabers
			CG_RGBForSaberColor(saber->blade[i].color, rgbs[i], cnum, bnum);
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

		CG_AddSaberLight(mid, diameter + randoms() * 8.0f, rgb);
	}
}

// set by CG_AddSaberBlade for the blade it is drawing: no ignition flare (a thrown saber stuck in a wall or body)
static qboolean cg_saberNoIgniteFlare = qfalse;

// cg_saberSolidCore: the blade core shaders are additive (GL_ONE GL_ONE), so against a bright background
// (sky, fog, HDR / tonemap) the core takes on what is behind it and looks see-through. This adds a mask
// pass on the same core line, sorted before the core ("sort banner"), that blocks out the background
// behind the core: 1 = background blocked, core keeps its own colour; 2 = also a white-hot centre.
// Black blades and cloaked sabers are left as they were.

#define SABER_SOLIDCORE_MIN_GLOW 0.6f

static void CG_AddSaberSolidCore(const refEntity_t* core, const saber_colors_t color)
{
	refEntity_t mask = { 0 };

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
	trap->R_AddRefEntityToScene(&mask);
}

static void CG_DoCustomSaber(vec3_t blade_muz, vec3_t blade_tip, vec3_t trail_tip, vec3_t trail_muz, float length_max,
	float radius, saber_colors_t color, int rfx, qboolean do_light, int cnum,
	int bnum)
{
	vec3_t dif = { 0 }, mid = { 0 }, blade_dir = { 0 }, end_dir = { 0 }, trail_dir = { 0 }, base_dir = { 0 };
	float radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f, effectalpha = 0.0f, angle_scale = 0.0f;
	float blade_len = 0.0f, end_len = 0.0f, trail_len = 0.0f, base_len = 0.0f, dis_tip = 0.0f, dis_muz = 0.0f, dis_dif = 0.0f;
	float v1 = 0.0f, v2 = 0.0f;
	vec3_t rgb = { 1, 1, 1 };
	int i = 0;
	qhandle_t ignite = 0;
	qhandle_t blade = 0, glow = 0;
	refEntity_t saber = { 0 }, sbak = { 0 };
	float ignite_len = 0.0f, ignite_radius = 0.0f;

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
		CG_RGBForSaberColor(color, rgb, cnum, bnum);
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

	effectradius = (radius * 1.6f * v1 + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersGlowSizeCSM.value;
	coreradius = (radius * 0.4f * v2 + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersCoreSizeCSM.value;

	ignite_len = length_max * 0.30f;
	ignite_radius = effectradius * effectradius * 1.5f;
	ignite_radius -= blade_len;
	ignite_radius *= 2.2f;

	if (cg_saberTrail.integer == 2 && cg_shadows.integer != 2 && cgs.glconfig.stencilBits >= 4)
	{
		rfx |= RF_FORCEPOST;
	}

	for (i = 0; i < 3; i++)
		rgb[i] *= 255;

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

			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}

			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;

		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = blade;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius;
			trap->R_AddRefEntityToScene(&sbak);
		}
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
			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}

			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(trail_muz, trail_len, trail_dir, saber.origin);
		VectorMA(trail_muz, -1, trail_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = blade;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius;
			trap->R_AddRefEntityToScene(&sbak);
		}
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
			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}
			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, base_len, base_dir, saber.origin);
		VectorMA(blade_muz, -0.1, base_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;
		saber.saberLength = base_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;

		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = blade;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius;
			saber.saberLength = base_len;
			trap->R_AddRefEntityToScene(&sbak);
		}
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
				effectalpha *= 0.3;
			}
			else if (dis_dif > end_len * 0.8)
			{
				effectalpha *= 0.5;
			}
			else if (dis_dif > end_len * 0.7)
			{
				effectalpha *= 0.7;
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
			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}
			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_tip, end_len, end_dir, saber.origin);
		VectorMA(blade_tip, -0.1, end_dir, saber.oldorigin);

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
				angle_scale = 0.8;
		}

		saber.radius = coreradius * angle_scale;
		saber.saberLength = end_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			sbak.customShader = cgs.media.sfxSaberEnd2Shader;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius * angle_scale;
			saber.saberLength = end_len;
			trap->R_AddRefEntityToScene(&sbak);
		}
	}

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
			trap->R_AddRefEntityToScene(&saber);
		}
		saber.customShader = ignite;
		saber.radius = ignite_radius * 0.25f;
		saber.shaderRGBA[0] = 0xff;
		saber.shaderRGBA[1] = 0xff;
		saber.shaderRGBA[2] = 0xff;
		saber.shaderRGBA[3] = 0xff;
		trap->R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB ||
			color == SABER_PIMP ||
			color == SABER_WHITE ||
			color == SABER_SCRIPTED)
		{
			saber.customShader = cgs.media.whiteIgniteFlare;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
			trap->R_AddRefEntityToScene(&saber);
		}
	}
}

static void CG_DoCloakedSaber(vec3_t origin, vec3_t dir, float length, float length_max, float radius, saber_colors_t color,
	int rfx, qboolean do_light, int cnum, int bnum)
{
	vec3_t mid = { 0 };
	qhandle_t blade = 0, glow = 0;
	refEntity_t saber = { 0 };
	float radiusmult = 0.0f;
	float radius_range = 0.0f;
	float radius_start = 0.0f;
	qhandle_t ignite = 0;
	float ignite_len = 0.0f, ignite_radius = 0.0f;
	vec3_t rgb = { 1, 1, 1 };
	int i = 0;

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

	if (do_light)
	{
		CG_RGBForSaberColor(color, rgb, cnum, bnum);
		// as SP: full-strength light (the 0.66 dimming was MP only)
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

	if (cg_saberTrail.integer == 2 && cg_shadows.integer != 2 && cgs.glconfig.stencilBits >= 4)
	{
		//draw the blade as a post-render so it doesn't get in the cap...
		rfx |= RF_FORCEPOST;
	}

	for (i = 0; i < 3; i++)
		rgb[i] *= 255;

	radius_range = radius * 0.075f;
	radius_start = radius - radius_range;

	saber.radius = (radius_start + Q_flrand(-1.0f, 1.0f) * radius_range) * radiusmult;

	ignite_len = length_max * 0.30f;
	ignite_radius = saber.radius * saber.radius * 1.5f;
	ignite_radius -= length;
	ignite_radius *= 2.2f;

	VectorCopy(origin, saber.origin);
	VectorCopy(dir, saber.axis[0]);
	saber.reType = RT_SABER_GLOW;
	saber.customShader = glow;

	saber.shaderRGBA[0] = 0xff;
	saber.shaderRGBA[1] = 0xff;
	saber.shaderRGBA[2] = 0xff;
	saber.shaderRGBA[3] = 0xff;

	// exact matches: with the MP enum the old ">=" tests also tinted BLACK, CUSTOM and LIME
	if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
	{
		for (i = 0; i < 3; i++)
			saber.shaderRGBA[i] = rgb[i];
		saber.shaderRGBA[3] = 255;
	}

	saber.renderfx = rfx;

	trap->R_AddRefEntityToScene(&saber);

	// Do the hot core
	VectorMA(origin, length, dir, saber.origin);
	VectorMA(origin, -1, dir, saber.oldorigin);

	saber.customShader = blade;
	saber.reType = RT_LINE;
	radius_start = radius / 3.0f;
	saber.radius = (radius_start + Q_flrand(-1.0f, 1.0f) * radius_range) * radiusmult;

	saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
	saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

	trap->R_AddRefEntityToScene(&saber);

	//Ignition Flare
	//--------------------
	//GR - Do the flares

	if (length <= ignite_len && !cg_saberNoIgniteFlare)
	{
		saber.renderfx = rfx;
		saber.radius = ignite_radius;
		VectorCopy(origin, saber.origin);
		saber.reType = RT_SPRITE;
		saber.customShader = ignite;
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
			trap->R_AddRefEntityToScene(&saber);
		}

		saber.customShader = ignite;
		saber.radius = ignite_radius * 0.25f;
		saber.shaderRGBA[0] = 0xff;
		saber.shaderRGBA[1] = 0xff;
		saber.shaderRGBA[2] = 0xff;
		saber.shaderRGBA[3] = 0xff;
		trap->R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB ||
			color == SABER_PIMP ||
			color == SABER_WHITE ||
			color == SABER_SCRIPTED)
		{
			saber.customShader = cgs.media.whiteIgniteFlare;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
			trap->R_AddRefEntityToScene(&saber);
		}
	}
}

static void CG_DoSaber(vec3_t origin, vec3_t dir, float length, float length_max, float radius, saber_colors_t color, int rfx,
	qboolean do_light, int cnum, int bnum)
{
	vec3_t mid = { 0 }, dif = { 0 };
	qhandle_t blade = 0, glow = 0;
	refEntity_t saber = { 0 };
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
		CG_RGBForSaberColor(color, rgb, cnum, bnum);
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
		radiusmult = 0.5 + length / length_max / 2; // as SP: thin while short instead of fat
	}
	else
	{
		radiusmult = 1.0;
	}

	if (cg_saberTrail.integer == 2 && cg_shadows.integer != 2 && cgs.glconfig.stencilBits >= 4)
	{
		//draw the blade as a post-render so it doesn't get in the cap...
		rfx |= RF_FORCEPOST;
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

	trap->R_AddRefEntityToScene(&saber);

	// Hot core
	VectorMA(origin, length, dir, saber.origin);
	VectorMA(origin, -1.0f, dir, saber.oldorigin);

	saber.customShader = blade;
	saber.reType = RT_LINE;
	saber.radius = coreradius;
	saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
	saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

	trap->R_AddRefEntityToScene(&saber);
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
		trap->R_AddRefEntityToScene(&saber);

		if (color == SABER_WHITE)
		{
			saber.customShader = cgs.media.whiteIgniteFlare;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
			trap->R_AddRefEntityToScene(&saber);
		}
		else if (color >= SABER_RGB)
		{
			saber.customShader = ignite;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = color & 0xff;
			saber.shaderRGBA[1] = color >> 8 & 0xff;
			saber.shaderRGBA[2] = color >> 16 & 0xff;
			saber.shaderRGBA[3] = 0xff;
			trap->R_AddRefEntityToScene(&saber);
		}
	}
}

static void CG_DoTFASaber(vec3_t blade_muz, vec3_t blade_tip, vec3_t trail_tip, vec3_t trail_muz, float length_max,
	float radius, saber_colors_t color, int rfx, qboolean do_light, int cnum, int bnum)
{
	vec3_t dif = { 0 }, mid = { 0 }, blade_dir = { 0 }, end_dir = { 0 }, trail_dir = { 0 }, base_dir = { 0 };
	float radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f, effectalpha = 0.0f, angle_scale = 0.0f;
	float blade_len = 0.0f, end_len = 0.0f, trail_len = 0.0f, base_len = 0.0f, dis_tip = 0.0f, dis_muz = 0.0f, dis_dif = 0.0f;
	float v1 = 0.0f, v2 = 0.0f;
	vec3_t rgb = { 1, 1, 1 };
	int i = 0;
	qhandle_t ignite = 0;
	qhandle_t blade = 0, glow = 0;
	refEntity_t saber = { 0 }, sbak = { 0 };
	float ignite_len = 0.0f, ignite_radius = 0.0f;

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
		CG_RGBForSaberColor(color, rgb, cnum, bnum);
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

	effectradius = (radius * 1.6f * v1 + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersGlowSizeTFA.value;
	coreradius = (radius * 0.4f * v2 + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersCoreSizeTFA.value;

	ignite_len = length_max * 0.30f;
	ignite_radius = effectradius * effectradius * 1.5f;
	ignite_radius -= blade_len;
	ignite_radius *= 2.2f;

	if (cg_saberTrail.integer == 2 && cg_shadows.integer != 2 && cgs.glconfig.stencilBits >= 4)
	{
		rfx |= RF_FORCEPOST;
	}

	for (i = 0; i < 3; i++)
		rgb[i] *= 255;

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

			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}

			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;

		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = blade;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius;
			trap->R_AddRefEntityToScene(&sbak);
		}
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
			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}

			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(trail_muz, trail_len, trail_dir, saber.origin);
		VectorMA(trail_muz, -1, trail_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = blade;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius;
			trap->R_AddRefEntityToScene(&sbak);
		}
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
			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}
			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, base_len, base_dir, saber.origin);
		VectorMA(blade_muz, -0.1, base_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;
		saber.saberLength = base_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;

		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = cgs.media.sfxSaberBlade2Shader;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius;
			saber.saberLength = base_len;
			trap->R_AddRefEntityToScene(&sbak);
		}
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
				effectalpha *= 0.3;
			}
			else if (dis_dif > end_len * 0.8)
			{
				effectalpha *= 0.5;
			}
			else if (dis_dif > end_len * 0.7)
			{
				effectalpha *= 0.7;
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
			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}
			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_tip, end_len, end_dir, saber.origin);
		VectorMA(blade_tip, -0.1, end_dir, saber.oldorigin);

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
				angle_scale = 0.8;
		}

		saber.radius = coreradius * angle_scale;
		saber.saberLength = end_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			sbak.customShader = cgs.media.sfxSaberEnd2Shader;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius * angle_scale;
			saber.saberLength = end_len;
			trap->R_AddRefEntityToScene(&sbak);
		}
	}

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
			trap->R_AddRefEntityToScene(&saber);
		}
		saber.customShader = ignite;
		saber.radius = ignite_radius * 0.25f;
		saber.shaderRGBA[0] = 0xff;
		saber.shaderRGBA[1] = 0xff;
		saber.shaderRGBA[2] = 0xff;
		saber.shaderRGBA[3] = 0xff;
		trap->R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB ||
			color == SABER_PIMP ||
			color == SABER_WHITE ||
			color == SABER_SCRIPTED)
		{
			saber.customShader = cgs.media.whiteIgniteFlare;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
			trap->R_AddRefEntityToScene(&saber);
		}
	}
}

static void CG_DoSaberUnstable(vec3_t origin, vec3_t dir, float length, float length_max, float radius, saber_colors_t color,
	int rfx, qboolean do_light, int cnum, int bnum)
{
	vec3_t mid = { 0 };
	qhandle_t blade = 0, glow = 0;
	refEntity_t saber = { 0 };
	float radiusmult = 0.0f;
	float radius_range = 0.0f;
	float radius_start = 0.0f;
	qhandle_t ignite = 0;
	float ignite_len = 0.0f, ignite_radius = 0.0f;
	vec3_t rgb = { 1, 1, 1 };
	int i = 0;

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
	case SABER_LIME:
		glow = cgs.media.limeSaberGlowShader;
		blade = cgs.media.unstableRedSaberCoreShader;
		ignite = cgs.media.greenIgniteFlare;
		break;
	case SABER_SCRIPTED:
	case SABER_WHITE:
	case SABER_PIMP:
	case SABER_RGB:
		glow = cgs.media.rgbSaberGlowShader;
		blade = cgs.media.unstableRedSaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare02;
		break;
	case SABER_BLACK:
		glow = cgs.media.blackSaberGlowShader;
		blade = cgs.media.unstableRedSaberCoreShader; // as SP (was blackSaberCoreShader)
		ignite = cgs.media.blackIgniteFlare;
		break;
	case SABER_CUSTOM:
		glow = cgs.media.customSaberGlowShader;
		blade = cgs.media.unstableRedSaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare02;
		break;
	default:
		glow = cgs.media.rgbSaberGlowShader;
		blade = cgs.media.unstableRedSaberCoreShader;
		ignite = cgs.media.whiteIgniteFlare;
		break;
	}

	if (do_light)
	{
		CG_RGBForSaberColor(color, rgb, cnum, bnum);
		// as SP: full-strength light (the 0.66 dimming was MP only)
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

	if (cg_saberTrail.integer == 2 && cg_shadows.integer != 2 && cgs.glconfig.stencilBits >= 4)
	{
		//draw the blade as a post-render so it doesn't get in the cap...
		rfx |= RF_FORCEPOST;
	}

	for (i = 0; i < 3; i++)
		rgb[i] *= 255;

	radius_range = radius * 0.075f;
	radius_start = radius - radius_range;

	saber.radius = (radius_start + Q_flrand(-1.0f, 1.0f) * radius_range) * radiusmult;

	ignite_len = length_max * 0.30f;
	ignite_radius = saber.radius * saber.radius * 1.5f;
	ignite_radius -= length;
	ignite_radius *= 2.2f;

	VectorCopy(origin, saber.origin);
	VectorCopy(dir, saber.axis[0]);
	saber.reType = RT_SABER_GLOW;
	saber.customShader = glow;

	saber.shaderRGBA[0] = 0xff;
	saber.shaderRGBA[1] = 0xff;
	saber.shaderRGBA[2] = 0xff;
	saber.shaderRGBA[3] = 0xff;

	// exact matches: with the MP enum the old ">=" tests also tinted BLACK (rgb 0 = no glow), CUSTOM and LIME
	if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
	{
		for (i = 0; i < 3; i++)
			saber.shaderRGBA[i] = rgb[i];
		saber.shaderRGBA[3] = 255;
	}

	saber.renderfx = rfx;

	trap->R_AddRefEntityToScene(&saber);

	// Do the hot core
	VectorMA(origin, length, dir, saber.origin);
	VectorMA(origin, -1, dir, saber.oldorigin);

	saber.customShader = blade;
	saber.reType = RT_LINE;
	radius_start = radius / 3.0f;
	saber.radius = (radius_start + Q_flrand(-1.0f, 1.0f) * radius_range) * radiusmult;

	saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
	saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

	trap->R_AddRefEntityToScene(&saber);
	CG_AddSaberSolidCore(&saber, color);

	//Ignition Flare
	//--------------------
	//GR - Do the flares

	if (length <= ignite_len && !cg_saberNoIgniteFlare)
	{
		saber.renderfx = rfx;
		saber.radius = ignite_radius;
		VectorCopy(origin, saber.origin);
		saber.reType = RT_SPRITE;
		saber.customShader = ignite;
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
			trap->R_AddRefEntityToScene(&saber);
		}

		saber.customShader = ignite;
		saber.radius = ignite_radius * 0.25f;
		saber.shaderRGBA[0] = 0xff;
		saber.shaderRGBA[1] = 0xff;
		saber.shaderRGBA[2] = 0xff;
		saber.shaderRGBA[3] = 0xff;
		trap->R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB ||
			color == SABER_PIMP ||
			color == SABER_WHITE ||
			color == SABER_SCRIPTED)
		{
			saber.customShader = cgs.media.whiteIgniteFlare;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
			trap->R_AddRefEntityToScene(&saber);
		}
	}
}

static void CG_DoBattlefrontSaber(vec3_t blade_muz, vec3_t blade_tip, vec3_t trail_tip, vec3_t trail_muz, float length_max,
	float radius, saber_colors_t color, int rfx, qboolean do_light, int cnum,
	int bnum)
{
	vec3_t dif = { 0 }, mid = { 0 }, blade_dir = { 0 }, end_dir = { 0 }, trail_dir = { 0 }, base_dir = { 0 };
	float radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f, effectalpha = 0.0f, angle_scale = 0.0f;
	float blade_len = 0.0f, end_len = 0.0f, trail_len = 0.0f, base_len = 0.0f, dis_tip = 0.0f, dis_muz = 0.0f, dis_dif = 0.0f;
	float v1 = 0.0f, v2 = 0.0f;
	vec3_t rgb = { 1, 1, 1 };
	int i = 0;
	qhandle_t blade = 0, glow = 0, ignite = 0;
	refEntity_t saber = { 0 }, sbak = { 0 };
	float ignite_len = 0.0f, ignite_radius = 0.0f;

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
		blade = cgs.media.limeSaberCoreShader;
		ignite = cgs.media.greenIgniteFlare;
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
		blade = cgs.media.blackSaberCoreShader;
		ignite = cgs.media.blackIgniteFlare;
		break;
	case SABER_CUSTOM:
		glow = cgs.media.rgbSaberGlowShader;
		blade = cgs.media.rgbSaberCoreShader;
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
		CG_RGBForSaberColor(color, rgb, cnum, bnum);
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

	effectradius = (radius * 1.6f * v1 + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersGlowSizeBF2.value;
	coreradius = (radius * 0.4f * v2 + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersCoreSizeBF2.value;

	ignite_len = length_max * 0.30f;
	ignite_radius = effectradius * effectradius * 1.5f;
	ignite_radius -= blade_len;
	ignite_radius *= 2.2f;

	if (cg_saberTrail.integer == 2 && cg_shadows.integer != 2 && cgs.glconfig.stencilBits >= 4)
	{
		rfx |= RF_FORCEPOST;
	}

	for (i = 0; i < 3; i++)
		rgb[i] *= 255;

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

			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}

			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;

		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = blade;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius;
			trap->R_AddRefEntityToScene(&sbak);
		}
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
			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}

			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(trail_muz, trail_len, trail_dir, saber.origin);
		VectorMA(trail_muz, -1, trail_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = blade;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius;
			trap->R_AddRefEntityToScene(&sbak);
		}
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
			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}
			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, base_len, base_dir, saber.origin);
		VectorMA(blade_muz, -0.1, base_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;
		saber.saberLength = base_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;

		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = blade;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius;
			saber.saberLength = base_len;
			trap->R_AddRefEntityToScene(&sbak);
		}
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
				effectalpha *= 0.3;
			}
			else if (dis_dif > end_len * 0.8)
			{
				effectalpha *= 0.5;
			}
			else if (dis_dif > end_len * 0.7)
			{
				effectalpha *= 0.7;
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
			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}
			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_tip, end_len, end_dir, saber.origin);
		VectorMA(blade_tip, -0.1, end_dir, saber.oldorigin);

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
				angle_scale = 0.8;
		}

		saber.radius = coreradius * angle_scale;
		saber.saberLength = end_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			sbak.customShader = cgs.media.sfxSaberEnd2Shader;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius * angle_scale;
			saber.saberLength = end_len;
			trap->R_AddRefEntityToScene(&sbak);
		}
	}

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
			trap->R_AddRefEntityToScene(&saber);
		}
		saber.customShader = ignite;
		saber.radius = ignite_radius * 0.25f;
		saber.shaderRGBA[0] = 0xff;
		saber.shaderRGBA[1] = 0xff;
		saber.shaderRGBA[2] = 0xff;
		saber.shaderRGBA[3] = 0xff;
		trap->R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB ||
			color == SABER_PIMP ||
			color == SABER_WHITE ||
			color == SABER_SCRIPTED)
		{
			saber.customShader = cgs.media.whiteIgniteFlare;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
			trap->R_AddRefEntityToScene(&saber);
		}
	}
}

static void CG_DoEp1Saber(vec3_t blade_muz, vec3_t blade_tip, vec3_t trail_tip, vec3_t trail_muz, float length_max,
	float radius, saber_colors_t color, int rfx, qboolean do_light, int cnum, int bnum)
{
	vec3_t dif = { 0 }, mid = { 0 }, blade_dir = { 0 }, end_dir = { 0 }, trail_dir = { 0 }, base_dir = { 0 };
	float radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f, effectalpha = 0.0f, angle_scale = 0.0f;
	float blade_len = 0.0f, end_len = 0.0f, trail_len = 0.0f, base_len = 0.0f, dis_tip = 0.0f, dis_muz = 0.0f, dis_dif = 0.0f;
	float v1 = 0.0f, v2 = 0.0f;
	vec3_t rgb = { 1, 1, 1 };
	int i = 0;
	qhandle_t ignite = 0;
	qhandle_t blade = 0, glow = 0;
	refEntity_t saber = { 0 }, sbak = { 0 };
	float ignite_len = 0.0f, ignite_radius = 0.0f;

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
		CG_RGBForSaberColor(color, rgb, cnum, bnum);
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

	if (cg_saberTrail.integer == 2 && cg_shadows.integer != 2 && cgs.glconfig.stencilBits >= 4)
	{
		rfx |= RF_FORCEPOST;
	}

	for (i = 0; i < 3; i++)
		rgb[i] *= 255;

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

			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}

			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;

		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = blade;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius;
			trap->R_AddRefEntityToScene(&sbak);
		}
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
			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}

			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(trail_muz, trail_len, trail_dir, saber.origin);
		VectorMA(trail_muz, -1, trail_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = blade;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius;
			trap->R_AddRefEntityToScene(&sbak);
		}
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
			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}
			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, base_len, base_dir, saber.origin);
		VectorMA(blade_muz, -0.1, base_dir, saber.oldorigin);

		saber.customShader = blade; // as SP: the Ep1 core, not the SFX blade shader
		saber.reType = RT_LINE;

		saber.radius = coreradius;
		saber.saberLength = base_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;

		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = cgs.media.sfxSaberBlade2Shader;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius;
			saber.saberLength = base_len;
			trap->R_AddRefEntityToScene(&sbak);
		}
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
				effectalpha *= 0.3;
			}
			else if (dis_dif > end_len * 0.8)
			{
				effectalpha *= 0.5;
			}
			else if (dis_dif > end_len * 0.7)
			{
				effectalpha *= 0.7;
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
			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}
			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_tip, end_len, end_dir, saber.origin);
		VectorMA(blade_tip, -0.1, end_dir, saber.oldorigin);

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
				angle_scale = 0.8;
		}

		saber.radius = coreradius * angle_scale;
		saber.saberLength = end_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			sbak.customShader = cgs.media.sfxSaberEnd2Shader;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius * angle_scale;
			saber.saberLength = end_len;
			trap->R_AddRefEntityToScene(&sbak);
		}
	}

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
			trap->R_AddRefEntityToScene(&saber);
		}
		saber.customShader = ignite;
		saber.radius = ignite_radius * 0.25f;
		saber.shaderRGBA[0] = 0xff;
		saber.shaderRGBA[1] = 0xff;
		saber.shaderRGBA[2] = 0xff;
		saber.shaderRGBA[3] = 0xff;
		trap->R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB ||
			color == SABER_PIMP ||
			color == SABER_WHITE ||
			color == SABER_SCRIPTED)
		{
			saber.customShader = cgs.media.whiteIgniteFlare;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
			trap->R_AddRefEntityToScene(&saber);
		}
	}
}

static void CG_DoEp2Saber(vec3_t blade_muz, vec3_t blade_tip, vec3_t trail_tip, vec3_t trail_muz, float length_max,
	float radius, saber_colors_t color, int rfx, qboolean do_light, int cnum, int bnum)
{
	vec3_t dif = { 0 }, mid = { 0 }, blade_dir = { 0 }, end_dir = { 0 }, trail_dir = { 0 }, base_dir = { 0 };
	float radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f, effectalpha = 0.0f, angle_scale = 0.0f;
	float blade_len = 0.0f, end_len = 0.0f, trail_len = 0.0f, base_len = 0.0f, dis_tip = 0.0f, dis_muz = 0.0f, dis_dif = 0.0f;
	float v1 = 0.0f, v2 = 0.0f;
	vec3_t rgb = { 1, 1, 1 };
	int i = 0;
	qhandle_t ignite = 0;
	qhandle_t blade = 0, glow = 0;
	refEntity_t saber = { 0 }, sbak = { 0 };
	float ignite_len = 0.0f, ignite_radius = 0.0f;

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
		CG_RGBForSaberColor(color, rgb, cnum, bnum);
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

	if (cg_saberTrail.integer == 2 && cg_shadows.integer != 2 && cgs.glconfig.stencilBits >= 4)
	{
		rfx |= RF_FORCEPOST;
	}

	for (i = 0; i < 3; i++)
		rgb[i] *= 255;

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

			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}

			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;

		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = blade;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius;
			trap->R_AddRefEntityToScene(&sbak);
		}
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
			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}

			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(trail_muz, trail_len, trail_dir, saber.origin);
		VectorMA(trail_muz, -1, trail_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = blade;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius;
			trap->R_AddRefEntityToScene(&sbak);
		}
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
			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}
			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, base_len, base_dir, saber.origin);
		VectorMA(blade_muz, -0.1, base_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;
		saber.saberLength = base_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;

		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = blade;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius;
			saber.saberLength = base_len;
			trap->R_AddRefEntityToScene(&sbak);
		}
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
				effectalpha *= 0.3;
			}
			else if (dis_dif > end_len * 0.8)
			{
				effectalpha *= 0.5;
			}
			else if (dis_dif > end_len * 0.7)
			{
				effectalpha *= 0.7;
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
			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}
			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_tip, end_len, end_dir, saber.origin);
		VectorMA(blade_tip, -0.1, end_dir, saber.oldorigin);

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
				angle_scale = 0.8;
		}

		saber.radius = coreradius * angle_scale;
		saber.saberLength = end_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			sbak.customShader = cgs.media.sfxSaberEnd2Shader;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius * angle_scale;
			saber.saberLength = end_len;
			trap->R_AddRefEntityToScene(&sbak);
		}
	}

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
			trap->R_AddRefEntityToScene(&saber);
		}
		saber.customShader = ignite;
		saber.radius = ignite_radius * 0.25f;
		saber.shaderRGBA[0] = 0xff;
		saber.shaderRGBA[1] = 0xff;
		saber.shaderRGBA[2] = 0xff;
		saber.shaderRGBA[3] = 0xff;
		trap->R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB ||
			color == SABER_PIMP ||
			color == SABER_WHITE ||
			color == SABER_SCRIPTED)
		{
			saber.customShader = cgs.media.whiteIgniteFlare;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
			trap->R_AddRefEntityToScene(&saber);
		}
	}
}

static void CG_DoEp3Saber(vec3_t blade_muz, vec3_t blade_tip, vec3_t trail_tip, vec3_t trail_muz, float length_max,
	float radius, saber_colors_t color, int rfx, qboolean do_light, int cnum, int bnum)
{
	vec3_t dif = { 0 }, mid = { 0 }, blade_dir = { 0 }, end_dir = { 0 }, trail_dir = { 0 }, base_dir = { 0 };
	float radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f, effectalpha = 0.0f, angle_scale = 0.0f;
	float blade_len = 0.0f, end_len = 0.0f, trail_len = 0.0f, base_len = 0.0f, dis_tip = 0.0f, dis_muz = 0.0f, dis_dif = 0.0f;
	float v1 = 0.0f, v2 = 0.0f;
	vec3_t rgb = { 1, 1, 1 };
	int i = 0;
	qhandle_t ignite = 0;
	qhandle_t blade = 0, glow = 0;
	refEntity_t saber = { 0 }, sbak = { 0 };
	float ignite_len = 0.0f, ignite_radius = 0.0f;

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
		CG_RGBForSaberColor(color, rgb, cnum, bnum);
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

	if (cg_saberTrail.integer == 2 && cg_shadows.integer != 2 && cgs.glconfig.stencilBits >= 4)
	{
		rfx |= RF_FORCEPOST;
	}

	for (i = 0; i < 3; i++)
		rgb[i] *= 255;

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

			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}

			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;

		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = blade;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius;
			trap->R_AddRefEntityToScene(&sbak);
		}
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
			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}

			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(trail_muz, trail_len, trail_dir, saber.origin);
		VectorMA(trail_muz, -1, trail_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = blade;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius;
			trap->R_AddRefEntityToScene(&sbak);
		}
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
			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}
			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, base_len, base_dir, saber.origin);
		VectorMA(blade_muz, -0.1, base_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;
		saber.saberLength = base_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;

		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = blade;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius;
			saber.saberLength = base_len;
			trap->R_AddRefEntityToScene(&sbak);
		}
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
				effectalpha *= 0.3;
			}
			else if (dis_dif > end_len * 0.8)
			{
				effectalpha *= 0.5;
			}
			else if (dis_dif > end_len * 0.7)
			{
				effectalpha *= 0.7;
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
			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}
			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_tip, end_len, end_dir, saber.origin);
		VectorMA(blade_tip, -0.1, end_dir, saber.oldorigin);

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
				angle_scale = 0.8;
		}

		saber.radius = coreradius * angle_scale;
		saber.saberLength = end_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			sbak.customShader = cgs.media.sfxSaberEnd2Shader;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius * angle_scale;
			saber.saberLength = end_len;
			trap->R_AddRefEntityToScene(&sbak);
		}
	}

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
			trap->R_AddRefEntityToScene(&saber);
		}
		saber.customShader = ignite;
		saber.radius = ignite_radius * 0.25f;
		saber.shaderRGBA[0] = 0xff;
		saber.shaderRGBA[1] = 0xff;
		saber.shaderRGBA[2] = 0xff;
		saber.shaderRGBA[3] = 0xff;
		trap->R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB ||
			color == SABER_PIMP ||
			color == SABER_WHITE ||
			color == SABER_SCRIPTED)
		{
			saber.customShader = cgs.media.whiteIgniteFlare;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
			trap->R_AddRefEntityToScene(&saber);
		}
	}
}

static void CG_DoOTSaber(vec3_t blade_muz, vec3_t blade_tip, vec3_t trail_tip, vec3_t trail_muz, float length_max,
	float radius,
	saber_colors_t color, int rfx, qboolean do_light, int cnum, int bnum)
{
	vec3_t dif = { 0 }, mid = { 0 }, blade_dir = { 0 }, end_dir = { 0 }, trail_dir = { 0 }, base_dir = { 0 };
	float radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f, effectalpha = 0.0f, angle_scale = 0.0f;
	float blade_len = 0.0f, end_len = 0.0f, trail_len = 0.0f, base_len = 0.0f, dis_tip = 0.0f, dis_muz = 0.0f, dis_dif = 0.0f;
	float v1 = 0.0f, v2 = 0.0f;
	vec3_t rgb = { 1, 1, 1 };
	int i = 0;
	float dist = 0.0f;
	int count = 0;
	qhandle_t ignite = 0;
	qhandle_t blade = 0, glow = 0;
	refEntity_t saber = { 0 }, sbak = { 0 };
	float ignite_len = 0.0f, ignite_radius = 0.0f;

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
		CG_RGBForSaberColor(color, rgb, cnum, bnum);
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

	effectradius = (radius * 1.6f * v1 + Q_flrand(0.3f, 1.8f)) * radiusmult * cg_SFXSabersGlowSizeOT.value;
	coreradius = (radius * 0.4f * v2 + flrand(0.1f, 1.0f)) * radiusmult * cg_SFXSabersCoreSizeOT.value; // as SP: positive flicker, the core never shrinks

	ignite_len = length_max * 0.30f;
	ignite_radius = effectradius * effectradius * 1.5f;
	ignite_radius -= blade_len;
	ignite_radius *= 2.2f;

	coreradius *= 0.5f;

	if (cg_saberTrail.integer == 2 && cg_shadows.integer != 2 && cgs.glconfig.stencilBits >= 4)
	{
		rfx |= RF_FORCEPOST;
	}

	for (i = 0; i < 3; i++)
		rgb[i] *= 255;

	//Main Blade
	//--------------------
	{
		saber.radius = effectradius * angle_scale;

		dist = saber.radius / 4.0f;

		count = (int)(blade_len / dist);

		saber.renderfx = rfx;

		VectorCopy(blade_muz, saber.origin);
		saber.reType = RT_SPRITE;
		saber.customShader = glow;

		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		trap->R_AddRefEntityToScene(&saber);

		for (i = 0; i < count; i++)
		{
			VectorMA(saber.origin, dist, blade_dir, saber.origin);
			effectradius = (radius * 1.6f * v1 + flrand(0.3f, 1.8f)) * radiusmult; // as SP
			saber.radius = effectradius * angle_scale;
			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;
		saber.radius = coreradius;
		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;

		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = blade;
			sbak.shaderRGBA[0] = 0xff;
			sbak.shaderRGBA[1] = 0xff;
			sbak.shaderRGBA[2] = 0xff;
			sbak.shaderRGBA[3] = 0xff;
			sbak.radius = coreradius * 3.0f;
			trap->R_AddRefEntityToScene(&sbak);
		}
	}

	//Trail Edge
	//--------------------
	//GR - Adding this condition cuz when you look side to side quickly it looks a little funny
	if (end_len > 1)
	{
		saber.radius = effectradius * angle_scale;

		dist = saber.radius / 4.0f;

		count = (int)(trail_len / dist);

		saber.renderfx = rfx;

		VectorCopy(trail_muz, saber.origin);
		saber.reType = RT_SPRITE;
		saber.customShader = glow;

		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}

		trap->R_AddRefEntityToScene(&saber);

		for (i = 0; i < count; i++)
		{
			VectorMA(saber.origin, dist, trail_dir, saber.origin);
			effectradius = (radius * 1.6f * v1 + flrand(0.3f, 1.8f)) * radiusmult; // as SP
			saber.radius = effectradius * angle_scale;
			trap->R_AddRefEntityToScene(&sbak);
		}

		// Do the hot core
		VectorMA(trail_muz, trail_len, trail_dir, saber.origin);
		VectorMA(trail_muz, -1, trail_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;
		saber.radius = coreradius;
		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;

		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = blade;
			sbak.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = sbak.shaderRGBA[3] = 0xff;
			sbak.radius = coreradius * 1.14f;
			trap->R_AddRefEntityToScene(&sbak);
		}
	}

	VectorMA(blade_muz, blade_len - 0.5, blade_dir, blade_tip);
	VectorMA(trail_muz, trail_len - 0.5, trail_dir, trail_tip);

	//Fan Base
	//--------------------
	if (end_len > 1)
	{
		saber.radius = effectradius * angle_scale;

		dist = saber.radius / 4.0f;

		count = (int)(base_len / dist);

		saber.renderfx = rfx;

		VectorCopy(blade_muz, saber.origin);
		saber.reType = RT_SPRITE;
		saber.customShader = glow;

		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}

		trap->R_AddRefEntityToScene(&saber);

		for (i = 0; i < count; i++)
		{
			VectorMA(saber.origin, dist, base_dir, saber.origin);
			effectradius = (radius * 1.6f * v1 + flrand(0.3f, 1.8f)) * radiusmult;
			saber.radius = effectradius * angle_scale;
			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(trail_muz, trail_len, trail_dir, saber.origin);
		VectorMA(trail_muz, -1, trail_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;
		saber.radius = coreradius;
		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;

		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = blade;
			sbak.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = sbak.shaderRGBA[3] = 0xff;
			sbak.radius = coreradius * 1.14f;
			trap->R_AddRefEntityToScene(&sbak);
		}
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
				effectalpha *= 0.3;
			}
			else if (dis_dif > end_len * 0.8)
			{
				effectalpha *= 0.5;
			}
			else if (dis_dif > end_len * 0.7)
			{
				effectalpha *= 0.7;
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

			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}

			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_tip, end_len, end_dir, saber.origin);
		VectorMA(blade_tip, -0.1, end_dir, saber.oldorigin);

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
				angle_scale = 0.8;
		}

		saber.radius = coreradius * angle_scale;
		saber.saberLength = end_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;

		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			sbak.customShader = cgs.media.sfxSaberEnd2Shader;
			sbak.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			sbak.radius = coreradius * angle_scale;
			trap->R_AddRefEntityToScene(&sbak);
		}
	}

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
			trap->R_AddRefEntityToScene(&saber);
		}
		saber.customShader = ignite;
		saber.radius = ignite_radius * 0.25f;
		saber.shaderRGBA[0] = 0xff;
		saber.shaderRGBA[1] = 0xff;
		saber.shaderRGBA[2] = 0xff;
		saber.shaderRGBA[3] = 0xff;
		trap->R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB ||
			color == SABER_PIMP ||
			color == SABER_WHITE ||
			color == SABER_SCRIPTED)
		{
			saber.customShader = cgs.media.whiteIgniteFlare;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
			trap->R_AddRefEntityToScene(&saber);
		}
	}
}

static void CG_DoSFXSaber(vec3_t blade_muz, vec3_t blade_tip, vec3_t trail_tip, vec3_t trail_muz, float length_max,
	float radius, saber_colors_t color, int rfx, qboolean do_light, int cnum, int bnum)
{
	vec3_t dif = { 0 }, mid = { 0 }, blade_dir = { 0 }, end_dir = { 0 }, trail_dir = { 0 }, base_dir = { 0 };
	float radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f, effectalpha = 0.0f, angle_scale = 0.0f;
	float blade_len = 0.0f, end_len = 0.0f, trail_len = 0.0f, base_len = 0.0f, dis_tip = 0.0f, dis_muz = 0.0f, dis_dif = 0.0f;
	float v1 = 0.0f, v2 = 0.0f;
	vec3_t rgb = { 1, 1, 1 };
	int i = 0;
	qhandle_t ignite = 0;
	qhandle_t blade = 0, glow = 0;
	refEntity_t saber = { 0 }, sbak = { 0 };
	float ignite_len = 0.0f, ignite_radius = 0.0f;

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
		glow = cgs.media.rgbSaberGlowShader;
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
		CG_RGBForSaberColor(color, rgb, cnum, bnum);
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

	if (cg_saberTrail.integer == 2 && cg_shadows.integer != 2 && cgs.glconfig.stencilBits >= 4)
	{
		rfx |= RF_FORCEPOST;
	}

	for (i = 0; i < 3; i++)
		rgb[i] *= 255;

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

			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}

			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;

		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = blade;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius;
			trap->R_AddRefEntityToScene(&sbak);
		}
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
			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}

			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(trail_muz, trail_len, trail_dir, saber.origin);
		VectorMA(trail_muz, -1, trail_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = blade;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius;
			trap->R_AddRefEntityToScene(&sbak);
		}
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
			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}
			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_muz, base_len, base_dir, saber.origin);
		VectorMA(blade_muz, -0.1, base_dir, saber.oldorigin);

		saber.customShader = blade;
		saber.reType = RT_LINE;

		saber.radius = coreradius;
		saber.saberLength = base_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;

		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);
		CG_AddSaberSolidCore(&saber, color);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			// Add the saber surface that provides color.
			sbak.customShader = blade;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius;
			saber.saberLength = base_len;
			trap->R_AddRefEntityToScene(&sbak);
		}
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
				effectalpha *= 0.3;
			}
			else if (dis_dif > end_len * 0.8)
			{
				effectalpha *= 0.5;
			}
			else if (dis_dif > end_len * 0.7)
			{
				effectalpha *= 0.7;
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
			if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff *
				effectalpha;
			else
			{
				for (i = 0; i < 3; i++)
					saber.shaderRGBA[i] = rgb[i] * effectalpha;
				saber.shaderRGBA[3] = 255 * effectalpha;
			}
			trap->R_AddRefEntityToScene(&saber);
		}

		// Do the hot core
		VectorMA(blade_tip, end_len, end_dir, saber.origin);
		VectorMA(blade_tip, -0.1, end_dir, saber.oldorigin);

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
				angle_scale = 0.8;
		}

		saber.radius = coreradius * angle_scale;
		saber.saberLength = end_len;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		if (color != SABER_RGB && color != SABER_PIMP && color != SABER_WHITE && color != SABER_SCRIPTED)
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
		else
		{
			for (i = 0; i < 3; i++)
				saber.shaderRGBA[i] = rgb[i];
			saber.shaderRGBA[3] = 255;
		}
		sbak = saber;
		trap->R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB || color == SABER_PIMP || color == SABER_WHITE || color == SABER_SCRIPTED)
		{
			sbak.customShader = cgs.media.sfxSaberEnd2Shader;
			saber.reType = RT_LINE;
			saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
			saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			saber.radius = coreradius * angle_scale;
			saber.saberLength = end_len;
			trap->R_AddRefEntityToScene(&sbak);
		}
	}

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
			trap->R_AddRefEntityToScene(&saber);
		}
		saber.customShader = ignite;
		saber.radius = ignite_radius * 0.25f;
		saber.shaderRGBA[0] = 0xff;
		saber.shaderRGBA[1] = 0xff;
		saber.shaderRGBA[2] = 0xff;
		saber.shaderRGBA[3] = 0xff;
		trap->R_AddRefEntityToScene(&saber);

		if (color == SABER_RGB ||
			color == SABER_PIMP ||
			color == SABER_WHITE ||
			color == SABER_SCRIPTED)
		{
			saber.customShader = cgs.media.whiteIgniteFlare;
			saber.radius = ignite_radius * 0.25f;
			saber.shaderRGBA[0] = 0xff;
			saber.shaderRGBA[1] = 0xff;
			saber.shaderRGBA[2] = 0xff;
			saber.shaderRGBA[3] = 0xff;
			trap->R_AddRefEntityToScene(&saber);
		}
	}
}

#define	MAX_MARK_FRAGMENTS	128
#define	MAX_MARK_POINTS		384
extern markPoly_t* CG_AllocMark(void);

static void CG_CreateSaberMarks(vec3_t start, vec3_t end, vec3_t normal)
{
	//	byte			colors[4];
	int i = 0, j = 0;
	matrix3_t axis = { 0 };
	vec3_t original_points[4] = { 0 };
	vec3_t markPoints[MAX_MARK_POINTS] = { 0 }, projection = { 0 };
	polyVert_t* v = NULL;
	markFragment_t markFragments[MAX_MARK_FRAGMENTS] = { 0 }, * mf = NULL;

	if (!cg_marks.integer)
	{
		return;
	}

	VectorSubtract(end, start, axis[1]);
	VectorNormalize(axis[1]);

	// create the texture axis
	VectorCopy(normal, axis[0]);
	CrossProduct(axis[1], axis[0], axis[2]);

	// create the full polygon that we'll project
	for (i = 0; i < 3; i++)
	{
		const float radius = 0.65f;
		// stretch a bit more in the direction that we are traveling in...  debateable as to whether this makes things better or worse
		original_points[0][i] = start[i] - radius * axis[1][i] - radius * axis[2][i];
		original_points[1][i] = end[i] + radius * axis[1][i] - radius * axis[2][i];
		original_points[2][i] = end[i] + radius * axis[1][i] + radius * axis[2][i];
		original_points[3][i] = start[i] - radius * axis[1][i] + radius * axis[2][i];
	}

	VectorScale(normal, -1, projection);

	// get the fragments
	const int numFragments = trap->R_MarkFragments(4, (const float(*)[3])original_points,
		projection, MAX_MARK_POINTS, markPoints[0], MAX_MARK_FRAGMENTS, markFragments);

	for (i = 0, mf = markFragments; i < numFragments; i++, mf++)
	{
		polyVert_t verts[MAX_VERTS_ON_POLY] = { 0 };
		// we have an upper limit on the complexity of polygons that we store persistantly
		if (mf->numPoints > MAX_VERTS_ON_POLY)
		{
			mf->numPoints = MAX_VERTS_ON_POLY;
		}

		for (j = 0, v = verts; j < mf->numPoints; j++, v++)
		{
			vec3_t mid = { 0 };
			vec3_t delta = { 0 };

			// Set up our texture coords, this may need some work
			VectorCopy(markPoints[mf->firstPoint + j], v->xyz);
			VectorAdd(end, start, mid);
			VectorScale(mid, 0.5f, mid);
			VectorSubtract(v->xyz, mid, delta);

			v->st[0] = 0.5f + DotProduct(delta, axis[1]) * 0.06f; // as SP: stable UVs, no per-vertex jitter
			v->st[1] = 0.5f + DotProduct(delta, axis[2]) * 0.12f;
		}

		if (cg_saberDynamicMarks.integer)
		{
			int i1 = 0;
			int i_2 = 0;
			addpolyArgStruct_t apArgs = { 0 };
			vec3_t x = { 0 };

			memset(&apArgs, 0, sizeof apArgs);

			while (i1 < 4)
			{
				while (i_2 < 3)
				{
					apArgs.p[i1][i_2] = verts[i1].xyz[i_2];

					i_2++;
				}

				i_2 = 0;
				i1++;
			}

			i1 = 0;
			i_2 = 0;

			while (i1 < 4)
			{
				while (i_2 < 2)
				{
					apArgs.ev[i1][i_2] = verts[i1].st[i_2];

					i_2++;
				}

				i_2 = 0;
				i1++;
			}

			//When using addpoly, having a situation like this tends to cause bad results.
			//(I assume it doesn't like trying to draw a polygon over two planes and extends
			//the vertex out to some odd value)
			VectorSubtract(apArgs.p[0], apArgs.p[3], x);
			if (VectorLength(x) > 3.0f)
			{
				return;
			}

			// the call carries four points (addpolyArgStruct_t): a fragment with more made the engine read past them, which
			// drew a corner far away (a long line across the map)
			apArgs.numVerts = mf->numPoints > 4 ? 4 : mf->numPoints;
			VectorCopy(vec3_origin, apArgs.vel);
			VectorCopy(vec3_origin, apArgs.accel);

			apArgs.alpha1 = 1.0f;
			apArgs.alpha2 = 0.0f;
			apArgs.alphaParm = 255.0f;

			VectorSet(apArgs.rgb1, 0.0f, 0.0f, 0.0f);
			VectorSet(apArgs.rgb2, 0.0f, 0.0f, 0.0f);

			apArgs.rgbParm = 0.0f;

			apArgs.bounce = 0;
			apArgs.motionDelay = 0;
			apArgs.killTime = cg_saberDynamicMarkTime.integer;
			apArgs.shader = cgs.media.rivetMarkShader;
			apArgs.flags = 0x08000000 | 0x00000004;

			trap->FX_AddPoly(&apArgs);

			apArgs.shader = cgs.media.mSaberDamageGlow;
			apArgs.rgb1[0] = 215 + Q_flrand(0.0f, 1.0f) * 40.0f;
			apArgs.rgb1[1] = 96 + Q_flrand(0.0f, 1.0f) * 32.0f;
			apArgs.rgb1[2] = apArgs.alphaParm = Q_flrand(0.0f, 1.0f) * 15.0f;

			apArgs.rgb1[0] /= 255;
			apArgs.rgb1[1] /= 255;
			apArgs.rgb1[2] /= 255;
			VectorCopy(apArgs.rgb1, apArgs.rgb2);

			apArgs.killTime = 1500; // as SP: the glow fades over ~1.5 s (SP starts it 8500 ms into a 10 s mark), was 100

			trap->FX_AddPoly(&apArgs);
		}
		else
		{
			// save it persistantly, do burn first
			markPoly_t* mark = CG_AllocMark();
			mark->time = cg.time;
			mark->alphaFade = qtrue;
			mark->markShader = cgs.media.rivetMarkShader;
			mark->poly.numVerts = mf->numPoints;
			mark->color[0] = mark->color[1] = mark->color[2] = mark->color[3] = 255;
			memcpy(mark->verts, verts, mf->numPoints * sizeof verts[0]);

			// And now do a glow pass
			// by moving the start time back, we can hack it to fade out way before the burn does
			mark = CG_AllocMark();
			mark->time = cg.time - 8500;
			mark->alphaFade = qfalse;
			mark->markShader = cgs.media.mSaberDamageGlow;
			mark->poly.numVerts = mf->numPoints;
			mark->color[0] = 215 + Q_flrand(0.0f, 1.0f) * 40.0f;
			mark->color[1] = 96 + Q_flrand(0.0f, 1.0f) * 32.0f;
			mark->color[2] = mark->color[3] = Q_flrand(0.0f, 1.0f) * 15.0f;
			memcpy(mark->verts, verts, mf->numPoints * sizeof verts[0]);
		}
	}
}

qboolean CG_G2TraceCollide(trace_t* tr, const vec3_t mins, const vec3_t maxs, const vec3_t last_valid_start,
	const vec3_t last_valid_end)
{
	G2Trace_t g2_trace = { 0 };
	int t_n = 0;
	float f_radius = 0.0f;

	if (mins && maxs &&
		(mins[0] || maxs[0]))
	{
		f_radius = (maxs[0] - mins[0]) / 2.0f;
	}

	memset(&g2_trace, 0, sizeof g2_trace);

	while (t_n < MAX_G2_COLLISIONS)
	{
		g2_trace[t_n].mEntityNum = -1;
		t_n++;
	}
	centity_t* g2_hit = &cg_entities[tr->entityNum];

	if (g2_hit && g2_hit->ghoul2)
	{
		vec3_t angles = { 0 };
		angles[ROLL] = angles[PITCH] = 0;
		angles[YAW] = g2_hit->lerpAngles[YAW];

		if (com_optvehtrace.integer &&
			g2_hit->currentState.eType == ET_NPC &&
			g2_hit->currentState.NPC_class == CLASS_VEHICLE &&
			g2_hit->m_pVehicle)
		{
			trap->G2API_CollisionDetectCache(g2_trace, g2_hit->ghoul2, angles, g2_hit->lerpOrigin, cg.time,
				g2_hit->currentState.number, (float*)last_valid_start,
				(float*)last_valid_end,
				g2_hit->modelScale, 0, cg_g2TraceLod.integer, f_radius);
		}
		else
		{
			trap->G2API_CollisionDetect(g2_trace, g2_hit->ghoul2, angles, g2_hit->lerpOrigin, cg.time,
				g2_hit->currentState.number, (float*)last_valid_start, (float*)last_valid_end,
				g2_hit->modelScale, 0, cg_g2TraceLod.integer, f_radius);
		}

		if (g2_trace[0].mEntityNum != g2_hit->currentState.number)
		{
			tr->fraction = 1.0f;
			tr->entityNum = ENTITYNUM_NONE;
			tr->startsolid = 0;
			tr->allsolid = 0;
			return qfalse;
		}
		//Yay!
		VectorCopy(g2_trace[0].mCollisionPosition, tr->endpos);
		VectorCopy(g2_trace[0].mCollisionNormal, tr->plane.normal);
		return qtrue;
	}

	return qfalse;
}

static void CG_G2SaberEffects(vec3_t start, vec3_t end, const centity_t* owner)
{
	trace_t trace = { 0 };
	qboolean back_wards = qfalse;
	qboolean done_with_traces = qfalse;

	while (!done_with_traces)
	{
		vec3_t end_tr = { 0 };
		vec3_t start_tr = { 0 };
		if (!back_wards)
		{
			VectorCopy(start, start_tr);
			VectorCopy(end, end_tr);
		}
		else
		{
			VectorCopy(end, start_tr);
			VectorCopy(start, end_tr);
		}

		CG_Trace(&trace, start_tr, NULL, NULL, end_tr, owner->currentState.number, MASK_PLAYERSOLID);

		if (trace.entityNum < MAX_CLIENTS || cg_entities[trace.entityNum].currentState.eType == ET_NPC)
		{
			//hit a client..
			CG_G2TraceCollide(&trace, NULL, NULL, start_tr, end_tr);

			if (trace.entityNum != ENTITYNUM_NONE)
			{
				//it succeeded with the ghoul2 trace
				trap->FX_PlayEffectID(cgs.effects.mSaberCut, trace.endpos, trace.plane.normal, -1, -1, qfalse);
				trap->S_StartSound(trace.endpos, trace.entityNum, CHAN_AUTO, trap->S_RegisterSound(va("sound/weapons/saber/saberhit%i.mp3", Q_irand(1, 15))));
			}
		}

		if (!back_wards)
		{
			back_wards = qtrue;
		}
		else
		{
			done_with_traces = qtrue;
		}
	}
}

#define CG_MAX_SABER_COMP_TIME 400 //last registered saber entity hit must match within this many ms for the client effect to take place.

/*
===================
CG_AddGhoul2Mark

Adds a Ghoul2 decal (saber burn mark) to a model.
This is the MP version — cleaned and corrected with no behaviour changes.
===================
*/
void CG_AddGhoul2Mark(const int shader, const float size,
	vec3_t start, vec3_t end, const int entnum,
	vec3_t entposition, const float entangle,
	void* ghoul2, vec3_t scale, const int lifeTime)
{
	SSkinGoreData goreSkin = { 0 };

	assert(ghoul2);

	memset(&goreSkin, 0, sizeof(goreSkin));

	// Too many marks already?
	if (trap->G2API_GetNumGoreMarks(ghoul2, 0) >= cg_ghoul2Marks.integer)
		return;

	// Basic gore parameters
	goreSkin.growDuration = -1;     // default expand time
	goreSkin.goreScaleStartFraction = 1.0f;   // default start scale
	goreSkin.frontFaces = qtrue;
	goreSkin.backFaces = qtrue;
	goreSkin.lifeTime = lifeTime;
	goreSkin.baseModelOnly = qfalse;

	goreSkin.currentTime = cg.time;
	goreSkin.entNum = entnum;
	goreSkin.SSize = size;
	goreSkin.TSize = size;
	goreSkin.theta = flrand(0.0f, 6.28f);
	goreSkin.shader = shader;

	// Scale safety
	if (!scale[0] && !scale[1] && !scale[2])
	{
		VectorSet(goreSkin.scale, 1.0f, 1.0f, 1.0f);
	}
	else
	{
		VectorCopy(scale, goreSkin.scale);
	}

	// Hit location
	VectorCopy(start, goreSkin.hitLocation);

	// Ray direction (must be normalized)
	VectorSubtract(end, start, goreSkin.rayDirection);
	if (VectorNormalize(goreSkin.rayDirection) < 0.1f)
		return;

	// Entity transform
	VectorCopy(entposition, goreSkin.position);
	goreSkin.angles[YAW] = entangle;

	// Submit to Ghoul2
	trap->G2API_AddSkinGore(ghoul2, &goreSkin);
}

/*
===================
CG_SaberCompWork

Client‑side saber hit confirmation.
Runs after the server reports a saber hit and applies:
- Ghoul2 hit marks
- Hit effects
- Hit sounds
===================
*/
static void CG_SaberCompWork(vec3_t start, vec3_t end, centity_t* owner,
	const int saberNum, const int bladeNum)
{
	trace_t        trace = { 0 };
	qboolean       doEffect = qfalse;
	clientInfo_t* client = NULL;

	// Too long since server-reported hit → ignore
	if (cg.time - owner->serverSaberHitTime > CG_MAX_SABER_COMP_TIME)
		return;

	// Avoid doing effects on the same frame the server reports the hit
	if (cg.time == owner->serverSaberHitTime)
		return;

	// Perform a single trace from saber start → end
	vec3_t startTr = { 0 }, endTr = { 0 };
	VectorCopy(start, startTr);
	VectorCopy(end, endTr);

	CG_Trace(&trace, startTr, NULL, NULL, endTr,
		owner->currentState.number, MASK_PLAYERSOLID);

	// Only continue if we hit the entity the server says we hit
	if (trace.entityNum != owner->serverSaberHitIndex)
		return;

	// If the target has a Ghoul2 instance, do a Ghoul2 collision trace
	if (cg_entities[trace.entityNum].ghoul2)
	{
		CG_G2TraceCollide(&trace, NULL, NULL, startTr, endTr);

		if (trace.entityNum != ENTITYNUM_NONE)
		{
			doEffect = qtrue;

			if (cg_ghoul2Marks.integer)
			{
				centity_t* trEnt = &cg_entities[trace.entityNum];

				if (trEnt->ghoul2)
				{
					// Skip fighters (full axial rotation causes bad marks)
					if (trEnt->currentState.eType != ET_NPC ||
						trEnt->currentState.NPC_class != CLASS_VEHICLE ||
						!trEnt->m_pVehicle ||
						trEnt->m_pVehicle->m_pVehicleInfo->type != VH_FIGHTER)
					{
						vec3_t ePos = { 0 };
						int weaponMarkShader = 0;
						int markShader = cgs.media.bdecal_saberglow;

						// Compute hit direction
						VectorSubtract(endTr, trace.endpos, ePos);
						VectorNormalize(ePos);
						VectorMA(trace.endpos, 4.0f, ePos, ePos);

						// Resolve client info
						if (owner->currentState.eType == ET_NPC)
							client = owner->npcClient;
						else
							client = &cgs.clientinfo[owner->currentState.clientNum];

						// Saber‑specific mark shaders
						if (client && client->infoValid)
						{
							saberInfo_t* saber = &client->saber[saberNum];

							if (WP_SaberBladeUseSecondBladeStyle(saber, bladeNum))
							{
								if (saber->g2MarksShader2)
									markShader = saber->g2MarksShader2;

								if (saber->g2WeaponMarkShader2)
									weaponMarkShader = saber->g2WeaponMarkShader2;
							}
							else
							{
								if (saber->g2MarksShader)
									markShader = saber->g2MarksShader;

								if (saber->g2WeaponMarkShader)
									weaponMarkShader = saber->g2WeaponMarkShader;
							}
						}

						// Vehicles that resist marking → skip
						if (!(trEnt->currentState.NPC_class == CLASS_VEHICLE &&
							trEnt->m_pVehicle &&
							trEnt->m_pVehicle->m_pVehicleInfo->ResistsMarking))
						{
							// Apply mark to the target
							CG_AddGhoul2Mark(markShader,
								flrand(3.0f, 4.0f),
								trace.endpos,
								ePos,
								trace.entityNum,
								trEnt->lerpOrigin,
								trEnt->lerpAngles[YAW],
								trEnt->ghoul2,
								trEnt->modelScale,
								Q_irand(20000, 30000));

							// Splashback mark on the attacker’s weapon
							if (weaponMarkShader)
							{
								vec3_t splashDir = { 0 };
								VectorScale(ePos, -1, splashDir);

								CG_AddGhoul2Mark(weaponMarkShader,
									flrand(0.5f, 2.0f),
									trace.endpos,
									splashDir,
									owner->currentState.clientNum,
									owner->lerpOrigin,
									owner->lerpAngles[YAW],
									owner->ghoul2,
									owner->modelScale,
									Q_irand(20000, 30000));
							}

							// Blood sparks + hit sound
							if (client && client->infoValid)
							{
								trap->FX_PlayEffectID(CG_SaberBloodEffectForMode(),
									trace.endpos,
									trace.plane.normal,
									-1, -1, qfalse);

								trap->S_StartSound(trace.endpos,
									trace.entityNum,
									CHAN_AUTO,
									trap->S_RegisterSound(
										va("sound/weapons/saber/saberhit%i.mp3",
											Q_irand(1, 15))));
							}
						}
					}
				}
			}
		}
	}
	else
	{
		// Not a Ghoul2 model (a crate, a door, a breakable brush). The server's hit event has played the hit effect once
		// (EV_SABER_HIT). Playing it here as well, on every frame the blade stays inside (5 ms apart, for up to
		// CG_MAX_SABER_COMP_TIME), started the effect's sound dozens of times for one strike on a crate. The blade's
		// wall sparks still show on brush models.
		return;
	}

	// Apply hit effects (sparks, body hit, etc.)
	if (doEffect)
	{
		int hitPersonFX = CG_SaberBloodEffectForMode();
		int hitOtherFX = cgs.effects.mSaberBodyHit;

		// Resolve client info
		if (owner->currentState.eType == ET_NPC)
			client = owner->npcClient;
		else
			client = &cgs.clientinfo[owner->currentState.clientNum];

		// Saber‑specific hit effects
		if (client && client->infoValid)
		{
			saberInfo_t* saber = &client->saber[saberNum];

			if (WP_SaberBladeUseSecondBladeStyle(saber, bladeNum))
			{
				if (saber->hitPersonEffect2)
					hitPersonFX = saber->hitPersonEffect2;

				if (saber->hitOtherEffect2)
					hitOtherFX = saber->hitOtherEffect2;
			}
			else
			{
				if (saber->hitPersonEffect)
					hitPersonFX = saber->hitPersonEffect;

				if (saber->hitOtherEffect)
					hitOtherFX = saber->hitOtherEffect;
			}
		}

		// Ensure normal is valid
		if (!trace.plane.normal[0] &&
			!trace.plane.normal[1] &&
			!trace.plane.normal[2])
		{
			trace.plane.normal[1] = 1;
		}

		// Flesh vs. non‑flesh hit
		if (owner->serverSaberFleshImpact)
		{
			trap->FX_PlayEffectID(hitPersonFX,
				trace.endpos,
				trace.plane.normal,
				-1, -1, qfalse);
		}
		else
		{
			trap->FX_PlayEffectID(hitOtherFX,
				trace.endpos,
				trace.plane.normal,
				-1, -1, qfalse);
		}
	}
}

#define SABER_TRAIL_TIME	40.0f
#define FX_USE_ALPHA		0x08000000

qboolean PM_SuperBreakWinAnim(int anim);

/*
=================
CG_SaberRainFizz

As SP wp_saber.cpp WP_SaberDamageTrace: a lit blade that is outside in the rain fizzes now and then.
Client-side only (no events, no network traffic): the weather comes from the weather configstrings
(bg_weather.c, fed by CG_ParseWeatherEffect). Each blade rolls the weather's chance once per SABER_RAIN_ROLL_MSEC,
whatever the frame rate, and is quiet for SABER_RAIN_FIZZ_GAP after a fizz: one every 1.5 - 2 s. (It was two a second
with no gap; a fizz is a column of 4 - 8 steam puffs that stays where it started for up to 1.5 s, so a running player
left a row of five or six columns behind - MD9 4e7cd4d, DH 2026-12-08.) The "outside" test is only made when the roll
succeeds, and is cached per entity and saber.
=================
*/
#define SABER_RAIN_FIZZ_CHECK_TIME	250	// re-check "outside" every 250-500 ms
#define SABER_RAIN_ROLL_MSEC		50	// one roll per 50 ms: SP's server frame, the chance is per that
#define SABER_RAIN_FIZZ_GAP			1000	// a blade that fizzed is quiet this long

static int cg_saberRainOutsideTime[MAX_GENTITIES][MAX_SABERS];
static qboolean cg_saberRainOutside[MAX_GENTITIES][MAX_SABERS];
static int cg_saberRainNextRoll[MAX_GENTITIES][MAX_SABERS][MAX_BLADES];

static void CG_SaberRainFizz(const centity_t* cent, const int saberNum, const int bladeNum, const vec3_t org,
	const vec3_t dir, const float length)
{
	const float chance = cgs.weather.raining ? cgs.weather.saberFizzChance : 0.0f; // (bg_weather.c, as MD9)
	const int num = cent->currentState.number;

	if (chance <= 0.0f || length <= 0.0f || num < 0 || num >= MAX_GENTITIES || saberNum < 0 || saberNum >= MAX_SABERS
		|| bladeNum < 0 || bladeNum >= MAX_BLADES)
	{
		return;
	}

	int* nextRoll = &cg_saberRainNextRoll[num][saberNum][bladeNum];

	// not this blade's time to roll yet (a timer further off than the gap is from before a cg.time jump: roll now)
	if (*nextRoll > cg.time && *nextRoll - cg.time <= SABER_RAIN_FIZZ_GAP)
	{
		return;
	}
	*nextRoll = cg.time + SABER_RAIN_ROLL_MSEC;

	if (Q_flrand(0.0f, 1.0f) >= chance)
	{
		return;
	}

	if (cg.time >= cg_saberRainOutsideTime[num][saberNum]
		|| cg_saberRainOutsideTime[num][saberNum] - cg.time > SABER_RAIN_FIZZ_CHECK_TIME * 2)
	{
		cg_saberRainOutside[num][saberNum] = BG_WeatherPointOutside(org, num);
		cg_saberRainOutsideTime[num][saberNum] = cg.time + SABER_RAIN_FIZZ_CHECK_TIME + Q_irand(0, SABER_RAIN_FIZZ_CHECK_TIME);
	}

	if (cg_saberRainOutside[num][saberNum])
	{
		vec3_t pos = { 0 };
		vec3_t up = { 0.0f, 0.0f, 1.0f };

		*nextRoll = cg.time + SABER_RAIN_FIZZ_GAP;
		VectorMA(org, length * Q_flrand(0.0f, 1.0f), dir, pos);
		trap->FX_PlayEffectID(cgs.effects.mSaberRainFizz, pos, up, -1, -1, qfalse);
	}
}

// Grass cutting smoke (2026-11-03, DH, cg_grassCutSmoke): thin lines of smoke rise from the cut grass ends along the
// blade's low end from last frame (from) to now (to), one every 8 units (at most 4), each six light puffs that grow as
// they rise at different speeds (a thin column that clears the grass, 40+ units tall) and fade within 2-3 s
// (gfx/effects/jk_smoke5). At most 64 lines live at a time.
static void CG_GrassCutSmoke(const vec3_t from, const vec3_t to, const qhandle_t shader)
{
	static int lineTimes[64];
	vec3_t d = { 0 };
	VectorSubtract(to, from, d);
	int n = (int)(VectorLength(d) / 8.0f) + 1;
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
		vec3_t org = { 0 };
		VectorMA(from, (i + 0.5f) / n, d, org);
		org[0] += Q_flrand(-2.0f, 2.0f);
		org[1] += Q_flrand(-2.0f, 2.0f);
		for (int k = 0; k < 6; k++)
		{
			addspriteArgStruct_t s = { 0 };
			VectorCopy(org, s.origin);
			VectorSet(s.vel, Q_flrand(-1.0f, 1.0f), Q_flrand(-1.0f, 1.0f), 6.0f + k * 3.0f);
			VectorSet(s.accel, 0.0f, 0.0f, 1.5f);
			s.scale = 1.5f + k * 0.25f;
			s.dscale = 4.0f + k * 0.6f;
			s.sAlpha = 0.4f - k * 0.04f;
			s.eAlpha = 0.0f;
			s.rotation = Q_flrand(0.0f, 360.0f);
			s.bounce = 0.0f;
			s.life = 2200 + k * 150;
			s.shader = shader;
			s.flags = 0x08000000; // FX_USE_ALPHA: fade with alpha, not by darkening (alpha-blended smoke)
			trap->FX_AddSprite(&s);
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
	static float last[MAX_GENTITIES][MAX_SABERS][MAX_BLADES][6];
	static int lastTime[MAX_GENTITIES][MAX_SABERS][MAX_BLADES];
	const int num = cent->currentState.number;

	if (!registered || cg.time < registerTime - 1000)
	{	// once, and again on a new map (SP: the clock starts again)
		for (int i = 0; i < 8; i++)
		{
			strikeSounds[i] = trap->S_RegisterSound(va("sound/weapons/saber/saber_strike_grass%d.mp3", i + 1));
		}
		memset(lastSound, 0, sizeof(lastSound));
		memset(lastSoundCheck, 0, sizeof(lastSoundCheck));
		memset(lastGrass, 0, sizeof(lastGrass));
		registerTime = cg.time;
		trap->Cvar_Register(&cg_grassCutFx, "cg_grassCutFx", "1", CVAR_ARCHIVE);
		trap->Cvar_Register(&cg_grassCutDebrisTime, "cg_grassCutDebrisTime", "10", CVAR_ARCHIVE);
		trap->Cvar_Register(&cg_grassCutSound, "cg_grassCutSound", "1", CVAR_ARCHIVE);
		trap->Cvar_Register(&r_grassCutHit, "r_grassCutHit", "0", 0);
		trap->Cvar_Register(&cg_grassCutSmoke, "cg_grassCutSmoke", "1", CVAR_ARCHIVE);
		smokeShader = trap->R_RegisterShader("gfx/effects/jk_smoke5");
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
	vec3_t pb = { 0 }, pt = { 0 };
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
	vec3_t swing = { 0 };
	for (int k = 0; k < 3; k++)
	{
		swing[k] = tip[k] - pt[k] - (base[k] - pb[k]);
	}
	const float low = base[2] < tip[2] ? base[2] : tip[2];
	if (low > cent->lerpOrigin[2] - 24.0f + 48.0f || VectorLengthSquared(swing) < 9.0f)
	{
		return; // too high for grass, or not swinging
	}
	trap->Cvar_Update(&cg_grassCutFx);
	trap->Cvar_Update(&cg_grassCutDebrisTime);
	trap->Cvar_Update(&cg_grassCutSound);
	trap->Cvar_Update(&cg_grassCutSmoke);
	const qboolean soundDue = cg_grassCutSound.integer && (cg.time - lastSoundCheck[num] >= 100 || cg.time < lastSoundCheck[num]) ? qtrue : qfalse;
	const qboolean smokeDue = cg_grassCutSmoke.integer && smokeShader && (cg.time - lastSmoke[num] >= 100 || cg.time < lastSmoke[num])
		? qtrue : qfalse;
	if (soundDue || smokeDue)
	{
		if (soundDue)
		{
			lastSoundCheck[num] = cg.time;
		}
		vec3_t from = { 0 }, down = { 0 };
		trace_t tr = { 0 };
		VectorCopy(base[2] < tip[2] ? base : tip, from);
		VectorCopy(from, down);
		down[2] -= 40.0f;
		CG_Trace(&tr, from, NULL, NULL, down, num, MASK_SOLID);
		const int material = tr.surfaceFlags & MATERIAL_MASK;
		// or the renderer saw a recent cut near the blade land in surface-sprite grass or a plant model (r_grassCutHit =
		// "time x y", tr_grasscut.h): grass on maps whose ground has no grass material
		trap->Cvar_Update(&r_grassCutHit);
		const int hitTime = atoi(r_grassCutHit.string);
		const char* hitX = strchr(r_grassCutHit.string, ' ');
		const char* hitY = hitX ? strchr(hitX + 1, ' ') : NULL;
		const qboolean grassHit = hitY && cg.time >= hitTime && cg.time - hitTime < 300 && fabs(atof(hitX + 1) - from[0]) < 64.0f
			&& fabs(atof(hitY + 1) - from[1]) < 64.0f ? qtrue : qfalse;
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
						trap->S_StartSound(tr.fraction < 1.0f ? tr.endpos : from, num, CHAN_MUSIC, strikeSounds[pick]);
					}
					lastSound[num] = cg.time;
				}
				lastGrass[num] = cg.time;
			}
			if (smokeDue)
			{	// smoke from the cut ends along the blade's low end since last frame
				vec3_t lastLow = { 0 };
				VectorCopy(pb[2] < pt[2] ? pb : pt, lastLow);
				CG_GrassCutSmoke(lastLow, from, smokeShader);
				lastSmoke[num] = cg.time;
			}
		}
	}
	trap->SendConsoleCommand(va("grass_wave %d %.1f %.1f %.1f 0 0 3 0 %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %d %.1f 3\n", cg.time,
		base[0], base[1], base[2], pb[0], pb[1], pb[2], pt[0], pt[1], pt[2], tip[0], tip[1], tip[2],
		cg_grassCutFx.integer, cg_grassCutDebrisTime.value));
}

/*
=================
CG_SaberWallSound

The sound of a lit blade in a wall. It started again every 100 ms for as long as the blade touched, on one channel
for everybody (entity -1): a swing through a crate played its sound three times, each start cutting the last one
off, and two players at walls cut each other's sounds.
Now, per player:
- an attack plays one strike sound (the next one when the saber move changes, or after SABER_WALL_STRIKE_AGAIN ms
  of the same move);
- any other saber move (the start or the return of a swing, a transition) plays a scrape at once and the next one
  SABER_WALL_SWING_GAP later at the earliest: one per pass through a wall;
- a blade at rest on a wall scrapes as in SP: SABER_WALL_SCRAPE_GAP apart and one frame in four.
No scrape over a strike that has just started. As SP the sound is on the player's own item channel.
=================
*/
#define SABER_WALL_STRIKE_AGAIN	700
#define SABER_WALL_STRIKE_CLEAR	300
#define SABER_WALL_SWING_GAP	300
#define SABER_WALL_SCRAPE_GAP	100

static void CG_SaberWallSound(const centity_t* cent, vec3_t pos)
{
	static int strikeTime[MAX_GENTITIES];
	static int strikeMove[MAX_GENTITIES];
	static int scrapeTime[MAX_GENTITIES];
	const int num = cent->currentState.number;

	if (num < 0 || num >= MAX_GENTITIES)
	{
		return;
	}

	// (a time from before a cg.time jump back counts as long ago)
	const int sinceStrike = strikeTime[num] && cg.time >= strikeTime[num] ? cg.time - strikeTime[num] : SABER_WALL_STRIKE_AGAIN;
	const int sinceScrape = scrapeTime[num] && cg.time >= scrapeTime[num] ? cg.time - scrapeTime[num] : SABER_WALL_STRIKE_AGAIN;

	if (PM_SaberInAttack(cent->currentState.saberMove) || PM_SaberInSpecialAttack(cent->currentState.torsoAnim))
	{
		if (sinceStrike < SABER_WALL_STRIKE_AGAIN && strikeMove[num] == cent->currentState.saberMove)
		{
			return; // this swing has had its sound
		}

		strikeTime[num] = cg.time;
		strikeMove[num] = cent->currentState.saberMove;
		trap->S_StartSound(pos, num, CHAN_ITEM,
			trap->S_RegisterSound(va("sound/weapons/saber/saberstrikewall%i", Q_irand(1, 17))));
		return;
	}

	if (sinceStrike < SABER_WALL_STRIKE_CLEAR)
	{
		return;
	}

	if (cent->currentState.saberMove > LS_READY)
	{
		if (sinceScrape < SABER_WALL_SWING_GAP)
		{
			return;
		}
	}
	else if (sinceScrape < SABER_WALL_SCRAPE_GAP || Q_irand(0, 3))
	{
		return;
	}

	scrapeTime[num] = cg.time;
	trap->S_StartSound(pos, num, CHAN_ITEM,
		trap->S_RegisterSound(va("sound/weapons/saber/saberhitwall%i", Q_irand(1, 3))));
}

void CG_AddSaberBlade(centity_t* cent, centity_t* scent, int renderfx, int saberNum, int bladeNum, vec3_t origin,
	vec3_t angles, qboolean from_saber, qboolean dont_draw)
{
	vec3_t org = { 0 }, end = { 0 },
		axis[3] = { 0, 0, 0, 0, 0, 0, 0, 0, 0 }; // shut the compiler up
	vec3_t rgb1 = { 255.0f, 255.0f, 255.0f };
	trace_t trace = { 0 };
	float saber_len = 0.0f;
	clientInfo_t* client = NULL;
	centity_t* saberEnt = NULL;
	saberTrail_t* saber_trail = NULL;
	mdxaBone_t boltMatrix = { 0 };
	vec3_t future_angles = { 0 };
	effectTrailArgStruct_t fx = { 0 };
	int scolor = 0;
	int use_model_index = 0;

	if (cent->currentState.eType == ET_NPC)
	{
		client = cent->npcClient;
		assert(client);
	}
	else
	{
		client = &cgs.clientinfo[cent->currentState.number];
	}

	// a thrown saber stuck in a wall or a body: the wall / body cuts the blade short, that's no ignition
	cg_saberNoIgniteFlare = scent != cent && (scent->currentState.eFlags & EF_MISSILE_STICK) ? qtrue : qfalse;

	saberEnt = &cg_entities[cent->currentState.saberEntityNum];
	saber_len = client->saber[saberNum].blade[bladeNum].length;

	if (saber_len <= 0 && !dont_draw)
	{
		//don't bother then.
		return;
	}

	// as SP: while igniting / retracting, draw (and marks-trace) the blade 8 units longer, capped at lengthMax
	if (saber_len > 0 && saber_len < client->saber[saberNum].blade[bladeNum].lengthMax)
	{
		if (saber_len < client->saber[saberNum].blade[bladeNum].lengthMax - 8)
		{
			saber_len += 8;
		}
		else
		{
			saber_len = client->saber[saberNum].blade[bladeNum].lengthMax;
		}
	}

	future_angles[YAW] = angles[YAW];
	future_angles[PITCH] = angles[PITCH];
	future_angles[ROLL] = angles[ROLL];

	if (from_saber)
	{
		use_model_index = 0;
	}
	else
	{
		use_model_index = saberNum + 1;
	}
	//Assume bladeNum is equal to the bolt index because bolts should be added in order of the blades.
	//if there is an effect on this blade, play it
	if (!WP_SaberBladeUseSecondBladeStyle(&client->saber[saberNum], bladeNum)
		&& client->saber[saberNum].bladeEffect)
	{
		trap->FX_PlayBoltedEffectID(client->saber[saberNum].bladeEffect, scent->lerpOrigin,
			scent->ghoul2, bladeNum, scent->currentState.number, use_model_index, -1, qfalse);
	}
	else if (WP_SaberBladeUseSecondBladeStyle(&client->saber[saberNum], bladeNum)
		&& client->saber[saberNum].bladeEffect2)
	{
		trap->FX_PlayBoltedEffectID(client->saber[saberNum].bladeEffect2, scent->lerpOrigin,
			scent->ghoul2, bladeNum, scent->currentState.number, use_model_index, -1, qfalse);
	}
	//get the boltMatrix
	trap->G2API_GetBoltMatrix(scent->ghoul2, use_model_index, bladeNum, &boltMatrix, future_angles, origin, cg.time,
		cgs.game_models, scent->modelScale);

	// work the matrix axis stuff into the original axis and origins used.
	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, org);
	BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, axis[0]);

	if (!from_saber && saberEnt && !cent->currentState.saberInFlight)
	{
		VectorCopy(org, saberEnt->currentState.pos.trBase);

		VectorCopy(axis[0], saberEnt->currentState.apos.trBase);
	}

	VectorMA(org, saber_len, axis[0], end);

	VectorAdd(end, axis[0], end);

	if (saber_len > 0.0f && !from_saber)
	{
		CG_GrassCut(cent, saberNum, bladeNum, org, end);
	}

	if (cent->currentState.eType == ET_NPC)
	{
		scolor = client->saber[saberNum].blade[bladeNum].color;

		// a Force Projection copy (w_force.c) has its caster's blade colours (DH 2026-11-09)
		if (cent->currentState.NPC_class == CLASS_PROJECTION && cent->currentState.otherentityNum2 >= 0
			&& cent->currentState.otherentityNum2 < MAX_CLIENTS && cgs.clientinfo[cent->currentState.otherentityNum2].infoValid)
		{
			const clientInfo_t* caster = &cgs.clientinfo[cent->currentState.otherentityNum2];
			scolor = saberNum == 0 ? caster->icolor1 : caster->icolor2;
		}
	}
	else
	{
		if (saberNum == 0)
		{
			scolor = client->icolor1;
		}
		else
		{
			scolor = client->icolor2;
		}
	}

	if ((team_sabercolours.integer < 1
		|| team_sabercolours.integer == 1 && cg.snap && cg.snap->ps.clientNum != cent->currentState.number) &&
		cgs.gametype >= GT_TEAM &&
		cgs.gametype != GT_SIEGE &&
		!cgs.jediVmerc &&
		cent->currentState.eType != ET_NPC)
	{
		//racc - in a team game where we want to override the saber colors.
		if (client->team == TEAM_RED)
		{
			scolor = SABER_RED;
		}
		else if (client->team == TEAM_BLUE)
		{
			scolor = SABER_BLUE;
		}
	}

	if (!cg_saberContact.integer)
	{
		//if we don't have saber contact enabled, just add the blade and don't care what it's touching
		goto CheckTrail;
	}

	if (!dont_draw)
	{
		int i = 0;
		if (cg_saberModelTraceEffect.integer)
		{
			CG_G2SaberEffects(org, end, cent);
		}
		else if (cg_saberClientVisualCompensation.integer)
		{
			CG_Trace(&trace, org, NULL, NULL, end, ENTITYNUM_NONE, MASK_SOLID);

			if (trace.fraction != 1)
			{
				//nudge the endpos a very small amount from the beginning to the end, so the comp trace hits at the end.
				//I'm only bothering with this because I want to do a backwards trace too in the comp trace, so if the
				//blade is sticking through a player or something the standard trace doesn't it, it will make sparks
				//on each side.
				vec3_t se_dif = { 0 };

				VectorSubtract(trace.endpos, org, se_dif);
				VectorNormalize(se_dif);
				trace.endpos[0] += se_dif[0] * 0.1f;
				trace.endpos[1] += se_dif[1] * 0.1f;
				trace.endpos[2] += se_dif[2] * 0.1f;
			}

			if (client->saber[saberNum].blade[bladeNum].storageTime < cg.time)
			{
				//debounce it in case our framerate is absurdly high. Using storageTime since it's not used for anything else in the client.
				CG_SaberCompWork(org, trace.endpos, cent, saberNum, bladeNum);

				client->saber[saberNum].blade[bladeNum].storageTime = cg.time + 5;
			}
		}

		for (i = 0; i < 1; i++)
			//was 2 because it would go through architecture and leave saber trails on either side of the brush - but still looks bad if we hit a corner, blade is still 8 longer than hit
		{
			if (i)
			{
				//tracing from end to base
				CG_Trace(&trace, end, NULL, NULL, org, ENTITYNUM_NONE, MASK_SOLID);
			}
			else
			{
				//tracing from base to end
				CG_Trace(&trace, org, NULL, NULL, end, ENTITYNUM_NONE, MASK_SOLID);
			}

			if (trace.fraction < 1.0f)
			{
				vec3_t v = { 0 };
				vec3_t tr_dir = { 0 };
				int doit = 1; //consider NonX

				VectorCopy(trace.plane.normal, tr_dir);
				if (!tr_dir[0] && !tr_dir[1] && !tr_dir[2])
				{
					tr_dir[1] = 1;
				}

				if (cg.snap->ps.duelInProgress)
				{ // this client is dueling
					if (cent->currentState.number >= 0 && cent->currentState.number < MAX_CLIENTS && cent->currentState.number != cg.snap->ps.clientNum && cent->currentState.number != cg.snap->ps.duelIndex)
					{	// sound originated from a client, but not one of the duelers
						doit = 0;
					}
					else if (cent->currentState.number >= MAX_CLIENTS && cent->currentState.otherEntityNum != ENTITYNUM_NONE &&
						cent->currentState.otherEntityNum != cg.snap->ps.clientNum &&
						cent->currentState.otherEntityNum != cg.snap->ps.duelIndex)
					{  // sound generated by an temp entity in a snap, the otherEntityNum should be the orinating
					// client number (by hack!). If otherEntityNum is ENTITYNUM_NONE, then it is one of the many sounds
					// I don't bother filtering, so play it. Otherwise, if not from the duelers, supress it
						doit = 0;
					}
				}
				if (doit)
				{
					if (client->saber[saberNum].saberFlags2 & SFL2_NO_WALL_MARKS)
					{
						//don't actually draw the marks/impact effects
					}
					else
					{
						if (!(trace.surfaceFlags & SURF_NOIMPACT)) // never spark on sky
						{
							// as SP: only on world / brush models, and 1 in numBlades per frame,
							// instead of every rendered frame on anything
							if ((trace.entityNum == ENTITYNUM_WORLD
								|| (trace.entityNum < ENTITYNUM_WORLD && cg_entities[trace.entityNum].currentState.solid == SOLID_BMODEL))
								&& Q_irand(1, client->saber[saberNum].numBlades) == 1)
							{
								trap->FX_PlayEffectID(cgs.effects.mSparks, trace.endpos, tr_dir, -1, -1, qfalse);
							}
						}
						else
						{
							if (trace.contents & (CONTENTS_WATER | CONTENTS_SLIME))
							{
								if (Q_irand(1, client->saber[saberNum].numBlades) == 1)
								{
									trap->FX_PlayEffectID(cgs.effects.mboil, trace.endpos, tr_dir, -1, -1, qfalse);
								}
							}
						}
					}
				}

				//Stop saber? (it wouldn't look right if it was stuck through a thin wall and unable to hurt players on the other side)
				VectorSubtract(org, trace.endpos, v);
				saber_len = VectorLength(v);

				VectorCopy(trace.endpos, end);

				if (client->saber[saberNum].saberFlags2 & SFL2_NO_WALL_MARKS)
				{
					//don't actually draw the marks
				}
				else
				{
					//draw marks if we hit a wall
					// All I need is a bool to mark whether I have a previous point to work with.
					//....come up with something better..
					if (client->saber[saberNum].blade[bladeNum].trail.haveOldPos[i])
					{
						if (trace.entityNum == ENTITYNUM_WORLD || cg_entities[trace.entityNum].currentState.eType ==
							ET_TERRAIN || cg_entities[trace.entityNum].currentState.eFlags & EF_PERMANENT)
						{
							//only put marks on architecture
							// Let's do some cool burn/glowing mark bits!!!
							CG_CreateSaberMarks(client->saber[saberNum].blade[bladeNum].trail.oldPos[i], trace.endpos,
								trace.plane.normal);

							//make a sound
							CG_SaberWallSound(cent, trace.endpos);
						}
					}
					else
					{
						// if we impact next frame, we'll mark a slash mark
						client->saber[saberNum].blade[bladeNum].trail.haveOldPos[i] = qtrue;
					}
				}

				// stash point so we can connect-the-dots later
				VectorCopy(trace.endpos, client->saber[saberNum].blade[bladeNum].trail.oldPos[i]);
				VectorCopy(trace.plane.normal, client->saber[saberNum].blade[bladeNum].trail.oldNormal[i]);
			}
			else
			{// we aren't impacting, so turn off our mark tracking mechanism
				client->saber[saberNum].blade[bladeNum].trail.haveOldPos[i] = qfalse;
			}
		}
	}
CheckTrail:

	// Set before any goto JustDoIt: the blade code after JustDoIt reads saber_trail->inAction.
	saber_trail = &client->saber[saberNum].blade[bladeNum].trail;

	if (!dont_draw)
	{
		// rain fizzing on the blade (saber_len is cut short by the wall trace above)
		CG_SaberRainFizz(cent, saberNum, bladeNum, org, axis[0], saber_len);
	}

	if (!cg_saberTrail.integer)
	{
		//don't do the trail in this case
		goto JustDoIt;
	}

	if (!WP_SaberBladeUseSecondBladeStyle(&client->saber[saberNum], bladeNum) &&
		client->saber[saberNum].trailStyle > 1 ||
		WP_SaberBladeUseSecondBladeStyle(&client->saber[saberNum], bladeNum) &&
		client->saber[saberNum].trailStyle2 > 1)
	{
		//don't actually draw the trail at all
		goto JustDoIt;
	}

	if (cg_SFXSabers.integer == 0)
	{
		int trail_dur = 0;
		// Use Raven's superior sabers.
		saber_trail->duration = saberMoveData[cent->currentState.saberMove].trailLength;

		if (cent->currentState.userInt3 & 1 << FLAG_ATTACKFAKE)
		{//fake attacking players have longer saber trails since they're moving faster than they should be.
			saber_trail->duration *= 2.0f;
		}

		if (cent->currentState.userInt3 & 1 << FLAG_FATIGUED)
		{//fatigued players have shorter saber trails since they're moving slower than they should be.
			saber_trail->duration *= 0.5f;
		}

		trail_dur = saber_trail->duration / 5.0f;

		if (!trail_dur)
		{
			//hmm.. ok, default
			if (PM_SuperBreakWinAnim(cent->currentState.torsoAnim)
				|| PM_InKataAnim(cent->currentState.torsoAnim))
			{
				trail_dur = 150.0f;
			}
			else if (G_DrawSaberTrailForAnimation(cent->currentState.torsoAnim))
			{// Certain saber animations get a longer trail.
				trail_dur = 200.0f;
			}
			else
			{
				trail_dur = SABER_TRAIL_TIME;
			}
		}

		// if we happen to be timescaled or running in a high framerate situation, we don't want to flood
		//	the system with very small trail slices...but perhaps doing it by distance would yield better results?
		if (cg.time > saber_trail->lastTime + 2 || cg_saberTrail.integer == 2) // 2ms
		{
			if (!dont_draw)
			{
				if (client->saber[saberNum].type == SABER_SITH_SWORD
					|| (PM_SuperBreakWinAnim(cent->currentState.torsoAnim)
						|| G_DrawSaberTrailForAnimation(cent->currentState.torsoAnim)
						|| PM_InKataAnim(cent->currentState.torsoAnim)
						|| saberMoveData[cent->currentState.saberMove].trailLength > 0
						|| cent->currentState.powerups & 1 << PW_SPEED && cg_speedTrail.integer
						|| cent->currentState.saberInFlight && saberNum == 0)
					&& cg.time < saber_trail->lastTime + 2000)
					// if we have a stale segment, don't draw until we have a fresh one
				{
#if 0
					if (cg_saberTrail.integer == 2 && cg_shadows.integer != 2 && cgs.glconfig.stencilBits >= 4)
					{
						polyVert_t	verts[4];

						VectorCopy(org_, verts[0].xyz);
						VectorMA(end, 3.0f, axis_[0], verts[1].xyz);
						VectorCopy(saberTrail->tip, verts[2].xyz);
						VectorCopy(saberTrail->base, verts[3].xyz);

						//tc doesn't even matter since we're just gonna stencil an outline, but whatever.
						verts[0].st[0] = 0;
						verts[0].st[1] = 0;
						verts[0].modulate[0] = 255;
						verts[0].modulate[1] = 255;
						verts[0].modulate[2] = 255;
						verts[0].modulate[3] = 255;

						verts[1].st[0] = 0;
						verts[1].st[1] = 1;
						verts[1].modulate[0] = 255;
						verts[1].modulate[1] = 255;
						verts[1].modulate[2] = 255;
						verts[1].modulate[3] = 255;

						verts[2].st[0] = 1;
						verts[2].st[1] = 1;
						verts[2].modulate[0] = 255;
						verts[2].modulate[1] = 255;
						verts[2].modulate[2] = 255;
						verts[2].modulate[3] = 255;

						verts[3].st[0] = 1;
						verts[3].st[1] = 0;
						verts[3].modulate[0] = 255;
						verts[3].modulate[1] = 255;
						verts[3].modulate[2] = 255;
						verts[3].modulate[3] = 255;

						//don't capture postrender objects (now we'll postrender the saber so it doesn't get in the capture)
						trap_R_SetRefractProp(1.0f, 0.0f, qtrue, qtrue);

						//shader 2 is always the crazy refractive shader.
						trap_R_AddPolyToScene(2, 4, verts);
					}
					else
#endif
					{
						float diff = 0.0f;
						switch (scolor)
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
						case SABER_RGB:
						{
							int cnum = cent->currentState.clientNum;
							if (cnum < MAX_CLIENTS)
							{
								clientInfo_t* ci = &cgs.clientinfo[cnum];

								if (saberNum == 0)
									VectorCopy(ci->rgb1, rgb1);
								else
									VectorCopy(ci->rgb2, rgb1);
							}
							else
								VectorSet(rgb1, 0.0f, 64.0f, 255.0f);
						}
						break;
						case SABER_PIMP:
						{
							int cnum = cent->currentState.clientNum;
							if (cnum < MAX_CLIENTS)
							{
								clientInfo_t* ci = &cgs.clientinfo[cnum];
								RGB_AdjustPimpSaberColor(ci, rgb1, saberNum);
							}
							else
								VectorSet(rgb1, 0.0f, 64.0f, 255.0f);
						}
						break;
						case SABER_SCRIPTED:
						{
							int cnum = cent->currentState.clientNum;
							if (cnum < MAX_CLIENTS)
							{
								clientInfo_t* ci = &cgs.clientinfo[cnum];
								rgb_adjust_scipted_saber_color(ci, rgb1, saberNum);
							}
							else
								VectorSet(rgb1, 0.0f, 64.0f, 255.0f);
						}
						break;
						case SABER_BLACK:
							VectorSet(rgb1, 1.0f, 1.0f, 1.0f);
							break;
						case SABER_WHITE:
							VectorSet(rgb1, 1.0f, 1.0f, 1.0f);
							break;
						default:
							VectorSet(rgb1, 0.0f, 64.0f, 255.0f);
							break;
						}

						//Here we will use the happy process of filling a struct in with arguments and passing it to a trap function
						//so that we can take the struct and fill in an actual CTrail type using the data within it once we get it
						//into the effects area

						// Go from new muzzle to new end...then to old end...back down to old muzzle...finally
						//	connect back to the new muzzle...this is our trail quad
						VectorCopy(org, fx.mVerts[0].origin);
						VectorMA(end, 3.0f, axis[0], fx.mVerts[1].origin);

						VectorCopy(saber_trail->tip, fx.mVerts[2].origin);
						VectorCopy(saber_trail->base, fx.mVerts[3].origin);

						diff = cg.time - saber_trail->lastTime;

						if (diff <= 10000)
						{
							//don't draw it if the last time is way out of date
							float old_alpha = 1.0f - diff / trail_dur;

							if (cg_saberTrail.integer == 2 && cg_shadows.integer != 2 && cgs.glconfig.stencilBits >= 4)
							{
								//does other stuff below
							}
							else
							{
								if (client->saber[saberNum].type == SABER_SITH_SWORD ||
									!WP_SaberBladeUseSecondBladeStyle(&client->saber[saberNum], bladeNum) &&
									client->saber[saberNum].trailStyle == 1 ||
									WP_SaberBladeUseSecondBladeStyle(&client->saber[saberNum], bladeNum) &&
									client->saber[saberNum].trailStyle2 == 1)
								{
									//motion trail
									fx.mShader = cgs.media.swordTrailShader;
									VectorSet(rgb1, 32.0f, 32.0f, 32.0f); // make the sith sword trail pretty faint
									// as SP: sword trails last trailLength / 2 (not 2x the /5 value)
									if (saber_trail->duration)
									{
										trail_dur = saber_trail->duration / 2;
									}
									else
									{
										trail_dur *= 2;
									}
								}
								else if (client->saber[saberNum].type == SABER_UNSTABLE ||
									client->saber[saberNum].type == SABER_SINGLE_KYLO_REN ||
									client->saber[saberNum].type == SABER_STAFF_UNSTABLE
									|| client->saber[saberNum].type == SABER_STAFF_ELECTROSTAFF)
								{
									fx.mShader = cgs.media.unstableBlurShader;
									// SP lifetime: no extra halving here (it made MP trails half as long as SP)
								}
								else if (client->saber[saberNum].blade[bladeNum].color == SABER_BLACK)
								{
									fx.mShader = cgs.media.blackSaberTrail;
									// SP lifetime: no extra halving here (it made MP trails half as long as SP)
								}
								else
								{
									fx.mShader = cgs.media.saberBlurShader;
									// SP lifetime: no extra halving here (it made MP trails half as long as SP)
								}
								fx.mKillTime = trail_dur;
								fx.mSetFlags = FX_USE_ALPHA;
							}

							// New muzzle
							VectorCopy(rgb1, fx.mVerts[0].rgb);
							fx.mVerts[0].alpha = 255.0f;

							fx.mVerts[0].ST[0] = 0.0f;
							fx.mVerts[0].ST[1] = 0.99f;
							fx.mVerts[0].destST[0] = 0.99f;
							fx.mVerts[0].destST[1] = 0.99f;

							// new tip
							VectorCopy(rgb1, fx.mVerts[1].rgb);
							fx.mVerts[1].alpha = 255.0f;

							fx.mVerts[1].ST[0] = 0.0f;
							fx.mVerts[1].ST[1] = 0.0f;
							fx.mVerts[1].destST[0] = 0.99f;
							fx.mVerts[1].destST[1] = 0.0f;

							// old tip
							VectorCopy(rgb1, fx.mVerts[2].rgb);
							fx.mVerts[2].alpha = 255.0f;

							fx.mVerts[2].ST[0] = 0.99f - old_alpha;
							// NOTE: this just happens to contain the value I want
							fx.mVerts[2].ST[1] = 0.0f;
							fx.mVerts[2].destST[0] = 0.99f + fx.mVerts[2].ST[0];
							fx.mVerts[2].destST[1] = 0.0f;

							// old muzzle
							VectorCopy(rgb1, fx.mVerts[3].rgb);
							fx.mVerts[3].alpha = 255.0f;

							fx.mVerts[3].ST[0] = 0.99f - old_alpha;
							// NOTE: this just happens to contain the value I want
							fx.mVerts[3].ST[1] = 0.99f;
							fx.mVerts[3].destST[0] = 0.99f + fx.mVerts[2].ST[0];
							fx.mVerts[3].destST[1] = 0.99f;

							if (cg_saberTrail.integer == 2 && cg_shadows.integer != 2 && cgs.glconfig.stencilBits >= 4)
							{
								trap->R_SetRefractionProperties(1.0f, 0.0f, qtrue, qtrue);
								//don't need to do this every frame.. but..

								if (PM_SaberInAttack(cent->currentState.saberMove)
									|| PM_SuperBreakWinAnim(cent->currentState.torsoAnim)
									|| PM_InKataAnim(cent->currentState.torsoAnim)
									|| G_DrawSaberTrailForAnimation(cent->currentState.torsoAnim))
								{//in attack, strong trail
									fx.mKillTime = 300;
								}
								else
								{
									//faded trail
									fx.mKillTime = 40;
								}
								fx.mShader = 2; //2 is always refractive shader
								fx.mSetFlags = FX_USE_ALPHA;
							}

							trap->FX_AddPrimitive(&fx);
						}
					}
				}
			}

			// we must always do this, even if we aren't active..otherwise we won't know where to pick up from
			VectorCopy(org, saber_trail->base);
			VectorMA(end, 3.0f, axis[0], saber_trail->tip);
			saber_trail->lastTime = cg.time;
		}
		if (client->saber[saberNum].type == SABER_SITH_SWORD)
		{
			// don't need to do nuthin else
			return;
		}
	}
	else
	{
		// Use the supremely hacky SFX Sabers.
		saber_trail->duration = 0;

		if (!saber_trail->base || !saber_trail->tip || !saber_trail->dualbase || !saber_trail->dualtip || !saber_trail->lastTime || !saber_trail->inAction)
		{
			VectorCopy(org, saber_trail->base);
			VectorMA(end, -1.5f, axis[0], saber_trail->tip);
			VectorCopy(saber_trail->base, saber_trail->dualbase);
			VectorCopy(saber_trail->tip, saber_trail->dualtip);
			saber_trail->lastTime = cg.time;
			saber_trail->inAction = cg.time;
			return;
		}
		if (cg.time > saber_trail->lastTime)
		{
			float dirlen0 = 0.0f, dirlen1 = 0.0f, dirlen2 = 0.0f, lagscale = 0.0f;
			vec3_t dir0 = { 0 }, dir1 = { 0 }, dir2 = { 0 };

			VectorCopy(saber_trail->base, saber_trail->dualbase);
			VectorCopy(saber_trail->tip, saber_trail->dualtip);

			VectorCopy(org, saber_trail->base);

			VectorMA(end, -1.5f, axis[0], saber_trail->tip);

			VectorSubtract(saber_trail->dualtip, saber_trail->tip, dir0);
			VectorSubtract(saber_trail->dualbase, saber_trail->base, dir1);
			VectorSubtract(saber_trail->dualtip, saber_trail->dualbase, dir2);

			dirlen0 = VectorLength(dir0);
			dirlen1 = VectorLength(dir1);
			dirlen2 = VectorLength(dir2);

			if (saberMoveData[cent->currentState.saberMove].trailLength == 0)
			{
				dirlen0 *= 0.5f;
				dirlen1 *= 0.3f;
			}
			else
			{
				dirlen0 *= 1.0f;
				dirlen1 *= 0.5f;
			}

			lagscale = cg.time - saber_trail->lastTime;
			lagscale = 1 - lagscale * 3 / 200;

			if (lagscale < 0.1)
				lagscale = 0.1;

			VectorNormalize(dir0);
			VectorNormalize(dir1);

			VectorMA(saber_trail->tip, dirlen0 * lagscale, dir0, saber_trail->dualtip);
			VectorMA(saber_trail->base, dirlen1 * lagscale, dir1, saber_trail->dualbase);
			VectorSubtract(saber_trail->dualtip, saber_trail->dualbase, dir1);
			VectorNormalize(dir1);

			VectorMA(saber_trail->dualbase, dirlen2, dir1, saber_trail->dualtip);

			saber_trail->lastTime = cg.time;
		}

		if (!dont_draw)
		{
			// SFX motion-trail colours as SP (softer than the classic trail table)
			switch (scolor)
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
			case SABER_BLUE:
				VectorSet(rgb1, 0.0f, 0.0f, 255.0f);
				break;
			case SABER_PURPLE:
				VectorSet(rgb1, 196.0f, 0.0f, 196.0f);
				break;
			case SABER_LIME:
				VectorSet(rgb1, 100.0f, 240.0f, 100.0f);
				break;
			case SABER_RGB:
			{
				int cnum = cent->currentState.clientNum;
				if (cnum < MAX_CLIENTS)
				{
					clientInfo_t* ci = &cgs.clientinfo[cnum];

					if (saberNum == 0)
						VectorCopy(ci->rgb1, rgb1);
					else
						VectorCopy(ci->rgb2, rgb1);
				}
				else
					VectorSet(rgb1, 0.0f, 64.0f, 255.0f);
			}
			break;
			case SABER_PIMP:
			{
				int cnum = cent->currentState.clientNum;
				if (cnum < MAX_CLIENTS)
				{
					clientInfo_t* ci = &cgs.clientinfo[cnum];
					RGB_AdjustPimpSaberColor(ci, rgb1, saberNum);
				}
				else
					VectorSet(rgb1, 0.0f, 64.0f, 255.0f);
			}
			break;
			case SABER_SCRIPTED:
			{
				int cnum = cent->currentState.clientNum;
				if (cnum < MAX_CLIENTS)
				{
					clientInfo_t* ci = &cgs.clientinfo[cnum];
					rgb_adjust_scipted_saber_color(ci, rgb1, saberNum);
				}
				else
					VectorSet(rgb1, 0.0f, 64.0f, 255.0f);
			}
			break;
			case SABER_BLACK:
				VectorSet(rgb1, 255.0f, 255.0f, 255.0f); // as SP (1,1,1 made the black blade trail invisible)
				break;
			case SABER_WHITE:
				VectorSet(rgb1, 1.0f, 1.0f, 1.0f);
				break;
			default:
				VectorSet(rgb1, 0.0f, 64.0f, 255.0f);
				break;
			}

			VectorCopy(saber_trail->base, fx.mVerts[0].origin);
			VectorCopy(saber_trail->tip, fx.mVerts[1].origin);
			VectorCopy(saber_trail->dualtip, fx.mVerts[2].origin);
			VectorCopy(saber_trail->dualbase, fx.mVerts[3].origin);
		}
	}

JustDoIt:

	if (dont_draw)
	{
		return;
	}

	if (client->saber[saberNum].saberFlags2 & SFL2_NO_BLADE || client->saber[saberNum].type == SABER_SITH_SWORD)
	{
		//don't actually draw the blade at all
		if (client->saber[saberNum].numBlades < 3
			&& !(client->saber[saberNum].saberFlags2 & SFL2_NO_DLIGHT))
		{
			//hmm, but still add the dlight
			CG_DoSaberLight(&client->saber[saberNum], cent->currentState.clientNum, saberNum);
		}
		return;
	}

	if (cg_SFXSabers.integer == 0)
	{
		// Draw the Raven blade.
		if (cent->currentState.botclass == BCLASS_UNSTABLESABER ||
			client->saber[saberNum].type == SABER_UNSTABLE ||
			client->saber[saberNum].type == SABER_SINGLE_KYLO_REN ||
			client->saber[saberNum].type == SABER_STAFF_UNSTABLE ||
			client->saber[saberNum].type == SABER_STAFF_ELECTROSTAFF)
		{
			CG_DoSaberUnstable(org, axis[0], saber_len, client->saber[saberNum].blade[bladeNum].lengthMax,
				client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
				client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
					SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
		}
		else if (cent->currentState.powerups & 1 << PW_CLOAKED)
		{
			CG_DoCloakedSaber(org, axis[0], saber_len, client->saber[saberNum].blade[bladeNum].lengthMax,
				client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
				client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
					SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
		}
		else
		{
			CG_DoSaber(org, axis[0], saber_len, client->saber[saberNum].blade[bladeNum].lengthMax,
				client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
				client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
					SFL2_NO_DLIGHT),
				cent->currentState.clientNum, saberNum);
		}
	}
	else
	{
		switch (cg_SFXSabers.integer)
		{
		case 1:
			if (cent->currentState.botclass == BCLASS_UNSTABLESABER ||
				client->saber[saberNum].type == SABER_UNSTABLE ||
				client->saber[saberNum].type == SABER_SINGLE_KYLO_REN ||
				client->saber[saberNum].type == SABER_STAFF_UNSTABLE ||
				client->saber[saberNum].type == SABER_STAFF_ELECTROSTAFF)
			{
				CG_DoTFASaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_THIN || client->saber[saberNum].type == SABER_STAFF_THIN)
			{
				CG_DoEp3Saber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_SFX || client->saber[saberNum].type == SABER_STAFF_SFX)
			{
				CG_DoSFXSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_CUSTOMSFX)
			{
				CG_DoCustomSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (cent->currentState.powerups & 1 << PW_CLOAKED)
			{
				CG_DoCloakedSaber(org, axis[0], saber_len, client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_DUAL_GRIE || client->saber[saberNum].type == SABER_DUAL_GRIE4)
			{
				CG_DoBattlefrontSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin,
					fx.mVerts[3].origin, client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else
			{
				CG_DoBattlefrontSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin,
					fx.mVerts[3].origin, client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			break;
		case 2:
			if (cent->currentState.botclass == BCLASS_UNSTABLESABER || client->saber[saberNum].type == SABER_UNSTABLE
				||
				client->saber[saberNum].type == SABER_STAFF_UNSTABLE || client->saber[saberNum].type ==
				SABER_STAFF_ELECTROSTAFF || client->saber[saberNum].type == SABER_SINGLE_KYLO_REN)
			{
				CG_DoTFASaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_THIN || client->saber[saberNum].type == SABER_STAFF_THIN)
			{
				CG_DoEp3Saber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_SFX || client->saber[saberNum].type == SABER_STAFF_SFX)
			{
				CG_DoSFXSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_CUSTOMSFX)
			{
				CG_DoCustomSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (cent->currentState.powerups & 1 << PW_CLOAKED)
			{
				CG_DoCloakedSaber(org, axis[0], saber_len, client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_DUAL_GRIE || client->saber[saberNum].type == SABER_DUAL_GRIE4)
			{
				CG_DoBattlefrontSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin,
					fx.mVerts[3].origin, client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else
			{
				CG_DoSFXSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			break;
		case 3:
			if (cent->currentState.botclass == BCLASS_UNSTABLESABER || client->saber[saberNum].type == SABER_UNSTABLE
				||
				client->saber[saberNum].type == SABER_STAFF_UNSTABLE || client->saber[saberNum].type ==
				SABER_STAFF_ELECTROSTAFF || client->saber[saberNum].type == SABER_SINGLE_KYLO_REN)
			{
				CG_DoTFASaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_THIN || client->saber[saberNum].type == SABER_STAFF_THIN)
			{
				CG_DoEp3Saber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_SFX || client->saber[saberNum].type == SABER_STAFF_SFX)
			{
				CG_DoSFXSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_CUSTOMSFX)
			{
				CG_DoCustomSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (cent->currentState.powerups & 1 << PW_CLOAKED)
			{
				CG_DoCloakedSaber(org, axis[0], saber_len, client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_DUAL_GRIE || client->saber[saberNum].type == SABER_DUAL_GRIE4)
			{
				CG_DoBattlefrontSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin,
					fx.mVerts[3].origin, client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else
			{
				CG_DoEp1Saber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			break;
		case 4:
			if (cent->currentState.botclass == BCLASS_UNSTABLESABER || client->saber[saberNum].type == SABER_UNSTABLE
				||
				client->saber[saberNum].type == SABER_STAFF_UNSTABLE || client->saber[saberNum].type ==
				SABER_STAFF_ELECTROSTAFF || client->saber[saberNum].type == SABER_SINGLE_KYLO_REN)
			{
				CG_DoTFASaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_THIN || client->saber[saberNum].type == SABER_STAFF_THIN)
			{
				CG_DoEp3Saber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_SFX || client->saber[saberNum].type == SABER_STAFF_SFX)
			{
				CG_DoSFXSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_CUSTOMSFX)
			{
				CG_DoCustomSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (cent->currentState.powerups & 1 << PW_CLOAKED)
			{
				CG_DoCloakedSaber(org, axis[0], saber_len, client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_DUAL_GRIE || client->saber[saberNum].type == SABER_DUAL_GRIE4)
			{
				CG_DoBattlefrontSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin,
					fx.mVerts[3].origin, client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else
			{
				CG_DoEp2Saber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			break;
		case 5:
			if (cent->currentState.botclass == BCLASS_UNSTABLESABER || client->saber[saberNum].type == SABER_UNSTABLE
				||
				client->saber[saberNum].type == SABER_STAFF_UNSTABLE || client->saber[saberNum].type ==
				SABER_STAFF_ELECTROSTAFF || client->saber[saberNum].type == SABER_SINGLE_KYLO_REN)
			{
				CG_DoTFASaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_THIN || client->saber[saberNum].type == SABER_STAFF_THIN)
			{
				CG_DoEp3Saber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_SFX || client->saber[saberNum].type == SABER_STAFF_SFX)
			{
				CG_DoSFXSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_CUSTOMSFX)
			{
				CG_DoCustomSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (cent->currentState.powerups & 1 << PW_CLOAKED)
			{
				CG_DoCloakedSaber(org, axis[0], saber_len, client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_DUAL_GRIE || client->saber[saberNum].type == SABER_DUAL_GRIE4)
			{
				CG_DoBattlefrontSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin,
					fx.mVerts[3].origin, client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else
			{
				CG_DoEp3Saber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			break;
		case 6:
			if (cent->currentState.botclass == BCLASS_UNSTABLESABER || client->saber[saberNum].type == SABER_UNSTABLE
				||
				client->saber[saberNum].type == SABER_STAFF_UNSTABLE || client->saber[saberNum].type ==
				SABER_STAFF_ELECTROSTAFF || client->saber[saberNum].type == SABER_SINGLE_KYLO_REN)
			{
				CG_DoTFASaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_THIN || client->saber[saberNum].type == SABER_STAFF_THIN)
			{
				CG_DoEp3Saber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_SFX || client->saber[saberNum].type == SABER_STAFF_SFX)
			{
				CG_DoSFXSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_CUSTOMSFX)
			{
				CG_DoCustomSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (cent->currentState.powerups & 1 << PW_CLOAKED)
			{
				CG_DoCloakedSaber(org, axis[0], saber_len, client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_DUAL_GRIE || client->saber[saberNum].type == SABER_DUAL_GRIE4)
			{
				CG_DoBattlefrontSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin,
					fx.mVerts[3].origin, client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else
			{
				CG_DoOTSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			break;
		case 7:
			if (cent->currentState.botclass == BCLASS_UNSTABLESABER || client->saber[saberNum].type == SABER_UNSTABLE
				||
				client->saber[saberNum].type == SABER_STAFF_UNSTABLE || client->saber[saberNum].type ==
				SABER_STAFF_ELECTROSTAFF || client->saber[saberNum].type == SABER_SINGLE_KYLO_REN)
			{
				CG_DoTFASaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_THIN || client->saber[saberNum].type == SABER_STAFF_THIN)
			{
				CG_DoEp3Saber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_SFX || client->saber[saberNum].type == SABER_STAFF_SFX)
			{
				CG_DoSFXSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_CUSTOMSFX)
			{
				CG_DoCustomSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (cent->currentState.powerups & 1 << PW_CLOAKED)
			{
				CG_DoCloakedSaber(org, axis[0], saber_len, client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_DUAL_GRIE || client->saber[saberNum].type == SABER_DUAL_GRIE4)
			{
				CG_DoBattlefrontSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin,
					fx.mVerts[3].origin, client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else
			{
				CG_DoTFASaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			break;
		case 8:
			if (cent->currentState.botclass == BCLASS_UNSTABLESABER || client->saber[saberNum].type == SABER_UNSTABLE
				||
				client->saber[saberNum].type == SABER_STAFF_UNSTABLE || client->saber[saberNum].type ==
				SABER_STAFF_ELECTROSTAFF || client->saber[saberNum].type == SABER_SINGLE_KYLO_REN)
			{
				CG_DoTFASaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_THIN || client->saber[saberNum].type == SABER_STAFF_THIN)
			{
				CG_DoEp3Saber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_SFX || client->saber[saberNum].type == SABER_STAFF_SFX)
			{
				CG_DoSFXSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_CUSTOMSFX)
			{
				CG_DoCustomSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (cent->currentState.powerups & 1 << PW_CLOAKED)
			{
				CG_DoCloakedSaber(org, axis[0], saber_len, client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else if (client->saber[saberNum].type == SABER_DUAL_GRIE || client->saber[saberNum].type == SABER_DUAL_GRIE4)
			{
				CG_DoBattlefrontSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin,
					fx.mVerts[3].origin, client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			else
			{
				CG_DoCustomSaber(fx.mVerts[0].origin, fx.mVerts[1].origin, fx.mVerts[2].origin, fx.mVerts[3].origin,
					client->saber[saberNum].blade[bladeNum].lengthMax,
					client->saber[saberNum].blade[bladeNum].radius, scolor, renderfx,
					client->saber[saberNum].numBlades < 3 && !(client->saber[saberNum].saberFlags2 &
						SFL2_NO_DLIGHT), cent->currentState.clientNum, saberNum);
			}
			break;
		default:;
		}

		if (cg.time > saber_trail->inAction)
		{
			vec3_t draw_dir = { 0 };
			float draw_len = 0.0f;
			saber_trail->inAction = cg.time;

			//Just tweaking this a little, cuz it looks funny when you turn around slowly
			VectorSubtract(fx.mVerts[2].origin, fx.mVerts[1].origin, draw_dir);
			draw_len = VectorNormalize(draw_dir);

			if (draw_len > 2)
			{
				if (client->saber[saberNum].type == SABER_SITH_SWORD || client->saber[saberNum].trailStyle == 1)
				{
					fx.mShader = cgs.media.swordTrailShader;
					VectorSet(rgb1, 32.0f, 32.0f, 32.0f); // make the sith sword trail pretty faint
				}
				else
				{
					fx.mShader = cgs.media.sfxSaberTrailShader;
				}
				fx.mKillTime = 0;
				fx.mSetFlags = FX_USE_ALPHA;

				// New muzzle
				VectorCopy(rgb1, fx.mVerts[0].rgb);
				fx.mVerts[0].alpha = 255.0f;

				fx.mVerts[0].ST[0] = 0.0f;
				fx.mVerts[0].ST[1] = 4.0f;
				fx.mVerts[0].destST[0] = 4.0f;
				fx.mVerts[0].destST[1] = 4.0f;

				// new tip
				VectorCopy(rgb1, fx.mVerts[1].rgb);
				fx.mVerts[1].alpha = 255.0f;

				fx.mVerts[1].ST[0] = 0.0f;
				fx.mVerts[1].ST[1] = 0.0f;
				fx.mVerts[1].destST[0] = 4.0f;
				fx.mVerts[1].destST[1] = 0.0f;

				// old tip
				VectorCopy(rgb1, fx.mVerts[2].rgb);
				fx.mVerts[2].alpha = 255.0f;

				fx.mVerts[2].ST[0] = 4.0f;
				fx.mVerts[2].ST[1] = 0.0f;
				fx.mVerts[2].destST[0] = 4.0f;
				fx.mVerts[2].destST[1] = 0.0f;

				// old muzzle
				VectorCopy(rgb1, fx.mVerts[3].rgb);
				fx.mVerts[3].alpha = 255.0f;

				fx.mVerts[3].ST[0] = 4.0f;
				fx.mVerts[3].ST[1] = 4.0f;
				fx.mVerts[3].destST[0] = 4.0f;
				fx.mVerts[3].destST[1] = 4.0f;

				trap->FX_AddPrimitive(&fx);
			}
		}
	}
}

int CG_IsMindTricked(const int trick_index1, const int trick_index2, const int trick_index3, const int trick_index4,
	const int client)
{
	int check_in = 0;
	int sub = 0;

	if (cg_entities[client].currentState.forcePowersActive & 1 << FP_SEE)
	{
		return 0;
	}

	if (client > 47)
	{
		check_in = trick_index4;
		sub = 48;
	}
	else if (client > 31)
	{
		check_in = trick_index3;
		sub = 32;
	}
	else if (client > 15)
	{
		check_in = trick_index2;
		sub = 16;
	}
	else
	{
		check_in = trick_index1;
	}

	if (check_in & (1 << (client - sub)))
	{
		return 1;
	}

	return 0;
}

#define SPEED_TRAIL_DISTANCE 6

static void CG_DrawPlayerSphere(const centity_t* cent, vec3_t origin, const float scale, const int shader)
{
	refEntity_t ent = { 0 };
	vec3_t ang = { 0 };
	vec3_t view_dir = { 0 };

	// Don't draw the shield when the player is dead.
	if (cent->currentState.eFlags & EF_DEAD)
	{
		return;
	}

	memset(&ent, 0, sizeof ent);

	VectorCopy(origin, ent.origin);
	ent.origin[2] += 9.0;

	VectorSubtract(ent.origin, cg.refdef.vieworg, ent.axis[0]);
	const float v_len = VectorLength(ent.axis[0]);
	if (v_len <= 0.1f)
	{
		// Entity is right on vieworg.  quit.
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

	trap->R_AddRefEntityToScene(&ent);

	if (!cg.renderingThirdPerson && cent->currentState.number == cg.predictedPlayerState.clientNum)
	{
		//don't do the rest then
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

	ent.renderfx = RF_DISTORTION | RF_FORCE_ENT_ALPHA;
	if (shader == cgs.media.invulnerabilityShader)
	{
		//ok, ok, this is a little hacky. sorry!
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
	else if (shader == cgs.media.ysaliredShader)
	{
		//  added the red ysal shader
		ent.shaderRGBA[0] = 255;
		ent.shaderRGBA[1] = 20;
		ent.shaderRGBA[2] = 0;
		ent.shaderRGBA[3] = 80;
	}
	else if (shader == cgs.media.ysaliblueShader)
	{
		// added the blue ysal shader
		ent.shaderRGBA[0] = 0;
		ent.shaderRGBA[1] = 20;
		ent.shaderRGBA[2] = 255;
		ent.shaderRGBA[3] = 80;
	}
	else if (shader == cgs.media.galakShader)
	{
		ent.shaderRGBA[0] = 0;
		ent.shaderRGBA[1] = 255;
		ent.shaderRGBA[2] = 0;
		ent.shaderRGBA[3] = 100;
	}
	else
	{
		//ysal red/blue, boon
		ent.shaderRGBA[0] = 255.0f;
		ent.shaderRGBA[1] = 255.0f;
		ent.shaderRGBA[2] = 255.0f;
		ent.shaderRGBA[3] = 20;
	}

	ent.radius = 256;

	VectorMA(ent.origin, 40.0f, view_dir, ent.origin);

	ent.customShader = trap->R_RegisterShader("effects/refract_2");
	trap->R_AddRefEntityToScene(&ent);
}

static void CG_AddLightningBeam(vec3_t start, vec3_t end)
{
	vec3_t dir = { 0 }, chaos = { 0 },
		c1 = { 0 }, c2 = { 0 },
		v1 = { 0 }, v2 = { 0 };

	addbezierArgStruct_t b = { 0 };

	VectorCopy(start, b.start);
	VectorCopy(end, b.end);

	VectorSubtract(b.end, b.start, dir);
	const float len = VectorNormalize(dir);

	// Get the base control points, we'll work from there
	VectorMA(b.start, 0.3333f * len, dir, c1);
	VectorMA(b.start, 0.6666f * len, dir, c2);

	// get some chaos values that really aren't very chaotic :)
	const float s1 = sin(cg.time * 0.005f) * 2.0f + Q_flrand(-1.0f, 1.0f) * 0.2f;
	const float s2 = sin(cg.time * 0.001f);
	const float s3 = sin(cg.time * 0.011f);

	VectorSet(chaos, len * 0.01f * s1,
		len * 0.02f * s2,
		len * 0.04f * (s1 + s2 + s3));

	VectorAdd(c1, chaos, c1);
	VectorScale(chaos, 4.0f, v1);

	VectorSet(chaos, -len * 0.02f * s3,
		len * 0.01f * (s1 * s2),
		-len * 0.02f * (s1 + s2 * s3));

	VectorAdd(c2, chaos, c2);
	VectorScale(chaos, 2.0f, v2);

	VectorSet(chaos, 1.0f, 1.0f, 1.0f);

	VectorCopy(c1, b.control1);
	VectorCopy(vec3_origin, b.control1Vel);
	VectorCopy(c2, b.control2);
	VectorCopy(vec3_origin, b.control2Vel);

	b.size1 = 6.0f;
	b.size2 = 6.0f;
	b.sizeParm = 0.0f;
	b.alpha1 = 0.0f;
	b.alpha2 = 0.2f;
	b.alphaParm = 0.5f;

	b.sRGB[0] = 255;
	b.sRGB[1] = 255;
	b.sRGB[2] = 255;
	VectorCopy(b.sRGB, b.eRGB);

	b.rgbParm = 0.0f;
	b.killTime = 50;
	b.shader = trap->R_RegisterShader("gfx/misc/electric2");
	b.flags = 0x00000001;

	trap->FX_AddBezier(&b);
}

extern char* forceHolocronModels[];

qboolean CG_ThereIsAMaster(void)
{
	int i = 0;

	while (i < MAX_CLIENTS)
	{
		const centity_t* cent = &cg_entities[i];

		if (cent && cent->currentState.isJediMaster)
		{
			return qtrue;
		}

		i++;
	}

	return qfalse;
}

//Checks to see if the model string has a * appended with a custom skin name after.
//If so, it terminates the model string correctly, parses the skin name out, and returns
//the handle of the registered skin.
int CG_HandleAppendedSkin(const char* model_name)
{
	qhandle_t skinID = 0;

	//see if it has a skin name
	char* p = Q_strrchr(model_name, '*');

	if (p)
	{
		int i = 0;
		char skin_name[MAX_QPATH] = { 0 };
		//found a *, we should have a model name before it and a skin name after it.
		*p = 0; //terminate the modelName string at this point, then go ahead and parse to the next 0 for the skin.
		p++;

		while (p && *p && i < MAX_QPATH - 1)
		{
			skin_name[i] = *p;
			i++;
			p++;
		}
		skin_name[i] = 0;

		if (skin_name[0] == '/')
		{
			// "*/<folder>/model_<name>": a skin of another model folder (SET_SKIN, 2026-12-07)
			return trap->R_RegisterSkin(va("models/players%s.skin", skin_name));
		}

		if (skin_name[0])
		{
			//got it, register the skin under the model path.
			char base_folder[MAX_QPATH] = { 0 };

			strcpy(base_folder, model_name);
			p = Q_strrchr(base_folder, '/'); //go back to the first /, should be the path point

			if (p)
			{
				//got it.. terminate at the slash and register.
				char* use_skin_name = NULL;

				*p = 0;

				if (strchr(skin_name, '|'))
				{
					//three part skin
					use_skin_name = va("%s/|%s", base_folder, skin_name);
				}
				else
				{
					use_skin_name = va("%s/model_%s.skin", base_folder, skin_name);
				}

				skinID = trap->R_RegisterSkin(use_skin_name);
			}
		}
	}

	return skinID;
}

//Create a temporary ghoul2 instance and get the gla name so we can try loading animation data and sounds.
void BG_GetVehicleModelName(char* modelName, const char* vehicleName, size_t len);
const char* BG_VehicleSkinName(const char* skinList, int entNum);
void BG_GetVehicleSkinName(char* skinname, int len);

void CG_CacheG2AnimInfo(const char* modelName)
{
	void* g2 = NULL;
	char use_model[MAX_QPATH] = { 0 };
	char use_skin[MAX_QPATH] = { 0 };

	Q_strncpyz(use_model, modelName, sizeof use_model);
	Q_strncpyz(use_skin, modelName, sizeof use_skin);

	if (modelName[0] == '$')
	{
		//it's a vehicle name actually, let's precache the whole vehicle
		BG_GetVehicleModelName(use_model, use_model, sizeof use_model);
		BG_GetVehicleSkinName(use_skin, sizeof use_skin);
		if (use_skin[0])
		{
			//use a custom skin
			trap->R_RegisterSkin(va("models/players/%s/model_%s.skin", use_model, use_skin));
		}
		else
		{
			trap->R_RegisterSkin(va("models/players/%s/model_default.skin", use_model));
		}
		Q_strncpyz(use_model, va("models/players/%s/model.glm", use_model), sizeof use_model);
	}

	trap->G2API_InitGhoul2Model(&g2, use_model, 0, 0, 0, 0, 0);

	if (g2)
	{
		char GLAName[MAX_QPATH] = { 0 };
		char original_model_name[MAX_QPATH] = { 0 };

		int AnimIndex = -1;

		GLAName[0] = 0;
		trap->G2API_GetGLAName(g2, 0, GLAName);

		Q_strncpyz(original_model_name, use_model, sizeof original_model_name);

		char* slash = Q_strrchr(GLAName, '/');
		if (slash)
		{
			strcpy(slash, "/animation.cfg");

			AnimIndex = bg_parse_animation_file(GLAName, NULL, qfalse);
		}

		if (AnimIndex != -1)
		{
			slash = Q_strrchr(original_model_name, '/');
			if (slash)
			{
				slash++;
				*slash = 0;
			}

			BG_ParseAnimationEvtFile(original_model_name, AnimIndex, bgNumAnimEvents);
		}

		//Now free the temp instance
		trap->G2API_CleanGhoul2Models(&g2);
	}
}

static void CG_RegisterVehicleAssets(Vehicle_t* p_veh)
{
	/*
	if ( p_veh->m_pVehicleInfo->exhaustFX )
	{
		p_veh->m_pVehicleInfo->iExhaustFX = trap->FX_RegisterEffect( p_veh->m_pVehicleInfo->exhaustFX );
	}
	if ( p_veh->m_pVehicleInfo->trailFX )
	{
		p_veh->m_pVehicleInfo->iTrailFX = trap->FX_RegisterEffect( p_veh->m_pVehicleInfo->trailFX );
	}
	if ( p_veh->m_pVehicleInfo->impactFX )
	{
		p_veh->m_pVehicleInfo->iImpactFX = trap->FX_RegisterEffect( p_veh->m_pVehicleInfo->impactFX );
	}
	if ( p_veh->m_pVehicleInfo->explodeFX )
	{
		p_veh->m_pVehicleInfo->iExplodeFX = trap->FX_RegisterEffect( p_veh->m_pVehicleInfo->explodeFX );
	}
	if ( p_veh->m_pVehicleInfo->wakeFX )
	{
		p_veh->m_pVehicleInfo->iWakeFX = trap->FX_RegisterEffect( p_veh->m_pVehicleInfo->wakeFX );
	}

	if ( p_veh->m_pVehicleInfo->dmgFX )
	{
		p_veh->m_pVehicleInfo->iDmgFX = trap->FX_RegisterEffect( p_veh->m_pVehicleInfo->dmgFX );
	}
	if ( p_veh->m_pVehicleInfo->wpn1FX )
	{
		p_veh->m_pVehicleInfo->iWpn1FX = trap->FX_RegisterEffect( p_veh->m_pVehicleInfo->wpn1FX );
	}
	if ( p_veh->m_pVehicleInfo->wpn2FX )
	{
		p_veh->m_pVehicleInfo->iWpn2FX = trap->FX_RegisterEffect( p_veh->m_pVehicleInfo->wpn2FX );
	}
	if ( p_veh->m_pVehicleInfo->wpn1FireFX )
	{
		p_veh->m_pVehicleInfo->iWpn1FireFX = trap->FX_RegisterEffect( p_veh->m_pVehicleInfo->wpn1FireFX );
	}
	if ( p_veh->m_pVehicleInfo->wpn2FireFX )
	{
		p_veh->m_pVehicleInfo->iWpn2FireFX = trap->FX_RegisterEffect( p_veh->m_pVehicleInfo->wpn2FireFX );
	}
	*/
}

extern void CG_HandleNPCSounds(const centity_t* cent);

extern void G_CreateAnimalNPC(Vehicle_t** p_veh, const char* strAnimalType);
extern void G_CreateSpeederNPC(Vehicle_t** p_veh, const char* strType);
extern void G_CreateWalkerNPC(Vehicle_t** p_veh, const char* strAnimalType);
extern void G_CreateFighterNPC(Vehicle_t** p_veh, const char* strType);

extern playerState_t* cgSendPS[MAX_GENTITIES];

// TaystJK fix: NPC entity slots are reused, so recompute the lumbar / face bone flags for
// the model now in the slot instead of keeping the previous NPC's qtrue (wrong torso / face anims).
static void CG_UpdateNPCBoneAvailability(centity_t* cent)
{
	if (cent->currentState.eType != ET_NPC)
	{
		return;
	}

	if (cent->currentState.NPC_class == CLASS_VEHICLE)
	{
		cent->noLumbar = qtrue;
		cent->noFace = qtrue;
		return;
	}

	cent->noLumbar = qfalse;
	cent->noFace = qfalse;

	if (!cent->ghoul2)
	{
		return;
	}

	if (trap->G2API_AddBolt(cent->ghoul2, 0, "lower_lumbar") == -1)
	{
		//check now to see if we have this bone for setting anims and such
		cent->noLumbar = qtrue;
	}

	if (trap->G2API_AddBolt(cent->ghoul2, 0, "face") == -1)
	{
		//check now to see if we have this bone for setting anims and such
		cent->noFace = qtrue;
	}
}

static void CG_G2AnimEntModelLoad(centity_t* cent)
{
	const char* c_model_name = CG_ConfigString(CS_MODELS + cent->currentState.modelIndex);

	if (!cent->npcClient)
	{
		//have not init'd client yet
		return;
	}

	if (c_model_name && c_model_name[0])
	{
		char modelName[MAX_QPATH] = { 0 };
		int skinID = 0;

		strcpy(modelName, c_model_name);

		if (cent->currentState.NPC_class == CLASS_VEHICLE && modelName[0] == '$')
		{
			//vehicles pass their veh names over as model names, then we get the model name from the veh type
			//create a vehicle object clientside for this type
			const char* vehType = &modelName[1];
			const int iVehIndex = BG_VehicleGetIndex(vehType);

			switch (g_vehicleInfo[iVehIndex].type)
			{
			case VH_ANIMAL:
				// Create the animal (making sure all it's data is initialized).
				G_CreateAnimalNPC(&cent->m_pVehicle, vehType);
				break;
			case VH_SPEEDER:
				// Create the speeder (making sure all it's data is initialized).
				G_CreateSpeederNPC(&cent->m_pVehicle, vehType);
				break;
			case VH_FIGHTER:
				// Create the fighter (making sure all it's data is initialized).
				G_CreateFighterNPC(&cent->m_pVehicle, vehType);
				break;
			case VH_WALKER:
				// Create the walker (making sure all it's data is initialized).
				G_CreateWalkerNPC(&cent->m_pVehicle, vehType);
				break;

			default:
				assert(!"vehicle with an unknown type - couldn't create vehicle_t");
				break;
			}

			//set up my happy prediction hack
			cent->m_pVehicle->m_vOrientation = &cgSendPS[cent->currentState.number]->vehOrientation[0];

			cent->m_pVehicle->m_pParentEntity = (bgEntity_t*)cent;

			//attach the handles for fx cgame-side
			CG_RegisterVehicleAssets(cent->m_pVehicle);

			BG_GetVehicleModelName(modelName, modelName, sizeof modelName);
			if (cent->m_pVehicle->m_pVehicleInfo->skin &&
				cent->m_pVehicle->m_pVehicleInfo->skin[0])
			{
				//use a custom skin
				skinID = trap->R_RegisterSkin(va("models/players/%s/model_%s.skin", modelName,
					BG_VehicleSkinName(cent->m_pVehicle->m_pVehicleInfo->skin, cent->currentState.number)));
			}
			else
			{
				skinID = trap->R_RegisterSkin(va("models/players/%s/model_default.skin", modelName));
			}
			strcpy(modelName, va("models/players/%s/model.glm", modelName));

			//this sound is *only* used for vehicles now
			cgs.media.noAmmoSound = trap->S_RegisterSound("sound/weapons/noammo.wav");
		}
		else
		{
			skinID = CG_HandleAppendedSkin(modelName); //get the skin if there is one.
		}

		if (cent->ghoul2)
		{
			//clean it first!
			trap->G2API_CleanGhoul2Models(&cent->ghoul2);
		}

		trap->G2API_InitGhoul2Model(&cent->ghoul2, modelName, 0, skinID, 0, 0, 0);
		cent->npcSkinModelIndex = cent->currentState.modelIndex;

		if (cent->ghoul2)
		{
			char* slash = NULL;
			char GLAName[MAX_QPATH] = { 0 };
			char original_model_name[MAX_QPATH] = { 0 };
			char* saber = NULL;

			if (cent->currentState.NPC_class == CLASS_VEHICLE &&
				cent->m_pVehicle)
			{
				//do special vehicle stuff
				char strTemp[128] = { 0 };

				// Setup the default first bolt
				int i = 0;

				// Setup the droid unit.
				cent->m_pVehicle->m_iDroidUnitTag = trap->G2API_AddBolt(cent->ghoul2, 0, "*droidunit");

				// Setup the Exhausts.
				for (i = 0; i < MAX_VEHICLE_EXHAUSTS; i++)
				{
					Com_sprintf(strTemp, 128, "*exhaust%i", i + 1);
					cent->m_pVehicle->m_iExhaustTag[i] = trap->G2API_AddBolt(cent->ghoul2, 0, strTemp);
				}

				// Setup the Muzzles.
				for (i = 0; i < MAX_VEHICLE_MUZZLES; i++)
				{
					Com_sprintf(strTemp, 128, "*muzzle%i", i + 1);
					cent->m_pVehicle->m_iMuzzleTag[i] = trap->G2API_AddBolt(cent->ghoul2, 0, strTemp);
					if (cent->m_pVehicle->m_iMuzzleTag[i] == -1)
					{
						//ergh, try *flash?
						Com_sprintf(strTemp, 128, "*flash%i", i + 1);
						cent->m_pVehicle->m_iMuzzleTag[i] = trap->G2API_AddBolt(cent->ghoul2, 0, strTemp);
					}
				}

				// Setup the Turrets.
				for (i = 0; i < MAX_VEHICLE_TURRETS; i++)
				{
					if (cent->m_pVehicle->m_pVehicleInfo->turret[i].gunnerViewTag)
					{
						cent->m_pVehicle->m_iGunnerViewTag[i] = trap->G2API_AddBolt(
							cent->ghoul2, 0, cent->m_pVehicle->m_pVehicleInfo->turret[i].gunnerViewTag);
					}
					else
					{
						cent->m_pVehicle->m_iGunnerViewTag[i] = -1;
					}
				}
			}

			if (cent->currentState.npcSaber1)
			{
				saber = (char*)CG_ConfigString(CS_MODELS + cent->currentState.npcSaber1);
				assert(!saber || !saber[0] || saber[0] == '@');
				//valid saber names should always start with '@' for NPCs

				if (saber && saber[0])
				{
					saber++; //skip over the @
					CG_NPCSetSaber(cent->currentState.number, cent->npcClient->saber, 0, saber);
				}
			}
			if (cent->currentState.npcSaber2)
			{
				saber = (char*)CG_ConfigString(CS_MODELS + cent->currentState.npcSaber2);
				assert(!saber || !saber[0] || saber[0] == '@');
				//valid saber names should always start with '@' for NPCs

				if (saber && saber[0])
				{
					saber++; //skip over the @
					CG_NPCSetSaber(cent->currentState.number, cent->npcClient->saber, 1, saber);
				}
			}

			CG_NPCSaberRecord(cent); // breakable saber staffs

			// If this is a not vehicle, give it saber stuff...
			if (cent->currentState.NPC_class != CLASS_VEHICLE)
			{
				int j = 0;
				while (j < MAX_SABERS)
				{
					if (cent->npcClient->saber[j].model[0])
					{
						if (cent->npcClient->ghoul2Weapons[j])
						{
							//free the old instance(s)
							trap->G2API_CleanGhoul2Models(&cent->npcClient->ghoul2Weapons[j]);
							cent->npcClient->ghoul2Weapons[j] = 0;
						}
						//racc - delete the current ghoul2holsterWeapons so we can load new ones
						if (cent->npcClient->ghoul2HolsterWeapons[j])
						{
							//free the old instance(s)
							trap->G2API_CleanGhoul2Models(&cent->npcClient->ghoul2HolsterWeapons[j]);
							cent->npcClient->ghoul2HolsterWeapons[j] = 0;
						}

						CG_InitG2SaberData(j, cent->npcClient);
					}
					j++;
				}
			}

			trap->G2API_SetSkin(cent->ghoul2, 0, skinID, skinID);

			cent->localAnimIndex = -1;

			GLAName[0] = 0;
			trap->G2API_GetGLAName(cent->ghoul2, 0, GLAName);

			strcpy(original_model_name, modelName);

			// SJE: an NPC on its own humanoid skeleton (e.g. _humanoid_yoda) is set up like a _humanoid one (hand/head bolts)
			int ownAnimIndex = -1;
			if (GLAName[0] && !strstr(GLAName, "players/_humanoid/"))
			{
				ownAnimIndex = BG_ParseAnimationFileForGLA(GLAName);
			}

			if (GLAName[0] &&
				!strstr(GLAName, "players/_humanoid/") && !BG_AnimSetIsHumanoid(ownAnimIndex))
			{
				//it doesn't use humanoid anims.
				cent->localAnimIndex = ownAnimIndex;
			}
			else
			{
				//humanoid index.
				trap->G2API_AddBolt(cent->ghoul2, 0, "*r_hand");
				trap->G2API_AddBolt(cent->ghoul2, 0, "*l_hand");

				//rhand must always be first bolt. lhand always second. Whichever you want the
				//jetpack bolted to must always be third.
				trap->G2API_AddBolt(cent->ghoul2, 0, "*chestg");

				//claw bolts
				trap->G2API_AddBolt(cent->ghoul2, 0, "*r_hand_cap_r_arm");
				trap->G2API_AddBolt(cent->ghoul2, 0, "*l_hand_cap_l_arm");

				if (strstr(GLAName, "players/rockettrooper/"))
				{
					cent->localAnimIndex = 1;
				}
				else if (ownAnimIndex > 0)
				{
					cent->localAnimIndex = ownAnimIndex; // SJE: its own humanoid skeleton's animation set
				}
				else
				{
					cent->localAnimIndex = 0;
				}

				if (trap->G2API_AddBolt(cent->ghoul2, 0, "*head_top") == -1)
				{
					trap->G2API_AddBolt(cent->ghoul2, 0, "ceyebrow");
				}
				trap->G2API_AddBolt(cent->ghoul2, 0, "Motion");
			}

			// lumbar / face bone flags, reset for this model (vehicles have neither)
			CG_UpdateNPCBoneAvailability(cent);

			if (cent->localAnimIndex != -1)
			{
				slash = Q_strrchr(original_model_name, '/');
				if (slash)
				{
					slash++;
					*slash = 0;
				}

				cent->eventAnimIndex = BG_ParseAnimationEvtFile(original_model_name, cent->localAnimIndex, bgNumAnimEvents);
			}
		}
	}

	trap->S_Shutup(qtrue);
	CG_HandleNPCSounds(cent); //handle sound loading here as well.
	trap->S_Shutup(qfalse);
}

//for now this is just gonna create a big explosion on the area of the surface,
//because I am lazy.
static void CG_CreateSurfaceDebris(centity_t* cent, const int surfNum, const int fx_id, const qboolean throw_part)
{
	int lost_part_fx = 0;
	int b = -1;
	vec3_t v = { 0 }, d = { 0 };
	mdxaBone_t boltMatrix = { 0 };
	const char* surfName = NULL;

	if (surfNum > 0)
	{
		surfName = bgToggleableSurfaces[surfNum];
	}

	if (!cent->ghoul2)
	{
		//oh no
		return;
	}

	//let's add the surface as a bolt so we can get the base point of it
	if (bgToggleableSurfaceDebris[surfNum] == 3)
	{
		//right wing flame
		b = trap->G2API_AddBolt(cent->ghoul2, 0, "*r_wingdamage");
		if (throw_part
			&& cent->m_pVehicle
			&& cent->m_pVehicle->m_pVehicleInfo)
		{
			lost_part_fx = cent->m_pVehicle->m_pVehicleInfo->iRWingFX;
		}
	}
	else if (bgToggleableSurfaceDebris[surfNum] == 4)
	{
		//left wing flame
		b = trap->G2API_AddBolt(cent->ghoul2, 0, "*l_wingdamage");
		if (throw_part
			&& cent->m_pVehicle
			&& cent->m_pVehicle->m_pVehicleInfo)
		{
			lost_part_fx = cent->m_pVehicle->m_pVehicleInfo->iLWingFX;
		}
	}
	else if (bgToggleableSurfaceDebris[surfNum] == 5)
	{
		//right wing flame 2
		b = trap->G2API_AddBolt(cent->ghoul2, 0, "*r_wingdamage");
		if (throw_part
			&& cent->m_pVehicle
			&& cent->m_pVehicle->m_pVehicleInfo)
		{
			lost_part_fx = cent->m_pVehicle->m_pVehicleInfo->iRWingFX;
		}
	}
	else if (bgToggleableSurfaceDebris[surfNum] == 6)
	{
		//left wing flame 2
		b = trap->G2API_AddBolt(cent->ghoul2, 0, "*l_wingdamage");
		if (throw_part
			&& cent->m_pVehicle
			&& cent->m_pVehicle->m_pVehicleInfo)
		{
			lost_part_fx = cent->m_pVehicle->m_pVehicleInfo->iLWingFX;
		}
	}
	else if (bgToggleableSurfaceDebris[surfNum] == 7)
	{
		//nose flame
		b = trap->G2API_AddBolt(cent->ghoul2, 0, "*nosedamage");
		if (cent->m_pVehicle
			&& cent->m_pVehicle->m_pVehicleInfo)
		{
			lost_part_fx = cent->m_pVehicle->m_pVehicleInfo->iNoseFX;
		}
	}
	else if (surfName)
	{
		b = trap->G2API_AddBolt(cent->ghoul2, 0, surfName);
	}

	if (b == -1 || surfNum == -1)
	{
		//couldn't find this surface apparently, so play on origin?
		VectorCopy(cent->lerpOrigin, v);
		AngleVectors(cent->lerpAngles, d, NULL, NULL);
		VectorNormalize(d);
	}
	else
	{
		//now let's get the position and direction of this surface and make a big explosion
		trap->G2API_GetBoltMatrix(cent->ghoul2, 0, b, &boltMatrix, cent->lerpAngles, cent->lerpOrigin, cg.time,
			cgs.game_models, cent->modelScale);
		BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, v);
		BG_GiveMeVectorFromMatrix(&boltMatrix, POSITIVE_Z, d);
	}

	trap->FX_PlayEffectID(fx_id, v, d, -1, -1, qfalse);
	if (throw_part && lost_part_fx)
	{
		//throw off a ship part, too
		vec3_t fxFwd = { 0 };
		AngleVectors(cent->lerpAngles, fxFwd, NULL, NULL);
		trap->FX_PlayEffectID(lost_part_fx, v, fxFwd, -1, -1, qfalse);
	}
}

//for now this is just gonna create a big explosion on the area of the surface,
//because I am lazy.
static void CG_CreateSurfaceSmoke(centity_t* cent, const int ship_surf, const int fx_id)
{
	vec3_t v = { 0 }, d = { 0 };
	mdxaBone_t boltMatrix = { 0 };
	const char* surfName = NULL;

	if (!cent->ghoul2)
	{
		//oh no
		return;
	}

	//let's add the surface as a bolt so we can get the base point of it
	if (ship_surf == SHIPSURF_FRONT)
	{
		//front flame/smoke
		surfName = "*nosedamage";
	}
	else if (ship_surf == SHIPSURF_BACK)
	{
		//back flame/smoke
		surfName = "*exhaust1"; //FIXME: random?  Some point in-between?
	}
	else if (ship_surf == SHIPSURF_RIGHT)
	{
		//right wing flame/smoke
		surfName = "*r_wingdamage";
	}
	else if (ship_surf == SHIPSURF_LEFT)
	{
		//left wing flame/smoke
		surfName = "*l_wingdamage";
	}
	else
	{
		//unknown surf!
		return;
	}
	const int b = trap->G2API_AddBolt(cent->ghoul2, 0, surfName);
	if (b == -1)
	{
		//couldn't find this surface apparently
		return;
	}

	//now let's get the position and direction of this surface and make a big explosion
	trap->G2API_GetBoltMatrix(cent->ghoul2, 0, b, &boltMatrix, cent->lerpAngles, cent->lerpOrigin, cg.time,
		cgs.game_models, cent->modelScale);
	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, v);
	BG_GiveMeVectorFromMatrix(&boltMatrix, POSITIVE_Z, d);

	trap->FX_PlayEffectID(fx_id, v, d, -1, -1, qfalse);
}

#define SMOOTH_G2ANIM_LERPANGLES

static qboolean CG_VehicleShouldDrawShields(const centity_t* veh_cent)
{
	if (veh_cent->damageTime > cg.time //ship shields currently taking damage
		&& veh_cent->currentState.NPC_class == CLASS_VEHICLE
		&& veh_cent->m_pVehicle
		&& veh_cent->m_pVehicle->m_pVehicleInfo)
	{
		return qtrue;
	}
	return qfalse;
}

/*
extern	vmCvar_t		cg_showVehBounds;
extern void BG_VehicleAdjustBBoxForOrientation( Vehicle_t *veh, vec3_t origin, vec3_t mins, vec3_t maxs,
										int clientNum, int tracemask,
										void (*localTrace)(trace_t *results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum, int content_mask)); // bg_pmove.c
*/
static qboolean CG_VehicleAttachDroidUnit(centity_t* droid_cent)
{
	if (droid_cent
		&& droid_cent->currentState.owner
		&& droid_cent->currentState.clientNum >= MAX_CLIENTS)
	{
		//the only NPCs that can ride a vehicle are droids...???
		centity_t* veh_cent = &cg_entities[droid_cent->currentState.owner];
		if (veh_cent
			&& veh_cent->m_pVehicle
			&& veh_cent->ghoul2
			&& veh_cent->m_pVehicle->m_iDroidUnitTag != -1)
		{
			mdxaBone_t boltMatrix = { 0 };
			vec3_t fwd = { 0 }, rt = { 0 }, temp_ang = { 0 };

			trap->G2API_GetBoltMatrix(veh_cent->ghoul2, 0, veh_cent->m_pVehicle->m_iDroidUnitTag, &boltMatrix,
				veh_cent->lerpAngles, veh_cent->lerpOrigin, cg.time,
				cgs.game_models, veh_cent->modelScale);
			BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, droid_cent->lerpOrigin);
			BG_GiveMeVectorFromMatrix(&boltMatrix, POSITIVE_X, fwd); //WTF???
			BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, rt); //WTF???
			vectoangles(fwd, droid_cent->lerpAngles);
			vectoangles(rt, temp_ang);
			droid_cent->lerpAngles[ROLL] = temp_ang[PITCH];

			return qtrue;
		}
	}
	return qfalse;
}

// SET_SKIN (Missions, 2026-12-07): the game gives an NPC another skin by changing its model entry ("model.glm*skin"), and
// the NPC's model is only built once - so the new skin goes onto the model it has (its animation goes on). An entry with
// another model builds that one.
static void CG_NPCSkinRefresh(centity_t* cent)
{
	char newEntry[MAX_QPATH], newModel[MAX_QPATH], oldModel[MAX_QPATH];
	char* cut;
	int skin;

	if (cent->npcSkinModelIndex == cent->currentState.modelIndex || cent->currentState.NPC_class == CLASS_VEHICLE)
	{
		return;
	}
	if (!cent->npcSkinModelIndex)
	{
		cent->npcSkinModelIndex = cent->currentState.modelIndex;
		return;
	}
	Q_strncpyz(newEntry, CG_ConfigString(CS_MODELS + cent->currentState.modelIndex), sizeof newEntry);
	Q_strncpyz(oldModel, CG_ConfigString(CS_MODELS + cent->npcSkinModelIndex), sizeof oldModel);
	cent->npcSkinModelIndex = cent->currentState.modelIndex;
	Q_strncpyz(newModel, newEntry, sizeof newModel);
	if ((cut = strchr(newModel, '*')) != NULL)
	{
		*cut = 0;
	}
	if ((cut = strchr(oldModel, '*')) != NULL)
	{
		*cut = 0;
	}
	if (Q_stricmp(newModel, oldModel))
	{
		CG_G2AnimEntModelLoad(cent);
		cent->npcLocalSurfOff = 0;
		cent->npcLocalSurfOn = 0;
		return;
	}
	skin = CG_HandleAppendedSkin(newEntry);
	if (!skin && (cut = Q_strrchr(newModel, '/')) != NULL)
	{
		// no skin named: the model's default
		*cut = 0;
		skin = trap->R_RegisterSkin(va("%s/model_default.skin", newModel));
	}
	if (skin)
	{
		trap->G2API_SetSkin(cent->ghoul2, 0, skin, skin);
	}
}

/*
-------------------------
An NPC with an old one-piece model instead of a Ghoul2 one: the mouse droid

SP's NPC "mouse" has "legsmodel mouse" and no playerModel: models/players/mouse/lower.md3, one frame, no skeleton. The
game gives such an NPC the model index of that file (NPC_stats.c). No Ghoul2 instance can be made of it, so nothing
was drawn of it here (which is why SJE's own "mouse" is a Reborn). It is drawn as it is, at the NPC's place, turned by
its yaw. qtrue: this NPC is one of these.
-------------------------
*/
static qboolean CG_NPCOnePieceModel(centity_t* cent)
{
	const char* modelName = CG_ConfigString(CS_MODELS + cent->currentState.modelIndex);
	const int len = modelName ? (int)strlen(modelName) : 0;
	refEntity_t ent;
	vec3_t angles = { 0 };

	if (len < 5 || Q_stricmp(modelName + len - 4, ".md3"))
	{
		return qfalse;
	}
	if (cent->currentState.eFlags & EF_NODRAW)
	{
		return qtrue;
	}
	if (!cgs.game_models[cent->currentState.modelIndex])
	{
		cgs.game_models[cent->currentState.modelIndex] = trap->R_RegisterModel(modelName);
	}

	memset(&ent, 0, sizeof ent);
	ent.hModel = cgs.game_models[cent->currentState.modelIndex];
	if (!ent.hModel)
	{
		return qtrue;
	}
	VectorCopy(cent->lerpOrigin, ent.origin);
	VectorCopy(cent->lerpOrigin, ent.oldorigin);
	VectorCopy(cent->lerpOrigin, ent.lightingOrigin);
	ent.renderfx = RF_LIGHTING_ORIGIN;
	if (CG_ViewEntityNum() && cent->currentState.number == CG_ViewEntityNum()) // (0 = none)
	{
		// this client looks through it (ps.viewEntity): its model would be right in front of its own eyes
		ent.renderfx |= RF_THIRD_PERSON; // only draw in mirrors
	}
	angles[YAW] = cent->lerpAngles[YAW];
	AnglesToAxis(angles, ent.axis);
	trap->R_AddRefEntityToScene(&ent);
	return qtrue;
}

void CG_G2Animated(centity_t* cent)
{
#ifdef SMOOTH_G2ANIM_LERPANGLES
	const float angSmoothFactor = 0.7f;
#endif

	if (!cent->ghoul2 && CG_NPCOnePieceModel(cent))
	{
		return;
	}

	if (!cent->ghoul2)
	{
		//Initialize this g2 anim ent, then return (will start rendering next frame)
		CG_G2AnimEntModelLoad(cent);
		cent->npcLocalSurfOff = 0;
		cent->npcLocalSurfOn = 0;
		return;
	}
	CG_NPCSkinRefresh(cent);
	if (!cent->ghoul2)
	{
		return;
	}

	if (cent->npcLocalSurfOff != cent->currentState.surfacesOff ||
		cent->npcLocalSurfOn != cent->currentState.surfacesOn)
	{
		//looks like it's time for an update.
		int i = 0;

		while (i < BG_NUM_TOGGLEABLE_SURFACES && bgToggleableSurfaces[i])
		{
			if (!(cent->npcLocalSurfOff & 1 << i) &&
				cent->currentState.surfacesOff & 1 << i)
			{
				//it wasn't off before but it's off now, so reflect this change in the g2 instance.
				if (bgToggleableSurfaceDebris[i] > 0)
				{
					//make some local debris of this thing?
					//FIXME: throw off the proper model effect, too
					CG_CreateSurfaceDebris(cent, i, cgs.effects.mShipDestDestroyed, qtrue);
				}

				trap->G2API_SetSurfaceOnOff(cent->ghoul2, bgToggleableSurfaces[i], TURN_OFF);
			}

			if (!(cent->npcLocalSurfOn & 1 << i) &&
				cent->currentState.surfacesOn & 1 << i)
			{
				//same as above, but on instead of off.
				trap->G2API_SetSurfaceOnOff(cent->ghoul2, bgToggleableSurfaces[i], TURN_ON);
			}

			i++;
		}

		cent->npcLocalSurfOff = cent->currentState.surfacesOff;
		cent->npcLocalSurfOn = cent->currentState.surfacesOn;
	}

	/*
	if (cent->currentState.weapon &&
		!trap->G2API_HasGhoul2ModelOnIndex(&(cent->ghoul2), 1) &&
		!(cent->currentState.eFlags & EF_DEAD))
	{ //if the server says we have a weapon and we haven't copied one onto ourselves yet, then do so.
		trap->G2API_CopySpecificGhoul2Model(g2WeaponInstances[cent->currentState.weapon], 0, cent->ghoul2, 1);

		if (cent->currentState.weapon == WP_SABER)
		{
			trap->S_StartSound(cent->lerpOrigin, cent->currentState.number, CHAN_AUTO, trap->S_RegisterSound( "sound/weapons/saber/saberon.wav" ));
		}
	}
	*/

	if (cent->torsoBolt && !(cent->currentState.eFlags & EF_DEAD))
	{
		//he's alive and has a limb missing still, reattach it and reset the weapon
		CG_ReattachLimb(cent);
	}

	if ((cent->currentState.eFlags & EF_DEAD || cent->currentState.eFlags & EF_RAG) && BG_AnimSetIsHumanoid(cent->localAnimIndex))
	{
		vec3_t forced_angles = { 0 };

		VectorClear(forced_angles);
		forced_angles[YAW] = cent->lerpAngles[YAW];

		CG_RagDoll(cent, forced_angles);
	}

#ifdef SMOOTH_G2ANIM_LERPANGLES
	if (cent->lerpAngles[YAW] > 0 && cent->smoothYaw < 0 ||
		cent->lerpAngles[YAW] < 0 && cent->smoothYaw > 0)
	{
		//keep it from snapping around on the threshold
		cent->smoothYaw = -cent->smoothYaw;
	}
	cent->lerpAngles[YAW] = cent->smoothYaw + (cent->lerpAngles[YAW] - cent->smoothYaw) * angSmoothFactor;
	cent->smoothYaw = cent->lerpAngles[YAW];
#endif

	//now just render as a player
	CG_Player(cent);

	/*
	if ( cg_showVehBounds.integer )
	{//show vehicle bboxes
		if ( cent->currentState.clientNum >= MAX_CLIENTS
			&& cent->currentState.NPC_class == CLASS_VEHICLE
			&& cent->m_pVehicle
			&& cent->m_pVehicle->m_pVehicleInfo
			&& cent->currentState.clientNum != cg.predictedVehicleState.clientNum )
		{//not the predicted vehicle
			vec3_t NPCDEBUG_RED = {1.0, 0.0, 0.0};
			vec3_t absmin, absmax;
			vec3_t bmins, bmaxs;
			float *old = cent->m_pVehicle->m_vOrientation;
			cent->m_pVehicle->m_vOrientation = &cent->lerpAngles[0];

			BG_VehicleAdjustBBoxForOrientation( cent->m_pVehicle, cent->lerpOrigin, bmins, bmaxs,
										cent->currentState.number, MASK_PLAYERSOLID, NULL );
			cent->m_pVehicle->m_vOrientation = old;

			VectorAdd( cent->lerpOrigin, bmins, absmin );
			VectorAdd( cent->lerpOrigin, bmaxs, absmax );
			CG_Cube( absmin, absmax, NPCDEBUG_RED, 0.25 );
		}
	}
	*/
}

//rww - here ends the majority of my g2animent stuff.

//Disabled for now, I'm too lazy to keep it working with all the stuff changing around.
#if 0
int cgFPLSState = 0;

static void CG_ForceFPLSPlayerModel(centity_t* cent, clientInfo_t* ci)
{
	animation_t* anim;

	if (cg_fpls.integer && !cg.renderingThirdPerson)
	{
		int				skinHandle;

		skinHandle = trap->R_RegisterSkin("models/players/kyle/model_fpls2.skin");

		trap->G2API_CleanGhoul2Models(&(ci->ghoul2Model));

		ci->torsoSkin = skinHandle;
		trap->G2API_InitGhoul2Model(&ci->ghoul2Model, "models/players/kyle/model.glm", 0, ci->torsoSkin, 0, 0, 0);

		ci->bolt_rhand = trap->G2API_AddBolt(ci->ghoul2Model, 0, "*r_hand");

		trap->G2API_SetBoneAnim(ci->ghoul2Model, 0, "model_root", 0, 12, BONE_ANIM_OVERRIDE_LOOP, 1.0f, cg.time, -1, -1);
		trap->G2API_SetBoneAngles(ci->ghoul2Model, 0, "upper_lumbar", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, NULL, 0, cg.time);
		trap->G2API_SetBoneAngles(ci->ghoul2Model, 0, "cranium", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_Z, NEGATIVE_Y, POSITIVE_X, NULL, 0, cg.time);

		ci->bolt_lhand = trap->G2API_AddBolt(ci->ghoul2Model, 0, "*l_hand");

		//rhand must always be first bolt. lhand always second. Whichever you want the
		//jetpack bolted to must always be third.
		trap->G2API_AddBolt(ci->ghoul2Model, 0, "*chestg");

		//claw bolts
		trap->G2API_AddBolt(ci->ghoul2Model, 0, "*r_hand_cap_r_arm");
		trap->G2API_AddBolt(ci->ghoul2Model, 0, "*l_hand_cap_l_arm");

		ci->bolt_head = trap->G2API_AddBolt(ci->ghoul2Model, 0, "*head_top");
		if (ci->bolt_head == -1)
		{
			ci->bolt_head = trap->G2API_AddBolt(ci->ghoul2Model, 0, "ceyebrow");
		}

		ci->bolt_motion = trap->G2API_AddBolt(ci->ghoul2Model, 0, "Motion");

		//We need a lower lumbar bolt for footsteps
		ci->bolt_llumbar = trap->G2API_AddBolt(ci->ghoul2Model, 0, "lower_lumbar");

		CG_CopyG2WeaponInstance(cent, cent->currentState.weapon, ci->ghoul2Model);
	}
	else
	{
		CG_RegisterClientModelname(ci, ci->modelName, ci->skinName, ci->teamName, cent->currentState.number);
	}

	anim = &bgAllAnims[cent->localAnimIndex].anims[cent->currentState.legsAnim];

	if (anim)
	{
		int flags = BONE_ANIM_OVERRIDE_FREEZE;
		int firstFrame = anim->firstFrame;
		int setFrame = -1;
		float animSpeed = 50.0f / anim->frameLerp;

		if (anim->loopFrames != -1)
		{
			flags = BONE_ANIM_OVERRIDE_LOOP;
		}

		if (cent->pe.legs.frame >= anim->firstFrame && cent->pe.legs.frame <= (anim->firstFrame + anim->numFrames))
		{
			setFrame = cent->pe.legs.frame;
		}

		trap->G2API_SetBoneAnim(ci->ghoul2Model, 0, "model_root", firstFrame, anim->firstFrame + anim->numFrames, flags, animSpeed, cg.time, setFrame, 150);

		cent->currentState.legsAnim = 0;
	}

	anim = &bgAllAnims[cent->localAnimIndex].anims[cent->currentState.torsoAnim];

	if (anim)
	{
		int flags = BONE_ANIM_OVERRIDE_FREEZE;
		int firstFrame = anim->firstFrame;
		int setFrame = -1;
		float animSpeed = 50.0f / anim->frameLerp;

		if (anim->loopFrames != -1)
		{
			flags = BONE_ANIM_OVERRIDE_LOOP;
		}

		if (cent->pe.torso.frame >= anim->firstFrame && cent->pe.torso.frame <= (anim->firstFrame + anim->numFrames))
		{
			setFrame = cent->pe.torso.frame;
		}

		trap->G2API_SetBoneAnim(ci->ghoul2Model, 0, "lower_lumbar", firstFrame, anim->firstFrame + anim->numFrames, flags, animSpeed, cg.time, setFrame, 150);

		cent->currentState.torsoAnim = 0;
	}

	trap->G2API_CleanGhoul2Models(&(cent->ghoul2));
	trap->G2API_DuplicateGhoul2Instance(ci->ghoul2Model, &cent->ghoul2);

	//Attach the instance to this entity num so we can make use of client-server
	//shared operations if possible.
	trap->G2API_AttachInstanceToEntNum(cent->ghoul2, cent->currentState.number, qfalse);
}
#endif

//find the gender for a given modelname.  This is used to set up the NPCClient's gender correct
//to make jaden's dialog play in the correct gender
//based off the approprate sections of CG_LoadCISounds
int FindGender(const char* model_path, const centity_t* cent)
{
	fileHandle_t f = 0;
	qboolean is_female = qfalse;
	char modelName[MAX_QPATH] = { 0 };

	if (cent->currentState.NPC_class != CLASS_PLAYER)
	{
		//we don't care about the gender of models that aren't going to be doing Jaden
		//voice scripting.
		return GENDER_MALE;
	}

	strcpy(modelName, model_path);

	char* temp = Q_strrchr(modelName, '/');

	if (!temp)
	{
		//bad player model
		Com_Printf("Bad modelPath passed to FindGender.\n");
		return GENDER_MALE;
	}

	*temp = '\0';

	int f_len = trap->FS_Open(va("%s/sounds.cfg", modelName), &f, FS_READ);

	if (f)
	{
		char sound_path[MAX_QPATH] = { 0 };
		// SJE: never read more than the buffer holds (see CG_LoadCISounds)
		if (f_len < 0)
		{
			f_len = 0;
		}
		if (f_len >= (int)sizeof sound_path)
		{
			f_len = (int)sizeof sound_path - 1;
		}
		trap->FS_Read(sound_path, f_len, f);
		sound_path[f_len] = 0;

		int i = f_len;

		while (i >= 0 && sound_path[i] != '\n')
		{
			if (sound_path[i] == 'f')
			{
				is_female = qtrue;
				sound_path[i] = 0;
			}

			i--;
		}

		trap->FS_Close(f);
	}
	else
	{
		Com_Printf("FindGender Error: Couldnt find sounds.cfg for %s\n", modelName);
	}

	if (is_female)
	{
		return GENDER_FEMALE;
	}
	return GENDER_MALE;
}

//for allocating and freeing npc clientinfo structures.
//Remember to free this before game shutdown no matter what
//and don't stomp over it, as it is dynamic memory from the
//exe.
void CG_CreateNPCClient(clientInfo_t** ci)
{
	*ci = (clientInfo_t*)BG_Alloc(sizeof(clientInfo_t));
}

void CG_DestroyNPCClient(clientInfo_t** ci)
{
	memset(*ci, 0, sizeof(clientInfo_t));
}

// Continuous force effects (drain / lightning from the hands, electrocution) are started again on every rendered frame
// while they last. Their pieces live 50-150 ms, so at high frame rates more and more copies overlap: at 300 fps five times
// the bolts, traces and dynamic lights of 60 fps, and the frame rate drops sharply. They are started at most once per
// CFX_INTERVAL ms per entity and effect: at 60 fps and below nothing changes; above, the effect looks as it does at 60 fps.
#define CFX_INTERVAL 16

enum
{
	CFX_HANDS,
	CFX_SHOCKED,
	CFX_LIGHTNING,
	CFX_NUM_SLOTS
};

// force lightning bolts (DH 2026-11-02): cg_lightningFxInterval ms between new copies of the bolt effect (default 50,
// fewer overlapping lines); 16 or less = as before
static int CG_ContinuousFxInterval(const int slot)
{
	if (slot == CFX_LIGHTNING && cg_lightningFxInterval.integer > CFX_INTERVAL)
	{
		return cg_lightningFxInterval.integer > 500 ? 500 : cg_lightningFxInterval.integer;
	}
	return CFX_INTERVAL;
}

static qboolean CG_ContinuousFxReady(const int ent_num, const int slot)
{
	static int next_time[MAX_GENTITIES][CFX_NUM_SLOTS];
	int* next = NULL;
	int interval = 0;

	if (ent_num < 0 || ent_num >= MAX_GENTITIES || slot < 0 || slot >= CFX_NUM_SLOTS)
	{
		return qtrue;
	}
	next = &next_time[ent_num][slot];
	interval = CG_ContinuousFxInterval(slot);
	if (cg.time >= *next || *next - cg.time > interval) // (the second test: time went back - map restart / demo)
	{
		*next = cg.time + interval;
		return qtrue;
	}
	return qfalse;
}

// Force lightning scorch marks (DH 2026-11-02): where the bolts hit walls and floors they leave the saber's scorch mark,
// which fades the same way (10 s); on bodies a burn decal for 6-10 s. cg_lightningMarks 0 = off;
// cg_lightningMarkInterval = ms between marks per caster (default 150).
extern markPoly_t* CG_AllocMark(void);

// Lightning wall mark (DH 2026-11-02): like a saber burn, a scorch mark plus a glow pass that starts bright orange and
// darkens over ~1.5 s (its start time is moved back 8.5 s into the 10 s mark life, as the saber does), then the scorch
// fades out after 10 s.
// (Jace 2026-11-04) the marks use JKG's burn line images: a scorched streak (gfx/burnmarks/lightningburn, 1 in 3
// the ash version lightningburn_ash) with its ember glow (lightningburn_glow) cooling over ~1.5 s; on bodies JKG's
// flickering burn line (lightningburn_body). shaders/zz_lightningburn.shader; falls back to the old marks.
static void CG_LightningWallMark(const vec3_t origin, const vec3_t dir, const float radius)
{
	enum { LM_MAX_FRAGMENTS = 32, LM_MAX_POINTS = 128 };
	vec3_t axis[3] = { 0 };
	vec3_t original_points[4] = { 0 };
	vec3_t projection = { 0 };
	vec3_t mark_points[LM_MAX_POINTS] = { 0 };
	markFragment_t mark_frags[LM_MAX_FRAGMENTS] = { 0 };
	int num_frags = 0, i = 0, j = 0, k = 0;
	const float tex_scale = 0.5f / radius;
	byte glow[4] = { 0 };
	qhandle_t scorch_shader = 0;

	if (!cg_marks.integer || radius <= 0.0f)
	{
		return;
	}

	VectorNormalize2(dir, axis[0]);
	PerpendicularVector(axis[1], axis[0]);
	RotatePointAroundVector(axis[2], axis[0], axis[1], flrand(0.0f, 360.0f));
	CrossProduct(axis[0], axis[2], axis[1]);

	for (i = 0; i < 3; i++)
	{
		original_points[0][i] = origin[i] - radius * axis[1][i] - radius * axis[2][i];
		original_points[1][i] = origin[i] + radius * axis[1][i] - radius * axis[2][i];
		original_points[2][i] = origin[i] + radius * axis[1][i] + radius * axis[2][i];
		original_points[3][i] = origin[i] - radius * axis[1][i] + radius * axis[2][i];
	}
	VectorScale(dir, -20, projection);
	num_frags = trap->R_MarkFragments(4, (const float(*)[3])original_points, projection, LM_MAX_POINTS, mark_points[0], LM_MAX_FRAGMENTS, mark_frags);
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
	glow[1] = (byte)(215 + Q_flrand(0.0f, 1.0f) * 40.0f);
	glow[2] = glow[3] = (byte)(170 + Q_flrand(0.0f, 1.0f) * 50.0f);
	// the scorched streak (JKG burnline) or, now and then, its ash version (burnline_overlay)
	scorch_shader = Q_irand(0, 2) ? cgs.media.lightningBurnShader : cgs.media.lightningBurnAshShader;

	for (i = 0; i < num_frags; i++)
	{
		markFragment_t* mf = &mark_frags[i];
		polyVert_t verts[MAX_VERTS_ON_POLY] = { 0 };
		markPoly_t* mark = NULL;

		if (mf->numPoints > MAX_VERTS_ON_POLY)
		{
			mf->numPoints = MAX_VERTS_ON_POLY;
		}
		memset(verts, 0, sizeof verts);
		for (j = 0; j < mf->numPoints; j++)
		{
			vec3_t delta = { 0 };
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
		mark->markShader = cgs.media.lightningBurnGlowShader ? cgs.media.lightningBurnGlowShader : cgs.media.mSaberDamageGlow;
		mark->poly.numVerts = mf->numPoints;
		mark->color[0] = glow[0];
		mark->color[1] = glow[1];
		mark->color[2] = glow[2];
		mark->color[3] = glow[3];
		memcpy(mark->verts, verts, mf->numPoints * sizeof verts[0]);
	}
}

static void CG_LightningScorch(const centity_t* cent, const vec3_t hand, const int force_level)
{
	static int next_time[MAX_GENTITIES];
	trace_t tr = { 0 };
	vec3_t ang = { 0 }, fwd = { 0 }, end = { 0 };
	float range = 0;
	int interval = 0;
	const int num = cent->currentState.number;

	if (!cg_lightningMarks.integer || num < 0 || num >= MAX_GENTITIES)
	{
		return;
	}
	interval = cg_lightningMarkInterval.integer < 30 ? 30 : cg_lightningMarkInterval.integer > 2000 ? 2000 : cg_lightningMarkInterval.integer;
	if (cg.time < next_time[num] && next_time[num] - cg.time <= interval)
	{
		return;
	}
	next_time[num] = cg.time + interval;

	if (cg.snap && num == cg.snap->ps.clientNum)
	{
		VectorCopy(cg.predictedPlayerState.viewangles, ang);
	}
	else
	{
		VectorCopy(cent->lerpAngles, ang);
	}
	if (force_level > FORCE_LEVEL_2)
	{
		// the wide arc: anywhere in the cone in front
		ang[PITCH] += flrand(-12.0f, 12.0f);
		ang[YAW] += flrand(-30.0f, 30.0f);
		range = 512.0f;
	}
	else
	{
		ang[PITCH] += flrand(-3.0f, 3.0f);
		ang[YAW] += flrand(-3.0f, 3.0f);
		range = 2048.0f;
	}
	AngleVectors(ang, fwd, NULL, NULL);
	VectorMA(hand, range, fwd, end);

	CG_Trace(&tr, hand, vec3_origin, vec3_origin, end, num, MASK_SHOT);
	if (tr.fraction >= 1.0f || tr.startsolid || tr.allsolid || tr.surfaceFlags & SURF_NOIMPACT)
	{
		return;
	}
	if (tr.entityNum == ENTITYNUM_WORLD)
	{
		CG_LightningWallMark(tr.endpos, tr.plane.normal, flrand(4.0f, 7.0f)); // the streak needs a little more room than the old scorch
	}
	else if (tr.entityNum < ENTITYNUM_WORLD)
	{
		centity_t* hit = &cg_entities[tr.entityNum];

		if ((hit->currentState.eType == ET_PLAYER || hit->currentState.eType == ET_NPC)
			&& hit->ghoul2 && cgs.media.bdecal_burn1
			&& hit->currentState.NPC_class != CLASS_VEHICLE)
		{
			vec3_t past = { 0 };
			VectorMA(tr.endpos, 4.0f, fwd, past);
			CG_AddGhoul2Mark(cgs.media.lightningBurnBodyShader ? cgs.media.lightningBurnBodyShader : cgs.media.bdecal_burn1, flrand(2.5f, 4.0f), tr.endpos, past, tr.entityNum,
				hit->lerpOrigin, hit->lerpAngles[YAW], hit->ghoul2, hit->modelScale, Q_irand(6000, 10000));
		}
	}
}

static void CG_ForceElectrocution(centity_t* cent, const vec3_t origin, vec3_t temp_angles, const qhandle_t shader,
	const qboolean always_do)
{
	// Undoing for now, at least this code should compile if I ( or anyone else ) decides to work on this effect
	qboolean found = qfalse;
	vec3_t fx_org = { 0 }, fx_org2 = { 0 }, dir = { 0 };
	vec3_t rgb = { 0 };
	mdxaBone_t boltMatrix = { 0 };
	trace_t tr = { 0 };
	int bolt = -1;
	int iter = 0;
	int torso_bolt = -1;
	int elbow_l_bolt = -1;
	int elbow_r_bolt = -1;
	int hand_l_bolt = -1;
	int hand_r_bolt = -1;
	int foot_l_bolt = -1;
	int foot_r_bolt = -1;

	VectorSet(rgb, 1, 1, 1);

	if (BG_AnimSetIsHumanoidLike(cent->localAnimIndex))
	{
		//humanoid
		torso_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "lower_lumbar");
		elbow_l_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "*l_arm_elbow");
		elbow_r_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "*r_arm_elbow");
		hand_l_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "*l_hand");
		hand_r_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "*r_hand");
		foot_l_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "*l_leg_foot");
		foot_r_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "*r_leg_foot");
	}
	else if (cent->currentState.NPC_class == CLASS_PROTOCOL)
	{
		//any others that can use these bolts too?
		torso_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "lower_lumbar");
		elbow_l_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "*bicep_lg");
		elbow_r_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "*bicep_rg");
		hand_l_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "*hand_l");
		hand_r_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "*weapon");
		foot_l_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "*foot_lg");
		foot_r_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "*foot_rg");
	}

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
			bolt = elbow_r_bolt;
			break;
		case 1:
			// Left Hand
			bolt = hand_l_bolt;
			break;
		case 2:
			// Right hand
			bolt = hand_r_bolt;
			break;
		case 3:
			// Left Foot
			bolt = foot_l_bolt;
			break;
		case 4:
			// Right foot
			bolt = foot_r_bolt;
			break;
		case 5:
			// Torso
			bolt = torso_bolt;
			break;
		case 6:
		default:
			// Left Elbow
			bolt = elbow_l_bolt;
			break;
		}
		if (++iter == 20)
			break;
	}
	if (bolt >= 0)
	{
		found = trap->G2API_GetBoltMatrix(cent->ghoul2, 0, bolt,
			&boltMatrix, temp_angles, origin, cg.time,
			cgs.game_models, cent->modelScale);
	}

	// Make sure that it's safe to even try and get these values out of the Matrix, otherwise the values could be garbage
	if (found)
	{
		BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, fx_org);
		if (Q_flrand(0.0f, 1.0f) > 0.5f)
		{
			BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_X, dir);
		}
		else
		{
			BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, dir);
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
		switch (cent->currentState.NPC_class)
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

	VectorMA(fx_org, Q_flrand(0.0f, 1.0f) * 40 + 40, dir, fx_org2);

	CG_Trace(&tr, fx_org, NULL, NULL, fx_org2, -1, CONTENTS_SOLID);

	if (tr.fraction < 1.0f || Q_flrand(0.0f, 1.0f) > 0.94f || always_do)
	{
		addElectricityArgStruct_t p = { 0 };

		VectorCopy(fx_org, p.start);
		VectorCopy(tr.endpos, p.end);
		p.size1 = 1.5f;
		p.size2 = 4.0f;
		p.sizeParm = 0.0f;
		p.alpha1 = 1.0f;
		p.alpha2 = 0.5f;
		p.alphaParm = 0.0f;
		VectorCopy(rgb, p.sRGB);
		VectorCopy(rgb, p.eRGB);
		p.rgbParm = 0.0f;
		p.chaos = 5.0f;
		p.killTime = Q_flrand(0.0f, 1.0f) * 50 + 100;
		p.shader = shader;
		p.flags = 0x00000001 | 0x00000100 | 0x02000000 | 0x04000000 | 0x01000000;

		trap->FX_AddElectricity(&p);
	}
}

void* cg_g2JetpackInstance = NULL;

#define JETPACK_MODEL "models/weapons2/jetpack/model.glm"

void CG_InitJetpackGhoul2(void)
{
	if (cg_g2JetpackInstance)
	{
		assert(!"Tried to init jetpack inst, already init'd");
		return;
	}

	trap->G2API_InitGhoul2Model(&cg_g2JetpackInstance, JETPACK_MODEL, 0, 0, 0, 0, 0);

	assert(cg_g2JetpackInstance);

	//Indicate which bolt on the player we will be attached to
	//In this case bolt 0 is rhand, 1 is lhand, and 2 is the bolt
	//for the jetpack (*chestg)
	trap->G2API_SetBoltInfo(cg_g2JetpackInstance, 0, 2);

	//Add the bolts jet effects will be played from
	trap->G2API_AddBolt(cg_g2JetpackInstance, 0, "torso_ljet");
	trap->G2API_AddBolt(cg_g2JetpackInstance, 0, "torso_rjet");
}

void CG_CleanJetpackGhoul2(void)
{
	if (cg_g2JetpackInstance)
	{
		trap->G2API_CleanGhoul2Models(&cg_g2JetpackInstance);
		cg_g2JetpackInstance = NULL;
	}
}

#define RARMBIT			(1 << (G2_MODELPART_RARM-10))
#define RHANDBIT		(1 << (G2_MODELPART_RHAND-10))
#define WAISTBIT		(1 << (G2_MODELPART_WAIST-10))

#if 0
static void CG_VehicleHeatEffect(vec3_t org, centity_t* cent)
{
	refEntity_t ent;
	vec3_t ang;
	float scale;
	float vLen;
	float alpha;

	if (!cg_renderToTextureFX.integer)
	{
		return;
	}
	scale = 0.1f;

	alpha = 200.0f;

	memset(&ent, 0, sizeof(ent));

	VectorCopy(org, ent.origin);

	VectorSubtract(ent.origin, cg.refdef.vieworg, ent.axis[0]);
	vLen = VectorLength(ent.axis[0]);
	if (VectorNormalize(ent.axis[0]) <= 0.1f)
	{	// Entity is right on vieworg.  quit.
		return;
	}

	vectoangles(ent.axis[0], ang);
	AnglesToAxis(ang, ent.axis);

	//radius must be a power of 2, and is the actual captured texture size
	ent.radius = 32;

	VectorScale(ent.axis[0], scale, ent.axis[0]);
	VectorScale(ent.axis[1], scale, ent.axis[1]);
	VectorScale(ent.axis[2], -scale, ent.axis[2]);

	ent.hModel = cgs.media.halfShieldModel;
	ent.customShader = cgs.media.cloakedShader;

	//make it partially transparent so it blends with the background
	ent.renderfx = (RF_DISTORTION | RF_FORCE_ENT_ALPHA);
	ent.shaderRGBA[0] = 255.0f;
	ent.shaderRGBA[1] = 255.0f;
	ent.shaderRGBA[2] = 255.0f;
	ent.shaderRGBA[3] = alpha;

	trap->R_AddRefEntityToScene(&ent);
}
#endif

static int lastFlyBySound[MAX_GENTITIES] = { 0 };
#define	FLYBYSOUNDTIME 2000
int cg_lastHyperSpaceEffectTime = 0;

static QINLINE void CG_VehicleEffects(centity_t* cent)
{
	if (cent->currentState.eType != ET_NPC ||
		cent->currentState.NPC_class != CLASS_VEHICLE ||
		!cent->m_pVehicle)
	{
		return;
	}

	Vehicle_t* p_veh_npc = cent->m_pVehicle;

	if (cent->currentState.clientNum == cg.predictedPlayerState.m_iVehicleNum //my vehicle
		&& cent->currentState.eFlags2 & EF2_HYPERSPACE) //hyperspacing
	{
		//in hyperspace!
		if (cg.predictedVehicleState.hyperSpaceTime
			&& cg.time - cg.predictedVehicleState.hyperSpaceTime < HYPERSPACE_TIME)
		{
			if (!cg_lastHyperSpaceEffectTime
				|| cg.time - cg_lastHyperSpaceEffectTime > HYPERSPACE_TIME + 500)
			{
				//can't be from the last time we were in hyperspace, so play the effect!
				trap->FX_PlayBoltedEffectID(cgs.effects.mHyperspaceStars, cent->lerpOrigin, cent->ghoul2, 0,
					cent->currentState.number, 0, 0, qtrue);
				cg_lastHyperSpaceEffectTime = cg.time;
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
			vec3_t diff = { 0 };
			VectorSubtract(cent->lerpOrigin, cg.predictedPlayerState.origin, diff);
			if (VectorLength(diff) < 2048)
			{
				//close
				vec3_t my_fwd = { 0 }, their_fwd = { 0 };
				AngleVectors(cg.predictedPlayerState.viewangles, my_fwd, NULL, NULL);
				VectorScale(my_fwd, cg.predictedPlayerState.speed, my_fwd);
				AngleVectors(cent->lerpAngles, their_fwd, NULL, NULL);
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
						else //if ( pVehNPC->m_pVehicleInfo->soundFlyBy2 )
						{
							fly_by_sound = p_veh_npc->m_pVehicleInfo->soundFlyBy2;
						}
						trap->S_StartSound(NULL, cent->currentState.clientNum, CHAN_LESS_ATTEN, fly_by_sound);
						lastFlyBySound[cent->currentState.clientNum] = cg.time;
					}
				}
			}
		}
	}

	if (!cent->currentState.speed //was stopped
		&& cent->nextState.speed > 0 //now moving forward
		&& cent->m_pVehicle->m_pVehicleInfo->soundEngineStart)
	{
		//engines rev up for the first time
		trap->S_StartSound(NULL, cent->currentState.clientNum, CHAN_LESS_ATTEN,
			cent->m_pVehicle->m_pVehicleInfo->soundEngineStart);
	}
	// Animals don't exude any effects...
	if (p_veh_npc->m_pVehicleInfo->type != VH_ANIMAL)
	{
		qboolean did_fire_trail = qfalse;
		if (p_veh_npc->m_pVehicleInfo->surfDestruction && cent->ghoul2)
		{
			//see if anything has been blown off
			int i = 0;
			qboolean surf_dmg = qfalse;

			while (i < BG_NUM_TOGGLEABLE_SURFACES)
			{
				if (bgToggleableSurfaceDebris[i] > 1)
				{
					//this is decidedly a destroyable surface, let's check its status
					const int surf_test = trap->G2API_GetSurfaceRenderStatus(cent->ghoul2, 0, bgToggleableSurfaces[i]);

					if (surf_test != -1
						&& surf_test & TURN_OFF)
					{
						//it exists, but it's off...
						surf_dmg = qtrue;

						//create some flames
						CG_CreateSurfaceDebris(cent, i, cgs.effects.mShipDestBurning, qfalse);
						did_fire_trail = qtrue;
					}
				}

				i++;
			}

			if (surf_dmg)
			{
				//if any surface are damaged, neglect exhaust etc effects (so we don't have exhaust trails coming out of invisible surfaces)
				return;
			}
		}

		if (!did_fire_trail && cent->currentState.eFlags & EF_DEAD)
		{
			//spiralling out of control anyway
			CG_CreateSurfaceDebris(cent, -1, cgs.effects.mShipDestBurning, qfalse);
		}

		if (p_veh_npc->m_iLastFXTime <= cg.time)
		{
			//until we attach it, we need to debounce this
			vec3_t fwd = { 0 }, rt = { 0 }, up = { 0 };
			vec3_t flat = { 0 };
			const float next_fx_delay = 50;
			VectorSet(flat, 0, cent->lerpAngles[1], cent->lerpAngles[2]);
			AngleVectors(flat, fwd, rt, up);
			if (cent->currentState.speed > 0)
			{
				//FIXME: only do this when accelerator is being pressed! (must have a driver?)
				vec3_t org = { 0 };
				qboolean doExhaust = qfalse;
				VectorMA(cent->lerpOrigin, -16, up, org);
				VectorMA(org, -42, fwd, org);
				// Play damage effects.
				//if ( pVehNPC->m_iArmor <= 75 )
				if (p_veh_npc->m_pVehicleInfo->iTrailFX)
				{
					//okay, do normal trail
					trap->FX_PlayEffectID(p_veh_npc->m_pVehicleInfo->iTrailFX, org, fwd, -1, -1, qfalse);
				}
				//=====================================================================
				//EXHAUST FX
				//=====================================================================
				//do exhaust
				if (cent->currentState.eFlags & EF_JETPACK_ACTIVE)
				{
					//cheap way of telling us the vehicle is in "turbo" mode
					doExhaust = p_veh_npc->m_pVehicleInfo->iTurboFX != 0;
				}
				else
				{
					doExhaust = p_veh_npc->m_pVehicleInfo->iExhaustFX != 0;
				}
				if (doExhaust && cent->ghoul2 && !(cent->currentState.powerups & 1 << PW_CLOAKED))
				{
					int fx = 0;

					for (int i = 0; i < MAX_VEHICLE_EXHAUSTS; i++)
					{
						// We hit an invalid tag, we quit (they should be created in order so tough luck if not).
						if (p_veh_npc->m_iExhaustTag[i] == -1)
						{
							break;
						}

						if (cent->currentState.brokenLimbs & 1 << SHIPSURF_DAMAGE_BACK_HEAVY)
						{
							//engine has taken heavy damage
							if (!Q_irand(0, 1))
							{
								//50% chance of not drawing this engine glow this frame
								continue;
							}
						}
						else if (cent->currentState.brokenLimbs & 1 << SHIPSURF_DAMAGE_BACK_LIGHT)
						{
							//engine has taken light damage
							if (!Q_irand(0, 4))
							{
								//20% chance of not drawing this engine glow this frame
								continue;
							}
						}

						if (cent->currentState.eFlags & EF_JETPACK_ACTIVE
							//cheap way of telling us the vehicle is in "turbo" mode
							&& p_veh_npc->m_pVehicleInfo->iTurboFX) //they have a valid turbo exhaust effect to play
						{
							fx = p_veh_npc->m_pVehicleInfo->iTurboFX;
						}
						else
						{
							//play the normal one
							fx = p_veh_npc->m_pVehicleInfo->iExhaustFX;
						}

						if (p_veh_npc->m_pVehicleInfo->type == VH_FIGHTER)
						{
							trap->FX_PlayBoltedEffectID(fx, cent->lerpOrigin, cent->ghoul2, p_veh_npc->m_iExhaustTag[i],
								cent->currentState.number, 0, 0, qtrue);
						}
						else
						{
							//fixme: bolt these too
							mdxaBone_t boltMatrix = { 0 };
							vec3_t bolt_org = { 0 }, bolt_dir = { 0 };

							trap->G2API_GetBoltMatrix(cent->ghoul2, 0, p_veh_npc->m_iExhaustTag[i], &boltMatrix, flat,
								cent->lerpOrigin, cg.time, cgs.game_models, cent->modelScale);

							BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, bolt_org);
							VectorCopy(fwd, bolt_dir); //fixme?

							trap->FX_PlayEffectID(fx, bolt_org, bolt_dir, -1, -1, qfalse);
						}
					}
				}
				//=====================================================================
				//WING TRAIL FX
				//=====================================================================
				//do trail
				//FIXME: not in space!!!
				if (p_veh_npc->m_pVehicleInfo->iTrailFX != 0 && cent->ghoul2)
				{
					mdxaBone_t boltMatrix = { 0 };
					vec3_t get_bolt_angles = { 0 };

					VectorCopy(cent->lerpAngles, get_bolt_angles);
					if (p_veh_npc->m_pVehicleInfo->type != VH_FIGHTER)
					{
						//only fighters use pitch/roll in refent axis
						get_bolt_angles[PITCH] = get_bolt_angles[ROLL] = 0.0f;
					}

					for (int i = 1; i < 5; i++)
					{
						vec3_t bolt_dir = { 0 };
						vec3_t bolt_org = { 0 };
						const int trail_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, va("*trail%d", i));
						// We hit an invalid tag, we quit (they should be created in order so tough luck if not).
						if (trail_bolt == -1)
						{
							break;
						}

						trap->G2API_GetBoltMatrix(cent->ghoul2, 0, trail_bolt, &boltMatrix, get_bolt_angles,
							cent->lerpOrigin, cg.time, cgs.game_models, cent->modelScale);

						BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, bolt_org);
						VectorCopy(fwd, bolt_dir); //fixme?

						trap->FX_PlayEffectID(p_veh_npc->m_pVehicleInfo->iTrailFX, bolt_org, bolt_dir, -1, -1, qfalse);
					}
				}
			}
			//FIXME armor needs to be sent over network
			{
				if (cent->currentState.eFlags & EF_DEAD)
				{
					//just plain dead, use flames
					vec3_t up_1 = { 0, 0, 1 };
					vec3_t bolt_org = { 0 };

					//if ( pVehNPC->m_iDriverTag == -1 )
					{
						//doh!  no tag
						VectorCopy(cent->lerpOrigin, bolt_org);
					}
					trap->FX_PlayEffectID(cgs.effects.mShipDestBurning, bolt_org, up_1, -1, -1, qfalse);
				}
			}
			if (cent->currentState.brokenLimbs)
			{
				if (!Q_irand(0, 5))
				{
					for (int i = SHIPSURF_FRONT; i <= SHIPSURF_LEFT; i++)
					{
						if ((cent->currentState.brokenLimbs & (1 << ((i - SHIPSURF_FRONT) +
							SHIPSURF_DAMAGE_FRONT_HEAVY))))
						{
							//heavy damage, do both effects
							if (p_veh_npc->m_pVehicleInfo->iInjureFX)
							{
								CG_CreateSurfaceSmoke(cent, i, p_veh_npc->m_pVehicleInfo->iInjureFX);
							}
							if (p_veh_npc->m_pVehicleInfo->iDmgFX)
							{
								CG_CreateSurfaceSmoke(cent, i, p_veh_npc->m_pVehicleInfo->iDmgFX);
							}
						}
						else if ((cent->currentState.brokenLimbs & (1 << ((i - SHIPSURF_FRONT) +
							SHIPSURF_DAMAGE_FRONT_LIGHT))))
						{
							//only light damage
							if (p_veh_npc->m_pVehicleInfo->iInjureFX)
							{
								CG_CreateSurfaceSmoke(cent, i, p_veh_npc->m_pVehicleInfo->iInjureFX);
							}
						}
					}
				}
			}
			p_veh_npc->m_iLastFXTime = cg.time + next_fx_delay;
		}
	}
}

/*
===============
CG_Player
===============
*/
int BG_EmplacedView(vec3_t base_angles, vec3_t angles, float* new_yaw, float constraint);

float CG_RadiusForCent(const centity_t* cent)
{
	if (cent->currentState.eType == ET_NPC && cent->currentState.g2radius == G2RADIUS_FAR
		&& cent->currentState.NPC_class != CLASS_VEHICLE)
	{
		return G2RADIUS_FAR_UNITS; // (a script's SET_RENDER_CULL_RADIUS, g_ICARUScb.c)
	}
	if (cent->currentState.eType == ET_NPC)
	{
		if (cent->currentState.NPC_class == CLASS_VEHICLE &&
			cent->m_pVehicle &&
			cent->m_pVehicle->m_pVehicleInfo->g2radius)
		{
			//has override
			return cent->m_pVehicle->m_pVehicleInfo->g2radius;
		}
		if (cent->currentState.g2radius)
		{
			return cent->currentState.g2radius;
		}
	}
	else if (cent->currentState.g2radius)
	{
		return cent->currentState.g2radius;
	}
	return 64.0f;
}

static float cg_vehThirdPersonAlpha = 1.0f;
extern vec3_t cg_crosshairPos;
extern vec3_t cameraCurLoc;

static void CG_CheckThirdPersonAlpha(const centity_t* cent, refEntity_t* legs)
{
	float alpha = 1.0f;
	int set_flags = 0;

	if (cent->m_pVehicle)
	{
		//a vehicle
		if (cg.predictedPlayerState.m_iVehicleNum != cent->currentState.clientNum //not mine
			&& cent->m_pVehicle->m_pVehicleInfo
			&& cent->m_pVehicle->m_pVehicleInfo->cameraOverride
			&& cent->m_pVehicle->m_pVehicleInfo->cameraAlpha) //it has alpha
		{
			//make sure it's not using any alpha
			legs->renderfx |= RF_FORCE_ENT_ALPHA;
			legs->shaderRGBA[3] = 255;
			return;
		}
	}

	if (!cg.renderingThirdPerson)
	{
		return;
	}

	if (cg.predictedPlayerState.m_iVehicleNum)
	{
		//in a vehicle
		if (cg.predictedPlayerState.m_iVehicleNum == cent->currentState.clientNum)
		{
			//this is my vehicle
			if (cent->m_pVehicle
				&& cent->m_pVehicle->m_pVehicleInfo
				&& cent->m_pVehicle->m_pVehicleInfo->cameraOverride
				&& cent->m_pVehicle->m_pVehicleInfo->cameraAlpha)
			{
				//vehicle has auto third-person alpha on
				trace_t trace = { 0 };
				vec3_t dir2_crosshair = { 0 }, end = { 0 };
				VectorSubtract(cg_crosshairPos, cameraCurLoc, dir2_crosshair);
				VectorNormalize(dir2_crosshair);
				VectorMA(cameraCurLoc, cent->m_pVehicle->m_pVehicleInfo->cameraRange * 2.0f, dir2_crosshair, end);
				CG_G2Trace(&trace, cameraCurLoc, vec3_origin, vec3_origin, end, ENTITYNUM_NONE, CONTENTS_BODY);
				if (trace.entityNum == cent->currentState.clientNum
					|| trace.entityNum == cg.predictedPlayerState.clientNum)
				{
					//hit me or the vehicle I'm in
					cg_vehThirdPersonAlpha -= 0.1f * cg.frametime / 50.0f;
					if (cg_vehThirdPersonAlpha < cent->m_pVehicle->m_pVehicleInfo->cameraAlpha)
					{
						cg_vehThirdPersonAlpha = cent->m_pVehicle->m_pVehicleInfo->cameraAlpha;
					}
				}
				else
				{
					cg_vehThirdPersonAlpha += 0.1f * cg.frametime / 50.0f;
					if (cg_vehThirdPersonAlpha > 1.0f)
					{
						cg_vehThirdPersonAlpha = 1.0f;
					}
				}
				alpha = cg_vehThirdPersonAlpha;
			}
			else
			{
				//use the cvar
				//reset this
				cg_vehThirdPersonAlpha = 1.0f;
				//use the cvar
				alpha = cg_thirdPersonAlpha.value;
			}
		}
	}
	else if (cg.predictedPlayerState.clientNum == cent->currentState.clientNum)
	{
		//it's me
		//reset this
		cg_vehThirdPersonAlpha = 1.0f;
		//use the cvar (the aiming camera blends it to fully visible)
		set_flags = RF_FORCE_ENT_ALPHA;
		alpha = CG_CameraBlendAlpha(cg_thirdPersonAlpha.value);
	}

	if (alpha < 1.0f)
	{
		legs->renderfx |= set_flags;
		legs->shaderRGBA[3] = (unsigned char)(alpha * 255.0f);
	}
}

/*
================
CG_GetSelfLegAnimPoint

Based On:  G_GetAnimPoint
================
*/
//Get the point in the leg animation and return a percentage of the current point in the anim between 0 and the total anim length (0.0f - 1.0f)
static float CG_GetSelfLegAnimPoint()
{
	return BG_GetLegsAnimPoint(&cg.predictedPlayerState, cg_entities[cg.predictedPlayerState.clientNum].localAnimIndex);
}

/*
================
CG_GetSelfTorsoAnimPoint

Based On:  G_GetAnimPoint
================
*/
//Get the point in the torso animation and return a percentage of the current point in the anim between 0 and the total anim length (0.0f - 1.0f)
static float CG_GetSelfTorsoAnimPoint()
{
	return BG_GetSelfTorsoAnimPoint(&cg.predictedPlayerState, cg_entities[cg.predictedPlayerState.clientNum].localAnimIndex);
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
		if (cg.predictedPlayerState.legsAnim == BOTH_WALL_RUN_LEFT
			|| cg.predictedPlayerState.legsAnim == BOTH_WALL_RUN_RIGHT
			|| cg.predictedPlayerState.legsAnim == BOTH_WALL_RUN_LEFT_STOP
			|| cg.predictedPlayerState.legsAnim == BOTH_WALL_RUN_RIGHT_STOP
			|| cg.predictedPlayerState.legsAnim == BOTH_WALL_RUN_LEFT_FLIP
			|| cg.predictedPlayerState.legsAnim == BOTH_WALL_RUN_RIGHT_FLIP
			|| cg.predictedPlayerState.legsAnim == BOTH_WALL_FLIP_LEFT
			|| cg.predictedPlayerState.legsAnim == BOTH_WALL_FLIP_RIGHT)
		{
			//Roll moves that look good with eye range
			eye_range = qtrue;
			did_special = qtrue;
		}
		else if (cg_trueroll.integer == 1)
		{
			//Use simple roll for the more complicated rolls
			if (cg.predictedPlayerState.legsAnim == BOTH_FLIP_L
				|| cg.predictedPlayerState.legsAnim == BOTH_ROLL_L)
			{
				//Left rolls
				VectorCopy(cg.refdef.viewangles, eye_angles);
				eye_angles[2] += AngleNormalize180(360 * leg_anim_point);
				AngleNormalize180(eye_angles[2]);
				eye_range = qfalse;
				did_special = qtrue;
			}
			else if (cg.predictedPlayerState.legsAnim == BOTH_FLIP_R
				|| cg.predictedPlayerState.legsAnim == BOTH_ROLL_R)
			{
				//Right rolls
				VectorCopy(cg.refdef.viewangles, eye_angles);
				eye_angles[2] += AngleNormalize180(360 - 360 * leg_anim_point);
				AngleNormalize180(eye_angles[2]);
				eye_range = qfalse;
				did_special = qtrue;
			}
		}
		else
		{
			//You're here because you're using cg_trueroll.integer == 2
			if (cg.predictedPlayerState.legsAnim == BOTH_FLIP_L
				|| cg.predictedPlayerState.legsAnim == BOTH_ROLL_L
				|| cg.predictedPlayerState.legsAnim == BOTH_FLIP_R
				|| cg.predictedPlayerState.legsAnim == BOTH_ROLL_R)
			{
				//Roll animation, lock the eyemovement
				eye_range = qfalse;
				did_special = qtrue;
			}
		}
	}
	else if (cg.predictedPlayerState.legsAnim == BOTH_WALL_RUN_LEFT
		|| cg.predictedPlayerState.legsAnim == BOTH_WALL_RUN_RIGHT
		|| cg.predictedPlayerState.legsAnim == BOTH_WALL_RUN_LEFT_STOP
		|| cg.predictedPlayerState.legsAnim == BOTH_WALL_RUN_RIGHT_STOP
		|| cg.predictedPlayerState.legsAnim == BOTH_WALL_RUN_LEFT_FLIP
		|| cg.predictedPlayerState.legsAnim == BOTH_WALL_RUN_RIGHT_FLIP
		|| cg.predictedPlayerState.legsAnim == BOTH_WALL_FLIP_LEFT
		|| cg.predictedPlayerState.legsAnim == BOTH_WALL_FLIP_RIGHT
		|| cg.predictedPlayerState.legsAnim == BOTH_FLIP_L
		|| cg.predictedPlayerState.legsAnim == BOTH_ROLL_L
		|| cg.predictedPlayerState.legsAnim == BOTH_FLIP_R
		|| cg.predictedPlayerState.legsAnim == BOTH_ROLL_R)
	{
		//you don't want rolling so use cg.refdef.viewangles as the view
		use_ref_def = qtrue;
	}

	//Flips
	if (cg_trueflip.integer)
	{
		if (cg.predictedPlayerState.legsAnim == BOTH_WALL_FLIP_BACK1)
		{
			//Flip moves that look good with the eyemovement locked
			eye_range = qfalse;
			did_special = qtrue;
		}
		else if (cg_trueflip.integer == 1)
		{
			//Use simple flip for the more complicated flips
			if (cg.predictedPlayerState.legsAnim == BOTH_FLIP_F
				|| cg.predictedPlayerState.legsAnim == BOTH_FLIP_F2
				|| cg.predictedPlayerState.legsAnim == BOTH_ROLL_F
				|| cg.predictedPlayerState.legsAnim == BOTH_ROLL_F1
				|| cg.predictedPlayerState.legsAnim == BOTH_ROLL_F2)
			{
				//forward flips
				VectorCopy(cg.refdef.viewangles, eye_angles);
				eye_angles[0] += AngleNormalize180(360 - 360 * leg_anim_point);
				AngleNormalize180(eye_angles[0]);
				eye_range = qfalse;
				did_special = qtrue;
			}
			else if (cg.predictedPlayerState.legsAnim == BOTH_FLIP_B
				|| cg.predictedPlayerState.legsAnim == BOTH_ROLL_B
				|| cg.predictedPlayerState.legsAnim == BOTH_FLIP_BACK1
				|| cg.predictedPlayerState.legsAnim == BOTH_FLIP_BACK2
				|| cg.predictedPlayerState.legsAnim == BOTH_FLIP_BACK3)
			{
				//back flips
				VectorCopy(cg.refdef.viewangles, eye_angles);
				eye_angles[0] += AngleNormalize180(360 * leg_anim_point);
				AngleNormalize180(eye_angles[0]);
				eye_range = qfalse;
				did_special = qtrue;
			}
		}
		else
		{
			//You're here because you're using cg_trueflip.integer = 2
			if (cg.predictedPlayerState.legsAnim == BOTH_FLIP_F
				|| cg.predictedPlayerState.legsAnim == BOTH_FLIP_F2
				|| cg.predictedPlayerState.legsAnim == BOTH_ROLL_F
				|| cg.predictedPlayerState.legsAnim == BOTH_ROLL_F1
				|| cg.predictedPlayerState.legsAnim == BOTH_ROLL_F2
				|| cg.predictedPlayerState.legsAnim == BOTH_FLIP_B
				|| cg.predictedPlayerState.legsAnim == BOTH_ROLL_B
				|| cg.predictedPlayerState.legsAnim == BOTH_FLIP_BACK1
				|| cg.predictedPlayerState.legsAnim == BOTH_FLIP_BACK2
				|| cg.predictedPlayerState.legsAnim == BOTH_FLIP_BACK3)
			{
				//Flip animation and using cg_trueflip.integer = 2, lock the eyemovement
				eye_range = qfalse;
				did_special = qtrue;
			}
		}
	}
	else if (cg.predictedPlayerState.legsAnim == BOTH_WALL_FLIP_BACK1
		|| cg.predictedPlayerState.legsAnim == BOTH_FLIP_F
		|| cg.predictedPlayerState.legsAnim == BOTH_FLIP_F2
		|| cg.predictedPlayerState.legsAnim == BOTH_ROLL_F
		|| cg.predictedPlayerState.legsAnim == BOTH_ROLL_F1
		|| cg.predictedPlayerState.legsAnim == BOTH_ROLL_F2
		|| cg.predictedPlayerState.legsAnim == BOTH_FLIP_B
		|| cg.predictedPlayerState.legsAnim == BOTH_ROLL_B
		|| cg.predictedPlayerState.legsAnim == BOTH_FLIP_BACK1
		|| cg.predictedPlayerState.legsAnim == BOTH_FLIP_BACK2
		|| cg.predictedPlayerState.legsAnim == BOTH_FLIP_BACK3)
	{
		//you don't want flipping so use cg.refdef.viewangles as the view
		use_ref_def = qtrue;
	}

	if (cg_truespin.integer)
	{
		if (cg_truespin.integer == 1)
		{
			//Do a simulated Spin for the more complicated spins
			if (cg.predictedPlayerState.torsoAnim == BOTH_T1_TL_BR
				|| cg.predictedPlayerState.torsoAnim == BOTH_T1__L_BR
				|| cg.predictedPlayerState.torsoAnim == BOTH_T1__L__R
				|| cg.predictedPlayerState.torsoAnim == BOTH_T1_BL_BR
				|| cg.predictedPlayerState.torsoAnim == BOTH_T1_BL__R
				|| cg.predictedPlayerState.torsoAnim == BOTH_T1_BL_TR
				|| cg.predictedPlayerState.torsoAnim == BOTH_T2__L_BR
				|| cg.predictedPlayerState.torsoAnim == BOTH_T2_BL_BR
				|| cg.predictedPlayerState.torsoAnim == BOTH_T2_BL__R
				|| cg.predictedPlayerState.torsoAnim == BOTH_T3__L_BR
				|| cg.predictedPlayerState.torsoAnim == BOTH_T3_BL_BR
				|| cg.predictedPlayerState.torsoAnim == BOTH_T3_BL__R
				|| cg.predictedPlayerState.torsoAnim == BOTH_T4__L_BR
				|| cg.predictedPlayerState.torsoAnim == BOTH_T4_BL_BR
				|| cg.predictedPlayerState.torsoAnim == BOTH_T4_BL__R
				|| cg.predictedPlayerState.torsoAnim == BOTH_T5_TL_BR
				|| cg.predictedPlayerState.torsoAnim == BOTH_T5__L_BR
				|| cg.predictedPlayerState.torsoAnim == BOTH_T5__L__R
				|| cg.predictedPlayerState.torsoAnim == BOTH_T5_BL_BR
				|| cg.predictedPlayerState.torsoAnim == BOTH_T5_BL__R
				|| cg.predictedPlayerState.torsoAnim == BOTH_T5_BL_TR
				|| cg.predictedPlayerState.torsoAnim == BOTH_ATTACK_BACK
				|| cg.predictedPlayerState.torsoAnim == BOTH_CROUCHATTACKBACK1
				|| cg.predictedPlayerState.torsoAnim == BOTH_BUTTERFLY_LEFT
				//This technically has 2 spins and seems to have been labeled wrong
				|| cg.predictedPlayerState.legsAnim == BOTH_FJSS_TR_BL)
			{
				//Left Spins
				VectorCopy(cg.refdef.viewangles, eye_angles);
				eye_angles[1] += AngleNormalize180(360 - 360 * torso_anim_point);
				AngleNormalize180(eye_angles[1]);
				eye_range = qfalse;
				did_special = qtrue;
			}
			else if (cg.predictedPlayerState.torsoAnim == BOTH_T1_BR_BL
				|| cg.predictedPlayerState.torsoAnim == BOTH_T1__R__L
				|| cg.predictedPlayerState.torsoAnim == BOTH_T1__R_BL
				|| cg.predictedPlayerState.torsoAnim == BOTH_T1_TR_BL
				|| cg.predictedPlayerState.torsoAnim == BOTH_T1_BR_TL
				|| cg.predictedPlayerState.torsoAnim == BOTH_T1_BR__L
				|| cg.predictedPlayerState.torsoAnim == BOTH_T2_BR__L
				|| cg.predictedPlayerState.torsoAnim == BOTH_T2_BR_BL
				|| cg.predictedPlayerState.torsoAnim == BOTH_T2__R_BL
				|| cg.predictedPlayerState.torsoAnim == BOTH_T3_BR__L
				|| cg.predictedPlayerState.torsoAnim == BOTH_T3_BR_BL
				|| cg.predictedPlayerState.torsoAnim == BOTH_T3__R_BL
				|| cg.predictedPlayerState.torsoAnim == BOTH_T4_BR__L
				|| cg.predictedPlayerState.torsoAnim == BOTH_T4_BR_BL
				|| cg.predictedPlayerState.torsoAnim == BOTH_T4__R_BL
				|| cg.predictedPlayerState.torsoAnim == BOTH_T5_BR_BL
				|| cg.predictedPlayerState.torsoAnim == BOTH_T5__R__L
				|| cg.predictedPlayerState.torsoAnim == BOTH_T5__R_BL
				|| cg.predictedPlayerState.torsoAnim == BOTH_T5_TR_BL
				|| cg.predictedPlayerState.torsoAnim == BOTH_T5_BR_TL
				|| cg.predictedPlayerState.torsoAnim == BOTH_T5_BR__L
				//This technically has 2 spins
				|| cg.predictedPlayerState.legsAnim == BOTH_BUTTERFLY_RIGHT
				//This technically has 2 spins and seems to have been labeled wrong
				|| cg.predictedPlayerState.legsAnim == BOTH_FJSS_TL_BR)
			{
				//Right Spins
				VectorCopy(cg.refdef.viewangles, eye_angles);
				eye_angles[1] += AngleNormalize180(360 * torso_anim_point);
				AngleNormalize180(eye_angles[1]);
				eye_range = qfalse;
				did_special = qtrue;
			}
		}
		else
		{
			//You're here because you're using cg_truespin.integer == 2
			if (PM_SpinningSaberAnim(cg.predictedPlayerState.torsoAnim)
				&& cg.predictedPlayerState.torsoAnim != BOTH_JUMPFLIPSLASHDOWN1
				&& cg.predictedPlayerState.torsoAnim != BOTH_JUMPFLIPSTABDOWN)
			{
				//Flip animation and using cg_trueflip.integer = 2, lock the eyemovement
				eye_range = qfalse;
				did_special = qtrue;
			}
		}
	}
	else if (PM_SpinningSaberAnim(cg.predictedPlayerState.torsoAnim)
		&& cg.predictedPlayerState.torsoAnim != BOTH_JUMPFLIPSLASHDOWN1
		&& cg.predictedPlayerState.torsoAnim != BOTH_JUMPFLIPSTABDOWN)
	{
		//you don't want spinning so use cg.refdef.viewangles as the view
		use_ref_def = qtrue;
	}
	else if (cg.predictedPlayerState.legsAnim == BOTH_JUMPATTACK6)
	{
		use_ref_def = qtrue;
	}
	else if (cg.predictedPlayerState.legsAnim == BOTH_GRIEVOUS_LUNGE)
	{
		use_ref_def = qtrue;
	}

	//Prevent camera flicker while landing.
	if ((cg.predictedPlayerState.legsAnim == BOTH_LAND1 || cg.predictedPlayerState.legsAnim == BOTH_LAND1_MAUL || cg.predictedPlayerState.legsAnim == BOTH_LAND1_VADER || cg.predictedPlayerState.legsAnim == BOTH_LAND1_YODA)
		|| cg.predictedPlayerState.legsAnim == BOTH_LAND2
		|| cg.predictedPlayerState.legsAnim == BOTH_LAND3
		|| cg.predictedPlayerState.legsAnim == BOTH_LANDBACK1
		|| cg.predictedPlayerState.legsAnim == BOTH_LANDLEFT1
		|| cg.predictedPlayerState.legsAnim == BOTH_LANDRIGHT1)
	{
		use_ref_def = qtrue;
	}

	//Prevent the camera flicker while switching to the saber.
	if ((cg.predictedPlayerState.torsoAnim == BOTH_STAND2TO1 || cg.predictedPlayerState.torsoAnim == BOTH_STAND2TO1_CAL || cg.predictedPlayerState.torsoAnim == BOTH_STAND2TO1_MAUL || cg.predictedPlayerState.torsoAnim == BOTH_STAND2TO1_VADER || cg.predictedPlayerState.torsoAnim == BOTH_STAND2TO1_YODA)
		|| (cg.predictedPlayerState.torsoAnim == BOTH_STAND1TO2 || cg.predictedPlayerState.torsoAnim == BOTH_S1_S6_GRIEV || cg.predictedPlayerState.torsoAnim == BOTH_STAND1TO2_CAL || cg.predictedPlayerState.torsoAnim == BOTH_STAND1TO2_MAUL || cg.predictedPlayerState.torsoAnim == BOTH_STAND1TO2_VADER || cg.predictedPlayerState.torsoAnim == BOTH_STAND1TO2_YODA)
		|| (cg.predictedPlayerState.torsoAnim == BOTH_S1_S7 || cg.predictedPlayerState.torsoAnim == BOTH_S1_S7_CAL || cg.predictedPlayerState.torsoAnim == BOTH_S1_S7_MAUL)
		|| (cg.predictedPlayerState.torsoAnim == BOTH_S7_S1 || cg.predictedPlayerState.torsoAnim == BOTH_S7_S1_MAUL)
		|| (cg.predictedPlayerState.torsoAnim == BOTH_S1_S6 || cg.predictedPlayerState.torsoAnim == BOTH_S1_S6_MAUL)
		|| (cg.predictedPlayerState.torsoAnim == BOTH_S6_S1 || cg.predictedPlayerState.torsoAnim == BOTH_S6_S1_MAUL)
		|| cg.predictedPlayerState.torsoAnim == BOTH_DOOKU_FULLDRAW
		|| cg.predictedPlayerState.torsoAnim == BOTH_DOOKU_SMALLDRAW
		|| cg.predictedPlayerState.torsoAnim == BOTH_SABER_IGNITION
		|| cg.predictedPlayerState.torsoAnim == BOTH_SABER_IGNITION_JFA
		|| cg.predictedPlayerState.torsoAnim == BOTH_SABER_BACKHAND_IGNITION
		|| cg.predictedPlayerState.torsoAnim == BOTH_GRIEVOUS_SABERON)
	{
		use_ref_def = qtrue;
	}

	//special camera view for blue backstab
	if (cg.predictedPlayerState.torsoAnim == BOTH_A2_STABBACK1 || cg.predictedPlayerState.torsoAnim ==
		BOTH_A2_STABBACK1B)
	{
		eye_range = qfalse;
		did_special = qtrue;
	}

	if (cg.predictedPlayerState.torsoAnim == BOTH_JUMPFLIPSLASHDOWN1
		|| cg.predictedPlayerState.torsoAnim == BOTH_JUMPFLIPSTABDOWN)
	{
		eye_range = qfalse;
		did_special = qtrue;
	}

	if (use_ref_def)
	{
		VectorCopy(cg.refdef.viewangles, eye_angles);
	}
	else
	{
		//Movement Roll dampener
		if (!did_special)
		{
			if (!cg_truemoveroll.integer)
			{
				eye_angles[2] = cg.refdef.viewangles[2];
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
				else if (cg_saberlockfov.integer)
				{
					fov = cg_saberlockfov.value;
				}
				else if (cg_oversizedview.integer)
				{
					fov = cg_oversizedview.value;
				}
				else if (cg_undersizedview.integer)
				{
					fov = cg_undersizedview.value;
				}
				else
				{
					fov = cg_fov.value;
				}

				float ang_diff = eye_angles[i] - cg.refdef.viewangles[i];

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
					eye_angles[i] = cg.refdef.viewangles[i];
				}
				AngleNormalize180(eye_angles[i]);
			}
		}
	}
}

extern void* g2HolsterWeaponInstances[WP_NUM_WEAPONS];
void* CG_G2HolsterWeaponInstance(const centity_t* cent, int weapon, qboolean second_saber);

static void ApplyAxisRotation(vec3_t axis[3], const int rot_type, const float value)
{
	//apply matrix rotation to this axis.
	//rotType = type of rotation (PITCH, YAW, ROLL)
	//value = size of rotation in degrees, no action if == 0
	vec3_t result[3] = { 0 }; //The resulting axis
	vec3_t rotation[3] = { 0 }; //rotation matrix

	if (value == 0)
	{
		//no rotation, just return.
		return;
	}

	//init rotation matrix
	switch (rot_type)
	{
	case ROLL: //R_X
		rotation[0][0] = 1;
		rotation[0][1] = 0;
		rotation[0][2] = 0;

		rotation[1][0] = 0;
		rotation[1][1] = cos(value / 360 * (2 * M_PI));
		rotation[1][2] = -sin(value / 360 * (2 * M_PI));

		rotation[2][0] = 0;
		rotation[2][1] = sin(value / 360 * (2 * M_PI));
		rotation[2][2] = cos(value / 360 * (2 * M_PI));
		break;

	case PITCH: //R_Y
		rotation[0][0] = cos(value / 360 * (2 * M_PI));
		rotation[0][1] = 0;
		rotation[0][2] = sin(value / 360 * (2 * M_PI));

		rotation[1][0] = 0;
		rotation[1][1] = 1;
		rotation[1][2] = 0;

		rotation[2][0] = -sin(value / 360 * (2 * M_PI));
		rotation[2][1] = 0;
		rotation[2][2] = cos(value / 360 * (2 * M_PI));
		break;

	case YAW: //R_Z
		rotation[0][0] = cos(value / 360 * (2 * M_PI));
		rotation[0][1] = -sin(value / 360 * (2 * M_PI));
		rotation[0][2] = 0;

		rotation[1][0] = sin(value / 360 * (2 * M_PI));
		rotation[1][1] = cos(value / 360 * (2 * M_PI));
		rotation[1][2] = 0;

		rotation[2][0] = 0;
		rotation[2][1] = 0;
		rotation[2][2] = 1;
		break;

	default:
		Com_Printf("Error:  Bad rotType %i given to ApplyAxisRotation\n", rot_type);
		break;
	}

	//apply rotation
	for (int i = 0; i < 3; i++)
	{
		for (int j = 0; j < 3; j++)
		{
			result[i][j] = rotation[i][0] * axis[0][j] + rotation[i][1] * axis[1][j] + rotation[i][2] * axis[2][j];
		}
	}

	//copy result
	AxisCopy(result, axis);
}

extern stringID_table_t holsterTypeTable[];

static void CG_HolsteredWeaponRender(centity_t* cent, const clientInfo_t* ci, const int holster_type)
{
	refEntity_t ent = { 0 };
	vec3_t axis[3] = { { 0, 0, 0 },{ 0, 0, 0 },{ 0, 0, 0 } };
	vec3_t bolt_org = { 0 };
	mdxaBone_t boltMatrix = { 0 };
	vec3_t pos_offset = { 0, 0, 0 };
	vec3_t ang_offset = { 0, 0, 0 };
	qhandle_t offset_bolt = 0;
	int weapon_type = 0;
	qboolean second_weap = qfalse;
	int boneIndex = HOLSTER_NONE;

	/* Defensive checks */
	if (cent == NULL)
	{
		Com_Printf(S_COLOR_RED "CG_HolsteredWeaponRender: cent is NULL\n");
		return;
	}
	if (ci == NULL)
	{
		Com_Printf(S_COLOR_RED "CG_HolsteredWeaponRender: clientInfo is NULL\n");
		return;
	}
	if (cg.snap == NULL)
	{
		/* If no snapshot, nothing to compare against; bail out */
		return;
	}

	/* If this is the local player in first person and not using True View, don't render holstered weapon */
	if (cent->currentState.number == cg.snap->ps.clientNum &&
		(cg.renderingThirdPerson == qfalse) &&
		(cg_trueguns.integer == 0) &&
		(cg.snap->ps.weapon != WP_SABER))
	{
		return;
	}

	/* Must have a ghoul2 instance to attach the holstered weapon */
	if (!cent->ghoul2)
	{
		return;
	}

	/* debugger override for editing the holster positions */
	if (cg_holsterdebug.integer == holster_type)
	{
		/* debug has been set for this holsterType, use the debug overrides */
		boneIndex = cg_holsterdebug_boneindex.integer;

		/* Parse position override string safely: expect three floats.
		   Check return value of sscanf to avoid ignoring failures (C6031). */
		{
			int rc = sscanf(cg_holsterdebug_posoffset.string, "%f %f %f",
				&pos_offset[0], &pos_offset[1], &pos_offset[2]);
			if (rc != 3)
			{
				/* If parsing failed, keep defaults (0,0,0) and log for debugging */
				Com_Printf(S_COLOR_YELLOW "CG_HolsteredWeaponRender: cg_holsterdebug_posoffset parse returned %d (expected 3)\n", rc);
				pos_offset[0] = pos_offset[1] = pos_offset[2] = 0.0f;
			}
		}

		{
			int rc = sscanf(cg_holsterdebug_angoffset.string, "%f %f %f",
				&ang_offset[0], &ang_offset[1], &ang_offset[2]);
			if (rc != 3)
			{
				Com_Printf(S_COLOR_YELLOW "CG_HolsteredWeaponRender: cg_holsterdebug_angoffset parse returned %d (expected 3)\n", rc);
				ang_offset[0] = ang_offset[1] = ang_offset[2] = 0.0f;
			}
		}
	}
	else
	{
		/* use the model's loaded data for this holsterType */
		boneIndex = ci->holsterData[holster_type].boneIndex;
		VectorCopy(ci->holsterData[holster_type].posOffset, pos_offset);
		VectorCopy(ci->holsterData[holster_type].angOffset, ang_offset);
	}

	if (boneIndex == HOLSTER_NONE)
	{
		/* this weapon isn't set up to be rendered on this player model. */
		return;
	}

	/* Map holster_type to weapon_type and second_weap flag */
	switch (holster_type)
	{
	case HLR_SINGLESABER_1:
		weapon_type = WP_SABER;
		break;
	case HLR_SINGLESABER_2:
		weapon_type = WP_SABER;
		second_weap = qtrue;
		break;
	case HLR_STAFFSABER:
		weapon_type = WP_SABER;
		break;
	case HLR_PISTOL_L:
	case HLR_PISTOL_R:
		weapon_type = WP_BRYAR_PISTOL;
		break;
	case HLR_BLASTER_L:
	case HLR_BLASTER_R:
		weapon_type = WP_BLASTER;
		break;
	case HLR_BRYARPISTOL_L:
	case HLR_BRYARPISTOL_R:
		weapon_type = WP_BRYAR_OLD;
		break;
	case HLR_BOWCASTER:
		weapon_type = WP_BOWCASTER;
		break;
	case HLR_ROCKET_LAUNCHER:
		weapon_type = WP_ROCKET_LAUNCHER;
		break;
	case HLR_DEMP2:
		weapon_type = WP_DEMP2;
		break;
	case HLR_CONCUSSION:
		weapon_type = WP_CONCUSSION;
		break;
	case HLR_REPEATER:
		weapon_type = WP_REPEATER;
		break;
	case HLR_Z6:
		weapon_type = WP_Z6_ROTARY_CANNON;
		break;
	case HLR_FLECHETTE:
		weapon_type = WP_FLECHETTE;
		break;
	case HLR_DISRUPTOR:
		weapon_type = WP_DISRUPTOR;
		break;
	default:
		Com_Printf("Unknown weaponType for holsterType %i in CG_HolsteredWeaponRender.\n", holster_type);
		return;
	}

	/* set offsetBolt based on boneIndex */
	switch (boneIndex)
	{
	case HOLSTER_UPPERBACK:
		offset_bolt = 2; /* 2 = jetpack tag position */
		break;
	case HOLSTER_LOWERBACK:
		offset_bolt = ci->bolt_llumbar; /* use lower lumbar bone */
		break;
	case HOLSTER_LEFTHIP:
		offset_bolt = ci->bolt_lfemurYZ; /* use left hip bone */
		break;
	case HOLSTER_RIGHTHIP:
		offset_bolt = ci->bolt_rfemurYZ; /* use right hip bone */
		break;
	default:
		Com_Printf("Unknown offsetBolt for boneIndex %i in CG_HolsteredWeaponRender.\n", boneIndex);
		return;
	}

	/* Retrieve bolt matrix for the specified bolt on the ghoul2 instance.
	   If the call fails or returns invalid data, bail out gracefully. */
	trap->G2API_GetBoltMatrix(cent->ghoul2, 0, offset_bolt, &boltMatrix,
		cent->turAngles, cent->lerpOrigin, cg.time,
		cgs.game_models, cent->modelScale);

	/* Extract bolt origin and orientation vectors from the matrix */
	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, bolt_org);

	BG_GiveMeVectorFromMatrix(&boltMatrix, POSITIVE_X, axis[0]);   /* left/right */
	BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Z, axis[1]);   /* forward/back */
	BG_GiveMeVectorFromMatrix(&boltMatrix, POSITIVE_Y, axis[2]);   /* up/down */

	/* Zero the render entity and prepare it */
	memset(&ent, 0, sizeof ent);

	/* Apply positional offsets in bolt-local axes */
	VectorMA(bolt_org, pos_offset[0], axis[0], bolt_org);
	VectorMA(bolt_org, pos_offset[1], axis[1], bolt_org);
	VectorMA(bolt_org, pos_offset[2], axis[2], bolt_org);

	/* Configure the initial rotational axis for the entity from bolt axes */
	VectorCopy(axis[1], ent.axis[0]);
	VectorScale(axis[0], -1.0f, ent.axis[1]); /* reversed since this is a right-hand rule system */
	VectorCopy(axis[2], ent.axis[2]);

	/* Apply configured angular offsets (degrees) to the entity axis */
	ApplyAxisRotation(ent.axis, PITCH, ang_offset[PITCH]);
	ApplyAxisRotation(ent.axis, YAW, ang_offset[YAW]);
	ApplyAxisRotation(ent.axis, ROLL, ang_offset[ROLL]);

	VectorCopy(bolt_org, ent.origin);
	VectorCopy(bolt_org, ent.oldorigin);

	/* Lit like the body it hangs on, and the body's shadow settings too (as SP cg_holster.cpp): a volumetric
	   shadow (cg_shadows 2) reaches down to shadowPlane, which left at 0 (the world's origin height) cast the
	   weapon's shadow far off on any floor above or below that. */
	VectorCopy(cent->lerpOrigin, ent.lightingOrigin);
	ent.renderfx = (cent->bodyShadowRenderfx & (RF_THIRD_PERSON | RF_SHADOW_PLANE | RF_SHADOW_ONLY)) | RF_LIGHTING_ORIGIN;
	ent.shadowPlane = cent->bodyShadowPlane;

	/* Attach the ghoul2 weapon instance to the render entity.
	   CG_G2HolsterWeaponInstance may return NULL; handle that gracefully. */
	ent.ghoul2 = CG_G2HolsterWeaponInstance(cent, weapon_type, second_weap);

	if (!ent.ghoul2)
	{
		/* Nothing to render if we couldn't obtain a weapon instance */
		return;
	}

	/* If the player is cloaked, use the cloaked shader for the holstered weapon */
	if ((cent->currentState.powerups & (1 << PW_CLOAKED)) != 0)
	{
		ent.customShader = cgs.media.cloakedShader;
	}

	/* Submit the entity to the renderer */
	trap->R_AddRefEntityToScene(&ent);
}

//Defines for the ghoul2 model indexes
#define		G2MODEL_SABER_HOLSTERED			4
#define		G2MODEL_SABER2_HOLSTERED		5
#define		G2MODEL_STAFF_HOLSTERED			6
#define		G2MODEL_BLASTER_HOLSTERED		7
#define		G2MODEL_BLASTER2_HOLSTERED		8
#define		G2MODEL_LAUNCHER_HOLSTERED		9
#define		G2MODEL_GOLAN_HOLSTERED			10
#define		SABERBLASTER_HIP_HOLSTERED		(WP_NUM_WEAPONS + 1) // SS_BLASTER (2026-10-14): blaster2_holstered marker

// A gun bolted to a holster tag (2026-11-18, DH: a gun bought in the shop was drawn as the stock gun once he put it
// away): the look the player uses on that weapon (cg_weapons.c CG_G2HolsterBoltInstance, the shop's "wvlooks"), not
// the look of the gun in his hand. When the look changes (a gun bought, a bot's gun) the tag's model is copied again.
void* CG_G2HolsterBoltInstance(const centity_t* cent, int weapon);
static void* cg_holsterBolted[MAX_GENTITIES][4]; // the model on each tag: right hip, left hip, back, golan

static void CG_HolsterBoltCheck(centity_t* cent, const int slot, const int g2_index, const int weapon, int* state)
{
	const int num = cent->currentState.number;
	void* want = NULL;

	if (num < 0 || num >= MAX_GENTITIES)
	{
		return;
	}
	if (!*state || weapon <= WP_NONE || weapon >= WP_NUM_WEAPONS)
	{
		cg_holsterBolted[num][slot] = NULL;
		return;
	}
	want = CG_G2HolsterBoltInstance(cent, weapon);
	if (cg_holsterBolted[num][slot] && cg_holsterBolted[num][slot] != want)
	{
		// another look now: take the old gun off, the code below bolts the new one this frame
		if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, g2_index))
		{
			trap->G2API_RemoveGhoul2Model(&cent->ghoul2, g2_index);
		}
		*state = 0;
		cg_holsterBolted[num][slot] = NULL;
		return;
	}
	cg_holsterBolted[num][slot] = want;
}

// SS_BLASTER is Kyle Katarn's style only (game: G_SaberBlasterKyleModel, g_active.c): his model folders contain "kyle".
// Only he carries the style's bryar pistol on the left hip (as MD9 MP; Jace 2026-10-29)
static qboolean CG_SaberBlasterKyleModel(const clientInfo_t* ci)
{
	char model[MAX_QPATH] = { 0 };
	Q_strncpyz(model, ci->modelName, sizeof model);
	Q_strlwr(model);
	// Cal Kestis too (item 373, DH 2026-11-15): cal_kestis*, cal_survivor, cal_inquisitor, cal_jacket, jedi_cal
	return strstr(model, "kyle") || strstr(model, "kestis") || strstr(model, "jedi_cal")
		|| !Q_strncmp(model, "cal_", 4) || strstr(model, "/cal_") ? qtrue : qfalse;
}

// SS_BLASTER (2026-10-14): the blaster saber style holds a bryar pistol in the left hand (visual only): the left hand
// pistol instance (bolted to *l_hand) goes into ghoul2 slot 2, which single saber users do not use
static void CG_SaberBlasterPistolUpdate(centity_t* cent, const clientInfo_t* ci)
{
	if (!cent->ghoul2 || !ci)
	{
		return;
	}
	if (cent->currentState.weapon != WP_SABER)
	{
		// the weapon change code clears slot 2 itself
		cent->saberBlasterPistol = qfalse;
		return;
	}
	if (cent->currentState.eFlags2 & EF2_SCEPTER)
	{
		// Ragnos' scepter has her left hand (CG_ScepterUpdate): no pistol, and one still there goes (2026-10-23)
		if (cent->saberBlasterPistol && !cent->scepterModel && !ci->saber[1].model[0]
			&& trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 2))
		{
			trap->G2API_RemoveGhoul2Model(&cent->ghoul2, 2);
		}
		cent->saberBlasterPistol = qfalse;
		return;
	}
	if (cent->currentState.fireflag == SS_BLASTER
		&& cent->currentState.saberHolstered != 2 // SS_BLASTER (Jace 2026-10-29): saber off = pistol holstered
		&& !ci->saber[1].model[0]
		&& !(cent->currentState.eFlags & EF_DEAD))
	{
		if (!trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 2))
		{
			void* pistol = CG_G2WeaponInstance2(cent, WP_BRYAR_PISTOL);

			if (!pistol)
			{
				return;
			}
			trap->G2API_CopySpecificGhoul2Model(pistol, 0, cent->ghoul2, 2);
		}
		cent->saberBlasterPistol = qtrue;
	}
	else if (cent->saberBlasterPistol)
	{
		if (!ci->saber[1].model[0] && trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 2))
		{
			trap->G2API_RemoveGhoul2Model(&cent->ghoul2, 2);
		}
		cent->saberBlasterPistol = qfalse;
	}
}

// SS_BLASTER gun arm (2026-11-16, item 404): the saber anims hold the left hand open, so the pistol sat sideways and the
// shot played the force lightning cast. The left arm takes BOTH_ATTACK_DUAL's left arm (a pistol held straight out, made
// for a gun in the left hand) on its lhumerus bone: straight out while a shot / charge anim runs (the body plays its legs
// anim then, BG_SaberBlasterTorsoAnim) and a moment after, lowered in front of him (an lhumerus angle) otherwise. None
// while the body's own anim needs the arm (knockdown, roll, flip, saberlock, reload, death)
#define SABERBLASTER_AIM_HOLD	1500		// ms the arm stays out after a shot (DH: 1-2 s)
#define SABERBLASTER_ARM_RELEASE	400		// ms the arm / body blend back down / into the torso anim
#define SABERBLASTER_ARM_LOW	50.0f	// lhumerus angle of the low pose
extern qboolean BG_InKnockDown(int anim);
// a bone that had its own pose blends into the torso's anim: the lower_lumbar anim copied onto it, frame for frame
// (item 404), so freeing the bone afterwards does not show
static void CG_SaberBlasterBoneToTorso(centity_t* cent, const char* bone, const int blend)
{
	float current_frame = 0.0f;
	float anim_speed = 1.0f;
	int start_frame = 0;
	int end_frame = 0;
	int flags = 0;

	if (trap->G2API_GetBoneAnim(cent->ghoul2, "lower_lumbar", cg.time, &current_frame, &start_frame, &end_frame, &flags,
		&anim_speed, NULL, 0) && end_frame > start_frame)
	{
		trap->G2API_SetBoneAnim(cent->ghoul2, 0, bone, start_frame, end_frame, flags | BONE_ANIM_BLEND, anim_speed, cg.time,
			current_frame, blend);
	}
	else
	{
		trap->G2API_SetBoneAnim(cent->ghoul2, 0, bone, 0, 1, 0, 0, cg.time, -1, 0);
	}
}

static void CG_SaberBlasterFreeArm(centity_t* cent)
{
	vec3_t zero = { 0.0f, 0.0f, 0.0f };
	// flags 0 first, so the bone can go (as the broken arm code does)
	trap->G2API_SetBoneAngles(cent->ghoul2, 0, "lhumerus", zero, 0, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, cgs.game_models,
		0, cg.time);
	trap->G2API_SetBoneAnim(cent->ghoul2, 0, "lhumerus", 0, 1, 0, 0, cg.time, -1, 0);
	trap->G2API_RemoveBone(cent->ghoul2, "lhumerus", 0);
}

static void CG_SaberBlasterArmPose(centity_t* cent) // not const: the Ghoul2 calls take the instance
{
	const entityState_t* es = &cent->currentState;
	const playerState_t* ps = &cg.predictedPlayerState;
	const qboolean local = es->number == ps->clientNum ? qtrue : qfalse;
	const int charge_start = local ? ps->weaponChargeTime : es->constantLight;
	int state = 0;
	int frame = 0;

	if (cent->saberBlasterPistol && cent->ghoul2 && !(es->eFlags & EF_DEAD)
		&& cent->localAnimIndex >= 0 && cent->localAnimIndex < MAX_ANIM_FILES && bgAllAnims[cent->localAnimIndex].anims
		&& BG_AnimSetIsHumanoidLike(cent->localAnimIndex)
		&& !es->brokenLimbs
		&& !BG_InKnockDown(es->legsAnim) && !BG_InKnockDown(es->torsoAnim)
		&& !PM_FlippingAnim(es->legsAnim)
		&& !PM_InSaberLock(es->torsoAnim)
		&& es->torsoAnim != BOTH_RELOAD
		&& !(BG_InAnimRange(es->legsAnim, BOTH_ROLL_F, BOTH_ROLL_R))
		&& es->legsAnim != BOTH_ROLL_F1 && es->legsAnim != BOTH_ROLL_F2
		&& es->saberMove <= LS_READY // swings, parries, blocks: the body's own anims, the arm only idle or shooting (DH)
		&& !(es->ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK))
	{
		const animation_t* anim = &bgAllAnims[cent->localAnimIndex].anims[BOTH_ATTACK_DUAL];
		if (anim->numFrames > 0)
		{
			frame = anim->firstFrame + anim->numFrames / 2;
			// a shot anim stays the torso anim after its timer: a new one (anim or restart flip) aims, a charge aims while held
			const int torso_key = es->torsoAnim | (es->torsoFlip ? 0x10000 : 0);
			if (BG_SaberBlasterAimAnim(es->torsoAnim, es->weapon, es->fireflag, charge_start)
				&& (torso_key != cent->saberBlasterTorsoKey || es->torsoAnim == BOTH_FORCEGRIP_HOLD))
			{
				cent->saberBlasterAimUntil = cg.time + SABERBLASTER_AIM_HOLD;
			}
			cent->saberBlasterTorsoKey = torso_key;
			// SJE 2026-12-02: the arm only comes out to aim (a shot, a charge); the low pose (1) is no longer used: the
			// body's own anims (stand, walk, run) hold the pistol like the other styles. As SP
			state = cg.time < cent->saberBlasterAimUntil ? 2 : 0;
		}
	}

	if (!state)
	{
		cent->saberBlasterAimUntil = 0; // a swing / knockdown cuts the aim short
	}
	if (!cent->ghoul2)
	{
		cent->saberBlasterArmState = 0;
		return;
	}
	if (cent->saberBlasterArmState == 3 && !state)
	{
		// blending back to the body's anim (DH: no snap): the bone goes once the blend is done
		if (cg.time >= cent->saberBlasterArmTime + SABERBLASTER_ARM_RELEASE)
		{
			cent->saberBlasterArmState = 0;
			CG_SaberBlasterFreeArm(cent);
		}
		return;
	}
	if (state == cent->saberBlasterArmState
		&& (!state || cg.time - cent->saberBlasterArmTime < 1000))
	{
		return; // set already (set again now and then: the ghoul2 instance can be made anew)
	}
	const int old_state = cent->saberBlasterArmState == 3 ? 0 : cent->saberBlasterArmState;
	cent->saberBlasterArmState = state;
	cent->saberBlasterArmTime = cg.time;
	if (!state)
	{
		// the arm blends into the torso's own anim (a copy of it on lhumerus), then the bone is freed (state 3)
		vec3_t zero = { 0.0f, 0.0f, 0.0f };
		CG_SaberBlasterBoneToTorso(cent, "lhumerus", SABERBLASTER_ARM_RELEASE);
		trap->G2API_SetBoneAngles(cent->ghoul2, 0, "lhumerus", zero, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z,
			cgs.game_models, SABERBLASTER_ARM_RELEASE, cg.time);
		cent->saberBlasterArmState = 3;
		return;
	}
	const int blend = state == 2 ? SABERBLASTER_AIM_RAISE : SABERBLASTER_ARM_RELEASE;
	vec3_t angles = { 0.0f, 0.0f, state == 2 ? 0.0f : SABERBLASTER_ARM_LOW };
	if (!old_state || state == old_state)
	{
		trap->G2API_SetBoneAnim(cent->ghoul2, 0, "lhumerus", frame, frame + 1, BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
			1.0f, cg.time, (float)frame, blend);
	}
	trap->G2API_SetBoneAngles(cent->ghoul2, 0, "lhumerus", angles, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
		NEGATIVE_Z, cgs.game_models, state == old_state ? 0 : blend, cg.time);
}

// SS_BLASTER charged shot (2026-10-31): the bryar's charge glow on the left hand pistol's muzzle while walk + dash are
// held past SABERBLASTER_CHARGE_START (the arm out in BOTH_FORCEGRIP_HOLD), growing to full at
// SABERBLASTER_CHARGE_FULL. The hold start is ps.weaponChargeTime - entityState constantLight for other clients
static void CG_SaberBlasterChargeGlow(centity_t* cent) // not const: the Ghoul2 calls take the instance
{
	const playerState_t* ps = &cg.predictedPlayerState;
	const qboolean local = cent->currentState.number == ps->clientNum ? qtrue : qfalse;
	const int start = local ? ps->weaponChargeTime : cent->currentState.constantLight;
	const int torso = local ? ps->torsoAnim : cent->currentState.torsoAnim;
	mdxaBone_t bolt = { 0 };
	addspriteArgStruct_t fxSArgs = { 0 };
	vec3_t flash = { 0 };

	if (!cent->saberBlasterPistol || !cent->ghoul2 || start <= 0
		|| torso != BOTH_FORCEGRIP_HOLD && !PM_InSaberLock(torso) // the charge, or the saberlock shot's charge
		|| !trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 2))
	{
		return;
	}
	float val = PM_InSaberLock(torso)
		? (float)(cg.time - start) / (float)SABERBLASTER_LOCK_CHARGE
		: (float)(cg.time - start - SABERBLASTER_CHARGE_START) / (float)(SABERBLASTER_CHARGE_FULL - SABERBLASTER_CHARGE_START);
	if (val < 0.0f)
	{
		val = 0.0f;
	}
	else if (val > 1.0f)
	{
		val = 1.0f;
	}
	if (local)
	{
		CGCam_Shake(val >= 1.0f ? 0.2f : val * val * 0.6f, 100);
	}
	if (!trap->G2API_GetBoltMatrix(cent->ghoul2, 2, 0, &bolt, cent->turAngles, cent->lerpOrigin,
		cg.time, cgs.game_models, cent->modelScale))
	{
		return;
	}
	BG_GiveMeVectorFromMatrix(&bolt, ORIGIN, flash);
	CG_RegisterWeapon(WP_BRYAR_PISTOL); // cgs.media.bryarFrontFlash

	val = 0.3f + val * 0.7f + Q_flrand(0.0f, 1.0f) * 0.5f;
	VectorCopy(flash, fxSArgs.origin);
	VectorClear(fxSArgs.vel);
	VectorClear(fxSArgs.accel);
	fxSArgs.scale = 3.0f * val;
	fxSArgs.dscale = 0.0f;
	fxSArgs.sAlpha = 0.7f;
	fxSArgs.eAlpha = 0.7f;
	fxSArgs.rotation = Q_flrand(0.0f, 1.0f) * 360.0f;
	fxSArgs.bounce = 0.0f;
	fxSArgs.life = 1.0f;
	fxSArgs.shader = cgs.media.bryarFrontFlash;
	fxSArgs.flags = 0x08000000; // as the bryar's own charge glow (cg_weapons.c)
	trap->FX_AddSprite(&fxSArgs);
}

// Ragnos' scepter (2026-10-23): EF2_SCEPTER (the Possessed Tavion bot, game/ai_main.c) puts SP's WP_SCEPTER model in her
// left hand, in ghoul2 slot 2, which single saber users do not use (bolted to *l_hand, bolt 1, like the left hand
// pistol). Its effects are SP's, on the scepter's tip ("*flash"): beam_warmup when BOTH_SCEPTER_START begins,
// slam_warmup when BOTH_TAVION_SCEPTERGROUND begins, and the beam while BOTH_SCEPTER_HOLD plays (SP looped it on the
// tip from the start of the hold to its end; here it is kept going 300 ms at a time, so it stops with the hold).
// The server does the damage, the slam and impact effects and the sounds.

// the scepter model: SP's WP_SCEPTER world model, models/weapons2/sith_scepter/sith_scepter_w.glm (its *weapon and *flash
// tags are the handle and the tip). weapons.dat's sith_scepter.md3 is the first person (view) model: an .md3 is not a
// Ghoul2 model, so it can't be bolted to her hand or carry the beam effects (MP's rule, as for every weapon: the world
// model is the .md3's name with _w.glm). If that file is not there, the scepter folders are searched for a .glm, a
// world model (_w) before others, never sith_scepter_only.glm (an unused model on its own skeleton) (2026-10-24)
static const char* CG_ScepterModelPath(void)
{
	static char path[MAX_QPATH];
	static qboolean searched = qfalse;
	static const char* const worldModel = "models/weapons2/sith_scepter/sith_scepter_w.glm";
	char list[4096] = { 0 };
	char dirList[8192] = { 0 };
	fileHandle_t f = 0;

	if (searched)
	{
		return path[0] ? path : NULL;
	}
	searched = qtrue;
	path[0] = '\0';

	if (trap->FS_Open(worldModel, &f, FS_READ) > 0)
	{
		Q_strncpyz(path, worldModel, sizeof path);
	}
	if (f)
	{
		trap->FS_Close(f);
	}

	for (int pass = 0; pass < 2 && !path[0]; pass++)
	{
		const int numDirs = pass ? trap->FS_GetFileList("models/weapons2", "/", dirList, sizeof dirList) : 1;
		const char* dirName = dirList;

		for (int d = 0; d < numDirs && !path[0]; d++)
		{
			char dir[MAX_QPATH] = { 0 };

			if (pass)
			{
				const char* name = dirName;
				dirName += strlen(dirName) + 1;
				if (!Q_stristr(name, "scepter") || !Q_stricmp(name, "sith_scepter"))
				{
					continue; // sith_scepter itself was the first pass
				}
				Com_sprintf(dir, sizeof dir, "models/weapons2/%s", name);
			}
			else
			{
				Q_strncpyz(dir, "models/weapons2/sith_scepter", sizeof dir);
			}

			const int numFiles = trap->FS_GetFileList(dir, ".glm", list, sizeof list);
			const char* file = list;
			const char* pick = NULL;
			int pickScore = -1;

			for (int i = 0; i < numFiles; i++, file += strlen(file) + 1)
			{
				if (Q_stristr(file, "_only"))
				{
					continue;
				}
				const int score = (Q_stristr(file, "_w.glm") ? 2 : 0) + (Q_stristr(file, "scepter") ? 1 : 0);
				if (score > pickScore)
				{
					pick = file;
					pickScore = score;
				}
			}
			if (pick)
			{
				Com_sprintf(path, sizeof path, "%s/%s", dir, pick);
			}
		}
	}

	if (path[0])
	{
		trap->Print("sith_scepter: %s\n", path);
		return path;
	}
	trap->Print(S_COLOR_YELLOW "sith_scepter: no scepter model found (%s)\n", worldModel);
	return NULL;
}

static void* cg_scepterG2 = NULL;
static qboolean cg_scepterTried = qfalse;
static int cg_scepterFlashBolt = -1;
static int cg_scepterFxBeamWarmup = 0;
static int cg_scepterFxBeam = 0;
static int cg_scepterFxSlamWarmup = 0;

static void* CG_ScepterInstance(void)
{
	if (!cg_scepterTried)
	{
		cg_scepterTried = qtrue;
		const char* model = CG_ScepterModelPath();
		if (model)
		{
			trap->G2API_InitGhoul2Model(&cg_scepterG2, model, 0, 0, 0, 0, 0);
		}
		if (cg_scepterG2)
		{
			trap->G2API_SetBoltInfo(cg_scepterG2, 0, 1); // the player model's *l_hand
			cg_scepterFlashBolt = trap->G2API_AddBolt(cg_scepterG2, 0, "*flash");
		}
		cg_scepterFxBeamWarmup = trap->FX_RegisterEffect("scepter/beam_warmup.efx");
		cg_scepterFxBeam = trap->FX_RegisterEffect("scepter/beam.efx");
		cg_scepterFxSlamWarmup = trap->FX_RegisterEffect("scepter/slam_warmup.efx");
	}
	return cg_scepterG2;
}

void CG_ScepterShutdown(void)
{
	if (cg_scepterG2)
	{
		trap->G2API_CleanGhoul2Models(&cg_scepterG2);
	}
	cg_scepterG2 = NULL;
	cg_scepterTried = qfalse;
	cg_scepterFlashBolt = -1;
	cg_scepterFxBeamWarmup = cg_scepterFxBeam = cg_scepterFxSlamWarmup = 0;
}

// the beam: SP loops scepter/beam.efx on the scepter's tip, along the staff. Here it is aimed where she looks (her
// view follows her enemy, and the server's damage aims the same way, bot_scepter_bolt), because MD's hold anim
// points the staff up and away in MP (DH 2026-10-24). beam.efx draws along -axis[1]; it is replayed every 45 ms, as
// its own 50 ms repeat with 50 ms lines
static void CG_ScepterBeam(centity_t* cent)
{
	mdxaBone_t bolt = { 0 };
	vec3_t tip = { 0 }, eye = { 0 }, fwd = { 0 }, end = { 0 }, dir = { 0 };
	matrix3_t axis = { 0 };
	trace_t tr = { 0 };

	if (cg.time < cent->scepterFxTime)
	{
		return;
	}
	cent->scepterFxTime = cg.time + 45;

	if (!trap->G2API_GetBoltMatrix(cent->ghoul2, 2, cg_scepterFlashBolt, &bolt, cent->turAngles, cent->lerpOrigin,
		cg.time, cgs.game_models, cent->modelScale))
	{
		return;
	}
	BG_GiveMeVectorFromMatrix(&bolt, ORIGIN, tip);

	VectorCopy(cent->lerpOrigin, eye);
	eye[2] += DEFAULT_VIEWHEIGHT;
	AngleVectors(cent->lerpAngles, fwd, NULL, NULL);
	VectorMA(eye, 2048.0f, fwd, end);
	CG_Trace(&tr, eye, NULL, NULL, end, cent->currentState.number, MASK_SHOT);
	VectorSubtract(tr.endpos, tip, dir);
	if (VectorNormalize(dir) < 1.0f)
	{
		VectorCopy(fwd, dir);
	}

	VectorScale(dir, -1.0f, axis[1]);
	PerpendicularVector(axis[0], axis[1]);
	CrossProduct(axis[0], axis[1], axis[2]);
	trap->FX_PlayEntityEffectID(cg_scepterFxBeam, tip, axis, -1, -1, -1, -1);
}

static void CG_ScepterEffects(centity_t* cent)
{
	const int anim = cent->currentState.torsoAnim;

	if (cent->scepterFxTime > cg.time + 60000)
	{
		// cg.time restarted (new map)
		cent->scepterFxTime = 0;
	}

	if (anim == cent->scepterAnim)
	{
		if (anim == BOTH_SCEPTER_HOLD && cg_scepterFlashBolt >= 0 && cg_scepterFxBeam)
		{
			CG_ScepterBeam(cent);
		}
		return;
	}
	cent->scepterAnim = anim;
	cent->scepterFxTime = 0;

	if (cg_scepterFlashBolt < 0)
	{
		return;
	}

	// SP: the warmups play once on the tip; the beam plays for the whole hold (CG_ScepterBeam)
	if (anim == BOTH_SCEPTER_START && cg_scepterFxBeamWarmup)
	{
		trap->FX_PlayBoltedEffectID(cg_scepterFxBeamWarmup, cent->lerpOrigin, cent->ghoul2, cg_scepterFlashBolt,
			cent->currentState.number, 2, 0, qtrue);
	}
	else if (anim == BOTH_TAVION_SCEPTERGROUND && cg_scepterFxSlamWarmup)
	{
		trap->FX_PlayBoltedEffectID(cg_scepterFxSlamWarmup, cent->lerpOrigin, cent->ghoul2, cg_scepterFlashBolt,
			cent->currentState.number, 2, 0, qtrue);
	}
	else if (anim == BOTH_SCEPTER_HOLD && cg_scepterFxBeam)
	{
		CG_ScepterBeam(cent);
	}
}

/*
SP's SET_ADDLHANDBOLT_MODEL / SET_ADDRHANDBOLT_MODEL in MP (2026-11-19, DH: Kyle's comlink in artus_mine's intro):
an NPC's s.bolt2 is the model's index (+ HANDMODEL_LEFT for the left hand, g_ICARUScb.c Q3_SetHandModel). It goes
in model slot 2 (as Ragnos' scepter), bolted to that hand, unless something else holds slot 2. Not on the dead (a
dead one's bolt2 is his weapon, g_combat.c).
*/
#define HANDMODEL_LEFT 512
static void* cg_handG2[MAX_MODELS];
static char cg_handG2Name[MAX_MODELS][MAX_QPATH];
static int cg_handModelValue[MAX_GENTITIES];
static void* cg_handModelOwner[MAX_GENTITIES];

static void CG_HandModelUpdate(centity_t* cent, const clientInfo_t* ci)
{
	const int num = cent->currentState.number;
	int value = 0, model = 0, bolt = 0;

	if (!cent->ghoul2 || !ci || num < 0 || num >= MAX_GENTITIES)
	{
		return;
	}
	value = cent->currentState.eType == ET_NPC && !(cent->currentState.eFlags & EF_DEAD)
		? cent->currentState.bolt2 & (2 * HANDMODEL_LEFT - 1) : 0;
	model = value & (HANDMODEL_LEFT - 1);

	if (cg_handModelOwner[num] != cent->ghoul2)
	{
		// a new model instance: nothing of ours in it
		cg_handModelOwner[num] = cent->ghoul2;
		cg_handModelValue[num] = 0;
	}
	if (cg_handModelValue[num] && cg_handModelValue[num] != value)
	{
		// it changed or went: ours out of slot 2
		if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 2))
		{
			trap->G2API_RemoveGhoul2Model(&cent->ghoul2, 2);
		}
		cg_handModelValue[num] = 0;
	}
	if (!model || model >= MAX_MODELS)
	{
		return;
	}
	bolt = value & HANDMODEL_LEFT ? ci->bolt_lhand : ci->bolt_rhand;
	if (bolt < 0 || trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 2))
	{
		return; // (ours is there, or something else has the slot)
	}

	{
		const char* name = CG_ConfigString(CS_MODELS + model);

		if (!name || !name[0])
		{
			return;
		}
		if (Q_stricmp(cg_handG2Name[model], name))
		{
			// (a model index of an earlier map)
			if (cg_handG2[model])
			{
				trap->G2API_CleanGhoul2Models(&cg_handG2[model]);
			}
			cg_handG2[model] = NULL;
			Q_strncpyz(cg_handG2Name[model], name, sizeof cg_handG2Name[model]);
			if (Q_stristr(name, ".glm"))
			{
				trap->G2API_InitGhoul2Model(&cg_handG2[model], name, 0, 0, 0, 0, 0);
			}
		}
		if (!cg_handG2[model])
		{
			return;
		}
	}
	trap->G2API_CopySpecificGhoul2Model(cg_handG2[model], 0, cent->ghoul2, 2);
	trap->G2API_SetBoltInfo(cent->ghoul2, 2, bolt);
	cg_handModelValue[num] = value;
}

static void CG_ScepterUpdate(centity_t* cent, const clientInfo_t* ci)
{
	if (!cent->ghoul2 || !ci)
	{
		return;
	}

	if (cent->currentState.weapon != WP_SABER)
	{
		// the weapon change code clears slot 2 itself (and the dual pistols use it)
		cent->scepterModel = qfalse;
		cent->scepterAnim = 0;
		return;
	}

	if (cent->currentState.eFlags2 & EF2_SCEPTER
		&& !ci->saber[1].model[0]
		&& !(cent->currentState.eFlags & EF3_DUAL_WEAPONS)
		&& !cent->saberBlasterPistol)
	{
		const qboolean inSlot = trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 2) ? qtrue : qfalse;

		if (!inSlot || !cent->scepterModel)
		{
			void* scepter = NULL;

			if (inSlot)
			{
				// slot 2 has something else in it
				return;
			}
			scepter = CG_ScepterInstance();
			if (!scepter)
			{
				return;
			}
			trap->G2API_CopySpecificGhoul2Model(scepter, 0, cent->ghoul2, 2);
			cent->scepterModel = qtrue;
			cent->scepterAnim = 0;
		}
		CG_ScepterEffects(cent);
	}
	else if (cent->scepterModel)
	{
		if (!ci->saber[1].model[0] && trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 2))
		{
			trap->G2API_RemoveGhoul2Model(&cent->ghoul2, 2);
		}
		cent->scepterModel = qfalse;
		cent->scepterAnim = 0;
	}
}

// (2026-12-14) As SP, a rider has no second saber: SP adds none while he rides (wp_saber.cpp WP_SaberAddG2SaberModels)
// and takes the weapon models off when he gets on (g_vehicles.cpp Board). The swoop / tauntaun saber anims (the swing to
// the left, BOTH_VS_ATL_S / BOTH_VT_ATL_S, the *_SL poses) move the *r_hand tag (rhang_tag_bone) into his left hand -
// SP's toss of the saber to the left hand -, where the second saber already is: both sabers were in his left hand. The
// second saber's hilt goes out of ghoul2 slot 2 while he rides and back in when he is off; its blades are not drawn
// then (CG_Player's saber loop) and do no damage (w_saber.c)
static void* cg_riderSaberOwner[MAX_GENTITIES]; // the model instance whose second saber hilt is out (a rider)

static void CG_RiderSecondSaber(centity_t* cent, const clientInfo_t* ci)
{
	const int num = cent->currentState.number;

	if (!cent->ghoul2 || !ci || num < 0 || num >= MAX_GENTITIES)
	{
		return;
	}
	if (cg_riderSaberOwner[num] != cent->ghoul2)
	{
		cg_riderSaberOwner[num] = NULL; // (a new model instance: its weapon models are the weapon code's)
	}
	if (cent->currentState.weapon != WP_SABER || !ci->saber[1].model[0] || !ci->ghoul2Weapons[1]
		|| cent->currentState.eFlags & EF_DEAD)
	{
		cg_riderSaberOwner[num] = NULL; // (a weapon change puts the models in itself: CG_CopyG2WeaponInstance)
		return;
	}
	if (cent->currentState.m_iVehicleNum)
	{
		if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 2))
		{
			trap->G2API_RemoveGhoul2Model(&cent->ghoul2, 2);
		}
		cg_riderSaberOwner[num] = cent->ghoul2;
	}
	else if (cg_riderSaberOwner[num])
	{
		if (!trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 2))
		{
			trap->G2API_CopySpecificGhoul2Model(ci->ghoul2Weapons[1], 0, cent->ghoul2, 2);
		}
		cg_riderSaberOwner[num] = NULL;
	}
}

static void* cg_secondSaberHolsterOwner[MAX_GENTITIES];
static qboolean cg_secondSaberHolsterActive[MAX_GENTITIES];

static void CG_SecondSaberHolsterUpdate(centity_t* cent, const clientInfo_t* ci)
{
	const int num = cent->currentState.number;
	if (!cent->ghoul2 || !ci || num < 0 || num >= MAX_GENTITIES)
	{
		return;
	}
	if (cg_secondSaberHolsterOwner[num] != cent->ghoul2)
	{
		cg_secondSaberHolsterOwner[num] = NULL;
		cg_secondSaberHolsterActive[num] = qfalse;
	}

	const qboolean wantsHolster = cent->currentState.weapon == WP_SABER && ci->saber[1].model[0]
		&& ci->ghoul2Weapons[1] && cent->currentState.saberHolstered == 1 && !cent->currentState.saberInFlight
		&& !cent->currentState.m_iVehicleNum && !(cent->currentState.eFlags & EF_DEAD) && !cent->torsoBolt;
	if (!wantsHolster)
	{
		if (cg_secondSaberHolsterActive[num])
		{
			if (ci->holster_saber2 != -1 && trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_SABER2_HOLSTERED))
			{
				trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_SABER2_HOLSTERED);
			}
			if (cent->currentState.weapon == WP_SABER && !cent->currentState.m_iVehicleNum
				&& !trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 2))
			{
				trap->G2API_CopySpecificGhoul2Model(ci->ghoul2Weapons[1], 0, cent->ghoul2, 2);
			}
			cg_secondSaberHolsterActive[num] = qfalse;
			cg_secondSaberHolsterOwner[num] = NULL;
		}
		return;
	}

	if (ci->holster_saber2 != -1 && !trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_SABER2_HOLSTERED))
	{
		trap->G2API_CopySpecificGhoul2Model(ci->ghoul2Weapons[1], 0, cent->ghoul2, G2MODEL_SABER2_HOLSTERED);
		trap->G2API_SetBoltInfo(cent->ghoul2, G2MODEL_SABER2_HOLSTERED, ci->holster_saber2);
	}
	if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 2))
	{
		trap->G2API_RemoveGhoul2Model(&cent->ghoul2, 2);
	}
	cg_secondSaberHolsterOwner[num] = cent->ghoul2;
	cg_secondSaberHolsterActive[num] = qtrue;
}

static void CG_VisualWeaponsUpdate(centity_t* cent, clientInfo_t* ci)
{
	//renders holstered weapons on players.
	//flag to indicate that
	//used to make sure that
	qboolean back_in_use = cent->currentState.eFlags & EF_JETPACK ? qtrue : qfalse;
	int weap_inv = 0;
	int weap_inv2 = 0; // weapons 32-63 (STAT_WEAPONS2)
#define CG_HOLSTER_HAS(w) ((w) < 32 ? (weap_inv & 1 << ((w) & 31)) != 0 : (weap_inv2 & 1 << ((w) & 31)) != 0)

	if (cg.snap && cg.snap->ps.clientNum == cent->currentState.number)
	{
		//this cent is the client, use playerstate data
		if (cg_holsteredweapons.integer < 1)
		{
			//no holstered weapon rendering
			return;
		}

		weap_inv = cg.snap->ps.stats[STAT_WEAPONS];
		weap_inv2 = cg.snap->ps.stats[STAT_WEAPONS2];
		// the guns set to "Holster: Disabled" in the weapon wheel are not drawn (at once, every frame)
		weap_inv &= ~(int)strtoul(cg_holsterHide.string, NULL, 16);
	}
	else
	{
		//use event generated data.  Note that this data won't be updated if not all of the clients have the OJP client plugin.
		if (cg_holsteredweapons.integer < 2)
		{
			//no rendering holstered weapons on other players.
			return;
		}
		if (CG_IsMindTricked(cent->currentState.trickedentindex,
			cent->currentState.trickedentindex2,
			cent->currentState.trickedentindex3,
			cent->currentState.trickedentindex4,
			cg.predictedPlayerState.clientNum))
		{
			//this player has mind tricked the client, don't render weapons on this dude.
			return;
		}

		weap_inv = cent->weapons;
		weap_inv &= ~(int)ci->holsterHide;
	}

	if (cent->ghoul2 &&
		(cent->currentState.eType != ET_NPC
			|| cent->currentState.NPC_class != CLASS_VEHICLE
			&& cent->currentState.NPC_class != CLASS_REMOTE
			&& cent->currentState.NPC_class != CLASS_SEEKER)
		//don't add weapon models to NPCs that have no bolt for them!
		&& !(cent->currentState.eFlags & EF_DEAD) //dead players don't have holstered weapons.
		&& !cent->torsoBolt
		&& cg.snap)
	{
		int left_hip_in_use = 0;
		int right_hip_in_use = 0;
		// the guns already on the holster tags still have the look he uses on them (shop, 2026-11-18)
		CG_HolsterBoltCheck(cent, 0, G2MODEL_BLASTER_HOLSTERED, ci->blaster_holstered, &ci->blaster_holstered);
		CG_HolsterBoltCheck(cent, 1, G2MODEL_BLASTER2_HOLSTERED,
			ci->blaster2_holstered == SABERBLASTER_HIP_HOLSTERED ? WP_BRYAR_PISTOL : ci->blaster2_holstered,
			&ci->blaster2_holstered);
		CG_HolsterBoltCheck(cent, 2, G2MODEL_LAUNCHER_HOLSTERED, ci->launcher_holstered, &ci->launcher_holstered);
		{
			int golan = ci->golan_holstered ? 1 : 0;
			CG_HolsterBoltCheck(cent, 3, G2MODEL_GOLAN_HOLSTERED, WP_ROCKET_LAUNCHER, &golan);
			ci->golan_holstered = golan ? qtrue : qfalse;
		}
		// SS_BLASTER (Jace 2026-10-31): someone who can use the blaster saber style (Kyle Katarn's model, single one-blade
		// saber that does not forbid it) carries one bryar pistol - the style's, on the left hip or in his left hand -
		// so his inventory bryar pistol is not shown on the right hip as well
		const qboolean saber_blaster_carrier = CG_HOLSTER_HAS(WP_SABER)
			&& CG_SaberBlasterKyleModel(ci)
			&& ci->saber[0].model[0] && !ci->saber[1].model[0]
			&& ci->saber[0].numBlades == 1
			&& !(ci->saber[0].saberFlags & SFL_TWO_HANDED)
			&& !(ci->saber[0].stylesForbidden & 1 << SS_BLASTER) ? qtrue : qfalse;
		//this player can have holstered weapons
		//sabers
		if (CG_HOLSTER_HAS(WP_SABER))
		{
			//have saber in inventory
			if (cent->currentState.weapon != WP_SABER)
			{
				//saber is holstered. render as nessicary.
				if (!(ci->saber[0].saberFlags & SFL_TWO_HANDED))
				{
					//using single saber(s)
					if (cent->currentState.saberEntityNum && !cent->currentState.saberInFlight)
					{
						//only have holstered saber if we current have our saber in our posession.
						if (ci->holster_saber != -1)
						{
							//have specialized holster surface tag for single sabers
							if (!ci->saberHolstered)
							{
								//we haven't bolted the saber to the model yet. Do it now.
								trap->G2API_CopySpecificGhoul2Model(CG_G2HolsterBoltInstance(cent, WP_SABER), 0,
									cent->ghoul2, G2MODEL_SABER_HOLSTERED);
								trap->G2API_SetBoltInfo(cent->ghoul2, G2MODEL_SABER_HOLSTERED, ci->holster_saber);
								ci->saberHolstered = qtrue;
							}
						}
						else
						{
							//use offset method
							CG_HolsteredWeaponRender(cent, ci, HLR_SINGLESABER_1);
						}
					}

					//secondary saber
					if (ci->saber[1].model[0] && ci->ghoul2Weapons[1]) // SJE: model is an array - test its first char
					{
						//have a second saber
						if (ci->holster_saber2 != -1)
						{
							//use specialized bolt.
							trap->G2API_CopySpecificGhoul2Model(ci->ghoul2Weapons[1], 0, cent->ghoul2,
								G2MODEL_SABER2_HOLSTERED);
							trap->G2API_SetBoltInfo(cent->ghoul2, G2MODEL_SABER2_HOLSTERED, ci->holster_saber2);
							ci->saber2_holstered = qtrue;
						}
						else
						{
							//use offset method
							CG_HolsteredWeaponRender(cent, ci, HLR_SINGLESABER_2);
						}
					}
				}
				else
				{
					//using staff saber
					if (cent->currentState.saberEntityNum && !cent->currentState.saberInFlight)
					{
						//only have holstered saber if we current have our saber in our posession.
						if (!back_in_use)
						{
							//only use if you're not wearing a jetpack.
							if (ci->holster_staff != -1)
							{
								//have specialized holster surface tag for single sabers
								if (!ci->saberHolstered)
								{
									//we haven't bolted the saber to the model yet. Do it now.
									trap->G2API_CopySpecificGhoul2Model(CG_G2HolsterBoltInstance(cent, WP_SABER), 0,
										cent->ghoul2, G2MODEL_STAFF_HOLSTERED);
									trap->G2API_SetBoltInfo(cent->ghoul2, G2MODEL_STAFF_HOLSTERED, ci->holster_staff);
									ci->staff_holstered = qtrue;
								}
							}
							else
							{
								//use offset method
								CG_HolsteredWeaponRender(cent, ci, HLR_STAFFSABER);
							}
							//let the system know that we're using the back holster position at the moment.
							back_in_use = qtrue;
						}
					}
				}
			}
			else
			{
				//sabers in use, remove models from bolts if being used.
				if (ci->holster_saber)
				{
					//single saber in use and is bolted, remove
					if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_SABER_HOLSTERED))
					{
						trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_SABER_HOLSTERED);
					}
					ci->saberHolstered = qfalse;
				}

				if (ci->staff_holstered)
				{
					//staff saber in use and is bolted, remove
					if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_STAFF_HOLSTERED))
					{
						trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_STAFF_HOLSTERED);
					}
					ci->staff_holstered = qfalse;
				}

				if (ci->saber2_holstered)
				{
					//second saber in use and is bolted, remove.
					if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_SABER2_HOLSTERED))
					{
						trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_SABER2_HOLSTERED);
					}
					ci->saber2_holstered = qfalse;
				}
			}
		}
		else
		{
			//don't have any sabers, remove them from bolts if we have them.
			if (ci->holster_saber)
			{
				//single saber in use and is bolted, remove
				if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_SABER_HOLSTERED))
				{
					trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_SABER_HOLSTERED);
				}
				ci->saberHolstered = qfalse;
			}

			if (ci->staff_holstered)
			{
				//staff saber in use and is bolted, remove
				if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_STAFF_HOLSTERED))
				{
					trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_STAFF_HOLSTERED);
				}
				ci->staff_holstered = qfalse;
			}

			if (ci->saber2_holstered)
			{
				//second saber in use and is bolted, remove.
				if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_SABER2_HOLSTERED))
				{
					trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_SABER2_HOLSTERED);
				}
				ci->saber2_holstered = qfalse;
			}
		}

		//Handle Blaster Holster on right hip
		if (!(CG_HOLSTER_HAS(WP_BLASTER)) //don't have blaster
			|| cent->currentState.weapon == WP_BLASTER) //or are currently using blaster
		{
			//don't need holstered blaster rendered
			if (ci->holster_blaster != -1 && ci->blaster_holstered == WP_BLASTER)
			{
				if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_BLASTER_HOLSTERED))
				{
					trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_BLASTER_HOLSTERED);
				}
				ci->blaster_holstered = 0;
			}
		}
		else
		{
			//need holstered blaster to be rendered
			if (ci->holster_blaster != -1)
			{
				//have specialized bolt
				if (ci->blaster_holstered != WP_BLASTER)
				{
					//don't already have the blaster bolted.
					if (ci->blaster_holstered != 0)
					{
						//we have something else bolted there, remove it first.
						if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_BLASTER_HOLSTERED))
						{
							trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_BLASTER_HOLSTERED);
						}
						ci->blaster_holstered = 0;
					}

					//now add the blaster
					trap->G2API_CopySpecificGhoul2Model(CG_G2HolsterBoltInstance(cent, WP_BLASTER), 0, cent->ghoul2,
						G2MODEL_BLASTER_HOLSTERED);
					trap->G2API_SetBoltInfo(cent->ghoul2, G2MODEL_BLASTER_HOLSTERED, ci->holster_blaster);
					ci->blaster_holstered = WP_BLASTER;
				}
			}
			else
			{
				//manually render the blaster
				CG_HolsteredWeaponRender(cent, ci, HLR_BLASTER_R);
			}
			right_hip_in_use = WP_BLASTER;
		}

		//handle rendering WP_BRYAR_PISTOL on right hip holster
		if (right_hip_in_use //hip in use already
			|| !(CG_HOLSTER_HAS(WP_BRYAR_PISTOL)) //don't have the WP_BRYAR_PISTOL
			|| cent->currentState.weapon == WP_BRYAR_PISTOL //currently using WP_BRYAR_PISTOL
			|| saber_blaster_carrier) // SS_BLASTER: his pistol is the style's (left hip / left hand)
		{
			//don't render WP_BRYAR_PISTOL on right hip.
			if (ci->holster_blaster != -1 && ci->blaster_holstered == WP_BRYAR_PISTOL)
			{
				if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_BLASTER_HOLSTERED))
				{
					trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_BLASTER_HOLSTERED);
				}
				ci->blaster_holstered = 0;
			}
		}
		else
		{
			//render WP_BRYAR_PISTOL on right hip
			if (ci->holster_blaster != -1)
			{
				//have specialized bolt
				if (ci->blaster_holstered != WP_BRYAR_PISTOL)
				{
					//don't already have the WP_BRYAR_PISTOL bolted.
					if (ci->blaster_holstered != 0)
					{
						//we have something else bolted there, remove it first.
						if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_BLASTER_HOLSTERED))
						{
							trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_BLASTER_HOLSTERED);
						}
						ci->blaster_holstered = 0;
					}

					//now add the WP_BRYAR_PISTOL
					trap->G2API_CopySpecificGhoul2Model(CG_G2HolsterBoltInstance(cent, WP_BRYAR_PISTOL), 0, cent->ghoul2,
						G2MODEL_BLASTER_HOLSTERED);
					trap->G2API_SetBoltInfo(cent->ghoul2, G2MODEL_BLASTER_HOLSTERED, ci->holster_blaster);
					ci->blaster_holstered = WP_BRYAR_PISTOL;
				}
			}
			else
			{
				//manually render the pistol
				CG_HolsteredWeaponRender(cent, ci, HLR_PISTOL_R);
			}
			right_hip_in_use = WP_BRYAR_PISTOL;
		}

		//handle old school pistol
		if (right_hip_in_use //hip in use already
			|| !(CG_HOLSTER_HAS(WP_BRYAR_OLD)) //don't have the WP_BRYAR_OLD
			|| cent->currentState.weapon == WP_BRYAR_OLD) //currently using WP_BRYAR_OLD
		{
			//don't render WP_BRYAR_OLD on right hip.
			if (ci->holster_blaster != -1 && ci->blaster_holstered == WP_BRYAR_OLD)
			{
				if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_BLASTER_HOLSTERED))
				{
					trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_BLASTER_HOLSTERED);
				}
				ci->blaster_holstered = 0;
			}
		}
		else
		{
			//render WP_BRYAR_OLD on right hip
			if (ci->holster_blaster != -1)
			{
				//have specialized bolt
				if (ci->blaster_holstered != WP_BRYAR_OLD)
				{
					//don't already have the WP_BRYAR_OLD bolted.
					if (ci->blaster_holstered != 0)
					{
						//we have something else bolted there, remove it first.
						if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_BLASTER_HOLSTERED))
						{
							trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_BLASTER_HOLSTERED);
						}
						ci->blaster_holstered = 0;
					}

					//now add the WP_BRYAR_OLD
					trap->G2API_CopySpecificGhoul2Model(CG_G2HolsterBoltInstance(cent, WP_BRYAR_OLD), 0, cent->ghoul2,
						G2MODEL_BLASTER_HOLSTERED);
					trap->G2API_SetBoltInfo(cent->ghoul2, G2MODEL_BLASTER_HOLSTERED, ci->holster_blaster);
					ci->blaster_holstered = WP_BRYAR_OLD;
				}
			}
			else
			{
				//manually render the pistol
				CG_HolsteredWeaponRender(cent, ci, HLR_BRYARPISTOL_R);
			}
			right_hip_in_use = WP_BRYAR_OLD;
		}

		/*============================
		* Start Left Hip Holster code
		*============================
		*/
		// SS_BLASTER (2026-10-14): someone who can use the blaster saber style (single one-blade saber that does not
		// forbid it) but does not use it right now carries its bryar pistol on the left hip; it takes the left hip
		// before any other gun. With the style active the pistol is in his left hand (CG_SaberBlasterPistolUpdate).
		if (saber_blaster_carrier) // Kyle Katarn only
		{
			if (!(cent->currentState.weapon == WP_SABER && cent->currentState.fireflag == SS_BLASTER
				&& cent->currentState.saberHolstered != 2) // SS_BLASTER (Jace 2026-10-29): saber off = on the hip
				&& cent->currentState.weapon != WP_BRYAR_PISTOL) // (2026-10-31) the bryar in his hand is this one, as SP
			{
				if (ci->holster_blaster2 != -1)
				{
					if (ci->blaster2_holstered != SABERBLASTER_HIP_HOLSTERED)
					{
						if (ci->blaster2_holstered != 0
							&& trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_BLASTER2_HOLSTERED))
						{
							trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_BLASTER2_HOLSTERED);
						}
						trap->G2API_CopySpecificGhoul2Model(CG_G2HolsterBoltInstance(cent, WP_BRYAR_PISTOL), 0, cent->ghoul2,
							G2MODEL_BLASTER2_HOLSTERED);
						trap->G2API_SetBoltInfo(cent->ghoul2, G2MODEL_BLASTER2_HOLSTERED, ci->holster_blaster2);
						ci->blaster2_holstered = SABERBLASTER_HIP_HOLSTERED;
					}
				}
				else
				{
					CG_HolsteredWeaponRender(cent, ci, HLR_PISTOL_L);
				}
			}
			else if (ci->holster_blaster2 != -1 && ci->blaster2_holstered == SABERBLASTER_HIP_HOLSTERED)
			{
				// the pistol is in his hand now
				if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_BLASTER2_HOLSTERED))
				{
					trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_BLASTER2_HOLSTERED);
				}
				ci->blaster2_holstered = 0;
			}
			left_hip_in_use = SABERBLASTER_HIP_HOLSTERED; // the left hip stays reserved for the pistol
		}
		else if (ci->holster_blaster2 != -1 && ci->blaster2_holstered == SABERBLASTER_HIP_HOLSTERED)
		{
			if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_BLASTER2_HOLSTERED))
			{
				trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_BLASTER2_HOLSTERED);
			}
			ci->blaster2_holstered = 0;
		}

		//Handle Blaster Holster on left hip
		if (left_hip_in_use // SS_BLASTER (2026-10-14): the blaster style pistol has the left hip
			|| !(CG_HOLSTER_HAS(WP_BLASTER)) //don't have blaster
			|| cent->currentState.weapon == WP_BLASTER //or are currently using blaster
			|| right_hip_in_use == WP_BLASTER) //or the blaster is already on the right hip.

		{
			//don't need holstered blaster on left hip rendered
			if (ci->holster_blaster2 != -1 && ci->blaster2_holstered == WP_BLASTER)
			{
				//remove bolted holster instance.
				if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_BLASTER2_HOLSTERED))
				{
					trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_BLASTER2_HOLSTERED);
				}
				ci->blaster2_holstered = 0;
			}
		}
		else
		{
			//need holstered blaster to be rendered
			if (ci->holster_blaster2 != -1)
			{
				//have specialized bolt
				if (ci->blaster2_holstered != WP_BLASTER)
				{
					//don't already have the blaster bolted.
					if (ci->blaster2_holstered != 0)
					{
						//we have something else bolted there, remove it first.
						if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_BLASTER2_HOLSTERED))
						{
							trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_BLASTER2_HOLSTERED);
						}
						ci->blaster2_holstered = 0;
					}

					//now add the blaster
					trap->G2API_CopySpecificGhoul2Model(CG_G2HolsterBoltInstance(cent, WP_BLASTER), 0, cent->ghoul2,
						G2MODEL_BLASTER2_HOLSTERED);
					trap->G2API_SetBoltInfo(cent->ghoul2, G2MODEL_BLASTER2_HOLSTERED, ci->holster_blaster2);
					ci->blaster2_holstered = WP_BLASTER;
				}
			}
			else
			{
				//manually render the blaster
				CG_HolsteredWeaponRender(cent, ci, HLR_BLASTER_L);
			}
			left_hip_in_use = WP_BLASTER;
		}

		//Handle pistol Holster on left hip
		if (left_hip_in_use
			|| !(CG_HOLSTER_HAS(WP_BRYAR_PISTOL)) //don't have pistol
			|| cent->currentState.weapon == WP_BRYAR_PISTOL //or are currently using pistol
			|| right_hip_in_use == WP_BRYAR_PISTOL) //or the pistol is already on the right hip.
		{
			//don't need holstered pistol on left hip rendered
			if (ci->holster_blaster2 != -1 && ci->blaster2_holstered == WP_BRYAR_PISTOL)
			{
				//remove bolted holster instance.
				if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_BLASTER2_HOLSTERED))
				{
					trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_BLASTER2_HOLSTERED);
				}
				ci->blaster2_holstered = 0;
			}
		}
		else
		{
			//need holstered pistol to be rendered
			if (ci->holster_blaster2 != -1)
			{
				//have specialized bolt
				if (ci->blaster2_holstered != WP_BRYAR_PISTOL)
				{
					//don't already have the pistol bolted.
					if (ci->blaster2_holstered != 0)
					{
						//we have something else bolted there, remove it first.
						if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_BLASTER2_HOLSTERED))
						{
							trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_BLASTER2_HOLSTERED);
						}
						ci->blaster2_holstered = 0;
					}

					//now add the blaster
					trap->G2API_CopySpecificGhoul2Model(CG_G2HolsterBoltInstance(cent, WP_BRYAR_PISTOL), 0, cent->ghoul2,
						G2MODEL_BLASTER2_HOLSTERED);
					trap->G2API_SetBoltInfo(cent->ghoul2, G2MODEL_BLASTER2_HOLSTERED, ci->holster_blaster2);
					ci->blaster2_holstered = WP_BRYAR_PISTOL;
				}
			}
			else
			{
				//manually render the pistol
				CG_HolsteredWeaponRender(cent, ci, HLR_PISTOL_L);
			}
			left_hip_in_use = WP_BRYAR_PISTOL;
		}

		//Handle pistol Holster on left hip
		if (left_hip_in_use
			|| !(CG_HOLSTER_HAS(WP_BRYAR_OLD)) //don't have pistol
			|| cent->currentState.weapon == WP_BRYAR_OLD //or are currently using pistol
			|| right_hip_in_use == WP_BRYAR_OLD) //or the pistol is already on the right hip.
		{
			//don't need holstered pistol on left hip rendered
			if (ci->holster_blaster2 != -1 && ci->blaster2_holstered == WP_BRYAR_OLD)
			{
				//remove bolted holster instance.
				if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_BLASTER2_HOLSTERED))
				{
					trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_BLASTER2_HOLSTERED);
				}
				ci->blaster2_holstered = 0;
			}
		}
		else
		{
			//need holstered pistol to be rendered
			if (ci->holster_blaster2 != -1)
			{
				//have specialized bolt
				if (ci->blaster2_holstered != WP_BRYAR_OLD)
				{
					//don't already have the pistol bolted.
					if (ci->blaster2_holstered != 0)
					{
						//we have something else bolted there, remove it first.
						if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_BLASTER2_HOLSTERED))
						{
							trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_BLASTER2_HOLSTERED);
						}
						ci->blaster2_holstered = 0;
					}

					//now add the blaster
					trap->G2API_CopySpecificGhoul2Model(CG_G2HolsterBoltInstance(cent, WP_BRYAR_OLD), 0, cent->ghoul2,
						G2MODEL_BLASTER2_HOLSTERED);
					trap->G2API_SetBoltInfo(cent->ghoul2, G2MODEL_BLASTER2_HOLSTERED, ci->holster_blaster2);
					ci->blaster2_holstered = WP_BRYAR_OLD;
				}
			}
			else
			{
				//manually render the pistol
				CG_HolsteredWeaponRender(cent, ci, HLR_BRYARPISTOL_L);
			}
			left_hip_in_use = WP_BRYAR_OLD;
		}

		/*============================
		* End Left Hip Holster code
		*============================
		*/

		//at most 2 holstered guns: a gun on the back only while a hip is free
		if (right_hip_in_use && left_hip_in_use)
		{
			back_in_use = qtrue;
		}

		/*============================
		* Start Back Gun Holster code
		*============================
		*/

		//Golan Rocket Launcher
		if (CG_HOLSTER_HAS(WP_ROCKET_LAUNCHER))
		{
			//have launcher
			if (cent->currentState.weapon != WP_ROCKET_LAUNCHER && !back_in_use)
			{
				//need to render holstered rocket launcher
				if (ci->holster_golan != -1)
				{
					//we have a valid holster bolt for this weapon (once bolted it is not drawn by hand as well, 2026-11-18)
					if (!ci->golan_holstered)
					{
						trap->G2API_CopySpecificGhoul2Model(CG_G2HolsterBoltInstance(cent, WP_ROCKET_LAUNCHER), 0, cent->ghoul2,
							G2MODEL_GOLAN_HOLSTERED);
						trap->G2API_SetBoltInfo(cent->ghoul2, G2MODEL_GOLAN_HOLSTERED, ci->holster_golan);
						ci->golan_holstered = qtrue;
					}
				}
				else
				{
					//manual offset method
					CG_HolsteredWeaponRender(cent, ci, HLR_ROCKET_LAUNCHER);
				}
				back_in_use = qtrue;
			}
			else if (ci->golan_holstered)
			{
				//remove holstered instace if exists.
				if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_GOLAN_HOLSTERED))
				{
					trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_GOLAN_HOLSTERED);
				}
				ci->golan_holstered = qfalse;
			}
		}
		else if (ci->golan_holstered)
		{
			//remove holstered instace if exists.
			if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_GOLAN_HOLSTERED))
			{
				trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_GOLAN_HOLSTERED);
			}
			ci->golan_holstered = qfalse;
		}

		//handle concussion on back
		if (back_in_use //back in use already
			|| !(CG_HOLSTER_HAS(WP_CONCUSSION)) //don't have the concussion
			|| cent->currentState.weapon == WP_CONCUSSION) //currently using concussion
		{
			//don't render weapon on back
			if (ci->holster_launcher != -1 && ci->launcher_holstered == WP_CONCUSSION)
			{
				if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED))
				{
					trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED);
				}
				ci->launcher_holstered = 0;
			}
		}
		else
		{
			//render concussion on right hip
			if (ci->holster_launcher != -1)
			{
				//have specialized bolt
				if (ci->launcher_holstered != WP_CONCUSSION)
				{
					//don't already have the concussion bolted.
					if (ci->launcher_holstered != 0)
					{
						//we have something else bolted there, remove it first.
						if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED))
						{
							trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED);
						}
						ci->launcher_holstered = 0;
					}

					//now add the concussion
					trap->G2API_CopySpecificGhoul2Model(CG_G2HolsterBoltInstance(cent, WP_CONCUSSION), 0, cent->ghoul2,
						G2MODEL_LAUNCHER_HOLSTERED);
					trap->G2API_SetBoltInfo(cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED, ci->holster_launcher);
					ci->launcher_holstered = WP_CONCUSSION;
				}
			}
			else
			{
				//manually render the blaster
				CG_HolsteredWeaponRender(cent, ci, HLR_CONCUSSION);
			}
			back_in_use = qtrue;
		}

		//handle repeater on back
		if (back_in_use //back in use already
			|| !(CG_HOLSTER_HAS(WP_REPEATER)) //don't have weapon
			|| cent->currentState.weapon == WP_REPEATER) //currently using weapon
		{
			//don't render weapon on back
			if (ci->holster_launcher != -1 && ci->launcher_holstered == WP_REPEATER)
			{
				if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED))
				{
					trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED);
				}
				ci->launcher_holstered = 0;
			}
		}
		else
		{
			//render weapon on back
			if (ci->holster_launcher != -1)
			{
				//have specialized bolt
				if (ci->launcher_holstered != WP_REPEATER)
				{
					//don't already have the concussion bolted.
					if (ci->launcher_holstered != 0)
					{
						//we have something else bolted there, remove it first.
						if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED))
						{
							trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED);
						}
						ci->launcher_holstered = 0;
					}

					//now bolt the weapon
					trap->G2API_CopySpecificGhoul2Model(CG_G2HolsterBoltInstance(cent, WP_REPEATER), 0, cent->ghoul2,
						G2MODEL_LAUNCHER_HOLSTERED);
					trap->G2API_SetBoltInfo(cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED, ci->holster_launcher);
					ci->launcher_holstered = WP_REPEATER;
				}
			}
			else
			{
				//manually render the weapon
				CG_HolsteredWeaponRender(cent, ci, HLR_REPEATER);
			}
			back_in_use = qtrue;
		}

		//handle the Z-6 rotary cannon on back (from MovieDuels)
		if (back_in_use //back in use already
			|| !(CG_HOLSTER_HAS(WP_Z6_ROTARY_CANNON)) //don't have weapon
			|| cent->currentState.weapon == WP_Z6_ROTARY_CANNON) //currently using weapon
		{
			//don't render weapon on back
			if (ci->holster_launcher != -1 && ci->launcher_holstered == WP_Z6_ROTARY_CANNON)
			{
				if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED))
				{
					trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED);
				}
				ci->launcher_holstered = 0;
			}
		}
		else
		{
			//render weapon on back
			if (ci->holster_launcher != -1)
			{
				//have specialized bolt
				if (ci->launcher_holstered != WP_Z6_ROTARY_CANNON)
				{
					//don't already have the concussion bolted.
					if (ci->launcher_holstered != 0)
					{
						//we have something else bolted there, remove it first.
						if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED))
						{
							trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED);
						}
						ci->launcher_holstered = 0;
					}

					//now bolt the weapon
					trap->G2API_CopySpecificGhoul2Model(CG_G2HolsterBoltInstance(cent, WP_Z6_ROTARY_CANNON), 0, cent->ghoul2,
						G2MODEL_LAUNCHER_HOLSTERED);
					trap->G2API_SetBoltInfo(cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED, ci->holster_launcher);
					ci->launcher_holstered = WP_Z6_ROTARY_CANNON;
				}
			}
			else
			{
				//manually render the weapon
				CG_HolsteredWeaponRender(cent, ci, HLR_Z6);
			}
			back_in_use = qtrue;
		}

		//handle flechette on back
		if (back_in_use //back in use already
			|| !(CG_HOLSTER_HAS(WP_FLECHETTE)) //don't have weapon
			|| cent->currentState.weapon == WP_FLECHETTE) //currently using weapon
		{
			//don't render weapon on back
			if (ci->holster_launcher != -1 && ci->launcher_holstered == WP_FLECHETTE)
			{
				if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED))
				{
					trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED);
				}
				ci->launcher_holstered = 0;
			}
		}
		else
		{
			//render weapon on back
			if (ci->holster_launcher != -1)
			{
				//have specialized bolt
				if (ci->launcher_holstered != WP_FLECHETTE)
				{
					//don't already have the weapon bolted.
					if (ci->launcher_holstered != 0)
					{
						//we have something else bolted there, remove it first.
						if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED))
						{
							trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED);
						}
						ci->launcher_holstered = 0;
					}

					//now bolt the weapon
					trap->G2API_CopySpecificGhoul2Model(CG_G2HolsterBoltInstance(cent, WP_FLECHETTE), 0, cent->ghoul2,
						G2MODEL_LAUNCHER_HOLSTERED);
					trap->G2API_SetBoltInfo(cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED, ci->holster_launcher);
					ci->launcher_holstered = WP_FLECHETTE;
				}
			}
			else
			{
				//manually render the weapon
				CG_HolsteredWeaponRender(cent, ci, HLR_FLECHETTE);
			}
			back_in_use = qtrue;
		}

		//handle disruptor on back
		if (back_in_use //back in use already
			|| !(CG_HOLSTER_HAS(WP_DISRUPTOR)) //don't have weapon
			|| cent->currentState.weapon == WP_DISRUPTOR) //currently using weapon
		{
			//don't render weapon on back
			if (ci->holster_launcher != -1 && ci->launcher_holstered == WP_DISRUPTOR)
			{
				if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED))
				{
					trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED);
				}
				ci->launcher_holstered = 0;
			}
		}
		else
		{
			//render weapon on back
			if (ci->holster_launcher != -1)
			{
				//have specialized bolt
				if (ci->launcher_holstered != WP_DISRUPTOR)
				{
					//don't already have the weapon bolted.
					if (ci->launcher_holstered != 0)
					{
						//we have something else bolted there, remove it first.
						if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED))
						{
							trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED);
						}
						ci->launcher_holstered = 0;
					}

					//now bolt the weapon
					trap->G2API_CopySpecificGhoul2Model(CG_G2HolsterBoltInstance(cent, WP_DISRUPTOR), 0, cent->ghoul2,
						G2MODEL_LAUNCHER_HOLSTERED);
					trap->G2API_SetBoltInfo(cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED, ci->holster_launcher);
					ci->launcher_holstered = WP_DISRUPTOR;
				}
			}
			else
			{
				//manually render the weapon
				CG_HolsteredWeaponRender(cent, ci, HLR_DISRUPTOR);
			}
			back_in_use = qtrue;
		}

		//handle bowcaster on back
		if (back_in_use //back in use already
			|| !(CG_HOLSTER_HAS(WP_BOWCASTER)) //don't have weapon
			|| cent->currentState.weapon == WP_BOWCASTER) //currently using weapon
		{
			//don't render weapon on back
			if (ci->holster_launcher != -1 && ci->launcher_holstered == WP_BOWCASTER)
			{
				if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED))
				{
					trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED);
				}
				ci->launcher_holstered = 0;
			}
		}
		else
		{
			//render weapon on back
			if (ci->holster_launcher != -1)
			{
				//have specialized bolt
				if (ci->launcher_holstered != WP_BOWCASTER)
				{
					//don't already have the weapon bolted.
					if (ci->launcher_holstered != 0)
					{
						//we have something else bolted there, remove it first.
						if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED))
						{
							trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED);
						}
						ci->launcher_holstered = 0;
					}

					//now bolt the weapon
					trap->G2API_CopySpecificGhoul2Model(CG_G2HolsterBoltInstance(cent, WP_BOWCASTER), 0, cent->ghoul2,
						G2MODEL_LAUNCHER_HOLSTERED);
					trap->G2API_SetBoltInfo(cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED, ci->holster_launcher);
					ci->launcher_holstered = WP_BOWCASTER;
				}
			}
			else
			{
				//manually render the weapon
				CG_HolsteredWeaponRender(cent, ci, HLR_BOWCASTER);
			}
			back_in_use = qtrue;
		}

		//handle demp 2 on back
		if (back_in_use //back in use already
			|| !(CG_HOLSTER_HAS(WP_DEMP2)) //don't have the demp2
			|| cent->currentState.weapon == WP_DEMP2) //currently using Demp2
		{
			//don't render Demp2 on right hip.
			if (ci->holster_launcher != -1 && ci->launcher_holstered == WP_DEMP2)
			{
				if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED))
				{
					trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED);
				}
				ci->launcher_holstered = 0;
			}
		}
		else
		{
			//render demp 2 on right hip
			if (ci->holster_launcher != -1)
			{
				//have specialized bolt
				if (ci->launcher_holstered != WP_DEMP2)
				{
					//don't already have the demp2 bolted.
					if (ci->launcher_holstered != 0)
					{
						//we have something else bolted there, remove it first.
						if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED))
						{
							trap->G2API_RemoveGhoul2Model(&cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED);
						}
						ci->launcher_holstered = 0;
					}

					//now add the demp2
					trap->G2API_CopySpecificGhoul2Model(CG_G2HolsterBoltInstance(cent, WP_DEMP2), 0, cent->ghoul2,
						G2MODEL_LAUNCHER_HOLSTERED);
					trap->G2API_SetBoltInfo(cent->ghoul2, G2MODEL_LAUNCHER_HOLSTERED, ci->holster_launcher);
					ci->launcher_holstered = WP_DEMP2;
				}
			}
			else
			{
				//manually render the blaster
				CG_HolsteredWeaponRender(cent, ci, HLR_DEMP2);
			}
		}

		/*============================
		* End Back Gun Holster code
		*============================
		*/
	}
}

extern void CG_CubeOutline(vec3_t mins, vec3_t maxs, int time, unsigned int color);
extern void CG_AddHealthBarEnt(int entNum);
extern void CG_AddBlockPointBarEnt(int entNum);

// SJE: the blade grows and shrinks at SJE SP's speeds (cg_players.cpp) instead of the old accelerating MP curve, for
// every player and NPC drawn: ignition time by saber style (fast 0.25 s, medium 1 s, strong 2.5 s, desann 3 s, tavion
// 1.25 s, dual 2 s, staff 3.5 s), Vader and Desann 3 s; retracting 1 s (Vader 3 s). Scaled like SP by cg_ignitionSpeed,
// cg_ignitionSpeedstaff and cg_ignitionSpeedvader. desiredLength (-1 = full) is still the target.
static void CG_SaberIgnitionStep(const centity_t* cent, saberInfo_t* saber)
{
	if (cg.frametime <= 0)
	{
		return;
	}
	const qboolean isNPC = cent->currentState.eType == ET_NPC ? qtrue : qfalse;
	const qboolean vader = isNPC ? cent->currentState.NPC_class == CLASS_VADER : cent->currentState.botclass == BCLASS_VADER;
	const qboolean desann = isNPC ? cent->currentState.NPC_class == CLASS_DESANN : cent->currentState.botclass == BCLASS_DESANN;

	for (int i = 0; i < saber->numBlades; i++)
	{
		bladeInfo_t* blade = &saber->blade[i];
		const float dLen = blade->desiredLength == -1 ? blade->lengthMax : blade->desiredLength;
		float ms = 0.0f; // time for the whole blade
		float speed = 0.0f;

		if (blade->length == dLen)
		{
			continue;
		}
		if (blade->length < dLen)
		{
			if (vader || desann)
			{
				ms = 3000.0f;
				speed = cg_ignitionSpeedvader.value;
			}
			else
			{
				speed = cg_ignitionSpeed.value;
				switch (cent->currentState.fireflag)
				{
				case SS_FAST: ms = 250.0f; break;
				case SS_STRONG: ms = 2500.0f; break;
				case SS_DESANN: ms = 3000.0f; break;
				case SS_BLASTER: // SS_BLASTER (2026-10-14)
				case SS_TAVION: ms = 1250.0f; break;
				case SS_DUAL: ms = 2000.0f; break;
				case SS_STAFF: ms = 3500.0f; speed = cg_ignitionSpeedstaff.value; break;
				default: ms = 1000.0f; break;
				}
			}
		}
		else
		{
			ms = vader ? 3000.0f : 1000.0f;
			speed = vader || desann ? cg_ignitionSpeedvader.value : cg_ignitionSpeed.value;
		}
		const float amt = blade->lengthMax * cg.frametime / ms * (speed > 0.05f ? speed : 0.05f);

		if (blade->length < dLen)
		{
			blade->length = blade->length + amt > dLen ? dLen : blade->length + amt;
		}
		else
		{
			blade->length = blade->length - amt < dLen ? dLen : blade->length - amt;
		}
		if (blade->length < 0)
		{
			blade->length = 0;
		}
		if (blade->length > blade->lengthMax)
		{
			blade->length = blade->lengthMax;
		}
	}
}

// Dead droid wreck fx (DH 2026-11-12, item 353, cg_droidWreckFx 1, 0 = off): a dead saber droid (NPC or saber droid
// bot) or remote keeps smoking where it lies (a column of smoke sprites, gfx/effects/jk_smoke5), thick at first and
// thinner later, gone after 60 s; the first 30 s it also throws sparks. When the body is first seen dead it gets scorch marks (saber burn
// glow + burn mark, ghoul2 marks) that last as long as the smoke and a bit. Same as SP (code/cgame/cg_players.cpp).
// MP remotes are removed at death (they blow up), so in MP this mostly shows on saber droids.
#define DROID_WRECK_SMOKE_TIME 60000
#define DROID_WRECK_SPARK_TIME 30000 // DH 11:13: more sparks (was 10 s, one every 1.2-2.8 s)

// a dead probe droid has no death anim: it tips over onto its side over 0.7 s (DH 2026-11-16). The MP cgame draws
// players and NPCs from the yaw only, so the roll is added here (SP does it in the game's CorpsePhysics).
static void CG_ProbeCorpseTip(const centity_t* cent, vec3_t angles, matrix3_t axis)
{
	static int deadSince[MAX_GENTITIES];
	const int num = cent->currentState.number;
	float t = 0;

	if (num < 0 || num >= MAX_GENTITIES)
	{
		return;
	}
	if (cent->currentState.eType != ET_NPC || cent->currentState.NPC_class != CLASS_PROBE
		|| !(cent->currentState.eFlags & EF_DEAD))
	{
		deadSince[num] = 0;
		return;
	}
	if (!deadSince[num] || deadSince[num] > cg.time)
	{
		deadSince[num] = cg.time;
	}
	t = (float)(cg.time - deadSince[num]) / 700.0f;
	if (t > 1.0f)
	{
		t = 1.0f;
	}
	angles[ROLL] += 80.0f * t * t;
	AnglesToAxis(angles, axis);
}

static qboolean CG_DroidWreckClass(const centity_t* cent)
{
	if (cent->currentState.eType == ET_NPC)
	{
		// every droid NPC (DH 2026-11-16, was remote + saber droid); same list as the game's G_IsDroidClass (NPC.c),
		// whose droid bodies now stay 2-3 s before they disintegrate
		switch (cent->currentState.NPC_class)
		{
		case CLASS_GONK:
		case CLASS_INTERROGATOR:
		case CLASS_MARK1:
		case CLASS_MARK2:
		case CLASS_MOUSE:
		case CLASS_PROBE:
		case CLASS_PROTOCOL:
		case CLASS_R2D2:
		case CLASS_R5D2:
		case CLASS_REMOTE:
		case CLASS_SEEKER:
		case CLASS_SENTRY:
		case CLASS_SABER_DROID:
		case CLASS_ASSASSIN_DROID:
		case CLASS_SBD:
		case CLASS_BATTLEDROID:
		case CLASS_DROIDEKA:
			return qtrue;
		default:
			return qfalse;
		}
	}
	return cent->currentState.botclass == BCLASS_SABER_DROID ? qtrue : qfalse;
}

// small droids get the remote's smaller smoke column, marks and spark radius
static qboolean CG_DroidWreckSmall(const centity_t* cent)
{
	return cent->currentState.eType == ET_NPC && (cent->currentState.NPC_class == CLASS_REMOTE
		|| cent->currentState.NPC_class == CLASS_SEEKER || cent->currentState.NPC_class == CLASS_MOUSE) ? qtrue : qfalse;
}

static void CG_DroidWreckMarks(centity_t* cent, const vec3_t center, const float radius, const int count, const int life)
{
	int i = 0;
	for (i = 0; i < count; i++)
	{
		// rays from above (a little off to the sides), so the marks land on the side the player sees
		vec3_t dir = { 0 }, hit = { 0 }, past = { 0 };
		const qhandle_t shader = i & 1 ? cgs.media.bdecal_burn1 : cgs.media.bdecal_saberglow;
		VectorSet(dir, flrand(-0.6f, 0.6f), flrand(-0.6f, 0.6f), 1.0f);
		VectorNormalize(dir);
		VectorMA(center, radius, dir, hit);
		hit[0] += flrand(-radius, radius) * 0.5f;
		hit[1] += flrand(-radius, radius) * 0.5f;
		VectorMA(hit, -4.0f, dir, past);
		if (!shader)
		{
			continue;
		}
		CG_AddGhoul2Mark(shader, flrand(0.3f, 0.45f) * radius, hit, past, cent->currentState.number,
			cent->lerpOrigin, cent->lerpAngles[YAW], cent->ghoul2, cent->modelScale, life);
	}
}

static void CG_DroidWreckFx(centity_t* cent, const refEntity_t* ent)
{
	static vmCvar_t cg_droidWreckFx;
	static qboolean registered = qfalse;
	static qhandle_t smokeShader = 0;
	static fxHandle_t sparkFx = 0, darkFx = 0;
	static int deadSince[MAX_GENTITIES], nextSmoke[MAX_GENTITIES], nextSpark[MAX_GENTITIES], nextDark[MAX_GENTITIES];
	static qboolean marked[MAX_GENTITIES];
	static void* bodyGhoul2[MAX_GENTITIES];
	const int num = cent->currentState.number;
	qboolean remote = qfalse;
	float radius = 0;
	int age = 0;
	vec3_t start = { 0 }, end = { 0 }, spot = { 0 };
	trace_t tr = { 0 };

	if (num < 0 || num >= MAX_GENTITIES)
	{
		return;
	}
	if (!(cent->currentState.eFlags & EF_DEAD) || !CG_DroidWreckClass(cent) || bodyGhoul2[num] != cent->ghoul2
		|| deadSince[num] > cg.time)
	{
		// alive, another body in this slot, or time went back (map restart): forget the last body
		deadSince[num] = 0;
		marked[num] = qfalse;
		bodyGhoul2[num] = cent->ghoul2;
		if (!(cent->currentState.eFlags & EF_DEAD) || !CG_DroidWreckClass(cent))
		{
			return;
		}
	}
	if (!registered)
	{
		trap->Cvar_Register(&cg_droidWreckFx, "cg_droidWreckFx", "1", CVAR_ARCHIVE);
		smokeShader = trap->R_RegisterShader("gfx/effects/jk_smoke5");
		sparkFx = trap->FX_RegisterEffect("sparks/spark_nosnd");
		darkFx = trap->FX_RegisterEffect("volumetric/black_smoke");
		registered = qtrue;
	}
	trap->Cvar_Update(&cg_droidWreckFx);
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
			trap->Print("droid wreck fx: entity %d starts smoking\n", num);
		}
	}
	age = cg.time - deadSince[num];
	if (age > DROID_WRECK_SMOKE_TIME)
	{
		return;
	}
	if (cent->currentState.eFlags & EF_DISINTEGRATION && cent->dustTrailTime && cg.time - cent->dustTrailTime > 1500)
	{
		// the body has disintegrated and is drawn no more (CG_Player): nothing lies there that could smoke. The game
		// keeps such a body as long as its script runs or it holds a key (NPC.c G_OkayToRemoveCorpse) - on a mission's
		// maps smoke and sparks stood over an empty floor for up to a minute (the team, 2026-12-13)
		return;
	}

	if (DistanceSquared(ent->origin, cg.refdef.vieworg) > 3000.0f * 3000.0f)
	{
		return;
	}
	remote = CG_DroidWreckSmall(cent); // small droid
	radius = remote ? 10.0f : 24.0f;

	// where it lies: the floor below the model origin, the smoke starts a little above it
	VectorCopy(ent->origin, start);
	start[2] += 8.0f;
	VectorCopy(start, end);
	end[2] -= 96.0f;
	CG_Trace(&tr, start, vec3_origin, vec3_origin, end, num, MASK_SOLID);
	VectorCopy(tr.endpos, spot);
	spot[2] += remote ? 6.0f : 10.0f;

	if (!marked[num] && cent->ghoul2)
	{
		marked[num] = qtrue;
		CG_DroidWreckMarks(cent, spot, radius, remote ? 2 : 4, DROID_WRECK_SMOKE_TIME - age + 15000);
	}

	if (smokeShader && cg.time >= nextSmoke[num])
	{
		// a puff every 0.3 s at first, every 0.9 s at the end; each puff is 4 sprites that rise at different
		// speeds and grow, so together they make a soft column
		vec3_t puff = { 0 };
		int k = 0;
		const float thick = 1.0f - 0.6f * (float)age / DROID_WRECK_SMOKE_TIME;
		const float scale = remote ? 0.6f : 1.0f;
		nextSmoke[num] = cg.time + 300 + age / 100 + Q_irand(0, 150);
		VectorCopy(spot, puff);
		puff[0] += flrand(-0.4f, 0.4f) * radius;
		puff[1] += flrand(-0.4f, 0.4f) * radius;
		for (k = 0; k < 4; k++)
		{
			addspriteArgStruct_t s = { 0 };
			VectorCopy(puff, s.origin);
			VectorSet(s.vel, flrand(-3.0f, 3.0f), flrand(-3.0f, 3.0f), 14.0f + k * 5.0f);
			VectorSet(s.accel, 0.0f, 0.0f, 3.0f);
			s.scale = (4.0f + k) * scale;
			s.dscale = (16.0f + k * 4.0f) * scale;
			s.sAlpha = (0.55f - k * 0.07f) * thick;
			s.eAlpha = 0.0f;
			s.rotation = flrand(0.0f, 360.0f);
			s.bounce = 0.0f;
			s.life = 3000 + k * 300;
			s.shader = smokeShader;
			s.flags = 0x08000000; // FX_USE_ALPHA, as the grass cut smoke
			trap->FX_AddSprite(&s);
		}
	}
	if (darkFx && cg.time >= nextDark[num])
	{
		// darker smoke in the column (DH 2026-11-12 11:05): the black volumetric smoke, about every 1-2 s
		vec3_t up = { 0 };
		nextDark[num] = cg.time + 900 + age / 60 + Q_irand(0, 300);
		VectorSet(up, 0, 0, 1);
		trap->FX_PlayEffectID(darkFx, spot, up, -1, -1, qfalse);
	}
	if (sparkFx && age < DROID_WRECK_SPARK_TIME && cg.time >= nextSpark[num])
	{
		// sparks every 0.3-0.8 s at first, every 0.9-1.4 s by the end, 1-3 at a time from different spots
		int k = 0;
		const int count = Q_irand(1, 3);
		nextSpark[num] = cg.time + Q_irand(300, 800) + age / 50;
		for (k = 0; k < count; k++)
		{
			vec3_t spark = { 0 }, dir = { 0 };
			VectorSet(dir, flrand(-1.0f, 1.0f), flrand(-1.0f, 1.0f), flrand(0.3f, 1.0f));
			VectorNormalize(dir);
			VectorMA(spot, radius * flrand(0.3f, 0.7f), dir, spark);
			trap->FX_PlayEffectID(sparkFx, spark, dir, -1, -1, qfalse);
		}
	}
}

/*
Players and NPCs outside the view (cg_offscreenPlayers, default 1; NicJK Unlimited b1e7db270, 2026-12-01)

One the camera can't have in frame gets none of the work that only matters for drawing: no bone angles, shadow or
splash traces, model, saber blades, trails, lights or effects. What can be heard is kept: the animation still runs
(footsteps and other animation sounds come from it), a lit saber still hums and a sphere shield still loops. Nothing
is unloaded, so there's no hitch when he comes into view. The test is a sphere of 160 units (or the model's own size,
if bigger) round him against the view, so a saber, shadow or effect reaching in from just outside is still drawn.
Never skipped: the player being watched, riders and carried players, vehicles, the dead and ragdolls. 0 turns it off.
*/
extern qboolean CG_CullPointAndRadius(const vec3_t pt, float radius);

static qboolean CG_PlayerOutsideView(const centity_t* cent, const float model_radius)
{
	static vmCvar_t cg_offscreenPlayers;
	static qboolean registered = qfalse;
	vec3_t mid = { 0 };

	if (!registered)
	{
		trap->Cvar_Register(&cg_offscreenPlayers, "cg_offscreenPlayers", "1", CVAR_ARCHIVE);
		registered = qtrue;
	}
	trap->Cvar_Update(&cg_offscreenPlayers);
	if (!cg_offscreenPlayers.integer || !cg.snap)
	{
		return qfalse;
	}
	if (cent->currentState.eType != ET_PLAYER && cent->currentState.eType != ET_NPC
		|| cent->currentState.eType == ET_NPC && cent->currentState.NPC_class == CLASS_VEHICLE
		|| cent->currentState.number == cg.snap->ps.clientNum || cent->currentState.number == cg.predictedPlayerState.clientNum
		|| cent->currentState.m_iVehicleNum || cent->currentState.heldByClient || cg.predictedPlayerState.m_iVehicleNum
		|| cent->currentState.eFlags & EF_DEAD || cent->isRagging)
	{
		return qfalse;
	}
	VectorCopy(cent->lerpOrigin, mid);
	mid[2] += 12;
	return CG_CullPointAndRadius(mid, model_radius > 160.0f ? model_radius : 160.0f);
}

// ---------------------------------------------------------------------------------------------------------------
// FOOT IK (SP cg_players.cpp CG_FootIK, DH 2026-12-01 .. 12-02; the MP port): a figure's feet sit on the ground
// under them.
//   cg_footIK 1 (0 = off), cg_footIKMove 1 (also while he walks / runs), cg_footIKTilt 1 (the foot lies along a slope),
//   cg_footIKRange 1500, cg_footIKDebug (1 = a FUSSIK line per figure every 200 ms, 2 = every frame + the renderer's
//   KNIE lines for the own player), cg_footIKRunDrop 1, cg_footIKMoveLift 9, cg_footIKStandLift 18, cg_footIKLean 1,
//   cg_footIKLeanScale 1 - all as SP. The server's bg_footIK 1 (systeminfo) puts Raven's five slope poses away for it
//   (bg_pmove.c PM_AdjustStandAnimForSlope, SP CG_FootIKActive); with bg_footIK 0 they are back and the IK is off.
// The animation takes the ground to be flat, at the bottom of the bounding box. On stairs, a slope or a ledge the box
// rests on its highest point and the feet hang in the air over the lower ground - or stick in the higher. Every frame
// the ground under each foot is traced (world and things that stand still, no bodies) and the renderer is given
// numbers (BONE_FOOT_IK, CBoneCache in tr_ghoul2.cpp): how far the pelvis comes down, how far each ankle is raised
// against the animation, the ground's normal under each foot, the lean. The renderer bends the legs on the
// animation's own pose. Eased in and out (160 ms), smoothed; the numbers die 300 ms after they were given.
//   STANDING: the ground is looked for at spots held while he stands; a foot whose ground changes by a step takes a
//     small step. The pelvis comes down to the lower ground, but not so far that the foot on the higher ground had
//     to be raised by more than cg_footIKStandLift; it rolls towards the foot that stands higher.
//   WALKING / RUNNING: the pelvis goes to the ground under his middle (the mean of five places along his way: a
//     flight of steps is the ramp he climbs), lower when the ground falls away ahead of him, never so low that a
//     standing foot had to be raised by more than cg_footIKMoveLift; its height is kept in the world. He leans into
//     the slope under his way. Running down a flight of stairs (in the air from step to step) he is still led down
//     while there is ground in the pelvis' reach under the box (SP 3a9adbe).
// MP differences: the cgame has no G2API_SetBoneAnglesMatrix - the numbers go through G2API_SetBoneIKState with
// IKS_FOOT_IK (q_shared.h; the MP renderers' G2_API.cpp set them with BONE_FOOT_IK). A figure's state comes from its
// entity state (the own player: the predicted player state), the feet from its foot tags (G2API_GetBoltMatrix, the
// pose as it is drawn). Only the drawing has the pose: the server's hit tests keep the animation's legs.
// Off: the own player in first person, the dead and ragdolls, held / riding figures, ducking, standing on something
// that moves, clips that are neither a stand nor a walk / run, skeletons of their own (rancor, wampa, droids ...).
// ---------------------------------------------------------------------------------------------------------------
extern qboolean PM_StandingAnim(int anim);
extern qboolean PM_StandingidleAnim(int anim);
extern qboolean PM_StandingAtReadyAnim(int anim);
extern qboolean PM_SaberStanceAnim(int anim);
extern qboolean PM_InSlopeAnim(int anim);
extern qboolean PM_WalkingAnim(int anim);
extern qboolean PM_RunningAnim(int anim);
extern qboolean PM_CrouchAnim(int anim);
#define FOOTIK_MAX_DROP			18.0f	// the pelvis comes down by at most this (a step is 18)
#define FOOTIK_MAX_LIFT			18.0f	// an ankle is never raised by more than this
#define FOOTIK_STAND_MAX_LIFT	18.0f	// standing: an ankle is raised by at most this (cg_footIKStandLift)
#define FOOTIK_TRACE_UP			20.0f	// the ground is looked for from this far above the box's bottom
#define FOOTIK_RATE				10.0f	// standing: how fast drop and lift follow, per second
#define FOOTIK_SETTLE_RATE		20.0f	// ... in the first moment after he has stopped ...
#define FOOTIK_SETTLE_MS		300		// ... this long
#define FOOTIK_HIP_ROLL			0.8f	// standing: degrees the pelvis rolls per unit one ankle is raised more than the other
#define FOOTIK_MAX_HIP_ROLL		8.0f	// ... at most
#define FOOTIK_LEAN_PER_SLOPE	28.0f	// walking / running: degrees he leans into a slope of 1 (45 degrees)
#define FOOTIK_MAX_LEAN			15.0f	// ... forward (up the slope) at most
#define FOOTIK_MAX_LEAN_BACK	8.0f	// ... back (down it) at most
#define FOOTIK_LEAN_SPEED		220.0f	// ... in full from this speed over the ground
#define FOOTIK_LEAN_RATE		6.0f	// how fast roll and lean follow, per second
#define FOOTIK_MOVE_DOWN_RATE	12.0f	// walking / running: the pelvis going down to lower ground
#define FOOTIK_DOWN_SPEED		90.0f	// ... times his speed over the ground / this (at least 1) ...
#define FOOTIK_DOWN_SPEED_MOST	3.0f	// ... at most this many times as fast (running down a flight of stairs)
#define FOOTIK_MOVE_UP_RATE		28.0f	// walking / running: the pelvis coming up (in world height) ...
#define FOOTIK_MOVE_UP_FAST		40.0f	// ... when it is lower than the feet allow
#define FOOTIK_MOVE_LIFT_RATE	45.0f	// walking / running: an ankle going up
#define FOOTIK_MOVE_SINK_RATE	14.0f	// walking / running: an ankle coming down again
#define FOOTIK_LEAD_TIME		0.07f	// walking / running: a foot's ground is also looked for this far ahead of it (seconds)
#define FOOTIK_LEAD_MAX			14.0f	// ... at most this far
#define FOOTIK_SWING_SPEED		30.0f	// walking / running: a foot this much faster over the ground than the other swings
#define FOOTIK_MOVE_MAX_LIFT	9.0f	// walking / running: an ankle is raised by at most this (cg_footIKMoveLift)
#define FOOTIK_LINE_STEP		6.4f	// walking / running: the ground under his middle is the mean of five places this far apart
#define FOOTIK_LINE_AHEAD		12.0f	// walking / running: ground that falls away ahead of him counts as from this far ahead
#define FOOTIK_TILT_RATE		12.0f	// how fast a foot's tilt follows
#define FOOTIK_MAX_TILT			35.0f	// degrees
#define FOOTIK_BLEND_MS			160.0f	// easing in / out
#define FOOTIK_STILL_SPEED		15.0f	// "stands": slower than this
#define FOOTIK_EDGE_MS			80		// standing: another ground height counts once it has held this long
#define FOOTIK_AIR_GRACE_MS		150		// walking: this long in the air is still "on the ground"
#define FOOTIK_STEP_JUMP		6.0f	// standing: a change of the ground of this much is a step ...
#define FOOTIK_STEP_MS			300		// ... taken in this time ...
#define FOOTIK_STEP_ARC			4.0f	// ... with the foot this much higher on the way

typedef struct cgFootIK_s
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
	float spot[2][2];	// where each foot's ground is looked for (standing: held)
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
} cgFootIK_t;
static cgFootIK_t cg_footIkState[MAX_GENTITIES];
static const char* const cg_footIkAnkle[2] = { "ltalus", "rtalus" };
static const char* const cg_footIkPelvis = "pelvis";

#define FOOTIK_BODY_RISE 16.0f
#define FOOTIK_BODY_RISE_RATE 8.0f
#define FOOTIK_BODY_REACH 56.0f
#define FOOTIK_BODY_FOOT 2.0f
#define FOOTIK_BODY_MAX 24
#define FOOTIK_BODY_BONES 15
#define FOOTIK_BODY_PIECES 13

static const char* const cg_footIkBodyBone[FOOTIK_BODY_BONES] = {
	"pelvis", "thoracic", "cranium", "rhumerus", "rradius", "rhand", "lhumerus", "lradius", "lhand",
	"rfemurYZ", "rtibia", "rtalus", "lfemurYZ", "ltibia", "ltalus" };
static const int cg_footIkBodyEffector[FOOTIK_BODY_BONES] = {
	RE_PELVIS, RE_THORACIC, RE_CRANIUM, RE_RHUMEROUS, RE_RRADIUS, RE_RHAND, RE_LHUMEROUS, RE_LRADIUS, RE_LHAND,
	RE_RFEMURYZ, RE_RTIBIA, RE_RTALUS, RE_LFEMURYZ, RE_LTIBIA, RE_LTALUS };
static const struct
{
	int from, to;
	float radius;
} cg_footIkBodyPiece[FOOTIK_BODY_PIECES] = {
	{ 0, 1, 6.0f },{ 1, 2, 5.5f },{ 3, 6, 4.5f },
	{ 3, 4, 3.0f },{ 4, 5, 2.5f },{ 6, 7, 3.0f },{ 7, 8, 2.5f },
	{ 9, 10, 4.5f },{ 10, 11, 3.0f },{ 12, 13, 4.5f },{ 13, 14, 3.0f },
	{ 0, 9, 5.0f },{ 0, 12, 5.0f } };

typedef struct cgFootIKBody_s
{
	int num;
	qboolean built;
	int pieces;
	float piece[FOOTIK_BODY_PIECES][7];
} cgFootIKBody_t;
static cgFootIKBody_t cg_footIkBody[FOOTIK_BODY_MAX];
static int cg_footIkBodies = 0;
static int cg_footIkBodyTime = -1;
static vec3_t cg_footIkBodyAngles[MAX_GENTITIES];
static vec3_t cg_footIkBodyOrigin[MAX_GENTITIES];
static int cg_footIkBodyDrawn[MAX_GENTITIES];

static void CG_FootIKBodyKeep(int n, const vec3_t angles, const vec3_t origin)
{
	if (n >= 0 && n < MAX_GENTITIES)
	{
		VectorCopy(angles, cg_footIkBodyAngles[n]);
		VectorCopy(origin, cg_footIkBodyOrigin[n]);
		cg_footIkBodyDrawn[n] = cg.time;
	}
}

static void CG_FootIKBodyList(void)
{
	if (cg_footIkBodyTime == cg.time)
	{
		return;
	}
	cg_footIkBodyTime = cg.time;
	cg_footIkBodies = 0;
	for (int n = 0; n < MAX_GENTITIES && cg_footIkBodies < FOOTIK_BODY_MAX; n++)
	{
		const centity_t* body = &cg_entities[n];
		if (cg_footIkBodyDrawn[n] <= 0 || cg.time < cg_footIkBodyDrawn[n] || cg.time - cg_footIkBodyDrawn[n] > 200
			|| !body->ghoul2 || !(body->currentState.eFlags & EF_DEAD || body->currentState.eType == ET_BODY))
		{
			continue;
		}
		// Only bodies on a humanoid skeleton (as the ragdoll, CG_RagDoll): the pieces are a man's bones. A droid's
		// body got bolts it never had (CG_FootIKBodyBuild: "pelvis" on a Mark 2), and the pistol models hung on its
		// missing hand bolts then read past its bolt list in rd-vanilla: a client that drew a living figure within
		// reach of the wreck crashed (crash log of 2026-12-19; G2_GetBoltMatrixLow has the check now too). (2026-12-20)
		if (!BG_AnimSetIsHumanoid(body->localAnimIndex))
		{
			continue;
		}
		cg_footIkBody[cg_footIkBodies].num = n;
		cg_footIkBody[cg_footIkBodies].built = qfalse;
		cg_footIkBodies++;
	}
}

static void CG_FootIKBodyBuild(cgFootIKBody_t* b)
{
	centity_t* body = &cg_entities[b->num];
	vec3_t bone[FOOTIK_BODY_BONES];
	qboolean have[FOOTIK_BODY_BONES];
	b->built = qtrue;
	b->pieces = 0;
	if (!trap->G2_HaveWeGhoul2Models(body->ghoul2))
	{
		return;
	}
	const int gone = CG_RagGoneEffectors(body);
	for (int i = 0; i < FOOTIK_BODY_BONES; i++)
	{
		const int bolt = trap->G2API_AddBolt(body->ghoul2, 0, cg_footIkBodyBone[i]);
		mdxaBone_t m;
		have[i] = qfalse;
		if (bolt < 0 || gone & cg_footIkBodyEffector[i])
		{
			continue;
		}
		trap->G2API_GetBoltMatrix(body->ghoul2, 0, bolt, &m, cg_footIkBodyAngles[b->num], cg_footIkBodyOrigin[b->num], cg.time,
			cgs.game_models, body->modelScale);
		BG_GiveMeVectorFromMatrix(&m, ORIGIN, bone[i]);
		have[i] = qtrue;
	}
	const float scale = body->modelScale[2] > 0.0f ? body->modelScale[2] : 1.0f;
	for (int k = 0; k < FOOTIK_BODY_PIECES; k++)
	{
		const int from = cg_footIkBodyPiece[k].from, to = cg_footIkBodyPiece[k].to;
		if (!have[from] || !have[to])
		{
			continue;
		}
		float* piece = b->piece[b->pieces++];
		VectorCopy(bone[from], piece);
		VectorCopy(bone[to], piece + 3);
		piece[6] = cg_footIkBodyPiece[k].radius * scale;
	}
}

static qboolean CG_FootIKBodyTop(const int self, const float x, const float y, const float high, float* top)
{
	qboolean found = qfalse;
	CG_FootIKBodyList();
	for (int i = 0; i < cg_footIkBodies; i++)
	{
		cgFootIKBody_t* b = &cg_footIkBody[i];
		if (b->num == self || fabsf(x - cg_footIkBodyOrigin[b->num][0]) > FOOTIK_BODY_REACH
			|| fabsf(y - cg_footIkBodyOrigin[b->num][1]) > FOOTIK_BODY_REACH)
		{
			continue;
		}
		if (!b->built)
		{
			CG_FootIKBodyBuild(b);
		}
		for (int k = 0; k < b->pieces; k++)
		{
			const float* piece = b->piece[k];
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

static void CG_FootIKGround(trace_t* tr, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end,
	const int num, qboolean* on_body)
{
	CG_Trace(tr, start, mins, maxs, end, num, MASK_SOLID);
	*on_body = qfalse;
	if (tr->startsolid || tr->allsolid)
	{
		return;
	}
	float top = tr->fraction < 1.0f ? tr->endpos[2] : end[2];
	if (CG_FootIKBodyTop(num, start[0], start[1], start[2], &top))
	{
		tr->fraction = start[2] > end[2] ? (start[2] - top) / (start[2] - end[2]) : 0.0f;
		tr->endpos[0] = start[0];
		tr->endpos[1] = start[1];
		tr->endpos[2] = top;
		VectorSet(tr->plane.normal, 0.0f, 0.0f, 1.0f);
		*on_body = qtrue;
	}
}

// what CG_FootIK reads of a figure: the own player from the predicted player state, the others from their entity state
typedef struct cgFootIKFig_s
{
	qboolean own;
	int legs;				// legs anim (unstyled)
	int ground;				// groundEntityNum
	const float* velocity;
	float bottom;			// the box's bottom under the origin (mins[2] < 0)
	int pmType;
	qboolean ducked;
	qboolean riding;
} cgFootIKFig_t;

// the server's say (bg_footIK, systeminfo): 0 = Raven's slope poses and no foot IK
static qboolean CG_FootIKAllowed(void)
{
	static int checkTime = -1;
	static qboolean allowed = qtrue;
	if (cg.time != checkTime)
	{
		char buf[8] = { 0 };
		trap->Cvar_VariableStringBuffer("bg_footIK", buf, sizeof buf);
		allowed = !buf[0] || atoi(buf) > 0 ? qtrue : qfalse;
		checkTime = cg.time;
	}
	return allowed;
}

// one bone's numbers for the renderer (SP: G2API_SetBoneAnglesMatrix with BONE_FOOT_IK; the matrix row by row in the
// four vectors, q_shared.h IKS_FOOT_IK)
static void CG_FootIKBone(void* ghoul2, const char* bone, const mdxaBone_t* m)
{
	sharedSetBoneIKStateParams_t p;
	float* to[4];
	memset(&p, 0, sizeof p);
	to[0] = p.pcjMins;
	to[1] = p.pcjMaxs;
	to[2] = p.origin;
	to[3] = p.angles;
	for (int k = 0; k < 12; k++)
	{
		to[k / 3][k % 3] = m->matrix[k / 4][k % 4];
	}
	trap->G2API_SetBoneIKState(ghoul2, cg.time, bone, IKS_FOOT_IK, &p);
}

// the numbers for the renderer (z and the normals in model space; weight 0 = nothing from now on)
static void CG_FootIKSend(const centity_t* cent, const float weight, const float drop, const float lift_l, const float lift_r,
	const vec3_t normal_l, const vec3_t normal_r, const float hip_roll, const float lean_forward, const float lean_side,
	const qboolean debug_knee)
{
	mdxaBone_t m;
	memset(&m, 0, sizeof m);
	m.matrix[0][0] = weight;
	m.matrix[1][0] = (float)cg.time;
	m.matrix[2][3] = drop;
	m.matrix[0][2] = hip_roll; // degrees: the pelvis rolls (the left hip up), the spine takes it back
	m.matrix[1][2] = lean_forward;
	m.matrix[2][2] = lean_side; // to his right
	m.matrix[0][1] = debug_knee ? 1.0f : 0.0f; // the renderer prints a KNIE line per solved leg
	CG_FootIKBone(cent->ghoul2, cg_footIkPelvis, &m);
	m.matrix[0][2] = m.matrix[1][2] = m.matrix[2][2] = m.matrix[0][1] = 0.0f;
	m.matrix[2][0] = 1.0f; // an offset from the animation's ankle
	m.matrix[2][3] = lift_l;
	m.matrix[0][1] = normal_l[0];
	m.matrix[1][1] = normal_l[1];
	m.matrix[2][1] = normal_l[2];
	CG_FootIKBone(cent->ghoul2, cg_footIkAnkle[0], &m);
	m.matrix[2][3] = lift_r;
	m.matrix[0][1] = normal_r[0];
	m.matrix[1][1] = normal_r[1];
	m.matrix[2][1] = normal_r[2];
	CG_FootIKBone(cent->ghoul2, cg_footIkAnkle[1], &m);
}

static void CG_FootIKOff(const centity_t* cent)
{
	const vec3_t up = { 0.0f, 0.0f, 1.0f };
	CG_FootIKSend(cent, 0.0f, 0.0f, 0.0f, 0.0f, up, up, 0.0f, 0.0f, 0.0f, qfalse);
}

// skeletons with bones of their own (bg_pmove.c BG_ClassHasBadBones) and the big walkers - one list with the server's
// slope poses (bg_pmove.c PM_FootIKStands), so these NPCs get the slope pose there when the foot IK leaves them alone
static qboolean CG_FootIKOddClass(const int npc_class)
{
	return BG_FootIKOddClass(npc_class);
}

// What is the foot IK for this figure now: 0 nothing, 1 he stands, 2 he walks / runs
static int CG_FootIKMode(const centity_t* cent, const cgFootIKFig_t* fig, const cgFootIK_t* st)
{
	const entityState_t* es = &cent->currentState;
	if (!cg_footIK.integer || !CG_FootIKAllowed())
	{
		return 0;
	}
	if (es->eFlags & EF_DEAD || cent->isRagging || es->eFlags & EF_NODRAW)
	{
		return 0; // the dead lie
	}
	if (fig->own && !cg.renderingThirdPerson)
	{
		return 0; // his own eyes: the body under the camera stays as it is
	}
	if (fig->pmType != PM_NORMAL || fig->ducked)
	{
		return 0;
	}
	// riding, held by a monster or carried
	if (fig->riding || es->eFlags2 & EF2_HELD_BY_MONSTER || es->heldByClient)
	{
		return 0;
	}
	// rancor, wampa, droids, AT-ST ...: their own skeletons
	if ((es->eType == ET_NPC && CG_FootIKOddClass(es->NPC_class)) || !BG_IsHumanoidAnims(CG_EntAnims(cent)))
	{
		return 0;
	}
	if (!fig->own && cg_footIKRange.value > 0.0f
		&& DistanceSquared(cg.refdef.vieworg, cent->lerpOrigin) > cg_footIKRange.value * cg_footIKRange.value)
	{
		return 0;
	}
	// nothing that moves under him (a lift, a train, another figure): its place and his are a frame apart
	const int ground = fig->ground;
	if (ground != ENTITYNUM_NONE && ground != ENTITYNUM_WORLD && ground >= 0 && ground < MAX_GENTITIES
		&& !(cg_entities[ground].currentState.eFlags & EF_DEAD || cg_entities[ground].currentState.eType == ET_BODY))
	{
		const entityState_t* under = &cg_entities[ground].currentState;
		if (under->pos.trType != TR_STATIONARY || under->apos.trType != TR_STATIONARY)
		{
			return 0;
		}
	}
	const int legs = fig->legs;
	const float* vel = fig->velocity;
	const float speed_sq = vel[0] * vel[0] + vel[1] * vel[1];
	const qboolean stand_clip = PM_StandingAnim(legs) || PM_StandingidleAnim(legs) || PM_StandingAtReadyAnim(legs) || PM_SaberStanceAnim(legs)
		|| BG_GunStancePoseAnim(legs) || BG_GunStanceTimedAnim(legs) || PM_InSlopeAnim(legs) ? qtrue : qfalse;
	if (ground != ENTITYNUM_NONE && speed_sq <= FOOTIK_STILL_SPEED * FOOTIK_STILL_SPEED && fabsf(vel[2]) <= FOOTIK_STILL_SPEED
		&& stand_clip)
	{
		return 1;
	}
	// (a stand clip while he still slides: he has just stopped)
	if (cg_footIKMove.integer && (PM_WalkingAnim(legs) || PM_RunningAnim(legs) || stand_clip))
	{
		// (down a flight of stairs he is in the air for a moment at every step)
		if (ground != ENTITYNUM_NONE
			|| st->groundTime > 0 && cg.time >= st->groundTime && cg.time - st->groundTime < FOOTIK_AIR_GRACE_MS && vel[2] > -300.0f)
		{
			return 2;
		}
		// SP 3a9adbe: RUNNING down a flight the box flies from step to step and is in the air longer than that. In a
		// walk / run clip, not rising and not falling fast, he is still led down for as long as there is ground within
		// the pelvis' reach under the box. (Off a real edge there is none; a jump has its own clip.)
		if (ground == ENTITYNUM_NONE && vel[2] > -300.0f && vel[2] <= 20.0f && (PM_WalkingAnim(legs) || PM_RunningAnim(legs)))
		{
			const float bottom = cent->lerpOrigin[2] + fig->bottom;
			const vec3_t start = { cent->lerpOrigin[0], cent->lerpOrigin[1], bottom + 2.0f };
			const vec3_t end = { cent->lerpOrigin[0], cent->lerpOrigin[1], bottom - FOOTIK_MAX_DROP - 6.0f };
			const vec3_t mins = { -4.0f, -4.0f, 0.0f }, maxs = { 4.0f, 4.0f, 1.0f };
			trace_t tr;
			CG_Trace(&tr, start, mins, maxs, end, es->number, MASK_SOLID);
			if (!tr.startsolid && !tr.allsolid && tr.fraction < 1.0f)
			{
				return 2;
			}
		}
	}
	return 0;
}

static void CG_FootIK(centity_t* cent, const vec3_t root_angles)
{
	const entityState_t* es = &cent->currentState;
	const int num = es->number;
	if (!cent->ghoul2 || num < 0 || num >= MAX_GENTITIES || !trap->G2_HaveWeGhoul2Models(cent->ghoul2))
	{
		return;
	}
	const float legs_yaw = root_angles[YAW];
	const vec3_t up = { 0.0f, 0.0f, 1.0f };
	cgFootIK_t* st = &cg_footIkState[num];
	const void* info = cent->ghoul2;
	if (st->info != info)
	{
		memset(st, 0, sizeof * st); // another model instance in this slot (new figure, new model)
		st->info = info;
	}
	if (es->eFlags & EF_DEAD || cent->isRagging || es->eType == ET_BODY)
	{
		if (!cent->isRagging)
		{
			CG_FootIKBodyKeep(num, root_angles, cent->lerpOrigin);
		}
		if (st->sent)
		{
			CG_FootIKOff(cent); // dead: at once
			st->sent = qfalse;
		}
		st->weight = st->drop = st->lift[0] = st->lift[1] = st->hipRoll = st->leanPitch = st->leanSide = st->rise = 0.0f;
		st->groundKnown = qfalse;
		st->lastTime = cg.time;
		return;
	}
	int dt = cg.time - st->lastTime;
	if (st->lastTime == 0 || dt < 0 || dt > 250)
	{
		dt = 0;
		st->weight = st->drop = st->lift[0] = st->lift[1] = st->hipRoll = st->leanPitch = st->leanSide = st->rise = 0.0f; // not updated for a while: start over
		st->groundKnown = qfalse;
		st->stepTime[0] = st->stepTime[1] = 0;
		st->groundTime = 0;
	}
	st->lastTime = cg.time;

	// the figure: the own player from the predicted player state, the others from their entity state
	cgFootIKFig_t fig;
	memset(&fig, 0, sizeof fig);
	fig.own = num == cg.predictedPlayerState.clientNum ? qtrue : qfalse;
	if (fig.own)
	{
		const playerState_t* ps = &cg.predictedPlayerState;
		fig.legs = BG_UnstyleAnim(ps->legsAnim);
		fig.ground = ps->groundEntityNum;
		fig.velocity = ps->velocity;
		fig.pmType = ps->pm_type;
		fig.ducked = ps->pm_flags & PMF_DUCKED || PM_CrouchAnim(ps->legsAnim) ? qtrue : qfalse;
		fig.riding = ps->m_iVehicleNum ? qtrue : qfalse;
		fig.bottom = MINS_Z;
	}
	else
	{
		fig.legs = BG_UnstyleAnim(es->legsAnim);
		fig.ground = es->groundEntityNum;
		fig.velocity = es->pos.trDelta;
		fig.pmType = PM_NORMAL;
		fig.ducked = PM_CrouchAnim(es->legsAnim);
		fig.riding = es->m_iVehicleNum ? qtrue : qfalse;
		// (the box as the server links it: x | z down << 8 | z up + 32 << 16)
		fig.bottom = es->solid && es->solid != SOLID_BMODEL ? -(float)((es->solid >> 8) & 255) : MINS_Z;
	}
	// A figure of its own size (iModelScale: Yoda 2/3) is drawn 24 * (scale - 1) lower - higher when bigger - so that its
	// feet stand where a normal one's would (CG_Player moved lerpOrigin so): its box's bottom is that much nearer to the
	// origin it is drawn at. (DH 2026-12-10: "warum sind yodas beine nicht auf dem boden sondern schwebt?" - his feet were
	// sought 8 under the floor, and both were lifted 8.4 onto it. SP moves only the drawn origin: there it was right.)
	if (es->iModelScale && es->NPC_class != CLASS_VEHICLE && cent->modelScale[2] && cent->modelScale[2] != 1.0f)
	{
		fig.bottom -= 24.0f * (cent->modelScale[2] - 1.0f);
	}
	if (fig.ground != ENTITYNUM_NONE)
	{
		st->groundTime = cg.time;
	}
	for (int leg = 0; leg < 2; leg++)
	{
		if (VectorLengthSquared(st->normal[leg]) < 0.25f)
		{
			VectorCopy(up, st->normal[leg]);
		}
	}

	const int mode = CG_FootIKMode(cent, &fig, st);
	const qboolean want = mode != 0 ? qtrue : qfalse;
	if (mode == 1 || mode == 2 && !PM_WalkingAnim(fig.legs) && !PM_RunningAnim(fig.legs))
	{
		st->wantTime = cg.time;
	}
	if (mode == 1 && st->lastMode == 2)
	{
		st->standTime = cg.time; // he has just stopped
	}
	st->lastMode = mode;
	const float stand_rate = st->standTime > 0 && cg.time >= st->standTime && cg.time - st->standTime < FOOTIK_SETTLE_MS ? FOOTIK_SETTLE_RATE : FOOTIK_RATE;
	st->weight += (want ? 1.0f : -1.0f) * (float)dt / FOOTIK_BLEND_MS;
	if (st->weight > 1.0f)
	{
		st->weight = 1.0f;
	}
	else if (st->weight < 0.0f)
	{
		st->weight = 0.0f;
	}
	const qboolean debug = cg_footIKDebug.integer && cg.time - st->debugTime >= (cg_footIKDebug.integer > 1 ? 0 : 200)
		&& BG_IsHumanoidAnims(CG_EntAnims(cent)) && !(es->eType == ET_NPC && CG_FootIKOddClass(es->NPC_class)) ? qtrue : qfalse;
	if (!want && st->weight <= 0.0f && !debug)
	{
		if (st->sent)
		{
			CG_FootIKOff(cent);
			st->sent = qfalse;
		}
		st->drop = st->lift[0] = st->lift[1] = st->hipRoll = st->leanPitch = st->leanSide = st->rise = 0.0f;
		st->groundKnown = qfalse;
		return;
	}

	// where the feet are: the foot tags in the pose as it is drawn
	vec3_t foot[2] = { { 0 } };
	{
		const int bolt[2] = { trap->G2API_AddBolt(cent->ghoul2, 0, "*l_leg_foot"), trap->G2API_AddBolt(cent->ghoul2, 0, "*r_leg_foot") };
		for (int leg = 0; leg < 2; leg++)
		{
			mdxaBone_t bolt_matrix;
			if (bolt[leg] < 0 || !trap->G2API_GetBoltMatrix(cent->ghoul2, 0, bolt[leg], &bolt_matrix, root_angles, cent->lerpOrigin,
				cg.time, cgs.game_models, cent->modelScale))
			{
				// (2026-12-04) the feet cannot be read / are far from the body (a jump, a dash: the feet the IK held on
				// the ground stay behind): the foot IK goes off. Left on, its last knee / ankle angles froze the lower legs
				if (st->sent)
				{
					CG_FootIKOff(cent);
					st->sent = qfalse;
				}
				st->weight = 0.0f;
				return; // no foot tags
			}
			BG_GiveMeVectorFromMatrix(&bolt_matrix, ORIGIN, foot[leg]);
			for (int i = 0; i < 3; i++)
			{
				if (Q_isnan(foot[leg][i]))
				{
					if (st->sent)
					{
						CG_FootIKOff(cent);
						st->sent = qfalse;
					}
					st->weight = 0.0f;
					return;
				}
			}
			if (DistanceSquared(foot[leg], cent->lerpOrigin) > 48.0f * 48.0f)
			{
				if (st->sent)
				{
					CG_FootIKOff(cent);
					st->sent = qfalse;
				}
				st->weight = 0.0f;
				return;
			}
		}
	}

	// the ground under each foot, as a height over the plane the animation stands on (the box's bottom)
	const float feet_plane = cent->lerpOrigin[2] + fig.bottom;
	const float seconds = (float)dt * 0.001f;
	const qboolean running = mode == 2 && PM_RunningAnim(fig.legs) ? qtrue : qfalse;
	float lead[2][2] = { { 0.0f, 0.0f },{ 0.0f, 0.0f } };
	float foot_speed[2] = { 0.0f, 0.0f };
	if (mode == 2)
	{
		// walking / running: a foot that swings is ahead of itself, one that stands is not - its own speed over the
		// ground, from its place a frame ago
		if (st->prevFootTime > 0 && cg.time > st->prevFootTime && cg.time - st->prevFootTime < 100)
		{
			const float per_second = 1000.0f / (float)(cg.time - st->prevFootTime);
			for (int leg = 0; leg < 2; leg++)
			{
				lead[leg][0] = (foot[leg][0] - st->prevFoot[leg][0]) * per_second * FOOTIK_LEAD_TIME;
				lead[leg][1] = (foot[leg][1] - st->prevFoot[leg][1]) * per_second * FOOTIK_LEAD_TIME;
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
			st->spot[leg][0] = foot[leg][0];
			st->spot[leg][1] = foot[leg][1];
		}
		st->groundKnown = qfalse; // (standing again takes its spots anew)
	}
	else if (!st->groundKnown || DistanceSquared(st->spotOrigin, cent->lerpOrigin) > 4.0f || fabsf(AngleSubtract(st->spotYaw, legs_yaw)) > 8.0f
		|| st->spotAnim != fig.legs
		|| (foot[0][0] - st->spot[0][0]) * (foot[0][0] - st->spot[0][0]) + (foot[0][1] - st->spot[0][1]) * (foot[0][1] - st->spot[0][1]) > 36.0f
		|| (foot[1][0] - st->spot[1][0]) * (foot[1][0] - st->spot[1][0]) + (foot[1][1] - st->spot[1][1]) * (foot[1][1] - st->spot[1][1]) > 36.0f)
	{
		// standing: the spots are taken anew when he has moved, turned, changed his clip, or a foot is far from its spot
		for (int leg = 0; leg < 2; leg++)
		{
			st->spot[leg][0] = foot[leg][0];
			st->spot[leg][1] = foot[leg][1];
		}
		VectorCopy(cent->lerpOrigin, st->spotOrigin);
		st->spotYaw = legs_yaw;
		st->spotAnim = fig.legs;
	}
	for (int leg = 0; leg < 2; leg++)
	{
		st->prevFoot[leg][0] = foot[leg][0];
		st->prevFoot[leg][1] = foot[leg][1];
	}
	st->prevFootTime = cg.time;
	float lift_ground[2] = { 0.0f, 0.0f }; // the ground a foot has to clear: under it and (walking) a little ahead of it
	for (int leg = 0; leg < 2; leg++)
	{
		const vec3_t start = { st->spot[leg][0], st->spot[leg][1], feet_plane + FOOTIK_TRACE_UP };
		const vec3_t end = { st->spot[leg][0], st->spot[leg][1], feet_plane - FOOTIK_MAX_DROP - 6.0f };
		const vec3_t mins = { -2.0f, -2.0f, 0.0f }, maxs = { 2.0f, 2.0f, 1.0f };
		trace_t tr;
		qboolean on_body;
		CG_FootIKGround(&tr, start, mins, maxs, end, num, &on_body);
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
		if (mode == 2 || !st->groundKnown)
		{
			st->ground[leg] = raw;
			st->groundOk[leg] = ok;
			st->groundBody[leg] = on_body;
			VectorCopy(nrm, st->groundNormal[leg]);
			st->candTime[leg] = 0;
		}
		else if (ok == st->groundOk[leg] && fabsf(raw - st->ground[leg]) < 2.0f)
		{
			st->ground[leg] = raw; // the same ground, a little higher or lower
			st->groundBody[leg] = on_body;
			VectorCopy(nrm, st->groundNormal[leg]);
			st->candTime[leg] = 0;
		}
		else if (st->candTime[leg] == 0 || ok != st->candOk[leg] || fabsf(raw - st->cand[leg]) >= 2.0f)
		{
			st->cand[leg] = raw; // another height: it has to hold a moment
			st->candOk[leg] = ok;
			st->candBody[leg] = on_body;
			st->candTime[leg] = cg.time;
		}
		else if (cg.time - st->candTime[leg] >= FOOTIK_EDGE_MS)
		{
			if (mode == 1 && ok && st->groundOk[leg] && fabsf(raw - st->ground[leg]) >= FOOTIK_STEP_JUMP)
			{
				st->stepTime[leg] = cg.time; // onto another step: the foot takes it as a step
			}
			st->ground[leg] = raw;
			st->groundOk[leg] = ok;
			st->groundBody[leg] = on_body;
			VectorCopy(nrm, st->groundNormal[leg]);
			st->candTime[leg] = 0;
		}
		lift_ground[leg] = st->ground[leg];
		if (mode == 2 && (fabsf(lead[leg][0]) > 0.5f || fabsf(lead[leg][1]) > 0.5f))
		{
			// the step a swinging foot is about to reach: it has to be over it before it is there
			const vec3_t start2 = { foot[leg][0] + lead[leg][0], foot[leg][1] + lead[leg][1], feet_plane + FOOTIK_TRACE_UP };
			const vec3_t end2 = { start2[0], start2[1], feet_plane - FOOTIK_MAX_DROP - 6.0f };
			qboolean ahead_body;
			CG_FootIKGround(&tr, start2, mins, maxs, end2, num, &ahead_body);
			if (!tr.startsolid && !tr.allsolid && tr.fraction < 1.0f)
			{
				float ahead = tr.endpos[2] - feet_plane;
				if (ahead > FOOTIK_MAX_LIFT)
				{
					ahead = FOOTIK_MAX_LIFT;
				}
				if (!st->groundOk[leg] || ahead > lift_ground[leg])
				{
					lift_ground[leg] = ahead;
				}
			}
		}
	}
	if (mode != 2)
	{
		st->groundKnown = qtrue;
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
	const float speed = sqrtf(fig.velocity[0] * fig.velocity[0] + fig.velocity[1] * fig.velocity[1]);
	if (mode == 2)
	{
		// walking / running: the pelvis goes to the ground under his MIDDLE - the mean of five places along his way
		float dir[2] = { cosf(DEG2RAD(legs_yaw)), sinf(DEG2RAD(legs_yaw)) };
		if (speed > 20.0f)
		{
			dir[0] = fig.velocity[0] / speed;
			dir[1] = fig.velocity[1] / speed;
		}
		float sum = 0.0f, sum_along = 0.0f;
		int found = 0;
		for (int i = -2; i <= 2; i++)
		{
			const float along = (float)i * FOOTIK_LINE_STEP;
			const vec3_t start = { cent->lerpOrigin[0] + dir[0] * along, cent->lerpOrigin[1] + dir[1] * along, feet_plane + FOOTIK_TRACE_UP };
			const vec3_t end = { start[0], start[1], feet_plane - FOOTIK_MAX_DROP - 6.0f };
			const vec3_t mins = { -2.0f, -2.0f, 0.0f }, maxs = { 2.0f, 2.0f, 1.0f };
			trace_t tr;
			qboolean on_body;
			CG_FootIKGround(&tr, start, mins, maxs, end, num, &on_body);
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
			centre_ground = sum / (float)found;
			want_drop = centre_ground;
			if (found == 5)
			{
				// ... and lower when the ground falls away ahead of him (down a flight of stairs, down a slope) ...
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
		// ... and never so low that a foot that stands had to be raised by more than max_lift (the foot that swings -
		// clearly the faster of the two over the ground - does not count)
		if (fabsf(foot_speed[0] - foot_speed[1]) > FOOTIK_SWING_SPEED)
		{
			swing = foot_speed[0] > foot_speed[1] ? 0 : 1;
		}
		for (int leg = 0; leg < 2; leg++)
		{
			if (leg != swing && st->groundOk[leg] && st->ground[leg] - max_lift > floor_drop)
			{
				floor_drop = st->ground[leg] - max_lift;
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
		both_folded = st->drop < floor_drop - 0.5f ? qtrue : qfalse;
	}
	else
	{
		// standing: down to the lower ground ...
		qboolean any = qfalse;
		float highest = 0.0f;
		for (int leg = 0; leg < 2; leg++)
		{
			if (!st->groundOk[leg])
			{
				continue;
			}
			if (st->ground[leg] < want_drop)
			{
				want_drop = st->ground[leg];
			}
			if (!any || st->ground[leg] > highest)
			{
				highest = st->ground[leg];
			}
			any = qtrue;
		}
		// ... but not so far that the foot on the higher ground had to be raised by more than max_lift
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
		body_rise = st->groundOk[0] && st->groundOk[1] && st->groundBody[0] && st->groundBody[1]
			? (st->ground[0] < st->ground[1] ? st->ground[0] : st->ground[1]) : 0.0f;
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
		st->rise += (body_rise - st->rise) * (1.0f - expf(-(mode == 2 ? FOOTIK_BODY_RISE_RATE : stand_rate) * seconds));
	}
	// The pelvis follows. Walking / running: in WORLD height - a step up of the box does not reach it.
	if (mode == 2)
	{
		if (!st->worldKnown || dt <= 0)
		{
			st->pelvisWorld = st->pelvisAim = feet_plane + st->drop; // from where the pelvis is
			st->worldKnown = qtrue;
		}
		// (two steps of smoothing, each twice as fast; down: faster the faster he goes)
		const float target = feet_plane + want_drop;
		const float down_by_speed = speed / FOOTIK_DOWN_SPEED < 1.0f ? 1.0f : (speed / FOOTIK_DOWN_SPEED > FOOTIK_DOWN_SPEED_MOST ? FOOTIK_DOWN_SPEED_MOST : speed / FOOTIK_DOWN_SPEED);
		const float rate = 2.0f * (target > st->pelvisWorld ? (both_folded ? FOOTIK_MOVE_UP_FAST : FOOTIK_MOVE_UP_RATE) : FOOTIK_MOVE_DOWN_RATE * down_by_speed);
		const float follow = dt > 0 ? 1.0f - expf(-rate * seconds) : 0.0f;
		st->pelvisAim += (target - st->pelvisAim) * follow;
		st->pelvisWorld += (st->pelvisAim - st->pelvisWorld) * follow;
		st->drop = st->pelvisWorld - feet_plane;
		if (st->drop > 0.0f)
		{
			st->drop = 0.0f;
		}
		else if (st->drop < -FOOTIK_MAX_DROP)
		{
			st->drop = -FOOTIK_MAX_DROP;
		}
		st->pelvisWorld = feet_plane + st->drop;
		if (st->pelvisAim > feet_plane)
		{
			st->pelvisAim = feet_plane;
		}
	}
	else
	{
		st->worldKnown = qfalse;
		if (dt > 0)
		{
			st->drop += (want_drop - st->drop) * (1.0f - expf(-stand_rate * seconds));
		}
	}
	// each ankle up by what its ground is higher than the pelvis has come down (walking: against where the pelvis IS)
	for (int leg = 0; leg < 2; leg++)
	{
		float want_lift = st->groundOk[leg] || mode == 2 ? lift_ground[leg] - (mode == 2 ? st->drop + st->rise : want_drop + body_rise) : 0.0f;
		if (!want || want_lift < 0.0f)
		{
			want_lift = 0.0f;
		}
		else if (want_lift > max_lift)
		{
			want_lift = max_lift;
		}
		const float lift_rate = mode == 2 ? (want_lift > st->lift[leg] ? FOOTIK_MOVE_LIFT_RATE : FOOTIK_MOVE_SINK_RATE) : stand_rate;
		st->lift[leg] += (want_lift - st->lift[leg]) * (dt > 0 ? 1.0f - expf(-lift_rate * seconds) : 0.0f);
	}
	const float follow_tilt = dt > 0 ? 1.0f - expf(-FOOTIK_TILT_RATE * seconds) : 0.0f;
	const float on = cg_footIK.integer ? st->weight : 0.0f;
	const float use_drop = (st->drop + st->rise) * on;
	float use_lift[2] = { st->lift[0] * on, st->lift[1] * on };
	vec3_t fwd = { 0 }, right = { 0 };
	const vec3_t yaw_angles = { 0.0f, legs_yaw, 0.0f };
	AngleVectors(yaw_angles, fwd, right, NULL);
	vec3_t model_normal[2] = { { 0.0f, 0.0f, 1.0f },{ 0.0f, 0.0f, 1.0f } };
	qboolean tilted = qfalse;
	const float min_z = cosf(DEG2RAD(FOOTIK_MAX_TILT));
	for (int leg = 0; leg < 2; leg++)
	{
		// a foot that changes to another step while he stands: a small arc on the way
		if (st->stepTime[leg] > 0 && cg.time >= st->stepTime[leg] && cg.time - st->stepTime[leg] < FOOTIK_STEP_MS)
		{
			use_lift[leg] += FOOTIK_STEP_ARC * sinf(M_PI * (float)(cg.time - st->stepTime[leg]) / (float)FOOTIK_STEP_MS) * on;
		}
		// the foot along its ground
		const float* target = want && cg_footIKTilt.integer && st->groundOk[leg] ? st->groundNormal[leg] : up;
		for (int i = 0; i < 3; i++)
		{
			st->normal[leg][i] += (target[i] - st->normal[leg][i]) * follow_tilt;
		}
		if (VectorNormalize(st->normal[leg]) < 0.01f)
		{
			VectorCopy(up, st->normal[leg]);
		}
		vec3_t n = { st->normal[leg][0] * on, st->normal[leg][1] * on, 1.0f + (st->normal[leg][2] - 1.0f) * on };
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
	// the lean. Standing: the pelvis rolls towards the foot that stands higher. Walking / running: he leans into the
	// slope under his way - forward up a flight of stairs or a slope, back down it; along his way.
	float want_roll = 0.0f, want_pitch = 0.0f, want_side = 0.0f;
	if (want && cg_footIKLean.integer)
	{
		if (mode == 1)
		{
			want_roll = FOOTIK_HIP_ROLL * (st->lift[0] - st->lift[1]);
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
	st->hipRoll += (want_roll - st->hipRoll) * follow_lean;
	st->leanPitch += (want_pitch - st->leanPitch) * follow_lean;
	st->leanSide += (want_side - st->leanSide) * follow_lean;
	const float use_roll = st->hipRoll * on, use_pitch = st->leanPitch * on, use_side = st->leanSide * on;
	// given to the renderer
	const float model_scale = cent->modelScale[2] > 0.0f ? cent->modelScale[2] : 1.0f;
	if (fabsf(use_drop) > 0.02f || use_lift[0] > 0.02f || use_lift[1] > 0.02f || tilted || fabsf(use_roll) > 0.05f || fabsf(use_pitch) > 0.05f
		|| fabsf(use_side) > 0.05f)
	{
		CG_FootIKSend(cent, 1.0f, use_drop / model_scale, use_lift[0] / model_scale, use_lift[1] / model_scale, model_normal[0], model_normal[1],
			use_roll, use_pitch, use_side, cg_footIKDebug.integer > 1 && fig.own ? qtrue : qfalse);
		st->sent = qtrue;
	}
	else if (st->sent)
	{
		CG_FootIKOff(cent);
		st->sent = qfalse;
	}

	if (debug)
	{
		st->debugTime = cg.time;
		// ("under foot": the ground straight under each foot tag, traced for this line alone)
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
		// (the feet as they are drawn: how high each foot tag is over its own ground - on flat ground under 1)
		Com_Printf("FUSSIK t %d ent %d %s want %d w %.2f legs %s | ground L %.1f%s%s R %.1f%s%s | drop %.1f (body rise %.1f) lift %.1f %.1f | drawn foot over its ground L %.1f R %.1f | tilt z %.2f %.2f | under foot L %.1f R %.1f | org %.0f %.0f %.0f yaw %.0f feet %.0f %.0f / %.0f %.0f | mid %.1f floor %.1f swing %d | lean roll %.1f fwd %.1f side %.1f\n",
			cg.time, num, fig.own ? "player" : (es->eType == ET_NPC ? "npc" : "client"), mode, st->weight,
			fig.legs >= 0 && fig.legs < MAX_ANIMATIONS && animTable[fig.legs].name ? animTable[fig.legs].name : "?",
			st->ground[0], st->groundOk[0] ? "" : "(none)", st->groundBody[0] ? "(body)" : "", st->ground[1], st->groundOk[1] ? "" : "(none)",
			st->groundBody[1] ? "(body)" : "", use_drop, st->rise * on, use_lift[0], use_lift[1],
			foot[0][2] - feet_plane - st->ground[0], foot[1][2] - feet_plane - st->ground[1], model_normal[0][2], model_normal[1][2],
			under[0], under[1], cent->lerpOrigin[0], cent->lerpOrigin[1], cent->lerpOrigin[2], legs_yaw, st->spot[0][0], st->spot[0][1], st->spot[1][0], st->spot[1][1],
			centre_ground, floor_drop, swing, use_roll, use_pitch, use_side);
	}
}

/*
An SP map's breath (its worldspawn "breath", CS_BREATH), as SP's CG_BreathPuffs: a puff of cold breath at the mouth
every 3 seconds (every 300 ms while talking), bubbles instead under water - hoth2, hoth3 and t3_rift have cold breath,
yavin2 bubbles. MP did not draw it at all. Not for the dead, not for one's own player in first person (SP: not while
its body is not drawn).
*/
static void CG_MapBreathPuffs(centity_t* cent, clientInfo_t* ci)
{
	mdxaBone_t bolt_matrix = { 0 };
	vec3_t mouth = { 0 };

	if (!ci || ci->breathPuffTime > cg.time || !cent->ghoul2
		|| cent->currentState.eFlags & (EF_DEAD | EF_NODRAW))
	{
		return;
	}
	const int breath = atoi(CG_ConfigString(CS_BREATH));
	if (breath <= 0 || breath > 3)
	{
		return;
	}
	if (cent->currentState.number == cg.snap->ps.clientNum && !cg.renderingThirdPerson
		&& !(cg_trueguns.integer || cent->currentState.weapon == WP_MELEE || cent->currentState.weapon == WP_SABER))
	{
		return;
	}

	const int bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "*head_front");
	if (bolt == -1
		|| !trap->G2API_GetBoltMatrix(cent->ghoul2, 0, bolt, &bolt_matrix, cent->turAngles, cent->lerpOrigin, cg.time,
			cgs.game_models, cent->modelScale))
	{
		return;
	}
	BG_GiveMeVectorFromMatrix(&bolt_matrix, ORIGIN, mouth);

	const int contents = CG_PointContents(mouth, -1);
	if (contents & (CONTENTS_SLIME | CONTENTS_LAVA))
	{
		return;
	}
	if (contents & CONTENTS_WATER && (breath == 1 || breath == 3))
	{
		trap->FX_PlayBoltedEffectID(cgs.effects.mapWaterBreath, mouth, cent->ghoul2, bolt, cent->currentState.number, 0,
			0, qtrue);
	}
	else if (!(contents & CONTENTS_WATER) && (breath == 1 || breath == 2))
	{
		trap->FX_PlayBoltedEffectID(cgs.effects.mapBreath, mouth, cent->ghoul2, bolt, cent->currentState.number, 0, 0,
			qtrue);
	}
	ci->breathPuffTime = cg.time + (trap->S_GetVoiceVolume(cent->currentState.number) > 0 ? 300 : 3000);
}

// modern ledge grab (g_ledgeGrabModern, bg_pmove.c PM_LedgeMoveModern): in a pull up the box goes up, then over the edge,
// while the clip moves the body itself - draw the model off the box by the difference, so the hands and feet stay on
// the ledge and the last frame is drawn where the stand pose after it is
// The mantle (bg_pmove.c PM_CheckMantle): the pull up is entered part way through its clip. EV_LEDGE_MANTLE says
// where; the clip is put there and kept to it while it plays - the anim itself is set from its first frame like any
// other, and for another player the event can come a snapshot after it.
static float cg_mantleQ[MAX_GENTITIES];
static int cg_mantleTime[MAX_GENTITIES];

void CG_LedgeMantleStart(const int entNum, const int parm)
{
	if (entNum >= 0 && entNum < MAX_GENTITIES)
	{
		cg_mantleQ[entNum] = Com_Clamp(0.0f, 1.0f, parm / 255.0f);
		cg_mantleTime[entNum] = cg.time > 0 ? cg.time : 1;
	}
}

static void CG_LedgeMantleSync(centity_t* cent)
{
	const int num = cent->currentState.number;
	const int legs_anim = cent->currentState.legsAnim;
	const animation_t* anim;
	float frame = 0.0f, want;
	int step, first, last;

	if (num < 0 || num >= MAX_GENTITIES || !cg_mantleTime[num])
	{
		return;
	}
	if (!cent->ghoul2 || legs_anim < 0 || legs_anim >= MAX_TOTALANIMATIONS || !BG_LedgePullAnim(legs_anim))
	{
		// the anim is not here yet, or the climb is over
		if (cg.time - cg_mantleTime[num] > 300 || cg.time < cg_mantleTime[num])
		{
			cg_mantleTime[num] = 0;
		}
		return;
	}
	anim = &CG_EntAnims(cent)[legs_anim];
	step = abs(anim->frameLerp);
	first = anim->firstFrame;
	last = anim->firstFrame + anim->numFrames;
	if (anim->numFrames < 2 || step <= 0 || anim->frameLerp < 0)
	{
		cg_mantleTime[num] = 0;
		return;
	}
	want = first + cg_mantleQ[num] * (anim->numFrames - 1) + (float)(cg.time - cg_mantleTime[num]) / step;
	if (cg.time < cg_mantleTime[num] || want >= last - 1)
	{
		cg_mantleTime[num] = 0; // played out
		return;
	}
	if (!trap->G2API_GetBoneFrame(cent->ghoul2, "model_root", cg.time, &frame, cgs.game_models, 0)
		|| fabs(frame - want) < 1.0f)
	{
		return;
	}
	// both halves to that frame (the clip plays on the whole body), blending from the pose he came in
	{
		const int flags = BONE_ANIM_OVERRIDE_FREEZE | (cg_animBlend.integer ? BONE_ANIM_BLEND : 0);
		const float speed = 50.0f / anim->frameLerp;

		trap->G2API_SetBoneAnim(cent->ghoul2, 0, "model_root", first, last, flags, speed, cg.time, want, 100);
		if (!cent->noLumbar && cent->currentState.torsoAnim == legs_anim)
		{
			trap->G2API_SetBoneAnim(cent->ghoul2, 0, "lower_lumbar", first, last, flags, speed, cg.time, want, 100);
			if (BG_AnimSetIsHumanoidLike(cent->localAnimIndex))
			{
				trap->G2API_SetBoneAnim(cent->ghoul2, 0, "Motion", first, last, flags, speed, cg.time, want, 100);
			}
		}
	}
}

static void CG_LedgeClimbOffset(const centity_t* cent, vec3_t origin)
{
	const int legs_anim = cent->currentState.legsAnim;
	const animation_t* anims;
	const animation_t* anim;
	float frame = 0.0f, up = 0.0f, fwd = 0.0f;
	vec3_t yaw_angles = { 0 }, dir = { 0 };

	if (!g_ledgeGrabModern.integer || !cent->ghoul2 || legs_anim < 0 || legs_anim >= MAX_TOTALANIMATIONS
		|| !BG_LedgePullAnim(legs_anim))
	{
		return;
	}
	anims = CG_EntAnims(cent);
	anim = &anims[legs_anim];
	if (anim->numFrames < 2
		|| !trap->G2API_GetBoneFrame(cent->ghoul2, "model_root", cg.time, &frame, cgs.game_models, 0))
	{
		return;
	}
	BG_LedgeClimbDrawOffset(legs_anim, Com_Clamp(0.0f, 1.0f, (frame - anim->firstFrame) / (anim->numFrames - 1)),
		cent->currentState.iModelScale > 0 && cent->currentState.iModelScale != 100
		? Com_Clamp(0.1f, 4.0f, cent->currentState.iModelScale / 100.0f) : 1.0f, &up, &fwd);
	VectorSet(yaw_angles, 0, cent->lerpAngles[YAW], 0);
	AngleVectors(yaw_angles, dir, NULL, NULL);
	VectorMA(origin, fwd, dir, origin);
	origin[2] += up;
}

void CG_Player(centity_t* cent)
{
	clientInfo_t* ci = NULL;
	refEntity_t legs = { 0 };
	refEntity_t torso = { 0 };
	int renderfx = 0;
	qboolean shadow = qfalse;
	float shadowPlane = 0;
	vec3_t root_angles = { 0 };
	float angle = 0.0f;
	vec3_t angles = { 0 }, dir = { 0 }, elevated = { 0 };
	int iwantout = 0;
	int team = 0;
	mdxaBone_t boltMatrix = { 0 }, l_hand_matrix = { 0 };
	int do_alpha = 0;
	qboolean got_l_hand_matrix = qfalse;
	qboolean g2_has_weapon = qfalse;
	qboolean draw_player_saber = qfalse;
	qboolean check_droid_shields = qfalse;
	int health = 0;

	if (!cent || !cg.snap)
	{
		return; /* or continue / skip this block as appropriate */
	}
	//first if we are not an npc and we are using an emplaced gun then make sure our
	//angles are visually capped to the constraints (otherwise it's possible to lerp
	//a little outside and look kind of twitchy)
	if (cent->currentState.weapon == WP_EMPLACED_GUN &&
		cent->currentState.otherentityNum2)
	{
		float emp_yaw = 0.0f;

		if (BG_EmplacedView(cent->lerpAngles, cg_entities[cent->currentState.otherentityNum2].currentState.angles,
			&emp_yaw, cg_entities[cent->currentState.otherentityNum2].currentState.origin2[0]))
		{
			cent->lerpAngles[YAW] = emp_yaw;
		}
	}

	// sitting in an SP emplaced gun chair (g_weapon.c, 2026-11-18): drawn in its seat, the chair turned the way he looks
	// (as SP cg_players.cpp)
	if (cent->currentState.weapon == WP_EMPLACED_GUN && cent->currentState.otherentityNum2 > 0
		&& cent->currentState.otherentityNum2 < ENTITYNUM_WORLD
		&& cg_entities[cent->currentState.otherentityNum2].currentState.origin2[1] > 0.5f
		&& cg_entities[cent->currentState.otherentityNum2].ghoul2)
	{
		centity_t* chair = &cg_entities[cent->currentState.otherentityNum2];
		const int seat = trap->G2API_AddBolt(chair->ghoul2, 0, "*seat");

		if (seat >= 0)
		{
			mdxaBone_t seat_matrix = { 0 };
			vec3_t chair_angles = { 0 };

			VectorSet(chair_angles, 0, cent->lerpAngles[YAW], 0);
			if (trap->G2API_GetBoltMatrix(chair->ghoul2, 0, seat, &seat_matrix, chair_angles, chair->lerpOrigin, cg.time,
				cgs.game_models, chair->modelScale))
			{
				BG_GiveMeVectorFromMatrix(&seat_matrix, ORIGIN, cent->lerpOrigin);
			}
		}
	}

	if (cent->currentState.iModelScale)
	{
		//if the server says we have a custom scale then set it now.
		cent->modelScale[0] = cent->modelScale[1] = cent->modelScale[2] = cent->currentState.iModelScale / 100.0f;
		if (cent->currentState.NPC_class != CLASS_VEHICLE)
		{
			if (cent->modelScale[2] && cent->modelScale[2] != 1.0f)
			{
				cent->lerpOrigin[2] += 24 * (cent->modelScale[2] - 1);
			}
		}
	}
	else
	{
		VectorClear(cent->modelScale);
	}

	if ((cg_smoothClients.integer || cent->currentState.heldByClient) && (cent->currentState.groundEntityNum >=
		ENTITYNUM_WORLD || cent->currentState.eType == ET_TERRAIN) &&
		!(cent->currentState.eFlags2 & EF2_HYPERSPACE) && cg.predictedPlayerState.m_iVehicleNum != cent->currentState.
		number)
	{
		//always smooth when being thrown
		vec3_t pos_dif = { 0 };
		float smooth_factor = 0.0f;
		int k = 0;
		float f_tolerance = 20000.0f;

		if (cent->currentState.heldByClient)
		{
			//smooth the origin more when in this state, because movement is origin-based on server.
			smooth_factor = 0.2f;
		}
		else if (cent->currentState.powerups & 1 << PW_SPEED)
		{
			//we're moving fast so don't smooth as much
			smooth_factor = 0.6f;
		}
		else if (cent->currentState.eType == ET_NPC && cent->currentState.NPC_class == CLASS_VEHICLE &&
			cent->m_pVehicle && cent->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
		{
			//greater smoothing for flying vehicles, since they move so fast
			f_tolerance = 6000000.0f; //500000.0f; //yeah, this is so wrong..but..
			smooth_factor = 0.5f;
		}
		else
		{
			smooth_factor = 0.5f;
		}

		if (DistanceSquared(cent->beamEnd, cent->lerpOrigin) > smooth_factor * f_tolerance) //10000
		{
			VectorCopy(cent->lerpOrigin, cent->beamEnd);
		}

		VectorSubtract(cent->lerpOrigin, cent->beamEnd, pos_dif);

		for (k = 0; k < 3; k++)
		{
			cent->beamEnd[k] = cent->beamEnd[k] + pos_dif[k] * smooth_factor;
			cent->lerpOrigin[k] = cent->beamEnd[k];
		}
	}
	else
	{
		VectorCopy(cent->lerpOrigin, cent->beamEnd);
	}

	if (cent->currentState.m_iVehicleNum &&
		cent->currentState.NPC_class != CLASS_VEHICLE)
	{
		//this player is riding a vehicle
		centity_t* veh = &cg_entities[cent->currentState.m_iVehicleNum];

		cent->lerpAngles[YAW] = veh->lerpAngles[YAW];

		//Attach ourself to the vehicle
		if (veh->m_pVehicle &&
			cent->playerState &&
			veh->playerState &&
			cent->ghoul2 &&
			veh->ghoul2)
		{
			if (veh->currentState.owner != cent->currentState.clientNum)
			{
				//FIXME: what about visible passengers?
				if (CG_VehicleAttachDroidUnit(cent))
				{
					check_droid_shields = qtrue;
				}
			}
			// fix for screen blinking when spectating person on vehicle and then
			// switching to someone else, often happens on siege
			else if (veh->currentState.owner != ENTITYNUM_NONE &&
				cent->playerState->clientNum != cg.snap->ps.clientNum)
			{
				//has a pilot...???
				vec3_t old_ps_org = { 0 };

				//make sure it has its pilot and parent set
				veh->m_pVehicle->m_pPilot = (bgEntity_t*)&cg_entities[veh->currentState.owner];
				veh->m_pVehicle->m_pParentEntity = (bgEntity_t*)veh;

				VectorCopy(veh->playerState->origin, old_ps_org);

				//update the veh's playerstate org for getting the bolt
				VectorCopy(veh->lerpOrigin, veh->playerState->origin);
				VectorCopy(cent->lerpOrigin, cent->playerState->origin);

				//Now do the attach
				VectorCopy(veh->lerpAngles, veh->playerState->viewangles);
				veh->m_pVehicle->m_pVehicleInfo->AttachRiders(veh->m_pVehicle);

				//copy the "playerstate origin" to the lerpOrigin since that's what we use to display
				VectorCopy(cent->playerState->origin, cent->lerpOrigin);

				VectorCopy(old_ps_org, veh->playerState->origin);
			}
		}
	}

	// the client number is stored in clientNum.  It can't be derived
	// from the entity number, because a single client may have
	// multiple corpses on the level using the same clientinfo
	if (cent->currentState.eType != ET_NPC)
	{
		int clientNum = 0;
		clientNum = cent->currentState.clientNum;
		if (clientNum < 0 || clientNum >= MAX_CLIENTS)
		{
			trap->Error(ERR_DROP, "Bad clientNum on player entity");
		}
		ci = &cgs.clientinfo[clientNum];

		// SJE: creatures and the handless / weaponless droids animate the whole body with the legs anim (as NPC droids
		// without a lower_lumbar do); their torso weapon anims mean nothing for these skeletons
		cent->noLumbar = ci->creatureSkel && BG_ClassIsWholeBody(cent->currentState.botclass) ? qtrue : qfalse;
	}
	else
	{
		if (!cent->npcClient)
		{
			CG_CreateNPCClient(&cent->npcClient); //allocate memory for it

			if (!cent->npcClient)
			{
				assert(0);
				return;
			}

			memset(cent->npcClient, 0, sizeof(clientInfo_t));
			cent->npcClient->ghoul2Model = NULL;
			cg_npcSaberKnown[cent->currentState.number] = qfalse;
			cent->npcClient->gender = FindGender(CG_ConfigString(CS_MODELS + cent->currentState.modelIndex), cent);
		}

		assert(cent->npcClient);

		CG_NPCSaberRefresh(cent); // breakable saber staffs: the broken pieces

		if (cent->npcClient->ghoul2Model != cent->ghoul2 && cent->ghoul2)
		{
			cent->npcClient->ghoul2Model = cent->ghoul2;
			if (BG_AnimSetIsHumanoidLike(cent->localAnimIndex))
			{
				cent->npcClient->bolt_rhand = trap->G2API_AddBolt(cent->npcClient->ghoul2Model, 0, "*r_hand");
				cent->npcClient->bolt_lhand = trap->G2API_AddBolt(cent->npcClient->ghoul2Model, 0, "*l_hand");

				//rhand must always be first bolt. lhand always second. Whichever you want the
				//jetpack bolted to must always be third.
				trap->G2API_AddBolt(cent->npcClient->ghoul2Model, 0, "*chestg");

				//claw bolts
				trap->G2API_AddBolt(cent->npcClient->ghoul2Model, 0, "*r_hand_cap_r_arm");
				trap->G2API_AddBolt(cent->npcClient->ghoul2Model, 0, "*l_hand_cap_l_arm");

				cent->npcClient->bolt_head = trap->G2API_AddBolt(cent->npcClient->ghoul2Model, 0, "*head_top");
				if (cent->npcClient->bolt_head == -1)
				{
					cent->npcClient->bolt_head = trap->G2API_AddBolt(cent->npcClient->ghoul2Model, 0, "ceyebrow");
				}
				cent->npcClient->bolt_motion = trap->G2API_AddBolt(cent->npcClient->ghoul2Model, 0, "Motion");
				cent->npcClient->bolt_llumbar = trap->G2API_AddBolt(cent->npcClient->ghoul2Model, 0, "lower_lumbar");
			}
			else
			{
				cent->npcClient->bolt_rhand = -1;
				cent->npcClient->bolt_lhand = -1;
				cent->npcClient->bolt_head = -1;
				cent->npcClient->bolt_motion = -1;
				cent->npcClient->bolt_llumbar = -1;
			}
			cent->npcClient->team = TEAM_FREE;
			cent->npcClient->infoValid = qtrue;
		}
		ci = cent->npcClient;
	}

	// it is possible to see corpses from disconnected players that may
	// not have valid clientinfo
	if (!ci->infoValid)
	{
		return;
	}

	// if in a duel, don't render players outside of duel
	if (cg.snap->ps.duelInProgress &&
		cent->currentState.clientNum != cg.snap->ps.clientNum && cent->currentState.clientNum != cg.snap->ps.
		duelIndex)
	{
		// duel in progress, don't render any player not part of the duel
		return;
	}

	// Add the player to the radar if on the same team and its a team game
	CG_AddRadarEnt(cent);

	if (cent->currentState.eType == ET_NPC)
	{
		//add vehicles (already on the radar above: twice drew every NPC twice, 2026-11-18)
		if (cent->currentState.NPC_class == CLASS_VEHICLE && CG_InFighter())
		{
			//this is a vehicle, bracket it
			if (cg.predictedPlayerState.m_iVehicleNum != cent->currentState.clientNum)
			{
				//don't add the vehicle I'm in... :)
				CG_AddBracketedEnt(cent);
			}
		}
	}

	if (!cent->ghoul2)
	{
		//not ready yet?
#ifdef _DEBUG
		Com_Printf("WARNING: Client %i has a null ghoul2 instance\n", cent->currentState.number);
#endif
		trap->G2API_ClearAttachedInstance(cent->currentState.number);

		if (ci->ghoul2Model &&
			trap->G2_HaveWeGhoul2Models(ci->ghoul2Model))
		{
#ifdef _DEBUG
			Com_Printf("Clientinfo instance was valid, duplicating for cent\n");
#endif
			trap->G2API_DuplicateGhoul2Instance(ci->ghoul2Model, &cent->ghoul2);

			//Attach the instance to this entity num so we can make use of client-server
			//shared operations if possible.
			trap->G2API_AttachInstanceToEntNum(cent->ghoul2, cent->currentState.number, qfalse);

			if (trap->G2API_AddBolt(cent->ghoul2, 0, "face") == -1)
			{
				//check now to see if we have this bone for setting anims and such
				cent->noFace = qtrue;
			}

			cent->localAnimIndex = CG_G2SkelForModel(cent->ghoul2);
			cent->eventAnimIndex = CG_G2EvIndexForModel(cent->ghoul2, cent->localAnimIndex);
		}
		return;
	}

	if (cent->currentState.eType != ET_NPC)
	{
		CG_PlayerCheckAnimIndex(cent); // players and corpses (NPCs choose their set in CG_NPC_..., CG_G2SkelForModel isn't theirs)
	}

	if (ci->superSmoothTime)
	{
		//do crazy smoothing
		if (ci->superSmoothTime > cg.time)
		{
			//do it
			trap->G2API_AbsurdSmoothing(cent->ghoul2, qtrue);
		}
		else
		{
			//turn it off
			ci->superSmoothTime = 0;
			trap->G2API_AbsurdSmoothing(cent->ghoul2, qfalse);
		}
	}

	if (cg.predictedPlayerState.pm_type == PM_INTERMISSION)
	{
		//don't show all this shit during intermission
		if (cent->currentState.eType == ET_NPC
			&& cent->currentState.NPC_class != CLASS_VEHICLE)
		{
			//NPC in intermission
		}
		else
		{
			//don't render players or vehicles in intermissions, allow other NPCs for scripts
			return;
		}
	}

	CG_VehicleEffects(cent);

	// SJE: a class with the jets built into its model (the rockettrooper) has a working jetpack but no jetpack
	// model: its flames come from the model's own *jet1/*jet2 below
	if (cent->currentState.eFlags & EF_JETPACK && !(cent->currentState.eFlags & EF_DEAD) &&
		cg_g2JetpackInstance && !BG_ClassHasBuiltInJetpack(cent->currentState.botclass))
	{
		//should have a jetpack attached
		//1 is rhand weap, 2 is lhand weap (akimbo sabs), 3 is jetpack
		if (!trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 3))
		{
			trap->G2API_CopySpecificGhoul2Model(cg_g2JetpackInstance, 0, cent->ghoul2, 3);
		}

		if (cent->currentState.eFlags & EF_JETPACK_ACTIVE)
		{
			mdxaBone_t mat = { 0 };
			int n = 0;

			while (n < 2)
			{
				vec3_t flame_dir = { 0 };
				vec3_t flame_pos = { 0 };
				//Get the position/dir of the flame bolt on the jetpack model bolted to the player
				trap->G2API_GetBoltMatrix(cent->ghoul2, 3, n, &mat, cent->turAngles, cent->lerpOrigin, cg.time,
					cgs.game_models, cent->modelScale);
				BG_GiveMeVectorFromMatrix(&mat, ORIGIN, flame_pos);

				if (n == 0)
				{
					BG_GiveMeVectorFromMatrix(&mat, NEGATIVE_Y, flame_dir);
					VectorMA(flame_pos, -9.5f, flame_dir, flame_pos);
					BG_GiveMeVectorFromMatrix(&mat, POSITIVE_X, flame_dir);
					VectorMA(flame_pos, -13.5f, flame_dir, flame_pos);
				}
				else
				{
					BG_GiveMeVectorFromMatrix(&mat, POSITIVE_X, flame_dir);
					VectorMA(flame_pos, -9.5f, flame_dir, flame_pos);
					BG_GiveMeVectorFromMatrix(&mat, NEGATIVE_Y, flame_dir);
					VectorMA(flame_pos, -13.5f, flame_dir, flame_pos);
				}

				if (cent->currentState.eFlags & EF_JETPACK_ACTIVE
					|| cent->currentState.eFlags & EF_JETPACK_FLAMING
					|| cent->currentState.eFlags & EF3_JETPACK_HOVER)
				{
					//create effects
					//Play the effect
					trap->FX_PlayEffectID(cgs.effects.mBobaJet, flame_pos, flame_dir, -1, -1, qfalse);
					trap->FX_PlayEffectID(cgs.effects.mBobaJet, flame_pos, flame_dir, -1, -1, qfalse);

					//Keep the jet fire sound looping
					trap->S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin,
						trap->S_RegisterSound("sound/jetpack/thrust"));
				}
				else
				{
					//just idling
					trap->FX_PlayEffectID(cgs.effects.mBlueJet, flame_pos, flame_dir, -1, -1, qfalse);
				}

				n++;
			}

			trap->S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin,
				trap->S_RegisterSound("sound/jetpack/idle.wav"));
		}
	}
	else if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 3))
	{
		//fixme: would be good if this could be done not every frame
		trap->G2API_RemoveGhoul2Model(&cent->ghoul2, 3);
	}

	// a script lit the jets of a Boba Fett, Mandalorian or Jango NPC (SET_BOBA_JET_PACK, g_ICARUScb.c Q3_SetBobaJetPack):
	// the flames of his flight without the flight
	const qboolean scriptJets = cent->currentState.eType == ET_NPC && cent->currentState.eFlags2 & EF2_GENERIC_NPC_FLAG
		&& (cent->currentState.NPC_class == CLASS_BOBAFETT || cent->currentState.NPC_class == CLASS_MANDO
			|| cent->currentState.NPC_class == CLASS_JANGO || cent->currentState.NPC_class == CLASS_JANGODUAL);

	// a player of a jetpack class who flies without the jetpack item (2026-12-13): Jango (BCLASS_JANGO_NOJP) carries no
	// HI_JETPACK - his model has its own pack - and the others may have lost theirs to a mission's story gear. The class
	// flies all the same (bg_pmove.c, "player playing as boba fett"), but the flames and the sound above hang on the
	// item (EF_JETPACK): he flew without them. The flames of his own jets, as the NPCs of these classes have them.
	const qboolean playerJets = cent->currentState.eType == ET_PLAYER && !(cent->currentState.eFlags & EF_JETPACK)
		&& cent->currentState.eFlags & EF_JETPACK_ACTIVE
		&& (cent->currentState.botclass == BCLASS_BOBAFETT || cent->currentState.botclass == BCLASS_JANGO_NOJP
			|| cent->currentState.botclass == BCLASS_MANDOLORIAN || cent->currentState.botclass == BCLASS_MANDOLORIAN1
			|| cent->currentState.botclass == BCLASS_MANDOLORIAN2);

	if (((cent->currentState.botclass == BCLASS_BOBAFETT ||
		cent->currentState.botclass == BCLASS_JANGO_NOJP ||
		cent->currentState.NPC_class == CLASS_BOBAFETT ||
		cent->currentState.NPC_class == CLASS_ROCKETTROOPER ||
		cent->currentState.botclass == BCLASS_MANDOLORIAN ||
		cent->currentState.botclass == BCLASS_MANDOLORIAN1 ||
		cent->currentState.botclass == BCLASS_MANDOLORIAN2) && cent->currentState.eFlags2 & EF2_FLYING || scriptJets
		|| playerJets)
		&& !(cent->currentState.eFlags & EF_DEAD))
	{
		mdxaBone_t mat = { 0 };
		vec3_t flame_pos = { 0 }, flame_dir = { 0 };
		qboolean wj = qfalse;
		fxHandle_t flame_effect = cent->currentState.botclass == BCLASS_BOBAFETT ||
			cent->currentState.botclass == BCLASS_JANGO_NOJP ||
			cent->currentState.NPC_class == CLASS_BOBAFETT ||
			cent->currentState.botclass == BCLASS_MANDOLORIAN ||
			cent->currentState.botclass == BCLASS_MANDOLORIAN1 ||
			cent->currentState.botclass == BCLASS_MANDOLORIAN2
			? cgs.effects.mBobaJet
			: cgs.effects.mBobaJet;

		if (cent->bobaInit == qfalse)
		{
			cent->bolt_jet1 = trap->G2API_AddBolt(cent->ghoul2, 0, "*jet1");
			cent->bolt_jet2 = trap->G2API_AddBolt(cent->ghoul2, 0, "*jet2");

			if (cent->bolt_jet1 == -1 || cent->bolt_jet2 == -1)
			{
				cent->bolt_jet1 = trap->G2API_AddBolt(cent->ghoul2, 0, "*hip_br");
				cent->bolt_jet2 = trap->G2API_AddBolt(cent->ghoul2, 0, "*hip_bl");

				wj = qtrue;
			}
		}

		// SJE: the rockettrooper's *jet1/*jet2 tags sit at its jet nozzles and point the other way than Boba's (the
		// flames went up past his shoulders): his flame leaves the nozzle downwards, with no offset
		const qboolean rt_jets = flame_effect == cgs.effects.mBlueJet ? qtrue : qfalse;
		const int jet_axis = rt_jets ? POSITIVE_X : NEGATIVE_X;
		const float jet_ofs = rt_jets ? 0.0f : -13.5f;

		if (playerJets && !wj)
		{
			for (int n = 0; n < 2; n++)
			{
				trap->G2API_GetBoltMatrix(cent->ghoul2, 0, n ? cent->bolt_jet2 : cent->bolt_jet1, &mat, cent->turAngles,
					cent->lerpOrigin, cg.time, cgs.game_models, cent->modelScale);
				BG_GiveMeVectorFromMatrix(&mat, ORIGIN, flame_pos);
				BG_GiveMeVectorFromMatrix(&mat, NEGATIVE_X, flame_dir);
				trap->FX_PlayEffectID(flame_effect, flame_pos, flame_dir, -1, -1, qfalse);
			}
		}
		else if (!wj)
		{
			//1st flamme
			trap->G2API_GetBoltMatrix(cent->ghoul2, 0, cent->bolt_jet1, &mat, cent->turAngles, cent->lerpOrigin,
				cg.time, cgs.game_models, cent->modelScale);
			BG_GiveMeVectorFromMatrix(&mat, ORIGIN, flame_pos);

			BG_GiveMeVectorFromMatrix(&mat, jet_axis, flame_dir);
			VectorMA(flame_pos, jet_ofs, flame_dir, flame_pos);
			trap->FX_PlayEffectID(flame_effect, flame_pos, flame_dir, -1, -1, qfalse);

			//2nde flamme
			trap->G2API_GetBoltMatrix(cent->ghoul2, 0, cent->bolt_jet2, &mat, cent->turAngles, cent->lerpOrigin,
				cg.time, cgs.game_models, cent->modelScale);
			BG_GiveMeVectorFromMatrix(&mat, ORIGIN, flame_pos);

			BG_GiveMeVectorFromMatrix(&mat, jet_axis, flame_dir);
			VectorMA(flame_pos, jet_ofs, flame_dir, flame_pos);

			trap->FX_PlayEffectID(flame_effect, flame_pos, flame_dir, -1, -1, qfalse);
		}
		else
		{
			//1st flamme
			trap->G2API_GetBoltMatrix(cent->ghoul2, 0, cent->bolt_jet1, &mat, cent->turAngles, cent->lerpOrigin,
				cg.time, cgs.game_models, cent->modelScale);
			BG_GiveMeVectorFromMatrix(&mat, ORIGIN, flame_pos);

			BG_GiveMeVectorFromMatrix(&mat, POSITIVE_X, flame_dir);
			VectorMA(flame_pos, 3.5f, flame_dir, flame_pos);
			BG_GiveMeVectorFromMatrix(&mat, POSITIVE_Y, flame_dir);
			VectorMA(flame_pos, 1.0f, flame_dir, flame_pos);
			BG_GiveMeVectorFromMatrix(&mat, POSITIVE_Z, flame_dir);
			trap->FX_PlayEffectID(flame_effect, flame_pos, flame_dir, -1, -1, qfalse);

			//2nde flamme
			trap->G2API_GetBoltMatrix(cent->ghoul2, 0, cent->bolt_jet2, &mat, cent->turAngles, cent->lerpOrigin,
				cg.time, cgs.game_models, cent->modelScale);
			BG_GiveMeVectorFromMatrix(&mat, ORIGIN, flame_pos);

			BG_GiveMeVectorFromMatrix(&mat, POSITIVE_X, flame_dir);
			VectorMA(flame_pos, 3.5f, flame_dir, flame_pos);
			BG_GiveMeVectorFromMatrix(&mat, NEGATIVE_Y, flame_dir);
			VectorMA(flame_pos, 1.0f, flame_dir, flame_pos);
			BG_GiveMeVectorFromMatrix(&mat, POSITIVE_Z, flame_dir);

			trap->FX_PlayEffectID(flame_effect, flame_pos, flame_dir, -1, -1, qfalse);
		}

		if (playerJets)
		{
			trap->S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin,
				trap->S_RegisterSound("sound/jetpack/thrust"));
			trap->S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin,
				trap->S_RegisterSound("sound/jetpack/idle.wav"));
		}
		else
		{
			trap->S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin,
				trap->S_RegisterSound(flame_effect == cgs.effects.mBlueJet
					? "sound/chars/boba/bf_jetpack_lp.wav" // SP RT_FlyStart's jet loop
					: "sound/chars/boba/jethover"));
		}
	}

	g2_has_weapon = trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 1);

	if (!g2_has_weapon && !cent->currentState.saberInFlight)
	{
		//force a redup of the weapon instance onto the client instance
		cent->ghoul2weapon = NULL;
		cent->weapon = 0;
	}

	if (cent->torsoBolt && !(cent->currentState.eFlags & EF_DEAD))
	{
		//he's alive and has a limb missing still, reattach it and reset the weapon
		CG_ReattachLimb(cent);
	}

	if (cent->isRagging && !(cent->currentState.eFlags & EF_DEAD) && !(cent->currentState.eFlags & EF_RAG))
	{
		//make sure we don't ragdoll ever while alive unless directly told to with eFlags
		CG_JoltRagUndraw(cent);
		cent->isRagging = qfalse;
		CG_RagDollStop(cent); // (his animation goes on)
		CG_RagFallEnded(cent);
	}

	if (cent->ghoul2 && cent->torsoBolt && (cent->torsoBolt & RARMBIT || cent->torsoBolt & RHANDBIT || cent->torsoBolt &
		WAISTBIT) && g2_has_weapon)
	{
		//kill the weapon if the limb holding it is no longer on the model
		trap->G2API_RemoveGhoul2Model(&cent->ghoul2, 1);
		g2_has_weapon = qfalse;
	}

	if (!cent->trickAlphaTime || cg.time - cent->trickAlphaTime > 1000)
	{
		//things got out of sync, perhaps a new client is trying to fill in this slot
		cent->trickAlpha = 255;
		cent->trickAlphaTime = cg.time;
	}

	if (cent->currentState.eFlags & EF_NODRAW)
	{
		//If nodraw, return here
		return;
	}
	if (cent->currentState.eFlags2 & EF2_SHIP_DEATH)
	{
		//died in ship, don't draw, we were "obliterated"
		return;
	}

	if (g_DebugSaberCombat.integer)
	{
		vec3_t bmins = { -15, -15, DEFAULT_MINS_2 }, bmaxs = { 15, 15, DEFAULT_MAXS_2 };

		if (pm && pm->ps && cent->currentState.clientNum == pm->ps->clientNum)
		{
			VectorCopy(pm->mins, bmins);
			VectorCopy(pm->maxs, bmaxs);
		}
		else if (cent->currentState.solid)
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

		if (!CG_IsMindTricked(cent->currentState.trickedentindex,
			cent->currentState.trickedentindex2,
			cent->currentState.trickedentindex3,
			cent->currentState.trickedentindex4, cg.snap->ps.clientNum))
		{
			vec3_t absmax = { 0 };
			vec3_t absmin = { 0 };
			VectorAdd(cent->lerpOrigin, bmins, absmin);
			VectorAdd(cent->lerpOrigin, bmaxs, absmax);
			CG_CubeOutline(absmin, absmax, 1, COLOR_RED);
		}
	}

	//If this client has tricked you.
	if (CG_IsMindTricked(cent->currentState.trickedentindex,
		cent->currentState.trickedentindex2,
		cent->currentState.trickedentindex3,
		cent->currentState.trickedentindex4,
		cg.snap->ps.clientNum))
	{
		if (cent->trickAlpha > 1)
		{
			cent->trickAlpha -= (cg.time - cent->trickAlphaTime) * 0.5f;
			cent->trickAlphaTime = cg.time;

			if (cent->trickAlpha < 0)
			{
				cent->trickAlpha = 0;
			}

			do_alpha = 1;
		}
		else
		{
			do_alpha = 1;
			cent->trickAlpha = 1;
			cent->trickAlphaTime = cg.time;
			iwantout = 1;
		}
	}
	else
	{
		if (cent->trickAlpha < 255)
		{
			cent->trickAlpha += cg.time - cent->trickAlphaTime;
			cent->trickAlphaTime = cg.time;

			if (cent->trickAlpha > 255)
			{
				cent->trickAlpha = 255;
			}

			do_alpha = 1;
		}
		else
		{
			cent->trickAlpha = 255;
			cent->trickAlphaTime = cg.time;
		}
	}

	// get the player model information
	renderfx = 0;

	if (cent->currentState.number == cg.snap->ps.clientNum)
	{
		if (!cg.renderingThirdPerson)
		{
			if (!cg_trueguns.integer && cg.predictedPlayerState.weapon != WP_SABER
				&& cg.predictedPlayerState.weapon != WP_MELEE
				|| cg.predictedPlayerState.weapon == WP_SABER && cg_truesaberonly.integer
				|| cg.predictedPlayerState.zoomMode)
			{
				renderfx = RF_THIRD_PERSON; // only draw in mirrors
			}
		}
		else
		{
			if (com_cameraMode.integer)
			{
				iwantout = 1;
				return;
			}
		}
	}
	else if (CG_ViewEntityNum() && cent->currentState.number == CG_ViewEntityNum()) // (0 = none)
	{
		// the droid this client looks through (ps.viewEntity): its model would be right in front of its own eyes
		renderfx = RF_THIRD_PERSON; // only draw in mirrors
	}
	if (cent->currentState.powerups & 1 << PW_VAMPIRE)
	{
		// SET_VAMPIRE, a ghost (yavin_final's Desann): only in mirrors, as SP cg_players.cpp
		renderfx |= RF_THIRD_PERSON;
	}

	// Update the player's client entity information regarding weapons.
	// Explanation:  The entitystate has a weapond defined on it.  The cliententity does as well.
	// The cliententity's weapon tells us what the ghoul2 instance on the cliententity has bolted to it.
	// If the entitystate and cliententity weapons differ, then the state's needs to be copied to the client.
	// Save the old weapon, to verify that it is or is not the same as the new weapon.
	// rww - Make sure weapons don't get set BEFORE cent->ghoul2 is initialized or else we'll have no
	// weapon bolted on

	// Update third-person weapon ghoul2 instances (including dual pistols)
	if (cent->ghoul2 &&
		(cent->currentState.eType != ET_NPC ||
			(cent->currentState.NPC_class != CLASS_VEHICLE &&
				cent->currentState.NPC_class != CLASS_REMOTE &&
				cent->currentState.NPC_class != CLASS_SEEKER)) &&
		!(cent->currentState.eFlags & EF_DEAD) &&
		!cent->torsoBolt &&
		cg.snap &&
		(cent->currentState.number != cg.snap->ps.clientNum ||
			(cg.snap->ps.pm_flags & PMF_FOLLOW)))
	{
		if (ci->team == TEAM_SPECTATOR)
		{
			cent->ghoul2weapon = NULL;
			cent->ghoul2weapon2 = NULL;
			cent->weapon = 0;
		}
		else
		{
			const int weapon = cent->currentState.weapon;
			const qboolean dual = (cent->currentState.eFlags & EF3_DUAL_WEAPONS) ? qtrue : qfalse;

			// ---------------------------------------------------------
			// NEW LOGIC: compute desired weapon instances FIRST
			// ---------------------------------------------------------
			void* desiredWeap = CG_G2WeaponInstance(cent, weapon);
			void* desiredWeap2 = (dual == qtrue && weapon == WP_BRYAR_PISTOL)
				? CG_G2WeaponInstance2(cent, weapon)
				: NULL;

			// ---------------------------------------------------------
			// If anything changed, update the ghoul2 weapon models
			// ---------------------------------------------------------
			if (cent->ghoul2weapon != desiredWeap ||
				cent->ghoul2weapon2 != desiredWeap2)
			{
				// Attach/copy weapon models into the player ghoul2
				CG_CopyG2WeaponInstance(cent, weapon, cent->ghoul2);

				// Saber sound logic preserved exactly as original
				if (cent->currentState.eType != ET_NPC)
				{
					if (cent->weapon == WP_SABER &&
						cent->weapon != weapon &&
						!cent->currentState.saberHolstered)
					{
						if (ci->saber[0].soundOff)
						{
							trap->S_StartSound(cent->lerpOrigin,
								cent->currentState.number,
								CHAN_AUTO,
								ci->saber[0].soundOff);
						}

						if (ci->saber[1].soundOff && ci->saber[1].model[0])
						{
							trap->S_StartSound(cent->lerpOrigin,
								cent->currentState.number,
								CHAN_AUTO,
								ci->saber[1].soundOff);
						}
					}
					else if (weapon == WP_SABER &&
						cent->weapon != weapon &&
						!cent->saberWasInFlight)
					{
						if (ci->saber[0].soundOn)
						{
							trap->S_StartSound(cent->lerpOrigin,
								cent->currentState.number,
								CHAN_AUTO,
								ci->saber[0].soundOn);
						}

						if (ci->saber[1].soundOn)
						{
							trap->S_StartSound(cent->lerpOrigin,
								cent->currentState.number,
								CHAN_AUTO,
								ci->saber[1].soundOn);
						}

						BG_SI_SetDesiredLength(&ci->saber[0], 0, -1);
						BG_SI_SetDesiredLength(&ci->saber[1], 0, -1);
					}
				}

				// Commit the new weapon instances
				cent->weapon = weapon;
				cent->ghoul2weapon = desiredWeap;
				cent->ghoul2weapon2 = desiredWeap2;
			}
		}
	}
	else if ((cent->currentState.eFlags & EF_DEAD) || cent->torsoBolt)
	{
		cent->ghoul2weapon = NULL;
		cent->ghoul2weapon2 = NULL;
	}

	CG_VisualWeaponsUpdate(cent, ci);
	CG_SaberBlasterPistolUpdate(cent, ci); // SS_BLASTER (2026-10-14)
	CG_SaberBlasterArmPose(cent); // the gun arm (item 404)
	CG_SaberBlasterChargeGlow(cent); // the charged shot's glow (2026-10-31)
	CG_ScepterUpdate(cent, ci); // Ragnos' scepter in the left hand (EF2_SCEPTER, 2026-10-23)
	CG_HandModelUpdate(cent, ci); // a script's model in an NPC's hand (SET_ADDLHANDBOLT_MODEL, 2026-11-19)
	CG_RiderSecondSaber(cent, ci); // as SP: no second saber on a vehicle (2026-12-14)
	CG_SecondSaberHolsterUpdate(cent, ci);

	if (cent->saberWasInFlight && g2_has_weapon && cent->ghoul2weapon == CG_G2WeaponInstance(cent, WP_SABER))
	{
		cent->saberWasInFlight = qfalse;
	}

	memset(&legs, 0, sizeof legs);

	CG_SetGhoul2Info(&legs, cent);

	VectorCopy(cent->modelScale, legs.modelScale);
	legs.radius = CG_RadiusForCent(cent);
	VectorClear(legs.angles);

	if (CG_PlayerOutsideView(cent, legs.radius))
	{
		// out of frame: keep what can be heard, skip what could only be seen
		CG_TriggerAnimSounds(cent);
		CG_PlayerAnimation(cent, &legs.oldframe, &legs.frame, &legs.backlerp,
			&torso.oldframe, &torso.frame, &torso.backlerp);

		if (cent->currentState.weapon == WP_SABER && cent->currentState.saberHolstered < 2
			&& !cent->currentState.saberInFlight)
		{
			// the hum of a lit saber (its blade length isn't kept up off screen, so by the ignite state)
			if (ci->saber[0].model[0] && ci->saber[0].soundLoop)
			{
				trap->S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin, ci->saber[0].soundLoop);
			}
			if (ci->saber[1].model[0] && ci->saber[1].soundLoop && ci->saber[0].soundLoop != ci->saber[1].soundLoop
				&& !cent->currentState.saberHolstered)
			{
				trap->S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin, ci->saber[1].soundLoop);
			}
		}
		if (cent->currentState.powerups & (1 << PW_SPHERESHIELDED))
		{
			trap->S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin,
				trap->S_RegisterSound("sound/barrier/barrier_loop.wav"));
		}
		// a blade trail must not be stretched from where the blade was when it left the frame
		for (int sb = 0; sb < MAX_SABERS; sb++)
		{
			for (int bl = 0; bl < MAX_BLADES; bl++)
			{
				ci->saber[sb].blade[bl].trail.lastTime = 0;
				ci->saber[sb].blade[bl].trail.inAction = 0;
			}
		}
		return;
	}

	if (ci->colorOverride[0] != 0.0f ||
		ci->colorOverride[1] != 0.0f ||
		ci->colorOverride[2] != 0.0f)
	{
		legs.shaderRGBA[0] = ci->colorOverride[0] * 255.0f;
		legs.shaderRGBA[1] = ci->colorOverride[1] * 255.0f;
		legs.shaderRGBA[2] = ci->colorOverride[2] * 255.0f;
		legs.shaderRGBA[3] = cent->currentState.customRGBA[3];
	}
	else
	{
		legs.shaderRGBA[0] = cent->currentState.customRGBA[0];
		legs.shaderRGBA[1] = cent->currentState.customRGBA[1];
		legs.shaderRGBA[2] = cent->currentState.customRGBA[2];
		legs.shaderRGBA[3] = cent->currentState.customRGBA[3];
	}

	// minimal_add:

	team = ci->team;

	if (cgs.gametype >= GT_TEAM && cg_drawFriend.integer &&
		cent->currentState.number != cg.snap->ps.clientNum &&
		cent->currentState.eType != ET_NPC)
	{
		// If the view is either a spectator or on the same team as this character, show a symbol above their head.
		if ((cg.snap->ps.persistant[PERS_TEAM] == TEAM_SPECTATOR || cg.snap->ps.persistant[PERS_TEAM] == team) &&
			!(cent->currentState.eFlags & EF_DEAD))
		{
			if (cgs.gametype == GT_SIEGE)
			{
				//check for per-map team shaders
				if (team == SIEGETEAM_TEAM1)
				{
					if (cgSiegeTeam1PlShader)
					{
						CG_PlayerFloatSprite(cent, cgSiegeTeam1PlShader);
					}
					else
					{
						//if there isn't one fallback to default
						CG_PlayerFloatSprite(cent, cgs.media.teamRedShader);
					}
				}
				else
				{
					if (cgSiegeTeam2PlShader)
					{
						CG_PlayerFloatSprite(cent, cgSiegeTeam2PlShader);
					}
					else
					{
						//if there isn't one fallback to default
						CG_PlayerFloatSprite(cent, cgs.media.teamBlueShader);
					}
				}
			}
			// generic teamplay (TFFA / CTF / CTY): no team icon above heads any more, the crosshair already turns red on
			// enemies (DH 2026-10-13)
		}
	}
	else if (cgs.gametype == GT_POWERDUEL && cg_drawFriend.integer &&
		cent->currentState.number != cg.snap->ps.clientNum)
	{
		if (cg.predictedPlayerState.persistant[PERS_TEAM] != TEAM_SPECTATOR &&
			cent->currentState.number < MAX_CLIENTS &&
			!(cent->currentState.eFlags & EF_DEAD) &&
			ci &&
			cgs.clientinfo[cg.snap->ps.clientNum].duelTeam == ci->duelTeam)
		{
			//ally in powerduel, so draw the icon
			CG_PlayerFloatSprite(cent, cgs.media.powerDuelAllyShader);
		}
		else if (cg.predictedPlayerState.persistant[PERS_TEAM] == TEAM_SPECTATOR &&
			cent->currentState.number < MAX_CLIENTS &&
			!(cent->currentState.eFlags & EF_DEAD) &&
			ci->duelTeam == DUELTEAM_DOUBLE)
		{
			CG_PlayerFloatSprite(cent, cgs.media.powerDuelAllyShader);
		}
	}

	if (cgs.gametype == GT_JEDIMASTER && cg_drawFriend.integer &&
		cent->currentState.number != cg.snap->ps.clientNum)
		// Don't show a sprite above a player's own head in 3rd person.
	{
		// If the view is either a spectator or on the same team as this character, show a symbol above their head.
		if ((cg.snap->ps.persistant[PERS_TEAM] == TEAM_SPECTATOR || cg.snap->ps.persistant[PERS_TEAM] == team) &&
			!(cent->currentState.eFlags & EF_DEAD))
		{
			if (CG_ThereIsAMaster())
			{
				if (!cg.snap->ps.isJediMaster)
				{
					if (!cent->currentState.isJediMaster)
					{
						CG_PlayerFloatSprite(cent, cgs.media.teamRedShader);
					}
				}
			}
		}
	}

	// add the shadow
	shadow = CG_PlayerShadow(cent, &shadowPlane);

	if ((cent->currentState.eFlags & EF_SEEKERDRONE || cent->currentState.genericenemyindex != -1) && cent->currentState
		.eType != ET_NPC)
	{
		vec3_t seekorg = { 0 };
		int successchange = 0;
		refEntity_t seeker = { 0 };

		VectorCopy(cent->lerpOrigin, elevated);
		elevated[2] += 40;

		VectorCopy(elevated, seeker.lightingOrigin);
		seeker.shadowPlane = shadowPlane;
		seeker.renderfx = 0; //renderfx;
		//don't show in first person?

		angle = (cg.time / 12 & 255) * (M_PI * 2) / 255;
		dir[0] = cos(angle) * 20;
		dir[1] = sin(angle) * 20;
		dir[2] = cos(angle) * 5;
		VectorAdd(elevated, dir, seeker.origin);

		VectorCopy(seeker.origin, seekorg);

		if (cent->currentState.genericenemyindex > MAX_GENTITIES)
		{
			float prefig = (cent->currentState.genericenemyindex - cg.time) / 80.0f;

			if (prefig > 55)
			{
				prefig = 55;
			}
			else if (prefig < 1)
			{
				prefig = 1;
			}

			elevated[2] -= 55 - prefig;

			angle = (cg.time / 12 & 255) * (M_PI * 2) / 255;
			dir[0] = cos(angle) * 20;
			dir[1] = sin(angle) * 20;
			dir[2] = cos(angle) * 5;
			VectorAdd(elevated, dir, seeker.origin);
		}
		else if (cent->currentState.genericenemyindex != ENTITYNUM_NONE && cent->currentState.genericenemyindex != -1)
		{
			centity_t* enent = &cg_entities[cent->currentState.genericenemyindex];

			if (enent)
			{
				vec3_t enang = { 0 };
				VectorSubtract(enent->lerpOrigin, seekorg, enang);
				VectorNormalize(enang);
				vectoangles(enang, angles);
				successchange = 1;
			}
		}

		if (!successchange)
		{
			angles[0] = sin(angle) * 30;
			angles[1] = angle * 180 / M_PI + 90;
			if (angles[1] > 360)
				angles[1] -= 360;
			angles[2] = 0;
		}

		AnglesToAxis(angles, seeker.axis);

		seeker.hModel = trap->R_RegisterModel("models/items/remote.md3");
		trap->R_AddRefEntityToScene(&seeker);
	}

	// add a water splash if partially in and out of water
	CG_PlayerSplash(cent);

	if ((cg_shadows.integer == 3 || cg_shadows.integer == 2) && shadow)
	{
		renderfx |= RF_SHADOW_PLANE;
	}
	renderfx |= RF_LIGHTING_ORIGIN; // use the same origin for all

	// if we've been hit, display proper fullscreen fx
	//CG_PlayerHitFX(cent);

	VectorCopy(cent->lerpOrigin, legs.origin);
	// DH 2026-12-03 (as single player b811e6f): a held body that swings is drawn where its ragdoll was put
	// (CG_RagGripSwing) - the ragdoll's bones are kept against that place, not against the entity's origin
	CG_RagGripSwingPlace(cent, legs.origin);
	CG_LedgeMantleSync(cent);
	CG_LedgeClimbOffset(cent, legs.origin);

	VectorCopy(cent->lerpOrigin, legs.lightingOrigin);
	legs.shadowPlane = shadowPlane;
	legs.renderfx = renderfx;
	if (cent->currentState.eFlags & EF_DEAD)
	{
		// DH 2026-12-03: a dead body lies or falls - no standing column that pushes the cloth of others
		// (r_meshClothOthers; a body in its ragdoll or cut was left out already, one in its death animation was not)
		legs.renderfx |= RF_DEADBODY;
	}
	cent->bodyShadowPlane = shadowPlane;
	cent->bodyShadowRenderfx = renderfx;
	if (cg_shadows.integer == 2 && renderfx & RF_THIRD_PERSON)
	{
		//can see own shadow
		legs.renderfx |= RF_SHADOW_ONLY;
	}
	VectorCopy(legs.origin, legs.oldorigin); // don't positionally lerp at all

	CG_G2PlayerAngles(cent, legs.axis, root_angles);
	if (CG_JoltRagPlace(cent, legs.origin))
	{
		VectorCopy(legs.origin, legs.oldorigin);
		VectorCopy(legs.origin, legs.lightingOrigin);
	}
	CG_ProbeCorpseTip(cent, root_angles, legs.axis);
	CG_G2PlayerHeadAnims(cent);

	if (cent->currentState.eFlags2 & EF2_HELD_BY_MONSTER
		&& cent->currentState.hasLookTarget)
		//NOTE: lookTarget is an entity number, so this presumes that client 0 is NOT a Rancor...
	{
		centity_t* rancor = &cg_entities[cent->currentState.lookTarget];
		if (rancor)
		{
			if (rancor->currentState.NPC_class == CLASS_SAND_CREATURE)
			{
				// its own tag, as the server (G_HeldByMonster) and SP: the model has no jaw bone and no hand - the rancor's
				// bolt names found nothing on it (the team, 2026-12-08)
				BG_AttachToSandCreature(rancor->ghoul2, rancor->lerpAngles[YAW], rancor->lerpOrigin, cg.time, cgs.game_models,
					rancor->modelScale, legs.origin, legs.angles, NULL);
			}
			else
			{
				BG_AttachToRancor(rancor->ghoul2, //ghoul2 info
					rancor->lerpAngles[YAW],
					rancor->lerpOrigin,
					cg.time,
					cgs.game_models,
					rancor->modelScale,
					rancor->currentState.eFlags2 & EF2_GENERIC_NPC_FLAG,
					legs.origin,
					legs.angles,
					NULL);
			}

			if (cent->isRagging)
			{
				//hack, ragdoll has you way at bottom of bounding box
				VectorMA(legs.origin, 32, legs.axis[2], legs.origin);
			}
			VectorCopy(legs.origin, legs.oldorigin);
			VectorCopy(legs.origin, legs.lightingOrigin);

			VectorCopy(legs.angles, cent->lerpAngles);
			VectorCopy(cent->lerpAngles, root_angles); //??? tempAngles );//tempAngles is needed a lot below
			VectorCopy(cent->lerpAngles, cent->turAngles);
			VectorCopy(legs.origin, cent->lerpOrigin);
		}
	}

	// the bars over the heads, as SP (CG_DrawHealthBars / CG_DrawBlockPointBars, cg_draw.c): the values are the
	// server's, in the entity state (BG_PlayerStateToEntityState)
	if (cg_debugHealthBars.integer || cg.snap->ps.fd.forcePowerLevel[FP_SEE] > FORCE_LEVEL_2)
	{//level 3 sight shows health while it's on
		if (cent->currentState.health > 0 && cent->currentState.maxhealth > 0)
		{
			//draw a health bar over them
			CG_AddHealthBarEnt(cent->currentState.number);
		}
	}
	if (cg_drawblockpointbar.integer)
	{
		if (cent->currentState.blockPoints > 0)
		{
			//draw a bp bar over them
			CG_AddBlockPointBarEnt(cent->currentState.number);
		}
	}

	//This call is mainly just to reconstruct the skeleton. But we'll get the left hand matrix while we're at it.
	//If we don't reconstruct the skeleton after setting the bone angles, we will get bad bolt points on the model
	//(e.g. the weapon model bolt will look "lagged") if there's no other GetBoltMatrix call for the rest of the
	//frame. Yes, this is stupid and needs to be fixed properly.
	//The current solution is to force it not to reconstruct the skeleton for the first GBM call in G2PlayerAngles.
	//It works and we end up only reconstructing it once, but it doesn't seem like the best solution.
	trap->G2API_GetBoltMatrix(cent->ghoul2, 0, ci->bolt_lhand, &l_hand_matrix, cent->turAngles, cent->lerpOrigin,
		cg.time,
		cgs.game_models, cent->modelScale);
	got_l_hand_matrix = qtrue;

	CG_MapBreathPuffs(cent, ci); // (an SP map's cold breath / bubbles, as SP)

	//Restrict True View Model changes to the player and do the True View camera view work.
	if (cg.snap && cent->currentState.number == cg.snap->ps.clientNum && cg_truebobbing.integer)
	{
		// this model's eye position from trueview.cfg (looked up again when the model changes)
		CG_TrueViewCheckModel(ci->modelName);

		if (!cg.renderingThirdPerson && (cg_trueguns.integer || cent->currentState.weapon == WP_SABER
			|| cent->currentState.weapon == WP_MELEE) && !cg.predictedPlayerState.zoomMode)
		{
			//<True View varibles
			mdxaBone_t eye_matrix = { 0 };
			vec3_t eye_angles = { 0 };
			vec3_t eye_axis[3] = { 0 };
			vec3_t oldeye_origin = { 0 };
			qhandle_t eyes_bolt = 0;
			qboolean bone_based = qfalse;

			//make the player's be based on the ghoul2 model

			//grab the location data for the "*head_eyes" tag surface
			eyes_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "*head_eyes");
			if (!trap->G2API_GetBoltMatrix(cent->ghoul2, 0, eyes_bolt, &eye_matrix, cent->turAngles, cent->lerpOrigin,
				cg.time, cgs.game_models, cent->modelScale))
			{
				//Something prevented you from getting the "*head_eyes" information.  The model probably doesn't have a
				//*head_eyes tag surface.  Try using *head_front instead

				eyes_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "*head_front");
				if (!trap->G2API_GetBoltMatrix(cent->ghoul2, 0, eyes_bolt, &eye_matrix, cent->turAngles,
					cent->lerpOrigin,
					cg.time, cgs.game_models, cent->modelScale))
				{
					eyes_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "reye");
					bone_based = qtrue;
					if (!trap->G2API_GetBoltMatrix(cent->ghoul2, 0, eyes_bolt, &eye_matrix, cent->turAngles,
						cent->lerpOrigin,
						cg.time, cgs.game_models, cent->modelScale))
					{
						goto SkipTrueView;
					}
				}
			}

			//Set the original eye Origin
			VectorCopy(cg.refdef.vieworg, oldeye_origin);

			//set the player's view origin
			BG_GiveMeVectorFromMatrix(&eye_matrix, ORIGIN, cg.refdef.vieworg);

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
			AngleVectors(eye_angles, eye_axis[0], NULL, NULL);
			VectorMA(cg.refdef.vieworg, cg_trueeyeposition.value, eye_axis[0], cg.refdef.vieworg);

			//Trace to see if the bolt eye origin is ok to move to.  If it's not, place it at the last safe position.
			CheckCameraLocation(oldeye_origin);

			//Do all the Eye "movement" and simplified moves here.
			SmoothTrueView(eye_angles);

			//set the player view angles
			VectorCopy(eye_angles, cg.refdef.viewangles);

			//set the player view axis
			AnglesToAxis(cg.refdef.viewangles, cg.refdef.viewaxis);
		}
	}

SkipTrueView:

	if (cent->currentState.eFlags & EF_DEAD)
	{
		//dead = qtrue;
		//rww - since our angles are fixed when we're dead this shouldn't be an issue anyway
		//we need to render the dying/dead player because we are now spawning the body on respawn instead of death
		//return;
	}

	ScaleModelAxis(&legs);
	CG_FootIK(cent, root_angles); // the feet on the ground under them (cg_footIK, SP CG_FootIK)
	CG_JoltRagAfterFootIK(cent);
	CG_SaberSliceApply(cent, &legs); // saber cuts (g_combat.c G_SaberSlice)
	CG_DroidWreckFx(cent, &legs); // dead saber droid / remote smoke + scorch marks (item 353)

	memset(&torso, 0, sizeof torso);

	//rww - force speed "trail" effect (also during a force long leap, the same as SP)
	if (!(cent->currentState.powerups & 1 << PW_SPEED
		|| cent->currentState.legsAnim == BOTH_FORCELONGLEAP_START
		|| cent->currentState.legsAnim == BOTH_FORCELONGLEAP_ATTACK
		|| cent->currentState.legsAnim == BOTH_FORCEJUMPDASH_START // and the force jump dash
		|| cent->currentState.legsAnim == BOTH_FORCEJUMPDASH_ATTACK) || do_alpha || !cg_speedTrail.integer)
	{
		cent->frame_minus1_refreshed = 0;
		cent->frame_minus2_refreshed = 0;
	}

	if (cent->frame_minus1_refreshed ||
		cent->frame_minus2_refreshed)
	{
		vec3_t t_dir = { 0 };
		int dist_vel_base = 0;

		VectorCopy(cent->currentState.pos.trDelta, t_dir);
		dist_vel_base = SPEED_TRAIL_DISTANCE * (VectorNormalize(t_dir) * 0.004);

		if (cent->frame_minus1_refreshed)
		{
			refEntity_t reframe_minus1 = legs;
			reframe_minus1.renderfx |= RF_FORCE_ENT_ALPHA;
			reframe_minus1.shaderRGBA[0] = legs.shaderRGBA[0];
			reframe_minus1.shaderRGBA[1] = legs.shaderRGBA[1];
			reframe_minus1.shaderRGBA[2] = legs.shaderRGBA[2];
			reframe_minus1.shaderRGBA[3] = 100;

			//rww - if the client gets a bad framerate we will only receive frame positions
			//once per frame anyway, so we might end up with speed trails very spread out.
			//in order to avoid that, we'll get the direction of the last trail from the player
			//and place the trail refent a set distance from the player location this frame
			VectorSubtract(cent->frame_minus1, legs.origin, t_dir);
			VectorNormalize(t_dir);

			cent->frame_minus1[0] = legs.origin[0] + t_dir[0] * dist_vel_base;
			cent->frame_minus1[1] = legs.origin[1] + t_dir[1] * dist_vel_base;
			cent->frame_minus1[2] = legs.origin[2] + t_dir[2] * dist_vel_base;

			VectorCopy(cent->frame_minus1, reframe_minus1.origin);

			//reframe_minus1.customShader = 2;

			trap->R_AddRefEntityToScene(&reframe_minus1);
		}

		if (cent->frame_minus2_refreshed)
		{
			refEntity_t reframe_minus2 = legs;

			reframe_minus2.renderfx |= RF_FORCE_ENT_ALPHA;
			reframe_minus2.shaderRGBA[0] = legs.shaderRGBA[0];
			reframe_minus2.shaderRGBA[1] = legs.shaderRGBA[1];
			reframe_minus2.shaderRGBA[2] = legs.shaderRGBA[2];
			reframe_minus2.shaderRGBA[3] = 50;

			//Same as above but do it between trail points instead of the player and first trail entry
			VectorSubtract(cent->frame_minus2, cent->frame_minus1, t_dir);
			VectorNormalize(t_dir);

			cent->frame_minus2[0] = cent->frame_minus1[0] + t_dir[0] * dist_vel_base;
			cent->frame_minus2[1] = cent->frame_minus1[1] + t_dir[1] * dist_vel_base;
			cent->frame_minus2[2] = cent->frame_minus1[2] + t_dir[2] * dist_vel_base;

			VectorCopy(cent->frame_minus2, reframe_minus2.origin);

			//reframe_minus2.customShader = 2;

			trap->R_AddRefEntityToScene(&reframe_minus2);
		}
	}

	//trigger animation-based sounds, done before next lerp frame.
	CG_TriggerAnimSounds(cent);

	// get the animation state (after rotation, to allow feet shuffle)
	CG_PlayerAnimation(cent, &legs.oldframe, &legs.frame, &legs.backlerp,
		&torso.oldframe, &torso.frame, &torso.backlerp);

	// add the talk baloon or disconnect icon
	CG_PlayerSprites(cent);

	if (cent->currentState.eFlags & EF_DEAD)
	{
		//keep track of death anim frame for when we copy off the bodyqueue
		ci->frame = cent->pe.torso.frame;
	}

	const qboolean hand_fx_ready = cent->currentState.activeForcePass && CG_ContinuousFxReady(cent->currentState.number,
		cent->currentState.activeForcePass > FORCE_LEVEL_3 ? CFX_HANDS : CFX_LIGHTNING); // drain : lightning

	if (hand_fx_ready && cent->currentState.activeForcePass > FORCE_LEVEL_3
		&& cent->currentState.NPC_class != CLASS_VEHICLE)
	{
		matrix3_t axis = { 0 };
		vec3_t t_ang = { 0 }, f_ang = { 0 }, fx_dir = { 0 };
		vec3_t ef_org = { 0 };

		int real_force_lev = cent->currentState.activeForcePass - FORCE_LEVEL_3;

		VectorSet(t_ang, cent->turAngles[PITCH], cent->turAngles[YAW], cent->turAngles[ROLL]);

		VectorSet(f_ang, cent->pe.torso.pitchAngle, cent->pe.torso.yawAngle, 0);

		AngleVectors(f_ang, fx_dir, NULL, NULL);

		if ((cent->currentState.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_HOLD
			|| cent->currentState.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_NEW)
			&& Q_irand(0, 1))
		{
			//alternate back and forth between left and right
			mdxaBone_t r_hand_matrix = { 0 };
			trap->G2API_GetBoltMatrix(cent->ghoul2, 0, ci->bolt_rhand, &r_hand_matrix, cent->turAngles,
				cent->lerpOrigin,
				cg.time, cgs.game_models, cent->modelScale);
			ef_org[0] = r_hand_matrix.matrix[0][3];
			ef_org[1] = r_hand_matrix.matrix[1][3];
			ef_org[2] = r_hand_matrix.matrix[2][3];
		}
		else
		{
			if (!got_l_hand_matrix)
			{
				trap->G2API_GetBoltMatrix(cent->ghoul2, 0, ci->bolt_lhand, &l_hand_matrix, cent->turAngles,
					cent->lerpOrigin, cg.time, cgs.game_models, cent->modelScale);
				got_l_hand_matrix = qtrue;
			}
			ef_org[0] = l_hand_matrix.matrix[0][3];
			ef_org[1] = l_hand_matrix.matrix[1][3];
			ef_org[2] = l_hand_matrix.matrix[2][3];
		}

		AnglesToAxis(f_ang, axis);

		if (real_force_lev > FORCE_LEVEL_2)
		{
			//arc
			trap->FX_PlayEntityEffectID(cgs.effects.forceDrainWide, ef_org, axis, -1, -1, -1, -1);
		}
		else
		{
			//line
			trap->FX_PlayEntityEffectID(cgs.effects.forceDrain, ef_org, axis, -1, -1, -1, -1);
		}
	}
	else if (hand_fx_ready && cent->currentState.activeForcePass && cent->currentState.NPC_class != CLASS_VEHICLE)
	{
		//doing the electrocuting
		vec3_t axis[3] = { 0 };
		vec3_t t_ang = { 0 }, f_ang = { 0 }, fx_dir = { 0 };
		vec3_t ef_org_l = { 0 }; //origin left hand
		vec3_t ef_org_r = { 0 }; //origin right hand

		VectorSet(t_ang, cent->turAngles[PITCH], cent->turAngles[YAW], cent->turAngles[ROLL]);

		VectorSet(f_ang, cent->pe.torso.pitchAngle, cent->pe.torso.yawAngle, 0);

		AngleVectors(f_ang, fx_dir, NULL, NULL);

		if (cent->currentState.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING
			|| cent->currentState.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_NEW
			|| cent->currentState.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_OLD
			|| cent->currentState.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_START
			|| cent->currentState.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_HOLD
			|| cent->currentState.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_RELEASE)
		{
			mdxaBone_t r_hand_matrix = { 0 };
			trap->G2API_GetBoltMatrix(cent->ghoul2, 0, ci->bolt_rhand, &r_hand_matrix, cent->turAngles,
				cent->lerpOrigin,
				cg.time, cgs.game_models, cent->modelScale);
			ef_org_r[0] = r_hand_matrix.matrix[0][3]; //right hand matrix -> efOrgR
			ef_org_r[1] = r_hand_matrix.matrix[1][3];
			ef_org_r[2] = r_hand_matrix.matrix[2][3];

			if (!got_l_hand_matrix)
			{
				trap->G2API_GetBoltMatrix(cent->ghoul2, 0, ci->bolt_lhand, &l_hand_matrix, cent->turAngles,
					cent->lerpOrigin, cg.time, cgs.game_models, cent->modelScale);
				got_l_hand_matrix = qtrue;
			}
			ef_org_l[0] = l_hand_matrix.matrix[0][3]; //left hand matrix -> efOrgL
			ef_org_l[1] = l_hand_matrix.matrix[1][3];
			ef_org_l[2] = l_hand_matrix.matrix[2][3];
		}
		else
		{
			if (!got_l_hand_matrix)
			{
				trap->G2API_GetBoltMatrix(cent->ghoul2, 0, ci->bolt_lhand, &l_hand_matrix, cent->turAngles,
					cent->lerpOrigin, cg.time, cgs.game_models, cent->modelScale);
				got_l_hand_matrix = qtrue;
			}
			ef_org_l[0] = l_hand_matrix.matrix[0][3]; //just for the simple lightning from the left hand
			ef_org_l[1] = l_hand_matrix.matrix[1][3];
			ef_org_l[2] = l_hand_matrix.matrix[2][3];
		}

		AnglesToAxis(f_ang, axis);

		CG_LightningScorch(cent, ef_org_l, cent->currentState.activeForcePass); // scorch marks (DH 2026-11-02)

		if (cent->currentState.activeForcePass > FORCE_LEVEL_2)
		{
			//arc
			if (cent->currentState.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING
				|| cent->currentState.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_NEW
				|| cent->currentState.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_OLD
				|| cent->currentState.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_START
				|| cent->currentState.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_HOLD
				|| cent->currentState.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_RELEASE)
			{
				if (cent->currentState.botclass == BCLASS_DESANN)
				{
					trap->FX_PlayEntityEffectID(cgs.effects.redlightningwide, ef_org_r, axis, -1, -1, -1, -1);
				}
				else if (cent->currentState.botclass == BCLASS_ALORA)
				{
					trap->FX_PlayEntityEffectID(cgs.effects.purplelightningwide, ef_org_r, axis, -1, -1, -1, -1);
				}
				else if (cent->currentState.botclass == BCLASS_TAVION)
				{
					trap->FX_PlayEntityEffectID(cgs.effects.purplelightningwide, ef_org_r, axis, -1, -1, -1, -1);
				}
				else if (cent->currentState.botclass == BCLASS_KYLE)
				{
					trap->FX_PlayEntityEffectID(cgs.effects.yellowlightningwide, ef_org_r, axis, -1, -1, -1, -1);
				}
				else if (cent->currentState.botclass == BCLASS_SHADOWTROOPER)
				{
					trap->FX_PlayEntityEffectID(cgs.effects.greenlightningwide, ef_org_r, axis, -1, -1, -1, -1);
				}
				else
				{
					trap->FX_PlayEntityEffectID(cgs.effects.forceLightningWide, ef_org_r, axis, -1, -1, -1, -1);
				}
			}
			if (cent->currentState.botclass == BCLASS_DESANN)
			{
				trap->FX_PlayEntityEffectID(cgs.effects.redlightningwide, ef_org_l, axis, -1, -1, -1, -1);
			}
			else if (cent->currentState.botclass == BCLASS_ALORA)
			{
				trap->FX_PlayEntityEffectID(cgs.effects.purplelightningwide, ef_org_l, axis, -1, -1, -1, -1);
			}
			else if (cent->currentState.botclass == BCLASS_TAVION)
			{
				trap->FX_PlayEntityEffectID(cgs.effects.purplelightningwide, ef_org_l, axis, -1, -1, -1, -1);
			}
			else if (cent->currentState.botclass == BCLASS_KYLE)
			{
				trap->FX_PlayEntityEffectID(cgs.effects.yellowlightningwide, ef_org_l, axis, -1, -1, -1, -1);
			}
			else if (cent->currentState.botclass == BCLASS_SHADOWTROOPER)
			{
				trap->FX_PlayEntityEffectID(cgs.effects.greenlightningwide, ef_org_l, axis, -1, -1, -1, -1);
			}
			else
			{
				trap->FX_PlayEntityEffectID(cgs.effects.forceLightningWide, ef_org_l, axis, -1, -1, -1, -1);
			}
		}
		else
		{
			//arc
			if (cent->currentState.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING
				|| cent->currentState.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_NEW
				|| cent->currentState.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_OLD
				|| cent->currentState.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_START
				|| cent->currentState.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_HOLD
				|| cent->currentState.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_RELEASE)
			{
				if (cent->currentState.botclass == BCLASS_DESANN)
				{
					trap->FX_PlayEntityEffectID(cgs.effects.redlightning, ef_org_r, axis, -1, -1, -1, -1);
				}
				else if (cent->currentState.botclass == BCLASS_ALORA)
				{
					trap->FX_PlayEntityEffectID(cgs.effects.purplelightning, ef_org_r, axis, -1, -1, -1, -1);
				}
				else if (cent->currentState.botclass == BCLASS_TAVION)
				{
					trap->FX_PlayEntityEffectID(cgs.effects.purplelightning, ef_org_r, axis, -1, -1, -1, -1);
				}
				else if (cent->currentState.botclass == BCLASS_KYLE)
				{
					trap->FX_PlayEntityEffectID(cgs.effects.yellowlightning, ef_org_r, axis, -1, -1, -1, -1);
				}
				else if (cent->currentState.botclass == BCLASS_SHADOWTROOPER)
				{
					trap->FX_PlayEntityEffectID(cgs.effects.greenlightning, ef_org_r, axis, -1, -1, -1, -1);
				}
				else
				{
					trap->FX_PlayEntityEffectID(cgs.effects.forceLightning, ef_org_r, axis, -1, -1, -1, -1);
				}
			}
			if (cent->currentState.botclass == BCLASS_DESANN)
			{
				trap->FX_PlayEntityEffectID(cgs.effects.redlightning, ef_org_l, axis, -1, -1, -1, -1);
			}
			else if (cent->currentState.botclass == BCLASS_ALORA)
			{
				trap->FX_PlayEntityEffectID(cgs.effects.purplelightning, ef_org_l, axis, -1, -1, -1, -1);
			}
			else if (cent->currentState.botclass == BCLASS_TAVION)
			{
				trap->FX_PlayEntityEffectID(cgs.effects.purplelightning, ef_org_l, axis, -1, -1, -1, -1);
			}
			else if (cent->currentState.botclass == BCLASS_KYLE)
			{
				trap->FX_PlayEntityEffectID(cgs.effects.yellowlightning, ef_org_l, axis, -1, -1, -1, -1);
			}
			else if (cent->currentState.botclass == BCLASS_SHADOWTROOPER)
			{
				trap->FX_PlayEntityEffectID(cgs.effects.greenlightning, ef_org_l, axis, -1, -1, -1, -1);
			}
			else
			{
				trap->FX_PlayEntityEffectID(cgs.effects.forceLightning, ef_org_l, axis, -1, -1, -1, -1);
			}
		}
	}

	if (cent->currentState.PlayerEffectFlags & 1 << PEF_FLAMING/* && cg.snap->ps.forceHandExtend == HANDEXTEND_FLAMETHROWER_HOLD*/)
	{
		//player is firing flamethrower, render effect.
		vec3_t axis[3] = { 0 };
		vec3_t t_ang = { 0 }, f_ang = { 0 }, fx_dir = { 0 };
		vec3_t ef_org = { 0 };

		VectorSet(t_ang, cent->turAngles[PITCH], cent->turAngles[YAW], cent->turAngles[ROLL]);

		VectorSet(f_ang, cent->pe.torso.pitchAngle, cent->pe.torso.yawAngle, 0);

		AngleVectors(f_ang, fx_dir, NULL, NULL);

		if (!got_l_hand_matrix)
		{
			trap->G2API_GetBoltMatrix(cent->ghoul2, 0, ci->bolt_lhand, &l_hand_matrix, cent->turAngles,
				cent->lerpOrigin,
				cg.time, cgs.game_models, cent->modelScale);
			got_l_hand_matrix = qtrue;
		}

		ef_org[0] = l_hand_matrix.matrix[0][3];
		ef_org[1] = l_hand_matrix.matrix[1][3];
		ef_org[2] = l_hand_matrix.matrix[2][3];

		AnglesToAxis(f_ang, axis);

		trap->FX_PlayEntityEffectID(cgs.effects.flamethrower, ef_org, axis, -1, -1, -1, -1);
	}

	// burning (game w_saber.c, PEF_BURNING, 2026-10-15): the Jedi Knight Galaxies burning effect bolted on the lower back
	// (lower_lumbar, as SJE), re-triggered every 200 ms while the character burns (as SJE's buff efx debounce)
	if (cent->currentState.PlayerEffectFlags & 1 << PEF_BURNING && cent->ghoul2 && !(cent->currentState.eFlags & EF_DEAD))
	{
		static int s_burnFxTime[MAX_GENTITIES];
		static int s_burnFx;
		const int burn_num = cent->currentState.number;

		if (!s_burnFx)
		{
			s_burnFx = trap->FX_RegisterEffect("sje_burn/burning");
		}
		if (s_burnFxTime[burn_num] > cg.time + 1000)
		{
			// cg.time restarted (new map)
			s_burnFxTime[burn_num] = 0;
		}
		if (s_burnFx && cg.time >= s_burnFxTime[burn_num])
		{
			const int burn_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "lower_lumbar");

			s_burnFxTime[burn_num] = cg.time + 200;
			if (burn_bolt >= 0)
			{
				trap->FX_PlayBoltedEffectID(s_burnFx, cent->lerpOrigin, cent->ghoul2, burn_bolt, burn_num, 0, 0, qtrue);
			}
			else
			{
				vec3_t burn_up = { 0, 0, 1 };
				trap->FX_PlayEffectID(s_burnFx, cent->lerpOrigin, burn_up, -1, -1, qfalse);
			}
		}
	}

	// Force Repulse charging (floating, bg_pmove PM_RepulseHover): a blue light and the repulse refraction around the
	// body, as SP's PW_FORCE_REPULSE (2026-10-12)
	if (cent->currentState.forcePowersActive & 1 << FP_REPULSE && cent->currentState.eType != ET_NPC)
	{
		vec3_t blue = { 0 };
		VectorScale(colorTable[CT_LTBLUE1], 255.0f, blue);
		trap->R_AddLightToScene(cent->lerpOrigin, 200 + (rand() & 31), 0.2f, 0.2f, 1.0f);
		CG_ForceRepulseRefraction(cent->lerpOrigin, NULL, blue);
	}

	// Force Repulse blast (w_force.c SJE_RepulseThrow, at the throw frame of its anim): SP's expanding repulse refraction
	// around the body, a blue light; its own timer so the push effects below don't restart it
	if (cent->currentState.eFlags & EF_BODYPUSH && cent->currentState.torsoAnim == BOTH_SUPERPUSH)
	{
		vec3_t blue = { 0 };
		const int savedFade = cent->bodyFadeTime;
		VectorScale(colorTable[CT_LTBLUE1], 255.0f, blue);
		trap->R_AddLightToScene(cent->lerpOrigin, 200 + (rand() & 31), 0.2f, 0.2f, 1.0f);
		cent->bodyFadeTime = cent->repulseFadeTime;
		CG_ForceRepulseRefraction(cent->lerpOrigin, cent, blue);
		cent->repulseFadeTime = cent->bodyFadeTime;
		cent->bodyFadeTime = savedFade;
	}
	else
	{
		cent->repulseFadeTime = 0;
	}

	//fullbody push effect (not during the repulse blast above)
	if (cent->currentState.eFlags & EF_BODYPUSH && !(cent->currentState.torsoAnim == BOTH_SUPERPUSH))
	{
		if (com_outcast.integer == 0) //JKA
		{
			CG_ForcePushBodyBlur(cent);
		}
		else if (com_outcast.integer == 1) //JKO
		{
			CG_ForcePushBodyBlur(cent);
		}
		else if (com_outcast.integer == 2) // NO EFFECT
		{
			//no effect
		}
		else // BACKUP
		{
			CG_ForcePushBodyBlur(cent);
		}
	}

	CG_ClothForcePush(cent);
	CG_GrassForceWave(cent);

	if (cent->currentState.powerups & 1 << PW_DISINT_4)
	{
		vec3_t t_ang = { 0 };
		vec3_t ef_org = { 0 };

		VectorSet(t_ang, cent->turAngles[PITCH], cent->turAngles[YAW], cent->turAngles[ROLL]);

		if (!got_l_hand_matrix)
		{
			trap->G2API_GetBoltMatrix(cent->ghoul2, 0, ci->bolt_lhand, &l_hand_matrix, cent->turAngles,
				cent->lerpOrigin,
				cg.time, cgs.game_models, cent->modelScale);
			got_l_hand_matrix = qtrue;
		}

		ef_org[0] = l_hand_matrix.matrix[0][3];
		ef_org[1] = l_hand_matrix.matrix[1][3];
		ef_org[2] = l_hand_matrix.matrix[2][3];

		if (cent->currentState.forcePowersActive & 1 << FP_GRIP &&
			(cg.renderingThirdPerson || cent->currentState.number != cg.snap->ps.clientNum))
		{
			vec3_t bolt_dir = { 0 };
			vec3_t orig_bolt = { 0 };
			VectorCopy(ef_org, orig_bolt);
			BG_GiveMeVectorFromMatrix(&l_hand_matrix, NEGATIVE_Y, bolt_dir);

			CG_ForceBlurSP(ef_org, qtrue);
		}
		else if (!(cent->currentState.forcePowersActive & 1 << FP_GRIP))
		{
			if (cg_outcastpusheffect.integer == 1)
			{
				CG_ForceBlurSP(ef_org, qfalse);
				if ((cent->currentState.weapon == WP_NONE || cent->currentState.weapon == WP_MELEE
					|| cent->currentState.weapon == WP_SABER && cent->currentState.saberHolstered == 2)
					&& ci->bolt_rhand >= 0)
				{
					mdxaBone_t r_hand_matrix = { 0 };
					vec3_t r_org = { 0 };

					trap->G2API_GetBoltMatrix(cent->ghoul2, 0, ci->bolt_rhand, &r_hand_matrix, cent->turAngles,
						cent->lerpOrigin, cg.time, cgs.game_models, cent->modelScale);
					r_org[0] = r_hand_matrix.matrix[0][3];
					r_org[1] = r_hand_matrix.matrix[1][3];
					r_org[2] = r_hand_matrix.matrix[2][3];
					CG_ForceBlurSP(r_org, qfalse);
				}
			}
			else
			{
				CG_ForcePushBlur(ef_org, cent);
			}
		}
	}
	else if (cent->bodyFadeTime)
	{
		//reset the counter for keeping track of push refraction effect state
		cent->bodyFadeTime = 0;
	}

	if (com_outcast.integer != 2 && cent->ghoul2 && !(cent->currentState.eFlags & EF_DEAD)
		&& (cg.renderingThirdPerson || cent->currentState.number != cg.snap->ps.clientNum))
	{
		const int sp_fx_torso = BG_UnstyleAnim(cent->currentState.torsoAnim);
		// (2026-12-20) Force Grasp plays the choke anim on the one it holds too, and he got grip's choke effects. SP draws
		// those only on the gripped (EF_FORCE_GRIPPED) and grasp's blue blur at the hips of the grasped (EF_FORCE_GRASPED)
		const qboolean grasped = cent->currentState.powerups & 1 << PW_GRASPED ? qtrue : qfalse;
		const qboolean choking = !grasped && (sp_fx_torso == BOTH_CHOKE1 || sp_fx_torso == BOTH_CHOKE3
			|| sp_fx_torso == BOTH_CHOKE4) ? qtrue : qfalse;

		if (grasped)
		{
			const int pelvis_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "pelvis"); // (SP: crotchBolt)

			if (pelvis_bolt >= 0)
			{
				mdxaBone_t pelvis_matrix = { 0 };
				vec3_t pelvis_org = { 0 };

				trap->G2API_GetBoltMatrix(cent->ghoul2, 0, pelvis_bolt, &pelvis_matrix, cent->turAngles, cent->lerpOrigin,
					cg.time, cgs.game_models, cent->modelScale);
				pelvis_org[0] = pelvis_matrix.matrix[0][3];
				pelvis_org[1] = pelvis_matrix.matrix[1][3];
				pelvis_org[2] = pelvis_matrix.matrix[2][3];
				CG_ForceBlurSP(pelvis_org, qfalse);
			}
		}

		if ((choking || (cent->currentState.forcePowersActive & 1 << FP_DEADLYSIGHT)) && ci->bolt_head >= 0)
		{
			mdxaBone_t head_matrix = { 0 };
			vec3_t head_org = { 0 };

			trap->G2API_GetBoltMatrix(cent->ghoul2, 0, ci->bolt_head, &head_matrix, cent->turAngles, cent->lerpOrigin,
				cg.time, cgs.game_models, cent->modelScale);
			head_org[0] = head_matrix.matrix[0][3];
			head_org[1] = head_matrix.matrix[1][3];
			head_org[2] = head_matrix.matrix[2][3];
			CG_ForceBlurSP(head_org, qtrue);
		}

		if (choking && com_outcast.integer != 0)
		{
			static int s_gripNeckTime[MAX_GENTITIES];
			static int s_gripNeckFx;
			const int neck_num = cent->currentState.number;

			if (!s_gripNeckFx)
			{
				s_gripNeckFx = trap->FX_RegisterEffect("force/grip_neck");
			}
			if (neck_num >= 0 && neck_num < MAX_GENTITIES)
			{
				if (s_gripNeckTime[neck_num] > cg.time + 1000)
				{
					s_gripNeckTime[neck_num] = 0;
				}
				if (s_gripNeckFx && cg.time >= s_gripNeckTime[neck_num])
				{
					const int neck_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "cervical");

					s_gripNeckTime[neck_num] = cg.time + 300;
					if (neck_bolt >= 0)
					{
						trap->FX_PlayBoltedEffectID(s_gripNeckFx, cent->lerpOrigin, cent->ghoul2, neck_bolt,
							neck_num, 0, 0, qtrue);
					}
				}
			}
		}

		if (cent->currentState.forcePowersActive & 1 << FP_GRASP)
		{
			if (!got_l_hand_matrix)
			{
				trap->G2API_GetBoltMatrix(cent->ghoul2, 0, ci->bolt_lhand, &l_hand_matrix, cent->turAngles,
					cent->lerpOrigin, cg.time, cgs.game_models, cent->modelScale);
				got_l_hand_matrix = qtrue;
			}
			vec3_t grasp_org = { l_hand_matrix.matrix[0][3], l_hand_matrix.matrix[1][3], l_hand_matrix.matrix[2][3] };
			CG_ForceBlurSP(grasp_org, qfalse);
		}
	}

	if (cent->currentState.powerups & (1 << PW_SPHERESHIELDED))
	{
		trap->S_AddLoopingSound(cent->currentState.number, cg.refdef.vieworg, vec3_origin, trap->S_RegisterSound("sound/barrier/barrier_loop.wav"));
	}

	if (cent->currentState.weapon == WP_STUN_BATON && cent->currentState.number == cg.snap->ps.clientNum)
	{
		if (cent->currentState.weapon == WP_STUN_BATON && cent->currentState.eFlags & EF_ALT_FIRING)
		{
			trap->S_AddLoopingSound(cent->currentState.number, cg.refdef.vieworg, vec3_origin,
				trap->S_RegisterSound("sound/weapons/concussion/idle_lp.wav"));
		}
		else
		{
			trap->S_AddLoopingSound(cent->currentState.number, cg.refdef.vieworg, vec3_origin,
				trap->S_RegisterSound("sound/weapons/baton/idle.wav"));
		}
	}

	//NOTE: All effects that should be visible during mindtrick should go above here

	if (iwantout)
	{
		goto stillDoSaber;
		//return;
	}
	if (do_alpha)
	{
		legs.renderfx |= RF_FORCE_ENT_ALPHA;
		legs.shaderRGBA[3] = cent->trickAlpha;

		if (legs.shaderRGBA[3] < 1)
		{
			//don't cancel it out even if it's < 1
			legs.shaderRGBA[3] = 1;
		}
	}

	if (cent->teamPowerEffectTime > cg.time)
	{
		if (cent->teamPowerType == 3)
		{
			//absorb is a somewhat different effect entirely
			//Guess I'll take care of it where it's always been, just checking these values instead.
		}
		else
		{
			vec4_t pre_col = { 0 };
			int pre_rfx = 0;

			pre_rfx = legs.renderfx;

			legs.renderfx |= RF_RGB_TINT;
			legs.renderfx |= RF_FORCE_ENT_ALPHA;

			pre_col[0] = legs.shaderRGBA[0];
			pre_col[1] = legs.shaderRGBA[1];
			pre_col[2] = legs.shaderRGBA[2];
			pre_col[3] = legs.shaderRGBA[3];

			if (cent->teamPowerType == 1)
			{
				//heal
				legs.shaderRGBA[0] = 0;
				legs.shaderRGBA[1] = 255;
				legs.shaderRGBA[2] = 0;
			}
			else if (cent->teamPowerType == 0)
			{
				//regen
				legs.shaderRGBA[0] = 0;
				legs.shaderRGBA[1] = 0;
				legs.shaderRGBA[2] = 255;
			}
			else
			{
				//drain
				legs.shaderRGBA[0] = 255;
				legs.shaderRGBA[1] = 0;
				legs.shaderRGBA[2] = 0;
			}

			legs.shaderRGBA[3] = (cent->teamPowerEffectTime - cg.time) / 8;

			legs.customShader = trap->R_RegisterShader("powerups/ysalimarishell");
			trap->R_AddRefEntityToScene(&legs);

			legs.customShader = 0;
			legs.renderfx = pre_rfx;
			legs.shaderRGBA[0] = pre_col[0];
			legs.shaderRGBA[1] = pre_col[1];
			legs.shaderRGBA[2] = pre_col[2];
			legs.shaderRGBA[3] = pre_col[3];
		}
	}

	//If you've tricked this client.
	if (cg.snap && CG_IsMindTricked(cg.snap->ps.fd.forceMindtrickTargetIndex,
		cg.snap->ps.fd.forceMindtrickTargetIndex2,
		cg.snap->ps.fd.forceMindtrickTargetIndex3,
		cg.snap->ps.fd.forceMindtrickTargetIndex4,
		cent->currentState.number))
	{
		if (cent->ghoul2)
		{
			vec3_t ef_org = { 0 };
			vec3_t t_ang = { 0 }, fx_ang = { 0 };
			matrix3_t axis = { 0 };

			//VectorSet( tAng, 0, cent->pe.torso.yawAngle, 0 );
			VectorSet(t_ang, cent->turAngles[PITCH], cent->turAngles[YAW], cent->turAngles[ROLL]);

			trap->G2API_GetBoltMatrix(cent->ghoul2, 0, ci->bolt_head, &boltMatrix, t_ang, cent->lerpOrigin, cg.time,
				cgs.game_models, cent->modelScale);

			BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, ef_org);
			BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, fx_ang);

			axis[0][0] = boltMatrix.matrix[0][0];
			axis[0][1] = boltMatrix.matrix[1][0];
			axis[0][2] = boltMatrix.matrix[2][0];

			axis[1][0] = boltMatrix.matrix[0][1];
			axis[1][1] = boltMatrix.matrix[1][1];
			axis[1][2] = boltMatrix.matrix[2][1];

			axis[2][0] = boltMatrix.matrix[0][2];
			axis[2][1] = boltMatrix.matrix[1][2];
			axis[2][2] = boltMatrix.matrix[2][2];

			trap->FX_PlayEntityEffectID(cgs.effects.mForceConfustionOld, ef_org, axis, -1, -1, -1, -1);
		}
	}

	if (cent->currentState.time2 &&
		(cg.renderingThirdPerson ||
			cg_trueguns.integer ||
			cg.predictedPlayerState.weapon == WP_SABER ||
			cg.predictedPlayerState.weapon == WP_MELEE ||
			cg.snap->ps.clientNum != cent->currentState.number))
	{
		int i = 0;
		int rendered_holos = 0;
		refEntity_t holo_ref = { 0 };

		while (i < NUM_FORCE_POWERS && rendered_holos < 3)
		{
			if (cent->currentState.time2 & 1 << i && forceHolocronModels[i]) // the ported SP powers have no holocron
			{
				memset(&holo_ref, 0, sizeof holo_ref);

				VectorCopy(cent->lerpOrigin, elevated);
				elevated[2] += 8;

				VectorCopy(elevated, holo_ref.lightingOrigin);
				holo_ref.shadowPlane = shadowPlane;
				holo_ref.renderfx = 0; //RF_THIRD_PERSON;

				if (rendered_holos == 0)
				{
					angle = (cg.time / 8 & 255) * (M_PI * 2) / 255;
					dir[0] = cos(angle) * 20;
					dir[1] = sin(angle) * 20;
					dir[2] = cos(angle) * 20;
					VectorAdd(elevated, dir, holo_ref.origin);

					angles[0] = sin(angle) * 30;
					angles[1] = angle * 180 / M_PI + 90;
					if (angles[1] > 360)
						angles[1] -= 360;
					angles[2] = 0;
					AnglesToAxis(angles, holo_ref.axis);
				}
				else if (rendered_holos == 1)
				{
					angle = (cg.time / 8 & 255) * (M_PI * 2) / 255 + M_PI;
					if (angle > M_PI * 2)
						angle -= M_PI * 2;
					dir[0] = sin(angle) * 20;
					dir[1] = cos(angle) * 20;
					dir[2] = cos(angle) * 20;
					VectorAdd(elevated, dir, holo_ref.origin);

					angles[0] = cos(angle - 0.5 * M_PI) * 30;
					angles[1] = 360 - angle * 180 / M_PI;
					if (angles[1] > 360)
						angles[1] -= 360;
					angles[2] = 0;
					AnglesToAxis(angles, holo_ref.axis);
				}
				else
				{
					angle = (cg.time / 6 & 255) * (M_PI * 2) / 255 + 0.5 * M_PI;
					if (angle > M_PI * 2)
						angle -= M_PI * 2;
					dir[0] = sin(angle) * 20;
					dir[1] = cos(angle) * 20;
					dir[2] = 0;
					VectorAdd(elevated, dir, holo_ref.origin);

					VectorCopy(dir, holo_ref.axis[1]);
					VectorNormalize(holo_ref.axis[1]);
					VectorSet(holo_ref.axis[2], 0, 0, 1);
					CrossProduct(holo_ref.axis[1], holo_ref.axis[2], holo_ref.axis[0]);
				}

				holo_ref.modelScale[0] = 0.5;
				holo_ref.modelScale[1] = 0.5;
				holo_ref.modelScale[2] = 0.5;
				ScaleModelAxis(&holo_ref);

				{
					float wv = 0.0f;
					addspriteArgStruct_t fx_s_args = { 0 };
					vec3_t holo_center = { 0 };

					holo_center[0] = holo_ref.origin[0] + holo_ref.axis[2][0] * 18;
					holo_center[1] = holo_ref.origin[1] + holo_ref.axis[2][1] * 18;
					holo_center[2] = holo_ref.origin[2] + holo_ref.axis[2][2] * 18;

					wv = sin(cg.time * 0.004f) * 0.08f + 0.1f;

					VectorCopy(holo_center, fx_s_args.origin);
					VectorClear(fx_s_args.vel);
					VectorClear(fx_s_args.accel);
					fx_s_args.scale = wv * 60;
					fx_s_args.dscale = wv * 60;
					fx_s_args.sAlpha = wv * 12;
					fx_s_args.eAlpha = wv * 12;
					fx_s_args.rotation = 0.0f;
					fx_s_args.bounce = 0.0f;
					fx_s_args.life = 1.0f;

					fx_s_args.flags = 0x08000000 | 0x00000001;

					if (force_power_dark_light[i] == FORCE_DARKSIDE)
					{
						//dark
						fx_s_args.sAlpha *= 3;
						fx_s_args.eAlpha *= 3;
						fx_s_args.shader = cgs.media.redSaberGlowShader;
						trap->FX_AddSprite(&fx_s_args);
					}
					else if (force_power_dark_light[i] == FORCE_LIGHTSIDE)
					{
						//light
						fx_s_args.sAlpha *= 1.5;
						fx_s_args.eAlpha *= 1.5;
						fx_s_args.shader = cgs.media.redSaberGlowShader;
						trap->FX_AddSprite(&fx_s_args);
						fx_s_args.shader = cgs.media.greenSaberGlowShader;
						trap->FX_AddSprite(&fx_s_args);
						fx_s_args.shader = cgs.media.blueSaberGlowShader;
						trap->FX_AddSprite(&fx_s_args);
					}
					else
					{
						//neutral
						if (i == FP_SABER_OFFENSE ||
							i == FP_SABER_DEFENSE ||
							i == FP_SABERTHROW)
						{
							//saber power
							fx_s_args.sAlpha *= 1.5;
							fx_s_args.eAlpha *= 1.5;
							fx_s_args.shader = cgs.media.greenSaberGlowShader;
							trap->FX_AddSprite(&fx_s_args);
						}
						else
						{
							fx_s_args.sAlpha *= 0.5;
							fx_s_args.eAlpha *= 0.5;
							fx_s_args.shader = cgs.media.greenSaberGlowShader;
							trap->FX_AddSprite(&fx_s_args);
							fx_s_args.shader = cgs.media.blueSaberGlowShader;
							trap->FX_AddSprite(&fx_s_args);
						}
					}
				}

				holo_ref.hModel = trap->R_RegisterModel(forceHolocronModels[i]);
				trap->R_AddRefEntityToScene(&holo_ref);

				rendered_holos++;
			}
			i++;
		}
	}

	if (cent->currentState.powerups & 1 << PW_YSALAMIRI ||
		cgs.gametype == GT_CTY && (cent->currentState.powerups & 1 << PW_REDFLAG ||
			cent->currentState.powerups & 1 << PW_BLUEFLAG))
	{
		if (cgs.gametype == GT_CTY && cent->currentState.powerups & 1 << PW_REDFLAG)
		{
			CG_DrawPlayerSphere(cent, cent->lerpOrigin, 1.4f, cgs.media.ysaliredShader);
		}
		else if (cgs.gametype == GT_CTY && cent->currentState.powerups & 1 << PW_BLUEFLAG)
		{
			CG_DrawPlayerSphere(cent, cent->lerpOrigin, 1.4f, cgs.media.ysaliblueShader);
		}
		else
		{
			CG_DrawPlayerSphere(cent, cent->lerpOrigin, 1.4f, cgs.media.ysalimariShader);
		}
	}

	if (cent->currentState.powerups & 1 << PW_GALAK_SHIELD)
	{
		CG_DrawPlayerSphere(cent, cent->lerpOrigin, 1.4f, cgs.media.galakShader);
	}

	if (cent->currentState.powerups & 1 << PW_FORCE_BOON)
	{
		CG_DrawPlayerSphere(cent, cent->lerpOrigin, 2.0f, cgs.media.boonShader);
	}

	if (cent->currentState.powerups & 1 << PW_FORCE_ENLIGHTENED_DARK)
	{
		CG_DrawPlayerSphere(cent, cent->lerpOrigin, 2.0f, cgs.media.endarkenmentShader);
	}
	else if (cent->currentState.powerups & 1 << PW_FORCE_ENLIGHTENED_LIGHT)
	{
		CG_DrawPlayerSphere(cent, cent->lerpOrigin, 2.0f, cgs.media.enlightenmentShader);
	}

	if (cent->currentState.eFlags & EF_INVULNERABLE)
	{
		CG_DrawPlayerSphere(cent, cent->lerpOrigin, 1.0f, cgs.media.invulnerabilityShader);
	}
	health = cg.snap->ps.stats[STAT_HEALTH];

	if (cent->currentState.powerups & 1 << PW_INVINCIBLE
		&& cent->currentState.groundEntityNum != ENTITYNUM_NONE
		&& health > 1)
	{
		if (cent->ghoul2)
		{
			vec3_t ef_org = { 0 };
			vec3_t t_ang = { 0 }, fx_ang = { 0 };
			matrix3_t axis = { 0 };

			VectorSet(t_ang, cent->turAngles[PITCH], cent->turAngles[YAW], cent->turAngles[ROLL]);

			trap->G2API_GetBoltMatrix(cent->ghoul2, 0, ci->bolt_head, &boltMatrix, t_ang, cent->lerpOrigin, cg.time,
				cgs.game_models, cent->modelScale);

			BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, ef_org);
			BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, fx_ang);

			axis[0][0] = boltMatrix.matrix[0][0];
			axis[0][1] = boltMatrix.matrix[1][0];
			axis[0][2] = boltMatrix.matrix[2][0];

			axis[1][0] = boltMatrix.matrix[0][1];
			axis[1][1] = boltMatrix.matrix[1][1];
			axis[1][2] = boltMatrix.matrix[2][1];

			axis[2][0] = boltMatrix.matrix[0][2];
			axis[2][1] = boltMatrix.matrix[1][2];
			axis[2][2] = boltMatrix.matrix[2][2];

			trap->FX_PlayEntityEffectID(cgs.effects.forceInvincibility, ef_org, axis, -1, -1, -1, -1);
		}
	}

	if (cent->currentState.powerups & 1 << PW_MEDITATE
		&& health > 1)
	{
		if (cent->ghoul2)
		{
			vec3_t ef_org = { 0 };
			vec3_t t_ang = { 0 }, fx_ang = { 0 };
			matrix3_t axis = { 0 };

			VectorSet(t_ang, cent->turAngles[PITCH], cent->turAngles[YAW], cent->turAngles[ROLL]);

			trap->G2API_GetBoltMatrix(cent->ghoul2, 0, ci->bolt_head, &boltMatrix, t_ang, cent->lerpOrigin, cg.time,
				cgs.game_models, cent->modelScale);

			BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, ef_org);
			BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, fx_ang);

			axis[0][0] = boltMatrix.matrix[0][0];
			axis[0][1] = boltMatrix.matrix[1][0];
			axis[0][2] = boltMatrix.matrix[2][0];

			axis[1][0] = boltMatrix.matrix[0][1];
			axis[1][1] = boltMatrix.matrix[1][1];
			axis[1][2] = boltMatrix.matrix[2][1];

			axis[2][0] = boltMatrix.matrix[0][2];
			axis[2][1] = boltMatrix.matrix[1][2];
			axis[2][2] = boltMatrix.matrix[2][2];

			trap->FX_PlayEntityEffectID(cgs.effects.forceInvincibility, ef_org, axis, -1, -1, -1, -1);
		}
	}

stillDoSaber:
	if (cent->currentState.eFlags & EF_DEAD && cent->currentState.weapon == WP_SABER)
	{
		//cent->saberLength = 0;
		BG_SI_SetDesiredLength(&ci->saber[0], 0, -1);
		BG_SI_SetDesiredLength(&ci->saber[1], 0, -1);

		draw_player_saber = qtrue;
	}
	else if (cent->currentState.weapon == WP_SABER)
	{
		if (cent->currentState.saberHolstered < 2 &&
			(!cent->currentState.saberInFlight //saber not in flight
				|| ci->saber[1].soundLoop) //??? //racc - or we have dual sabers
			&& !(cent->currentState.eFlags & EF_DEAD)) //still alive
		{
			vec3_t sound_spot = { 0 };
			qboolean did_first_sound = qfalse;

			if (cg.snap->ps.clientNum == cent->currentState.number)
			{
				VectorCopy(cg.refdef.vieworg, sound_spot);
			}
			else
			{
				VectorCopy(cent->lerpOrigin, sound_spot);
			}

			if (ci->saber[0].model[0]
				&& ci->saber[0].soundLoop
				&& !cent->currentState.saberInFlight)
			{
				int i = 0;
				qboolean has_len = qfalse;

				while (i < ci->saber[0].numBlades)
				{
					if (ci->saber[0].blade[i].length)
					{
						has_len = qtrue;
						break;
					}
					i++;
				}

				if (has_len)
				{
					trap->S_AddLoopingSound(cent->currentState.number, sound_spot, vec3_origin,
						ci->saber[0].soundLoop);
					did_first_sound = qtrue;
				}
			}
			if (ci->saber[1].model[0]
				&& ci->saber[1].soundLoop
				&& (!did_first_sound || ci->saber[0].soundLoop != ci->saber[1].soundLoop))
			{
				int i = 0;
				qboolean has_len = qfalse;

				while (i < ci->saber[1].numBlades)
				{
					if (ci->saber[1].blade[i].length)
					{
						has_len = qtrue;
						break;
					}
					i++;
				}

				if (has_len)
				{
					trap->S_AddLoopingSound(cent->currentState.number, sound_spot, vec3_origin,
						ci->saber[1].soundLoop);
				}
			}
		}

		if (iwantout
			&& !cent->currentState.saberInFlight)
		{
			if (cent->currentState.eFlags & EF_DEAD)
			{
				if (cent->ghoul2
					&& cent->currentState.saberInFlight
					&& g2_has_weapon)
				{
					//special case, kill the saber on a freshly dead player if another source says to.
					trap->G2API_RemoveGhoul2Model(&cent->ghoul2, 1);
					g2_has_weapon = qfalse;
				}
			}
			return;
			//goto endOfCall;
		}

		if (g2_has_weapon
			&& cent->currentState.saberInFlight)
		{
			//keep this set, so we don't re-unholster the thing when we get it back, even if it's knocked away.
			cent->saberWasInFlight = qtrue;
		}

		if (cent->currentState.saberInFlight
			&& cent->currentState.saberEntityNum)
		{
			centity_t* saberEnt = NULL;

			saberEnt = &cg_entities[cent->currentState.saberEntityNum];

			if (g2_has_weapon || !cent->bolt3 ||
				saberEnt->serverSaberHitIndex != saberEnt->currentState.modelIndex)
			{
				//saber is in flight, do not have it as a standard weapon model
				qboolean add_bolts = qfalse;
				mdxaBone_t bolt_mat = { 0 };

				if (g2_has_weapon)
				{
					//ah well, just stick it over the right hand right now.
					trap->G2API_GetBoltMatrix(cent->ghoul2, 0, ci->bolt_rhand, &bolt_mat, cent->turAngles,
						cent->lerpOrigin,
						cg.time, cgs.game_models, cent->modelScale);
					BG_GiveMeVectorFromMatrix(&bolt_mat, ORIGIN, saberEnt->currentState.pos.trBase);

					trap->G2API_RemoveGhoul2Model(&cent->ghoul2, 1);
					g2_has_weapon = qfalse;
				}

				saberEnt->currentState.pos.trTime = cg.time;
				saberEnt->currentState.apos.trTime = cg.time;

				VectorCopy(saberEnt->currentState.pos.trBase, saberEnt->lerpOrigin);
				VectorCopy(saberEnt->currentState.apos.trBase, saberEnt->lerpAngles);

				cent->bolt3 = saberEnt->currentState.apos.trBase[0];
				if (!cent->bolt3)
				{
					cent->bolt3 = 1;
				}
				cent->bolt2 = 0;

				saberEnt->currentState.bolt2 = 123;

				if (saberEnt->ghoul2 &&
					saberEnt->serverSaberHitIndex == saberEnt->currentState.modelIndex)
				{
					// now set up the gun bolt on it
					add_bolts = qtrue;
				}
				else
				{
					const char* saber_model = CG_ConfigString(CS_MODELS + saberEnt->currentState.modelIndex);

					saberEnt->serverSaberHitIndex = saberEnt->currentState.modelIndex;

					if (saberEnt->ghoul2)
					{
						//clean if we already have one (because server changed model string index)
						trap->G2API_CleanGhoul2Models(&saberEnt->ghoul2);
						saberEnt->ghoul2 = 0;
					}

					if (saber_model && saber_model[0])
					{
						trap->G2API_InitGhoul2Model(&saberEnt->ghoul2, saber_model, 0, 0, 0, 0, 0);
					}
					else if (ci->saber[0].model[0])
					{
						trap->G2API_InitGhoul2Model(&saberEnt->ghoul2, ci->saber[0].model, 0, 0, 0, 0, 0);
					}
					else
					{
						trap->G2API_InitGhoul2Model(&saberEnt->ghoul2, DEFAULT_SABER_MODEL, 0, 0, 0, 0, 0);
					}

					if (saberEnt->ghoul2)
					{
						add_bolts = qtrue;

						VectorCopy(saberEnt->currentState.pos.trBase, saberEnt->lerpOrigin);
						VectorCopy(saberEnt->currentState.apos.trBase, saberEnt->lerpAngles);
						saberEnt->currentState.pos.trTime = cg.time;
						saberEnt->currentState.apos.trTime = cg.time;
					}
				}

				if (add_bolts)
				{
					int   m = 0;
					int   tag_bolt = 0;
					char* tag_name = NULL;

					while (m < ci->saber[0].numBlades)
					{
						tag_name = va("*blade%i", m + 1);
						tag_bolt = trap->G2API_AddBolt(saberEnt->ghoul2, 0, tag_name);

						if (tag_bolt == -1)
						{
							if (m == 0)
							{
								// Try JK2 fallback
								tag_bolt = trap->G2API_AddBolt(saberEnt->ghoul2, 0, "*flash");

								if (tag_bolt == -1)
								{
#ifdef _DEBUG
									Com_Printf("^1WARNING:^7 Saber model '%s' missing '%s' and '*flash'. Using runtime fallback bolt.\n",
										ci->saber[0].model, tag_name);
#endif
									// --- Runtime fallback bolt ---
									// Attach a bolt at the model origin so the blade still renders.
									tag_bolt = trap->G2API_AddBolt(saberEnt->ghoul2, 0, "*origin");
								}

								break;
							}

#ifdef _DEBUG
							Com_Printf("^1WARNING:^7 Saber model '%s' missing '%s'. Using runtime fallback bolt.\n",
								ci->saber[0].model, tag_name);
#endif
							// --- Runtime fallback bolt for secondary blades ---
							tag_bolt = trap->G2API_AddBolt(saberEnt->ghoul2, 0, "*origin");
							break;
						}

						m++;
					}
				}
			}

			if (saberEnt && saberEnt->ghoul2)
			{
				vec3_t blade_angles = { 0 };
				vec3_t t_ang = { 0 };
				vec3_t ef_org = { 0 };
				float wv = 0.0f;
				addspriteArgStruct_t fx_s_args = { 0 };

				if (!cent->bolt2)
				{
					cent->bolt2 = cg.time;
				}

				if (cent->bolt3 != 90)
				{
					if (cent->bolt3 < 90)
					{
						cent->bolt3 += (cg.time - cent->bolt2) * 0.5f;

						if (cent->bolt3 > 90)
						{
							cent->bolt3 = 90;
						}
					}
					else if (cent->bolt3 > 90)
					{
						cent->bolt3 -= (cg.time - cent->bolt2) * 0.5f;

						if (cent->bolt3 < 90)
						{
							cent->bolt3 = 90;
						}
					}
				}

				cent->bolt2 = cg.time;

				saberEnt->currentState.apos.trBase[0] = cent->bolt3;
				saberEnt->lerpAngles[0] = cent->bolt3;

				if (!saberEnt->currentState.saberInFlight && saberEnt->currentState.bolt2 != 123)
				{
					//owner is pulling is back
					if (!(ci->saber[0].saberFlags & SFL_RETURN_DAMAGE)
						|| cent->currentState.saberHolstered)
					{
						vec3_t owndir = { 0 };

						VectorSubtract(saberEnt->lerpOrigin, cent->lerpOrigin, owndir);
						VectorNormalize(owndir);

						vectoangles(owndir, owndir);

						owndir[0] += 90;

						if (!(saberEnt->currentState.eFlags & EF_MISSILE_STICK))
						{
							//As long as your not stuck orient towards the player
							VectorCopy(owndir, saberEnt->currentState.apos.trBase);
							VectorCopy(owndir, saberEnt->lerpAngles);
							VectorClear(saberEnt->currentState.apos.trDelta);
						}
					}
				}

				//We don't actually want to rely entirely on server updates to render the position of the saber, because we actually know generally where
				//it's going to be before the first position update even gets here, and it needs to start getting rendered the instant the saber model is
				//removed from the player hand. So we'll just render it manually and let normal rendering for the entity be ignored.
				if (!saberEnt->currentState.saberInFlight && saberEnt->currentState.bolt2 != 123)
				{
					//tell it that we're a saber and to render the glow around our handle because we're being pulled back
					saberEnt->bolt3 = 999;
				}

				saberEnt->currentState.modelGhoul2 = 1;
				CG_ManualEntityRender(saberEnt);
				saberEnt->bolt3 = 0;
				saberEnt->currentState.modelGhoul2 = 127;

				VectorCopy(saberEnt->lerpAngles, blade_angles);
				blade_angles[ROLL] = 0;

				//racc - set blade length of first saber for rendering
				if (cent->currentState.saberHolstered == 0)
				{
					BG_SI_SetDesiredLength(&ci->saber[0], -1, -1);
				}
				else
				{
					BG_SI_SetDesiredLength(&ci->saber[0], 0, -1);
				}

				// basejka code
				if (ci->saber[0].numBlades > 1 //staff
					&& cent->currentState.saberHolstered == 1) //extra blades off
				{
					//only first blade should be on
					BG_SI_SetDesiredLength(&ci->saber[0], 0, -1);
					BG_SI_SetDesiredLength(&ci->saber[0], -1, 0);
				}
				else
				{
					BG_SI_SetDesiredLength(&ci->saber[0], -1, -1);
				}

				//racc - set render for the second saber's blade as needed
				if (ci->saber[1].model[0] //dual sabers (SJE: was the array itself = always true)
					&& cent->currentState.saberHolstered == 1) //second one off
				{
					BG_SI_SetDesiredLength(&ci->saber[1], 0, -1);
				}
				else
				{
					BG_SI_SetDesiredLength(&ci->saber[1], -1, -1);
				}
				if (cent->currentState.saberHolstered < 2)
				{
					int l = 0;
					int k = 0;
					//racc - saber blades are active, render them for thrown sabers.
					//Only want to do for the first saber actually, it's the one in flight.
					while (l < 1)
					{
						if (!ci->saber[l].model[0])
						{
							break;
						}

						k = 0;
						while (k < ci->saber[l].numBlades)
						{
							if (l == 0 //first saber
								&& cent->currentState.saberHolstered == 1 //extra blades should be off
								&& k > 0) //this is an extra blade
							{
								//extra blades off
								//don't draw them
								CG_AddSaberBlade(cent, saberEnt, 0, l, k, saberEnt->lerpOrigin, blade_angles, qtrue,
									qtrue);
							}
							else
							{
								CG_AddSaberBlade(cent, saberEnt, 0, l, k, saberEnt->lerpOrigin, blade_angles, qtrue,
									qfalse);
							}

							k++;
						}
						if (ci->saber[l].numBlades > 2)
						{
							//add a single glow for the saber based on all the blade colors combined
							CG_DoSaberLight(&ci->saber[l], cent->currentState.clientNum, l);
						}

						l++;
					}
				}

				//Make the player's hand glow while guiding the saber
				VectorSet(t_ang, cent->turAngles[PITCH], cent->turAngles[YAW], cent->turAngles[ROLL]);

				trap->G2API_GetBoltMatrix(cent->ghoul2, 0, ci->bolt_rhand, &boltMatrix, t_ang, cent->lerpOrigin,
					cg.time,
					cgs.game_models, cent->modelScale);

				ef_org[0] = boltMatrix.matrix[0][3];
				ef_org[1] = boltMatrix.matrix[1][3];
				ef_org[2] = boltMatrix.matrix[2][3];

				wv = sin(cg.time * 0.003f) * 0.08f + 0.1f;

				VectorCopy(ef_org, fx_s_args.origin);
				VectorClear(fx_s_args.vel);
				VectorClear(fx_s_args.accel);
				fx_s_args.scale = 8.0f;
				fx_s_args.dscale = 8.0f;
				fx_s_args.sAlpha = wv;
				fx_s_args.eAlpha = wv;
				fx_s_args.rotation = 0.0f;
				fx_s_args.bounce = 0.0f;
				fx_s_args.life = 1.0f;
				fx_s_args.shader = cgs.media.yellowDroppedSaberShader;
				fx_s_args.flags = 0x08000000;
				trap->FX_AddSprite(&fx_s_args);
			}
		}
		else
		{
			//saber is not in a throw.
			if (cent->currentState.saberHolstered == 2)
			{
				//all blades off
				BG_SI_SetDesiredLength(&ci->saber[0], 0, -1);
				BG_SI_SetDesiredLength(&ci->saber[1], 0, -1);
			}
			else
			{
				//racc - at least some of our blades are active.
				if (ci->saber[0].numBlades > 1 //staff
					&& cent->currentState.saberHolstered == 1) //extra blades off
				{
					//only first blade should be on
					BG_SI_SetDesiredLength(&ci->saber[0], 0, -1);
					BG_SI_SetDesiredLength(&ci->saber[0], -1, 0);
				}
				else
				{
					BG_SI_SetDesiredLength(&ci->saber[0], -1, -1);
				}
				if (ci->saber[1].model[0] //dual sabers (SJE: was the array itself = always true)
					&& cent->currentState.saberHolstered == 1) //second one off
				{
					if (cent->currentState.saberInFlight && !cent->currentState.saberEntityNum)
					{
						BG_SI_SetDesiredLength(&ci->saber[0], 0, -1);
						BG_SI_SetDesiredLength(&ci->saber[1], -1, -1);
					}
					else
					{
						BG_SI_SetDesiredLength(&ci->saber[1], 0, -1);
					}
				}
				else
				{
					BG_SI_SetDesiredLength(&ci->saber[1], -1, -1);
				}
			}
		}
		//Leaving right arm on, at least for now.
		if (cent->currentState.brokenLimbs & (1 << BROKENLIMB_LARM))
		{
			BG_SI_SetDesiredLength(&ci->saber[1], 0, -1);
		}
		draw_player_saber = qtrue;
	}
	else
	{
		//cent->saberLength = 0;
		BG_SI_SetDesiredLength(&ci->saber[0], 0, -1);
		BG_SI_SetDesiredLength(&ci->saber[1], 0, -1);

		BG_SI_SetLength(&ci->saber[0], 0);
		BG_SI_SetLength(&ci->saber[1], 0);
	}

#ifdef _RAG_BOLT_TESTING
	if (cent->currentState.eFlags & EF_RAG)
	{
		CG_TempTestFunction(cent, cent->turAngles);
	}
#endif

	if (cent->currentState.weapon == WP_SABER)
	{
		CG_SaberIgnitionStep(cent, &ci->saber[0]);
		CG_SaberIgnitionStep(cent, &ci->saber[1]);
	}

	if (draw_player_saber)
	{
		centity_t* saberEnt = NULL;
		int k = 0;
		int l = 0;

		if (!cent->currentState.saberEntityNum)
		{
			l = 1; //The "primary" saber is missing or in flight or something, so only try to draw in the second one
		}
		else if (!cent->currentState.saberInFlight)
		{
			saberEnt = &cg_entities[cent->currentState.saberEntityNum];

			if (!g2_has_weapon)
			{
				trap->G2API_CopySpecificGhoul2Model(CG_G2WeaponInstance(cent, WP_SABER), 0, cent->ghoul2, 1);

				if (saberEnt && saberEnt->ghoul2)
				{
					trap->G2API_CleanGhoul2Models(&saberEnt->ghoul2);
				}

				saberEnt->currentState.modelIndex = 0;
				saberEnt->ghoul2 = NULL;
				VectorClear(saberEnt->currentState.pos.trBase);
			}

			cent->bolt3 = 0;
			cent->bolt2 = 0;
		}
		else
		{
			l = 1; //The "primary" saber is missing or in flight or something, so only try to draw in the second one
		}

		while (l < MAX_SABERS)
		{
			k = 0;

			if (!ci->saber[l].model[0])
			{
				break;
			}
			if (l > 0 && cent->currentState.m_iVehicleNum)
			{
				break; // (2026-12-14) as SP: a rider has no second saber (CG_RiderSecondSaber)
			}

			if (cent->currentState.eFlags2 & EF2_HELD_BY_MONSTER)
			{
#if 0
				if (cent->currentState.hasLookTarget)//NOTE: lookTarget is an entity number, so this presumes that client 0 is NOT a Rancor...
				{
					centity_t* rancor = &cg_entities[cent->currentState.lookTarget];
					if (rancor && rancor->ghoul2)
					{
						BG_AttachToRancor(rancor->ghoul2, //ghoul2 info
							rancor->lerpAngles[YAW],
							rancor->lerpOrigin,
							cg.time,
							cgs.game_models,
							rancor->modelScale,
							(rancor->currentState.eFlags2 & EF2_GENERIC_NPC_FLAG),
							legs.origin,
							rootAngles,
							NULL);
					}
				}
#else
				vectoangles(legs.axis[0], root_angles);
#endif
			}

			while (k < ci->saber[l].numBlades)
			{
				if (cent->currentState.saberHolstered == 1 //extra blades should be off
					&& k > 0 //this is an extra blade
					&& ci->saber[l].blade[k].length <= 0) //it's completely off
				{
					//extra blades off
					//don't draw them
					CG_AddSaberBlade(cent, cent, 0, l, k, legs.origin, root_angles, qfalse, qtrue);
				}
				else if (ci->saber[1].model[0] //we have a second saber
					&& cent->currentState.saberHolstered == 1 //it should be off
					&& l > 0 //and this is the second one
					&& ci->saber[l].blade[k].length <= 0) //it's completely off
				{
					//second saber is turned off and this blade is done with turning off
					CG_AddSaberBlade(cent, cent, 0, l, k, legs.origin, root_angles, qfalse, qtrue);
				}
				else
				{
					CG_AddSaberBlade(cent, cent, 0, l, k, legs.origin, root_angles, qfalse, qfalse);
				}

				k++;
			}
			if (ci->saber[l].numBlades > 2)
			{
				//add a single glow for the saber based on all the blade colors combined
				CG_DoSaberLight(&ci->saber[l], cent->currentState.clientNum, l);
			}

			l++;
		}
	}

	if (cent->currentState.saberInFlight && !cent->currentState.saberEntityNum)
	{
		//reset the length if the saber is knocked away
		BG_SI_SetDesiredLength(&ci->saber[0], 0, -1);
		BG_SI_SetDesiredLength(&ci->saber[1], 0, -1);

		if (g2_has_weapon && cent->ghoul2weapon == CG_G2WeaponInstance(cent, WP_SABER))
		{
			//and remember to kill the bolton model in case we didn't get a thrown saber update first
			trap->G2API_RemoveGhoul2Model(&cent->ghoul2, 1);
			g2_has_weapon = qfalse;
		}
		cent->bolt3 = 0;
		cent->bolt2 = 0;
	}

	if (cent->currentState.eFlags & EF_DEAD)
	{
		if (cent->ghoul2 && cent->currentState.saberInFlight && g2_has_weapon)
		{
			//special case, kill the saber on a freshly dead player if another source says to.
			trap->G2API_RemoveGhoul2Model(&cent->ghoul2, 1);
			g2_has_weapon = qfalse;
		}
	}

	if (iwantout)
	{
		return;
		//goto endOfCall;
	}

	if (cg.snap && cg.snap->ps.fd.forcePowersActive & 1 << FP_SEE && cg.snap->ps.clientNum != cent->currentState.number)
	{
		legs.shaderRGBA[0] = 255;
		legs.shaderRGBA[1] = 255;
		legs.shaderRGBA[2] = 0;
		legs.renderfx |= RF_MORELIGHT;
	}

	if (cent->currentState.eFlags & EF_DISINTEGRATION)
	{
		if (!cent->dustTrailTime)
		{
			cent->dustTrailTime = cg.time;
			cent->miscTime = legs.frame;
		}

		if (cg.time - cent->dustTrailTime > 1500)
		{
			//avoid rendering the entity after disintegration has finished anyway
			//goto endOfCall;
			return;
		}

		trap->G2API_SetBoneAnim(legs.ghoul2, 0, "model_root", cent->miscTime, cent->miscTime, BONE_ANIM_OVERRIDE_FREEZE,
			1.0f, cg.time, cent->miscTime, -1);

		if (!cent->noLumbar)
		{
			trap->G2API_SetBoneAnim(legs.ghoul2, 0, "lower_lumbar", cent->miscTime, cent->miscTime,
				BONE_ANIM_OVERRIDE_FREEZE, 1.0f, cg.time, cent->miscTime, -1);

			if (BG_AnimSetIsHumanoidLike(cent->localAnimIndex))
			{
				trap->G2API_SetBoneAnim(legs.ghoul2, 0, "Motion", cent->miscTime, cent->miscTime,
					BONE_ANIM_OVERRIDE_FREEZE, 1.0f, cg.time, cent->miscTime, -1);
			}
		}

		CG_Disintegration(cent, &legs);

		//goto endOfCall;
		return;
	}
	cent->dustTrailTime = 0;
	cent->miscTime = 0;

	if (cent->currentState.powerups & 1 << PW_CLOAKED)
	{
		if (!cent->cloaked)
		{
			cent->cloaked = qtrue;
			cent->uncloaking = cg.time + 2000;
		}
	}
	else if (cent->cloaked)
	{
		cent->cloaked = qfalse;
		cent->uncloaking = cg.time + 2000;
	}

	if (cent->uncloaking > cg.time)
	{
		//in the middle of cloaking
		if (cg.snap->ps.fd.forcePowersActive & 1 << FP_SEE
			&& cg.snap->ps.clientNum != cent->currentState.number)
		{
			//just draw him
			trap->R_AddRefEntityToScene(&legs);
		}
		else
		{
			float perc = (float)(cent->uncloaking - cg.time) / 2000.0f;
			if (cent->currentState.powerups & 1 << PW_CLOAKED)
			{
				//actually cloaking, so reverse it
				perc = 1.0f - perc;
			}

			if (perc >= 0.0f && perc <= 1.0f)
			{
				legs.renderfx &= ~RF_FORCE_ENT_ALPHA;
				legs.renderfx |= RF_RGB_TINT;
				legs.shaderRGBA[0] = legs.shaderRGBA[1] = legs.shaderRGBA[2] = 255.0f * perc;
				legs.shaderRGBA[3] = 0;
				legs.customShader = cgs.media.cloakedShader;
				trap->R_AddRefEntityToScene(&legs);

				legs.shaderRGBA[0] = legs.shaderRGBA[1] = legs.shaderRGBA[2] = 255;
				legs.shaderRGBA[3] = 255 * (1.0f - perc); // let model alpha in
				legs.customShader = 0; // use regular skin
				legs.renderfx &= ~RF_RGB_TINT;
				legs.renderfx |= RF_FORCE_ENT_ALPHA;
				trap->R_AddRefEntityToScene(&legs);
			}
		}
	}
	else if (cent->currentState.powerups & 1 << PW_CLOAKED)
	{
		//fully cloaked
		if (cg.snap->ps.fd.forcePowersActive & 1 << FP_SEE
			&& cg.snap->ps.clientNum != cent->currentState.number)
		{
			//just draw him
			trap->R_AddRefEntityToScene(&legs);
		}
		else
		{
			if (cg.renderingThirdPerson || cent->currentState.number != cg.predictedPlayerState.clientNum)
			{
				if (cg_shadows.integer != 2 && cgs.glconfig.stencilBits >= 4 && cg_renderToTextureFX.integer)
				{
					trap->R_SetRefractionProperties(1.0f, 0.0f, qfalse, qfalse);
					//don't need to do this every frame.. but..
					legs.customShader = 2; //crazy "refractive" shader
					trap->R_AddRefEntityToScene(&legs);
					legs.customShader = 0;
				}
				else
				{
					//stencil buffer's in use, sorry
					legs.renderfx = 0; //&= ~(RF_RGB_TINT|RF_ALPHA_FADE);
					legs.shaderRGBA[0] = legs.shaderRGBA[1] = legs.shaderRGBA[2] = legs.shaderRGBA[3] = 255;
					legs.customShader = cgs.media.cloakedShader;
					trap->R_AddRefEntityToScene(&legs);
					legs.customShader = 0;
				}
			}
		}
	}

	if (!(cent->currentState.powerups & 1 << PW_CLOAKED))
	{
		//don't add the normal model if cloaked
		CG_CheckThirdPersonAlpha(cent, &legs);
		trap->R_AddRefEntityToScene(&legs);
	}

	//cent->frame_minus2 = cent->frame_minus1;
	VectorCopy(cent->frame_minus1, cent->frame_minus2);

	if (cent->frame_minus1_refreshed)
	{
		cent->frame_minus2_refreshed = 1;
	}

	//cent->frame_minus1 = legs;
	VectorCopy(legs.origin, cent->frame_minus1);

	cent->frame_minus1_refreshed = 1;

	if (!cent->frame_hold_refreshed && cent->currentState.powerups & 1 << PW_SPEEDBURST)
	{
		cent->frame_hold_time = cg.time + 254;
	}

	if (cent->frame_hold_time >= cg.time)
	{
		refEntity_t reframe_hold = { 0 };

		if (!cent->frame_hold_refreshed)
		{
			//We're taking the ghoul2 instance from the original refent and duplicating it onto our refent alias so that we can then freeze the frame and fade it for the effect
			if (cent->frame_hold && trap->G2_HaveWeGhoul2Models(cent->frame_hold) &&
				cent->frame_hold != cent->ghoul2)
			{
				trap->G2API_CleanGhoul2Models(&cent->frame_hold);
			}
			reframe_hold = legs;
			cent->frame_hold_refreshed = 1;
			reframe_hold.ghoul2 = NULL;

			trap->G2API_DuplicateGhoul2Instance(cent->ghoul2, &cent->frame_hold);

			//Set the animation to the current frame and freeze on end
			//trap->G2API_SetBoneAnim(cent->frame_hold.ghoul2, 0, "model_root", cent->frame_hold.frame, cent->frame_hold.frame, BONE_ANIM_OVERRIDE_FREEZE, 1.0f, cg.time, cent->frame_hold.frame, -1);
			trap->G2API_SetBoneAnim(cent->frame_hold, 0, "model_root", legs.frame, legs.frame, 0, 1.0f, cg.time,
				legs.frame, -1);
		}
		else
		{
			reframe_hold = legs;
			reframe_hold.ghoul2 = cent->frame_hold;
		}

		reframe_hold.renderfx |= RF_FORCE_ENT_ALPHA;
		reframe_hold.shaderRGBA[3] = cent->frame_hold_time - cg.time;
		if (reframe_hold.shaderRGBA[3] > 254)
		{
			reframe_hold.shaderRGBA[3] = 254;
		}
		if (reframe_hold.shaderRGBA[3] < 1)
		{
			reframe_hold.shaderRGBA[3] = 1;
		}

		reframe_hold.ghoul2 = cent->frame_hold;
		trap->R_AddRefEntityToScene(&reframe_hold);
	}
	else
	{
		cent->frame_hold_refreshed = 0;
	}

	if (cent->currentState.powerups & (1 << PW_SPHERESHIELDED))
	{
		if (!cent->sphereshielded)
		{
			cent->sphereshielded = qtrue;
			cent->unsphereshielding = cg.time + 2000;
		}
	}
	else if (cent->sphereshielded)
	{
		cent->sphereshielded = qfalse;
		cent->unsphereshielding = cg.time + 2000;
	}

	if (cent->unsphereshielding > cg.time)
	{//in the middle of cloaking
		float perc2 = (float)(cent->unsphereshielding - cg.time) / 2000.0f;
		if ((cent->currentState.powerups & (1 << PW_SPHERESHIELDED)))
		{//actually cloaking, so reverse it
			perc2 = 1.0f - perc2;
		}

		if (perc2 >= 0.0f && perc2 <= 1.0f)
		{
			CG_DrawPlayerSphere(cent, cent->lerpOrigin, 1.25f, cgs.media.ysaliblueShader);
		}
	}
	else if ((cent->currentState.powerups & (1 << PW_SPHERESHIELDED)))
	{//fully cloaked
		if (cg.renderingThirdPerson || cent->currentState.number != cg.predictedPlayerState.clientNum)
		{
			CG_DrawPlayerSphere(cent, cent->lerpOrigin, 1.25f, cgs.media.ysaliblueShader);
		}
	}

	//
	// add the gun / barrel / flash
	//
	if (cent->currentState.weapon != WP_EMPLACED_GUN)
	{
		if ((cent->currentState.eFlags & EF3_DUAL_WEAPONS) &&
			cent->currentState.weapon == WP_BRYAR_PISTOL)
		{
			// Right-hand world weapon (Ghoul2 index 1)
			cg_add_player_weaponduals(
				&legs,
				NULL,
				cent,
				root_angles,
				qtrue,      // third_person
				qfalse      // right-hand
			);

			// Left-hand world weapon (Ghoul2 index 2)
			cg_add_player_weaponduals(
				&legs,
				NULL,
				cent,
				root_angles,
				qtrue,      // third_person
				qtrue       // left-hand
			);
		}
		else
		{
			CG_AddPlayerWeapon(&legs, NULL, cent, root_angles, qtrue);
		}
	}
	// add powerups floating behind the player
	CG_PlayerPowerups(cent);

	if (cent->currentState.forcePowersActive & 1 << FP_RAGE &&
		(cg.renderingThirdPerson || cent->currentState.number != cg.snap->ps.clientNum
			|| cg_trueguns.integer || cg.predictedPlayerState.weapon == WP_SABER
			|| cg.predictedPlayerState.weapon == WP_MELEE))
	{
		legs.renderfx &= ~RF_FORCE_ENT_ALPHA;
		legs.renderfx &= ~RF_MINLIGHT;

		legs.renderfx |= RF_RGB_TINT;
		legs.shaderRGBA[0] = 255;
		legs.shaderRGBA[1] = legs.shaderRGBA[2] = 0;
		legs.shaderRGBA[3] = 255;

		if (rand() & 1)
		{
			legs.customShader = cgs.media.electricBodyShader;
		}
		else
		{
			legs.customShader = cgs.media.electricBody2Shader;
		}

		trap->R_AddRefEntityToScene(&legs);
	}

	if (g_allowattackordermarker.integer && cg_allyMarkTime[cent->currentState.number] > cg.time
		&& cg_allyMarkTime[cent->currentState.number] - cg.time <= 10000
		&& (cg.renderingThirdPerson || cent->currentState.number != cg.snap->ps.clientNum || cg_trueguns.integer))
	{
		refEntity_t shell = legs;

		shell.renderfx &= ~(RF_FORCE_ENT_ALPHA | RF_MINLIGHT | RF_ALPHA_FADE);
		shell.renderfx |= RF_RGB_TINT;
		shell.customShader = cgs.media.playerShieldDamage;
		shell.shaderRGBA[0] = 255;
		shell.shaderRGBA[1] = 20;
		shell.shaderRGBA[2] = 255;
		shell.shaderRGBA[3] = 0;
		trap->R_AddRefEntityToScene(&shell);
		trap->R_AddLightToScene(cent->lerpOrigin, 60 + (rand() & 20), 1, 0.2f, 0.2f);
	}

	// frozen (Force Stasis, mind trick 3, the cryoban grenade: FLAG_FROZEN, sent in userInt3): SJE SP's stasis look, a tinted
	// shield shell over the body - orange on a saber user (SJE SP's stasisJediTime)
	// status looks (2026-11-16, DH; the Jedi Knight Galaxies body overlays, g_weapon.c G_SetStatusLook): ice (cryoban grenade /
	// cloud) or carbonite (a hitfreeze gun) instead of the stasis shell below, the blue stun glow (stun grenades)
	if (cent->currentState.userInt3 & (1 << FLAG_ICELOOK | 1 << FLAG_CARBONITE | 1 << FLAG_STUNLOOK)
		&& (cg.renderingThirdPerson || cent->currentState.number != cg.snap->ps.clientNum || cg_trueguns.integer))
	{
		refEntity_t shell = legs;

		shell.renderfx &= ~(RF_FORCE_ENT_ALPHA | RF_MINLIGHT | RF_RGB_TINT);
		shell.shaderRGBA[0] = shell.shaderRGBA[1] = shell.shaderRGBA[2] = shell.shaderRGBA[3] = 255;
		shell.customShader = cent->currentState.userInt3 & 1 << FLAG_ICELOOK ? cgs.media.overlayIceShader
			: cent->currentState.userInt3 & 1 << FLAG_CARBONITE ? cgs.media.overlayCarboniteShader : cgs.media.overlayStunShader;
		if (shell.customShader)
		{
			trap->R_AddRefEntityToScene(&shell);
		}
	}

	if (cent->currentState.userInt3 & 1 << FLAG_FROZEN && !(cent->currentState.userInt3 & (1 << FLAG_ICELOOK | 1 << FLAG_CARBONITE))
		&& (cg.renderingThirdPerson || cent->currentState.number != cg.snap->ps.clientNum || cg_trueguns.integer))
	{
		refEntity_t shell = legs;

		shell.renderfx &= ~(RF_FORCE_ENT_ALPHA | RF_MINLIGHT | RF_RGB_TINT);
		if (cent->currentState.userInt3 & 1 << FLAG_DARKSTASIS)
		{
			// Dark Stasis: red
			shell.shaderRGBA[0] = 255;
			shell.shaderRGBA[1] = 20;
			shell.shaderRGBA[2] = 10;
			shell.shaderRGBA[3] = 254;
		}
		else if (cent->currentState.weapon == WP_SABER)
		{
			shell.shaderRGBA[0] = 255;
			shell.shaderRGBA[1] = 100;
			shell.shaderRGBA[2] = 10;
			shell.shaderRGBA[3] = 10;
		}
		else
		{
			shell.shaderRGBA[0] = 10;
			shell.shaderRGBA[1] = 100;
			shell.shaderRGBA[2] = 100;
			shell.shaderRGBA[3] = 254;
		}
		shell.customShader = cgs.media.playerShieldDamage;
		trap->R_AddRefEntityToScene(&shell);
	}

	if (cent->currentState.number != cg.snap->ps.clientNum)
	{
		if (g_SaberInnonblockableAttackWarning.integer == 1)
		{
			if (PM_SaberInnonblockableAttack(cent->currentState.torsoAnim) && !(cent->currentState.powerups & 1 << PW_CLOAKED))
			{
				legs.renderfx |= RF_RGB_TINT;
				legs.shaderRGBA[0] = 255;
				legs.shaderRGBA[1] = legs.shaderRGBA[2] = 0;
				legs.shaderRGBA[3] = 255;

				trap->R_AddRefEntityToScene(&legs);
			}
		}
	}

	if (cent->currentState.number == cg.snap->ps.clientNum)
	{
		if (g_IsSaberDoingAttackDamage.integer == 1)
		{
			qboolean doTint = qfalse;
			qboolean tintBlue = qfalse;
			qboolean tintRed = qfalse;
			qboolean tintGreen = qfalse;

			// 1. Transitional damage window → BLUE
			if (PM_SaberInTransitionDamageMove(&cg.snap->ps) == qtrue)
			{
				doTint = qtrue;
				tintGreen = qtrue;
			}
			else
			{
				// 2. Non‑idle damage moves
				if (PM_SaberInNonIdleDamageMove(&cg.snap->ps, 0) == qtrue)
				{
					// 2a. Partial damage window → BLUE
					if (BG_SaberInPartialDamageMove(&cg.snap->ps, 0) == qtrue)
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
				legs.renderfx |= RF_RGB_TINT;

				if (tintGreen == qtrue)
				{
					// GREEN tint
					legs.shaderRGBA[0] = 0;     // R
					legs.shaderRGBA[1] = 255;   // G
					legs.shaderRGBA[2] = 0;     // B
					legs.shaderRGBA[3] = 255;   // A
				}
				else if (tintBlue == qtrue)
				{// BLUE tint (partial damage)
					legs.shaderRGBA[0] = 0;
					legs.shaderRGBA[1] = 0;
					legs.shaderRGBA[2] = 255;
					legs.shaderRGBA[3] = 255;
				}
				else if (tintRed == qtrue)
				{// RED tint (full damage)
					legs.shaderRGBA[0] = 255;
					legs.shaderRGBA[1] = 0;
					legs.shaderRGBA[2] = 0;
					legs.shaderRGBA[3] = 255;
				}

				trap->R_AddRefEntityToScene(&legs);
			}
		}
	}

	if (!cg.snap->ps.duelInProgress && cent->currentState.bolt1 && !(cent->currentState.eFlags & EF_DEAD) && cent->
		currentState.number != cg.snap->ps.clientNum && (!cg.snap->ps.duelInProgress || cg.snap->ps.duelIndex != cent->
			currentState.number))
	{
		legs.shaderRGBA[0] = 50;
		legs.shaderRGBA[1] = 50;
		legs.shaderRGBA[2] = 255;

		legs.renderfx &= ~RF_RGB_TINT;
		legs.renderfx &= ~RF_FORCE_ENT_ALPHA;
		legs.customShader = cgs.media.forceSightBubble;

		trap->R_AddRefEntityToScene(&legs);
	}

	if (CG_VehicleShouldDrawShields(cent) //vehicle
		|| check_droid_shields && CG_VehicleShouldDrawShields(&cg_entities[cent->currentState.m_iVehicleNum]))
		//droid in vehicle
	{
		//Vehicles have form-fitting shields
		Vehicle_t* p_veh = cent->m_pVehicle;
		if (check_droid_shields)
		{
			p_veh = cg_entities[cent->currentState.m_iVehicleNum].m_pVehicle;
		}
		legs.shaderRGBA[0] = 255;
		legs.shaderRGBA[1] = 255;
		legs.shaderRGBA[2] = 255;
		legs.shaderRGBA[3] = 10.0f + sin(cg.time / 4.0f) * 128.0f;
		//112.0 * ((cent->damageTime - cg.time) / MIN_SHIELD_TIME) + Q_flrand(0.0f, 1.0f)*16;

		legs.renderfx &= ~RF_RGB_TINT;
		legs.renderfx &= ~RF_FORCE_ENT_ALPHA;

		if (p_veh
			&& p_veh->m_pVehicleInfo
			&& p_veh->m_pVehicleInfo->shieldShaderHandle)
		{
			//use the vehicle-specific shader
			legs.customShader = p_veh->m_pVehicleInfo->shieldShaderHandle;
		}
		else
		{
			legs.customShader = cgs.media.playerShieldDamage;
		}

		trap->R_AddRefEntityToScene(&legs);
	}

	if (cent->currentState.forcePowersActive & 1 << FP_PROJECTION)
	{
		// Force Projection: the caster glows white while he can't be hurt (MD 9 SP's projection shell)
		refEntity_t shell = legs;

		shell.shaderRGBA[0] = shell.shaderRGBA[1] = shell.shaderRGBA[2] = 255;
		shell.shaderRGBA[3] = 254;
		shell.renderfx &= ~RF_RGB_TINT;
		shell.customShader = cgs.media.forceShell;
		trap->R_AddRefEntityToScene(&shell);
	}

	//For now, these two are using the old shield shader. This is just so that you
	//can tell it apart from the JM/duel shaders, but it's still very obvious.
	if (cent->currentState.forcePowersActive & 1 << FP_PROTECT
		&& cent->currentState.forcePowersActive & 1 << FP_ABSORB)
	{
		//using both at once, save ourselves some rendering
		//protect+absorb is represented by cyan..

		if (cg.snap->ps.fd.forcePowerLevel[FP_PROTECT] > FORCE_LEVEL_1
			|| cg.snap->ps.fd.forcePowerLevel[FP_ABSORB] > FORCE_LEVEL_1)
		{
			legs.shaderRGBA[0] = 0;
			legs.shaderRGBA[1] = 255;
			legs.shaderRGBA[2] = 255;
			legs.shaderRGBA[3] = 254;
		}
		else
		{
			legs.shaderRGBA[0] = 0;
			legs.shaderRGBA[1] = 0;
			legs.shaderRGBA[2] = 255;
			legs.shaderRGBA[3] = 254;
		}

		legs.renderfx &= ~RF_RGB_TINT;

		if (cg.snap->ps.fd.forcePowerLevel[FP_PROTECT] > FORCE_LEVEL_1
			|| cg.snap->ps.fd.forcePowerLevel[FP_ABSORB] > FORCE_LEVEL_1)
		{
			legs.customShader = cgs.media.forceShell;
		}
		else
		{
			legs.customShader = cgs.media.playerShieldDamage;
		}
		trap->R_AddRefEntityToScene(&legs);
	}
	else if (cent->currentState.forcePowersActive & 1 << FP_PROTECT)
	{
		//protect is represented by green..
		if (cg.snap->ps.fd.forcePowerLevel[FP_PROTECT] > FORCE_LEVEL_2) // if i have fp 3 i get this color
		{
			legs.shaderRGBA[0] = 120;
			legs.shaderRGBA[1] = 190;
			legs.shaderRGBA[2] = 0;
			legs.shaderRGBA[3] = 254;
		}
		else //if i have less than FP 3 i get this color
		{
			legs.shaderRGBA[0] = 80;
			legs.shaderRGBA[1] = 75;
			legs.shaderRGBA[2] = 140;
			legs.shaderRGBA[3] = 254;
		}

		legs.renderfx &= ~RF_RGB_TINT;

		if (cg.snap->ps.fd.forcePowerLevel[FP_PROTECT] > FORCE_LEVEL_1)
		{
			legs.customShader = cgs.media.forceShell;
		}
		else
		{
			legs.customShader = cgs.media.playerShieldDamage;
		}

		trap->R_AddRefEntityToScene(&legs);
	}
	else if (cent->currentState.forcePowersActive & 1 << FP_ABSORB)
	{
		//aborb is represented by blue..
		if (cg.snap->ps.fd.forcePowerLevel[FP_ABSORB] > FORCE_LEVEL_2) // if i have fp 3 i get this color
		{
			legs.shaderRGBA[0] = 90;
			legs.shaderRGBA[1] = 30;
			legs.shaderRGBA[2] = 185;
			legs.shaderRGBA[3] = 254;
		}
		else //if i have less than FP 3 i get this color
		{
			legs.shaderRGBA[0] = 255;
			legs.shaderRGBA[1] = 115;
			legs.shaderRGBA[2] = 0;
			legs.shaderRGBA[3] = 254;
		}

		legs.renderfx &= ~RF_RGB_TINT;

		if (cg.snap->ps.fd.forcePowerLevel[FP_ABSORB] > FORCE_LEVEL_1)
		{
			legs.customShader = cgs.media.forceShell;
		}
		else
		{
			legs.customShader = cgs.media.playerShieldDamage;
		}

		trap->R_AddRefEntityToScene(&legs);
	}

	// Render the shield effect if they've been hit recently
	if (cent->shieldHitTime > cg.time)
	{
		float t = (cent->shieldHitTime - cg.time) / 250.0f;
		legs.shaderRGBA[0] = legs.shaderRGBA[1] = legs.shaderRGBA[2] = t * 255.0f;
		legs.shaderRGBA[3] = 255.0f;

		legs.renderfx &= ~RF_RGB_TINT;
		legs.renderfx &= ~RF_FORCE_ENT_ALPHA;
		legs.customShader = cgs.media.playerShieldDamage;
		trap->R_AddRefEntityToScene(&legs); //draw the shell
	}

	// ...or have started recharging their shield
	if (cent->shieldRechargeTime > cg.time)
	{
		float t = 1.0f - (cent->shieldRechargeTime - cg.time) / 1000.0f;
		legs.shaderRGBA[0] = legs.shaderRGBA[1] = legs.shaderRGBA[2] = t * 255.0f;
		legs.shaderRGBA[3] = 255.0f;

		legs.renderfx &= ~RF_RGB_TINT;
		legs.renderfx &= ~RF_FORCE_ENT_ALPHA;
		legs.customShader = cgs.media.playerShieldDamage;
		trap->R_AddRefEntityToScene(&legs); //draw the shell
	}

	if (cent->currentState.isJediMaster && cg.snap->ps.clientNum != cent->currentState.number)
	{
		legs.shaderRGBA[0] = 100;
		legs.shaderRGBA[1] = 100;
		legs.shaderRGBA[2] = 255;

		legs.renderfx &= ~RF_RGB_TINT;
		legs.renderfx &= ~RF_FORCE_ENT_ALPHA;
		legs.renderfx |= RF_NODEPTH;
		legs.customShader = cgs.media.forceShell;

		trap->R_AddRefEntityToScene(&legs);

		legs.renderfx &= ~RF_NODEPTH;
	}

	if (cg.snap->ps.fd.forcePowersActive & 1 << FP_SEE && cg.snap->ps.clientNum != cent->currentState.number &&
		cg_auraShell.integer)
	{
		if (cent->currentState.NPC_class == CLASS_IMPERIAL && cent->currentState.generic1 == 100)
		{
			legs.shaderRGBA[0] = 255;
			legs.shaderRGBA[1] = 255;
			legs.shaderRGBA[2] = 0;
		}
		else if (cgs.gametype == GT_SIEGE)
		{
			// A team game
			if (ci->team == TEAM_SPECTATOR || ci->team == TEAM_FREE)
			{
				//yellow
				legs.shaderRGBA[0] = 255;
				legs.shaderRGBA[1] = 255;
				legs.shaderRGBA[2] = 0;
			}
			else if (ci->team != cgs.clientinfo[cg.snap->ps.clientNum].team)
			{
				//red
				legs.shaderRGBA[0] = 255;
				legs.shaderRGBA[1] = 50;
				legs.shaderRGBA[2] = 50;
			}
			else
			{
				//green
				legs.shaderRGBA[0] = 50;
				legs.shaderRGBA[1] = 255;
				legs.shaderRGBA[2] = 50;
			}
		}
		else if (cgs.gametype >= GT_TEAM)
		{
			// A team game
			switch (ci->team)
			{
			case TEAM_RED:
				legs.shaderRGBA[0] = 255;
				legs.shaderRGBA[1] = 50;
				legs.shaderRGBA[2] = 50;
				break;
			case TEAM_BLUE:
				legs.shaderRGBA[0] = 75;
				legs.shaderRGBA[1] = 75;
				legs.shaderRGBA[2] = 255;
				break;
			default:;
			}
		}
		else if (cgs.gametype == GT_FFA)
		{
			// Not a team game
			if (cent->currentState.botclass == BCLASS_DESANN
				|| cent->currentState.botclass == BCLASS_UNSTABLESABER
				|| cent->currentState.botclass == BCLASS_SHADOWTROOPER
				|| cent->currentState.botclass == BCLASS_TAVION
				|| cent->currentState.botclass == BCLASS_ALORA
				|| cent->currentState.botclass == BCLASS_REBORN)
			{
				legs.shaderRGBA[0] = 255;
				legs.shaderRGBA[1] = 120;
				legs.shaderRGBA[2] = 255;
			}
			else if (cent->currentState.botclass == BCLASS_SBD
				|| cent->currentState.botclass == BCLASS_ASSASSIN_DROID
				|| cent->currentState.botclass == BCLASS_BATTLEDROID
				|| cent->currentState.botclass == BCLASS_DROIDEKA
				|| cent->currentState.botclass == BCLASS_SABER_DROID)
			{
				legs.shaderRGBA[0] = 100;
				legs.shaderRGBA[1] = 90;
				legs.shaderRGBA[2] = 160;
			}
			else if (cent->currentState.botclass == BCLASS_JEDI
				|| cent->currentState.botclass == BCLASS_JEDITRAINER
				|| cent->currentState.botclass == BCLASS_JEDIMASTER
				|| cent->currentState.botclass == BCLASS_LUKE
				|| cent->currentState.botclass == BCLASS_KYLE
				|| cent->currentState.botclass == BCLASS_RAY) // MD->SJE parity (2026-10-13): MD's Rey class, as MD
			{
				legs.shaderRGBA[0] = 0;
				legs.shaderRGBA[1] = 120;
				legs.shaderRGBA[2] = 0;
			}
			else if (cent->currentState.botclass == BCLASS_R2D2
				|| cent->currentState.botclass == BCLASS_R5D2
				|| cent->currentState.botclass == BCLASS_PROTOCOL)
			{
				legs.shaderRGBA[0] = 255;
				legs.shaderRGBA[1] = 255;
				legs.shaderRGBA[2] = 230;
			}
			else if (cent->currentState.botclass == BCLASS_JAN)
			{
				legs.shaderRGBA[0] = 125;
				legs.shaderRGBA[1] = 255;
				legs.shaderRGBA[2] = 230;
			}
			else if (cent->currentState.botclass == BCLASS_BOBAFETT
				|| cent->currentState.botclass == BCLASS_ROCKETTROOPER
				|| cent->currentState.botclass == BCLASS_MANDOLORIAN
				|| cent->currentState.botclass == BCLASS_MANDOLORIAN1
				|| cent->currentState.botclass == BCLASS_MANDOLORIAN2)
			{
				legs.shaderRGBA[0] = 85;
				legs.shaderRGBA[1] = 155;
				legs.shaderRGBA[2] = 210;
			}
			else
			{
				legs.shaderRGBA[0] = 80;
				legs.shaderRGBA[1] = 80;
				legs.shaderRGBA[2] = 200;
			}
		}
		else
		{
			// Not a team game
			if (cg.snap->ps.zoomMode == 2)
			{
				// binoculars see orange
				legs.shaderRGBA[0] = 255;
				legs.shaderRGBA[1] = 128;
				legs.shaderRGBA[2] = 0;
			}
			else
			{
				if (cent->currentState.botclass == BCLASS_DESANN
					|| cent->currentState.botclass == BCLASS_UNSTABLESABER
					|| cent->currentState.botclass == BCLASS_SHADOWTROOPER
					|| cent->currentState.botclass == BCLASS_TAVION
					|| cent->currentState.botclass == BCLASS_ALORA
					|| cent->currentState.botclass == BCLASS_REBORN)
				{
					legs.shaderRGBA[0] = 255;
					legs.shaderRGBA[1] = 120;
					legs.shaderRGBA[2] = 255;
				}
				else if (cent->currentState.botclass == BCLASS_SBD
					|| cent->currentState.botclass == BCLASS_ASSASSIN_DROID
					|| cent->currentState.botclass == BCLASS_BATTLEDROID
					|| cent->currentState.botclass == BCLASS_DROIDEKA
					|| cent->currentState.botclass == BCLASS_SABER_DROID)
				{
					legs.shaderRGBA[0] = 100;
					legs.shaderRGBA[1] = 90;
					legs.shaderRGBA[2] = 160;
				}
				else if (cent->currentState.botclass == BCLASS_JEDI
					|| cent->currentState.botclass == BCLASS_JEDITRAINER
					|| cent->currentState.botclass == BCLASS_JEDIMASTER
					|| cent->currentState.botclass == BCLASS_LUKE
					|| cent->currentState.botclass == BCLASS_KYLE
					|| cent->currentState.botclass == BCLASS_RAY)
				{
					legs.shaderRGBA[0] = 0;
					legs.shaderRGBA[1] = 120;
					legs.shaderRGBA[2] = 0;
				}
				else if (cent->currentState.botclass == BCLASS_R2D2
					|| cent->currentState.botclass == BCLASS_R5D2
					|| cent->currentState.botclass == BCLASS_PROTOCOL)
				{
					legs.shaderRGBA[0] = 255;
					legs.shaderRGBA[1] = 255;
					legs.shaderRGBA[2] = 230;
				}
				else if (cent->currentState.botclass == BCLASS_JAN)
				{
					legs.shaderRGBA[0] = 125;
					legs.shaderRGBA[1] = 255;
					legs.shaderRGBA[2] = 230;
				}
				else if (cent->currentState.botclass == BCLASS_BOBAFETT
					|| cent->currentState.botclass == BCLASS_ROCKETTROOPER
					|| cent->currentState.botclass == BCLASS_MANDOLORIAN
					|| cent->currentState.botclass == BCLASS_MANDOLORIAN1
					|| cent->currentState.botclass == BCLASS_MANDOLORIAN2)
				{
					legs.shaderRGBA[0] = 85;
					legs.shaderRGBA[1] = 155;
					legs.shaderRGBA[2] = 210;
				}
				else
				{
					legs.shaderRGBA[0] = 80;
					legs.shaderRGBA[1] = 80;
					legs.shaderRGBA[2] = 200;
				}
			}
		}

		legs.renderfx |= RF_MINLIGHT | RF_NODEPTH;

		if (cg.snap->ps.fd.forcePowerLevel[FP_SEE] < FORCE_LEVEL_2)
		{
			//only level 2+ can see players through walls
			legs.renderfx &= ~RF_NODEPTH;
		}

		if (cg.snap->ps.zoomMode == 2)
		{
			legs.renderfx |= RF_NODEPTH;
		}

		legs.renderfx &= ~RF_RGB_TINT;
		legs.renderfx &= ~RF_FORCE_ENT_ALPHA;
		legs.customShader = cgs.media.sightShell;

		trap->R_AddRefEntityToScene(&legs);
	}

	// Electricity
	//------------------------------------------------
	if (cent->currentState.emplacedOwner > cg.time)
	{
		int dif = cent->currentState.emplacedOwner - cg.time;
		vec3_t temp_angles = { 0 };

		if (dif > 0 && Q_flrand(0.0f, 1.0f) > 0.4f)
		{
			// fade out over the last 500 ms
			int brightness = 255;

			if (dif < 500)
			{
				brightness = floor((dif - 500.0f) / 500.0f * 255.0f);
			}

			legs.renderfx &= ~RF_FORCE_ENT_ALPHA;
			legs.renderfx &= ~RF_MINLIGHT;

			legs.renderfx |= RF_RGB_TINT;
			legs.shaderRGBA[0] = legs.shaderRGBA[1] = legs.shaderRGBA[2] = brightness;
			legs.shaderRGBA[3] = 255;

			if (rand() & 1)
			{
				legs.customShader = cgs.media.electricBodyShader;
			}
			else
			{
				legs.customShader = cgs.media.electricBody2Shader;
			}

			trap->R_AddRefEntityToScene(&legs);

			if (Q_flrand(0.0f, 1.0f) > 0.9f)
				trap->S_StartSound(NULL, cent->currentState.number, CHAN_AUTO, cgs.media.crackleSound);
		}

		VectorSet(temp_angles, 0, cent->lerpAngles[YAW], 0);
		if (CG_ContinuousFxReady(cent->currentState.number, CFX_SHOCKED))
		{
			CG_ForceElectrocution(cent, legs.origin, temp_angles, cgs.media.boltShader, qfalse);
		}
	}

#if 0
	endOfCall:

	if (cgBoneAnglePostSet.refreshSet)
	{
		trap->G2API_SetBoneAngles(cgBoneAnglePostSet.ghoul2, cgBoneAnglePostSet.modelIndex, cgBoneAnglePostSet.boneName,
			cgBoneAnglePostSet.angles, cgBoneAnglePostSet.flags, cgBoneAnglePostSet.up, cgBoneAnglePostSet.right,
			cgBoneAnglePostSet.forward, cgBoneAnglePostSet.modelList, cgBoneAnglePostSet.blendTime, cgBoneAnglePostSet.currentTime);

		cgBoneAnglePostSet.refreshSet = qfalse;
	}
#endif
}

//=====================================================================

/*
===============
CG_ResetPlayerEntity

A player just came into view or teleported, so reset all animation info
===============
*/
void CG_ResetPlayerEntity(centity_t* cent)
{
	clientInfo_t* ci = NULL;
	int i = 0;
	int j = 0;

	if (cent->currentState.eType == ET_NPC)
	{
		if (cent->currentState.NPC_class == CLASS_VEHICLE &&
			cent->m_pVehicle &&
			cent->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER &&
			cg.predictedPlayerState.m_iVehicleNum &&
			cent->currentState.number == cg.predictedPlayerState.m_iVehicleNum)
		{
			//holy hackery, batman!
			//I don't think this will break anything. But really, do I ever?
			return;
		}

		if (!cent->npcClient)
		{
			CG_CreateNPCClient(&cent->npcClient); //allocate memory for it

			if (!cent->npcClient)
			{
				assert(0);
				return;
			}

			memset(cent->npcClient, 0, sizeof(clientInfo_t));
			cent->npcClient->ghoul2Model = NULL;
			cg_npcSaberKnown[cent->currentState.number] = qfalse;
			cent->npcClient->gender = FindGender(CG_ConfigString(CS_MODELS + cent->currentState.modelIndex), cent);
		}

		ci = cent->npcClient;

		assert(ci);

		//just force these guys to be set again, it won't hurt anything if they're
		//already set.
		cent->npcLocalSurfOff = 0;
		cent->npcLocalSurfOn = 0;
		CG_UpdateNPCBoneAvailability(cent); // TaystJK fix: don't keep the previous NPC's bone flags
	}
	else
	{
		ci = &cgs.clientinfo[cent->currentState.clientNum];
	}

	while (i < MAX_SABERS)
	{
		j = 0;
		while (j < ci->saber[i].numBlades)
		{
			ci->saber[i].blade[j].trail.lastTime = -20000;
			j++;
		}
		i++;
	}

	ci->facial_blink = -1;
	ci->facial_frown = 0;
	ci->facial_aux = 0;
	ci->superSmoothTime = 0;

	//reset lerp origin smooth point
	VectorCopy(cent->lerpOrigin, cent->beamEnd);

	if (cent->currentState.eType != ET_NPC ||
		!(cent->currentState.eFlags & EF_DEAD))
	{
		CG_ClearLerpFrame(cent, ci, &cent->pe.legs, cent->currentState.legsAnim, qfalse);
		CG_ClearLerpFrame(cent, ci, &cent->pe.torso, cent->currentState.torsoAnim, qtrue);

		BG_EvaluateTrajectory(&cent->currentState.pos, cg.time, cent->lerpOrigin);
		BG_EvaluateTrajectory(&cent->currentState.apos, cg.time, cent->lerpAngles);

		VectorCopy(cent->lerpAngles, cent->rawAngles);

		memset(&cent->pe.legs, 0, sizeof cent->pe.legs);
		cent->pe.legs.yawAngle = cent->rawAngles[YAW];
		cent->pe.legs.yawing = qfalse;
		cent->pe.legs.pitchAngle = 0;
		cent->pe.legs.pitching = qfalse;

		memset(&cent->pe.torso, 0, sizeof cent->pe.torso);
		cent->pe.torso.yawAngle = cent->rawAngles[YAW];
		cent->pe.torso.yawing = qfalse;
		cent->pe.torso.pitchAngle = cent->rawAngles[PITCH];
		cent->pe.torso.pitching = qfalse;

		if (cent->currentState.eType == ET_NPC)
		{
			//just start them off at 0 pitch
			cent->pe.torso.pitchAngle = 0;
		}

		if (cent->ghoul2 == NULL && ci->ghoul2Model && trap->G2_HaveWeGhoul2Models(ci->ghoul2Model))
		{
			trap->G2API_DuplicateGhoul2Instance(ci->ghoul2Model, &cent->ghoul2);
			cent->weapon = 0;
			cent->ghoul2weapon = NULL;

			//Attach the instance to this entity num so we can make use of client-server
			//shared operations if possible.
			trap->G2API_AttachInstanceToEntNum(cent->ghoul2, cent->currentState.number, qfalse);

			if (trap->G2API_AddBolt(cent->ghoul2, 0, "face") == -1)
			{
				//check now to see if we have this bone for setting anims and such
				cent->noFace = qtrue;
			}

			cent->localAnimIndex = CG_G2SkelForModel(cent->ghoul2);
			cent->eventAnimIndex = CG_G2EvIndexForModel(cent->ghoul2, cent->localAnimIndex);
		}
	}

	//do this to prevent us from making a saber unholster sound the first time we enter the pvs
	if (cent->currentState.number != cg.predictedPlayerState.clientNum &&
		cent->currentState.weapon == WP_SABER &&
		cent->weapon != cent->currentState.weapon)
	{
		cent->weapon = cent->currentState.weapon;
		if (cent->ghoul2 && ci->ghoul2Model)
		{
			CG_CopyG2WeaponInstance(cent, cent->currentState.weapon, cent->ghoul2);
			cent->ghoul2weapon = CG_G2WeaponInstance(cent, cent->currentState.weapon);
		}
		if (!cent->currentState.saberHolstered)
		{
			//if not holstered set length and desired length for both blades to full right now.
			BG_SI_SetDesiredLength(&ci->saber[0], 0, -1);
			BG_SI_SetDesiredLength(&ci->saber[1], 0, -1);

			i = 0;
			while (i < MAX_SABERS)
			{
				j = 0;
				while (j < ci->saber[i].numBlades)
				{
					ci->saber[i].blade[j].length = ci->saber[i].blade[j].lengthMax;
					j++;
				}
				i++;
			}
		}
	}

	if (cg_debugPosition.integer)
	{
		trap->Print("%i ResetPlayerEntity yaw=%i\n", cent->currentState.number, cent->pe.torso.yawAngle);
	}
}