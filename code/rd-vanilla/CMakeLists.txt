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

if(BuildSPRdVanilla OR BuildJK2SPRdVanilla)

	set(SPRDVanillaRendererIncludeDirectories ${SPDir})
	set(SPRDVanillaRendererIncludeDirectories
		${SharedDir}
		${SPRDVanillaRendererIncludeDirectories}
		"${SPDir}/rd-vanilla"
		"${SharedDir}/rd-vanilla"
		"${GSLIncludeDirectory}"
	"${SharedDir}/game"
	"${SharedDir}/cgame"
	"${SharedDir}/ui"
	"${SharedDir}/client"
	"${SharedDir}/qcommon"
	"${SharedDir}/icarus"
	"${SharedDir}/rd-common"
		)

	# Modular Renderer crap (let's hope this works..)

	# Defines
	set(SPRDVanillaDefines ${SharedDefines} "RENDERER" "_JK2EXE" "SP_GAME")

	# Files

	# GHOUL 2
	set(SPRDVanillaG2Files
		"${SharedDir}/ghoul2/G2.h"
		"${SharedDir}/ghoul2/ghoul2_gore.h"
		"${SharedDir}/rd-vanilla/G2_API.cpp"
		"${SharedDir}/rd-vanilla/G2_bolts.cpp"
		"${SharedDir}/rd-vanilla/G2_bones.cpp"
		"${SharedDir}/rd-vanilla/G2_misc.cpp"
		"${SharedDir}/rd-vanilla/G2_surfaces.cpp"
		)
	source_group("ghoul2" FILES ${SPRDVanillaG2Files})
	set(SPRDVanillaFiles ${SPRDVanillaFiles} ${SPRDVanillaG2Files})

    # Transparently use either bundled or system jpeg.
    list(APPEND SPRDVanillaRendererIncludeDirectories ${JPEG_INCLUDE_DIR})
    list(APPEND SPRDVanillaRendererLibraries          ${JPEG_LIBRARIES})

    # Transparently use either bundled or system libpng.  Order is important --
    # libpng used zlib, so it must come before it on the linker command line.
    list(APPEND SPRDVanillaRendererIncludeDirectories ${PNG_INCLUDE_DIRS})
    list(APPEND SPRDVanillaRendererLibraries          ${PNG_LIBRARIES})

    # Transparently use either bundled or system zlib.
    list(APPEND SPRDVanillaRendererIncludeDirectories ${ZLIB_INCLUDE_DIR})
    list(APPEND SPRDVanillaRendererLibraries          ${ZLIB_LIBRARIES})

    # Transparently use our bundled minizip.
    list(APPEND SPRDVanillaRendererIncludeDirectories ${MINIZIP_INCLUDE_DIRS})
    list(APPEND SPRDVanillaRendererLibraries          ${MINIZIP_LIBRARIES})

    # Transparantly make use of all renderer directories
    list(APPEND SPRDVanillaRendererIncludeDirectories "${SPDir}/rd-common")
    list(APPEND SPRDVanillaRendererIncludeDirectories "${SPDir}/rd-vanilla")

	# Misc files
	set(SPRDVanillaCommonFiles
		"${SharedDir}/qcommon/matcomp.cpp"
		"${SharedDir}/qcommon/q_shared.c"
		"${SharedDir}/qcommon/q_shared.h"
		"${SPDir}/qcommon/ojk_i_saved_game.h"
		"${SPDir}/qcommon/ojk_saved_game_class_archivers.h"
		"${SPDir}/qcommon/ojk_saved_game_helper.h"
		"${SPDir}/qcommon/ojk_saved_game_helper_fwd.h"
		"${SPDir}/qcommon/ojk_scope_guard.h"
		${SharedCommonFiles}
		)
	source_group("common" FILES ${SPRDVanillaCommonFiles})
	set(SPRDVanillaFiles ${SPRDVanillaFiles} ${SPRDVanillaCommonFiles})

	# Misc files
	set(SPRDVanillaCommonSafeFiles
		${SharedCommonSafeFiles}
		)
	source_group("common/safe" FILES ${SPRDVanillaCommonSafeFiles})
	set(SPRDVanillaFiles ${SPRDVanillaFiles} ${SPRDVanillaCommonSafeFiles})

	# main files
	set(SPRDVanillaMainFiles
		"${SharedDir}/rd-vanilla/glext.h"
		"${SharedDir}/rd-vanilla/qgl.h"
		"${SharedDir}/rd-vanilla/tr_arb.cpp"
		"${SharedDir}/rd-vanilla/tr_backend.cpp"
		"${SharedDir}/rd-vanilla/tr_bsp.cpp"
		"${SharedDir}/rd-vanilla/tr_cmds.cpp"
		"${SharedDir}/rd-vanilla/tr_curve.cpp"
		"${SPDir}/rd-vanilla/tr_draw.cpp"
		"${SharedDir}/rd-vanilla/tr_ghoul2.cpp"
		"${SharedDir}/rd-vanilla/tr_meshcloth.cpp"
		"${SharedDir}/rd-vanilla/tr_meshcloth.h"
		"${SharedDir}/rd-vanilla/tr_image.cpp"
		"${SharedDir}/rd-vanilla/tr_init.cpp"
		"${SharedDir}/rd-vanilla/tr_light.cpp"
		"${SharedDir}/rd-vanilla/tr_local.h"
		"${SharedDir}/rd-vanilla/tr_main.cpp"
		"${SharedDir}/rd-vanilla/tr_marks.cpp"
		"${SharedDir}/rd-vanilla/tr_mesh.cpp"
		"${SharedDir}/rd-vanilla/tr_model.cpp"
		"${SharedDir}/rd-vanilla/tr_quicksprite.cpp"
		"${SharedDir}/rd-vanilla/tr_quicksprite.h"
		"${SharedDir}/rd-vanilla/tr_smp.cpp"
		"${SharedDir}/rd-vanilla/tr_scene.cpp"
		"${SharedDir}/rd-vanilla/tr_shade.cpp"
		"${SharedDir}/rd-vanilla/tr_shade_calc.cpp"
		"${SharedDir}/rd-vanilla/tr_shader.cpp"
		"${SharedDir}/rd-vanilla/tr_shadows.cpp"
		"${SharedDir}/rd-vanilla/tr_skin.cpp"
		"${SharedDir}/rd-vanilla/tr_sky.cpp"
		"${SPDir}/rd-vanilla/tr_stl.cpp"
		"${SPDir}/rd-vanilla/tr_stl.h"
		"${SharedDir}/rd-vanilla/tr_subs.cpp"
		"${SharedDir}/rd-vanilla/tr_surface.cpp"
		"${SharedDir}/rd-vanilla/tr_surfacesprites.cpp"
		"${SharedDir}/rd-vanilla/tr_world.cpp"
		"${SharedDir}/rd-vanilla/tr_WorldEffects.cpp"
		"${SharedDir}/rd-vanilla/tr_WorldEffects.h"
		)
	source_group("renderer" FILES ${SPRDVanillaMainFiles})
	set(SPRDVanillaFiles ${SPRDVanillaFiles} ${SPRDVanillaMainFiles})

	set(SPRDVanillaRdCommonFiles
		"${SharedDir}/rd-common/mdx_format.h"
		"${SharedDir}/rd-common/tr_common.h"
		"${SharedDir}/rd-common/tr_font.cpp"
		"${SharedDir}/rd-common/tr_font.h"
		"${SharedDir}/rd-common/tr_image_load.cpp"
		"${SharedDir}/rd-common/tr_image_jpg.cpp"
		"${SPDir}/rd-common/tr_video_encoder.cpp"
		"${SharedDir}/rd-common/tr_image_tga.cpp"
		"${SharedDir}/rd-common/tr_image_png.cpp"
		"${SharedDir}/rd-common/tr_noise.cpp"
		"${SharedDir}/rd-common/tr_public.h"
		"${SharedDir}/rd-common/tr_types.h")
	source_group("rd-common" FILES ${SPRDVanillaRdCommonFiles})
	set(SPRDVanillaFiles ${SPRDVanillaFiles} ${SPRDVanillaRdCommonFiles})

	find_package(OpenGL REQUIRED)
	set(SPRDVanillaRendererIncludeDirectories ${SPRDVanillaRendererIncludeDirectories} ${OPENGL_INCLUDE_DIR})
	set(SPRDVanillaRendererLibraries ${SPRDVanillaRendererLibraries} ${OPENGL_LIBRARIES})

	set(SPRDVanillaRendererIncludeDirectories ${SPRDVanillaRendererIncludeDirectories} ${SerenityJediEngine2027LibDir})

	function(add_sp_renderer_project ProjectName Label EngineName InstallDir Component)
		add_library(${ProjectName} SHARED ${SPRDVanillaFiles})
		if(NOT MSVC)
			# remove "lib" prefix for .so/.dylib files
			set_target_properties(${ProjectName} PROPERTIES PREFIX "")
		endif()

		if(WIN32)
			install(TARGETS ${ProjectName}
				RUNTIME
				DESTINATION ${InstallDir}
				COMPONENT ${Component})
		else(WIN32)
			if(MakeApplicationBundles AND (BuildSPEngine OR BuildJK2SPEngine))
				install(TARGETS ${ProjectName}
					LIBRARY
					DESTINATION "${InstallDir}/${EngineName}.app/Contents/MacOS/"
					COMPONENT ${Component})
			else()
				install(TARGETS ${ProjectName}
					LIBRARY
					DESTINATION ${InstallDir}
					COMPONENT ${Component})
			endif()
		endif()

		set_target_properties(${ProjectName} PROPERTIES COMPILE_DEFINITIONS "${SPRDVanillaDefines}")

		# Hide symbols not explicitly marked public.
		set_property(TARGET ${ProjectName} APPEND PROPERTY COMPILE_OPTIONS ${SERENITYJEDIENGINE2027_VISIBILITY_FLAGS})

		set_target_properties(${ProjectName} PROPERTIES INCLUDE_DIRECTORIES "${SPRDVanillaRendererIncludeDirectories}")
		set_target_properties(${ProjectName} PROPERTIES PROJECT_LABEL ${Label})

		target_link_libraries(${ProjectName} ${SPRDVanillaRendererLibraries})
	endfunction(add_sp_renderer_project)

	if(BuildSPRdVanilla)
		add_sp_renderer_project(${SPRDVanillaRenderer} "SP Vanilla Renderer" ${SPEngine} ${JKAInstallDir} ${JKASPClientComponent})
	endif(BuildSPRdVanilla)
	if(BuildJK2SPRdVanilla)
		set(SPRDVanillaDefines ${SPRDVanillaDefines} "JK2_MODE")
		add_sp_renderer_project(${JK2SPVanillaRenderer} "JK2 SP Vanilla Renderer" ${JK2SPEngine} ${JK2InstallDir} ${JK2SPClientComponent})
	endif(BuildJK2SPRdVanilla)

endif(BuildSPRdVanilla OR BuildJK2SPRdVanilla)

# files of shared/ that SP and MP both build: C in MP, C++ here
set_source_files_properties(
	"${SharedDir}/qcommon/q_shared.c"
	PROPERTIES LANGUAGE CXX)
