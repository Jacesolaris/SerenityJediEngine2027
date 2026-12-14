# Jolt Physics 5.7.0 (MIT licence, see LICENSE here; https://github.com/jrouwe/JoltPhysics) - the rigid body physics
# of the things (crates that tip, roll and lie aslant; g_thingPhysics 2). Only the library (the Jolt folder of the
# release), built static into the SP and MP game modules. Set up for MovieDuels:
# - x64 with SSE4.1/4.2 only (no AVX/AVX2/FMA/F16C/LZCNT/TZCNT), so it runs on every PC MovieDuels runs on;
# - the DLL C runtime (/MD) like the rest of MovieDuels, no GPU compute, no debug renderer, no profiler, no object
#   streams, no asserts, single precision.
set(PHYSICS_REPO_ROOT ${CMAKE_CURRENT_SOURCE_DIR})

set(USE_SSE4_1 ON)
set(USE_SSE4_2 ON)
set(USE_AVX OFF)
set(USE_AVX2 OFF)
set(USE_AVX512 OFF)
set(USE_LZCNT OFF)
set(USE_TZCNT OFF)
set(USE_F16C OFF)
set(USE_FMADD OFF)
set(JPH_USE_DX12 OFF)
set(JPH_USE_VK OFF)
set(JPH_USE_MTL OFF)
set(JPH_USE_CPU_COMPUTE OFF)
set(JPH_BUILD_SHARED_LIBS OFF)
set(ENABLE_OBJECT_STREAM OFF)
set(DEBUG_RENDERER_IN_DEBUG_AND_RELEASE OFF)
set(DEBUG_RENDERER_IN_DISTRIBUTION OFF)
set(PROFILER_IN_DEBUG_AND_RELEASE OFF)
set(PROFILER_IN_DISTRIBUTION OFF)
set(FLOATING_POINT_EXCEPTIONS_ENABLED OFF)
set(USE_ASSERTS OFF)
set(DOUBLE_PRECISION OFF)
set(CROSS_PLATFORM_DETERMINISTIC OFF)
set(TRACK_BROADPHASE_STATS OFF)
set(TRACK_NARROWPHASE_STATS OFF)
set(JPH_TRACK_SIMULATION_STATS OFF)

include(${PHYSICS_REPO_ROOT}/Jolt/Jolt.cmake)

if(MSVC)
	# its own warnings are not ours (MovieDuels builds at /W3 and does code analysis of its own files only)
	target_compile_options(Jolt PRIVATE /W0 /wd4577)
	set_target_properties(Jolt PROPERTIES VS_GLOBAL_EnableMicrosoftCodeAnalysis false VS_GLOBAL_MSBuildWarningsAsMessages MSB8061)
endif()
set_target_properties(Jolt PROPERTIES FOLDER "Libraries")
