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

#ifdef SP_GAME
/*
=======================================================================

USER INTERFACE SABER LOADING & DISPLAY CODE

=======================================================================
*/

// leave this at the top of all UI_xxxx files for PCH reasons...
//
#include "server/exe_headers.h"
#endif
/*
=======================================================================

USER INTERFACE SABER LOADING & DISPLAY CODE

=======================================================================
*/

#include "ui/ui_local.h"
#include "ui/ui_shared.h"

#ifdef SP_GAME
#include "ghoul2/G2.h"

constexpr auto MAX_SABER_DATA_SIZE = 0x80000;
char SaberParms[MAX_SABER_DATA_SIZE];
qboolean ui_saber_parms_parsed = qfalse;

extern vmCvar_t ui_rgb_saber_red;
extern vmCvar_t ui_rgb_saber_green;
extern vmCvar_t ui_rgb_saber_blue;
extern vmCvar_t ui_rgb_saber2_red;
extern vmCvar_t ui_rgb_saber2_green;
extern vmCvar_t ui_rgb_saber2_blue;

extern vmCvar_t ui_SFXSabers;
extern vmCvar_t ui_SFXSabersGlowSize;
extern vmCvar_t ui_SFXSabersCoreSize;

extern vmCvar_t ui_SFXSabersGlowSizeBF2;
extern vmCvar_t ui_SFXSabersCoreSizeBF2;
extern vmCvar_t ui_SFXSabersGlowSizeSFX;
extern vmCvar_t ui_SFXSabersCoreSizeSFX;
extern vmCvar_t ui_SFXSabersGlowSizeEP1;
extern vmCvar_t ui_SFXSabersCoreSizeEP1;
extern vmCvar_t ui_SFXSabersGlowSizeEP2;
extern vmCvar_t ui_SFXSabersCoreSizeEP2;
extern vmCvar_t ui_SFXSabersGlowSizeEP3;
extern vmCvar_t ui_SFXSabersCoreSizeEP3;
extern vmCvar_t ui_SFXSabersGlowSizeOT;
extern vmCvar_t ui_SFXSabersCoreSizeOT;
extern vmCvar_t ui_SFXSabersGlowSizeTFA;
extern vmCvar_t ui_SFXSabersCoreSizeTFA;
extern vmCvar_t ui_SFXSabersGlowSizeCSM;
extern vmCvar_t ui_SFXSabersCoreSizeCSM;
#else
void WP_SaberLoadParms();
qboolean WP_SaberParseParm(const char* saber_name, const char* parmname, char* saberData);
saber_colors_t TranslateSaberColor(const char* name);
const char* SaberColorToString(saber_colors_t color);
saber_styles_t TranslateSaberStyle(const char* name);
saberType_t TranslateSaberType(const char* name);

qboolean	ui_saber_parms_parsed = qfalse;
#endif

static qhandle_t redSaberGlowShader;
static qhandle_t redSaberCoreShader;
static qhandle_t orangeSaberGlowShader;
static qhandle_t orangeSaberCoreShader;
static qhandle_t yellowSaberGlowShader;
static qhandle_t yellowSaberCoreShader;
static qhandle_t greenSaberGlowShader;
static qhandle_t greenSaberCoreShader;
static qhandle_t blueSaberGlowShader;
static qhandle_t blueSaberCoreShader;
static qhandle_t purpleSaberGlowShader;
static qhandle_t purpleSaberCoreShader;
#ifdef SP_GAME
static qhandle_t rgbSaberGlowShader;
static qhandle_t rgbSaberCoreShader;
#else
static qhandle_t rgbSaberCoreShader;
static qhandle_t rgbSaberGlowShader;
#endif
static qhandle_t rgbSaberCore2Shader;
static qhandle_t blackSaberGlowShader;
static qhandle_t blackSaberCoreShader;
#ifdef SP_GAME
static qhandle_t SaberBladeShader;
static qhandle_t blackSaberBladeShader;
#endif
static qhandle_t limeSaberGlowShader;
static qhandle_t limeSaberCoreShader;
static qhandle_t rgbTFASaberCoreShader;

//Episode I Sabers
static qhandle_t ep1SaberCoreShader;
static qhandle_t redEp1GlowShader;
static qhandle_t orangeEp1GlowShader;
static qhandle_t yellowEp1GlowShader;
static qhandle_t greenEp1GlowShader;
static qhandle_t blueEp1GlowShader;
static qhandle_t purpleEp1GlowShader;

//Episode II Sabers
static qhandle_t ep2SaberCoreShader;
static qhandle_t redEp2GlowShader;
static qhandle_t orangeEp2GlowShader;
static qhandle_t yellowEp2GlowShader;
static qhandle_t greenEp2GlowShader;
static qhandle_t blueEp2GlowShader;
static qhandle_t purpleEp2GlowShader;

//Episode III Sabers
static qhandle_t ep3SaberCoreShader;
static qhandle_t whiteIgniteFlare02;
static qhandle_t blackIgniteFlare02;
static qhandle_t redEp3GlowShader;
static qhandle_t orangeEp3GlowShader;
static qhandle_t yellowEp3GlowShader;
static qhandle_t greenEp3GlowShader;
static qhandle_t blueEp3GlowShader;
static qhandle_t purpleEp3GlowShader;

//Original Trilogy Sabers
static qhandle_t otSaberCoreShader;
static qhandle_t redOTGlowShader;
static qhandle_t orangeOTGlowShader;
static qhandle_t yellowOTGlowShader;
static qhandle_t greenOTGlowShader;
static qhandle_t blueOTGlowShader;
static qhandle_t purpleOTGlowShader;

static qhandle_t unstableRedSaberCoreShader;

#ifdef SP_GAME
extern vmCvar_t ui_com_rend2;
extern vmCvar_t ui_r_AdvancedsurfaceSprites;

void UI_CacheSaberGlowGraphics()
{
	//FIXME: these get fucked by vid_restarts
	redSaberGlowShader = re.RegisterShader("gfx/effects/sabers/red_glow");
	redSaberCoreShader = re.RegisterShader("gfx/effects/sabers/red_line");
	orangeSaberGlowShader = re.RegisterShader("gfx/effects/sabers/orange_glow");
	orangeSaberCoreShader = re.RegisterShader("gfx/effects/sabers/orange_line");
	yellowSaberGlowShader = re.RegisterShader("gfx/effects/sabers/yellow_glow");
	yellowSaberCoreShader = re.RegisterShader("gfx/effects/sabers/yellow_line");
	greenSaberGlowShader = re.RegisterShader("gfx/effects/sabers/green_glow");
	greenSaberCoreShader = re.RegisterShader("gfx/effects/sabers/green_line");
	blueSaberGlowShader = re.RegisterShader("gfx/effects/sabers/blue_glow");
	blueSaberCoreShader = re.RegisterShader("gfx/effects/sabers/blue_line");
	purpleSaberGlowShader = re.RegisterShader("gfx/effects/sabers/purple_glow");
	purpleSaberCoreShader = re.RegisterShader("gfx/effects/sabers/purple_line");
	rgbSaberGlowShader = re.RegisterShader("gfx/effects/sabers/rgb_glow");
	rgbSaberCoreShader = re.RegisterShader("gfx/effects/sabers/rgb_line");
	rgbSaberCore2Shader = re.RegisterShader("gfx/effects/sabers/rgb_core");
	blackSaberGlowShader = re.RegisterShader("gfx/effects/sabers/black_glow");
	blackSaberCoreShader = re.RegisterShader("gfx/effects/sabers/black_blade");
	SaberBladeShader = re.RegisterShader("gfx/effects/sabers/saber_blade");
	blackSaberBladeShader = re.RegisterShader("gfx/effects/sabers/black_blade");
	limeSaberGlowShader = re.RegisterShader("gfx/effects/sabers/lime_glow");
	limeSaberCoreShader = re.RegisterShader("gfx/effects/sabers/lime_line");

	rgbTFASaberCoreShader = re.RegisterShader("gfx/effects/TFASabers/blade_TFA");

	//Episode I Sabers
	ep1SaberCoreShader = re.RegisterShader("gfx/effects/Ep1Sabers/saber_core");
	redEp1GlowShader = re.RegisterShader("gfx/effects/Ep1Sabers/red_glowa");
	orangeEp1GlowShader = re.RegisterShader("gfx/effects/Ep1Sabers/orange_glowa");
	yellowEp1GlowShader = re.RegisterShader("gfx/effects/Ep1Sabers/yellow_glowa");
	greenEp1GlowShader = re.RegisterShader("gfx/effects/Ep1Sabers/green_glowa");
	blueEp1GlowShader = re.RegisterShader("gfx/effects/Ep1Sabers/blue_glowa");
	purpleEp1GlowShader = re.RegisterShader("gfx/effects/Ep1Sabers/purple_glowa");
	//Episode II Sabers
	ep2SaberCoreShader = re.RegisterShader("gfx/effects/Ep2Sabers/saber_core");
	redEp2GlowShader = re.RegisterShader("gfx/effects/Ep2Sabers/red_glowa");
	orangeEp2GlowShader = re.RegisterShader("gfx/effects/Ep2Sabers/orange_glowa");
	yellowEp2GlowShader = re.RegisterShader("gfx/effects/Ep2Sabers/yellow_glowa");
	greenEp2GlowShader = re.RegisterShader("gfx/effects/Ep2Sabers/green_glowa");
	blueEp2GlowShader = re.RegisterShader("gfx/effects/Ep2Sabers/blue_glowa");
	purpleEp2GlowShader = re.RegisterShader("gfx/effects/Ep2Sabers/purple_glowa");
	//Episode III Sabers
	ep3SaberCoreShader = re.RegisterShader("gfx/effects/Ep3Sabers/saber_core");
	whiteIgniteFlare02 = re.RegisterShader("gfx/effects/Ep3Sabers/white_ignite_flare");
	blackIgniteFlare02 = re.RegisterShader("gfx/effects/Ep3Sabers/black_ignite_flare");
	redEp3GlowShader = re.RegisterShader("gfx/effects/Ep3Sabers/red_glowa");
	orangeEp3GlowShader = re.RegisterShader("gfx/effects/Ep3Sabers/orange_glowa");
	yellowEp3GlowShader = re.RegisterShader("gfx/effects/Ep3Sabers/yellow_glowa");
	greenEp3GlowShader = re.RegisterShader("gfx/effects/Ep3Sabers/green_glowa");
	blueEp3GlowShader = re.RegisterShader("gfx/effects/Ep3Sabers/blue_glowa");
	purpleEp3GlowShader = re.RegisterShader("gfx/effects/Ep3Sabers/purple_glowa");
	//Original Trilogy Sabers
	otSaberCoreShader = re.RegisterShader("gfx/effects/OTsabers/ot_saberCore");
	redOTGlowShader = re.RegisterShader("gfx/effects/OTsabers/ot_redGlow");
	orangeOTGlowShader = re.RegisterShader("gfx/effects/OTsabers/ot_orangeGlow");
	yellowOTGlowShader = re.RegisterShader("gfx/effects/OTsabers/ot_yellowGlow");
	greenOTGlowShader = re.RegisterShader("gfx/effects/OTsabers/ot_greenGlow");
	blueOTGlowShader = re.RegisterShader("gfx/effects/OTsabers/ot_blueGlow");
	purpleOTGlowShader = re.RegisterShader("gfx/effects/OTsabers/ot_purpleGlow");

	unstableRedSaberCoreShader = re.RegisterShader("gfx/effects/sabers/unstable_red_line");
}

static qboolean UI_ParseLiteral(const char** data, const char* string)
{
	const char* token = COM_ParseExt(data, qtrue);
	if (token[0] == 0)
	{
		ui.Printf("unexpected EOF\n");
		return qtrue;
	}

	if (Q_stricmp(token, string))
	{
		ui.Printf("required string '%s' missing\n", string);
		return qtrue;
	}

	return qfalse;
}

static qboolean UI_SaberParseParm(const char* saber_name, const char* parmname, char* saberData)
{
	const char* token = nullptr;
	const char* value = nullptr;
	const char* p = nullptr;

	if (!saber_name || !saber_name[0])
	{
		return qfalse;
	}

	//try to parse it out
	p = SaberParms;
	COM_BeginParseSession();

	// look for the right saber
	while (p)
	{
		token = COM_ParseExt(&p, qtrue);
		if (token[0] == 0)
		{
			COM_EndParseSession();
			return qfalse;
		}

		if (!Q_stricmp(token, saber_name))
		{
			break;
		}

		SkipBracedSection(&p);
	}
	if (!p)
	{
		COM_EndParseSession();
		return qfalse;
	}

	if (UI_ParseLiteral(&p, "{"))
	{
		COM_EndParseSession();
		return qfalse;
	}

	// parse the saber info block
	while (true)
	{
		token = COM_ParseExt(&p, qtrue);
		if (!token[0])
		{
			ui.Printf(S_COLOR_RED"ERROR: unexpected EOF while parsing '%s'\n", saber_name);
			COM_EndParseSession();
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
			COM_EndParseSession();
			return qtrue;
		}

		SkipRestOfLine(&p);
	}

	COM_EndParseSession();
	return qfalse;
}

qboolean UI_SaberProperNameForSaber(const char* saber_name, char* saberProperName)
{
	return UI_SaberParseParm(saber_name, "name", saberProperName);
}
#else
void UI_CacheSaberGlowGraphics(void)
{//FIXME: these get fucked by vid_restarts
	redSaberGlowShader = trap->R_RegisterShaderNoMip("gfx/effects/sabers/red_glow");
	redSaberCoreShader = trap->R_RegisterShaderNoMip("gfx/effects/sabers/red_line");
	orangeSaberGlowShader = trap->R_RegisterShaderNoMip("gfx/effects/sabers/orange_glow");
	orangeSaberCoreShader = trap->R_RegisterShaderNoMip("gfx/effects/sabers/orange_line");
	yellowSaberGlowShader = trap->R_RegisterShaderNoMip("gfx/effects/sabers/yellow_glow");
	yellowSaberCoreShader = trap->R_RegisterShaderNoMip("gfx/effects/sabers/yellow_line");
	greenSaberGlowShader = trap->R_RegisterShaderNoMip("gfx/effects/sabers/green_glow");
	greenSaberCoreShader = trap->R_RegisterShaderNoMip("gfx/effects/sabers/green_line");
	blueSaberGlowShader = trap->R_RegisterShaderNoMip("gfx/effects/sabers/blue_glow");
	blueSaberCoreShader = trap->R_RegisterShaderNoMip("gfx/effects/sabers/blue_line");
	purpleSaberGlowShader = trap->R_RegisterShaderNoMip("gfx/effects/sabers/purple_glow");
	purpleSaberCoreShader = trap->R_RegisterShaderNoMip("gfx/effects/sabers/purple_line");
	rgbSaberGlowShader = trap->R_RegisterShaderNoMip("gfx/effects/sabers/rgb_glow");
	rgbSaberCoreShader = trap->R_RegisterShaderNoMip("gfx/effects/sabers/rgb_line");
	rgbSaberCore2Shader = trap->R_RegisterShaderNoMip("gfx/effects/sabers/rgb_core");
	blackSaberGlowShader = trap->R_RegisterShaderNoMip("gfx/effects/sabers/black_glow");
	blackSaberCoreShader = trap->R_RegisterShaderNoMip("gfx/effects/sabers/black_blade");
	limeSaberGlowShader = trap->R_RegisterShaderNoMip("gfx/effects/sabers/lime_glow");
	limeSaberCoreShader = trap->R_RegisterShaderNoMip("gfx/effects/sabers/lime_line");
	rgbTFASaberCoreShader = trap->R_RegisterShaderNoMip("gfx/effects/TFASabers/blade_TFA");

	//Episode I Sabers
	ep1SaberCoreShader = trap->R_RegisterShaderNoMip("gfx/effects/Ep1Sabers/saber_core");
	redEp1GlowShader = trap->R_RegisterShaderNoMip("gfx/effects/Ep1Sabers/red_glowa");
	orangeEp1GlowShader = trap->R_RegisterShaderNoMip("gfx/effects/Ep1Sabers/orange_glowa");
	yellowEp1GlowShader = trap->R_RegisterShaderNoMip("gfx/effects/Ep1Sabers/yellow_glowa");
	greenEp1GlowShader = trap->R_RegisterShaderNoMip("gfx/effects/Ep1Sabers/green_glowa");
	blueEp1GlowShader = trap->R_RegisterShaderNoMip("gfx/effects/Ep1Sabers/blue_glowa");
	purpleEp1GlowShader = trap->R_RegisterShaderNoMip("gfx/effects/Ep1Sabers/purple_glowa");
	//Episode II Sabers
	ep2SaberCoreShader = trap->R_RegisterShaderNoMip("gfx/effects/Ep2Sabers/saber_core");
	redEp2GlowShader = trap->R_RegisterShaderNoMip("gfx/effects/Ep2Sabers/red_glowa");
	orangeEp2GlowShader = trap->R_RegisterShaderNoMip("gfx/effects/Ep2Sabers/orange_glowa");
	yellowEp2GlowShader = trap->R_RegisterShaderNoMip("gfx/effects/Ep2Sabers/yellow_glowa");
	greenEp2GlowShader = trap->R_RegisterShaderNoMip("gfx/effects/Ep2Sabers/green_glowa");
	blueEp2GlowShader = trap->R_RegisterShaderNoMip("gfx/effects/Ep2Sabers/blue_glowa");
	purpleEp2GlowShader = trap->R_RegisterShaderNoMip("gfx/effects/Ep2Sabers/purple_glowa");
	//Episode III Sabers
	ep3SaberCoreShader = trap->R_RegisterShaderNoMip("gfx/effects/Ep3Sabers/saber_core");
	whiteIgniteFlare02 = trap->R_RegisterShaderNoMip("gfx/effects/Ep3Sabers/white_ignite_flare");
	blackIgniteFlare02 = trap->R_RegisterShaderNoMip("gfx/effects/Ep3Sabers/black_ignite_flare");
	redEp3GlowShader = trap->R_RegisterShaderNoMip("gfx/effects/Ep3Sabers/red_glowa");
	orangeEp3GlowShader = trap->R_RegisterShaderNoMip("gfx/effects/Ep3Sabers/orange_glowa");
	yellowEp3GlowShader = trap->R_RegisterShaderNoMip("gfx/effects/Ep3Sabers/yellow_glowa");
	greenEp3GlowShader = trap->R_RegisterShaderNoMip("gfx/effects/Ep3Sabers/green_glowa");
	blueEp3GlowShader = trap->R_RegisterShaderNoMip("gfx/effects/Ep3Sabers/blue_glowa");
	purpleEp3GlowShader = trap->R_RegisterShaderNoMip("gfx/effects/Ep3Sabers/purple_glowa");
	//Original Trilogy Sabers
	otSaberCoreShader = trap->R_RegisterShaderNoMip("gfx/effects/OTsabers/ot_saberCore");
	redOTGlowShader = trap->R_RegisterShaderNoMip("gfx/effects/OTsabers/ot_redGlow");
	orangeOTGlowShader = trap->R_RegisterShaderNoMip("gfx/effects/OTsabers/ot_orangeGlow");
	yellowOTGlowShader = trap->R_RegisterShaderNoMip("gfx/effects/OTsabers/ot_yellowGlow");
	greenOTGlowShader = trap->R_RegisterShaderNoMip("gfx/effects/OTsabers/ot_greenGlow");
	blueOTGlowShader = trap->R_RegisterShaderNoMip("gfx/effects/OTsabers/ot_blueGlow");
	purpleOTGlowShader = trap->R_RegisterShaderNoMip("gfx/effects/OTsabers/ot_purpleGlow");

	unstableRedSaberCoreShader = trap->R_RegisterShaderNoMip("gfx/effects/sabers/saber_blade_unstable");
}
#endif

qboolean UI_SaberModelForSaber(const char* saber_name, char* saberModel)
{
#ifdef SP_GAME
	return UI_SaberParseParm(saber_name, "saberModel", saberModel);
}

extern qboolean UI_CustomSaberSkin(const char* saberName, char* saberSkin, int saberNum); // ui_main.cpp, the saber builder
#else
	return WP_SaberParseParm(saber_name, "saberModel", saberModel);
}
#endif

qboolean UI_SaberSkinForSaber(const char* saber_name, char* saberSkin)
{
#ifdef SP_GAME
	return UI_SaberParseParm(saber_name, "customSkin", saberSkin);
#else
	return WP_SaberParseParm(saber_name, "customSkin", saberSkin);
#endif
}

qboolean UI_SaberTypeForSaber(const char* saber_name, char* saberType)
{
#ifdef SP_GAME
	return UI_SaberParseParm(saber_name, "saberType", saberType);
#else
	return WP_SaberParseParm(saber_name, "saberType", saberType);
#endif
}

static int UI_saber_numBladesForSaber(const char* saber_name)
{
	char numBladesString[8] = { 0 };
#ifdef SP_GAME
	UI_SaberParseParm(saber_name, "numBlades", numBladesString);
#else
	WP_SaberParseParm(saber_name, "numBlades", numBladesString);
#endif
	int numBlades = atoi(numBladesString);
	if (numBlades < 1)
	{
		numBlades = 1;
	}
	else if (numBlades > 8)
	{
		numBlades = 8;
	}
	return numBlades;
}

static qboolean UI_SaberShouldDrawBlade(const char* saber_name, int bladeNum)
{
	int bladeStyle2Start = 0, noBlade = 0;
	char bladeStyle2StartString[8] = { 0 };
	char noBladeString[8] = { 0 };
#ifdef SP_GAME
	UI_SaberParseParm(saber_name, "bladeStyle2Start", bladeStyle2StartString);
#else
	WP_SaberParseParm(saber_name, "bladeStyle2Start", bladeStyle2StartString);
#endif
	if (bladeStyle2StartString[0])
	{
		bladeStyle2Start = atoi(bladeStyle2StartString);
	}
	if (bladeStyle2Start
		&& bladeNum >= bladeStyle2Start)
	{//use second blade style
#ifdef SP_GAME
		//use second blade style
		UI_SaberParseParm(saber_name, "noBlade2", noBladeString);
#else
		WP_SaberParseParm(saber_name, "noBlade2", noBladeString);
#endif
		if (noBladeString[0])
		{
			noBlade = atoi(noBladeString);
		}
	}
	else
	{//use first blade style
#ifdef SP_GAME
		//use first blade style
		UI_SaberParseParm(saber_name, "noBlade", noBladeString);
#else
		WP_SaberParseParm(saber_name, "noBlade", noBladeString);
#endif
		if (noBladeString[0])
		{
			noBlade = atoi(noBladeString);
		}
	}
#ifdef SP_GAME
	return static_cast<qboolean>(noBlade == 0);
}
#else
	return noBlade == 0;
}

static qboolean UI_IsSaberTwoHanded(const char* saber_name)
{
	char	twoHandedString[8] = { 0 };
	WP_SaberParseParm(saber_name, "twoHanded", twoHandedString);
	if (!twoHandedString[0])
	{//not defined defaults to "no"
		return qfalse;
	}
	const int twoHanded = atoi(twoHandedString);
	return twoHanded != 0;
}
#endif

static float UI_SaberBladeLengthForSaber(const char* saber_name, int bladeNum)
{
	char lengthString[8] = { 0 };
	float length = 40.0f;
#ifdef SP_GAME
	UI_SaberParseParm(saber_name, "saberLength", lengthString);
#else
	WP_SaberParseParm(saber_name, "saberLength", lengthString);
#endif
	if (lengthString[0])
	{
		length = atof(lengthString);
		if (length < 0.0f)
		{
			length = 0.0f;
		}
	}

#ifdef SP_GAME
	UI_SaberParseParm(saber_name, va("saberLength%d", bladeNum + 1), lengthString);
#else
	WP_SaberParseParm(saber_name, va("saberLength%d", bladeNum + 1), lengthString);
#endif
	if (lengthString[0])
	{
		length = atof(lengthString);
		if (length < 0.0f)
		{
			length = 0.0f;
		}
	}

	return length;
}

static float UI_SaberBladeRadiusForSaber(const char* saber_name, int bladeNum)
{
	char radiusString[8] = { 0 };
	float radius = 3.0f;
#ifdef SP_GAME
	UI_SaberParseParm(saber_name, "saberRadius", radiusString);
#else
	WP_SaberParseParm(saber_name, "saberRadius", radiusString);
#endif
	if (radiusString[0])
	{
		radius = atof(radiusString);
		if (radius < 0.0f)
		{
			radius = 0.0f;
		}
	}

#ifdef SP_GAME
	UI_SaberParseParm(saber_name, va("saberRadius%d", bladeNum + 1), radiusString);
#else
	WP_SaberParseParm(saber_name, va("saberRadius%d", bladeNum + 1), radiusString);
#endif
	if (radiusString[0])
	{
		radius = atof(radiusString);
		if (radius < 0.0f)
		{
			radius = 0.0f;
		}
	}

	return radius;
}

#ifdef SP_GAME
void UI_SaberLoadParms()
{
	int saberExtFNLen = 0;
	char* buffer = nullptr;
	char saberExtensionListBuf[2048]; //	The list of file names read in
#else
qboolean UI_SaberProperNameForSaber(const char* saber_name, char* saberProperName)
{
	char	stringedSaberName[1024] = { 0 };
	const qboolean ret = WP_SaberParseParm(saber_name, "name", stringedSaberName);
	// if it's a stringed reference translate it
	if (ret && stringedSaberName[0] == '@')
	{
		trap->SE_GetStringTextString(&stringedSaberName[1], saberProperName, 1024);
	}
	else
	{
		// no stringed so just use it as it
		strcpy(saberProperName, stringedSaberName);
	}

	return ret;
}

static qboolean UI_SaberValidForPlayerInMP(const char* saber_name)
{
	char allowed[8] = { 0 };
	if (!WP_SaberParseParm(saber_name, "notInMP", allowed))
	{//not defined, default is yes
		return qtrue;
	}
	if (!allowed[0])
	{//not defined, default is yes
		return qtrue;
	}
	//return value
	return atoi(allowed) == 0;
}

void UI_SaberLoadParms(void)
{
#endif

	//ui.Printf( "UI Parsing *.sab saber definitions\n" );

	ui_saber_parms_parsed = qtrue;
	UI_CacheSaberGlowGraphics();

#ifdef SP_GAME
	//set where to store the first one
	int totallen = 0;
	char* marker = SaberParms;
	marker[0] = '\0';

	//now load in the sabers
	const int fileCnt = ui.FS_GetFileList("ext_data/sabers", ".sab", saberExtensionListBuf,
		sizeof saberExtensionListBuf);

	char* holdChar = saberExtensionListBuf;
	for (int i = 0; i < fileCnt; i++, holdChar += saberExtFNLen + 1)
	{
		saberExtFNLen = strlen(holdChar);

		int len = ui.FS_ReadFile(va("ext_data/sabers/%s", holdChar), reinterpret_cast<void**>(&buffer));

		if (len == -1)
		{
			ui.Printf("UI_SaberLoadParms: error reading %s\n", holdChar);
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
				Com_Error(ERR_FATAL,
					"UI_SaberLoadParms: ran out of space before reading %s\n(you must make the .npc files smaller)",
					holdChar);
			}
			strcat(marker, buffer);
			ui.FS_FreeFile(buffer);

			totallen += len;
			marker += len;
		}
	}
#else
	WP_SaberLoadParms();
#endif
}

static void RGB_LerpColor(vec3_t from, vec3_t to, float frac, vec3_t out)
{
#ifdef SP_GAME
	vec3_t diff;
#else
	vec3_t diff = { 0 };
#endif

	VectorSubtract(to, from, diff);

	VectorCopy(from, out);

#ifdef SP_GAME
	for (int i = 0; i < 3; i++)
		out[i] += diff[i] * frac;
#else
	for (int i = 0; i < 3; i++)
	{
		out[i] += diff[i] * frac;
	}
#endif
}

static int getint(char** buf)
{
	const double temp = strtod(*buf, buf);
	return (int)(temp);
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

vec3_t ScriptedColors[10][2] = { 0 };
int ScriptedTimes[10][2] = { 0 };
int ScriptedNum[2] = { 0 };
int ScriptedActualNum[2] = { 0 };
int ScriptedStartTime[2] = { 0 };
int ScriptedEndTime[2] = { 0 };

void UI_ParseScriptedSaber(char* script, int snum)
{
	int n = 0;
	char* p = script;

	const int l = strlen(p);
	if (l == 0)
	{
		ScriptedNum[snum] = 0;
		return;
	}
	p++;

	// Never step past the terminator (same fix as CG_ParseScriptedSaber).
	while (p - script < l && p[0] && n < 10)
	{
		ParseRGBSaber(p, ScriptedColors[n][snum]);
		while (p[0] && p[0] != ':')
			p++;
		if (!p[0])
			break;
		p++;

		ScriptedTimes[n][snum] = getint(&p);

		if (p[0] == ':')
			p++;
		n++;
	}
	ScriptedNum[snum] = n;
}

static void rgb_adjust_scipted_saber_color(vec3_t color, const int n)
{
	int actual = 0;
	const int time = uiInfo.uiDC.realTime;

	if (!ScriptedStartTime[n])
	{
		ScriptedActualNum[n] = 0;
		ScriptedStartTime[n] = time;
		ScriptedEndTime[n] = time + ScriptedTimes[0][n];
	}
	else if (ScriptedEndTime[n] < time)
	{
		ScriptedActualNum[n] = (ScriptedActualNum[n] + 1) % ScriptedNum[n];
		actual = ScriptedActualNum[n];
		ScriptedStartTime[n] = time;
		ScriptedEndTime[n] = time + ScriptedTimes[actual][n];
	}

	actual = ScriptedActualNum[n];

	const float frac = (float)(time - ScriptedStartTime[n]) / (float)(ScriptedEndTime[n] -
		ScriptedStartTime[n]);

	if (actual + 1 != ScriptedNum[n])
		RGB_LerpColor(ScriptedColors[actual][n], ScriptedColors[actual + 1][n], frac, color);
	else
		RGB_LerpColor(ScriptedColors[actual][n], ScriptedColors[0][n], frac, color);

	for (int i = 0; i < 3; i++)
		color[i] /= 255;
}

#ifdef SP_GAME
constexpr auto PIMP_MIN_INTESITY = 120;
#else
#define PIMP_MIN_INTESITY 120
#endif

static void RGB_RandomRGB(vec3_t c)
{
	int i = 0;
	for (i = 0; i < 3; i++)
		c[i] = 0;

	while (c[0] + c[1] + c[2] < PIMP_MIN_INTESITY)
		for (i = 0; i < 3; i++)
			c[i] = rand() % 255;
}

int PimpStartTime[2];
int PimpEndTime[2];
vec3_t PimpColorFrom[2];
vec3_t PimpColorTo[2];

static void RGB_AdjustPimpSaberColor(vec3_t color, int n)
{
	int time = 0;

	if (!PimpStartTime[n])
	{
		PimpStartTime[n] = uiInfo.uiDC.realTime;
		RGB_RandomRGB(PimpColorFrom[n]);
		RGB_RandomRGB(PimpColorTo[n]);
		time = 250 + rand() % 250;
		PimpEndTime[n] = uiInfo.uiDC.realTime + time;
	}
	else if (PimpEndTime[n] < uiInfo.uiDC.realTime)
	{
		VectorCopy(PimpColorTo[n], PimpColorFrom[n]);
		RGB_RandomRGB(PimpColorTo[n]);
		time = 250 + rand() % 250;
		PimpStartTime[n] = uiInfo.uiDC.realTime;
		PimpEndTime[n] = uiInfo.uiDC.realTime + time;
	}

	const float frac = (float)(uiInfo.uiDC.realTime - PimpStartTime[n]) / (float)(PimpEndTime[n] -
		PimpStartTime[n]);

	RGB_LerpColor(PimpColorFrom[n], PimpColorTo[n], frac, color);

	for (int i = 0; i < 3; i++)
		color[i] /= 255;
}

#ifdef SP_GAME
static void UI_DoBattlefrontSaber(vec3_t blade_muz, vec3_t blade_dir, float lengthMax, float radius, saber_colors_t color,
	int whichSaber)
{
	vec3_t mid;
#else
static void UI_DobattlefrontSaber(vec3_t blade_muz, vec3_t blade_dir, float blade_len, float lengthMax, float radius, saber_colors_t color, int whichSaber)
{
	vec3_t	    mid = { 0 }, rgb = { 1,1,1 };
	qhandle_t	glow = 0, blade = 0;
	refEntity_t saber = { 0 };
#endif
	float radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f;

#ifdef SP_GAME
	float blade_len = 0.0f;

	qhandle_t blade = 0, glow = 0;
	refEntity_t saber;

	blade_len = lengthMax;

	if (blade_len < 0.5f)
	{
		return;
	}
#else
	if (blade_len < 0.5f)
	{
		return;
	}

	// Find the midpoint of the saber for lighting purposes
	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);
#endif

	switch (color)
	{
	case SABER_RED:
		glow = redSaberGlowShader;
		blade = redSaberCoreShader;
#ifndef SP_GAME
		VectorSet(rgb, 1.0f, 0.2f, 0.2f);
#endif
		break;
	case SABER_ORANGE:
		glow = orangeSaberGlowShader;
		blade = orangeSaberCoreShader;
#ifndef SP_GAME
		VectorSet(rgb, 1.0f, 0.5f, 0.1f);
#endif
		break;
	case SABER_YELLOW:
		glow = yellowSaberGlowShader;
		blade = yellowSaberCoreShader;
#ifndef SP_GAME
		VectorSet(rgb, 1.0f, 1.0f, 0.2f);
#endif
		break;
	case SABER_GREEN:
		glow = greenSaberGlowShader;
		blade = greenSaberCoreShader;
#ifndef SP_GAME
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
#endif
		break;
	case SABER_BLUE:
		glow = blueSaberGlowShader;
		blade = blueSaberCoreShader;
#ifndef SP_GAME
		VectorSet(rgb, 0.2f, 0.4f, 1.0f);
#endif
		break;
	case SABER_PURPLE:
		glow = purpleSaberGlowShader;
		blade = purpleSaberCoreShader;
#ifndef SP_GAME
		VectorSet(rgb, 0.9f, 0.2f, 1.0f);
#endif
		break;
	case SABER_LIME:
		glow = limeSaberGlowShader;
		blade = limeSaberCoreShader;
#ifdef SP_GAME
		break;
	case SABER_RGB:
#else
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
		break;
	case SABER_RGB:
	{
		int i = 0;
		if (whichSaber == 0)
			VectorSet(rgb, ui_sab1_r.value, ui_sab1_g.value, ui_sab1_b.value);
		else
			VectorSet(rgb, ui_sab2_r.value, ui_sab2_g.value, ui_sab2_b.value);

		for (i = 0; i < 3; i++)
			rgb[i] /= 255;
#endif
		glow = rgbSaberGlowShader;
		blade = rgbSaberCoreShader;
#ifndef SP_GAME
	}
#endif
		break;
	case SABER_PIMP:
		glow = rgbSaberGlowShader;
		blade = rgbSaberCoreShader;
#ifndef SP_GAME
		RGB_AdjustPimpSaberColor(rgb, whichSaber);
#endif
		break;
	case SABER_WHITE:
		glow = rgbSaberGlowShader;
		blade = rgbSaberCoreShader;
#ifndef SP_GAME
		VectorSet(rgb, 1.0f, 1.0f, 1.0f);
#endif
		break;
	case SABER_BLACK:
		glow = blackSaberGlowShader;
		blade = blackSaberCoreShader;
#ifndef SP_GAME
		VectorSet(rgb, .0f, .0f, .0f);
#endif
		break;
	case SABER_SCRIPTED:
		glow = rgbSaberGlowShader;
		blade = rgbSaberCoreShader;
#ifndef SP_GAME
		rgb_adjust_scipted_saber_color(rgb, whichSaber);
#endif
		break;
	case SABER_CUSTOM:
		glow = rgbSaberGlowShader;
		blade = rgbSaberCoreShader;
#ifndef SP_GAME
		rgb_adjust_scipted_saber_color(rgb, whichSaber);
#endif
		break;
	default:
		glow = rgbSaberGlowShader;
		blade = rgbSaberCoreShader;
		break;
	}

#ifdef SP_GAME
	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);

	memset(&saber, 0, sizeof(refEntity_t));

	if (blade_len < lengthMax)
	{
		radiusmult = 0.5 + blade_len / lengthMax / 2;
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * ui_SFXSabersGlowSizeBF2.value;
	coreradius = (radius * 0.4f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * ui_SFXSabersCoreSizeBF2.value;
#else
	memset(&saber, 0, sizeof(refEntity_t));

	// Saber glow is it's own ref type because it uses a ton of sprites, otherwise it would eat up too many
	//	refEnts to do each glow blob individually
	saber.saberLength = blade_len;

	if (blade_len < lengthMax)
	{
		radiusmult = 1.0 + 2.0 / blade_len;		// Note this creates a curve, and length cannot be < 0.5.
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersGlowSizeBF2.value;
	coreradius = (radius * 0.4f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersCoreSizeBF2.value;

	coreradius *= 0.9f;
#endif

	{
		float angle_scale = 1.0f;
		if (blade_len - effectradius * angle_scale / 2 > 0)
		{
#ifdef SP_GAME
			float effectalpha = 0.8f;
#endif
			saber.radius = effectradius * angle_scale;
			saber.saberLength = blade_len - saber.radius / 2;
			VectorCopy(blade_muz, saber.origin);
			VectorCopy(blade_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;

#ifdef SP_GAME
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				if (whichSaber == 0)
				{
					saber.shaderRGBA[0] = ui_rgb_saber_red.integer * effectalpha;
					saber.shaderRGBA[1] = ui_rgb_saber_green.integer * effectalpha;
					saber.shaderRGBA[2] = ui_rgb_saber_blue.integer * effectalpha;
				}
				else
				{
					saber.shaderRGBA[0] = ui_rgb_saber2_red.integer * effectalpha;
					saber.shaderRGBA[1] = ui_rgb_saber2_green.integer * effectalpha;
					saber.shaderRGBA[2] = ui_rgb_saber2_blue.integer * effectalpha;
				}
			}

			DC->addRefEntityToScene(&saber);
#else
			if (color != SABER_RGB)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			else
			{
				int i1 = 0;
				for (i1 = 0; i1 < 3; i1++)
					saber.shaderRGBA[i1] = rgb[i1] * 255;
				saber.shaderRGBA[3] = 255;
			}

			trap->R_AddRefEntityToScene(&saber);
#endif
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;

		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

#ifdef SP_GAME
		DC->addRefEntityToScene(&saber);
		DC->addRefEntityToScene(&saber);
	}
}

static void UI_DoSFXSaber(vec3_t blade_muz, vec3_t blade_dir, float lengthMax, float radius, saber_colors_t color,
	int whichSaber)
{
	vec3_t mid;
	float radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f;
	float blade_len = 0.0f;

	qhandle_t glow = 0, blade = 0;
	refEntity_t saber;

	blade_len = lengthMax;

	if (blade_len < 0.5f)
	{
		return;
	}
#else
		trap->R_AddRefEntityToScene(&saber);
		trap->R_AddRefEntityToScene(&saber);
	}
}

static void UI_DoSFXSaber(vec3_t blade_muz, vec3_t blade_dir, float blade_len, float lengthMax, float radius, saber_colors_t color, int whichSaber)
{
	vec3_t	    mid = { 0 }, rgb = { 1,1,1 };
	qhandle_t	glow = 0, blade = 0;
	refEntity_t saber = { 0 };
	float	    radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f;

	if (blade_len < 0.5f)
	{
		return;
	}

	// Find the midpoint of the saber for lighting purposes
	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);
#endif

	switch (color)
	{
	case SABER_RED:
		glow = redSaberGlowShader;
#ifdef SP_GAME
		blade = rgbSaberCore2Shader;
#else
		blade = redSaberCoreShader;
		VectorSet(rgb, 1.0f, 0.2f, 0.2f);
#endif
		break;
	case SABER_ORANGE:
		glow = orangeSaberGlowShader;
#ifdef SP_GAME
		blade = rgbSaberCore2Shader;
#else
		blade = orangeSaberCoreShader;
		VectorSet(rgb, 1.0f, 0.5f, 0.1f);
#endif
		break;
	case SABER_YELLOW:
		glow = yellowSaberGlowShader;
#ifdef SP_GAME
		blade = rgbSaberCore2Shader;
#else
		blade = yellowSaberCoreShader;
		VectorSet(rgb, 1.0f, 1.0f, 0.2f);
#endif
		break;
	case SABER_GREEN:
		glow = greenSaberGlowShader;
#ifdef SP_GAME
		blade = rgbSaberCore2Shader;
#else
		blade = greenSaberCoreShader;
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
#endif
		break;
	case SABER_BLUE:
		glow = blueSaberGlowShader;
#ifdef SP_GAME
		blade = rgbSaberCore2Shader;
#else
		blade = blueSaberCoreShader;
		VectorSet(rgb, 0.2f, 0.4f, 1.0f);
#endif
		break;
	case SABER_PURPLE:
		glow = purpleSaberGlowShader;
#ifdef SP_GAME
		blade = rgbSaberCore2Shader;
#else
		blade = purpleSaberCoreShader;
		VectorSet(rgb, 0.9f, 0.2f, 1.0f);
#endif
		break;
	case SABER_LIME:
		glow = limeSaberGlowShader;
#ifdef SP_GAME
		blade = rgbSaberCore2Shader;
		break;
	case SABER_RGB:
#else
		blade = limeSaberCoreShader;
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
		break;
	case SABER_RGB:
	{
		int i = 0;
		if (whichSaber == 0)
			VectorSet(rgb, ui_sab1_r.value, ui_sab1_g.value, ui_sab1_b.value);
		else
			VectorSet(rgb, ui_sab2_r.value, ui_sab2_g.value, ui_sab2_b.value);

		for (i = 0; i < 3; i++)
			rgb[i] /= 255;
#endif
		glow = rgbSaberGlowShader;
		blade = rgbSaberCore2Shader;
#ifndef SP_GAME
	}
#endif
		break;
	case SABER_PIMP:
		glow = rgbSaberGlowShader;
		blade = rgbSaberCore2Shader;
#ifndef SP_GAME
		RGB_AdjustPimpSaberColor(rgb, whichSaber);
#endif
		break;
	case SABER_WHITE:
		glow = rgbSaberGlowShader;
		blade = rgbSaberCore2Shader;
#ifndef SP_GAME
		VectorSet(rgb, 1.0f, 1.0f, 1.0f);
#endif
		break;
	case SABER_BLACK:
		glow = blackSaberGlowShader;
		blade = blackSaberCoreShader;
#ifndef SP_GAME
		VectorSet(rgb, .0f, .0f, .0f);
#endif
		break;
	case SABER_SCRIPTED:
		glow = rgbSaberGlowShader;
		blade = rgbSaberCore2Shader;
#ifndef SP_GAME
		rgb_adjust_scipted_saber_color(rgb, whichSaber);
#endif
		break;
	case SABER_CUSTOM:
		glow = rgbSaberGlowShader;
#ifdef SP_GAME
		blade = rgbSaberCore2Shader;
		break;
	default:
		glow = rgbSaberGlowShader;
		blade = rgbSaberCore2Shader;
		break;
	}

	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);

	memset(&saber, 0, sizeof(refEntity_t));

	if (blade_len < lengthMax)
	{
		radiusmult = 0.5 + blade_len / lengthMax / 2;
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * ui_SFXSabersGlowSizeSFX.value;
	coreradius = (radius * 0.4f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * ui_SFXSabersCoreSizeSFX.value;
#else
		blade = rgbSaberCoreShader;
		break;
	default:
		glow = rgbSaberGlowShader;
		break;
	}

	memset(&saber, 0, sizeof(refEntity_t));

	// Saber glow is it's own ref type because it uses a ton of sprites, otherwise it would eat up too many
	//	refEnts to do each glow blob individually
	saber.saberLength = blade_len;

	if (blade_len < lengthMax)
	{
		radiusmult = 1.0 + 2.0 / blade_len;		// Note this creates a curve, and length cannot be < 0.5.
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersGlowSizeSFX.value;
	coreradius = (radius * 0.4f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersCoreSizeSFX.value;

	coreradius *= 0.9f;
#endif

	{
		float angle_scale = 1.0f;
		if (blade_len - effectradius * angle_scale / 2 > 0)
		{
#ifdef SP_GAME
			float effectalpha = 0.8f;
#endif
			saber.radius = effectradius * angle_scale;
			saber.saberLength = blade_len - saber.radius / 2;
			VectorCopy(blade_muz, saber.origin);
			VectorCopy(blade_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;

#ifdef SP_GAME
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				if (whichSaber == 0)
				{
					saber.shaderRGBA[0] = ui_rgb_saber_red.integer * effectalpha;
					saber.shaderRGBA[1] = ui_rgb_saber_green.integer * effectalpha;
					saber.shaderRGBA[2] = ui_rgb_saber_blue.integer * effectalpha;
				}
				else
				{
					saber.shaderRGBA[0] = ui_rgb_saber2_red.integer * effectalpha;
					saber.shaderRGBA[1] = ui_rgb_saber2_green.integer * effectalpha;
					saber.shaderRGBA[2] = ui_rgb_saber2_blue.integer * effectalpha;
				}
			}

			DC->addRefEntityToScene(&saber);
#else
			if (color != SABER_RGB)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			else
			{
				int i1 = 0;
				for (i1 = 0; i1 < 3; i1++)
					saber.shaderRGBA[i1] = rgb[i1] * 255;
				saber.shaderRGBA[3] = 255;
			}

			trap->R_AddRefEntityToScene(&saber);
#endif
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;

		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

#ifdef SP_GAME
		DC->addRefEntityToScene(&saber);
		DC->addRefEntityToScene(&saber);
	}
}

static void UI_DoEp1Saber(vec3_t blade_muz, vec3_t blade_dir, float lengthMax, float radius, saber_colors_t color,
	int whichSaber)
{
	vec3_t mid, rgb = { 1, 1, 1 };
	float radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f;
	float blade_len = 0.0f;

	qhandle_t glow = 0, blade = 0;
	refEntity_t saber;

	blade_len = lengthMax;

	if (blade_len < 0.5f)
	{
		return;
	}
#else
		trap->R_AddRefEntityToScene(&saber);
		trap->R_AddRefEntityToScene(&saber);
	}
}

static void UI_DoEp1Saber(vec3_t blade_muz, vec3_t blade_dir, float blade_len, float lengthMax, float radius, saber_colors_t color, int whichSaber)
{
	vec3_t	    mid = { 0 }, rgb = { 1,1,1 };
	qhandle_t	glow = 0, blade = 0;
	refEntity_t saber = { 0 };
	float	    radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f;

	if (blade_len < 0.5f)
	{
		return;
	}

	// Find the midpoint of the saber for lighting purposes
	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);
#endif

	switch (color)
	{
	case SABER_RED:
		glow = redEp1GlowShader;
		blade = ep1SaberCoreShader;
		VectorSet(rgb, 1.0f, 0.2f, 0.2f);
		break;
	case SABER_ORANGE:
		glow = orangeEp1GlowShader;
		blade = ep1SaberCoreShader;
		VectorSet(rgb, 1.0f, 0.5f, 0.1f);
		break;
	case SABER_YELLOW:
		glow = yellowEp1GlowShader;
		blade = ep1SaberCoreShader;
		VectorSet(rgb, 1.0f, 1.0f, 0.2f);
		break;
	case SABER_GREEN:
		glow = greenEp1GlowShader;
		blade = ep1SaberCoreShader;
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
		break;
	case SABER_BLUE:
		glow = blueEp1GlowShader;
		blade = ep1SaberCoreShader;
		VectorSet(rgb, 0.2f, 0.4f, 1.0f);
		break;
	case SABER_PURPLE:
		glow = purpleEp1GlowShader;
		blade = ep1SaberCoreShader;
		VectorSet(rgb, 0.9f, 0.2f, 1.0f);
		break;
	case SABER_LIME:
		glow = limeSaberGlowShader;
		blade = ep1SaberCoreShader;
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
		break;
	case SABER_RGB:
#ifndef SP_GAME
	{
		int i = 0;
		if (whichSaber == 0)
			VectorSet(rgb, ui_sab1_r.value, ui_sab1_g.value, ui_sab1_b.value);
		else
			VectorSet(rgb, ui_sab2_r.value, ui_sab2_g.value, ui_sab2_b.value);

		for (i = 0; i < 3; i++)
			rgb[i] /= 255;
#endif
		glow = rgbSaberGlowShader;
		blade = ep1SaberCoreShader;
#ifndef SP_GAME
	}
#endif
		break;
	case SABER_PIMP:
		glow = rgbSaberGlowShader;
		blade = ep1SaberCoreShader;
#ifndef SP_GAME
		RGB_AdjustPimpSaberColor(rgb, whichSaber);
#endif
		break;
	case SABER_WHITE:
		glow = rgbSaberGlowShader;
		blade = ep1SaberCoreShader;
		VectorSet(rgb, 1.0f, 1.0f, 1.0f);
		break;
	case SABER_BLACK:
		glow = blackSaberGlowShader;
		blade = blackSaberCoreShader;
		VectorSet(rgb, .0f, .0f, .0f);
		break;
	case SABER_SCRIPTED:
		glow = rgbSaberGlowShader;
		blade = ep1SaberCoreShader;
#ifndef SP_GAME
		rgb_adjust_scipted_saber_color(rgb, whichSaber);
#endif
		break;
	case SABER_CUSTOM:
		glow = rgbSaberGlowShader;
		blade = ep1SaberCoreShader;
		break;
	default:
		glow = rgbSaberGlowShader;
		blade = ep1SaberCoreShader;
		break;
	}

#ifdef SP_GAME
	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);

	memset(&saber, 0, sizeof(refEntity_t));

	if (blade_len < lengthMax)
	{
		radiusmult = 0.5 + blade_len / lengthMax / 2;
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * ui_SFXSabersGlowSizeEP1.value;
	coreradius = (radius * 0.4f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * ui_SFXSabersCoreSizeEP1.value;
#else
	memset(&saber, 0, sizeof(refEntity_t));

	// Saber glow is it's own ref type because it uses a ton of sprites, otherwise it would eat up too many
	//	refEnts to do each glow blob individually
	saber.saberLength = blade_len;

	if (blade_len < lengthMax)
	{
		radiusmult = 1.0 + 2.0 / blade_len;		// Note this creates a curve, and length cannot be < 0.5.
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersGlowSizeEP1.value;
	coreradius = (radius * 0.4f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersCoreSizeEP1.value;

	coreradius *= 0.9f;
#endif

	{
		float angle_scale = 1.0f;
		if (blade_len - effectradius * angle_scale / 2 > 0)
		{
#ifdef SP_GAME
			float effectalpha = 0.8f;
#endif
			saber.radius = effectradius * angle_scale;
			saber.saberLength = blade_len - saber.radius / 2;
			VectorCopy(blade_muz, saber.origin);
			VectorCopy(blade_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;

#ifdef SP_GAME
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				if (whichSaber == 0)
				{
					saber.shaderRGBA[0] = ui_rgb_saber_red.integer * effectalpha;
					saber.shaderRGBA[1] = ui_rgb_saber_green.integer * effectalpha;
					saber.shaderRGBA[2] = ui_rgb_saber_blue.integer * effectalpha;
				}
				else
				{
					saber.shaderRGBA[0] = ui_rgb_saber2_red.integer * effectalpha;
					saber.shaderRGBA[1] = ui_rgb_saber2_green.integer * effectalpha;
					saber.shaderRGBA[2] = ui_rgb_saber2_blue.integer * effectalpha;
				}
			}

			DC->addRefEntityToScene(&saber);
#else
			if (color != SABER_RGB)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			else
			{
				int i1 = 0;
				for (i1 = 0; i1 < 3; i1++)
					saber.shaderRGBA[i1] = rgb[i1] * 255;
				saber.shaderRGBA[3] = 255;
			}

			trap->R_AddRefEntityToScene(&saber);
#endif
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;

		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

#ifdef SP_GAME
		DC->addRefEntityToScene(&saber);
		DC->addRefEntityToScene(&saber);
	}
}

static void UI_DoEp2Saber(vec3_t blade_muz, vec3_t blade_dir, float lengthMax, float radius, saber_colors_t color,
	int whichSaber)
{
	vec3_t mid, rgb = { 1, 1, 1 };
	float radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f;
	float blade_len = 0.0f;

	qhandle_t glow = 0, blade = 0;
	refEntity_t saber;

	blade_len = lengthMax;

	if (blade_len < 0.5f)
	{
		return;
	}
#else
		trap->R_AddRefEntityToScene(&saber);
		trap->R_AddRefEntityToScene(&saber);
	}
}

static void UI_DoEp2Saber(vec3_t blade_muz, vec3_t blade_dir, float blade_len, float lengthMax, float radius, saber_colors_t color, int whichSaber)
{
	vec3_t	    mid = { 0 }, rgb = { 1,1,1 };
	qhandle_t	glow = 0, blade = 0;
	refEntity_t saber = { 0 };
	float	    radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f;

	if (blade_len < 0.5f)
	{
		return;
	}

	// Find the midpoint of the saber for lighting purposes
	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);
#endif

	switch (color)
	{
	case SABER_RED:
		glow = redEp2GlowShader;
		blade = ep2SaberCoreShader;
		VectorSet(rgb, 1.0f, 0.2f, 0.2f);
		break;
	case SABER_ORANGE:
		glow = orangeEp2GlowShader;
		blade = ep2SaberCoreShader;
		VectorSet(rgb, 1.0f, 0.5f, 0.1f);
		break;
	case SABER_YELLOW:
		glow = yellowEp2GlowShader;
		blade = ep2SaberCoreShader;
		VectorSet(rgb, 1.0f, 1.0f, 0.2f);
		break;
	case SABER_GREEN:
		glow = greenEp2GlowShader;
		blade = ep2SaberCoreShader;
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
		break;
	case SABER_BLUE:
		glow = blueEp2GlowShader;
		blade = ep2SaberCoreShader;
		VectorSet(rgb, 0.2f, 0.4f, 1.0f);
		break;
	case SABER_PURPLE:
		glow = purpleEp2GlowShader;
		blade = ep2SaberCoreShader;
		VectorSet(rgb, 0.9f, 0.2f, 1.0f);
		break;
	case SABER_LIME:
		glow = limeSaberGlowShader;
		blade = ep2SaberCoreShader;
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
		break;
	case SABER_RGB:
#ifndef SP_GAME
	{
		int i = 0;
		if (whichSaber == 0)
			VectorSet(rgb, ui_sab1_r.value, ui_sab1_g.value, ui_sab1_b.value);
		else
			VectorSet(rgb, ui_sab2_r.value, ui_sab2_g.value, ui_sab2_b.value);

		for (i = 0; i < 3; i++)
			rgb[i] /= 255;
#endif
		glow = rgbSaberGlowShader;
		blade = ep2SaberCoreShader;
#ifndef SP_GAME
	}
#endif
		break;
	case SABER_PIMP:
		glow = rgbSaberGlowShader;
		blade = ep2SaberCoreShader;
#ifndef SP_GAME
		RGB_AdjustPimpSaberColor(rgb, whichSaber);
#endif
		break;
	case SABER_WHITE:
		glow = rgbSaberGlowShader;
		blade = ep2SaberCoreShader;
		VectorSet(rgb, 1.0f, 1.0f, 1.0f);
		break;
	case SABER_BLACK:
		glow = blackSaberGlowShader;
		blade = blackSaberCoreShader;
		VectorSet(rgb, .0f, .0f, .0f);
		break;
	case SABER_SCRIPTED:
		glow = rgbSaberGlowShader;
		blade = ep2SaberCoreShader;
#ifndef SP_GAME
		rgb_adjust_scipted_saber_color(rgb, whichSaber);
#endif
		break;
	case SABER_CUSTOM:
		glow = rgbSaberGlowShader;
		blade = ep2SaberCoreShader;
		break;
	default:
		glow = rgbSaberGlowShader;
		blade = ep2SaberCoreShader;
		break;
	}

#ifdef SP_GAME
	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);

	memset(&saber, 0, sizeof(refEntity_t));

	if (blade_len < lengthMax)
	{
		radiusmult = 0.5 + blade_len / lengthMax / 2;
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * ui_SFXSabersGlowSizeEP2.value;
	coreradius = (radius * 0.4f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * ui_SFXSabersCoreSizeEP2.value;
#else
	memset(&saber, 0, sizeof(refEntity_t));

	// Saber glow is it's own ref type because it uses a ton of sprites, otherwise it would eat up too many
	//	refEnts to do each glow blob individually
	saber.saberLength = blade_len;

	if (blade_len < lengthMax)
	{
		radiusmult = 1.0 + 2.0 / blade_len;		// Note this creates a curve, and length cannot be < 0.5.
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersGlowSizeEP2.value;
	coreradius = (radius * 0.4f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersCoreSizeEP2.value;

	coreradius *= 0.9f;
#endif

	{
		float angle_scale = 1.0f;
		if (blade_len - effectradius * angle_scale / 2 > 0)
		{
#ifdef SP_GAME
			float effectalpha = 0.8f;
#endif
			saber.radius = effectradius * angle_scale;
			saber.saberLength = blade_len - saber.radius / 2;
			VectorCopy(blade_muz, saber.origin);
			VectorCopy(blade_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;

#ifdef SP_GAME
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				if (whichSaber == 0)
				{
					saber.shaderRGBA[0] = ui_rgb_saber_red.integer * effectalpha;
					saber.shaderRGBA[1] = ui_rgb_saber_green.integer * effectalpha;
					saber.shaderRGBA[2] = ui_rgb_saber_blue.integer * effectalpha;
				}
				else
				{
					saber.shaderRGBA[0] = ui_rgb_saber2_red.integer * effectalpha;
					saber.shaderRGBA[1] = ui_rgb_saber2_green.integer * effectalpha;
					saber.shaderRGBA[2] = ui_rgb_saber2_blue.integer * effectalpha;
				}
			}

			DC->addRefEntityToScene(&saber);
#else
			if (color != SABER_RGB)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			else
			{
				int i1 = 0;
				for (i1 = 0; i1 < 3; i1++)
					saber.shaderRGBA[i1] = rgb[i1] * 255;
				saber.shaderRGBA[3] = 255;
			}

			trap->R_AddRefEntityToScene(&saber);
#endif
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;

		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

#ifdef SP_GAME
		DC->addRefEntityToScene(&saber);
		DC->addRefEntityToScene(&saber);
	}
}

static void UI_DoEp3Saber(vec3_t blade_muz, vec3_t blade_dir, float lengthMax, float radius, saber_colors_t color,
	int whichSaber)
{
	vec3_t mid, rgb = { 1, 1, 1 };
	float radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f;
	float blade_len = 0.0f;

	qhandle_t glow = 0, blade = 0;
	refEntity_t saber;

	blade_len = lengthMax;

	if (blade_len < 0.5f)
	{
		return;
	}
#else
		trap->R_AddRefEntityToScene(&saber);
		trap->R_AddRefEntityToScene(&saber);
	}
}

static void UI_DoEp3Saber(vec3_t blade_muz, vec3_t blade_dir, float blade_len, float lengthMax, float radius, saber_colors_t color, int whichSaber)
{
	vec3_t	    mid = { 0 }, rgb = { 1,1,1 };
	qhandle_t	glow = 0, blade = 0;
	refEntity_t saber = { 0 };
	float	    radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f;

	if (blade_len < 0.5f)
	{
		return;
	}

	// Find the midpoint of the saber for lighting purposes
	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);
#endif

	switch (color)
	{
	case SABER_RED:
		glow = redEp3GlowShader;
		blade = ep3SaberCoreShader;
		VectorSet(rgb, 1.0f, 0.2f, 0.2f);
		break;
	case SABER_ORANGE:
		glow = orangeEp3GlowShader;
		blade = ep3SaberCoreShader;
		VectorSet(rgb, 1.0f, 0.5f, 0.1f);
		break;
	case SABER_YELLOW:
		glow = yellowEp3GlowShader;
		blade = ep3SaberCoreShader;
		VectorSet(rgb, 1.0f, 1.0f, 0.2f);
		break;
	case SABER_GREEN:
		glow = greenEp3GlowShader;
		blade = ep3SaberCoreShader;
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
		break;
	case SABER_BLUE:
		glow = blueEp3GlowShader;
		blade = ep3SaberCoreShader;
		VectorSet(rgb, 0.2f, 0.4f, 1.0f);
		break;
	case SABER_PURPLE:
		glow = purpleEp3GlowShader;
		blade = ep3SaberCoreShader;
		VectorSet(rgb, 0.9f, 0.2f, 1.0f);
		break;
	case SABER_LIME:
		glow = limeSaberGlowShader;
		blade = ep3SaberCoreShader;
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
		break;
	case SABER_RGB:
#ifndef SP_GAME
	{
		int i = 0;
		if (whichSaber == 0)
			VectorSet(rgb, ui_sab1_r.value, ui_sab1_g.value, ui_sab1_b.value);
		else
			VectorSet(rgb, ui_sab2_r.value, ui_sab2_g.value, ui_sab2_b.value);

		for (i = 0; i < 3; i++)
			rgb[i] /= 255;
#endif
		glow = rgbSaberGlowShader;
		blade = ep3SaberCoreShader;
#ifndef SP_GAME
	}
#endif
		break;
	case SABER_PIMP:
		glow = rgbSaberGlowShader;
		blade = ep3SaberCoreShader;
#ifndef SP_GAME
		RGB_AdjustPimpSaberColor(rgb, whichSaber);
#endif
		break;
	case SABER_WHITE:
		glow = rgbSaberGlowShader;
		blade = ep3SaberCoreShader;
		VectorSet(rgb, 1.0f, 1.0f, 1.0f);
		break;
	case SABER_BLACK:
		glow = blackSaberGlowShader;
		blade = blackSaberCoreShader;
		VectorSet(rgb, .0f, .0f, .0f);
		break;
	case SABER_SCRIPTED:
		glow = rgbSaberGlowShader;
		blade = ep3SaberCoreShader;
#ifndef SP_GAME
		rgb_adjust_scipted_saber_color(rgb, whichSaber);
#endif
		break;
	case SABER_CUSTOM:
		glow = rgbSaberGlowShader;
		blade = ep3SaberCoreShader;
		break;
	default:
		glow = rgbSaberGlowShader;
		blade = ep3SaberCoreShader;
		break;
	}

#ifdef SP_GAME
	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);

	memset(&saber, 0, sizeof(refEntity_t));

	if (blade_len < lengthMax)
	{
		radiusmult = 0.5 + blade_len / lengthMax / 2;
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * ui_SFXSabersGlowSizeEP3.value;
	coreradius = (radius * 0.4f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * ui_SFXSabersCoreSizeEP3.value;
#else
	memset(&saber, 0, sizeof(refEntity_t));

	// Saber glow is it's own ref type because it uses a ton of sprites, otherwise it would eat up too many
	//	refEnts to do each glow blob individually
	saber.saberLength = blade_len;

	if (blade_len < lengthMax)
	{
		radiusmult = 1.0 + 2.0 / blade_len;		// Note this creates a curve, and length cannot be < 0.5.
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersGlowSizeEP3.value;
	coreradius = (radius * 0.4f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersCoreSizeEP3.value;

	coreradius *= 0.9f;
#endif

	{
		float angle_scale = 1.0f;
		if (blade_len - effectradius * angle_scale / 2 > 0)
		{
#ifdef SP_GAME
			float effectalpha = 0.8f;
#endif
			saber.radius = effectradius * angle_scale;
			saber.saberLength = blade_len - saber.radius / 2;
			VectorCopy(blade_muz, saber.origin);
			VectorCopy(blade_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;

#ifdef SP_GAME
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				if (whichSaber == 0)
				{
					saber.shaderRGBA[0] = ui_rgb_saber_red.integer * effectalpha;
					saber.shaderRGBA[1] = ui_rgb_saber_green.integer * effectalpha;
					saber.shaderRGBA[2] = ui_rgb_saber_blue.integer * effectalpha;
				}
				else
				{
					saber.shaderRGBA[0] = ui_rgb_saber2_red.integer * effectalpha;
					saber.shaderRGBA[1] = ui_rgb_saber2_green.integer * effectalpha;
					saber.shaderRGBA[2] = ui_rgb_saber2_blue.integer * effectalpha;
				}
			}

			DC->addRefEntityToScene(&saber);
#else
			if (color != SABER_RGB)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			else
			{
				int i1 = 0;
				for (i1 = 0; i1 < 3; i1++)
					saber.shaderRGBA[i1] = rgb[i1] * 255;
				saber.shaderRGBA[3] = 255;
			}

			trap->R_AddRefEntityToScene(&saber);
#endif
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;

		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

#ifdef SP_GAME
		DC->addRefEntityToScene(&saber);
		DC->addRefEntityToScene(&saber);
	}
}

static void UI_DoOTSaber(vec3_t blade_muz, vec3_t blade_dir, float lengthMax, float radius, saber_colors_t color,
	int whichSaber)
{
	vec3_t mid, rgb = { 1, 1, 1 };
	float radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f;
	float blade_len = 0.0f;

	qhandle_t glow = 0, blade = 0;
	refEntity_t saber;

	blade_len = lengthMax;

	if (blade_len < 0.5f)
	{
		return;
	}
#else
		trap->R_AddRefEntityToScene(&saber);
		trap->R_AddRefEntityToScene(&saber);
	}
}

static void UI_DoOTSaber(vec3_t blade_muz, vec3_t blade_dir, float blade_len, float lengthMax, float radius, saber_colors_t color, int whichSaber)
{
	vec3_t	    mid = { 0 }, rgb = { 1,1,1 };
	qhandle_t	glow = 0, blade = 0;
	refEntity_t saber = { 0 };
	float	    radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f;

	if (blade_len < 0.5f)
	{
		return;
	}

	// Find the midpoint of the saber for lighting purposes
	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);
#endif

	switch (color)
	{
	case SABER_RED:
		glow = redOTGlowShader;
		blade = otSaberCoreShader;
		VectorSet(rgb, 1.0f, 0.2f, 0.2f);
		break;
	case SABER_ORANGE:
		glow = orangeOTGlowShader;
		blade = otSaberCoreShader;
		VectorSet(rgb, 1.0f, 0.5f, 0.1f);
		break;
	case SABER_YELLOW:
		glow = yellowOTGlowShader;
		blade = otSaberCoreShader;
		VectorSet(rgb, 1.0f, 1.0f, 0.2f);
		break;
	case SABER_GREEN:
		glow = greenOTGlowShader;
		blade = otSaberCoreShader;
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
		break;
	case SABER_BLUE:
		glow = blueOTGlowShader;
		blade = otSaberCoreShader;
		VectorSet(rgb, 0.2f, 0.4f, 1.0f);
		break;
	case SABER_PURPLE:
		glow = purpleOTGlowShader;
		blade = otSaberCoreShader;
		VectorSet(rgb, 0.9f, 0.2f, 1.0f);
		break;
	case SABER_LIME:
		glow = limeSaberGlowShader;
		blade = otSaberCoreShader;
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
		break;
	case SABER_RGB:
#ifndef SP_GAME
	{
		int i = 0;
		if (whichSaber == 0)
			VectorSet(rgb, ui_sab1_r.value, ui_sab1_g.value, ui_sab1_b.value);
		else
			VectorSet(rgb, ui_sab2_r.value, ui_sab2_g.value, ui_sab2_b.value);

		for (i = 0; i < 3; i++)
			rgb[i] /= 255;
#endif
		glow = rgbSaberGlowShader;
		blade = otSaberCoreShader;
#ifndef SP_GAME
	}
#endif
		break;
	case SABER_PIMP:
		glow = rgbSaberGlowShader;
		blade = otSaberCoreShader;
#ifndef SP_GAME
		RGB_AdjustPimpSaberColor(rgb, whichSaber);
#endif
		break;
	case SABER_WHITE:
		glow = rgbSaberGlowShader;
		blade = otSaberCoreShader;
		VectorSet(rgb, 1.0f, 1.0f, 1.0f);
		break;
	case SABER_BLACK:
		glow = blackSaberGlowShader;
		blade = blackSaberCoreShader;
		VectorSet(rgb, .0f, .0f, .0f);
		break;
	case SABER_SCRIPTED:
		glow = rgbSaberGlowShader;
		blade = otSaberCoreShader;
#ifndef SP_GAME
		rgb_adjust_scipted_saber_color(rgb, whichSaber);
#endif
		break;
	case SABER_CUSTOM:
		glow = rgbSaberGlowShader;
		blade = otSaberCoreShader;
		break;
	default:
		glow = rgbSaberGlowShader;
		blade = otSaberCoreShader;
		break;
	}

	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);

	memset(&saber, 0, sizeof(refEntity_t));

	if (blade_len < lengthMax)
	{
		radiusmult = 0.5 + blade_len / lengthMax / 2;
	}
	else
	{
		radiusmult = 1.0;
	}

#ifdef SP_GAME
	effectradius = (radius * 1.6f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * ui_SFXSabersGlowSizeOT.value;
	coreradius = (radius * 0.4f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * ui_SFXSabersCoreSizeOT.value;
#else
	effectradius = (radius * 1.6f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersGlowSizeOT.value;
	coreradius = (radius * 0.4f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersCoreSizeOT.value;
#endif

	coreradius *= 0.5f;

	{
		float angle_scale = 1.0f;
		if (blade_len - effectradius * angle_scale / 2 > 0)
		{
			float effectalpha = 0.8f;
			saber.radius = effectradius * angle_scale;
			saber.saberLength = blade_len - saber.radius / 2;
			VectorCopy(blade_muz, saber.origin);
			VectorCopy(blade_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;

#ifdef SP_GAME
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				if (whichSaber == 0)
				{
					saber.shaderRGBA[0] = ui_rgb_saber_red.integer * effectalpha;
					saber.shaderRGBA[1] = ui_rgb_saber_green.integer * effectalpha;
					saber.shaderRGBA[2] = ui_rgb_saber_blue.integer * effectalpha;
				}
				else
				{
					saber.shaderRGBA[0] = ui_rgb_saber2_red.integer * effectalpha;
					saber.shaderRGBA[1] = ui_rgb_saber2_green.integer * effectalpha;
					saber.shaderRGBA[2] = ui_rgb_saber2_blue.integer * effectalpha;
				}
			}

			DC->addRefEntityToScene(&saber);
#else
			if (color != SABER_RGB)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff * effectalpha;
			else
			{
				int i1 = 0;
				for (i1 = 0; i1 < 3; i1++)
					saber.shaderRGBA[i1] = rgb[i1] * 255;
				saber.shaderRGBA[3] = 255;
			}

			trap->R_AddRefEntityToScene(&saber);
#endif
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;

		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

#ifdef SP_GAME
		DC->addRefEntityToScene(&saber);
		DC->addRefEntityToScene(&saber);
	}
}

static void UI_DoTFASaber(vec3_t blade_muz, vec3_t blade_dir, float lengthMax, float radius, saber_colors_t color,
	int whichSaber)
{
	vec3_t mid, rgb = { 1, 1, 1 };
	float radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f;
	float blade_len = 0.0f;

	qhandle_t glow = 0, blade = 0;
	refEntity_t saber;

	blade_len = lengthMax;

	if (blade_len < 0.5f)
	{
		return;
	}
#else
		trap->R_AddRefEntityToScene(&saber);
		trap->R_AddRefEntityToScene(&saber);
	}
}

static void UI_DoTFASaber(vec3_t blade_muz, vec3_t blade_dir, float blade_len, float lengthMax, float radius, saber_colors_t color, int whichSaber)
{
	vec3_t	    mid = { 0 }, rgb = { 1,1,1 };
	qhandle_t	glow = 0, blade = 0;
	refEntity_t saber = { 0 };
	float	    radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f;

	if (blade_len < 0.5f)
	{
		return;
	}

	// Find the midpoint of the saber for lighting purposes
	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);
#endif

	switch (color)
	{
	case SABER_RED:
		glow = redSaberGlowShader;
		blade = rgbTFASaberCoreShader;
		VectorSet(rgb, 1.0f, 0.2f, 0.2f);
		break;
	case SABER_ORANGE:
		glow = orangeSaberGlowShader;
		blade = rgbTFASaberCoreShader;
		VectorSet(rgb, 1.0f, 0.5f, 0.1f);
		break;
	case SABER_YELLOW:
		glow = yellowSaberGlowShader;
		blade = rgbTFASaberCoreShader;
		VectorSet(rgb, 1.0f, 1.0f, 0.2f);
		break;
	case SABER_GREEN:
		glow = greenSaberGlowShader;
		blade = rgbTFASaberCoreShader;
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
		break;
	case SABER_BLUE:
		glow = blueSaberGlowShader;
		blade = rgbTFASaberCoreShader;
		VectorSet(rgb, 0.2f, 0.4f, 1.0f);
		break;
	case SABER_PURPLE:
		glow = purpleSaberGlowShader;
		blade = rgbTFASaberCoreShader;
		VectorSet(rgb, 0.9f, 0.2f, 1.0f);
		break;
	case SABER_LIME:
		glow = limeSaberGlowShader;
		blade = rgbTFASaberCoreShader;
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
		break;
	case SABER_RGB:
#ifndef SP_GAME
	{
		int i = 0;
		if (whichSaber == 0)
			VectorSet(rgb, ui_sab1_r.value, ui_sab1_g.value, ui_sab1_b.value);
		else
			VectorSet(rgb, ui_sab2_r.value, ui_sab2_g.value, ui_sab2_b.value);

		for (i = 0; i < 3; i++)
			rgb[i] /= 255;
#endif
		glow = rgbSaberGlowShader;
		blade = rgbTFASaberCoreShader;
#ifndef SP_GAME
	}
#endif
		break;
	case SABER_PIMP:
		glow = rgbSaberGlowShader;
		blade = rgbTFASaberCoreShader;
#ifndef SP_GAME
		RGB_AdjustPimpSaberColor(rgb, whichSaber);
#endif
		break;
	case SABER_WHITE:
		glow = rgbSaberGlowShader;
		blade = rgbTFASaberCoreShader;
		VectorSet(rgb, 1.0f, 1.0f, 1.0f);
		break;
	case SABER_BLACK:
		glow = blackSaberGlowShader;
		blade = blackSaberCoreShader;
		VectorSet(rgb, .0f, .0f, .0f);
		break;
	case SABER_SCRIPTED:
		glow = rgbSaberGlowShader;
		blade = rgbTFASaberCoreShader;
#ifndef SP_GAME
		rgb_adjust_scipted_saber_color(rgb, whichSaber);
#endif
		break;
	case SABER_CUSTOM:
		glow = rgbSaberGlowShader;
		blade = rgbTFASaberCoreShader;
		break;
	default:
		glow = rgbSaberGlowShader;
		blade = rgbTFASaberCoreShader;
		break;
	}

#ifdef SP_GAME
	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);

	memset(&saber, 0, sizeof(refEntity_t));

	if (blade_len < lengthMax)
	{
		radiusmult = 0.5 + blade_len / lengthMax / 2;
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * ui_SFXSabersGlowSizeTFA.value;
	coreradius = (radius * 0.4f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * ui_SFXSabersCoreSizeTFA.value;
#else
	memset(&saber, 0, sizeof(refEntity_t));

	// Saber glow is it's own ref type because it uses a ton of sprites, otherwise it would eat up too many
	//	refEnts to do each glow blob individually
	saber.saberLength = blade_len;

	if (blade_len < lengthMax)
	{
		radiusmult = 1.0 + 2.0 / blade_len;		// Note this creates a curve, and length cannot be < 0.5.
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersGlowSizeTFA.value;
	coreradius = (radius * 0.4f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersCoreSizeTFA.value;

	coreradius *= 0.9f;
#endif

	{
		float angle_scale = 1.0f;
		if (blade_len - effectradius * angle_scale / 2 > 0)
		{
#ifdef SP_GAME
			float effectalpha = 0.8f;
#endif
			saber.radius = effectradius * angle_scale;
			saber.saberLength = blade_len - saber.radius / 2;
			VectorCopy(blade_muz, saber.origin);
			VectorCopy(blade_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;

#ifdef SP_GAME
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				if (whichSaber == 0)
				{
					saber.shaderRGBA[0] = ui_rgb_saber_red.integer * effectalpha;
					saber.shaderRGBA[1] = ui_rgb_saber_green.integer * effectalpha;
					saber.shaderRGBA[2] = ui_rgb_saber_blue.integer * effectalpha;
				}
				else
				{
					saber.shaderRGBA[0] = ui_rgb_saber2_red.integer * effectalpha;
					saber.shaderRGBA[1] = ui_rgb_saber2_green.integer * effectalpha;
					saber.shaderRGBA[2] = ui_rgb_saber2_blue.integer * effectalpha;
				}
			}

			DC->addRefEntityToScene(&saber);
#else
			if (color != SABER_RGB)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			else
			{
				int i1 = 0;
				for (i1 = 0; i1 < 3; i1++)
					saber.shaderRGBA[i1] = rgb[i1] * 255;
				saber.shaderRGBA[3] = 255;
			}

			trap->R_AddRefEntityToScene(&saber);
#endif
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;

		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

#ifdef SP_GAME
		DC->addRefEntityToScene(&saber);
		DC->addRefEntityToScene(&saber);
	}
}

static void UI_DoSaberUnstable(vec3_t blade_muz, vec3_t blade_dir, float lengthMax, float radius, saber_colors_t color,
	int whichSaber)
{
	vec3_t mid, rgb = { 1, 1, 1 };
	float radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f;
	float blade_len = 0.0f;

	qhandle_t glow = 0, blade = 0;
	refEntity_t saber;

	blade_len = lengthMax;

	if (blade_len < 0.5f)
	{
		return;
	}
#else
		trap->R_AddRefEntityToScene(&saber);
		trap->R_AddRefEntityToScene(&saber);
	}
}

static void UI_DoSaberUnstable(vec3_t blade_muz, vec3_t blade_dir, float blade_len, float lengthMax, float radius, saber_colors_t color, int whichSaber)
{
	vec3_t	    mid = { 0 }, rgb = { 1,1,1 };
	qhandle_t	glow = 0, blade = 0;
	refEntity_t saber = { 0 };
	float	    radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f;

	if (blade_len < 0.5f)
	{
		return;
	}

	// Find the midpoint of the saber for lighting purposes
	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);
#endif

	switch (color)
	{
	case SABER_RED:
		glow = redSaberGlowShader;
		blade = unstableRedSaberCoreShader;
		VectorSet(rgb, 1.0f, 0.2f, 0.2f);
		break;
	case SABER_ORANGE:
		glow = orangeSaberGlowShader;
		blade = unstableRedSaberCoreShader;
		VectorSet(rgb, 1.0f, 0.5f, 0.1f);
		break;
	case SABER_YELLOW:
		glow = yellowSaberGlowShader;
		blade = unstableRedSaberCoreShader;
		VectorSet(rgb, 1.0f, 1.0f, 0.2f);
		break;
	case SABER_GREEN:
		glow = greenSaberGlowShader;
		blade = unstableRedSaberCoreShader;
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
		break;
	case SABER_BLUE:
		glow = blueSaberGlowShader;
		blade = unstableRedSaberCoreShader;
		VectorSet(rgb, 0.2f, 0.4f, 1.0f);
		break;
	case SABER_PURPLE:
		glow = purpleSaberGlowShader;
		blade = unstableRedSaberCoreShader;
		VectorSet(rgb, 0.9f, 0.2f, 1.0f);
		break;
#ifdef SP_GAME
	case SABER_WHITE:
	case SABER_RGB:
#else
	case SABER_LIME:
		glow = limeSaberGlowShader;
		blade = unstableRedSaberCoreShader;
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
		break;
	case SABER_RGB:
	{
		int i = 0;
		if (whichSaber == 0)
			VectorSet(rgb, ui_sab1_r.value, ui_sab1_g.value, ui_sab1_b.value);
		else
			VectorSet(rgb, ui_sab2_r.value, ui_sab2_g.value, ui_sab2_b.value);

		for (i = 0; i < 3; i++)
			rgb[i] /= 255;

		glow = rgbSaberGlowShader;
		blade = unstableRedSaberCoreShader;
	}
	break;
	case SABER_PIMP:
#endif
		glow = rgbSaberGlowShader;
		blade = unstableRedSaberCoreShader;
#ifndef SP_GAME
		RGB_AdjustPimpSaberColor(rgb, whichSaber);
		break;
	case SABER_WHITE:
		glow = rgbSaberGlowShader;
		blade = unstableRedSaberCoreShader;
		VectorSet(rgb, 1.0f, 1.0f, 1.0f);
#endif
		break;
	case SABER_BLACK:
		glow = blackSaberGlowShader;
		blade = blackSaberCoreShader;
		VectorSet(rgb, .0f, .0f, .0f);
		break;
#ifdef SP_GAME
	case SABER_LIME:
		glow = limeSaberGlowShader;
		blade = unstableRedSaberCoreShader;
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
#else
	case SABER_SCRIPTED:
		glow = rgbSaberGlowShader;
		blade = unstableRedSaberCoreShader;
		rgb_adjust_scipted_saber_color(rgb, whichSaber);
		break;
	case SABER_CUSTOM:
		glow = rgbSaberGlowShader;
		blade = unstableRedSaberCoreShader;
#endif
		break;
	default:
		glow = rgbSaberGlowShader;
		blade = unstableRedSaberCoreShader;
		break;
	}

#ifdef SP_GAME
	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);

	memset(&saber, 0, sizeof(refEntity_t));

	if (blade_len < lengthMax)
	{
		radiusmult = 0.5 + blade_len / lengthMax / 2;
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * ui_SFXSabersGlowSize.value;
	coreradius = (radius * 0.4f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * ui_SFXSabersCoreSize.value;
#else
	memset(&saber, 0, sizeof(refEntity_t));

	// Saber glow is it's own ref type because it uses a ton of sprites, otherwise it would eat up too many
	//	refEnts to do each glow blob individually
	saber.saberLength = blade_len;

	if (blade_len < lengthMax)
	{
		radiusmult = 1.0 + 2.0 / blade_len;		// Note this creates a curve, and length cannot be < 0.5.
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersGlowSize.value;
	coreradius = (radius * 0.4f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersCoreSize.value;

	coreradius *= 0.9f;
#endif

	{
		float angle_scale = 1.0f;
		if (blade_len - effectradius * angle_scale / 2 > 0)
		{
#ifdef SP_GAME
			float effectalpha = 0.8f;
#endif
			saber.radius = effectradius * angle_scale;
			saber.saberLength = blade_len - saber.radius / 2;
			VectorCopy(blade_muz, saber.origin);
			VectorCopy(blade_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;

#ifdef SP_GAME
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				if (whichSaber == 0)
				{
					saber.shaderRGBA[0] = ui_rgb_saber_red.integer * effectalpha;
					saber.shaderRGBA[1] = ui_rgb_saber_green.integer * effectalpha;
					saber.shaderRGBA[2] = ui_rgb_saber_blue.integer * effectalpha;
				}
				else
				{
					saber.shaderRGBA[0] = ui_rgb_saber2_red.integer * effectalpha;
					saber.shaderRGBA[1] = ui_rgb_saber2_green.integer * effectalpha;
					saber.shaderRGBA[2] = ui_rgb_saber2_blue.integer * effectalpha;
				}
			}

			DC->addRefEntityToScene(&saber);
#else
			if (color != SABER_RGB)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			else
			{
				int i1 = 0;
				for (i1 = 0; i1 < 3; i1++)
					saber.shaderRGBA[i1] = rgb[i1] * 255;
				saber.shaderRGBA[3] = 255;
			}

			trap->R_AddRefEntityToScene(&saber);
#endif
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;

		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

#ifdef SP_GAME
		DC->addRefEntityToScene(&saber);
		DC->addRefEntityToScene(&saber);
	}
}

static void UI_DoCustomSaber(vec3_t blade_muz, vec3_t blade_dir, float lengthMax, float radius, saber_colors_t color,
	int whichSaber)
{
	vec3_t mid;
	float radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f;
	float blade_len = 0.0f;

	qhandle_t glow = 0, blade = 0;
	refEntity_t saber;

	blade_len = lengthMax;

	if (blade_len < 0.5f)
	{
		return;
	}
#else
		trap->R_AddRefEntityToScene(&saber);
		trap->R_AddRefEntityToScene(&saber);
	}
}

static void UI_DoCustomSaber(vec3_t blade_muz, vec3_t blade_dir, float blade_len, float lengthMax, float radius, saber_colors_t color, int whichSaber)
{
	vec3_t	    mid = { 0 }, rgb = { 1,1,1 };
	qhandle_t	glow = 0, blade = 0;
	refEntity_t saber = { 0 };
	float	    radiusmult = 0.0f, effectradius = 0.0f, coreradius = 0.0f;

	if (blade_len < 0.5f)
	{
		return;
	}

	// Find the midpoint of the saber for lighting purposes
	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);
#endif

	switch (color)
	{
	case SABER_RED:
		glow = redSaberGlowShader;
		blade = ep3SaberCoreShader;
#ifndef SP_GAME
		VectorSet(rgb, 1.0f, 0.2f, 0.2f);
#endif
		break;
	case SABER_ORANGE:
		glow = orangeSaberGlowShader;
		blade = ep3SaberCoreShader;
#ifndef SP_GAME
		VectorSet(rgb, 1.0f, 0.5f, 0.1f);
#endif
		break;
	case SABER_YELLOW:
		glow = yellowSaberGlowShader;
		blade = ep3SaberCoreShader;
#ifndef SP_GAME
		VectorSet(rgb, 1.0f, 1.0f, 0.2f);
#endif
		break;
	case SABER_GREEN:
		glow = greenSaberGlowShader;
		blade = ep3SaberCoreShader;
#ifndef SP_GAME
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
#endif
		break;
	case SABER_BLUE:
		glow = blueSaberGlowShader;
		blade = ep3SaberCoreShader;
#ifndef SP_GAME
		VectorSet(rgb, 0.2f, 0.4f, 1.0f);
#endif
		break;
	case SABER_PURPLE:
		glow = purpleSaberGlowShader;
		blade = ep3SaberCoreShader;
#ifndef SP_GAME
		VectorSet(rgb, 0.9f, 0.2f, 1.0f);
#endif
		break;
	case SABER_LIME:
		glow = limeSaberGlowShader;
		blade = ep3SaberCoreShader;
#ifdef SP_GAME
		break;
	case SABER_RGB:
#else
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
		break;
	case SABER_RGB:
	{
		int i = 0;
		if (whichSaber == 0)
			VectorSet(rgb, ui_sab1_r.value, ui_sab1_g.value, ui_sab1_b.value);
		else
			VectorSet(rgb, ui_sab2_r.value, ui_sab2_g.value, ui_sab2_b.value);

		for (i = 0; i < 3; i++)
			rgb[i] /= 255;
#endif
		glow = rgbSaberGlowShader;
		blade = ep3SaberCoreShader;
#ifndef SP_GAME
	}
#endif
		break;
	case SABER_PIMP:
		glow = rgbSaberGlowShader;
		blade = ep3SaberCoreShader;
#ifndef SP_GAME
		RGB_AdjustPimpSaberColor(rgb, whichSaber);
#endif
		break;
	case SABER_WHITE:
		glow = rgbSaberGlowShader;
		blade = ep3SaberCoreShader;
#ifndef SP_GAME
		VectorSet(rgb, 1.0f, 1.0f, 1.0f);
#endif
		break;
	case SABER_BLACK:
		glow = blackSaberGlowShader;
		blade = blackSaberCoreShader;
#ifndef SP_GAME
		VectorSet(rgb, .0f, .0f, .0f);
#endif
		break;
	case SABER_SCRIPTED:
		glow = rgbSaberGlowShader;
		blade = ep3SaberCoreShader;
#ifndef SP_GAME
		rgb_adjust_scipted_saber_color(rgb, whichSaber);
#endif
		break;
	case SABER_CUSTOM:
		glow = rgbSaberGlowShader;
		blade = ep3SaberCoreShader;
		break;
	default:
		glow = rgbSaberGlowShader;
		blade = ep3SaberCoreShader;
		break;
	}

#ifdef SP_GAME
	VectorMA(blade_muz, blade_len * 0.5f, blade_dir, mid);

	memset(&saber, 0, sizeof(refEntity_t));

	if (blade_len < lengthMax)
	{
		radiusmult = 0.5 + blade_len / lengthMax / 2;
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * ui_SFXSabersGlowSizeCSM.value;
	coreradius = (radius * 0.4f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * ui_SFXSabersCoreSizeCSM.value;
#else
	memset(&saber, 0, sizeof(refEntity_t));

	// Saber glow is it's own ref type because it uses a ton of sprites, otherwise it would eat up too many
	//	refEnts to do each glow blob individually
	saber.saberLength = blade_len;

	if (blade_len < lengthMax)
	{
		radiusmult = 1.0 + 2.0 / blade_len;		// Note this creates a curve, and length cannot be < 0.5.
	}
	else
	{
		radiusmult = 1.0;
	}

	effectradius = (radius * 1.6f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersGlowSizeCSM.value;
	coreradius = (radius * 0.4f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersCoreSizeCSM.value;

	coreradius *= 0.9f;
#endif

	{
		float angle_scale = 1.0f;
		if (blade_len - effectradius * angle_scale / 2 > 0)
		{
#ifdef SP_GAME
			float effectalpha = 0.8f;
#endif
			saber.radius = effectradius * angle_scale;
			saber.saberLength = blade_len - saber.radius / 2;
			VectorCopy(blade_muz, saber.origin);
			VectorCopy(blade_dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;

#ifdef SP_GAME
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				if (whichSaber == 0)
				{
					saber.shaderRGBA[0] = ui_rgb_saber_red.integer * effectalpha;
					saber.shaderRGBA[1] = ui_rgb_saber_green.integer * effectalpha;
					saber.shaderRGBA[2] = ui_rgb_saber_blue.integer * effectalpha;
				}
				else
				{
					saber.shaderRGBA[0] = ui_rgb_saber2_red.integer * effectalpha;
					saber.shaderRGBA[1] = ui_rgb_saber2_green.integer * effectalpha;
					saber.shaderRGBA[2] = ui_rgb_saber2_blue.integer * effectalpha;
				}
			}

			DC->addRefEntityToScene(&saber);
#else
			if (color != SABER_RGB)
				saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;
			else
			{
				int i1 = 0;
				for (i1 = 0; i1 < 3; i1++)
					saber.shaderRGBA[i1] = rgb[i1] * 255;
				saber.shaderRGBA[3] = 255;
			}

			trap->R_AddRefEntityToScene(&saber);
#endif
		}

		// Do the hot core
		VectorMA(blade_muz, blade_len, blade_dir, saber.origin);
		VectorMA(blade_muz, -1, blade_dir, saber.oldorigin);

		saber.customShader = blade;

		saber.reType = RT_LINE;

		saber.radius = coreradius;

		saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
		saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

#ifdef SP_GAME
		DC->addRefEntityToScene(&saber);
		DC->addRefEntityToScene(&saber);
#else
		trap->R_AddRefEntityToScene(&saber);
		trap->R_AddRefEntityToScene(&saber);
#endif
	}
}

static void UI_DoSaber(vec3_t origin, vec3_t dir, float length, float lengthMax, float radius, saber_colors_t color,
	int whichSaber)
{
#ifdef SP_GAME
	vec3_t mid, rgb = { 1, 1, 1 };
	qhandle_t blade = 0, glow = 0;
	refEntity_t saber;
	float radiusmult = 0.0f;
	float radiusRange = 0.0f;
	float radiusStart = 0.0f;
#else
	vec3_t		mid = { 0 }, rgb = { 1,1,1 };
	qhandle_t	blade = 0, glow = 0;
	refEntity_t saber = { 0 };
	float radiusmult = 0.0f;
#endif

	if (length < 0.5f)
	{
		// if the thing is so short, just forget even adding me.
		return;
	}

	// Find the midpoint of the saber for lighting purposes
	VectorMA(origin, length * 0.5f, dir, mid);

	switch (color)
	{
	case SABER_RED:
		glow = redSaberGlowShader;
		blade = redSaberCoreShader;
		VectorSet(rgb, 1.0f, 0.2f, 0.2f);
		break;
	case SABER_ORANGE:
		glow = orangeSaberGlowShader;
		blade = orangeSaberCoreShader;
		VectorSet(rgb, 1.0f, 0.5f, 0.1f);
		break;
	case SABER_YELLOW:
		glow = yellowSaberGlowShader;
		blade = yellowSaberCoreShader;
		VectorSet(rgb, 1.0f, 1.0f, 0.2f);
		break;
	case SABER_GREEN:
		glow = greenSaberGlowShader;
		blade = greenSaberCoreShader;
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
		break;
	case SABER_BLUE:
		glow = blueSaberGlowShader;
		blade = blueSaberCoreShader;
		VectorSet(rgb, 0.2f, 0.4f, 1.0f);
		break;
	case SABER_PURPLE:
		glow = purpleSaberGlowShader;
		blade = purpleSaberCoreShader;
		VectorSet(rgb, 0.9f, 0.2f, 1.0f);
		break;
	case SABER_LIME:
		glow = limeSaberGlowShader;
		blade = limeSaberCoreShader;
		VectorSet(rgb, 0.2f, 1.0f, 0.2f);
		break;
	case SABER_RGB:
	{
		int i = 0;
#ifdef SP_GAME
		if (whichSaber == 0)
			VectorSet(rgb, ui_rgb_saber_red.integer, ui_rgb_saber_green.integer, ui_rgb_saber_blue.integer);
		else
			VectorSet(rgb, ui_rgb_saber2_red.integer, ui_rgb_saber2_green.integer, ui_rgb_saber2_blue.integer);
#else
		if (whichSaber == 0)
			VectorSet(rgb, ui_sab1_r.value, ui_sab1_g.value, ui_sab1_b.value);
		else
			VectorSet(rgb, ui_sab2_r.value, ui_sab2_g.value, ui_sab2_b.value);
#endif

		for (i = 0; i < 3; i++)
			rgb[i] /= 255;

		glow = rgbSaberGlowShader;
		blade = rgbSaberCoreShader;
	}
	break;
	case SABER_PIMP:
		glow = rgbSaberGlowShader;
		blade = rgbSaberCoreShader;
		break;
	case SABER_WHITE:
		glow = rgbSaberGlowShader;
		blade = rgbSaberCoreShader;
		VectorSet(rgb, 1.0f, 1.0f, 1.0f);
		break;
	case SABER_BLACK:
		glow = blackSaberGlowShader;
		blade = blackSaberCoreShader;
		VectorSet(rgb, .0f, .0f, .0f);
		break;
	case SABER_SCRIPTED:
		glow = rgbSaberGlowShader;
		blade = rgbSaberCoreShader;
		rgb_adjust_scipted_saber_color(rgb, whichSaber);
		break;
	case SABER_CUSTOM:
		glow = rgbSaberGlowShader;
		blade = rgbSaberCoreShader;
		rgb_adjust_scipted_saber_color(rgb, whichSaber);
		break;
	default:
		glow = blueSaberGlowShader;
		blade = blueSaberCoreShader;
		VectorSet(rgb, 0.2f, 0.4f, 1.0f);
		break;
	}

	memset(&saber, 0, sizeof(refEntity_t));

	saber.saberLength = length;

	if (length < lengthMax)
	{
		radiusmult = 1.0 + 2.0 / length; // Note this creates a curve, and length cannot be < 0.5.
	}
	else
	{
		radiusmult = 1.0;
	}

#ifdef SP_GAME
	float effectradius = (radius * 1.6f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * ui_SFXSabersGlowSize.value;

	float coreradius = (radius * 0.4f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * ui_SFXSabersCoreSize.value;

	// Main glow
	{
		constexpr float effectalpha = 0.8f;
#else
	float effectradius = (radius * 1.6f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersGlowSize.value;

	float coreradius = (radius * 0.4f + Q_flrand(-1.0f, 1.0f) * 0.1f) * radiusmult * cg_SFXSabersCoreSize.value;

	// Main glow
	{
		float effectalpha = 0.8f;
#endif

		if (length - effectradius / 2.0f > 0.0f)
		{
			saber.radius = effectradius;
			saber.saberLength = length - saber.radius / 2.0f;
			VectorCopy(origin, saber.origin);
			VectorCopy(dir, saber.axis[0]);
			saber.reType = RT_SABER_GLOW;
			saber.customShader = glow;
			saber.shaderRGBA[0] = 0xff * effectalpha;
			saber.shaderRGBA[1] = 0xff * effectalpha;
			saber.shaderRGBA[2] = 0xff * effectalpha;
			saber.shaderRGBA[3] = 0xff * effectalpha;

			if (color >= SABER_RGB)
			{
				if (whichSaber == 0)
				{
#ifdef SP_GAME
					saber.shaderRGBA[0] = ui_rgb_saber_red.integer * effectalpha;
					saber.shaderRGBA[1] = ui_rgb_saber_green.integer * effectalpha;
					saber.shaderRGBA[2] = ui_rgb_saber_blue.integer * effectalpha;
				}
				else
				{
					saber.shaderRGBA[0] = ui_rgb_saber2_red.integer * effectalpha;
					saber.shaderRGBA[1] = ui_rgb_saber2_green.integer * effectalpha;
					saber.shaderRGBA[2] = ui_rgb_saber2_blue.integer * effectalpha;
				}
			}

			DC->addRefEntityToScene(&saber);
#else
					saber.shaderRGBA[0] = ui_sab1_r.integer * effectalpha;
					saber.shaderRGBA[1] = ui_sab1_g.integer * effectalpha;
					saber.shaderRGBA[2] = ui_sab1_b.integer * effectalpha;
				}
				else
				{
					saber.shaderRGBA[0] = ui_sab2_r.integer * effectalpha;
					saber.shaderRGBA[1] = ui_sab2_g.integer * effectalpha;
					saber.shaderRGBA[2] = ui_sab2_b.integer * effectalpha;
				}
			}

			trap->R_AddRefEntityToScene(&saber);
#endif
		}
	}

	// Hot core
	VectorMA(origin, length, dir, saber.origin);
	VectorMA(origin, -1.0f, dir, saber.oldorigin);

	saber.customShader = blade;
	saber.reType = RT_LINE;
	saber.radius = coreradius;
	saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
	saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

#ifdef SP_GAME
	DC->addRefEntityToScene(&saber);
#else
	trap->R_AddRefEntityToScene(&saber);
#endif

	if (color != SABER_RGB)
	{
		return;
	}

	saber.customShader = rgbSaberCoreShader;
	saber.reType = RT_LINE;
	saber.radius = coreradius;
	saber.shaderTexCoord[0] = saber.shaderTexCoord[1] = 1.0f;
	saber.shaderRGBA[0] = saber.shaderRGBA[1] = saber.shaderRGBA[2] = saber.shaderRGBA[3] = 0xff;

#ifdef SP_GAME
	DC->addRefEntityToScene(&saber);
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
	if (!Q_stricmp(name, "custom"))
	{
		return SABER_CUSTOM;
	}
	if (!Q_stricmp(name, "lime"))
	{
		return SABER_LIME;
	}
	if (!Q_stricmp(name, "random"))
	{
		return static_cast<saber_colors_t>(Q_irand(SABER_ORANGE, SABER_PURPLE));
	}
	float colors[3];
	Q_parseSaberColor(name, colors);
	int colourArray[3]{};
	for (int i = 0; i < 3; i++)
	{
		colourArray[i] = static_cast<int>(colors[i] * 255);
	}
	return static_cast<saber_colors_t>(colourArray[0] + (colourArray[1] << 8) + (colourArray[2] << 16) + (1 << 24));
}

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
}

static void UI_SaberDrawBlade(itemDef_t* item, const char* saber_name, int saberModel, saberType_t saberType, vec3_t origin,
	float curYaw, int bladeNum)
{
	char bladeColorString[MAX_QPATH];
	vec3_t angles = { 0 };
	int whichSaber = 0;
	int snum = 0;

	if (item->flags & (ITF_ISANYSABER) && item->flags & ITF_ISCHARACTER)
	{
		//it's bolted to a dude!
		angles[YAW] = curYaw;
	}
	else
	{
		angles[PITCH] = curYaw;
		angles[ROLL] = 90;
	}

	if (saberModel >= item->ghoul2.size())
	{
		//uhh... invalid index!
		return;
	}
#else
	trap->R_AddRefEntityToScene(&saber);
}

static void UI_SaberDrawBlade(itemDef_t* item, const char* saber_name, int saberModel, saberType_t saberType, vec3_t origin, vec3_t angles, int bladeNum)
{
	char bladeColorString[MAX_QPATH] = { 0 };
	vec3_t	bladeOrigin = { 0 };
	matrix3_t	axis = { 0 };
	mdxaBone_t	boltMatrix = { 0 };
	qboolean tagHack = qfalse;
	int snum = 0;

	memset(axis, 0, sizeof axis);
#endif

	if (item->flags & ITF_ISSABER && saberModel < 2)
	{
#ifdef SP_GAME
		whichSaber = 0;
		snum = 0;
		DC->getCVarString("ui_saber_color", bladeColorString, sizeof bladeColorString);
	}
	else
	{
		whichSaber = 1;
		snum = 1;
		DC->getCVarString("ui_saber2_color", bladeColorString, sizeof bladeColorString);
#else
		snum = 0;
		trap->Cvar_VariableStringBuffer("ui_saber_color", bladeColorString, sizeof bladeColorString);
	}
	else
	{
		snum = 1;
		trap->Cvar_VariableStringBuffer("ui_saber2_color", bladeColorString, sizeof bladeColorString);
	}

	if (!trap->G2API_HasGhoul2ModelOnIndex(&item->ghoul2, saberModel))
	{//invalid index!
		return;
#endif
	}
	const saber_colors_t bladeColor = TranslateSaberColor(bladeColorString);

	const float bladeLength = UI_SaberBladeLengthForSaber(saber_name, bladeNum);
	const float bladeRadius = UI_SaberBladeRadiusForSaber(saber_name, bladeNum);
#ifdef SP_GAME
	vec3_t bladeOrigin = { 0 };
	vec3_t axis[3] = {};
	mdxaBone_t boltMatrix;
	qboolean tagHack = qfalse;
#endif

	const char* tagName = va("*blade%d", bladeNum + 1);
#ifdef SP_GAME
	int bolt = DC->g2_AddBolt(&item->ghoul2[saberModel], tagName);

	if (bolt == -1)
	{
		tagHack = qtrue;
		//hmm, just fall back to the most basic tag (this will also make it work with pre-JKA saber models
		bolt = DC->g2_AddBolt(&item->ghoul2[saberModel], "*flash");
#else
	int bolt = trap->G2API_AddBolt(item->ghoul2, saberModel, tagName);

	if (bolt == -1)
	{
		tagHack = qtrue;
		//hmm, just fall back to the most basic tag (this will also make it work with pre-JKA saber models
		bolt = trap->G2API_AddBolt(item->ghoul2, saberModel, "*flash");
#endif
		if (bolt == -1)
		{//no tag_flash either?!!
			//no tag_flash either?!!
			bolt = 0;
		}
	}

#ifdef SP_GAME
	DC->g2_GetBoltMatrix(item->ghoul2, saberModel, bolt, &boltMatrix, angles, origin, uiInfo.uiDC.realTime, nullptr,
		vec3_origin); //NULL was cgs.model_draw

	// work the matrix axis stuff into the original axis and origins used.
	DC->g2_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, bladeOrigin);
	DC->g2_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_X, axis[0]);
	//front (was NEGATIVE_Y, but the md3->glm exporter screws up this tag somethin' awful)
	DC->g2_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Y, axis[1]); //right
	DC->g2_GiveMeVectorFromMatrix(boltMatrix, POSITIVE_Z, axis[2]); //up

	const float scale = DC->xscale;

	if (tagHack)
	{
		switch (saberType)
		{
		case SABER_SINGLE:
		case SABER_DAGGER:
		case SABER_LANCE:
#else
	trap->G2API_GetBoltMatrix(item->ghoul2, saberModel, bolt, &boltMatrix, angles, origin, uiInfo.uiDC.realTime, NULL, vec3_origin);//NULL was cgs.model_draw

	// work the matrix axis stuff into the original axis and origins used.
	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, bladeOrigin);
	BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, axis[0]);//front (was NEGATIVE_Y, but the md3->glm exporter screws up this tag somethin' awful)
	//		...changed this back to NEGATIVE_Y
	BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_X, axis[1]);//right ... and changed this to NEGATIVE_X
	BG_GiveMeVectorFromMatrix(&boltMatrix, POSITIVE_Z, axis[2]);//up

	// Where do I get scale from?

	if (tagHack)
	{
		const float scale = 1.0f;
		switch (saberType)
		{
		case SABER_SINGLE:
#endif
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
#ifndef SP_GAME
			VectorMA(bladeOrigin, scale, axis[0], bladeOrigin);
			break;
		case SABER_DAGGER:
		case SABER_LANCE:
#endif
			break;
		case SABER_STAFF:
			// custom added sabers for specific models
		case SABER_STAFF_MAUL:
		case SABER_STAFF_ELECTROSTAFF:
			//Misc added sabers
		case SABER_STAFF_UNSTABLE:
		case SABER_STAFF_THIN:
		case SABER_STAFF_SFX:
#ifndef SP_GAME
			if (bladeNum == 0)
			{
				VectorMA(bladeOrigin, 12 * scale, axis[0], bladeOrigin);
			}
#endif
			if (bladeNum == 1)
			{
				VectorScale(axis[0], -1, axis[0]);
#ifdef SP_GAME
				VectorMA(bladeOrigin, 16 * scale, axis[0], bladeOrigin);
#else
				VectorMA(bladeOrigin, 12 * scale, axis[0], bladeOrigin);
#endif
			}
			break;
		case SABER_BROAD:
			if (bladeNum == 0)
			{
				VectorMA(bladeOrigin, -1 * scale, axis[1], bladeOrigin);
			}
			else if (bladeNum == 1)
			{
				VectorMA(bladeOrigin, 1 * scale, axis[1], bladeOrigin);
			}
			break;
		case SABER_PRONG:
			if (bladeNum == 0)
			{
				VectorMA(bladeOrigin, -3 * scale, axis[1], bladeOrigin);
			}
			else if (bladeNum == 1)
			{
				VectorMA(bladeOrigin, 3 * scale, axis[1], bladeOrigin);
			}
			break;
		case SABER_ARC:
			VectorSubtract(axis[1], axis[2], axis[1]);
			VectorNormalize(axis[1]);
			switch (bladeNum)
			{
			case 0:
				VectorMA(bladeOrigin, 8 * scale, axis[0], bladeOrigin);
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
				VectorMA(bladeOrigin, -8 * scale, axis[0], bladeOrigin);
				VectorScale(axis[0], -0.25f, axis[0]);
				VectorScale(axis[1], 0.75f, axis[1]);
				VectorAdd(axis[0], axis[1], axis[0]);
				break;
			case 3:
				VectorMA(bladeOrigin, -16 * scale, axis[0], bladeOrigin);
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
				VectorMA(bladeOrigin, -3 * scale, axis[1], bladeOrigin);
			}
			else if (bladeNum == 2)
			{
				VectorMA(bladeOrigin, 3 * scale, axis[1], bladeOrigin);
			}
			break;
		case SABER_CLAW:
			switch (bladeNum)
			{
			case 0:
				VectorMA(bladeOrigin, 2 * scale, axis[0], bladeOrigin);
				VectorMA(bladeOrigin, 2 * scale, axis[2], bladeOrigin);
				break;
			case 1:
				VectorMA(bladeOrigin, 2 * scale, axis[0], bladeOrigin);
				VectorMA(bladeOrigin, 2 * scale, axis[2], bladeOrigin);
				VectorMA(bladeOrigin, 2 * scale, axis[1], bladeOrigin);
				break;
			case 2:
				VectorMA(bladeOrigin, 2 * scale, axis[0], bladeOrigin);
				VectorMA(bladeOrigin, 2 * scale, axis[2], bladeOrigin);
				VectorMA(bladeOrigin, -2 * scale, axis[1], bladeOrigin);
				break;
			default:;
			}
			break;
		case SABER_STAR:
			switch (bladeNum)
			{
			case 0:
				VectorMA(bladeOrigin, 8 * scale, axis[0], bladeOrigin);
				break;
			case 1:
				VectorScale(axis[0], 0.33f, axis[0]);
				VectorScale(axis[2], 0.67f, axis[2]);
				VectorAdd(axis[0], axis[2], axis[0]);
				VectorMA(bladeOrigin, 8 * scale, axis[0], bladeOrigin);
				break;
			case 2:
				VectorScale(axis[0], -0.33f, axis[0]);
				VectorScale(axis[2], 0.67f, axis[2]);
				VectorAdd(axis[0], axis[2], axis[0]);
				VectorMA(bladeOrigin, 8 * scale, axis[0], bladeOrigin);
				break;
			case 3:
				VectorScale(axis[0], -1, axis[0]);
				VectorMA(bladeOrigin, 8 * scale, axis[0], bladeOrigin);
				break;
			case 4:
				VectorScale(axis[0], -0.33f, axis[0]);
				VectorScale(axis[2], -0.67f, axis[2]);
				VectorAdd(axis[0], axis[2], axis[0]);
				VectorMA(bladeOrigin, 8 * scale, axis[0], bladeOrigin);
				break;
			case 5:
				VectorScale(axis[0], 0.33f, axis[0]);
				VectorScale(axis[2], -0.67f, axis[2]);
				VectorAdd(axis[0], axis[2], axis[0]);
				VectorMA(bladeOrigin, 8 * scale, axis[0], bladeOrigin);
				break;
			default:;
			}
			break;
		case SABER_TRIDENT:
			switch (bladeNum)
			{
			case 0:
				VectorMA(bladeOrigin, 24 * scale, axis[0], bladeOrigin);
				break;
			case 1:
				VectorMA(bladeOrigin, -6 * scale, axis[1], bladeOrigin);
				VectorMA(bladeOrigin, 24 * scale, axis[0], bladeOrigin);
				break;
			case 2:
				VectorMA(bladeOrigin, 6 * scale, axis[1], bladeOrigin);
				VectorMA(bladeOrigin, 24 * scale, axis[0], bladeOrigin);
				break;
			case 3:
				VectorMA(bladeOrigin, -32 * scale, axis[0], bladeOrigin);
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
	if (saberType == SABER_SITH_SWORD)
	{//draw no blade
		//draw no blade
		return;
	}

#ifdef SP_GAME
	if (ui_SFXSabers.integer < 1)
	{
#else
	if (cg_SFXSabers.integer < 1)
	{// Draw the Raven blade.
#endif
		// Draw the Raven blade.
		if (saberType == SABER_UNSTABLE || saberType == SABER_STAFF_UNSTABLE || saberType == SABER_SINGLE_KYLO_REN)
		{
#ifdef SP_GAME
			UI_DoTFASaber(bladeOrigin, axis[0], bladeLength, bladeRadius, bladeColor, whichSaber);
		}
		else
		{
			UI_DoSaber(bladeOrigin, axis[0], bladeLength, bladeLength, bladeRadius, bladeColor, whichSaber);
		}
	}
	else if (saberType != SABER_SITH_SWORD)
	{
		switch (ui_SFXSabers.integer)
		{
#else
			UI_DoTFASaber(bladeOrigin, axis[0], bladeLength, bladeLength, bladeRadius, bladeColor, snum);
		}
		else
		{
			UI_DoSaber(bladeOrigin, axis[0], bladeLength, bladeLength, bladeRadius, bladeColor, snum);
		}
	}
	else if (saberType != SABER_SITH_SWORD)
	{
		switch (cg_SFXSabers.integer)
		{
#endif
		case 1:
			if (saberType == SABER_UNSTABLE || saberType == SABER_STAFF_UNSTABLE || saberType == SABER_SINGLE_KYLO_REN)
			{
#ifdef SP_GAME
				UI_DoTFASaber(bladeOrigin, axis[0], bladeLength, bladeRadius, bladeColor, whichSaber);
			}
			else
			{
				UI_DoBattlefrontSaber(bladeOrigin, axis[0], bladeLength, bladeRadius, bladeColor, whichSaber);
#else
				UI_DoTFASaber(bladeOrigin, axis[0], bladeLength, bladeLength, bladeRadius, bladeColor, snum);
			}
			else
			{
				UI_DobattlefrontSaber(bladeOrigin, axis[0], bladeLength, bladeLength, bladeRadius, bladeColor, snum);
#endif
			}
			break;
		case 2:
			if (saberType == SABER_UNSTABLE || saberType == SABER_STAFF_UNSTABLE || saberType == SABER_SINGLE_KYLO_REN)
			{
#ifdef SP_GAME
				UI_DoTFASaber(bladeOrigin, axis[0], bladeLength, bladeRadius, bladeColor, whichSaber);
			}
			else
			{
				UI_DoSFXSaber(bladeOrigin, axis[0], bladeLength, bladeRadius, bladeColor, whichSaber);
#else
				UI_DoTFASaber(bladeOrigin, axis[0], bladeLength, bladeLength, bladeRadius, bladeColor, snum);
			}
			else
			{
				UI_DoSFXSaber(bladeOrigin, axis[0], bladeLength, bladeLength, bladeRadius, bladeColor, snum);
#endif
			}
			break;
		case 3:
			if (saberType == SABER_UNSTABLE || saberType == SABER_STAFF_UNSTABLE || saberType == SABER_SINGLE_KYLO_REN)
			{
#ifdef SP_GAME
				UI_DoTFASaber(bladeOrigin, axis[0], bladeLength, bladeRadius, bladeColor, whichSaber);
			}
			else
			{
				UI_DoEp1Saber(bladeOrigin, axis[0], bladeLength, bladeRadius, bladeColor, whichSaber);
#else
				UI_DoTFASaber(bladeOrigin, axis[0], bladeLength, bladeLength, bladeRadius, bladeColor, snum);
			}
			else
			{
				UI_DoEp1Saber(bladeOrigin, axis[0], bladeLength, bladeLength, bladeRadius, bladeColor, snum);
#endif
			}
			break;
		case 4:
			if (saberType == SABER_UNSTABLE || saberType == SABER_STAFF_UNSTABLE || saberType == SABER_SINGLE_KYLO_REN)
			{
#ifdef SP_GAME
				UI_DoTFASaber(bladeOrigin, axis[0], bladeLength, bladeRadius, bladeColor, whichSaber);
			}
			else
			{
				UI_DoEp2Saber(bladeOrigin, axis[0], bladeLength, bladeRadius, bladeColor, whichSaber);
#else
				UI_DoTFASaber(bladeOrigin, axis[0], bladeLength, bladeLength, bladeRadius, bladeColor, snum);
			}
			else
			{
				UI_DoEp2Saber(bladeOrigin, axis[0], bladeLength, bladeLength, bladeRadius, bladeColor, snum);
#endif
			}
			break;
		case 5:
			if (saberType == SABER_UNSTABLE || saberType == SABER_STAFF_UNSTABLE || saberType == SABER_SINGLE_KYLO_REN)
			{
#ifdef SP_GAME
				UI_DoTFASaber(bladeOrigin, axis[0], bladeLength, bladeRadius, bladeColor, whichSaber);
			}
			else
			{
				UI_DoEp3Saber(bladeOrigin, axis[0], bladeLength, bladeRadius, bladeColor, whichSaber);
#else
				UI_DoTFASaber(bladeOrigin, axis[0], bladeLength, bladeLength, bladeRadius, bladeColor, snum);
			}
			else
			{
				UI_DoEp3Saber(bladeOrigin, axis[0], bladeLength, bladeLength, bladeRadius, bladeColor, snum);
#endif
			}
			break;
		case 6:
			if (saberType == SABER_UNSTABLE || saberType == SABER_STAFF_UNSTABLE || saberType == SABER_SINGLE_KYLO_REN)
			{
#ifdef SP_GAME
				UI_DoTFASaber(bladeOrigin, axis[0], bladeLength, bladeRadius, bladeColor, whichSaber);
			}
			else
			{
				UI_DoOTSaber(bladeOrigin, axis[0], bladeLength, bladeRadius, bladeColor, whichSaber);
#else
				UI_DoTFASaber(bladeOrigin, axis[0], bladeLength, bladeLength, bladeRadius, bladeColor, snum);
			}
			else
			{
				UI_DoOTSaber(bladeOrigin, axis[0], bladeLength, bladeLength, bladeRadius, bladeColor, snum);
#endif
			}
			break;
		case 7:
			if (saberType == SABER_UNSTABLE || saberType == SABER_STAFF_UNSTABLE || saberType == SABER_SINGLE_KYLO_REN)
			{
#ifdef SP_GAME
				UI_DoTFASaber(bladeOrigin, axis[0], bladeLength, bladeRadius, bladeColor, whichSaber);
			}
			else
			{
				UI_DoTFASaber(bladeOrigin, axis[0], bladeLength, bladeRadius, bladeColor, whichSaber);
#else
				UI_DoTFASaber(bladeOrigin, axis[0], bladeLength, bladeLength, bladeRadius, bladeColor, snum);
			}
			else
			{
				UI_DoTFASaber(bladeOrigin, axis[0], bladeLength, bladeLength, bladeRadius, bladeColor, snum);
#endif
			}
			break;
		case 8:
			if (saberType == SABER_UNSTABLE || saberType == SABER_STAFF_UNSTABLE || saberType == SABER_SINGLE_KYLO_REN)
			{
#ifdef SP_GAME
				UI_DoTFASaber(bladeOrigin, axis[0], bladeLength, bladeRadius, bladeColor, whichSaber);
			}
			else
			{
				UI_DoCustomSaber(bladeOrigin, axis[0], bladeLength, bladeRadius, bladeColor, whichSaber);
			}
			break;
		default:;
		}
	}
}

extern qboolean ItemParse_asset_model_go(itemDef_t* item, const char* name);
extern qboolean ItemParse_model_g2skin_go(itemDef_t* item, const char* skinName);
#else
				UI_DoTFASaber(bladeOrigin, axis[0], bladeLength, bladeLength, bladeRadius, bladeColor, snum);
			}
			else
			{
				UI_DoCustomSaber(bladeOrigin, axis[0], bladeLength, bladeLength, bladeRadius, bladeColor, snum);
			}
			break;
		default:;
		}
	}
}

extern qboolean uiSJECharDualPreview; // ui_sjechars.c: the Select Character menu shows both NPC sabers
#endif

static void UI_GetSaberForMenu(char* saber, int saberNum)
{
	char saberTypeString[MAX_QPATH] = { 0 };
	saberType_t saberType = SABER_NONE;

	if (saberNum == 0)
	{
#ifdef SP_GAME
		DC->getCVarString("g_saber", saber, MAX_QPATH);
	}
	else
	{
		DC->getCVarString("g_saber2", saber, MAX_QPATH);
#else
		trap->Cvar_VariableStringBuffer("ui_saber", saber, MAX_QPATH);
		if (!UI_SaberValidForPlayerInMP(saber))
		{
			trap->Cvar_Set("ui_saber", DEFAULT_SABER);
			trap->Cvar_VariableStringBuffer("ui_saber", saber, MAX_QPATH);
		}
	}
	else
	{
		trap->Cvar_VariableStringBuffer("ui_saber2", saber, MAX_QPATH);
		if (!UI_SaberValidForPlayerInMP(saber))
		{
			trap->Cvar_Set("ui_saber2", DEFAULT_SABER);
			trap->Cvar_VariableStringBuffer("ui_saber2", saber, MAX_QPATH);
		}
#endif
	}
	//read this from the sabers.cfg
	UI_SaberTypeForSaber(saber, saberTypeString);
	if (saberTypeString[0])
	{
		saberType = TranslateSaberType(saberTypeString);
	}

	switch (uiInfo.movesTitleIndex)
	{
	case 0: //MD_ACROBATICS:
		break;
	case 1: //MD_SINGLE_FAST:
	case 2: //MD_SINGLE_MEDIUM:
	case 3: //MD_SINGLE_STRONG:
		if (saberType != SABER_SINGLE)
		{
#ifdef SP_GAME
			Q_strncpyz(saber, "single_1", MAX_QPATH);
#else
			Q_strncpyz(saber, "saber_1", MAX_QPATH);
#endif
		}
		break;
	case 4: //MD_DUAL_SABERS:
		if (saberType != SABER_SINGLE)
		{
#ifdef SP_GAME
			Q_strncpyz(saber, "single_1", MAX_QPATH);
#else
			Q_strncpyz(saber, "saber_1", MAX_QPATH);
#endif
		}
		break;
	case 5: //MD_SABER_STAFF:
		if (saberType == SABER_SINGLE || saberType == SABER_NONE)
		{
#ifdef SP_GAME
			Q_strncpyz(saber, "dual_1", MAX_QPATH);
		}
		break;
	default:;
	}
}

void UI_SaberDrawBlades(itemDef_t* item, vec3_t origin, float curYaw)
{
	//NOTE: only allows one saber type in view at a time
	int saberModel = 0;
	int numSabers = 1;

	if (item->flags & ITF_ISCHARACTER //hacked sabermoves sabers in character's hand
		&& uiInfo.movesTitleIndex == 4 /*MD_DUAL_SABERS*/)
	{
#else
			Q_strncpyz(saber, "staff_1", MAX_QPATH);
		}
		break;
	default:;
	}
}

void UI_SaberDrawBlades(itemDef_t* item, vec3_t origin, vec3_t curYaw)
{
	//NOTE: only allows one saber type in view at a time
	int saberModel = 0;
	int	numSabers = 1;

	if (item->flags & ITF_ISCHARACTER//hacked sabermoves sabers in character's hand
		&& (uiInfo.movesTitleIndex == 4 /*MD_DUAL_SABERS*/ || uiSJECharDualPreview))
	{
#endif
		numSabers = 2;
	}

	for (int saberNum = 0; saberNum < numSabers; saberNum++)
	{
#ifdef SP_GAME
		char saber[MAX_QPATH];
#else
		char saber[MAX_QPATH] = { 0 };
#endif
		if (item->flags & ITF_ISCHARACTER) //hacked sabermoves sabers in character's hand
		{
			UI_GetSaberForMenu(saber, saberNum);
			saberModel = saberNum + 1;
		}
		else if (item->flags & ITF_ISSABER)
		{
#ifdef SP_GAME
			DC->getCVarString("ui_saber", saber, sizeof saber);
#else
			trap->Cvar_VariableStringBuffer("ui_saber", saber, sizeof saber);
			if (!UI_SaberValidForPlayerInMP(saber))
			{
				trap->Cvar_Set("ui_saber", DEFAULT_SABER);
				trap->Cvar_VariableStringBuffer("ui_saber", saber, sizeof saber);
			}
#endif
			saberModel = 0;
		}
		else if (item->flags & ITF_ISSABER2)
		{
#ifdef SP_GAME
			DC->getCVarString("ui_saber2", saber, sizeof saber);
#else
			trap->Cvar_VariableStringBuffer("ui_saber2", saber, sizeof saber);
			if (!UI_SaberValidForPlayerInMP(saber))
			{
				trap->Cvar_Set("ui_saber2", DEFAULT_SABER);
				trap->Cvar_VariableStringBuffer("ui_saber2", saber, sizeof saber);
			}
#endif
			saberModel = 0;
		}
		else
		{
			return;
		}
		if (saber[0])
		{
			const int numBlades = UI_saber_numBladesForSaber(saber);
			if (numBlades)
			{//okay, here we go, time to draw each blade...
				//okay, here we go, time to draw each blade...
				char saberTypeString[MAX_QPATH] = { 0 };
				UI_SaberTypeForSaber(saber, saberTypeString);
				const saberType_t saberType = TranslateSaberType(saberTypeString);
				for (int curBlade = 0; curBlade < numBlades; curBlade++)
				{
					if (UI_SaberShouldDrawBlade(saber, curBlade))
					{
						UI_SaberDrawBlade(item, saber, saberModel, saberType, origin, curYaw, curBlade);
					}
				}
			}
		}
	}
}

#ifdef SP_GAME
void UI_SaberAttachToChar(itemDef_t* item)
{
	int numSabers = 1;

	if (item->ghoul2.size() > 2 && item->ghoul2[2].mModelindex >= 0)
	{
		//remove any extra models
		DC->g2_RemoveGhoul2Model(item->ghoul2, 2);
	}
	if (item->ghoul2.size() > 1 && item->ghoul2[1].mModelindex >= 0)
	{
		//remove any extra models
		DC->g2_RemoveGhoul2Model(item->ghoul2, 1);
	}

	if (uiInfo.movesTitleIndex == 4 /*MD_DUAL_SABERS*/)
	{
		numSabers = 2;
	}

	for (int saberNum = 0; saberNum < numSabers; saberNum++)
	{
		//bolt sabers
		char modelPath[MAX_QPATH];
		char saber[MAX_QPATH];

		UI_GetSaberForMenu(saber, saberNum);

		if (UI_SaberModelForSaber(saber, modelPath))
		{
			//successfully found a model
			const int g2Saber = DC->g2_InitGhoul2Model(item->ghoul2, modelPath, 0, 0, 0, 0, 0); //add the model
			if (g2Saber)
			{
				char skinPath[MAX_QPATH];
				//get the customSkin, if any (a built saber's part skins first - the saber builder)
				if (UI_CustomSaberSkin(saber, skinPath, saberNum) || UI_SaberSkinForSaber(saber, skinPath))
				{
					const int g2skin = DC->registerSkin(skinPath);
					DC->g2_SetSkin(&item->ghoul2[g2Saber], 0, g2skin);
					//this is going to set the surfs on/off matching the skin file
				}
				else
				{
					DC->g2_SetSkin(&item->ghoul2[g2Saber], -1, 0); //turn off custom skin
				}
				int boltNum = 0;
				if (saberNum == 0)
				{
					boltNum = DC->g2_AddBolt(&item->ghoul2[0], "*r_hand");
				}
				else
				{
					boltNum = DC->g2_AddBolt(&item->ghoul2[0], "*l_hand");
				}
				re.G2API_AttachG2Model(&item->ghoul2[g2Saber], &item->ghoul2[0], boltNum, 0);
			}
		}
	}
}
#else
extern qboolean UI_CustomSaberSkin(const char* saberName, char* saberSkin, int saberNum);

void UI_SaberAttachToChar(itemDef_t* item)
{
	int	numSabers = 1;

	if (trap->G2API_HasGhoul2ModelOnIndex(&item->ghoul2, 2))
	{//remove any extra models
		trap->G2API_RemoveGhoul2Model(&item->ghoul2, 2);
	}
	if (trap->G2API_HasGhoul2ModelOnIndex(&item->ghoul2, 1))
	{//remove any extra models
		trap->G2API_RemoveGhoul2Model(&item->ghoul2, 1);
	}

	if (uiInfo.movesTitleIndex == 4 /*MD_DUAL_SABERS*/ || uiSJECharDualPreview) // SJE: the Select Character menu shows both NPC sabers
	{
		numSabers = 2;
	}

	for (int saberNum = 0; saberNum < numSabers; saberNum++)
	{
		//bolt sabers
		char modelPath[MAX_QPATH] = { 0 };
		char saber[MAX_QPATH] = { 0 };

		UI_GetSaberForMenu(saber, saberNum);

		// SJE: no saber for a model without the hand bolt (creatures, droids: e.g. the Select Character preview)
		const int handBolt = trap->G2API_AddBolt(item->ghoul2, 0, saberNum == 0 ? "*r_hand" : "*l_hand");
		if (handBolt >= 0 && UI_SaberModelForSaber(saber, modelPath))
		{//successfully found a model
			const int g2Saber = trap->G2API_InitGhoul2Model(&item->ghoul2, modelPath, 0, 0, 0, 0, 0); //add the model
			if (g2Saber)
			{
				char skinPath[MAX_QPATH] = { 0 };
				int boltNum = 0;
				//get the customSkin, if any (a built hilt's parts first - the saber builder)
				if (UI_CustomSaberSkin(saber, skinPath, saberNum) || UI_SaberSkinForSaber(saber, skinPath))
				{
					const int g2skin = trap->R_RegisterSkin(skinPath);
					trap->G2API_SetSkin(item->ghoul2, g2Saber, g2skin, g2skin);//this is going to set the surfs on/off matching the skin file
				}
				else
				{
					trap->G2API_SetSkin(item->ghoul2, g2Saber, 0, 0);//turn off custom skin
				}
				if (saberNum == 0)
				{
					boltNum = trap->G2API_AddBolt(item->ghoul2, 0, "*r_hand");
				}
				else
				{
					boltNum = trap->G2API_AddBolt(item->ghoul2, 0, "*l_hand");
				}
				trap->G2API_AttachG2Model(item->ghoul2, g2Saber, item->ghoul2, boltNum, 0);
			}
		}
	}
}
#endif
