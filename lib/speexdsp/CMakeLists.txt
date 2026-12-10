# SpeexDSP 1.2.1 (xiph.org, BSD licence: see COPYING) - acoustic echo cancellation for the MP voice chat: what the
# game plays through the speakers is taken out of the microphone again.
#
# Bundled from the speexdsp-1.2.1 release tarball (sha256 8c777343e4a6399569c72abc38a95b24db56882c83dbdb6c6424a5f4aeb54d3d):
# only what the echo canceller (mdf.c) and its residual echo suppressor (preprocess.c) need, floating point with the
# smallft FFT, as the release's own Windows configuration builds it. include/speex/speexdsp_config_types.h is written
# by hand (the release generates it).

add_library(bundled_speexdsp STATIC
	src/mdf.c
	src/preprocess.c
	src/fftwrap.c
	src/filterbank.c
	src/smallft.c
)
target_include_directories(bundled_speexdsp
	PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
	PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(bundled_speexdsp PRIVATE FLOATING_POINT USE_SMALLFT EXPORT=)
if(MSVC)
	target_compile_definitions(bundled_speexdsp PRIVATE _CRT_SECURE_NO_WARNINGS)
	target_compile_options(bundled_speexdsp PRIVATE /W1 /wd4244 /wd4267 /wd4305 /wd4996)
	set_target_properties(bundled_speexdsp PROPERTIES VS_GLOBAL_EnableMicrosoftCodeAnalysis false VS_GLOBAL_MSBuildWarningsAsMessages MSB8061)
endif()
set_property(TARGET bundled_speexdsp PROPERTY POSITION_INDEPENDENT_CODE True)
