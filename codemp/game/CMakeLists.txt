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

set(MPGameIncludeDirectories
	"${MPDir}"
	"${SharedDir}"
	"${GSLIncludeDirectory}"
	)
if(WIN32)
	set(MPGameLibraries "winmm")
endif(WIN32)
set(MPGameDefines ${MPSharedDefines} "_GAME" )
set(MPGameGameFiles
	"${MPDir}/game/ai_main.c"
	"${MPDir}/game/ai_util.c"
	"${MPDir}/game/ai_wpnav.c"
	"${MPDir}/game/ai_fighter.c"
	"${MPDir}/game/AnimalNPC.c"
	"${MPDir}/game/bg_g2_utils.c"
	"${MPDir}/game/bg_misc.c"
	"${MPDir}/game/bg_panimate.c"
	"${MPDir}/game/bg_skeleton.c"
	"${MPDir}/game/bg_sliceowned.cpp"
	"${MPDir}/game/bg_sliceowned.h"
	"${MPDir}/game/bg_classmodel.c"
	"${MPDir}/game/bg_classmodel.h"
	"${MPDir}/game/bg_pmove.c"
	"${MPDir}/game/bg_saber.c"
	"${MPDir}/game/bg_saberLoad.c"
	"${MPDir}/game/bg_saga.c"
	"${MPDir}/game/bg_slidemove.c"
	"${MPDir}/game/bg_vehicleLoad.c"
	"${MPDir}/game/bg_weapons.c"
	"${MPDir}/game/bg_weather.c"
	"${MPDir}/qcommon/q_windgust.h"
	"${MPDir}/game/FighterNPC.c"
	"${MPDir}/game/g_active.c"
	"${MPDir}/game/g_autosave.c"
	"${MPDir}/game/g_bot.c"
	"${MPDir}/game/g_breakable.c"
	"${MPDir}/game/g_camera.c"
	"${MPDir}/game/g_client.c"
	"${MPDir}/game/g_cmds.c"
	"${MPDir}/game/g_pazaak.c"
	"${MPDir}/game/g_pazaak.h"
	"${MPDir}/game/pazaak_core.c"
	"${MPDir}/game/pazaak_core.h"
	"${MPDir}/game/g_combat.c"
	"${MPDir}/game/g_limbbody.c"
	"${MPDir}/game/g_cvar.c"
	"${MPDir}/game/g_dynmusic.c"
	"${MPDir}/game/g_exphysics.c"
	"${MPDir}/game/g_ICARUScb.c"
	"${MPDir}/game/g_items.c"
	"${MPDir}/game/g_log.c"
	"${MPDir}/game/g_main.c"
	"${MPDir}/game/g_mem.c"
	"${MPDir}/game/g_misc.c"
	"${MPDir}/game/g_missile.c"
	"${MPDir}/game/g_missionstate.c"
	"${MPDir}/game/g_mover.c"
	"${MPDir}/game/g_nav.c"
	"${MPDir}/game/g_navnew.c"
	"${MPDir}/game/g_object.c"
	"${MPDir}/game/g_rail.c"
	"${MPDir}/game/g_roff.c"
	"${MPDir}/game/g_saga.c"
	"${MPDir}/game/g_session.c"
	"${MPDir}/game/g_spawn.c"
	"${MPDir}/game/g_svcmds.c"
	"${MPDir}/game/g_things.c"
	"${MPDir}/game/g_things.h"
	"${MPDir}/game/g_ragphys.c"
	"${SharedDir}/game/md_physics.cpp"
	"${SharedDir}/game/md_physics.h"
	"${SharedDir}/game/md_brushcrates.cpp"
	"${SharedDir}/game/md_brushcrates.h"
	"${SharedDir}/game/md_closedmodel.cpp"
	"${SharedDir}/game/md_closedmodel.h"
	"${MPDir}/game/g_syscalls.c"
	"${MPDir}/game/g_target.c"
	"${MPDir}/game/g_team.c"
	"${MPDir}/game/g_timer.c"
	"${MPDir}/game/g_trigger.c"
	"${MPDir}/game/g_turret.c"
	"${MPDir}/game/g_turret_G2.c"
	"${MPDir}/game/g_utils.c"
	"${MPDir}/game/g_vehicles.c"
	"${MPDir}/game/g_vehicleTurret.c"
	"${MPDir}/game/g_weapon.c"
	"${MPDir}/game/g_weather.c"
	"${MPDir}/game/NPC_move.c"
	"${MPDir}/game/NPC_behavior.c"
	"${MPDir}/game/NPC_AI_Path.c"
	"${MPDir}/game/NPC_steer.c"
	"${MPDir}/game/NPC_misc.c"
	"${MPDir}/game/NPC_sounds.c"
	"${MPDir}/game/NPC_spawn.c"
	"${MPDir}/game/NPC_stats.c"
	"${MPDir}/game/SpeederNPC.c"
	"${MPDir}/game/tri_coll_test.c"
	"${MPDir}/game/w_force.c"
	"${MPDir}/game/w_saber.c"
	"${MPDir}/game/w_saberblocking.c"
	"${MPDir}/game/WalkerNPC.c"
	"${MPDir}/game/ai.h"
	"${MPDir}/game/ai_main.h"
	"${MPDir}/game/anims.h"
	"${MPDir}/game/b_local.h"
	"${MPDir}/game/b_public.h"
	"${MPDir}/game/NPC_steer.h"
	"${MPDir}/game/bg_local.h"
	"${MPDir}/game/bg_public.h"
	"${MPDir}/game/bg_saga.h"
	"${MPDir}/game/bg_vehicles.h"
	"${MPDir}/game/bg_weapons.h"
	"${MPDir}/game/chars.h"
	"${MPDir}/game/g_camera.h"
	"${MPDir}/game/g_dynmusic.h"
	"${MPDir}/game/g_ICARUScb.h"
	"${MPDir}/game/g_local.h"
	"${MPDir}/game/g_nav.h"
	"${MPDir}/game/g_public.h"
	"${MPDir}/game/g_roff.h"
	"${MPDir}/game/g_team.h"
	"${MPDir}/game/g_xcvar.h"
	"${MPDir}/game/inv.h"
	"${MPDir}/game/match.h"
	"${SharedDir}/game/npc_headers.h"
	"${SharedDir}/game/say.h"
	"${SharedDir}/game/surfaceflags.h"
	"${MPDir}/game/teams.h"
	"${MPDir}/game/w_saber.h"
	)
source_group("game" FILES ${MPGameGameFiles})
set(MPGameFiles ${MPGameFiles} ${MPGameGameFiles})

# NPC code shared by the SP and MP games (shared/game, see g_npcshared.h)
set(MPGameSharedNPCFiles
	"${SharedDir}/game/g_npcshared.h"
	"${SharedDir}/game/NPC.c"
	"${SharedDir}/game/NPC_utils.c"
	"${SharedDir}/game/NPC_combat.c"
	"${SharedDir}/game/NPC_senses.c"
	"${SharedDir}/game/AI_Jedi.c"
	"${SharedDir}/game/AI_Stormtrooper.c"
	"${SharedDir}/game/NPC_reactions.c"
	"${SharedDir}/game/NPC_goal.c"
	"${SharedDir}/game/AI_Default.c"
	"${SharedDir}/game/AI_Utils.c"
	"${SharedDir}/game/AI_Vehicle.c"
	"${SharedDir}/game/AI_Animal.c"
	"${SharedDir}/game/AI_HazardTrooper.c"
	"${SharedDir}/game/AI_SandCreature.c"
	"${SharedDir}/game/AI_BobaFett.c"
	"${SharedDir}/game/AI_Wampa.c"
	"${SharedDir}/game/AI_Rancor.c"
	"${SharedDir}/game/AI_Seeker.c"
	"${SharedDir}/game/AI_Tusken.c"
	"${SharedDir}/game/AI_AssassinDroid.c"
	"${SharedDir}/game/AI_SaberDroid.c"
	"${SharedDir}/game/AI_RocketTrooper.c"
	"${SharedDir}/game/AI_GalakMech.c"
	"${SharedDir}/game/AI_Droid.c"
	"${SharedDir}/game/AI_Howler.c"
	"${SharedDir}/game/AI_Sniper.c"
	"${SharedDir}/game/AI_Grenadier.c"
	"${SharedDir}/game/AI_Civilian.c"
	"${SharedDir}/game/AI_Atst.c"
	"${SharedDir}/game/AI_Mark1.c"
	"${SharedDir}/game/AI_ImperialProbe.c"
	"${SharedDir}/game/AI_Sentry.c"
	"${SharedDir}/game/AI_Mark2.c"
	"${SharedDir}/game/AI_Interrogator.c"
	"${SharedDir}/game/AI_Remote.c"
	"${SharedDir}/game/AI_MineMonster.c"
	)
if(MSVC)
	# a call to a function the MP game does not declare is an error here (C would assume an implicit int function)
	set(MPGameSharedNPCSources ${MPGameSharedNPCFiles})
	list(FILTER MPGameSharedNPCSources INCLUDE REGEX "\\.c$")
	set_source_files_properties(${MPGameSharedNPCSources} PROPERTIES COMPILE_OPTIONS "/we4013")
endif()
source_group("game/shared npc" FILES ${MPGameSharedNPCFiles})
set(MPGameFiles ${MPGameFiles} ${MPGameSharedNPCFiles})

set(MPGameCommonFiles
	"${MPDir}/qcommon/q_shared.c"
	"${MPDir}/qcommon/disablewarnings.h"
	"${MPDir}/qcommon/q_shared.h"
	"${MPDir}/qcommon/tags.h"
	
	${SharedCommonFiles}
	)
source_group("common" FILES ${MPGameCommonFiles})
set(MPGameFiles ${MPGameFiles} ${MPGameCommonFiles})

set(MPGameCommonSafeFiles
	${SharedCommonSafeFiles}
	)
source_group("common/safe" FILES ${MPGameCommonSafeFiles})
set(MPGameFiles ${MPGameFiles} ${MPGameCommonSafeFiles})

set(MPGameCgameFiles
	"${SharedDir}/cgame/animtable.h"
	"${MPDir}/cgame/cg_public.h"
	)
source_group("cgame" FILES ${MPGameCgameFiles})
set(MPGameFiles ${MPGameFiles} ${MPGameCgameFiles})

set(MPGameRendererFiles
	"${MPDir}/rd-common/tr_types.h"
	)
source_group("rd-common" FILES ${MPGameRendererFiles})
set(MPGameFiles ${MPGameFiles} ${MPGameRendererFiles})

set(MPGameBotlibFiles
	"${MPDir}/botlib/be_aas.h"
	"${MPDir}/botlib/be_ai_char.h"
	"${MPDir}/botlib/be_ai_chat.h"
	"${MPDir}/botlib/be_ai_gen.h"
	"${MPDir}/botlib/be_ai_goal.h"
	"${MPDir}/botlib/be_ai_move.h"
	"${MPDir}/botlib/be_ai_weap.h"
	"${MPDir}/botlib/be_ea.h"
	"${MPDir}/botlib/botlib.h"
	)
source_group("botlib" FILES ${MPGameBotlibFiles})
set(MPGameFiles ${MPGameFiles} ${MPGameBotlibFiles})

set(MPGameG2Files
	"${MPDir}/ghoul2/G2.h"
	)
source_group("ghoul2" FILES ${MPGameG2Files})
set(MPGameFiles ${MPGameFiles} ${MPGameG2Files})

set(MPGameIcarusFiles
	"${MPDir}/icarus/interpreter.h"
	"${MPDir}/icarus/Q3_Interface.h"
	)
source_group("icarus" FILES ${MPGameIcarusFiles})
set(MPGameFiles ${MPGameFiles} ${MPGameIcarusFiles})

set(MPGameUiFiles
	"${MPDir}/ui/menudef.h"
	)
source_group("ui" FILES ${MPGameUiFiles})
set(MPGameFiles ${MPGameFiles} ${MPGameUiFiles})

add_library(${MPGame} SHARED ${MPGameFiles})

if(NOT MSVC)
	# remove "lib" prefix for .so/.dylib files
	set_target_properties(${MPGame} PROPERTIES PREFIX "")
endif()

if(MakeApplicationBundles AND BuildMPEngine)
	install(TARGETS ${MPGame}
		LIBRARY
		DESTINATION "${JKAInstallDir}/${MPEngine}.app/Contents/MacOS/SerenityJediEngine2027"
		COMPONENT ${JKAMPCoreComponent})
	install(TARGETS ${MPGame}
		LIBRARY
		DESTINATION "${JKAInstallDir}/${MPEngine}.app/Contents/MacOS/base"
		COMPONENT ${JKAMPCoreComponent})
elseif(WIN32)
	install(TARGETS ${MPGame}
		RUNTIME
		DESTINATION "${JKAInstallDir}/SerenityJediEngine2027"
		COMPONENT ${JKAMPCoreComponent})
	if (WIN64)
		# Don't do this on 32-bit Windows to avoid overwriting
		# vanilla JKA's DLLs
		install(TARGETS ${MPGame}
			RUNTIME
			DESTINATION "${JKAInstallDir}/base"
			COMPONENT ${JKAMPCoreComponent})
	endif()
else()
	install(TARGETS ${MPGame}
		LIBRARY
		DESTINATION "${JKAInstallDir}/SerenityJediEngine2027"
		COMPONENT ${JKAMPCoreComponent})
	install(TARGETS ${MPGame}
		LIBRARY
		DESTINATION "${JKAInstallDir}/base"
		COMPONENT ${JKAMPCoreComponent})
endif()

set_target_properties(${MPGame} PROPERTIES COMPILE_DEFINITIONS "${MPGameDefines}")

# Hide symbols not explicitly marked public.
set_property(TARGET ${MPGame} APPEND PROPERTY COMPILE_OPTIONS ${SERENITYJEDIENGINE2027_VISIBILITY_FLAGS})

set_target_properties(${MPGame} PROPERTIES INCLUDE_DIRECTORIES "${MPGameIncludeDirectories}")
set_target_properties(${MPGame} PROPERTIES PROJECT_LABEL "MP Game Library")
# Jolt powers the rigid-body things and map crates.
target_link_libraries(${MPGame} Jolt)
if(MPGameLibraries)
	target_link_libraries(${MPGame} ${MPGameLibraries})
endif(MPGameLibraries)
