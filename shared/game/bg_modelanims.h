/*
===========================================================================
SerenityJediEngine - per-model animations ("visual variety"), shared by SP and MP

SJE 2026-12-02: a model group is the list of model folders (models/players/<folder>/) that SJE's NPC files use
for one character, found by scanning ext_data/npcs, mod_npcs, mpnpcs, jkonpcs, yavnpcs and MP/bots. pmove then asks
BG_ModelInList() to give that group its own animations. One model at a time; Kyle Katarn is the first (test).
SJE 2026-12-03: Yoda, Vader, Cal and the other MD9 characters SJE has models for (see bgModelGroups).
===========================================================================
*/
#pragma once

// Kyle Katarn: every Kyle model SJE's NPC files use, checked against SJE's models/players folders (2026-12-02)
// (munro and nullDriver also use the "kyle" model, so they count as Kyle)
static const char* const katarnmodels[] =
{
	"kyle",
	"jedi_kyle",
	"kylejk2",
	"darkkyle",
	"df2_kyle",
	NULL
};

// Luke Skywalker: every Luke model SJE's NPC files use, plus lukejka from SJE's models/players folders (2026-12-02)
// (yavnpcs/luke.npc "Luke" uses abaddon, which is not a Luke model; t_luke_rotj is textures only, no model)
static const char* const lukemodels[] =
{
	"luke",
	"luke_ceremonial",
	"lukejk2",
	"lukejka",
	NULL
};

// Yoda: every Yoda model in SJE's NPC files (t_yoda: yoda, yoda_e, yodabadguy, yodaclass, JediTrainer4) and
// models/players folders (T_Yoda, T_Yoda_MP) (2026-12-03)
static const char* const yodamodels[] =
{
	"t_yoda",
	"t_yoda_mp",
	NULL
};

// Dark Forces 2 Kyle: df2_kyle (also a Kyle model for the saber walk) gets MD9's _DF2 stances / anims (2026-12-03)
static const char* const df2models[] =
{
	"df2_kyle",
	NULL
};

// Darth Vader: every Vader model in SJE's NPC files (vadervm: darthvader, vadervm, Desann2_veng; vader_clone) (2026-12-03)
static const char* const vadermodels[] =
{
	"vadervm",
	"vader_clone",
	NULL
};

// Battle droids: battledroid (battledroid, Battle_Trooper ...) and battledroidgre (battledroidjedi ...) (2026-12-03)
static const char* const bdroidmodels[] =
{
	"battledroid",
	"battledroidgre",
	NULL
};

// General Grievous: grievous (2026-12-03)
static const char* const grievmodels[] =
{
	"grievous",
	NULL
};

// Darth Maul: darth_maul_sah (darth_maul) and rebornmaul (RebornMaul) (2026-12-03)
static const char* const maulmodels[] =
{
	"darth_maul_sah",
	"rebornmaul",
	NULL
};

// Mace Windu: windu_jm (windu, windu_e) (2026-12-03)
static const char* const macemodels[] =
{
	"windu_jm",
	NULL
};

// Jango Fett: jangoizzy and jangoizzy_jetpack (jango, jango_fettclass, jangobadguy) (2026-12-03)
static const char* const jangomodels[] =
{
	"jangoizzy",
	"jangoizzy_jetpack",
	NULL
};

// KOTOR Jedi / Sith (MD9's KOTOR style): the KOTOR 1 / 2 Jedi and Sith models in models/players (2026-12-03)
static const char* const kotormodels[] =
{
	"revan",
	"darthrevan",
	"hs_revan",
	"malak",
	"malek",
	"bastila",
	"bastilay",
	"jedi_stkotor",
	"jedi_stkotor2",
	"jedi_stkotor_afro",
	"jedi_stkotor_aliens_1",
	"jedi_stkotor_aliens_2",
	"jedi_stkotor_asian",
	"jedi_stkotor_elder",
	"jedi_stkotor_european",
	"stkotorjedi",
	"exile",
	"exilefemaledarkside",
	"exilefemaledarksideur",
	"exilefemalelightside",
	"exilefemalelightsideur",
	"exilemaledarksideur",
	"exilemalelightside",
	"exilemalelightsideur",
	"kreia",
	"atris",
	"visas",
	"nihilus",
	"sion",
	"darthsion",
	"darthtraya",
	"vrooklamar",
	"kavar",
	"zezkaiell",
	"mira",
	"vandar",
	"vandar_ghost",
	"lannik_racto",
	NULL
};

// Clone troopers (MD9's _CLO anims): every clone model in models/players (2026-12-03)
static const char* const clonemodels[] =
{
	"clone",
	"clonebacara",
	"clonebeehive",
	"clonebly",
	"cloneclassic",
	"clonecody",
	"clonecom",
	"clonecommander",
	"clonedelta",
	"cloneii",
	"clonemando",
	"cloneultarck",
	"cloneultcom",
	"cloneultima",
	"clonevneyo",
	"arcclonecommander",
	"jetclone",
	NULL
};

// Cal Kestis: every Cal model in SJE's NPC files and models/players folders (2026-12-02)
// (jedi_cal is the customisable Jedi built on Cal's model)
static const char* const calmodels[] =
{
	"cal_kestis",
	"cal_kestis_cape",
	"cal_kestis_cape2",
	"cal_kestis_cape3",
	"cal_kestis_cape4",
	"cal_kestis_cape5",
	"cal_kestis_cape6",
	"cal_kestis_cape7",
	"cal_kestis_default2",
	"cal_kestis_default3",
	"cal_kestis_default4",
	"jedi_cal",
	NULL
};

// qtrue if model is one of the folders in list. model can be a folder ("kyle"), folder/skin ("kyle/default", MP
// client->modelname) or the model path ("models/players/kyle/model.glm", SP ghoul2 mFileName); case is ignored
static QINLINE qboolean BG_ModelInList(const char* model, const char* const* list)
{
	char folder[MAX_QPATH];
	int i = 0;

	if (!model || !model[0])
	{
		return qfalse;
	}
	if (!Q_stricmpn(model, "models/players/", 15))
	{
		model += 15;
	}
	while (model[i] && model[i] != '/' && model[i] != '\\' && i < MAX_QPATH - 1)
	{
		folder[i] = model[i];
		i++;
	}
	folder[i] = '\0';

	for (i = 0; list[i]; i++)
	{
		if (!Q_stricmp(folder, list[i]))
		{
			return qtrue;
		}
	}
	return qfalse;
}

// SJE 2026-12-03: model groups and their own anims ("any anim that ends with _YODA / _VADER / _CAL ... is for that
// model"), made from SJE's anims.h: for every anim X with a version X_<group> (or MD9's X_<group> that SJE merged into
// another anim, analysis CSV 2026-12-02, e.g. MD9's BOTH_INAIR1_YODA = BOTH_INAIR1_ANI) and the MD9 ready stances
// BOTH_SABER<style>_STANCE_JKA_<group> for SJE's BOTH_SABER<style>_STANCE.
//  - anims: swapped in wherever the anim is set (SP PM_SetAnimFinal, MP BG_SetAnim) and in the saber hooks
//  - on / dual / staff / off: the moves pmove picks (PM_Footsteps) with the saber on (single / dual / staff) or off
//    (as MD9's PM_GetRunAnim / PM_GetSprintAnim and its saber-off walk)
//  - walk: the forward walk with the saber on (BG_ModelSaberWalkAnim)
// Each is only used when the model has the anim.
static const int df2_central[][2] =
{
	{ BOTH_FORCEPULL, BOTH_FORCEPULL_DF2 },
	{ BOTH_SABERDESANN_STANCE, BOTH_SABERDESANN_STANCE_JKA_DF2 },
	{ BOTH_SABERDESANN_STANCE_JKA, BOTH_SABERDESANN_STANCE_JKA_DF2 },
	{ BOTH_SABERDUAL_STANCE, BOTH_SABERDUAL_STANCE_JKA_DF2 },
	{ BOTH_SABERDUAL_STANCE_JKA, BOTH_SABERDUAL_STANCE_JKA_DF2 },
	{ BOTH_SABERFAST_STANCE, BOTH_SABERFAST_STANCE_JKA_DF2 },
	{ BOTH_SABERFAST_STANCE_JKA, BOTH_SABERFAST_STANCE_JKA_DF2 },
	{ BOTH_SABERSLOW_STANCE, BOTH_SABERSLOW_STANCE_JKA_DF2 },
	{ BOTH_SABERSLOW_STANCE_JKA, BOTH_SABERSLOW_STANCE_JKA_DF2 },
	{ BOTH_SABERSTAFF_STANCE, BOTH_SABERSTAFF_STANCE_JKA_DF2 },
	{ BOTH_SABERSTAFF_STANCE_JKA, BOTH_SABERSTAFF_STANCE_JKA_DF2 },
	{ BOTH_SABERTAVION_STANCE, BOTH_SABERTAVION_STANCE_JKA_DF2 },
	{ BOTH_STAND2IDLE1, BOTH_STAND2IDLE1_DF2 },
	{ -1, -1 }
};

static const int luke_central[][2] =
{
	{ BOTH_SABERFAST_STANCE, BOTH_SABERFAST_STANCE_JKA_LUKE },
	{ BOTH_SABERFAST_STANCE_JKA, BOTH_SABERFAST_STANCE_JKA_LUKE },
	{ BOTH_SABERSLOW_STANCE, BOTH_SABERSLOW_STANCE_JKA_LUKE },
	{ BOTH_SABERSLOW_STANCE_JKA, BOTH_SABERSLOW_STANCE_JKA_LUKE },
	{ BOTH_STAND2IDLE1, BOTH_STAND2IDLE1_LUKE },
	{ -1, -1 }
};

static const int yoda_central[][2] =
{
	{ BOTH_A1_SPECIAL, BOTH_A1_SPECIAL_YODA },
	{ BOTH_A5_BL_TR, BOTH_A1_BL_TR },
	{ BOTH_A5_BR_TL, BOTH_A1_BR_TL },
	{ BOTH_A5_TL_BR, BOTH_A1_TL_BR },
	{ BOTH_A5_TR_BL, BOTH_A1_TR_BL },
	{ BOTH_A5_T__B_, BOTH_A1_T__B_ },
	{ BOTH_A5__L__R, BOTH_A5__L__R_YODA },
	{ BOTH_A5__R__L, BOTH_A5__R__L_YODA },
	{ BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT, BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT_YODA },
	{ BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT, BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT_YODA },
	{ BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT, BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT_YODA },
	{ BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT, BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT_YODA },
	{ BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT, BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT_YODA },
	{ BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE, BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE_YODA },
	{ BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT, BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT_YODA },
	{ BOTH_FORCEPULL, BOTH_FORCEPULL_YODA },
	{ BOTH_FORCEPUSH, BOTH_FORCEPUSH_YODA },
	{ BOTH_INAIR1, BOTH_INAIR1_ANI },
	{ BOTH_JUMP1, BOTH_JUMP1_YODA },
	{ BOTH_LAND1, BOTH_LAND1_YODA },
	{ BOTH_MINDTRICK1, BOTH_MINDTRICK1_YODA },
	{ BOTH_MINDTRICK2, BOTH_MINDTRICK2_YODA },
	{ BOTH_SABERDESANN_STANCE, BOTH_SABERTAVION_STANCE_JKA_YODA },
	{ BOTH_SABERDESANN_STANCE_JKA, BOTH_SABERTAVION_STANCE_JKA_YODA },
	{ BOTH_SABERFAST_STANCE, BOTH_SABERTAVION_STANCE_JKA_YODA },
	{ BOTH_SABERFAST_STANCE_JKA, BOTH_SABERTAVION_STANCE_JKA_YODA },
	{ BOTH_SABERPULL, BOTH_SABERPULL_YODA },
	{ BOTH_SABERSLOW_STANCE, BOTH_SABERTAVION_STANCE_JKA_YODA },
	{ BOTH_SABERSLOW_STANCE_JKA, BOTH_SABERTAVION_STANCE_JKA_YODA },
	{ BOTH_SABERTAVION_STANCE, BOTH_SABERTAVION_STANCE_JKA_YODA },
	{ BOTH_SABERYODA_STANCE, BOTH_SABERTAVION_STANCE_JKA_YODA },
	{ BOTH_STAND1IDLE1, BOTH_STAND1IDLE1_YODA },
	{ BOTH_STAND1TO2, BOTH_STAND1TO2_YODA },
	{ BOTH_STAND2TO1, BOTH_STAND2TO1_YODA },
	{ BOTH_T5_BL_TR, BOTH_T5_BL_TR_YODA },
	{ BOTH_T5_BL__R, BOTH_T5_BL__R_YODA },
	{ BOTH_T5_BR_TL, BOTH_T5_BR_TL_YODA },
	{ BOTH_T5_TL_BR, BOTH_T5_TL_BR_YODA },
	{ BOTH_T5__L__R, BOTH_T5__L__R_YODA },
	{ BOTH_T5__R__L, BOTH_T5__R__L_YODA },
	{ -1, -1 }
};

static const int yoda_on[][2] =
{
	{ BOTH_RUN1, BOTH_RUN2_YODA },
	{ BOTH_RUN10, BOTH_RUN2_YODA },
	{ BOTH_RUN2, BOTH_RUN2_YODA },
	{ BOTH_RUNBACK1, BOTH_RUNBACK2_YODA },
	{ BOTH_RUNBACK2, BOTH_RUNBACK2_YODA },
	{ BOTH_SPRINT, BOTH_SPRINT_SINGLE_LIGHTSABER_YODA },
	{ BOTH_SPRINT_SABER, BOTH_SPRINT_SINGLE_LIGHTSABER_YODA },
	{ BOTH_SPRINT_SABER_MP, BOTH_SPRINT_SINGLE_LIGHTSABER_YODA },
	{ BOTH_WALKBACK1, BOTH_WALKBACK2_YODA },
	{ BOTH_WALKBACK2, BOTH_WALKBACK2_YODA },
	{ -1, -1 }
};

static const int yoda_dual[][2] =
{
	{ BOTH_RUN1, BOTH_RUN2_YODA },
	{ BOTH_RUN10, BOTH_RUN2_YODA },
	{ BOTH_RUN2, BOTH_RUN2_YODA },
	{ BOTH_RUNBACK1, BOTH_RUNBACK2_YODA },
	{ BOTH_RUNBACK2, BOTH_RUNBACK2_YODA },
	{ BOTH_SPRINT, BOTH_SPRINT_SINGLE_LIGHTSABER_YODA },
	{ BOTH_SPRINT_SABER, BOTH_SPRINT_SINGLE_LIGHTSABER_YODA },
	{ BOTH_SPRINT_SABER_MP, BOTH_SPRINT_SINGLE_LIGHTSABER_YODA },
	{ BOTH_WALKBACK1, BOTH_WALKBACK2_YODA },
	{ BOTH_WALKBACK2, BOTH_WALKBACK2_YODA },
	{ -1, -1 }
};

static const int yoda_staff[][2] =
{
	{ BOTH_RUN1, BOTH_RUN2_YODA },
	{ BOTH_RUN10, BOTH_RUN2_YODA },
	{ BOTH_RUN2, BOTH_RUN2_YODA },
	{ BOTH_RUNBACK1, BOTH_RUNBACK2_YODA },
	{ BOTH_RUNBACK2, BOTH_RUNBACK2_YODA },
	{ BOTH_SPRINT, BOTH_SPRINT_SINGLE_LIGHTSABER_YODA },
	{ BOTH_SPRINT_SABER, BOTH_SPRINT_SINGLE_LIGHTSABER_YODA },
	{ BOTH_SPRINT_SABER_MP, BOTH_SPRINT_SINGLE_LIGHTSABER_YODA },
	{ BOTH_WALKBACK1, BOTH_WALKBACK2_YODA },
	{ BOTH_WALKBACK2, BOTH_WALKBACK2_YODA },
	{ -1, -1 }
};

static const int yoda_off[][2] =
{
	{ BOTH_RUN1, BOTH_RUN1_YODA },
	{ BOTH_SPRINT, BOTH_SPRINT_BDROID },
	{ BOTH_WALK1, BOTH_WALK1_STICK_YODA },
	{ -1, -1 }
};

static const int vader_central[][2] =
{
	{ BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT, BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT_VADER },
	{ BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT, BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT_VADER },
	{ BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT, BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT_VADER },
	{ BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT, BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT_VADER },
	{ BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT, BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT_VADER },
	{ BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE, BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE_VADER },
	{ BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT, BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT_VADER },
	{ BOTH_CEILING_DROP, BOTH_CEILING_DROP_PAL },
	{ BOTH_FORCEGRIP1, BOTH_FORCEGRIP1_VADER },
	{ BOTH_FORCEJUMP1, BOTH_FORCEJUMP1_VADER },
	{ BOTH_FORCELAND1, BOTH_FORCELAND1_VADER },
	{ BOTH_FORCEPULL, BOTH_FORCEPULL_VADER },
	{ BOTH_FORCEPUSH, BOTH_FORCEPUSH_VADER },
	{ BOTH_INAIR1, BOTH_INAIR1_ANI },
	{ BOTH_JUMP1, BOTH_JUMP1_VADER },
	{ BOTH_LAND1, BOTH_LAND1_VADER },
	{ BOTH_SABERFAST_STANCE, BOTH_SABERFAST_STANCE_JKA_VADER },
	{ BOTH_SABERFAST_STANCE_JKA, BOTH_SABERFAST_STANCE_JKA_VADER },
	{ BOTH_SABERPULL, BOTH_SABERPULL_VADER },
	{ BOTH_SABERSLOW_STANCE, BOTH_SABERSLOW_STANCE_JKA_VADER },
	{ BOTH_SABERSLOW_STANCE_JKA, BOTH_SABERSLOW_STANCE_JKA_VADER },
	{ BOTH_SABERTAVION_STANCE, BOTH_SABERTAVION_STANCE_JKA_VADER },
	{ BOTH_STAND1IDLE1, BOTH_STAND1IDLE1_VADER },
	{ BOTH_STAND1TO2, BOTH_STAND1TO2_VADER },
	{ BOTH_STAND2IDLE1, BOTH_STAND2IDLE1_VADER },
	{ BOTH_STAND2TO1, BOTH_STAND2TO1_VADER },
	{ BOTH_STAND_BLOCKING_ON, BOTH_STAND_BLOCKING_ON_VADER },
	{ BOTH_STAND_BLOCKING_ON_BACK, BOTH_STAND_BLOCKING_ON_BACK_VADER },
	{ BOTH_STAND_BLOCKING_ON_FORWARD, BOTH_STAND_BLOCKING_ON_FORWARD_VADER },
	{ BOTH_STAND_BLOCKING_ON_LEFT, BOTH_STAND_BLOCKING_ON_LEFT_VADER },
	{ BOTH_STAND_BLOCKING_ON_RIGHT, BOTH_STAND_BLOCKING_ON_RIGHT_VADER },
	{ -1, -1 }
};

static const int vader_on[][2] =
{
	{ BOTH_RUN1, BOTH_RUN1_VADER },
	{ BOTH_RUN10, BOTH_RUN1_VADER },
	{ BOTH_RUN2, BOTH_RUN1_VADER },
	{ BOTH_RUNBACK1, BOTH_RUNBACK1_VADER },
	{ BOTH_RUNBACK2, BOTH_RUNBACK1_VADER },
	{ BOTH_SPRINT, BOTH_SPRINT_SINGLE_LIGHTSABER_VADER },
	{ BOTH_SPRINT_SABER, BOTH_SPRINT_SINGLE_LIGHTSABER_VADER },
	{ BOTH_SPRINT_SABER_MP, BOTH_SPRINT_SINGLE_LIGHTSABER_VADER },
	{ BOTH_VADERRUN1, BOTH_RUN1_VADER },
	{ BOTH_VADERRUN2, BOTH_RUN1_VADER },
	{ BOTH_VADERWALK1, BOTH_WALK1_VADER },
	{ BOTH_VADERWALK2, BOTH_WALK2_VADER },
	{ BOTH_WALKBACK1, BOTH_WALKBACK1_VADER },
	{ BOTH_WALKBACK2, BOTH_WALKBACK1_VADER },
	{ -1, -1 }
};

static const int vader_dual[][2] =
{
	{ BOTH_RUN1, BOTH_RUN1_VADER },
	{ BOTH_RUN10, BOTH_RUN1_VADER },
	{ BOTH_RUN2, BOTH_RUN1_VADER },
	{ BOTH_RUNBACK1, BOTH_RUNBACK1_VADER },
	{ BOTH_RUNBACK2, BOTH_RUNBACK1_VADER },
	{ BOTH_SPRINT, BOTH_SPRINT_SINGLE_LIGHTSABER_VADER },
	{ BOTH_SPRINT_SABER, BOTH_SPRINT_SINGLE_LIGHTSABER_VADER },
	{ BOTH_SPRINT_SABER_MP, BOTH_SPRINT_SINGLE_LIGHTSABER_VADER },
	{ BOTH_VADERRUN1, BOTH_RUN1_VADER },
	{ BOTH_VADERRUN2, BOTH_RUN1_VADER },
	{ BOTH_VADERWALK1, BOTH_WALK1_VADER },
	{ BOTH_VADERWALK2, BOTH_WALK2_VADER },
	{ BOTH_WALKBACK1, BOTH_WALKBACK1_VADER },
	{ BOTH_WALKBACK2, BOTH_WALKBACK1_VADER },
	{ -1, -1 }
};

static const int vader_staff[][2] =
{
	{ BOTH_RUN1, BOTH_RUN1_VADER },
	{ BOTH_RUN10, BOTH_RUN1_VADER },
	{ BOTH_RUN2, BOTH_RUN1_VADER },
	{ BOTH_RUNBACK1, BOTH_RUNBACK1_VADER },
	{ BOTH_RUNBACK2, BOTH_RUNBACK1_VADER },
	{ BOTH_SPRINT, BOTH_SPRINT_SINGLE_LIGHTSABER_VADER },
	{ BOTH_SPRINT_SABER, BOTH_SPRINT_SINGLE_LIGHTSABER_VADER },
	{ BOTH_SPRINT_SABER_MP, BOTH_SPRINT_SINGLE_LIGHTSABER_VADER },
	{ BOTH_VADERRUN1, BOTH_RUN1_VADER },
	{ BOTH_VADERRUN2, BOTH_RUN1_VADER },
	{ BOTH_VADERWALK1, BOTH_WALK1_VADER },
	{ BOTH_VADERWALK2, BOTH_WALK2_VADER },
	{ BOTH_WALKBACK1, BOTH_WALKBACK1_VADER },
	{ BOTH_WALKBACK2, BOTH_WALKBACK1_VADER },
	{ -1, -1 }
};

static const int vader_off[][2] =
{
	{ BOTH_RUN1, BOTH_RUN1_VADER },
	{ BOTH_RUNBACK1, BOTH_RUNBACK1_VADER },
	{ BOTH_RUNBACK2, BOTH_RUNBACK1_VADER },
	{ BOTH_SPRINT, BOTH_SPRINT_VADER },
	{ BOTH_VADERRUN1, BOTH_RUN1_VADER },
	{ BOTH_VADERRUN2, BOTH_RUN1_VADER },
	{ BOTH_VADERWALK1, BOTH_WALK1_VADER },
	{ BOTH_VADERWALK2, BOTH_WALK2_VADER },
	{ BOTH_WALK1, BOTH_WALK1_VADER },
	{ BOTH_WALKBACK1, BOTH_WALKBACK1_VADER },
	{ BOTH_WALKBACK2, BOTH_WALKBACK1_VADER },
	{ -1, -1 }
};

static const int cal_central[][2] =
{
	{ BOTH_FORCEPULL, BOTH_FORCEPULL_CAL },
	{ BOTH_FORCEPUSH, BOTH_FORCEPUSH_CAL },
	{ BOTH_MINDTRICK1, BOTH_MINDTRICK1_CAL },
	{ BOTH_MINDTRICK2, BOTH_MINDTRICK2_CAL },
	{ BOTH_S1_S7, BOTH_S1_S7_CAL },
	{ BOTH_SABERDESANN_STANCE, BOTH_SABERDESANN_STANCE_JKA_CAL },
	{ BOTH_SABERDESANN_STANCE_JKA, BOTH_SABERDESANN_STANCE_JKA_CAL },
	{ BOTH_SABERDUAL_STANCE, BOTH_SABERDUAL_STANCE_JKA_CAL },
	{ BOTH_SABERDUAL_STANCE_JKA, BOTH_SABERDUAL_STANCE_JKA_CAL },
	{ BOTH_SABERFAST_STANCE, BOTH_SABERFAST_STANCE_JKA_CAL },
	{ BOTH_SABERFAST_STANCE_JKA, BOTH_SABERFAST_STANCE_JKA_CAL },
	{ BOTH_SABERSTAFF_STANCE, BOTH_SABERSTAFF_STANCE_JKA_CAL },
	{ BOTH_SABERSTAFF_STANCE_JKA, BOTH_SABERSTAFF_STANCE_JKA_CAL },
	{ BOTH_STAND1IDLE1, BOTH_STAND1IDLE1_CAL },
	{ BOTH_STAND1TO2, BOTH_STAND1TO2_CAL },
	{ BOTH_STAND2IDLE1, BOTH_SABERDESANN_STANCE_JKA_CAL },
	{ BOTH_STAND2TO1, BOTH_STAND2TO1_CAL },
	{ BOTH_STAND_BLOCKING_ON, BOTH_STAND_BLOCKING_ON_CAL },
	{ BOTH_STAND_BLOCKING_ON_BACK, BOTH_STAND_BLOCKING_ON_BACK_CAL },
	{ BOTH_STAND_BLOCKING_ON_FORWARD, BOTH_STAND_BLOCKING_ON_FORWARD_CAL },
	{ BOTH_STAND_BLOCKING_ON_LEFT, BOTH_STAND_BLOCKING_ON_LEFT_CAL },
	{ BOTH_STAND_BLOCKING_ON_RIGHT, BOTH_STAND_BLOCKING_ON_RIGHT_CAL },
	{ -1, -1 }
};

static const int cal_on[][2] =
{
	{ BOTH_RUN1, BOTH_RUN2_CAL },
	{ BOTH_RUN10, BOTH_RUN2_CAL },
	{ BOTH_RUN2, BOTH_RUN2_CAL },
	{ BOTH_SPRINT, BOTH_SPRINT_SINGLE_LIGHTSABER_CAL },
	{ BOTH_SPRINT_SABER, BOTH_SPRINT_SINGLE_LIGHTSABER_CAL },
	{ BOTH_SPRINT_SABER_MP, BOTH_SPRINT_SINGLE_LIGHTSABER_CAL },
	{ -1, -1 }
};

static const int cal_dual[][2] =
{
	{ BOTH_RUN1, BOTH_RUN2_CAL },
	{ BOTH_RUN10, BOTH_RUN2_CAL },
	{ BOTH_RUN2, BOTH_RUN2_CAL },
	{ BOTH_SPRINT, BOTH_SPRINT_SINGLE_LIGHTSABER_CAL },
	{ BOTH_SPRINT_SABER, BOTH_SPRINT_SINGLE_LIGHTSABER_CAL },
	{ BOTH_SPRINT_SABER_MP, BOTH_SPRINT_SINGLE_LIGHTSABER_CAL },
	{ -1, -1 }
};

static const int cal_staff[][2] =
{
	{ BOTH_RUN1, BOTH_RUN2_CAL },
	{ BOTH_RUN10, BOTH_RUN2_CAL },
	{ BOTH_RUN2, BOTH_RUN2_CAL },
	{ BOTH_SPRINT, BOTH_SPRINT_SINGLE_LIGHTSABER_CAL },
	{ BOTH_SPRINT_SABER, BOTH_SPRINT_SINGLE_LIGHTSABER_CAL },
	{ BOTH_SPRINT_SABER_MP, BOTH_SPRINT_SINGLE_LIGHTSABER_CAL },
	{ -1, -1 }
};

static const int cal_off[][2] =
{
	{ BOTH_WALK1, BOTH_WALK1_CAL },
	{ -1, -1 }
};

static const int bdroid_central[][2] =
{
	{ BOTH_ATTACK3, BOTH_ATTACK3_BDROID },
	{ BOTH_ATTACK4, BOTH_ATTACK3_BDROID },
	{ BOTH_GUARD_IDLE1, BOTH_GUARD_IDLE1_BDROID },
	{ BOTH_RIFLEFAIL, BOTH_RIFLEFAIL_BDROID },
	{ BOTH_RIFLERECHARGE, BOTH_RIFLERECHARGE_BDROID },
	{ BOTH_RIFLERELOAD, BOTH_RIFLERELOAD_BDROID },
	{ BOTH_RUN_DUAL, BOTH_RUN_DUAL_BDROID },
	{ BOTH_RUN_STAFF, BOTH_RUN_STAFF_BDROID },
	{ BOTH_SABERSTAFF_STANCE, BOTH_SABERSTAFF_STANCE_JKA_BDROID },
	{ BOTH_SABERSTAFF_STANCE_JKA, BOTH_SABERSTAFF_STANCE_JKA_BDROID },
	{ BOTH_SPRINT_BAZOOKA, BOTH_SPRINT_BAZOOKA_BDROID },
	{ BOTH_SPRINT_DOUBLE_PISTOL, BOTH_SPRINT_DOUBLE_PISTOL_BDROID },
	{ BOTH_SPRINT_GRENADE, BOTH_SPRINT_GRENADE_BDROID },
	{ BOTH_SPRINT_HEAVY, BOTH_SPRINT_HEAVY_BDROID },
	{ BOTH_SPRINT_MINIGUN, BOTH_SPRINT_MINIGUN_BDROID },
	{ BOTH_SPRINT_PISTOL, BOTH_SPRINT_PISTOL_BDROID },
	{ BOTH_STAND1, BOTH_STAND1_BDROID },
	{ BOTH_STAND1IDLE1, BOTH_STAND1IDLE1_BDROID },
	{ BOTH_STAND3, BOTH_GUARD_IDLE1_BDROID },
	{ BOTH_STAND3IDLE1, BOTH_STAND3IDLE1_BDROID },
	{ TORSO_WEAPONIDLE3, TORSO_WEAPONIDLE3_BDROID },
	{ TORSO_WEAPONIDLE4, TORSO_WEAPONIDLE4_BDROID },
	{ TORSO_WEAPONREADY3, TORSO_WEAPONREADY3_BDROID },
	{ TORSO_WEAPONREADY4, TORSO_WEAPONREADY3_BDROID },
	{ TORSO_WEAPONREST3, TORSO_WEAPONREST3_BDROID },
	{ TORSO_WEAPONREST4, TORSO_WEAPONREST3_BDROID },
	{ BOTH_WALK1_MDA, BOTH_WALK1_MDA_BDROID },
	{ BOTH_WALK_DUAL, BOTH_WALK_DUAL_ANI },
	{ -1, -1 }
};

static const int bdroid_on[][2] =
{
	{ BOTH_RUN1, BOTH_RUN2_BDROID },
	{ BOTH_RUN10, BOTH_RUN2_BDROID },
	{ BOTH_RUN2, BOTH_RUN2_BDROID },
	{ -1, -1 }
};

static const int bdroid_dual[][2] =
{
	{ BOTH_RUN1, BOTH_RUN_DUAL_BDROID },
	{ BOTH_RUN10, BOTH_RUN_DUAL_BDROID },
	{ BOTH_RUN2, BOTH_RUN_DUAL_BDROID },
	{ -1, -1 }
};

static const int bdroid_staff[][2] =
{
	{ BOTH_RUN1, BOTH_RUN_STAFF_BDROID },
	{ BOTH_RUN10, BOTH_RUN_STAFF_BDROID },
	{ BOTH_RUN2, BOTH_RUN_STAFF_BDROID },
	{ -1, -1 }
};

static const int bdroid_off[][2] =
{
	{ BOTH_RUN1, BOTH_RUN1_BDROID },
	{ BOTH_SPRINT, BOTH_SPRINT_BDROID },
	{ BOTH_WALK1, BOTH_WALK1_MDA_BDROID },
	{ -1, -1 }
};

static const int griev_central[][2] =
{
	{ BOTH_A6_SABERPROTECT, BOTH_A6_SABERPROTECT_GRIEV },
	{ BOTH_S1_S6, BOTH_S1_S6_GRIEV },
	{ BOTH_S1_S7, BOTH_S1_S6_GRIEV },
	{ BOTH_SABERDUAL_STANCE, BOTH_SABERDUAL_STANCE_JKA_GRIEV },
	{ BOTH_SABERDUAL_STANCE_JKA, BOTH_SABERDUAL_STANCE_JKA_GRIEV },
	{ BOTH_SABERFAST_STANCE, BOTH_SABERDUAL_STANCE_JKA_GRIEV },
	{ BOTH_SABERFAST_STANCE_JKA, BOTH_SABERDUAL_STANCE_JKA_GRIEV },
	{ BOTH_SPINATTACK6, BOTH_SPINATTACK6_GRIEV },
	{ BOTH_STAND1IDLE1, BOTH_STAND1IDLE1_GRIEV },
	{ BOTH_STAND1TO2, BOTH_S1_S6_GRIEV },
	{ BOTH_STAND1_TALK3, BOTH_STAND1_TALK3_GRIEV },
	{ BOTH_STAND_BLOCKING_ON, BOTH_STAND_BLOCKING_ON_GRIEV },
	{ BOTH_STAND_BLOCKING_ON_BACK, BOTH_STAND_BLOCKING_ON_BACK_GRIEV },
	{ BOTH_STAND_BLOCKING_ON_DUAL, BOTH_STAND_BLOCKING_ON_DUAL_GRIEV },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BACK, BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV },
	{ BOTH_STAND_BLOCKING_ON_DUAL_FORWARD, BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV },
	{ BOTH_STAND_BLOCKING_ON_DUAL_LEFT, BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV },
	{ BOTH_STAND_BLOCKING_ON_DUAL_RIGHT, BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV },
	{ BOTH_STAND_BLOCKING_ON_FORWARD, BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV },
	{ BOTH_STAND_BLOCKING_ON_LEFT, BOTH_STAND_BLOCKING_ON_LEFT_GRIEV },
	{ BOTH_STAND_BLOCKING_ON_RIGHT, BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV },
	{ -1, -1 }
};

static const int griev_on[][2] =
{
	{ BOTH_RUN1, BOTH_RUN2_GRIEV },
	{ BOTH_RUN10, BOTH_RUN2_GRIEV },
	{ BOTH_RUN2, BOTH_RUN2_GRIEV },
	{ BOTH_RUNBACK1, BOTH_RUNBACK2_GRIEV },
	{ BOTH_RUNBACK2, BOTH_RUNBACK2_GRIEV },
	{ BOTH_SPRINT, BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV },
	{ BOTH_SPRINT_SABER, BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV },
	{ BOTH_SPRINT_SABER_MP, BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV },
	{ BOTH_WALKBACK1, BOTH_WALKBACK2_GRIEV },
	{ BOTH_WALKBACK2, BOTH_WALKBACK2_GRIEV },
	{ -1, -1 }
};

static const int griev_dual[][2] =
{
	{ BOTH_RUN1, BOTH_RUN2_GRIEV },
	{ BOTH_RUN10, BOTH_RUN2_GRIEV },
	{ BOTH_RUN2, BOTH_RUN2_GRIEV },
	{ BOTH_RUNBACK1, BOTH_RUNBACK2_GRIEV },
	{ BOTH_RUNBACK2, BOTH_RUNBACK2_GRIEV },
	{ BOTH_SPRINT, BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV },
	{ BOTH_SPRINT_SABER, BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV },
	{ BOTH_SPRINT_SABER_MP, BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV },
	{ BOTH_WALKBACK1, BOTH_WALKBACK2_GRIEV },
	{ BOTH_WALKBACK2, BOTH_WALKBACK2_GRIEV },
	{ -1, -1 }
};

static const int griev_staff[][2] =
{
	{ BOTH_RUN1, BOTH_RUN2_GRIEV },
	{ BOTH_RUN10, BOTH_RUN2_GRIEV },
	{ BOTH_RUN2, BOTH_RUN2_GRIEV },
	{ BOTH_RUNBACK1, BOTH_RUNBACK2_GRIEV },
	{ BOTH_RUNBACK2, BOTH_RUNBACK2_GRIEV },
	{ BOTH_SPRINT, BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV },
	{ BOTH_SPRINT_SABER, BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV },
	{ BOTH_SPRINT_SABER_MP, BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV },
	{ BOTH_WALKBACK1, BOTH_WALKBACK2_GRIEV },
	{ BOTH_WALKBACK2, BOTH_WALKBACK2_GRIEV },
	{ -1, -1 }
};

static const int griev_off[][2] =
{
	{ BOTH_RUN1, BOTH_RUN1_GRIEV },
	{ BOTH_RUNBACK1, BOTH_RUNBACK2_GRIEV },
	{ BOTH_RUNBACK2, BOTH_RUNBACK2_GRIEV },
	{ BOTH_SPRINT, BOTH_SPRINT_GRIEV },
	{ BOTH_WALK1, BOTH_WALK1_GRIEV },
	{ BOTH_WALKBACK1, BOTH_WALKBACK1_GRIEV },
	{ BOTH_WALKBACK2, BOTH_WALKBACK1_GRIEV },
	{ -1, -1 }
};

static const int maul_central[][2] =
{
	{ BOTH_FORCEGRIP1, BOTH_FORCEGRIP1_MAUL },
	{ BOTH_FORCEGRIP_RELEASE, BOTH_FORCEGRIP_RELEASE_MAUL },
	{ BOTH_FORCEPULL, BOTH_FORCEPULL_MAUL },
	{ BOTH_FORCEPUSH, BOTH_FORCEPUSH_MAUL },
	{ BOTH_INAIR1, BOTH_INAIR1_ANI },
	{ BOTH_JUMP1, BOTH_JUMP1_MAUL },
	{ BOTH_LAND1, BOTH_LAND1_MAUL },
	{ BOTH_RUNBACK_STAFF, BOTH_RUNBACK_STAFF_MAUL },
	{ BOTH_RUN_STAFF, BOTH_RUN_STAFF_MAUL },
	{ BOTH_S1_S6, BOTH_S1_S6_MAUL },
	{ BOTH_S1_S7, BOTH_S1_S7_MAUL },
	{ BOTH_S6_S1, BOTH_S6_S1_MAUL },
	{ BOTH_S7_S1, BOTH_S7_S1_MAUL },
	{ BOTH_SABERDUAL_STANCE, BOTH_SABERDUAL_STANCE_JKA_MAUL },
	{ BOTH_SABERDUAL_STANCE_JKA, BOTH_SABERDUAL_STANCE_JKA_MAUL },
	{ BOTH_SABERFAST_STANCE, BOTH_SABERFAST_STANCE_JKA_MAUL },
	{ BOTH_SABERFAST_STANCE_JKA, BOTH_SABERFAST_STANCE_JKA_MAUL },
	{ BOTH_SABERPULL, BOTH_SABERPULL_MAUL },
	{ BOTH_SABERSLOW_STANCE, BOTH_SABERSLOW_STANCE_JKA_MAUL },
	{ BOTH_SABERSLOW_STANCE_JKA, BOTH_SABERSLOW_STANCE_JKA_MAUL },
	{ BOTH_SABERSTAFF_STANCE, BOTH_SABERSTAFF_STANCE_JKA_MAUL },
	{ BOTH_SABERSTAFF_STANCE_JKA, BOTH_SABERSTAFF_STANCE_JKA_MAUL },
	{ BOTH_SABERTAVION_STANCE, BOTH_SABERTAVION_STANCE_JKA_MAUL },
	{ BOTH_STAND1IDLE1, BOTH_STAND1IDLE1_MAUL },
	{ BOTH_STAND1TO2, BOTH_STAND1TO2_MAUL },
	{ BOTH_STAND2TO1, BOTH_STAND2TO1_MAUL },
	{ BOTH_STAND_BLOCKING_ON_STAFF, BOTH_STAND_BLOCKING_ON_STAFF_MAUL },
	{ BOTH_STAND_BLOCKING_ON_STAFF_BACK, BOTH_STAND_BLOCKING_ON_STAFF_BACK_MAUL },
	{ BOTH_STAND_BLOCKING_ON_STAFF_FORWARD, BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_MAUL },
	{ BOTH_STAND_BLOCKING_ON_STAFF_LEFT, BOTH_STAND_BLOCKING_ON_STAFF_LEFT_MAUL },
	{ BOTH_STAND_BLOCKING_ON_STAFF_RIGHT, BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_MAUL },
	{ BOTH_WALKBACK_DUAL, BOTH_WALKBACK_DUAL_MAUL },
	{ BOTH_WALKBACK_STAFF, BOTH_WALKBACK_STAFF_MAUL },
	{ BOTH_WALK_DUAL, BOTH_WALK_DUAL_MAUL },
	{ BOTH_WALK_STAFF, BOTH_WALK_STAFF_MAUL },
	{ -1, -1 }
};

static const int maul_on[][2] =
{
	{ BOTH_RUN1, BOTH_RUN1_MAUL },
	{ BOTH_RUN10, BOTH_RUN1_MAUL },
	{ BOTH_RUN2, BOTH_RUN1_MAUL },
	{ -1, -1 }
};

static const int maul_dual[][2] =
{
	{ BOTH_RUN1, BOTH_RUN1_MAUL },
	{ BOTH_RUN10, BOTH_RUN1_MAUL },
	{ BOTH_RUN2, BOTH_RUN1_MAUL },
	{ BOTH_WALKBACK1, BOTH_WALKBACK_DUAL_MAUL },
	{ BOTH_WALKBACK2, BOTH_WALKBACK_DUAL_MAUL },
	{ -1, -1 }
};

static const int maul_staff[][2] =
{
	{ BOTH_RUN1, BOTH_RUN_STAFF_MAUL },
	{ BOTH_RUN10, BOTH_RUN_STAFF_MAUL },
	{ BOTH_RUN2, BOTH_RUN_STAFF_MAUL },
	{ BOTH_RUNBACK1, BOTH_RUNBACK_STAFF_MAUL },
	{ BOTH_RUNBACK2, BOTH_RUNBACK_STAFF_MAUL },
	{ BOTH_SPRINT, BOTH_SPRINT_STAFF_LIGHTSABER_MAUL },
	{ BOTH_SPRINT_SABER, BOTH_SPRINT_STAFF_LIGHTSABER_MAUL },
	{ BOTH_SPRINT_SABER_MP, BOTH_SPRINT_STAFF_LIGHTSABER_MAUL },
	{ BOTH_WALKBACK1, BOTH_WALKBACK_STAFF_MAUL },
	{ BOTH_WALKBACK2, BOTH_WALKBACK_STAFF_MAUL },
	{ -1, -1 }
};

static const int maul_off[][2] =
{
	{ BOTH_RUN1, BOTH_RUN1_MAUL },
	{ BOTH_SPRINT, BOTH_SPRINT_BDROID },
	{ BOTH_WALK1, BOTH_WALK1_MAUL },
	{ -1, -1 }
};

static const int mace_central[][2] =
{
	{ BOTH_SABERDESANN_STANCE, BOTH_SABERDESANN_STANCE_JKA_MACE },
	{ BOTH_SABERDESANN_STANCE_JKA, BOTH_SABERDESANN_STANCE_JKA_MACE },
	{ BOTH_SABERFAST_STANCE, BOTH_SABERFAST_STANCE_JKA_MACE },
	{ BOTH_SABERFAST_STANCE_JKA, BOTH_SABERFAST_STANCE_JKA_MACE },
	{ BOTH_SABERTAVION_STANCE, BOTH_SABERTAVION_STANCE_JKA_MACE },
	{ BOTH_STAND2IDLE1, BOTH_STAND2IDLE1_MACE },
	{ -1, -1 }
};

static const int jango_central[][2] =
{
	{ BOTH_ATTACK2, BOTH_ATTACK2_JANGO },
	{ BOTH_ATTACK_DUAL, BOTH_ATTACK_DUAL_JANGO },
	{ BOTH_ATTACK_FP, BOTH_ATTACK_FP_JANGO },
	{ BOTH_FLAMETHROWER, BOTH_FLAMETHROWER_JANGO },
	{ BOTH_PISTOLCHARGE, BOTH_PISTOLCHARGE_BEN },
	{ BOTH_PISTOLFAIL, BOTH_PISTOLFAIL_JANGO },
	{ BOTH_PISTOLRELOAD, BOTH_PISTOLRELOAD_JANGO },
	{ BOTH_STAND1IDLE1, BOTH_STAND1IDLE1_JANGO },
	{ BOTH_STAND3IDLE1, BOTH_STAND3IDLE1_JANGO },
	{ TORSO_WEAPONIDLE2, TORSO_WEAPONIDLE2_JANGO },
	{ TORSO_WEAPONREADY2, TORSO_WEAPONREADY2_JANGO },
	{ TORSO_WEAPONREST2, TORSO_WEAPONREST2_JANGO },
	{ -1, -1 }
};

static const int kotor_central[][2] =
{
	{ BOTH_SABERDUAL_STANCE, BOTH_SABERDUAL_STANCE_JKA_KOTOR },
	{ BOTH_SABERDUAL_STANCE_JKA, BOTH_SABERDUAL_STANCE_JKA_KOTOR },
	{ BOTH_SABERFAST_STANCE, BOTH_SABERFAST_STANCE_JKA_KOTOR },
	{ BOTH_SABERFAST_STANCE_JKA, BOTH_SABERFAST_STANCE_JKA_KOTOR },
	{ BOTH_SABERSLOW_STANCE, BOTH_SABERSLOW_STANCE_JKA_KOTOR },
	{ BOTH_SABERSLOW_STANCE_JKA, BOTH_SABERSLOW_STANCE_JKA_KOTOR },
	{ BOTH_SABERSTAFF_STANCE, BOTH_SABERSTAFF_STANCE_JKA_KOTOR },
	{ BOTH_SABERSTAFF_STANCE_JKA, BOTH_SABERSTAFF_STANCE_JKA_KOTOR },
	{ BOTH_STAND2IDLE1, BOTH_STAND2IDLE1_KOTOR },
	{ -1, -1 }
};

static const int clone_central[][2] =
{
	{ BOTH_ATTACK2, BOTH_ATTACK2_CLO },
	{ TORSO_WEAPONIDLE2, TORSO_WEAPONIDLE2_CLO },
	{ TORSO_WEAPONREADY2, TORSO_WEAPONREADY2_CLO },
	{ TORSO_WEAPONREST2, TORSO_WEAPONREST2_CLO },
	{ -1, -1 }
};

typedef struct
{
	const char* const* models;
	const int(*anims)[2];
	const int(*on)[2];
	const int(*dual)[2];
	const int(*staff)[2];
	const int(*off)[2];
	int walk;
} bgModelGroup_t;

static const bgModelGroup_t bgModelGroups[] =
{
	{ katarnmodels, NULL, NULL, NULL, NULL, NULL, BOTH_WALK1_KYLE },
	{ df2models, df2_central, NULL, NULL, NULL, NULL, -1 },
	{ lukemodels, luke_central, NULL, NULL, NULL, NULL, BOTH_WALK1_LUKE },
	{ yodamodels, yoda_central, yoda_on, yoda_dual, yoda_staff, yoda_off, BOTH_WALK2_YODA },
	{ vadermodels, vader_central, vader_on, vader_dual, vader_staff, vader_off, BOTH_WALK2_VADER },
	{ calmodels, cal_central, cal_on, cal_dual, cal_staff, cal_off, BOTH_WALK1_CAL },
	{ bdroidmodels, bdroid_central, bdroid_on, bdroid_dual, bdroid_staff, bdroid_off, BOTH_WALK2_BDROID },
	{ grievmodels, griev_central, griev_on, griev_dual, griev_staff, griev_off, BOTH_WALK2_GRIEV },
	{ maulmodels, maul_central, maul_on, maul_dual, maul_staff, maul_off, BOTH_WALK2_BEN },
	{ macemodels, mace_central, NULL, NULL, NULL, NULL, -1 },
	{ jangomodels, jango_central, NULL, NULL, NULL, NULL, BOTH_WALK2_BEN },
	{ kotormodels, kotor_central, NULL, NULL, NULL, NULL, -1 },
	{ clonemodels, clone_central, NULL, NULL, NULL, NULL, -1 },
	{ NULL, NULL, NULL, NULL, NULL, NULL, -1 }
};

// the model group of model, NULL = none (df2_kyle: the DF2 group for its anims, the Kyle group for its walk)
static QINLINE const bgModelGroup_t* BG_ModelGroup(const char* model, const qboolean for_walk)
{
	int i;

	if (!model || !model[0])
	{
		return NULL;
	}
	for (i = 0; bgModelGroups[i].models; i++)
	{
		if (for_walk ? bgModelGroups[i].walk < 0 : bgModelGroups[i].models == katarnmodels)
		{
			continue;
		}
		if (BG_ModelInList(model, bgModelGroups[i].models))
		{
			return &bgModelGroups[i];
		}
	}
	return NULL;
}

static QINLINE int BG_ModelAnimFromTable(const int(*table)[2], const int anim)
{
	int i;

	if (!table)
	{
		return -1;
	}
	for (i = 0; table[i][0] >= 0; i++)
	{
		if (table[i][0] == anim)
		{
			return table[i][1];
		}
	}
	return -1;
}

// qtrue if some model group has its own version of anim (a quick test before looking up the model)
static QINLINE qboolean BG_ModelAnimRemapped(const int anim)
{
	switch (anim)
	{
	case BOTH_A1_SPECIAL:
	case BOTH_A5_BL_TR:
	case BOTH_A5_BR_TL:
	case BOTH_A5_TL_BR:
	case BOTH_A5_TR_BL:
	case BOTH_A5_T__B_:
	case BOTH_A5__L__R:
	case BOTH_A5__R__L:
	case BOTH_A6_SABERPROTECT:
	case BOTH_ATTACK2:
	case BOTH_ATTACK3:
	case BOTH_ATTACK4:
	case BOTH_ATTACK_DUAL:
	case BOTH_ATTACK_FP:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT:
	case BOTH_CEILING_DROP:
	case BOTH_FLAMETHROWER:
	case BOTH_FORCEGRIP1:
	case BOTH_FORCEGRIP_RELEASE:
	case BOTH_FORCEJUMP1:
	case BOTH_FORCELAND1:
	case BOTH_FORCEPULL:
	case BOTH_FORCEPUSH:
	case BOTH_GUARD_IDLE1:
	case BOTH_INAIR1:
	case BOTH_JUMP1:
	case BOTH_LAND1:
	case BOTH_MINDTRICK1:
	case BOTH_MINDTRICK2:
	case BOTH_PISTOLCHARGE:
	case BOTH_PISTOLFAIL:
	case BOTH_PISTOLRELOAD:
	case BOTH_RIFLEFAIL:
	case BOTH_RIFLERECHARGE:
	case BOTH_RIFLERELOAD:
	case BOTH_RUNBACK_STAFF:
	case BOTH_RUN_DUAL:
	case BOTH_RUN_STAFF:
	case BOTH_S1_S6:
	case BOTH_S1_S7:
	case BOTH_S6_S1:
	case BOTH_S7_S1:
	case BOTH_SABERDESANN_STANCE:
	case BOTH_SABERDESANN_STANCE_JKA:
	case BOTH_SABERDUAL_STANCE:
	case BOTH_SABERDUAL_STANCE_JKA:
	case BOTH_SABERFAST_STANCE:
	case BOTH_SABERFAST_STANCE_JKA:
	case BOTH_SABERPULL:
	case BOTH_SABERSLOW_STANCE:
	case BOTH_SABERSLOW_STANCE_JKA:
	case BOTH_SABERSTAFF_STANCE:
	case BOTH_SABERSTAFF_STANCE_JKA:
	case BOTH_SABERTAVION_STANCE:
	case BOTH_SABERYODA_STANCE:
	case BOTH_SPINATTACK6:
	case BOTH_SPRINT_BAZOOKA:
	case BOTH_SPRINT_DOUBLE_PISTOL:
	case BOTH_SPRINT_GRENADE:
	case BOTH_SPRINT_HEAVY:
	case BOTH_SPRINT_MINIGUN:
	case BOTH_SPRINT_PISTOL:
	case BOTH_STAND1:
	case BOTH_STAND1IDLE1:
	case BOTH_STAND1TO2:
	case BOTH_STAND1_TALK3:
	case BOTH_STAND2IDLE1:
	case BOTH_STAND2TO1:
	case BOTH_STAND3:
	case BOTH_STAND3IDLE1:
	case BOTH_STAND_BLOCKING_ON:
	case BOTH_STAND_BLOCKING_ON_BACK:
	case BOTH_STAND_BLOCKING_ON_DUAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_BACK:
	case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD:
	case BOTH_STAND_BLOCKING_ON_DUAL_LEFT:
	case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT:
	case BOTH_STAND_BLOCKING_ON_FORWARD:
	case BOTH_STAND_BLOCKING_ON_LEFT:
	case BOTH_STAND_BLOCKING_ON_RIGHT:
	case BOTH_STAND_BLOCKING_ON_STAFF:
	case BOTH_STAND_BLOCKING_ON_STAFF_BACK:
	case BOTH_STAND_BLOCKING_ON_STAFF_FORWARD:
	case BOTH_STAND_BLOCKING_ON_STAFF_LEFT:
	case BOTH_STAND_BLOCKING_ON_STAFF_RIGHT:
	case BOTH_T5_BL_TR:
	case BOTH_T5_BL__R:
	case BOTH_T5_BR_TL:
	case BOTH_T5_TL_BR:
	case BOTH_T5__L__R:
	case BOTH_T5__R__L:
	case TORSO_WEAPONIDLE2:
	case TORSO_WEAPONIDLE3:
	case TORSO_WEAPONIDLE4:
	case TORSO_WEAPONREADY2:
	case TORSO_WEAPONREADY3:
	case TORSO_WEAPONREADY4:
	case TORSO_WEAPONREST2:
	case TORSO_WEAPONREST3:
	case TORSO_WEAPONREST4:
	case BOTH_WALK1_MDA:
	case BOTH_WALKBACK_DUAL:
	case BOTH_WALKBACK_STAFF:
	case BOTH_WALK_DUAL:
	case BOTH_WALK_STAFF:
		return qtrue;
	default:
		return qfalse;
	}
}

// SJE 2026-12-02: the forward walk with the saber on for this model (instead of BOTH_WALK1 / BOTH_WALK2),
// -1 = the standard walk. pmove's PM_ModelSaberWalkAnim uses it (only when the model has the anim)
static QINLINE int BG_ModelSaberWalkAnim(const char* model)
{
	const bgModelGroup_t* group = BG_ModelGroup(model, qtrue);

	return group ? group->walk : -1;
}

// SJE 2026-12-03: the model group's own walk back / run / run back / sprint, and the walk with the saber off, for the
// move anim pmove picks (PM_Footsteps, the MP torso walk pose). style: 0 single saber, 1 dual, 2 staff. -1 = the standard one
static QINLINE int BG_ModelMoveAnim(const char* model, const int anim, const qboolean saber_on, const int style)
{
	const bgModelGroup_t* group = BG_ModelGroup(model, qfalse);

	if (!group)
	{
		return -1;
	}
	if (!saber_on)
	{
		return BG_ModelAnimFromTable(group->off, anim);
	}
	return BG_ModelAnimFromTable(style == 1 ? group->dual : style == 2 ? group->staff : group->on, anim);
}

// SJE 2026-12-03: the model group's own version of anim, -1 = none (the standard anim)
static QINLINE int BG_ModelAnim(const char* model, const int anim)
{
	const bgModelGroup_t* group;

	if (!BG_ModelAnimRemapped(anim))
	{
		return -1;
	}
	group = BG_ModelGroup(model, qfalse);
	return group ? BG_ModelAnimFromTable(group->anims, anim) : -1;
}

// the model group's own saber anims (the saber hooks use this name; same tables as BG_ModelAnim)
static QINLINE int BG_ModelSaberAnim(const char* model, const int anim)
{
	return BG_ModelAnim(model, anim);
}

// qtrue if anim is one of the model groups' own move anims (the SP torso follows the legs in these)
static QINLINE qboolean BG_ModelMoveVariant(const int anim)
{
	switch (anim)
	{
	case BOTH_RUN1_BDROID:
	case BOTH_RUN1_GRIEV:
	case BOTH_RUN1_MAUL:
	case BOTH_RUN1_VADER:
	case BOTH_RUN1_YODA:
	case BOTH_RUN2_BDROID:
	case BOTH_RUN2_CAL:
	case BOTH_RUN2_GRIEV:
	case BOTH_RUN2_YODA:
	case BOTH_RUNBACK1_VADER:
	case BOTH_RUNBACK2_GRIEV:
	case BOTH_RUNBACK2_YODA:
	case BOTH_RUNBACK_STAFF_MAUL:
	case BOTH_RUN_DUAL_BDROID:
	case BOTH_RUN_STAFF_BDROID:
	case BOTH_RUN_STAFF_MAUL:
	case BOTH_SPRINT_BDROID:
	case BOTH_SPRINT_GRIEV:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_CAL:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_VADER:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_YODA:
	case BOTH_SPRINT_STAFF_LIGHTSABER_MAUL:
	case BOTH_SPRINT_VADER:
	case BOTH_WALK1_CAL:
	case BOTH_WALK1_GRIEV:
	case BOTH_WALK1_KYLE:
	case BOTH_WALK1_LUKE:
	case BOTH_WALK1_MAUL:
	case BOTH_WALK1_MDA_BDROID:
	case BOTH_WALK1_STICK_YODA:
	case BOTH_WALK1_VADER:
	case BOTH_WALK2_BDROID:
	case BOTH_WALK2_BEN:
	case BOTH_WALK2_GRIEV:
	case BOTH_WALK2_VADER:
	case BOTH_WALK2_YODA:
	case BOTH_WALKBACK1_GRIEV:
	case BOTH_WALKBACK1_VADER:
	case BOTH_WALKBACK2_GRIEV:
	case BOTH_WALKBACK2_YODA:
	case BOTH_WALKBACK_DUAL_MAUL:
	case BOTH_WALKBACK_STAFF_MAUL:
		return qtrue;
	default:
		return qfalse;
	}
}

// SJE 2026-12-03: Vader models taunt with BOTH_VADERTAUNT, as CLASS_VADER does
static QINLINE qboolean BG_ModelVaderTaunt(const char* model)
{
	return BG_ModelInList(model, vadermodels);
}

// SJE 2026-12-03: MD9's sprint speed for these models (its g_ActivateAnimationStyle sprint: Vader 1.15, Yoda 1.20)
static QINLINE float BG_ModelSprintScale(const char* model)
{
	if (BG_ModelInList(model, vadermodels))
	{
		return 1.15f;
	}
	if (BG_ModelInList(model, yodamodels))
	{
		return 1.20f;
	}
	return 0.0f;
}
