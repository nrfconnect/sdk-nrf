/*
 * Copyright (c) 2018 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/** @file
 * @defgroup audio_app_system Audio System
 * @{
 * @brief Core audio system API for Audio applications.
 *
 * This module provides the central audio processing functionality for the Audio
 * applications, managing both hardware (DAC/ADC) and software codecs (such as LC3).
 */

#ifndef _AUDIO_SYSTEM_H_
#define _AUDIO_SYSTEM_H_

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <zephyr/net_buf.h>

#include "audio_defines.h"

#define VALUE_NOT_SET 0

/**
 * @brief	Start the execution of the encoder thread.
 */
void audio_system_encoder_start(void);

/**
 * @brief	Stop the encoder thread from executing.
 *
 * @note	Using this allows the encode thread to always be enabled,
 *		but disables the execution when not needed, saving power.
 */
void audio_system_encoder_stop(void);

/**
 * @brief	Check if the encoder thread is currently enabled to execute.
 *
 * @return	true if encoder thread is enabled, false otherwise.
 */
bool audio_system_encoder_is_started(void);

/**
 * @brief	Toggle a test tone on and off.
 *
 * @note	A stream must already be running to use this feature.
 *
 * @param[in]	freq	Desired frequency of tone. Off if set to 0.
 *
 * @retval	-ENOMEM	The frequency is too low (buffer overflow).
 * @retval	0	Success.
 */
int audio_system_encode_test_tone_set(uint32_t freq);

/**
 * @brief	Step through different test tones.
 *
 * @note	A stream must already be running to use this feature.
 *		Will step through test tones: 1 kHz, 2 kHz, 4 kHz and off.
 *
 * @return	0 on success, error otherwise.
 */
int audio_system_encode_test_tone_step(void);

/**
 * @brief	Set the sample rates for the encoder and the decoder, and the bit rate for encoder.
 *
 * @note	If any of the values are 0, the corresponding configuration will not be set.
 *
 * @param[in]	encoder_sample_rate_hz	Sample rate to be used by the encoder; can be 0.
 * @param[in]	encoder_bitrate		Bit rate to be used by the encoder (bps); can be 0.
 * @param[in]	decoder_sample_rate_hz	Sample rate to be used by the decoder; can be 0.
 *
 * @retval	-EINVAL	Invalid sample rate given.
 * @retval	0	On success.
 */
int audio_system_config_set(uint32_t encoder_sample_rate_hz, uint32_t encoder_bitrate,
			    uint32_t decoder_sample_rate_hz);

/**
 * @brief	Set the number of channels for the encoder based on the given audio locations.
 *
 * @param[in]	locations	Audio locations bitmask.
 *
 * @retval	-EINVAL	Invalid number of channels derived from locations.
 * @retval	0	On success.
 */
int audio_system_encoder_num_ch_set(uint32_t locations);

/**
 * @brief	Set the bit rate of the decoder.
 *
 * @details	Only G.722 needs this, because it has more than one bit rate, which sets the size of
 *		the encoded frames. Call it before @ref audio_system_start.
 *
 * @param[in]	decoder_bitrate	Bit rate of the decoder.
 *
 * @return	0 for success, error otherwise.
 */
int audio_system_decoder_bitrate_set(uint32_t decoder_bitrate);

struct bit_packer;

/**
 * @brief	Set the G.722 packers of the encoder and the decoder.
 *
 * @details	A bit rate below 64000 needs the packer of that bit rate, which the codec uses when
 *it is initialized. Call it before @ref audio_system_start, with NULL for 64000.
 *
 * @param[in]	encoder_packer	Packer of the encoder bit rate, or NULL.
 * @param[in]	decoder_packer	Packer of the decoder bit rate, or NULL.
 */
void audio_system_g722_packer_set(const struct bit_packer *encoder_packer,
				  const struct bit_packer *decoder_packer);

/**
 * @brief	Decode data and then add it to TX FIFO buffer.
 *
 * @param[in]	audio_frame	Pointer to the audio data.
 *
 * @return	0 on success, error otherwise.
 */
int audio_system_decode(struct net_buf *audio_frame);

/**
 * @brief	Initialize and start both HW and SW audio codec.
 */
void audio_system_start(void);

/**
 * @brief	Stop all activities related to audio.
 */
void audio_system_stop(void);

/**
 * @brief	Get number of decoder channels.
 *
 * @return	Number of decoder channels.
 */
int audio_system_decoder_num_ch_get(void);

/**
 * @brief	Initialize the audio system.
 *
 * @return	0 on success, error otherwise.
 */
int audio_system_init(void);

/**
 * @}
 */

#endif /* _AUDIO_SYSTEM_H_ */
