#============================================================================
# Copyright (C) 2013 - 2015, SerenityJediEngine2027 contributors
#
# This file is part of the SerenityJediEngine2027 source code.
#
# SerenityJediEngine2027 is free software; you can redistribute it and/or modify it
# under the terms of the GNU General Public License version 2 as
# published by the Free Software Foundation.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program; if not, see <http://www.gnu.org/licenses/>.
#============================================================================

# Make sure the user is not executing this script directly
if(NOT InSerenityJediEngine2027)
	message(FATAL_ERROR "Use the top-level cmake script!")
endif(NOT InSerenityJediEngine2027)

set(MPCGameIncludeDirectories
	"${MPDir}"
	"${SharedDir}"
	"${GSLIncludeDirectory}"
	"${SharedDir}/game"
	"${SharedDir}/cgame"
	"${SharedDir}/ui"
	"${SharedDir}/client"
	"${SharedDir}/qcommon"
	"${SharedDir}/icarus"
	"${SharedDir}/rd-common"
	)
if(WIN32)
	set(MPCGameLibraries "odbc32" "odbccp32") # what are these even?
endif(WIN32)
set(MPCGameDefines ${MPSharedDefines} "_CGAME" )
set(MPCGameGameFiles
	"${SharedDir}/game/AnimalNPC.c"
	"${MPDir}/game/bg_g2_utils.c"
	"${SharedDir}/game/bg_misc.c"
	"${SharedDir}/game/bg_panimate.c"
	"${MPDir}/game/bg_skeleton.c"
	"${MPDir}/game/bg_sliceowned.cpp"
	"${SharedDir}/game/bg_pmove.c"
	"${MPDir}/game/bg_saber.c"
	"${SharedDir}/game/wp_saberLoad.c"
	"${MPDir}/game/bg_saga.c"
	"${SharedDir}/game/bg_slidemove.c"
	"${SharedDir}/game/bg_vehicleLoad.c"
	"${MPDir}/game/bg_weapons.c"
	"${MPDir}/game/bg_weather.c"
	"${SharedDir}/game/FighterNPC.c"
	"${SharedDir}/game/SpeederNPC.c"
	"${SharedDir}/game/WalkerNPC.c"
	"${SharedDir}/game/anims.h"
	"${SharedDir}/game/bg_local.h"
	"${SharedDir}/game/bg_public.h"
	"${MPDir}/game/bg_saga.h"
	"${MPDir}/game/bg_sliceowned.h"
	"${MPDir}/game/bg_weapons.h"
	"${SharedDir}/game/surfaceflags.h"
	)
source_group("game" FILES ${MPCGameGameFiles})
set(MPCGameFiles ${MPCGameFiles} ${MPCGameGameFiles})

set(MPCGameCgameFiles
	"${SharedDir}/cgame/cg_camera.c"
	"${SharedDir}/cgame/cg_consolecmds.c"
	"${SharedDir}/cgame/cg_credits.c"
	"${MPDir}/cgame/cg_cvar.c"
	"${SharedDir}/cgame/cg_draw.c"
	"${SharedDir}/cgame/cg_drawtools.c"
	"${SharedDir}/cgame/cg_effects.c"
	"${SharedDir}/cgame/cg_ents.c"
	"${SharedDir}/cgame/cg_event.c"
	"${MPDir}/cgame/cg_holster.c"
	"${SharedDir}/cgame/cg_info.c"
	"${MPDir}/cgame/cg_joltrag.c"
	"${SharedDir}/cgame/cg_lights.c"
	"${MPDir}/cgame/cg_limbbody.c"
	"${SharedDir}/cgame/cg_localents.c"
	"${SharedDir}/cgame/cg_main.c"
	"${MPDir}/cgame/cg_mapcrates.c"
	"${SharedDir}/cgame/cg_marks.c"
	"${MPDir}/cgame/cg_newDraw.c"
	"${SharedDir}/cgame/cg_players.c"
	"${SharedDir}/cgame/cg_playerstate.c"
	"${SharedDir}/cgame/cg_predict.c"
	"${MPDir}/cgame/cg_saga.c"
	"${SharedDir}/cgame/cg_scoreboard.c"
	"${SharedDir}/cgame/cg_servercmds.c"
	"${SharedDir}/cgame/cg_snapshot.c"
	"${MPDir}/cgame/cg_spawn.c"
	"${SharedDir}/cgame/cg_syscalls.c"
	"${MPDir}/cgame/cg_turret.c"
	"${SharedDir}/cgame/cg_view.c"
	"${SharedDir}/game/md_brushcrates.cpp"
	"${SharedDir}/game/md_brushcrates.h"
	"${SharedDir}/game/md_closedmodel.cpp"
	"${SharedDir}/game/md_closedmodel.h"
	"${MPDir}/cgame/cg_weaponinit.c"
	"${SharedDir}/cgame/cg_weapons.c"
	"${SharedDir}/cgame/FX_Blaster.c"
	"${SharedDir}/cgame/FX_Bowcaster.c"
	"${SharedDir}/cgame/FX_BryarPistol.c"
	"${SharedDir}/cgame/FX_DEMP2.c"
	"${SharedDir}/cgame/FX_Disruptor.c"
	"${SharedDir}/cgame/FX_Flechette.c"
	"${MPDir}/cgame/fx_force.c"
	"${SharedDir}/cgame/FX_HeavyRepeater.c"
	"${SharedDir}/cgame/FX_RocketLauncher.c"
	"${MPDir}/cgame/fx_atst.c"
	"${SharedDir}/cgame/animtable.h"
	"${SharedDir}/cgame/cg_camera.h"
	"${MPDir}/cgame/cg_holster.h"
	"${SharedDir}/cgame/cg_local.h"
	"${SharedDir}/cgame/cg_public.h"
	"${MPDir}/cgame/cg_xcvar.h"
	"${MPDir}/cgame/fx_local.h"
	)
source_group("cgame" FILES ${MPCGameCgameFiles})
set(MPCGameFiles ${MPCGameFiles} ${MPCGameCgameFiles})

set(MPCGameCommonFiles
	"${SharedDir}/qcommon/q_shared.c"
	"${MPDir}/qcommon/disablewarnings.h"
	"${SharedDir}/qcommon/q_shared.h"
	"${SharedDir}/qcommon/qfiles.h"
	"${SharedDir}/qcommon/tags.h"
	
	${SharedCommonFiles}
	)
source_group("common" FILES ${MPCGameCommonFiles})
set(MPCGameFiles ${MPCGameFiles} ${MPCGameCommonFiles})

set(MPCGameCommonSafeFiles
	${SharedCommonSafeFiles}
	)
source_group("common/safe" FILES ${MPCGameCommonSafeFiles})
set(MPCGameFiles ${MPCGameFiles} ${MPCGameCommonSafeFiles})

set(MPCGameUiFiles
	"${SharedDir}/ui/ui_shared.c"
	"${SharedDir}/client/keycodes.h"
	"${SharedDir}/ui/menudef.h"
	"${SharedDir}/ui/ui_shared.h"
	)
source_group("ui" FILES ${MPCGameUiFiles})
set(MPCGameFiles ${MPCGameFiles} ${MPCGameUiFiles})

set(MPCGameRendererFiles
	"${SharedDir}/rd-common/tr_types.h"
	)
source_group("rd-common" FILES ${MPCGameRendererFiles})
set(MPCGameFiles ${MPCGameFiles} ${MPCGameRendererFiles})

set(MPCGameGFiles
	"${SharedDir}/ghoul2/G2.h"
	)
source_group("ghoul2" FILES ${MPCGameG2Files})
set(MPCGameFiles ${MPCGameFiles} ${MPCGameG2Files})

add_library(${MPCGame} SHARED ${MPCGameFiles})

if(NOT MSVC)
	# remove "lib" prefix for .so/.dylib files
	set_target_properties(${MPCGame} PROPERTIES PREFIX "")
endif()

if(MakeApplicationBundles AND BuildMPEngine)
	install(TARGETS ${MPCGame}
		LIBRARY
		DESTINATION "${JKAInstallDir}/${MPEngine}.app/Contents/MacOS/SerenityJediEngine2027"
		COMPONENT ${JKAMPCoreComponent})
	install(TARGETS ${MPCGame}
		LIBRARY
		DESTINATION "${JKAInstallDir}/${MPEngine}.app/Contents/MacOS/base"
		COMPONENT ${JKAMPCoreComponent})
elseif(WIN32)
	install(TARGETS ${MPCGame}
		RUNTIME
		DESTINATION "${JKAInstallDir}/SerenityJediEngine2027"
		COMPONENT ${JKAMPCoreComponent})
	if (WIN64)
		# Don't do this on 32-bit Windows to avoid overwriting
		# vanilla JKA's DLLs
		install(TARGETS ${MPCGame}
			RUNTIME
			DESTINATION "${JKAInstallDir}/base"
			COMPONENT ${JKAMPCoreComponent})
	endif()
else()
	install(TARGETS ${MPCGame}
		LIBRARY
		DESTINATION "${JKAInstallDir}/SerenityJediEngine2027"
		COMPONENT ${JKAMPCoreComponent})
	install(TARGETS ${MPCGame}
		LIBRARY
		DESTINATION "${JKAInstallDir}/base"
		COMPONENT ${JKAMPCoreComponent})
endif()

set_target_properties(${MPCGame} PROPERTIES COMPILE_DEFINITIONS "${MPCGameDefines}")

# Hide symbols not explicitly marked public.
set_property(TARGET ${MPCGame} APPEND PROPERTY COMPILE_OPTIONS ${SERENITYJEDIENGINE2027_VISIBILITY_FLAGS})

set_target_properties(${MPCGame} PROPERTIES INCLUDE_DIRECTORIES "${MPCGameIncludeDirectories}")
set_target_properties(${MPCGame} PROPERTIES PROJECT_LABEL "MP Client Game Library")
# no libraries used
if(MPCGameLibraries)
	target_link_libraries(${MPCGame} ${MPCGameLibraries})
endif(MPCGameLibraries)
