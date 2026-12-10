# RNNoise 0.2 (xiph.org, BSD licence: see COPYING) - neural noise suppression and speech probability for the MP
# voice chat.
#
# Bundled from the rnnoise-0.2 release tarball (sha256 90fce4b00b9ff24c08dbfe31b82ffd43bae383d85c5535676d28b0a2b11c0d37):
# include/rnnoise.h and src/ without the two training tools (dump_features.c, write_weights.c). The default model is
# compiled in (src/rnnoise_data.c). Built for plain SSE2: of src/x86/ only the headers are here (the SSE4.1 / AVX2
# variants with run-time CPU detection are left out).

add_library(bundled_rnnoise STATIC
	src/denoise.c
	src/rnn.c
	src/pitch.c
	src/kiss_fft.c
	src/celt_lpc.c
	src/nnet.c
	src/nnet_default.c
	src/parse_lpcnet_weights.c
	src/rnnoise_data.c
	src/rnnoise_tables.c
)
target_include_directories(bundled_rnnoise
	PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
	PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
# a static library: no dllexport on the API
target_compile_definitions(bundled_rnnoise PUBLIC RNNOISE_EXPORT=)
if(MSVC)
	target_compile_definitions(bundled_rnnoise PRIVATE _CRT_SECURE_NO_WARNINGS)
	target_compile_options(bundled_rnnoise PRIVATE /W1 /wd4244 /wd4267 /wd4305 /wd4996)
	# MSVC never defines __SSE2__; src/x86/x86_arch_macros.h does it from these (every x64 CPU has SSE2), so
	# vec.h takes its SSE path (vec_avx.h emulates the AVX it needs)
	if(CMAKE_SIZEOF_VOID_P EQUAL 8)
		target_compile_definitions(bundled_rnnoise PRIVATE OPUS_X86_MAY_HAVE_SSE OPUS_X86_MAY_HAVE_SSE2)
	endif()
	set_target_properties(bundled_rnnoise PROPERTIES VS_GLOBAL_EnableMicrosoftCodeAnalysis false VS_GLOBAL_MSBuildWarningsAsMessages MSB8061)
endif()
set_property(TARGET bundled_rnnoise PROPERTY POSITION_INDEPENDENT_CODE True)
