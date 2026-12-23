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

#    Add Game Project
if(BuildSPGame)
	add_subdirectory("${SPDir}/game")
endif(BuildSPGame)

#    Add Modular Renderer project
add_subdirectory("${SPDir}/rd-vanilla")

#	Add rend2 JKA Renderer Project
if(BuildSPRend2 OR BuildJK2SPRdRend2)
	add_subdirectory("${SPDir}/rd-rend2")
endif(BuildSPRend2 OR BuildJK2SPRdRend2)

#    Add SerenityJediEngine2027 launcher project (Windows only)
if(WIN32)
	add_subdirectory("${SPDir}/launcher")
endif(WIN32)

#    Add Engine Project
if(BuildSPEngine OR BuildJK2SPEngine)
	# Libraries
	if(WIN32)
		set(SPEngineLibraries "winmm")
	endif(WIN32)
	# Defines
	set(SPEngineDefines ${SharedDefines} "_JK2EXE" "SP_GAME") # it's called JK2EXE but it really just means Singleplayer Exe

	set(SPEngineIncludeDirectories
		${SPEngineIncludeDirectories}
		${SharedDir}
		${SPDir}
		"${GSLIncludeDirectory}"
	"${SharedDir}/game"
	"${SharedDir}/cgame"
	"${SharedDir}/ui"
	"${SharedDir}/client"
	"${SharedDir}/qcommon"
	"${SharedDir}/icarus"
	"${SharedDir}/rd-common"
	)

	#    Dependencies
	# OpenAL (is optionally included for Windows)
	if(MSVC AND NOT WIN64)
		if(UseInternalOpenAL)
			# There's a libs/OpenAL32.lib
			# (mrw) TODO Is this actually required on windows? It is loaded at runtime, should not be linked?
			find_library(OpenALLibrary NAMES OpenAL32 PATHS "${SerenityJediEngine2027LibDir}")
			if(NOT OpenALLibrary)
				message(FATAL_ERROR "UseInternalOpenAL enabled, but lib/OpenAL32.lib not found!")
			endif(NOT OpenALLibrary)
			set(SPEngineLibraries ${SPEngineLibraries} ${OpenALLibrary})
		else(UseInternalOpenAL)
			find_package(OpenAL REQUIRED)
			set(SPEngineIncludeDirectories ${SPEngineIncludeDirectories} ${OPENAL_INCLUDE_DIR})
			set(SPEngineLibraries ${SPEngineLibraries} ${OPENAL_LIBRARY})
		endif(UseInternalOpenAL)

		set(SPEngineEAXFiles
			"${SharedDir}/client/eax/eax.h"
			"${SharedDir}/client/eax/EaxMan.h"
			)
		source_group("eax" FILES ${SPEngineEAXFiles})
		set(SPEngineFiles ${SPEngineFiles} ${SPEngineEAXFiles})
	endif()

	if(UseInternalSDL2)
		if(CMAKE_SIZEOF_VOID_P EQUAL 4)
			set(SPEngineLibraries
				${SPEngineLibraries}
				${SerenityJediEngine2027LibDir}/SDL2/lib/x86/SDL2main.lib
				${SerenityJediEngine2027LibDir}/SDL2/lib/x86/SerenityJediEngine2027-SDL2.lib
				)
		else()
			set(SPEngineLibraries
				${SPEngineLibraries}
				${SerenityJediEngine2027LibDir}/SDL2/lib/x64/SDL2main.lib
				${SerenityJediEngine2027LibDir}/SDL2/lib/x64/SerenityJediEngine2027-SDL2.lib
				)
		endif()

		set(SPEngineIncludeDirectories
			${SPEngineIncludeDirectories}
			${SerenityJediEngine2027LibDir}/SDL2/include
			)
	else()
		find_package(SDL2 REQUIRED CONFIG)
		if (TARGET SDL2::SDL2)
			set(SDL2_INCLUDE_DIRS "")
			set(SDL2_LIBRARIES SDL2::SDL2)
		endif()
		string(STRIP ${SDL2_LIBRARIES} SDL2_LIBRARIES)
		set(SPEngineIncludeDirectories ${SPEngineIncludeDirectories} ${SDL2_INCLUDE_DIRS})
		set(SPEngineLibraries ${SPEngineLibraries} ${SDL2_LIBRARIES})
	endif()

	#    Source Files

	# Client files
	set(SPEngineClientFiles
		"${SharedDir}/client/keys.h"
		"${SharedDir}/client/keycodes.h"

		"${SharedDir}/client/cl_cgame.cpp"
		"${SharedDir}/client/cl_cin.cpp"
		"${SharedDir}/client/cl_console.cpp"
		"${SharedDir}/client/cl_input.cpp"
		"${SharedDir}/client/cl_keys.cpp"
		"${SharedDir}/client/cl_main.cpp"
		"${SharedDir}/client/cl_avi.cpp"
		"${SharedDir}/client/cl_mp3.cpp"
		"${SharedDir}/client/cl_parse.cpp"
		"${SharedDir}/client/cl_scrn.cpp"
		"${SharedDir}/client/cl_ui.cpp"
		"${SharedDir}/client/cl_mp3.h"
		"${SharedDir}/client/client.h"
		"${SPDir}/client/client_ui.h"

		"${SharedDir}/client/snd_ambient.cpp"
		"${SharedDir}/client/snd_dma.cpp"
		"${SharedDir}/client/snd_mem.cpp"
		"${SharedDir}/client/snd_mix.cpp"
		"${SharedDir}/client/snd_music.cpp"
		"${SharedDir}/client/snd_ambient.h"
		"${SharedDir}/client/snd_local.h"
		"${SharedDir}/client/snd_music.h"
		"${SharedDir}/client/snd_public.h"

		"${SPDir}/client/vmachine.cpp"
		"${SPDir}/client/vmachine.h"
		)
	source_group("client" FILES ${SPEngineClientFiles})
	set(SPEngineFiles ${SPEngineFiles} ${SPEngineClientFiles})


	# qcommon files
	set(SPEngineCommonFiles
		"${SharedDir}/qcommon/cm_load.cpp"
		"${SharedDir}/qcommon/cm_patch.cpp"
		"${SharedDir}/qcommon/cm_polylib.cpp"
		"${SharedDir}/qcommon/cm_test.cpp"
		"${SharedDir}/qcommon/cm_trace.cpp"
		"${SharedDir}/qcommon/cm_local.h"
		"${SharedDir}/qcommon/cm_patch.h"
		"${SharedDir}/qcommon/cm_polylib.h"
		"${SharedDir}/qcommon/cm_public.h"

		"${SharedDir}/qcommon/cmd.cpp"
		"${SharedDir}/qcommon/common.cpp"
		"${SharedDir}/qcommon/cvar.cpp"

		"${SharedDir}/qcommon/files.cpp"

		"${SharedDir}/qcommon/md4.cpp"
		"${SharedDir}/qcommon/msg.cpp"
		"${SharedDir}/qcommon/net_chan.cpp"

		"${SharedDir}/qcommon/q_shared.c"
		"${SharedDir}/qcommon/q_shared.h"

		"${SharedDir}/qcommon/sstring.h"
		"${SharedDir}/qcommon/stringed_ingame.cpp"
		"${SharedDir}/qcommon/stringed_interface.cpp"
		"${SharedDir}/qcommon/stringed_ingame.h"
		"${SharedDir}/qcommon/stringed_interface.h"

		"${SPDir}/qcommon/strip.cpp"
		"${SharedDir}/qcommon/persistence.cpp"
		"${SharedDir}/qcommon/tags.h"
		"${SharedDir}/qcommon/z_memman_pc.cpp"
		"${SharedDir}/qcommon/qfiles.h"
		"${SharedDir}/qcommon/qcommon.h"
		"${SPDir}/qcommon/stv_version.h"
		"${SharedDir}/qcommon/timing.h"
		"${SharedDir}/qcommon/MiniHeap.h"

		"${SPDir}/qcommon/ojk_i_saved_game.h"
		"${SPDir}/qcommon/ojk_saved_game.h"
		"${SPDir}/qcommon/ojk_saved_game.cpp"
		"${SPDir}/qcommon/ojk_saved_game_helper.h"
		"${SPDir}/qcommon/ojk_saved_game_helper_fwd.h"
		"${SPDir}/qcommon/ojk_scope_guard.h"

		${SharedCommonFiles}
		)
	source_group("common" FILES ${SPEngineCommonFiles})
	set(SPEngineFiles ${SPEngineFiles} ${SPEngineCommonFiles})
	
	set(SPEngineCommonSafeFiles
		"${SharedDir}/qcommon/safe/files.cpp"
		"${SharedDir}/qcommon/safe/files.h"
		${SharedCommonSafeFiles}
		"${SPDir}/qcommon/safe/memory.h"
		)
	source_group("common/safe" FILES ${SPEngineCommonSafeFiles})
	set(SPEngineFiles ${SPEngineFiles} ${SPEngineCommonSafeFiles})


	# Server files
	set(SPEngineServerFiles
		"${SPDir}/server/exe_headers.cpp"
		"${SharedDir}/server/sv_ccmds.cpp"
		"${SharedDir}/server/sv_client.cpp"
		"${SharedDir}/server/sv_game.cpp"
		"${SharedDir}/server/sv_init.cpp"
		"${SharedDir}/server/sv_main.cpp"
		"${SPDir}/server/sv_savegame.cpp"
		"${SharedDir}/server/sv_snapshot.cpp"
		"${SharedDir}/server/sv_world.cpp"
		"${SPDir}/server/exe_headers.h"
		"${SharedDir}/server/server.h"
		)
	source_group("server" FILES ${SPEngineServerFiles})
	set(SPEngineFiles ${SPEngineFiles} ${SPEngineServerFiles})


	# Game files
	set(SPEngineGameFiles
		"${SharedDir}/game/genericparser2.cpp"
		"${SPDir}/game/channels.h"
		"${SharedDir}/game/anims.h"
		"${SharedDir}/game/b_public.h"
		"${SharedDir}/game/bg_public.h"
		"${SPDir}/game/bset.h"
		"${SPDir}/game/bstate.h"
		"${SPDir}/game/common_headers.h"
		"${SPDir}/game/g_functions.h"
		"${SPDir}/game/g_items.h"
		"${SharedDir}/game/g_local.h"
		"${SharedDir}/game/g_nav.h"
		"${SharedDir}/game/g_public.h"
		"${SPDir}/game/g_shared.h"
		"${SharedDir}/game/genericparser2.h"
		"${SPDir}/game/statindex.h"
		"${SharedDir}/game/teams.h"
		"${SPDir}/game/weapons.h"
		"${SharedDir}/game/surfaceflags.h"
		"${SharedDir}/game/ghoul2_shared.h"
		)
	source_group("game" FILES ${SPEngineGameFiles})
	set(SPEngineFiles ${SPEngineFiles} ${SPEngineGameFiles})


	# MP3 files
	set(SPEngineMP3Files
		"${SharedDir}/mp3code/cdct.c"
		"${SharedDir}/mp3code/csbt.c"
		"${SharedDir}/mp3code/csbtb.c"
		"${SharedDir}/mp3code/csbtl3.c"
		"${SharedDir}/mp3code/cup.c"
		"${SharedDir}/mp3code/cupini.c"
		"${SharedDir}/mp3code/cupl1.c"
		"${SharedDir}/mp3code/cupl3.c"
		"${SharedDir}/mp3code/cwin.c"
		"${SharedDir}/mp3code/cwinb.c"
		"${SharedDir}/mp3code/cwinm.c"
		"${SharedDir}/mp3code/hwin.c"
		"${SharedDir}/mp3code/l3dq.c"
		"${SharedDir}/mp3code/l3init.c"
		"${SharedDir}/mp3code/mdct.c"
		"${SharedDir}/mp3code/mhead.c"
		"${SharedDir}/mp3code/msis.c"
		"${SharedDir}/mp3code/towave.c"
		"${SharedDir}/mp3code/uph.c"
		"${SharedDir}/mp3code/upsf.c"
		"${SharedDir}/mp3code/wavep.c"
		"${SharedDir}/mp3code/config.h"
		"${SharedDir}/mp3code/htable.h"
		"${SharedDir}/mp3code/jdw.h"
		"${SharedDir}/mp3code/l3.h"
		"${SharedDir}/mp3code/mhead.h"
		"${SharedDir}/mp3code/mp3struct.h"
		"${SharedDir}/mp3code/port.h"
		"${SharedDir}/mp3code/small_header.h"
		"${SharedDir}/mp3code/tableawd.h"
		)
	source_group("mp3" FILES ${SPEngineMP3Files})
	set(SPEngineFiles ${SPEngineFiles} ${SPEngineMP3Files})

	set(SPEngineRendererFiles
		"${SharedDir}/rd-common/mdx_format.h"
		"${SharedDir}/rd-common/tr_public.h"
		"${SharedDir}/rd-common/tr_types.h"
		)
	source_group("renderer" FILES ${SPEngineRendererFiles})
	set(SPEngineFiles ${SPEngineFiles} ${SPEngineRendererFiles})

	# UI files
	set(SPEngineUIFiles
		"${SharedDir}/ui/ui_atoms.c"
		"${SharedDir}/ui/ui_pazaak.c"
		"${SharedDir}/ui/ui_pazaak.h"
		"${SharedDir}/ui/pazaak_core.c"
		"${SharedDir}/ui/pazaak_core.h"
		"${SPDir}/ui/ui_connect.cpp"
		"${SharedDir}/ui/ui_main.c"
		"${SharedDir}/ui/ui_saber.c"
		"${SharedDir}/ui/ui_shared.c"
		"${SharedDir}/ui/ui_syscalls.c"
		"${SPDir}/ui/gameinfo.h"
		"${SharedDir}/ui/menudef.h"
		"${SharedDir}/ui/ui_local.h"
		"${SharedDir}/ui/ui_public.h"
		"${SharedDir}/ui/ui_shared.h"
		)
	source_group("ui" FILES ${SPEngineUIFiles})
	set(SPEngineFiles ${SPEngineFiles} ${SPEngineUIFiles})


	# Ghoul2 files
	set(SPEngineGhoul2Files
		"${SharedDir}/ghoul2/G2.h"
		"${SharedDir}/ghoul2/ghoul2_gore.h"
		)
	source_group("ghoul2" FILES ${SPEngineGhoul2Files})
	set(SPEngineFiles ${SPEngineFiles} ${SPEngineGhoul2Files})


	# Server files
	set(SPEngineCGameFiles
		"${SharedDir}/cgame/cg_public.h"
		"${SharedDir}/cgame/animtable.h"
		)
	source_group("cgame" FILES ${SPEngineCGameFiles})
	set(SPEngineFiles ${SPEngineFiles} ${SPEngineCGameFiles})

	if(WIN32)
		set(SPEngineWin32Files
			"${SharedDir}/win32/resource.h"
			"${SPDir}/win32/SerenityJediEngine2027-SP.rc"
			)
		source_group("win32" FILES ${SPEngineWin32Files})
		set(SPEngineFiles ${SPEngineFiles} ${SPEngineWin32Files})
	endif()

	set(SPEngineSysFiles
		"${SharedDir}/sys/sys_main.cpp"
		"${SharedDir}/sys/sys_event.cpp"
		"${SharedDir}/sys/sys_local.h"
		"${SharedDir}/sys/sys_public.h"
		"${SharedDir}/sys/sys_loadlib.h"
		"${SharedDir}/sys/con_local.h"
		"${SharedDir}/sys/con_log.cpp"
		"${SharedDir}/sdl/sdl_qgl.h"
		"${SharedDir}/sdl/sdl_sound.cpp"
		"${SharedDir}/sdl/sdl_input.cpp"
		"${SharedDir}/sdl/sdl_window.cpp"
		"${SharedDir}/sdl/sdl_icon.h"
		)

	if(WIN32)
		set(SPEngineSysFiles
			${SPEngineSysFiles}
			"${SharedDir}/sys/sys_win32.cpp"
			"${SharedDir}/sys/con_passive.cpp"
			)
	else()
		set(SPEngineSysFiles
			${SPEngineSysFiles}
			"${SharedDir}/sys/sys_unix.cpp"
			"${SharedDir}/sys/con_tty.cpp"
			)
	endif()

	source_group("sys" FILES ${SPEngineSysFiles})
	set(SPEngineFiles ${SPEngineFiles} ${SPEngineSysFiles})

    # Transparently use our bundled minizip.
    list(APPEND SPEngineIncludeDirectories ${MINIZIP_INCLUDE_DIRS})
    list(APPEND SPEngineLibraries          ${MINIZIP_LIBRARIES})

    # Transparently use either bundled or system zlib.
    list(APPEND SPEngineIncludeDirectories ${ZLIB_INCLUDE_DIR})
    list(APPEND SPEngineLibraries          ${ZLIB_LIBRARIES})

	# project macro so we can invoke it twice: for jk2 and for ja
	function(add_sp_project ProjectName Label SPDirName InstallDir Component)
		if(MakeApplicationBundles)
			set_source_files_properties(${SPDirName}/macosx/SerenityJediEngine2027.icns PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
			set(SPEngineFiles ${SPEngineFiles} ${SPDirName}/macosx/SerenityJediEngine2027.icns)
			set_source_files_properties(${SPDirName}/macosx/English.lproj/InfoPlist.strings PROPERTIES MACOSX_PACKAGE_LOCATION Resources/English.lproj)
			set(SPEngineFiles ${SPEngineFiles} ${SPDirName}/macosx/English.lproj/InfoPlist.strings)
		endif(MakeApplicationBundles)

		if(WIN32)
			add_executable(${ProjectName} WIN32 ${SPEngineFiles})
			if(UseInternalSDL2)
				if(CMAKE_SIZEOF_VOID_P EQUAL 4)
					set(SPEngineExtraInstallFiles
						${SerenityJediEngine2027LibDir}/SDL2/bin/x86/SerenityJediEngine2027-SDL2.dll
						)
				else()
					set(SPEngineExtraInstallFiles
						${SerenityJediEngine2027LibDir}/SDL2/bin/x64/SerenityJediEngine2027-SDL2.dll
						)
				endif()
			endif()
		else(WIN32)
			if(MakeApplicationBundles)
				add_executable(${ProjectName} MACOSX_BUNDLE ${SPEngineFiles})
				set_target_properties(${ProjectName} PROPERTIES MACOSX_BUNDLE_INFO_PLIST "${SPDirName}/macosx/SerenityJediEngine2027Info.plist")
			else(MakeApplicationBundles)
				add_executable(${ProjectName} ${SPEngineFiles})
			endif(MakeApplicationBundles)
		endif(WIN32)

		if(MakeApplicationBundles)
			install(TARGETS ${ProjectName}
				BUNDLE
				DESTINATION ${InstallDir}
				COMPONENT ${Component})
		else(MakeApplicationBundles)
			install(TARGETS ${ProjectName}
				RUNTIME
				DESTINATION ${InstallDir}
				COMPONENT ${Component})
			if(SPEngineExtraInstallFiles)
				install(FILES ${SPEngineExtraInstallFiles}
					DESTINATION ${InstallDir}
					COMPONENT ${Component})
			endif()
		endif(MakeApplicationBundles)

		set_target_properties(${ProjectName} PROPERTIES COMPILE_DEFINITIONS "${SPEngineDefines}")

		# Hide symbols not explicitly marked public.
		set_property(TARGET ${ProjectName} APPEND PROPERTY COMPILE_OPTIONS ${SERENITYJEDIENGINE2027_VISIBILITY_FLAGS})

		set_target_properties(${ProjectName} PROPERTIES INCLUDE_DIRECTORIES "${SPEngineIncludeDirectories}")
		set_target_properties(${ProjectName} PROPERTIES PROJECT_LABEL ${Label})
		if(SPEngineLibraries)
			target_link_libraries(${ProjectName} ${SPEngineLibraries})
		endif(SPEngineLibraries)
	endfunction(add_sp_project)
	if(BuildSPEngine)
		add_sp_project(${SPEngine} "SP Client" ${SPDir} ${JKAInstallDir} ${JKASPClientComponent})
	endif(BuildSPEngine)
	if(BuildJK2SPEngine)
		set(SPEngineDefines ${SPEngineDefines} "JK2_MODE")
		add_sp_project(${JK2SPEngine} "JK2 SP Client" ${JK2SPDir} ${JK2InstallDir} ${JK2SPClientComponent})
	endif(BuildJK2SPEngine)

endif(BuildSPEngine OR BuildJK2SPEngine)

# files of shared/ that SP and MP both build: C in MP, C++ here
set_source_files_properties(
	"${SharedDir}/qcommon/q_shared.c"
	"${SharedDir}/ui/pazaak_core.c"
	"${SharedDir}/ui/ui_atoms.c"
	"${SharedDir}/ui/ui_main.c"
	"${SharedDir}/ui/ui_pazaak.c"
	"${SharedDir}/ui/ui_saber.c"
	"${SharedDir}/ui/ui_shared.c"
	"${SharedDir}/ui/ui_syscalls.c"
	PROPERTIES LANGUAGE CXX)
