/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <zephyr/ztest.h>
#include <sample_rate_converter.h>
#include "sw_codec_select.h"
#include <bit_packer.h>
#include "sw_codec_g722.h"
#include "g722_compat.h"

/* One mono 10 ms frame: 160 int16 samples at 16 kHz, encoded at 64 kbit/s. */
#define PCM_BYTES   320
#define CODED_BYTES 80
#define POOL_BYTES  2048
#define LEFT	    BT_AUDIO_LOCATION_FRONT_LEFT
#define RIGHT	    BT_AUDIO_LOCATION_FRONT_RIGHT

/* Tests hold up to three frames at once (PCM, encoded, decoded); six leaves three spare buffers.
 * This is test-pool capacity, not a G.722 channel or frame-size requirement.
 */
NET_BUF_POOL_FIXED_DEFINE(frames, 6, POOL_BYTES, sizeof(struct audio_metadata), NULL);

static int allocations, live_encoders, live_decoders, fail_allocation;
static int converter_opens, fail_converter;

G722_ENC_CTX *__real_g722_encoder_new(int rate, int options);
G722_DEC_CTX *__real_g722_decoder_new(int rate, int options);
int __real_g722_encoder_destroy(G722_ENC_CTX *ctx);
int __real_g722_decoder_destroy(G722_DEC_CTX *ctx);
int __real_sample_rate_converter_open(struct sample_rate_converter_ctx *ctx);

/**
 * @brief Inject encoder allocation failures and track ownership.
 *
 * @param[in]	rate	Library bitrate in bit/s.
 * @param[in]	options	Library mode flags.
 *
 * @return	Library context, or NULL at the injected failure index.
 */
G722_ENC_CTX *__wrap_g722_encoder_new(int rate, int options)
{
	if (++allocations == fail_allocation) {
		return NULL;
	}

	G722_ENC_CTX *ctx = __real_g722_encoder_new(rate, options);

	live_encoders += ctx != NULL;

	return ctx;
}

/**
 * @brief Inject decoder allocation failures and track ownership.
 *
 * @param[in]	rate	Library bitrate in bit/s.
 * @param[in]	options	Library mode flags.
 *
 * @return	Library context, or NULL at the injected failure index.
 */
G722_DEC_CTX *__wrap_g722_decoder_new(int rate, int options)
{
	if (++allocations == fail_allocation) {
		return NULL;
	}

	G722_DEC_CTX *ctx = __real_g722_decoder_new(rate, options);

	live_decoders += ctx != NULL;

	return ctx;
}

/**
 * @brief Check encoder ownership before forwarding destruction.
 *
 * @param[in]	ctx	Non-NULL live encoder context.
 *
 * @return	Library destruction result.
 */
int __wrap_g722_encoder_destroy(G722_ENC_CTX *ctx)
{
	zassert_not_null(ctx);
	zassert_true(live_encoders > 0);
	live_encoders--;

	return __real_g722_encoder_destroy(ctx);
}

/**
 * @brief Check decoder ownership before forwarding destruction.
 *
 * @param[in]	ctx	Non-NULL live decoder context.
 *
 * @return Library destruction result.
 */
int __wrap_g722_decoder_destroy(G722_DEC_CTX *ctx)
{
	zassert_not_null(ctx);
	zassert_true(live_decoders > 0);
	live_decoders--;

	return __real_g722_decoder_destroy(ctx);
}

/**
 * @brief Inject converter initialization failures without replacing processing.
 *
 * @param[in,out]	ctx	Converter context passed to the real initializer.
 *
 * @return	-EIO at the injected index; otherwise the real initializer result.
 */
int __wrap_sample_rate_converter_open(struct sample_rate_converter_ctx *ctx)
{
	if (++converter_opens == fail_converter) {
		return -EIO;
	}

	return __real_sample_rate_converter_open(ctx);
}

/**
 * @brief Build a fixed-profile codec configuration for a test.
 *
 * @param[in]	encoder		Enable encoder direction.
 * @param[in]	decoder		Enable decoder direction.
 * @param[in]	channels	Requested contexts per enabled direction.
 *
 * @return Configuration with 16 kHz PCM and 64 kbit/s encoding.
 */
static struct sw_codec_config config(bool encoder, bool decoder, uint8_t channels)
{
	return (struct sw_codec_config){
		.sw_codec = SW_CODEC_G722,
		.encoder = {.enabled = encoder,
			    .num_ch = channels,
			    .sample_rate_hz = 16000,
			    .bitrate = 64000},
		.decoder = {.enabled = decoder,
			    .num_ch = channels,
			    .sample_rate_hz = 16000,
			    .bitrate = 64000},
	};
}

/**
 * @brief Allocate an empty, zero-filled test frame with 10 ms metadata.
 *
 * @param[in]	coding		PCM or G722 payload type.
 * @param[in]	locations	Audio location mask; zero represents mono.
 * @param[in]	rate		Sample rate in Hz.
 *
 * @return	Test buffer owned by the caller; allocation failure fails the test.
 */
static struct net_buf *frame(enum coding coding, uint32_t locations, uint32_t rate)
{
	struct net_buf *buf = net_buf_alloc(&frames, K_NO_WAIT);
	struct audio_metadata *meta;

	zassert_not_null(buf);
	meta = net_buf_user_data(buf);
	*meta = (struct audio_metadata){
		.data_coding = coding,
		.data_len_us = 10000,
		.sample_rate_hz = rate,
		.bits_per_sample = 16,
		.carried_bits_per_sample = 16,
		.bitrate_bps = 64000,
		.bytes_per_location = coding == PCM ? rate / 100 * 2 : CODED_BYTES,
		.locations = locations,
	};

	memset(buf->data, 0, POOL_BYTES);

	return buf;
}

/**
 * @brief Populate planar PCM with distinct left/right square-wave patterns.
 * @param[in,out]	buf	Empty PCM frame with capacity for its declared channels.
 */
static void fill_pcm(struct net_buf *buf)
{
	struct audio_metadata *meta = net_buf_user_data(buf);
	size_t samples = meta->bytes_per_location / sizeof(int16_t);
	int16_t *pcm = (int16_t *)net_buf_add(buf, meta->bytes_per_location *
							   audio_metadata_num_loc_get(meta));

	for (size_t i = 0; i < samples; i++) {
		pcm[i] = (i % 32 < 16) ? 6000 : -6000;

		if (audio_metadata_num_loc_get(meta) == 2) {
			pcm[samples + i] = (i % 20 < 10) ? -3000 : 3000;
		}
	}
}

/**
 * @brief Release codec directions and assert that each test leaves no live contexts.
 * @param[in]	fixture	Unused ztest fixture.
 */
static void after(void *fixture)
{
	if (sw_codec_is_initialized()) {
		zassert_ok(sw_codec_uninit(config(live_encoders != 0, live_decoders != 0, 2)));
	}

	zassert_equal(live_encoders, 0, "Encoder leaked");
	zassert_equal(live_decoders, 0, "Decoder leaked");

	allocations = fail_allocation = converter_opens = fail_converter = 0;
}

/** @brief Verify incremental init and atomic teardown validation across repeated cycles. */
ZTEST(g722, test_repeated_lifecycle_and_directions)
{
	for (int i = 0; i < 10; i++) {
		zassert_ok(sw_codec_init(config(true, false, 2)));
		zassert_ok(sw_codec_init(config(false, true, 2)));
		zassert_equal(sw_codec_init(config(true, true, 2)), -EALREADY);

		zassert_ok(sw_codec_uninit(config(true, false, 2)));
		zassert_true(sw_codec_is_initialized());
		zassert_equal(sw_codec_uninit(config(true, true, 2)), -EALREADY);
		zassert_equal(live_decoders, 2, "Failed teardown must be atomic");

		zassert_ok(sw_codec_uninit(config(false, true, 2)));
		zassert_false(sw_codec_is_initialized());
	}
}

/** @brief Exercise each acquisition failure and preserve an existing opposite direction. */
ZTEST(g722, test_allocation_and_converter_rollback)
{
	for (int i = 1; i <= 4; i++) {
		allocations = 0;
		fail_allocation = i;

		zassert_equal(sw_codec_init(config(true, true, 2)), -ENOMEM);
		zassert_equal(live_encoders + live_decoders, 0);
		zassert_false(sw_codec_is_initialized());
	}

	fail_allocation = 0;

	for (int i = 1; i <= 4; i++) {
		converter_opens = 0;
		fail_converter = i;

		zassert_equal(sw_codec_init(config(true, true, 2)), -EIO);
		zassert_equal(live_encoders + live_decoders, 0);
		zassert_false(sw_codec_is_initialized());
	}

	fail_converter = 0;

	zassert_ok(sw_codec_init(config(false, true, 1)));

	allocations = 0;
	fail_allocation = 2;

	zassert_equal(sw_codec_init(config(true, false, 2)), -ENOMEM);
	zassert_equal(live_encoders, 0);
	zassert_equal(live_decoders, 1, "Existing direction must survive rollback");
}

/** @brief Reject invalid initialization before acquiring any codec contexts. */
ZTEST(g722, test_invalid_init_before_allocation)
{
	struct sw_codec_config cfg = config(true, true, 2);

	cfg.decoder.sample_rate_hz = 24000;
	zassert_equal(sw_codec_init(cfg), -EINVAL);

	cfg = config(true, true, 0);
	zassert_equal(sw_codec_init(cfg), -EINVAL);

	cfg = config(true, true, 3);
	zassert_equal(sw_codec_init(cfg), -EINVAL);

	cfg = config(true, true, 1);
	cfg.encoder.bitrate = 56000;
	zassert_equal(sw_codec_init(cfg), -EINVAL);
	zassert_equal(sw_codec_init(config(false, false, 1)), -EINVAL);
	zassert_equal(allocations, 0);

	cfg.sw_codec = SW_CODEC_NONE;
	zassert_equal(sw_codec_init(cfg), -ENODEV);
}

/** @brief Report independent setup errors without allocation or changes to existing directions. */
ZTEST(g722, test_multiple_init_errors_preserve_state)
{
	struct sw_codec_config cfg = config(true, true, 0);

	cfg.encoder.sample_rate_hz = 24000;
	cfg.encoder.bitrate = 56000;
	cfg.decoder.sample_rate_hz = 48000;

	zassert_equal(sw_codec_init(cfg), -EINVAL);
	zassert_equal(allocations, 0);
	zassert_equal(converter_opens, 0);
	zassert_false(sw_codec_is_initialized());

	zassert_ok(sw_codec_init(config(true, true, 1)));
	int init_allocations = allocations;
	int init_converter_opens = converter_opens;

	zassert_equal(sw_codec_init(cfg), -EINVAL);
	zassert_equal(sw_codec_init(config(true, true, 1)), -EALREADY);
	zassert_equal(allocations, init_allocations);
	zassert_equal(converter_opens, init_converter_opens);
	zassert_equal(live_encoders, 1);
	zassert_equal(live_decoders, 1);
	zassert_true(sw_codec_is_initialized());
}

/** @brief Compare consecutive frames to a real reference encoder without frame allocations. */
ZTEST(g722, test_exact_lengths_continuity_and_no_frame_allocations)
{
	zassert_ok(sw_codec_init(config(true, true, 1)));

	int init_allocations = allocations;
	G722_ENC_CTX *reference = __real_g722_encoder_new(64000, G722_DEFAULT);
	uint8_t expected[CODED_BYTES];

	zassert_not_null(reference);

	for (int i = 0; i < 20; i++) {
		struct net_buf *pcm = frame(PCM, LEFT, 16000);
		struct net_buf *coded = frame(G722, LEFT, 16000);
		struct net_buf *decoded = frame(PCM, LEFT, 16000);

		fill_pcm(pcm);
		zassert_equal(g722_encode(reference, (int16_t *)pcm->data, 160, expected), 80);

		zassert_ok(sw_codec_encode(pcm, coded));
		zassert_equal(coded->len, CODED_BYTES);
		zassert_mem_equal(coded->data, expected, CODED_BYTES);

		zassert_ok(sw_codec_decode(coded, decoded));
		zassert_equal(decoded->len, PCM_BYTES);
		zassert_equal(allocations, init_allocations);

		net_buf_unref(pcm);
		net_buf_unref(coded);
		net_buf_unref(decoded);
	}

	__real_g722_encoder_destroy(reference);
}

/** @brief Reject invalid PCM metadata and insufficient tailroom without touching output. */
ZTEST(g722, test_encode_validation_and_tailroom)
{
	struct net_buf *pcm = frame(PCM, LEFT, 16000);
	struct net_buf *coded = frame(G722, LEFT, 16000);
	struct audio_metadata *meta = net_buf_user_data(pcm);

	zassert_ok(sw_codec_init(config(true, false, 1)));
	fill_pcm(pcm);

	meta->bytes_per_location--;
	zassert_equal(sw_codec_encode(pcm, coded), -EINVAL);

	meta->bytes_per_location++;
	meta->sample_rate_hz = 24000;
	zassert_equal(sw_codec_encode(pcm, coded), -EINVAL);

	meta->sample_rate_hz = 16000;
	meta->carried_bits_per_sample = 32;
	zassert_equal(sw_codec_encode(pcm, coded), -EINVAL);

	meta->carried_bits_per_sample = 16;
	meta->data_len_us = 7500;
	zassert_equal(sw_codec_encode(pcm, coded), -EINVAL);

	meta->data_len_us = 10000;
	net_buf_reserve(coded, POOL_BYTES - CODED_BYTES + 1);
	memset(coded->data, 0xa5, CODED_BYTES - 1);
	zassert_equal(sw_codec_encode(pcm, coded), -EINVAL);

	for (int i = 0; i < CODED_BYTES - 1; i++) {
		zassert_equal(coded->data[i], 0xa5);
	}

	zassert_equal(coded->len, 0);

	net_buf_unref(pcm);
	net_buf_unref(coded);
}

/** @brief Report simultaneous metadata errors without writing encoded output. */
ZTEST(g722, test_multiple_metadata_errors)
{
	struct net_buf *pcm = frame(PCM, LEFT, 16000);
	struct net_buf *coded = frame(G722, LEFT, 16000);
	struct audio_metadata *pcm_meta = net_buf_user_data(pcm);
	struct audio_metadata *coded_meta = net_buf_user_data(coded);

	zassert_ok(sw_codec_init(config(true, false, 1)));
	fill_pcm(pcm);

	pcm_meta->data_len_us = 7500;
	pcm_meta->sample_rate_hz = 24000;
	pcm_meta->bits_per_sample = 24;
	pcm_meta->carried_bits_per_sample = 32;
	coded_meta->sample_rate_hz = 48000;
	coded_meta->bytes_per_location = 60;
	coded_meta->bitrate_bps = 32000;
	coded_meta->locations = LEFT | RIGHT;

	zassert_equal(sw_codec_encode(pcm, coded), -EINVAL);
	zassert_equal(coded->len, 0);

	net_buf_unref(pcm);
	net_buf_unref(coded);
}

/** @brief Reject invalid locations without diagnosing channel counts derived from them. */
ZTEST(g722, test_invalid_locations_skip_channel_counts)
{
	struct net_buf *pcm = frame(PCM, LEFT, 16000);
	struct net_buf *coded = frame(G722, LEFT, 16000);
	struct audio_metadata *pcm_meta = net_buf_user_data(pcm);
	struct audio_metadata *coded_meta = net_buf_user_data(coded);

	zassert_ok(sw_codec_init(config(true, false, 1)));
	fill_pcm(pcm);

	pcm_meta->locations = LEFT | RIGHT | BIT(31);
	coded_meta->locations = LEFT | RIGHT | BIT(31);
	zassert_equal(sw_codec_encode(pcm, coded), -EINVAL);
	zassert_equal(coded->len, 0);

	net_buf_unref(pcm);
	net_buf_unref(coded);
}

/** @brief Exercise mono-zero and sparse-location routing through encode/decode. */
ZTEST(g722, test_mono_zero_location_and_sparse_routing)
{
	const uint32_t locations[] = {0, RIGHT, BT_AUDIO_LOCATION_TOP_BACK_RIGHT};

	zassert_ok(sw_codec_init(config(true, true, 1)));

	for (int i = 0; i < ARRAY_SIZE(locations); i++) {
		struct net_buf *pcm = frame(PCM, locations[i], 16000);
		struct net_buf *coded = frame(G722, 0, 16000);
		struct net_buf *decoded = frame(PCM, 0, 16000);

		fill_pcm(pcm);
		zassert_ok(sw_codec_encode(pcm, coded));
		zassert_equal(coded->len, 80);

		zassert_ok(sw_codec_decode(coded, decoded));
		zassert_equal(decoded->len, 320);

		net_buf_unref(pcm);
		net_buf_unref(coded);
		net_buf_unref(decoded);
	}
}

/** @brief Duplicate zero-location mono decode to every active physical output channel. */
ZTEST(g722, test_zero_location_mono_duplicates_to_physical_outputs)
{
	struct net_buf *pcm = frame(PCM, LEFT, 16000);
	struct net_buf *coded = frame(G722, 0, 16000);
	struct net_buf *decoded = frame(PCM, LEFT | RIGHT, 16000);
	struct audio_metadata *coded_meta = net_buf_user_data(coded);
	struct audio_metadata *decoded_meta = net_buf_user_data(decoded);

	zassert_ok(sw_codec_init(config(true, true, 1)));
	fill_pcm(pcm);
	zassert_ok(sw_codec_encode(pcm, coded));

	zassert_ok(sw_codec_decode(coded, decoded));
	zassert_equal(decoded->len, 2 * PCM_BYTES);
	zassert_mem_equal(decoded->data, decoded->data + PCM_BYTES, PCM_BYTES);

	bool decoded_audio_nonzero = false;

	for (size_t i = 0; i < PCM_BYTES; i++) {
		decoded_audio_nonzero |= decoded->data[i] != 0;
	}

	zassert_true(decoded_audio_nonzero, "Expected decoded mono audio");

	net_buf_reset(decoded);
	decoded_meta->interleaved = true;
	zassert_ok(sw_codec_decode(coded, decoded));
	zassert_equal(decoded->len, 2 * PCM_BYTES);

	int16_t *interleaved = (int16_t *)decoded->data;

	for (size_t sample = 0; sample < PCM_BYTES / sizeof(int16_t); sample++) {
		zassert_equal(interleaved[2 * sample], interleaved[2 * sample + 1]);
	}

	net_buf_reset(decoded);
	decoded_meta->interleaved = false;
	coded_meta->bad_data = 1;
	coded->len = 0;
	zassert_ok(sw_codec_decode(coded, decoded));
	zassert_equal(decoded->len, 2 * PCM_BYTES);

	for (size_t i = 0; i < decoded->len; i++) {
		zassert_equal(decoded->data[i], 0);
	}

	net_buf_unref(pcm);
	net_buf_unref(coded);
	net_buf_unref(decoded);
}

/** @brief Select the second planar input channel while using encoder context zero. */
ZTEST(g722, test_right_channel_extraction)
{
	struct net_buf *pcm = frame(PCM, LEFT | RIGHT, 16000);
	struct net_buf *coded = frame(G722, RIGHT, 16000);
	uint8_t expected[80];
	G722_ENC_CTX *reference = __real_g722_encoder_new(64000, G722_DEFAULT);

	zassert_not_null(reference);
	zassert_ok(sw_codec_init(config(true, false, 1)));
	fill_pcm(pcm);
	g722_encode(reference, (int16_t *)(pcm->data + PCM_BYTES), 160, expected);

	zassert_ok(sw_codec_encode(pcm, coded));
	zassert_equal(coded->len, 80);
	zassert_mem_equal(coded->data, expected, 80);

	__real_g722_encoder_destroy(reference);
	net_buf_unref(pcm);
	net_buf_unref(coded);
}

/** @brief Exercise interleaved stereo and the configured mono-duplication policy. */
ZTEST(g722, test_stereo_independent_state_and_interleaving)
{
	struct net_buf *pcm = frame(PCM, LEFT | RIGHT, 16000);
	struct net_buf *coded = frame(G722, LEFT | RIGHT, 16000);
	struct net_buf *decoded = frame(PCM, LEFT | RIGHT, 16000);
	struct audio_metadata *out_meta = net_buf_user_data(decoded);
	int16_t planar[320];

	zassert_ok(sw_codec_init(config(true, true, 2)));
	fill_pcm(pcm);
	memcpy(planar, pcm->data, sizeof(planar));

	for (int i = 0; i < 160; i++) {
		((int16_t *)pcm->data)[2 * i] = planar[i];
		((int16_t *)pcm->data)[2 * i + 1] = planar[160 + i];
	}

	((struct audio_metadata *)net_buf_user_data(pcm))->interleaved = true;

	zassert_ok(sw_codec_encode(pcm, coded));
	zassert_equal(coded->len, 160);

	if (IS_ENABLED(CONFIG_NRF_AUDIO_MONO_TO_ALL_RECEIVERS)) {
		zassert_mem_equal(coded->data, coded->data + 80, 80);
	} else {
		zassert_not_equal(memcmp(coded->data, coded->data + 80, 80), 0);
	}

	out_meta->interleaved = true;
	zassert_ok(sw_codec_decode(coded, decoded));
	zassert_equal(decoded->len, 640);

	net_buf_unref(pcm);
	net_buf_unref(coded);
	net_buf_unref(decoded);
}

/** @brief Verify full-frame silence after SRC loss and successful subsequent decoding. */
ZTEST(g722, test_loss_after_src_is_exact_silence_and_recovers)
{
	struct net_buf *pcm = frame(PCM, LEFT, 48000);
	struct net_buf *coded = frame(G722, LEFT, 16000);
	struct net_buf *decoded = frame(PCM, LEFT, 48000);
	struct audio_metadata *meta = net_buf_user_data(coded);

	/* Match audio_datapath's I2S output metadata, initially one 1 ms block. */
	((struct audio_metadata *)net_buf_user_data(decoded))->bytes_per_location = 96;
	zassert_ok(sw_codec_init(config(true, true, 1)));
	fill_pcm(pcm);
	zassert_ok(sw_codec_encode(pcm, coded));
	zassert_ok(sw_codec_decode(coded, decoded));
	zassert_equal(decoded->len, 960);

	net_buf_reset(decoded);
	meta->bad_data = LEFT;
	coded->len = 0;

	zassert_ok(sw_codec_decode(coded, decoded));
	zassert_equal(decoded->len, 960);

	for (int i = 0; i < decoded->len; i++) {
		zassert_equal(decoded->data[i], 0);
	}

	net_buf_reset(decoded);
	meta->bad_data = 0;
	zassert_equal(sw_codec_decode(coded, decoded), -EINVAL);

	coded->len = 80;
	zassert_ok(sw_codec_decode(coded, decoded));
	zassert_equal(decoded->len, 960);

	net_buf_unref(pcm);
	net_buf_unref(coded);
	net_buf_unref(decoded);
}

/** @brief Decode a partial aggregate while preserving its received channel. */
ZTEST(g722, test_partial_stereo_aggregate_marks_missing_channel_bad)
{
	int16_t samples[160];
	const uint32_t channel_locations[] = {LEFT, RIGHT};
	G722_ENC_CTX *reference = __real_g722_encoder_new(64000, G722_DEFAULT);

	zassert_not_null(reference);
	zassert_ok(sw_codec_init(config(false, true, 2)));

	for (size_t i = 0; i < ARRAY_SIZE(samples); i++) {
		samples[i] = (i % 32 < 16) ? 6000 : -6000;
	}

	for (size_t received_channel = 0; received_channel < ARRAY_SIZE(channel_locations);
	     received_channel++) {
		size_t missing_channel = received_channel == 0 ? 1 : 0;
		size_t received_offset = received_channel * PCM_BYTES;
		size_t missing_offset = missing_channel * PCM_BYTES;
		bool received_channel_nonzero = false;
		struct net_buf *coded = frame(G722, LEFT | RIGHT, 16000);
		struct net_buf *decoded = frame(PCM, LEFT | RIGHT, 16000);
		struct audio_metadata *meta = net_buf_user_data(coded);

		zassert_equal(g722_encode(reference, samples, ARRAY_SIZE(samples),
					  coded->data + received_channel * CODED_BYTES),
			      CODED_BYTES);
		net_buf_add(coded, 2 * CODED_BYTES);
		meta->bad_data = channel_locations[missing_channel];

		zassert_ok(sw_codec_decode(coded, decoded));
		zassert_equal(decoded->len, 2 * PCM_BYTES);

		for (size_t i = 0; i < PCM_BYTES; i++) {
			received_channel_nonzero |= decoded->data[received_offset + i] != 0;
			zassert_equal(decoded->data[missing_offset + i], 0);
		}

		zassert_true(received_channel_nonzero, "Received channel audio must be retained");
		net_buf_unref(coded);
		net_buf_unref(decoded);
	}

	__real_g722_encoder_destroy(reference);

	struct net_buf *coded = frame(G722, LEFT | RIGHT, 16000);
	struct net_buf *decoded = frame(PCM, LEFT | RIGHT, 16000);
	struct audio_metadata *meta = net_buf_user_data(coded);

	net_buf_add(coded, CODED_BYTES);
	meta->bad_data = LEFT;
	zassert_equal(sw_codec_decode(coded, decoded), -EINVAL);

	meta->bytes_per_location = 81;
	zassert_equal(sw_codec_decode(coded, decoded), -EINVAL);

	net_buf_unref(coded);
	net_buf_unref(decoded);
}

/** @brief Reject invalid decode locations, lengths and tailroom without output corruption. */
ZTEST(g722, test_decode_capacity_and_channel_limits)
{
	struct net_buf *coded = frame(G722, LEFT, 16000);
	struct net_buf *decoded = frame(PCM, LEFT, 16000);
	struct audio_metadata *meta = net_buf_user_data(coded);

	zassert_ok(sw_codec_init(config(false, true, 1)));

	zassert_equal(sw_codec_decode(NULL, decoded), -EINVAL);

	net_buf_add(coded, 81);
	zassert_equal(sw_codec_decode(coded, decoded), -EINVAL);

	coded->len = 80;
	meta->locations = BIT(31);
	zassert_equal(sw_codec_decode(coded, decoded), -EINVAL);

	meta->locations = LEFT | RIGHT;
	zassert_equal(sw_codec_decode(coded, decoded), -EINVAL);

	meta->locations = LEFT;
	((struct audio_metadata *)net_buf_user_data(decoded))->bytes_per_location = 32;
	net_buf_reserve(decoded, POOL_BYTES - PCM_BYTES + 1);
	memset(decoded->data, 0x5a, PCM_BYTES - 1);

	zassert_equal(sw_codec_decode(coded, decoded), -EINVAL);

	for (int i = 0; i < PCM_BYTES - 1; i++) {
		zassert_equal(decoded->data[i], 0x5a);
	}

	zassert_equal(decoded->len, 0);

	net_buf_unref(coded);
	net_buf_unref(decoded);
}

/** @brief Bound mono duplication by requested output channels, not configured maximum. */
ZTEST(g722, test_duplicate_capacity_uses_requested_output_channels)
{
	struct net_buf *pcm = frame(PCM, LEFT, 16000);
	struct net_buf *coded = frame(G722, LEFT, 16000);

	zassert_ok(sw_codec_init(config(true, false, 2)));
	fill_pcm(pcm);
	net_buf_reserve(coded, POOL_BYTES - CODED_BYTES);

	zassert_ok(sw_codec_encode(pcm, coded));
	zassert_equal(coded->len, CODED_BYTES);

	net_buf_unref(pcm);
	net_buf_unref(coded);
}

/**
 * @brief Packing function that packs nothing; only its presence is tested.
 *
 * @param[in]	packer		Packer, unused.
 * @param[in]	symbols		Symbols, unused.
 * @param[in]	num_symbols	Number of symbols, unused.
 * @param[out]	packed		Packed output, unused.
 * @param[in]	packed_size	Size of @p packed, unused.
 *
 * @return	-ENOTSUP.
 */
static int stub_pack(const struct bit_packer *packer, const uint8_t *symbols, int num_symbols,
		     uint8_t *packed, int packed_size)
{
	return -ENOTSUP;
}

/**
 * @brief Unpacking function that unpacks nothing; only its presence is tested.
 *
 * @param[in]	packer		Packer, unused.
 * @param[in]	packed		Packed input, unused.
 * @param[in]	packed_len	Length of @p packed, unused.
 * @param[out]	symbols		Symbols, unused.
 * @param[in]	symbols_size	Size of @p symbols, unused.
 *
 * @return	-ENOTSUP.
 */
static int stub_unpack(const struct bit_packer *packer, const uint8_t *packed, int packed_len,
		       uint8_t *symbols, int symbols_size)
{
	return -ENOTSUP;
}

/* Packers of the library, and a packer with functions of this test. */
static const struct bit_packer lsb_packer_48k = BIT_PACKER_LSB(6);
static const struct bit_packer lsb_packer_56k = BIT_PACKER_LSB(7);
static const struct bit_packer msb_packer_48k = BIT_PACKER_MSB(6);
static const struct bit_packer msb_packer_56k = BIT_PACKER_MSB(7);
static const struct bit_packer custom_packer_48k = BIT_PACKER_USER(6, stub_pack, stub_unpack, NULL);

/**
 * @brief Build a one-channel encoder and decoder configuration with a packer.
 *
 * @param[in]	bitrate		Bit rate of the encoder and decoder.
 * @param[in]	p		Packer for both directions.
 *
 * @return	Codec configuration.
 */
static struct sw_codec_config packed_config(uint32_t bitrate, const struct bit_packer *p)
{
	struct sw_codec_config cfg = config(true, true, 1);

	cfg.encoder.bitrate = bitrate;
	cfg.encoder.g722_packer = p;
	cfg.decoder.bitrate = bitrate;
	cfg.decoder.g722_packer = p;

	return cfg;
}

/**
 * @brief Reference packing, bit by bit and independent of the code under test.
 *
 * @param[in]	codewords	One codeword per byte.
 * @param[in]	num		Number of codewords; the total bits must be a multiple of 8.
 * @param[in]	bits		Bits per codeword.
 * @param[in]	msb_first	Pack the most significant bit first.
 * @param[out]	out		Packed output of @p num * @p bits / 8 bytes.
 */
static void ref_pack(const uint8_t *codewords, int num, int bits, bool msb_first, uint8_t *out)
{
	memset(out, 0, num * bits / 8);

	for (int i = 0; i < num; i++) {
		for (int b = 0; b < bits; b++) {
			int pos = i * bits + b;
			int bit = msb_first ? (codewords[i] >> (bits - 1 - b)) & 1
					    : (codewords[i] >> b) & 1;

			out[pos / 8] |= bit << (msb_first ? 7 - pos % 8 : pos % 8);
		}
	}
}

#define PACKED_FRAMES 30

/**
 * @brief Encode and decode consecutive frames with a packer and compare with a reference.
 *
 * The reference codes in the one byte per codeword mode of libg722 and packs the codewords itself.
 *
 * @param[in]	p		Packer under test.
 * @param[in]	bitrate		Bit rate of the packer.
 * @param[in]	size		Size of the encoded frame.
 * @param[in]	msb_first	The packer packs the most significant bit first.
 */
static void packed_roundtrip(const struct bit_packer *p, uint32_t bitrate, int size,
			     bool msb_first)
{
	struct net_buf *pcm = frame(PCM, LEFT, 16000);
	struct net_buf *coded = frame(G722, LEFT, 16000);
	struct net_buf *decoded = frame(PCM, LEFT, 16000);
	struct audio_metadata *coded_meta = net_buf_user_data(coded);
	G722_ENC_CTX *ref_enc = __real_g722_encoder_new(bitrate, G722_DEFAULT);
	G722_DEC_CTX *ref_dec = __real_g722_decoder_new(bitrate, G722_DEFAULT);
	bool nonzero_seen = false;

	zassert_not_null(ref_enc);
	zassert_not_null(ref_dec);
	coded_meta->bitrate_bps = bitrate;
	coded_meta->bytes_per_location = size;

	zassert_ok(sw_codec_init(packed_config(bitrate, p)));

	for (int i = 0; i < PACKED_FRAMES; i++) {
		uint8_t ref_coded[CODED_BYTES];
		uint8_t codewords[CODED_BYTES];
		int16_t ref_pcm[PCM_BYTES / 2];
		int16_t *in;

		net_buf_reset(pcm);
		net_buf_reset(coded);
		net_buf_reset(decoded);
		fill_pcm(pcm);
		in = (int16_t *)pcm->data;

		for (int j = 0; j < PCM_BYTES / 2; j++) {
			in[j] += i * 250;
		}

		zassert_equal(g722_encode(ref_enc, in, PCM_BYTES / 2, codewords), CODED_BYTES);
		ref_pack(codewords, CODED_BYTES, bitrate / 8000, msb_first, ref_coded);

		zassert_ok(sw_codec_encode(pcm, coded));
		zassert_equal(coded->len, size);
		zassert_mem_equal(coded->data, ref_coded, size);

		if (i % 7 == 3) {
			/* A lost frame is silence, and the decoder state is not advanced. The
			 * frames after it must decode as if it had not been sent to the decoder.
			 */
			coded_meta->bad_data = LEFT;
			coded->len = 0;
			zassert_ok(sw_codec_decode(coded, decoded));
			zassert_equal(decoded->len, PCM_BYTES);

			for (int j = 0; j < PCM_BYTES; j++) {
				zassert_equal(decoded->data[j], 0);
			}

			coded_meta->bad_data = 0;
			continue;
		}

		zassert_equal(g722_decode(ref_dec, codewords, CODED_BYTES, ref_pcm),
			      PCM_BYTES / 2);

		/* Every frame is complete, and the same as the reference. */
		zassert_ok(sw_codec_decode(coded, decoded));
		zassert_equal(decoded->len, PCM_BYTES);
		zassert_mem_equal(decoded->data, ref_pcm, PCM_BYTES);

		for (int j = 0; j < PCM_BYTES / 2; j++) {
			nonzero_seen |= ((int16_t *)decoded->data)[j] != 0;
		}
	}

	zassert_true(nonzero_seen, "The decoded audio must not be silence");

	__real_g722_encoder_destroy(ref_enc);
	__real_g722_decoder_destroy(ref_dec);
	net_buf_unref(pcm);
	net_buf_unref(coded);
	net_buf_unref(decoded);
}

/**
 * @brief The packed mode of libg722 has the layout of the packers of the codec.
 *
 * Needs the real library: the stand-in codec has no packed mode, so the test is skipped with it.
 * The payload of the codec must equal that of the packed encoder of the library. The packed
 * decoder of the library holds back at most one codeword (2 samples), so its stream must be the
 * stream of the codec without the last 2 samples.
 *
 * @param[in]	bitrate		48000 or 56000.
 * @param[in]	size		Size of the encoded frame.
 */
static void lib_packed_compat(uint32_t bitrate, int size)
{
#ifdef G722_FAKE_LIB
	ztest_test_skip();
#else
	struct net_buf *pcm = frame(PCM, LEFT, 16000);
	struct net_buf *coded = frame(G722, LEFT, 16000);
	struct net_buf *decoded = frame(PCM, LEFT, 16000);
	struct audio_metadata *coded_meta = net_buf_user_data(coded);
	G722_ENC_CTX *lib_enc = __real_g722_encoder_new(bitrate, G722_PACKED);
	G722_DEC_CTX *lib_dec = __real_g722_decoder_new(bitrate, G722_PACKED);
	static int16_t ours[PACKED_FRAMES * PCM_BYTES / 2];
	static int16_t lib[PACKED_FRAMES * PCM_BYTES / 2];
	int ours_len = 0;
	int lib_len = 0;

	zassert_not_null(lib_enc);
	zassert_not_null(lib_dec);

	coded_meta->bitrate_bps = bitrate;
	coded_meta->bytes_per_location = size;

	zassert_ok(sw_codec_init(
		packed_config(bitrate, bitrate == 48000 ? &lsb_packer_48k : &lsb_packer_56k)));

	for (int i = 0; i < PACKED_FRAMES; i++) {
		uint8_t lib_coded[CODED_BYTES];
		int16_t *in;
		int n;

		net_buf_reset(pcm);
		net_buf_reset(coded);
		net_buf_reset(decoded);
		fill_pcm(pcm);
		in = (int16_t *)pcm->data;

		for (int j = 0; j < PCM_BYTES / 2; j++) {
			in[j] += i * 250;
		}

		zassert_equal(g722_encode(lib_enc, in, PCM_BYTES / 2, lib_coded), size);
		zassert_ok(sw_codec_encode(pcm, coded));
		zassert_equal(coded->len, size);
		zassert_mem_equal(coded->data, lib_coded, size);

		zassert_ok(sw_codec_decode(coded, decoded));
		zassert_equal(decoded->len, PCM_BYTES);
		memcpy(&ours[ours_len], decoded->data, PCM_BYTES);
		ours_len += PCM_BYTES / 2;

		n = g722_decode(lib_dec, lib_coded, size, &lib[lib_len]);
		zassert_true(n > 0 && n <= PCM_BYTES / 2);
		lib_len += n;
	}

	zassert_true(lib_len >= ours_len - 2 && lib_len <= ours_len, "%d %d", lib_len, ours_len);
	zassert_mem_equal(ours, lib, lib_len * sizeof(int16_t));

	__real_g722_encoder_destroy(lib_enc);
	__real_g722_decoder_destroy(lib_dec);
	net_buf_unref(pcm);
	net_buf_unref(coded);
	net_buf_unref(decoded);
#endif
}

/** @brief The layout of the 56 kbit/s and 48 kbit/s packers is that of libg722 G722_PACKED. */
ZTEST(g722, test_lib_packed_mode_compat)
{
	lib_packed_compat(56000, 70);
	zassert_ok(sw_codec_uninit(packed_config(56000, &lsb_packer_56k)));
	lib_packed_compat(48000, 60);
}

/** @brief The 48 and 56 kbit/s modes encode and decode consecutive frames through a packer. */
ZTEST(g722, test_packed_roundtrip)
{
	packed_roundtrip(&msb_packer_56k, 56000, 70, true);
	zassert_ok(sw_codec_uninit(packed_config(56000, &msb_packer_56k)));
	packed_roundtrip(&msb_packer_48k, 48000, 60, true);
}

/** @brief The decoder does not need bitrate_bps in the metadata of the coded frame. */
ZTEST(g722, test_decode_ignores_coded_bitrate_metadata)
{
	struct net_buf *pcm = frame(PCM, LEFT, 16000);
	struct net_buf *coded = frame(G722, LEFT, 16000);
	struct net_buf *decoded = frame(PCM, LEFT, 16000);
	struct audio_metadata *coded_meta = net_buf_user_data(coded);

	coded_meta->bitrate_bps = 48000;
	coded_meta->bytes_per_location = 60;

	zassert_ok(sw_codec_init(packed_config(48000, &msb_packer_48k)));
	fill_pcm(pcm);
	zassert_ok(sw_codec_encode(pcm, coded));
	zassert_equal(coded->len, 60);

	/* The receive path does not set the bit rate of a received frame. */
	coded_meta->bitrate_bps = 0;
	zassert_ok(sw_codec_decode(coded, decoded));
	zassert_equal(decoded->len, PCM_BYTES);

	net_buf_unref(pcm);
	net_buf_unref(coded);
	net_buf_unref(decoded);
}

/** @brief A bit rate below 64000 needs a valid packer of the bits of its codewords. */
ZTEST(g722, test_packer_validation)
{
	struct bit_packer pack_only = custom_packer_48k;
	struct bit_packer wide = BIT_PACKER_LSB(9);

	zassert_equal(sw_codec_init(packed_config(48000, NULL)), -EINVAL);
	/* The bits of the packer are those of a codeword of the bit rate. */
	zassert_equal(sw_codec_init(packed_config(56000, &lsb_packer_48k)), -EINVAL);
	zassert_equal(sw_codec_init(packed_config(48000, &lsb_packer_56k)), -EINVAL);
	zassert_equal(sw_codec_init(packed_config(48000, &wide)), -EINVAL);

	pack_only.unpack = NULL;
	zassert_equal(sw_codec_init(packed_config(48000, &pack_only)), -EINVAL);

	/* A packer of the right bits does not make another rate a G.722 mode. */
	for (uint32_t rate = 0; rate <= 32000; rate += 32000) {
		struct bit_packer other = BIT_PACKER_LSB(rate / 8000);

		zassert_equal(sw_codec_init(packed_config(rate, &other)), -EINVAL);
	}

	zassert_equal(allocations, 0);

	/* A custom packer with both functions and the bits of the rate is accepted. */
	zassert_ok(sw_codec_init(packed_config(48000, &custom_packer_48k)));
	zassert_ok(sw_codec_uninit(packed_config(48000, &custom_packer_48k)));
}

ZTEST_SUITE(g722, NULL, NULL, NULL, after, NULL);
