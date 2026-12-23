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

# Check for dependencies first

set(MPVanillaRendererIncludeDirectories ${MPDir})
set(MPVanillaRendererIncludeDirectories
	${MPVanillaRendererIncludeDirectories}
	${SharedDir}
	${MPDir}
	"${MPDir}/rd-vanilla"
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

set(MPVanillaRendererFiles
	"${SharedDir}/rd-vanilla/glext.h"
	"${SharedDir}/rd-vanilla/qgl.h"
	"${SharedDir}/rd-vanilla/G2_API.cpp"
	"${SharedDir}/rd-vanilla/G2_bolts.cpp"
	"${SharedDir}/rd-vanilla/G2_bones.cpp"
	"${SharedDir}/rd-vanilla/G2_misc.cpp"
	"${SharedDir}/rd-vanilla/G2_surfaces.cpp"
	"${SharedDir}/rd-vanilla/tr_arb.cpp"
	"${SharedDir}/rd-vanilla/tr_backend.cpp"
	"${SharedDir}/rd-vanilla/tr_bsp.cpp"
	"${SharedDir}/rd-vanilla/tr_cmds.cpp"
	"${SharedDir}/rd-vanilla/tr_curve.cpp"
	"${MPDir}/rd-vanilla/tr_decals.cpp"
	"${SharedDir}/rd-vanilla/tr_ghoul2.cpp"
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
	"${SharedDir}/rd-vanilla/tr_subs.cpp"
	"${SharedDir}/rd-vanilla/tr_surface.cpp"
	"${SharedDir}/rd-vanilla/tr_surfacesprites.cpp"
	"${SharedDir}/rd-vanilla/tr_world.cpp"
	"${SharedDir}/rd-vanilla/tr_WorldEffects.cpp"
	"${SharedDir}/rd-vanilla/tr_WorldEffects.h"
	"${SharedDir}/rd-vanilla/tr_meshcloth.cpp"
	"${SharedDir}/rd-vanilla/tr_meshcloth.h"
	)
source_group("renderer" FILES ${MPVanillaRendererFiles})

set(MPVanillaRendererGhoul2Files
	"${MPDir}/ghoul2/g2_local.h"
	"${SharedDir}/game/ghoul2_shared.h"
	"${MPDir}/ghoul2/G2_gore.cpp"
	"${SharedDir}/ghoul2/ghoul2_gore.h")
source_group("ghoul2" FILES ${MPVanillaRendererGhoul2Files})
set(MPVanillaRendererFiles ${MPVanillaRendererFiles} ${MPVanillaRendererGhoul2Files})

set(MPVanillaRendererRdCommonFiles
	"${SharedDir}/rd-common/mdx_format.h"
	"${SharedDir}/rd-common/tr_common.h"
	"${SharedDir}/rd-common/tr_font.cpp"
	"${SharedDir}/rd-common/tr_font.h"
	"${SharedDir}/rd-common/tr_image_load.cpp"
	"${SharedDir}/rd-common/tr_image_jpg.cpp"
	"${SharedDir}/rd-common/tr_image_tga.cpp"
	"${SharedDir}/rd-common/tr_image_png.cpp"
	"${SharedDir}/rd-common/tr_noise.cpp"
	"${SharedDir}/rd-common/tr_public.h"
	"${SharedDir}/rd-common/tr_types.h")
source_group("rd-common" FILES ${MPVanillaRendererRdCommonFiles})
set(MPVanillaRendererFiles ${MPVanillaRendererFiles} ${MPVanillaRendererRdCommonFiles})

set(MPVanillaRendererCommonFiles
	"${SharedDir}/qcommon/matcomp.cpp"
	"${MPDir}/qcommon/q_shared.cpp"
	
	${SharedCommonFiles})
source_group("common" FILES ${MPVanillaRendererCommonFiles})
set(MPVanillaRendererFiles ${MPVanillaRendererFiles} ${MPVanillaRendererCommonFiles})

set(MPVanillaRendererCommonSafeFiles
	${SharedCommonSafeFiles}
	)
source_group("common/safe" FILES ${MPVanillaRendererCommonSafeFiles})
set(MPVanillaRendererFiles ${MPVanillaRendererFiles} ${MPVanillaRendererCommonSafeFiles})

# Transparently use either bundled or system libjpeg.
list(APPEND MPVanillaRendererIncludeDirectories ${JPEG_INCLUDE_DIR})
list(APPEND MPVanillaRendererLibraries          ${JPEG_LIBRARIES})

# Transparently use either bundled or system libpng.  Order is important --
# libpng used zlib, so it must come before it on the linker command line.
list(APPEND MPVanillaRendererIncludeDirectories ${PNG_INCLUDE_DIRS})
list(APPEND MPVanillaRendererLibraries          ${PNG_LIBRARIES})

# Transparently use either bundled or system zlib.
list(APPEND MPVanillaRendererIncludeDirectories ${ZLIB_INCLUDE_DIR})
list(APPEND MPVanillaRendererLibraries          ${ZLIB_LIBRARIES})

# Transparently use our bundled minizip.
list(APPEND MPVanillaRendererIncludeDirectories ${MINIZIP_INCLUDE_DIRS})
list(APPEND MPVanillaRendererLibraries          ${MINIZIP_LIBRARIES})

find_package(OpenGL REQUIRED)
set(MPVanillaRendererIncludeDirectories ${MPVanillaRendererIncludeDirectories} ${OPENGL_INCLUDE_DIR})
set(MPVanillaRendererLibraries ${MPVanillaRendererLibraries} ${OPENGL_LIBRARIES})

set(MPVanillaRendererIncludeDirectories ${MPVanillaRendererIncludeDirectories} ${SerenityJediEngine2027LibDir})
add_library(${MPVanillaRenderer} SHARED ${MPVanillaRendererFiles})

if(NOT MSVC)
	# remove "lib" prefix for .so/.dylib files
	set_target_properties(${MPVanillaRenderer} PROPERTIES PREFIX "")
endif()

if(WIN32)
	install(TARGETS ${MPVanillaRenderer}
		RUNTIME
		DESTINATION ${JKAInstallDir}
		COMPONENT ${JKAMPClientComponent})
else(WIN32)
	if(MakeApplicationBundles AND BuildMPEngine)
		install(TARGETS ${MPVanillaRenderer}
			LIBRARY
			DESTINATION "${JKAInstallDir}/${MPEngine}.app/Contents/MacOS/"
			COMPONENT ${JKAMPClientComponent})
	else()
		install(TARGETS ${MPVanillaRenderer}
			LIBRARY
			DESTINATION ${JKAInstallDir}
			COMPONENT ${JKAMPClientComponent})
	endif()
endif()

set_target_properties(${MPVanillaRenderer} PROPERTIES COMPILE_DEFINITIONS "${SharedDefines}")

# Hide symbols not explicitly marked public.
set_property(TARGET ${MPVanillaRenderer} APPEND PROPERTY COMPILE_OPTIONS ${SERENITYJEDIENGINE2027_VISIBILITY_FLAGS})

set_target_properties(${MPVanillaRenderer} PROPERTIES INCLUDE_DIRECTORIES "${MPVanillaRendererIncludeDirectories}")
set_target_properties(${MPVanillaRenderer} PROPERTIES PROJECT_LABEL "MP Vanilla Renderer")
target_link_libraries(${MPVanillaRenderer} ${MPVanillaRendererLibraries})
