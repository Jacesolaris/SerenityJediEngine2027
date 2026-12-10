# Opus 1.6.1 (xiph.org, BSD licence: see COPYING) - the voice codec of the MP voice chat.
#
# Bundled from the opus-1.6.1 release tarball (sha256 6ffcb593207be92584df15b32466ed64bbec99109f007c82205f0194572411a1):
# include/, the .h files of celt/, silk/, silk/float/ and src/, and the .c files of the release's CELT_SOURCES,
# SILK_SOURCES, SILK_SOURCES_FLOAT, OPUS_SOURCES and OPUS_SOURCES_FLOAT (celt_sources.mk, silk_sources.mk,
# opus_sources.mk). The neural-network parts (dnn/: deep PLC, DRED, OSCE; 22 MB of model data) are left out, they
# are off by default. Plain C float build without the x86 intrinsics files - one mono voice stream at 48 kHz needs
# no more.

set(OPUS_CELT
	celt/bands.c
	celt/celt.c
	celt/celt_encoder.c
	celt/celt_decoder.c
	celt/cwrs.c
	celt/entcode.c
	celt/entdec.c
	celt/entenc.c
	celt/kiss_fft.c
	celt/laplace.c
	celt/mathops.c
	celt/mdct.c
	celt/modes.c
	celt/pitch.c
	celt/celt_lpc.c
	celt/quant_bands.c
	celt/rate.c
	celt/vq.c
)
set(OPUS_SILK
	silk/CNG.c
	silk/code_signs.c
	silk/init_decoder.c
	silk/decode_core.c
	silk/decode_frame.c
	silk/decode_parameters.c
	silk/decode_indices.c
	silk/decode_pulses.c
	silk/decoder_set_fs.c
	silk/dec_API.c
	silk/enc_API.c
	silk/encode_indices.c
	silk/encode_pulses.c
	silk/gain_quant.c
	silk/interpolate.c
	silk/LP_variable_cutoff.c
	silk/NLSF_decode.c
	silk/NSQ.c
	silk/NSQ_del_dec.c
	silk/PLC.c
	silk/shell_coder.c
	silk/tables_gain.c
	silk/tables_LTP.c
	silk/tables_NLSF_CB_NB_MB.c
	silk/tables_NLSF_CB_WB.c
	silk/tables_other.c
	silk/tables_pitch_lag.c
	silk/tables_pulses_per_block.c
	silk/VAD.c
	silk/control_audio_bandwidth.c
	silk/quant_LTP_gains.c
	silk/VQ_WMat_EC.c
	silk/HP_variable_cutoff.c
	silk/NLSF_encode.c
	silk/NLSF_VQ.c
	silk/NLSF_unpack.c
	silk/NLSF_del_dec_quant.c
	silk/process_NLSFs.c
	silk/stereo_LR_to_MS.c
	silk/stereo_MS_to_LR.c
	silk/check_control_input.c
	silk/control_SNR.c
	silk/init_encoder.c
	silk/control_codec.c
	silk/A2NLSF.c
	silk/ana_filt_bank_1.c
	silk/biquad_alt.c
	silk/bwexpander_32.c
	silk/bwexpander.c
	silk/debug.c
	silk/decode_pitch.c
	silk/inner_prod_aligned.c
	silk/lin2log.c
	silk/log2lin.c
	silk/LPC_analysis_filter.c
	silk/LPC_inv_pred_gain.c
	silk/table_LSF_cos.c
	silk/NLSF2A.c
	silk/NLSF_stabilize.c
	silk/NLSF_VQ_weights_laroia.c
	silk/pitch_est_tables.c
	silk/resampler.c
	silk/resampler_down2_3.c
	silk/resampler_down2.c
	silk/resampler_private_AR2.c
	silk/resampler_private_down_FIR.c
	silk/resampler_private_IIR_FIR.c
	silk/resampler_private_up2_HQ.c
	silk/resampler_rom.c
	silk/sigm_Q15.c
	silk/sort.c
	silk/sum_sqr_shift.c
	silk/stereo_decode_pred.c
	silk/stereo_encode_pred.c
	silk/stereo_find_predictor.c
	silk/stereo_quant_pred.c
	silk/LPC_fit.c
)
set(OPUS_SILK_FLOAT
	silk/float/apply_sine_window_FLP.c
	silk/float/corrMatrix_FLP.c
	silk/float/encode_frame_FLP.c
	silk/float/find_LPC_FLP.c
	silk/float/find_LTP_FLP.c
	silk/float/find_pitch_lags_FLP.c
	silk/float/find_pred_coefs_FLP.c
	silk/float/LPC_analysis_filter_FLP.c
	silk/float/LTP_analysis_filter_FLP.c
	silk/float/LTP_scale_ctrl_FLP.c
	silk/float/noise_shape_analysis_FLP.c
	silk/float/process_gains_FLP.c
	silk/float/regularize_correlations_FLP.c
	silk/float/residual_energy_FLP.c
	silk/float/warped_autocorrelation_FLP.c
	silk/float/wrappers_FLP.c
	silk/float/autocorrelation_FLP.c
	silk/float/burg_modified_FLP.c
	silk/float/bwexpander_FLP.c
	silk/float/energy_FLP.c
	silk/float/inner_product_FLP.c
	silk/float/k2a_FLP.c
	silk/float/LPC_inv_pred_gain_FLP.c
	silk/float/pitch_analysis_core_FLP.c
	silk/float/scale_copy_vector_FLP.c
	silk/float/scale_vector_FLP.c
	silk/float/schur_FLP.c
	silk/float/sort_FLP.c
)
set(OPUS_OPUS
	src/opus.c
	src/opus_decoder.c
	src/opus_encoder.c
	src/extensions.c
	src/opus_multistream.c
	src/opus_multistream_encoder.c
	src/opus_multistream_decoder.c
	src/repacketizer.c
	src/opus_projection_encoder.c
	src/opus_projection_decoder.c
	src/mapping_matrix.c
)
set(OPUS_OPUS_FLOAT
	src/analysis.c
	src/mlp.c
	src/mlp_data.c
)

add_library(bundled_opus STATIC ${OPUS_CELT} ${OPUS_SILK} ${OPUS_SILK_FLOAT} ${OPUS_OPUS} ${OPUS_OPUS_FLOAT})
target_include_directories(bundled_opus
	PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
	PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/celt" "${CMAKE_CURRENT_SOURCE_DIR}/silk"
		"${CMAKE_CURRENT_SOURCE_DIR}/silk/float" "${CMAKE_CURRENT_SOURCE_DIR}/src")
# OPUS_BUILD: building the library itself; USE_ALLOCA: MSVC has no C99 variable arrays; HAVE_LRINT(F): MSVC has both
target_compile_definitions(bundled_opus PRIVATE OPUS_BUILD USE_ALLOCA HAVE_LRINT HAVE_LRINTF)
if(MSVC)
	target_compile_definitions(bundled_opus PRIVATE _CRT_SECURE_NO_WARNINGS)
	# third-party code: its own warnings are not ours to fix
	target_compile_options(bundled_opus PRIVATE /W1 /wd4244 /wd4267 /wd4305 /wd4996)
	set_target_properties(bundled_opus PROPERTIES VS_GLOBAL_EnableMicrosoftCodeAnalysis false VS_GLOBAL_MSBuildWarningsAsMessages MSB8061)
endif()
set_property(TARGET bundled_opus PROPERTY POSITION_INDEPENDENT_CODE True)
