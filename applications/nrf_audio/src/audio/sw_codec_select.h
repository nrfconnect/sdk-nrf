/*
 * Copyright (c) 2018 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/** @file
 * @defgroup audio_app_sw_codec_select Audio Software Codec Selection
 * @{
 * @brief Software codec selection and configuration API for Audio applications.
 *
 * This module provides the software codec interface for audio encoding and decoding operations.
 * It supports the LC3 (Low Complexity Communication Codec) as specified in the
 * Bluetooth LE Audio standard, and optionally G.722 as a vendor-specific codec. The module handles
 * codec initialization and codec configuration. It provides encoding/decoding functions with
 * support for different sample rates, bitrates, and channel modes (mono/stereo). It integrates with
 * @ref audio_app_system to process audio data for both unicast (CIS) and broadcast (BIS) streaming
 * modes.
 */

#ifndef _SW_CODEC_SELECT_H_
#define _SW_CODEC_SELECT_H_

#include <zephyr/kernel.h>
#include <zephyr/net_buf.h>
#include "device_location.h"

#if (CONFIG_NRF_AUDIO_SW_CODEC_G722)
#define G722_SAMPLE_RATE_HZ 16000
/* The highest bit rate, 64000 for mode 1. It sizes the buffers. The mode in use is set at run time
 * with the bit rate of the encoder and the decoder: 64000, or the bit rate of the packer that the
 * application registered. An application can define this before this header is included.
 */
#ifndef G722_BITRATE_BPS
#define G722_BITRATE_BPS 64000
#endif
#define G722_MAX_FRAME_SIZE_US	 10000
#define G722_ENC_MONO_FRAME_SIZE (G722_BITRATE_BPS * G722_MAX_FRAME_SIZE_US / (8 * USEC_PER_SEC))

/* Size in bytes of an encoded frame of a bit rate. */
#define G722_FRAME_SIZE(bitrate) ((bitrate) * G722_MAX_FRAME_SIZE_US / (8 * USEC_PER_SEC))

#define G722_PCM_SAMPLES_MONO (G722_SAMPLE_RATE_HZ * G722_MAX_FRAME_SIZE_US / USEC_PER_SEC)

/* PCM buffers hold audio at the application rate before/after sample rate conversion */
#define G722_PCM_NUM_BYTES_MONO                                                                    \
	(CONFIG_NRF_AUDIO_SAMPLE_RATE_HZ * CONFIG_NRF_AUDIO_BIT_DEPTH_OCTETS *                     \
	 G722_MAX_FRAME_SIZE_US / USEC_PER_SEC)

/* Per-mono-frame budgets including SRC, with margin over observed 3041/1949 us maxima.
 * Measured on nRF5340 Audio DK, 128 MHz, 48 kHz application PCM, 10 ms G.722 frames.
 * Live-stream observations with interrupts enabled, not guaranteed worst-case bounds.
 */
#define G722_ENC_TIME_US 4000
#define G722_DEC_TIME_US 2500
#else
#define G722_ENC_MONO_FRAME_SIZE 0
#define G722_PCM_NUM_BYTES_MONO	 0
#define G722_ENC_TIME_US	 0
#define G722_DEC_TIME_US	 0
#endif /* CONFIG_NRF_AUDIO_SW_CODEC_G722 */

#if (CONFIG_NRF_AUDIO_SW_CODEC_LC3)
#define LC3_MAX_FRAME_SIZE_US 10000
#define LC3_ENC_MONO_FRAME_SIZE                                                                    \
	(CONFIG_NRF_AUDIO_LC3_BITRATE_MAX * LC3_MAX_FRAME_SIZE_US / (8 * USEC_PER_SEC))
#define LC3_PCM_NUM_BYTES_MONO                                                                     \
	(CONFIG_NRF_AUDIO_SAMPLE_RATE_HZ * CONFIG_NRF_AUDIO_BIT_DEPTH_OCTETS *                     \
	 LC3_MAX_FRAME_SIZE_US / USEC_PER_SEC)
#define LC3_ENC_TIME_US 3000
#define LC3_DEC_TIME_US 1500
#else
#define LC3_ENC_MONO_FRAME_SIZE 0
#define LC3_PCM_NUM_BYTES_MONO	0
#define LC3_ENC_TIME_US		0
#define LC3_DEC_TIME_US		0
#endif /* CONFIG_NRF_AUDIO_SW_CODEC_LC3 */

/* Max will be used when multiple codecs are supported */
#define ENC_MAX_FRAME_SIZE	      MAX(LC3_ENC_MONO_FRAME_SIZE, G722_ENC_MONO_FRAME_SIZE)
#define ENC_MULTI_CHAN_MAX_FRAME_SIZE (ENC_MAX_FRAME_SIZE * CONFIG_NRF_AUDIO_ENCODE_CHANNELS_MAX)
#define ENC_TIME_US		      MAX(LC3_ENC_TIME_US, G722_ENC_TIME_US)
#define DEC_TIME_US		      MAX(LC3_DEC_TIME_US, G722_DEC_TIME_US)
#define PCM_NUM_BYTES_MONO	      MAX(LC3_PCM_NUM_BYTES_MONO, G722_PCM_NUM_BYTES_MONO)
#define PCM_NUM_BYTES_MULTI_CHAN                                                                   \
	(PCM_NUM_BYTES_MONO *                                                                      \
	 MAX(CONFIG_NRF_AUDIO_DECODE_CHANNELS_MAX, CONFIG_NRF_AUDIO_OUTPUT_CHANNELS))

/**
 * @brief Software codec selection enumeration.
 */
enum sw_codec_select {
	SW_CODEC_NONE, /**< No codec selected */
	SW_CODEC_LC3,  /**< Low Complexity Communication Codec */
	SW_CODEC_G722, /**< ITU G.722 audio codec */
};

/**
 * @brief  Private encoder context.
 */
struct lc3_encoder_context {
	/* Array of encoder channel handles. */
	struct lc3_encoder_handle *lc3_enc_channel[CONFIG_NRF_AUDIO_ENCODE_CHANNELS_MAX];
};

/**
 * @brief  Private decoder context.
 */
struct lc3_decoder_context {
	/* Array of decoder channel handles. */
	struct lc3_decoder_handle *lc3_dec_channel[CONFIG_NRF_AUDIO_DECODE_CHANNELS_MAX];
};

struct bit_packer;

/**
 * @brief Software codec encoder configuration structure.
 */
struct sw_codec_encoder {
	bool enabled;
	int bitrate;
	/* Only used by G.722 at a bit rate below 64000, else NULL. */
	const struct bit_packer *g722_packer;
	uint8_t num_ch;
	enum bt_audio_location audio_loc;
	uint32_t sample_rate_hz;
	struct lc3_encoder_context lc3_ctx;
};

/**
 * @brief Software codec decoder configuration structure.
 */
struct sw_codec_decoder {
	bool enabled;
	/* Only used by G.722, which has more than one bit rate. */
	int bitrate;
	/* Only used by G.722 at a bit rate below 64000, else NULL. */
	const struct bit_packer *g722_packer;
	uint8_t num_ch;
	enum bt_audio_location audio_loc;
	uint32_t sample_rate_hz;
	struct lc3_decoder_context lc3_ctx;
};

/**
 * @brief  Sw_codec configuration structure.
 */
struct sw_codec_config {
	enum sw_codec_select sw_codec;
	struct sw_codec_decoder decoder;
	struct sw_codec_encoder encoder;
	bool initialized;
};

/**
 * @brief	Check if the software codec is initialized.
 *
 * @retval	true	SW codec is initialized.
 * @retval	false	SW codec is not initialized.
 */
bool sw_codec_is_initialized(void);

/**
 * @brief	Encode PCM data and output encoded data.
 *
 * @note	Takes in a PCM stream, will encode either one or multiple
 *		channels, based on num_ch set during init.
 *
 * @param[in]	audio_frame_in	Pointer to the audio PCM buffer.
 * @param[out]	audio_frame_out	Pointer to the audio encoded buffer.
 *
 * @return	0 if success, error codes depends on sw_codec selected.
 */
int sw_codec_encode(struct net_buf *audio_frame_in, struct net_buf *audio_frame_out);

/**
 * @brief	Decode encoded data and output PCM data.
 *
 * @note	Takes in a coded bitstream, will decode either one or multiple
 *		channels, based on num_ch set during init.
 *
 * @param[in]	audio_frame_in	Pointer to the audio input buffer.
 * @param[out]	audio_frame_out	Pointer to the audio output buffer.
 *
 * @return	0 if success, error codes depends on sw_codec selected.
 */
int sw_codec_decode(struct net_buf const *const audio_frame_in,
		    struct net_buf *const audio_frame_out);

/**
 * @brief	Uninitialize the software codec and free the allocated space.
 *
 * @note	Must be called before calling init for another sw_codec.
 *
 * @param[in]	sw_codec_cfg	Struct to tear down sw_codec.
 *
 * @return	0 if success, error codes depends on sw_codec selected.
 */
int sw_codec_uninit(struct sw_codec_config sw_codec_cfg);

/**
 * @brief	Initialize the software codec and statically or dynamically
 *		allocate memory to be used, depending on the selected codec
 *		and its configuration.
 *
 * @param[in]	sw_codec_cfg	Struct to set up sw_codec.
 *
 * @return	0 if success, error codes depends on sw_codec selected.
 */
int sw_codec_init(struct sw_codec_config sw_codec_cfg);

/**
 * @}
 */

#endif /* _SW_CODEC_SELECT_H_ */
