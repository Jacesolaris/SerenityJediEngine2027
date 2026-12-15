#pragma once

// Script directories used by ICARUS in both SP and MP.
// A '/' (forward slash) should be checked for along with the script dir.
#define Q3_SCRIPT_DIR_MP    "scriptsmp"
#define Q3_SCRIPT_DIR_JKA   "scripts"
#define Q3_SCRIPT_DIR_JK2   "scriptsjk2"
#define Q3_SCRIPT_DIR_CR    "scriptscr"
#define Q3_SCRIPT_DIR_YAV   "scriptsyav"
#define Q3_SCRIPT_DIR_DF    "scriptsdf"
#define Q3_SCRIPT_DIR_KT    "scriptskt"
#define Q3_SCRIPT_DIR_SV    "scriptsizzy"
#define Q3_SCRIPT_DIR_NINA  "scriptsnina"
#define Q3_SCRIPT_DIR_VENG  "scriptsveng"

#define Q3_SCRIPT_DIR_FOR_OUTCAST(outcast) \
	((outcast) == 1 ? Q3_SCRIPT_DIR_JK2 : \
		(outcast) == 2 ? Q3_SCRIPT_DIR_CR : \
		(outcast) == 3 ? Q3_SCRIPT_DIR_YAV : \
		(outcast) == 4 ? Q3_SCRIPT_DIR_DF : \
		(outcast) == 5 ? Q3_SCRIPT_DIR_KT : \
		(outcast) == 6 ? Q3_SCRIPT_DIR_SV : \
		(outcast) == 7 ? Q3_SCRIPT_DIR_NINA : \
		(outcast) == 8 ? Q3_SCRIPT_DIR_VENG : Q3_SCRIPT_DIR_JKA)

#define Q3_SCRIPT_DIR_FOR_GAME(gametype, outcast) \
	((gametype) != GT_SINGLE_PLAYER ? Q3_SCRIPT_DIR_MP : Q3_SCRIPT_DIR_FOR_OUTCAST(outcast))
