/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/*
 * ztest suite for the TAC5112 audio codec driver. Runs on native_sim
 * against the I2C emulator in drivers/audio/tac5112_emul.c (see
 * boards/native_sim.overlay and prj.conf wiring), so the *real* driver
 * code and *real* I2C stack are exercised end to end.
 *
 * A note on testing NULL `dev` pointers: the convenience wrappers in
 * <zephyr/audio/codec.h> (audio_codec_configure(), audio_codec_set_property(),
 * ...) fetch the driver API table (DEVICE_API_GET()) *before* calling into
 * the driver, so passing dev == NULL to those wrappers directly is a crash,
 * not a testable error path -- by design, matching every other Zephyr device
 * subsystem. To still exercise this driver's own NULL-`dev` guards, the
 * tests below fetch the API table for a valid (non-NULL) dev once and
 * then invoke the driver's callback function pointers directly, which is
 * safe because no further NULL dereference happens before the callback's
 * own tac5112_dev_valid() check runs.
 */

#include <zephyr/ztest.h>
#include <errno.h>
#include <string.h>
#include <math.h>
#include <zephyr/device.h>
#include <zephyr/audio/codec.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/i2s.h>
#include <zephyr/drivers/emul.h>
#include <zephyr/drivers/gpio.h>
#include <drivers/tac5112.h>

#include "tac5112_private.h"
#include "tac5112_emul.h"

#define TEST_TA5112_CHANNELS_1 (1U)
#define TEST_TA5112_CHANNELS_2 (2U)
#define TEST_TA5112_CHANNELS_3 (3U)
#define TEST_TA5112_CHANNELS_4 (4U)

#define TEST_TAC5112_DEFAULT_CH_MASK (0x3U)

#define TEST_TAC5112_ROUTE_UNKNOWN (99)

#define TEST_TAC5112_CUSTOM_PLL (0x1388U)

/* Controller mode: sample rates and the CCLK frequencies fed to the codec. */
#define TEST_TAC5112_FS_48K	   (48000U)
#define TEST_TAC5112_FS_44K1	   (44100U)
#define TEST_TAC5112_CCLK_12M288   (12288000U) /* 256 x 48 kHz */
#define TEST_TAC5112_CCLK_11M2896  (11289600U) /* 256 x 44.1 kHz */
#define TEST_TAC5112_CCLK_13M	   (13000000U) /* a fixed CCLK frequency, no multiple of 48 kHz */
#define TEST_TAC5112_CCLK_12M	   (12000000U) /* a fixed CCLK frequency */
#define TEST_TAC5112_CCLK_FS_RATIO (256U)      /* the two multiples of fs above */

#define TEST_TAC5112_CCLK_FREQ_SEL_13M (2U) /* index of 13 MHz in the fixed CCLK list */

/* PASI_SAMP_RATE code that generates 48 kHz, or 44.1 kHz with FS_MODE set. */
#define TEST_TAC5112_SAMP_RATE_CODE_48K (20U)

/* FS_MODE in CNT_CLK_CFG2: selects the 48 kHz or the 44.1 kHz rate family. */
#define TEST_TAC5112_FS_MODE_48K_FAMILY	 (0U)
#define TEST_TAC5112_FS_MODE_44K1_FAMILY (1U)

/* BCLK cycles per FSYNC cycle: word size times the two channels. */
#define TEST_TAC5112_BCLK_FS_RATIO_16BIT_STEREO (16U * 2U)
#define TEST_TAC5112_BCLK_FS_RATIO_32BIT_STEREO (32U * 2U)

/* PASI_TX/RX_CHn_CFG values: channel enabled in the left or right half of the frame. */
#define TEST_TAC5112_SLOT_LEFT0_CH_CFG	(0x20U) /* left slot 0 */
#define TEST_TAC5112_SLOT_RIGHT0_CH_CFG (0x30U) /* right slot 0, which is slot 16 */

#define TEST_TA5112_SAMPLE_FREQ_HZ (48000U)

/* Just outside the driver's supported sample-rate range on each side, derived
 * from the driver limits so they cannot drift out of sync with it.
 */
#define TEST_TA5112_FRAME_CLK_HZ_FLOOR_BELOW   (TAC5112_FS_MIN_HZ - 1U)
#define TEST_TA5112_FRAME_CLK_HZ_CEILING_ABOVE (TAC5112_FS_MAX_HZ + 1U)

#define TEST_TAC5112_REG_CLK_CFG15 (0x07U)

#define TEST_TAC5112_DVOL		(0xAAU)
#define TEST_TAC5112_DVOL_CEILING_ABOVE (TAC5112_DAC_VOL_HALF_DB_MAX + 10)

#define TEST_TAC5112_DVOL_DB (10) /* +5.0 dB */

#define TEST_AUDIO_PROPERTY_NOT_SUPPORTED (AUDIO_PROPERTY_INPUT_MUTE + 1)

#define TEST_TAC5112_REG_CH_EN_RESET_VAL     (0xCCU)
#define TEST_TAC5112_REG_INT_MASK0_RESET_VAL (0xFFU)
#define TEST_TAC5112_REG_CLK_CFG15_RESET_VAL (0x01U)

#define TAC5112_EMUL_NODE DT_ALIAS(tac5112_0)

/* Retry delay used to park a failed-read retry for the duration of a test. */
#define TEST_TAC5112_PARKED_RETRY_MS (600000U)

/* Minimum value for JMUL */
#define TEST_TAC5112_JMUL_MIN	1U
/* JMUL maximum value */
#define TEST_TAC5112_JMUL_MAX	511U
/* Minimum value for DMUL */
#define TEST_TAC5112_DMUL_MIN	0U
/* Maximum value for DMUL */
#define TEST_TAC5112_DMUL_MAX	9999U
/* Test value for JMUL */
#define TEST_TAC5112_JMUL	8U
/* Steps above or below the maximum or minimum of DMUL */
#define TEST_TAC5112_DMUL_STEPS 16U

/* Scaled multiplier, JMUL * 10000 + DMUL, as used by the driver to convert ppm to steps */
#define TEST_TAC5112_M_SCALED(dmul) (TEST_TAC5112_JMUL * 10000U + (dmul))
/* ppm that is closest to the given number of DMUL steps, when starting from the given DMUL */
#define TEST_TAC5112_STEPS_TO_PPM(steps, dmul)                                                     \
	((int32_t)round(((double)(steps) * 1e6) / (double)TEST_TAC5112_M_SCALED(dmul)))

/* TEST_TAC5112_DMUL_STEPS steps below the maximum DMUL value */
#define TEST_TAC5112_DMUL_BELOW_MAX (TEST_TAC5112_DMUL_MAX - TEST_TAC5112_DMUL_STEPS)
/* TEST_TAC5112_DMUL_STEPS steps above the minimum DMUL value */
#define TEST_TAC5112_DMUL_ABOVE_MIN (TEST_TAC5112_DMUL_MIN + TEST_TAC5112_DMUL_STEPS)

/* One DMUL step, starting from TEST_TAC5112_DMUL_BELOW_MAX */
#define TEST_TAC5112_DMUL_TRIM_ONE_STEP_PPM                                                        \
	TEST_TAC5112_STEPS_TO_PPM(1, TEST_TAC5112_DMUL_BELOW_MAX)
/* TEST_TAC5112_DMUL_STEPS steps up, from TEST_TAC5112_DMUL_BELOW_MAX to TEST_TAC5112_DMUL_MAX */
#define TEST_TAC5112_DMUL_TRIM_UP_PPM                                                              \
	TEST_TAC5112_STEPS_TO_PPM(TEST_TAC5112_DMUL_STEPS, TEST_TAC5112_DMUL_BELOW_MAX)
/* One step more than TEST_TAC5112_DMUL_TRIM_UP_PPM: the first value above the maximum */
#define TEST_TAC5112_DMUL_TRIM_UP_SATURATE_PPM                                                     \
	TEST_TAC5112_STEPS_TO_PPM(TEST_TAC5112_DMUL_STEPS + 1, TEST_TAC5112_DMUL_BELOW_MAX)
/* TEST_TAC5112_DMUL_STEPS steps down, from TEST_TAC5112_DMUL_ABOVE_MIN to TEST_TAC5112_DMUL_MIN */
#define TEST_TAC5112_DMUL_TRIM_DOWN_PPM                                                            \
	TEST_TAC5112_STEPS_TO_PPM(TEST_TAC5112_DMUL_STEPS, TEST_TAC5112_DMUL_ABOVE_MIN)
/* One step more than TEST_TAC5112_DMUL_TRIM_DOWN_PPM: the first value below the minimum */
#define TEST_TAC5112_DMUL_TRIM_DOWN_SATURATE_PPM                                                   \
	TEST_TAC5112_STEPS_TO_PPM(TEST_TAC5112_DMUL_STEPS + 1, TEST_TAC5112_DMUL_ABOVE_MIN)

struct tac5112_fixture {
	const struct device *dev;
};

static struct tac5112_fixture fixture;

/* State recorded by fault_cb(), which runs on the system workqueue. */
static struct {
	uint32_t count;
	uint32_t last_errors;
	const struct device *last_dev;
} fault_log;

static struct audio_codec_cfg valid_codec_cfg(void)
{
	struct audio_codec_cfg cfg = {0};

	cfg.mclk_freq = 0U;
	cfg.dai_type = AUDIO_DAI_TYPE_I2S;
	cfg.dai_route = AUDIO_ROUTE_PLAYBACK_CAPTURE;
	cfg.dai_cfg.i2s.word_size = AUDIO_PCM_WIDTH_16_BITS;
	cfg.dai_cfg.i2s.channels = TEST_TA5112_CHANNELS_2;
	cfg.dai_cfg.i2s.format = I2S_FMT_DATA_FORMAT_I2S;
	cfg.dai_cfg.i2s.options = I2S_OPT_BIT_CLK_TARGET | I2S_OPT_FRAME_CLK_TARGET;
	cfg.dai_cfg.i2s.frame_clk_freq = TEST_TA5112_SAMPLE_FREQ_HZ;

	return cfg;
}

static void configure_dut(const struct device *dev)
{
	struct audio_codec_cfg cfg = valid_codec_cfg();

	zassert_ok(audio_codec_configure(dev, &cfg), "baseline configure() failed");
}

static void fault_cb(const struct device *dev, uint32_t errors)
{
	fault_log.count++;
	fault_log.last_errors = errors;
	fault_log.last_dev = dev;
}

/* Wait for the driver's deferred fault handling triggered by the IRQ edge. */
static void fault_work_drain(const struct device *dev)
{
	struct tac5112_data *data = dev->data;
	struct k_work_sync sync;

	/* Flushing twice covers the first run and one retry of a failed read: a flush
	 * does not wait for a retry that the handler schedules during that run. The
	 * driver can retry up to TAC5112_FAULT_RETRY_MAX times and then keeps
	 * polling, so a test that injects more failures calls this in a loop.
	 */
	(void)k_work_flush_delayable(&data->fault_work, &sync);
	(void)k_work_flush_delayable(&data->fault_work, &sync);
}

static void *tac5112_suite_setup(void)
{
	fixture.dev = DEVICE_DT_GET(DT_ALIAS(tac5112_0));
	zassert_true(device_is_ready(fixture.dev), "TAC5112 emulated device is not ready");

	return &fixture;
}

static void tac5112_suite_reset(void *f)
{
	ARG_UNUSED(f);

	struct tac5112_data *d = fixture.dev->data;
	struct k_work_sync sync;

	(void)k_work_cancel_delayable_sync(&d->fault_work, &sync);
	tac5112_emul_clear_failures(EMUL_DT_GET(TAC5112_EMUL_NODE));
	d->fault_pending = 0U;
	d->fault_retries = 0U;
	d->fault_retry_ms = TAC5112_FAULT_RETRY_MS;

	zassert_equal(tac5112_reg_write(fixture.dev, TAC5112_REG_SW_RESET, 1U), 0,
		      "Failed to reset the TAC5112");

	zassert_ok(audio_codec_register_error_callback(fixture.dev, NULL));
	memset(&fault_log, 0, sizeof(fault_log));
}

ZTEST_SUITE(tac5112, NULL, tac5112_suite_setup, tac5112_suite_reset, NULL, NULL);

/* I2S/LJ stereo: channel 1 is left slot 0, channel 2 is right slot 0, on TX and RX. */
static void expect_stereo_slots(const struct device *dev)
{
	static const struct {
		struct tac5112_reg reg;
		uint8_t expect;
	} slots[] = {
		{TAC5112_REG_PASI_TX_CH1_CFG, TEST_TAC5112_SLOT_LEFT0_CH_CFG},
		{TAC5112_REG_PASI_TX_CH2_CFG, TEST_TAC5112_SLOT_RIGHT0_CH_CFG},
		{TAC5112_REG_PASI_RX_CH1_CFG, TEST_TAC5112_SLOT_LEFT0_CH_CFG},
		{TAC5112_REG_PASI_RX_CH2_CFG, TEST_TAC5112_SLOT_RIGHT0_CH_CFG},
	};
	uint8_t val;

	/* An empty or shortened table would make this check pass without testing. */
	BUILD_ASSERT(ARRAY_SIZE(slots) == 4U, "expected the TX and RX slots of both channels");

	for (int i = 0; i < ARRAY_SIZE(slots); i++) {
		zassert_ok(tac5112_reg_read(dev, slots[i].reg, &val));
		zassert_equal(val, slots[i].expect, "slot register 0x%02x: got 0x%02x, want 0x%02x",
			      slots[i].reg.addr, val, slots[i].expect);
	}
}

ZTEST_F(tac5112, test_configure_accepts_valid_i2s_target_config)
{
	struct audio_codec_cfg cfg = valid_codec_cfg();
	uint8_t val;

	zassert_ok(audio_codec_configure(fixture->dev, &cfg));

	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_PASI_CFG0, &val));
	zassert_equal((val & TAC5112_PASI_FORMAT_MASK) >> TAC5112_PASI_FORMAT_SHIFT,
		      TAC5112_PASI_FORMAT_I2S, "I2S format not programmed, got 0x%02x", val);
	zassert_equal((val & TAC5112_PASI_WLEN_MASK) >> TAC5112_PASI_WLEN_SHIFT,
		      TAC5112_PASI_WLEN_16, "16-bit word length not programmed, got 0x%02x", val);

	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CH_EN, &val));
	zassert_equal(val, TAC5112_CH_EN_IN_CH1_BIT | TAC5112_CH_EN_IN_CH2_BIT |
				   TAC5112_CH_EN_OUT_CH1_BIT | TAC5112_CH_EN_OUT_CH2_BIT);

	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_PWR_CFG, &val));
	/* The ADC is powered; MICBIAS stays off because the node has no micbias-enable. */
	zassert_equal(val, TAC5112_PWR_CFG_ADC_PDZ_BIT);

	expect_stereo_slots(fixture->dev);
}

ZTEST_F(tac5112, test_configure_left_justified_programs_lj_format)
{
	struct audio_codec_cfg cfg = valid_codec_cfg();
	uint8_t val;

	cfg.dai_type = AUDIO_DAI_TYPE_LEFT_JUSTIFIED;
	cfg.dai_cfg.i2s.format = I2S_FMT_DATA_FORMAT_LEFT_JUSTIFIED;
	zassert_ok(audio_codec_configure(fixture->dev, &cfg));

	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_PASI_CFG0, &val));
	zassert_equal((val & TAC5112_PASI_FORMAT_MASK) >> TAC5112_PASI_FORMAT_SHIFT,
		      TAC5112_PASI_FORMAT_LJ, "LJ format not programmed, got 0x%02x", val);
	zassert_equal((val & TAC5112_PASI_WLEN_MASK) >> TAC5112_PASI_WLEN_SHIFT,
		      TAC5112_PASI_WLEN_16, "word length disturbed, got 0x%02x", val);

	expect_stereo_slots(fixture->dev);
}

ZTEST_F(tac5112, test_configure_applies_clock_polarity)
{
	static const struct {
		uint32_t flags;
		uint8_t expect;
	} cases[] = {
		{0U, 0U},
		{I2S_FMT_BIT_CLK_INV, TAC5112_PASI_BCLK_POL_BIT},
		{I2S_FMT_FRAME_CLK_INV, TAC5112_PASI_FSYNC_POL_BIT},
		{I2S_FMT_BIT_CLK_INV | I2S_FMT_FRAME_CLK_INV,
		 TAC5112_PASI_BCLK_POL_BIT | TAC5112_PASI_FSYNC_POL_BIT},
	};
	uint8_t val;

	for (int i = 0; i < ARRAY_SIZE(cases); i++) {
		struct audio_codec_cfg cfg = valid_codec_cfg();

		cfg.dai_cfg.i2s.format |= cases[i].flags;
		zassert_ok(audio_codec_configure(fixture->dev, &cfg));
		zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_PASI_CFG0, &val));
		zassert_equal(val & (TAC5112_PASI_BCLK_POL_BIT | TAC5112_PASI_FSYNC_POL_BIT),
			      cases[i].expect, "flags 0x%x: PASI_CFG0 0x%02x", cases[i].flags, val);
	}
}

ZTEST_F(tac5112, test_configure_applies_dai_route)
{
	struct audio_codec_cfg cfg = valid_codec_cfg();
	uint8_t ch_en;
	uint8_t pwr;

	cfg.dai_route = AUDIO_ROUTE_PLAYBACK;
	zassert_ok(audio_codec_configure(fixture->dev, &cfg));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CH_EN, &ch_en));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_PWR_CFG, &pwr));
	zassert_equal(ch_en, tac5112_ch_en_from_masks(0U, TEST_TAC5112_DEFAULT_CH_MASK),
		      "playback: got 0x%02x", ch_en);
	zassert_equal(pwr & TAC5112_PWR_CFG_ADC_PDZ_BIT, 0U, "playback must leave ADC off");

	cfg.dai_route = AUDIO_ROUTE_CAPTURE;
	zassert_ok(audio_codec_configure(fixture->dev, &cfg));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CH_EN, &ch_en));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_PWR_CFG, &pwr));
	zassert_equal(ch_en, tac5112_ch_en_from_masks(TEST_TAC5112_DEFAULT_CH_MASK, 0U),
		      "capture: got 0x%02x", ch_en);
	zassert_equal(pwr & TAC5112_PWR_CFG_ADC_PDZ_BIT, TAC5112_PWR_CFG_ADC_PDZ_BIT);

	cfg.dai_route = AUDIO_ROUTE_PLAYBACK_CAPTURE;
	zassert_ok(audio_codec_configure(fixture->dev, &cfg));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CH_EN, &ch_en));
	zassert_equal(ch_en,
		      tac5112_ch_en_from_masks(TEST_TAC5112_DEFAULT_CH_MASK,
					       TEST_TAC5112_DEFAULT_CH_MASK),
		      "playback+capture: 0x%02x", ch_en);
}

ZTEST_F(tac5112, test_configure_rejects_unsupported_dai_route)
{
	struct audio_codec_cfg cfg = valid_codec_cfg();

	cfg.dai_route = AUDIO_ROUTE_BYPASS;
	zassert_equal(audio_codec_configure(fixture->dev, &cfg), -ENOTSUP);

	cfg.dai_route = (audio_route_t)TEST_TAC5112_ROUTE_UNKNOWN;
	zassert_equal(audio_codec_configure(fixture->dev, &cfg), -ENOTSUP);
}

ZTEST_F(tac5112, test_configure_rejects_null_cfg)
{
	const struct audio_codec_driver_api *api = DEVICE_API_GET(audio_codec, fixture->dev);

	zassert_equal(audio_codec_configure(fixture->dev, NULL), -EINVAL);

	struct audio_codec_cfg cfg = valid_codec_cfg();

	zassert_equal(api->configure(NULL, &cfg), -EINVAL);
}

ZTEST_F(tac5112, test_configure_rejects_wrong_channel_count)
{
	struct audio_codec_cfg cfg = valid_codec_cfg();

	cfg.dai_cfg.i2s.channels = TEST_TA5112_CHANNELS_1;
	zassert_equal(audio_codec_configure(fixture->dev, &cfg), -EINVAL);

	cfg.dai_cfg.i2s.channels = TEST_TA5112_CHANNELS_3;
	zassert_equal(audio_codec_configure(fixture->dev, &cfg), -EINVAL);

	cfg.dai_cfg.i2s.channels = TEST_TA5112_CHANNELS_4;
	zassert_equal(audio_codec_configure(fixture->dev, &cfg), -EINVAL);
}

ZTEST_F(tac5112, test_configure_rejects_out_of_range_sample_rate)
{
	struct audio_codec_cfg cfg = valid_codec_cfg();

	cfg.dai_cfg.i2s.frame_clk_freq = TEST_TA5112_FRAME_CLK_HZ_FLOOR_BELOW;
	zassert_equal(audio_codec_configure(fixture->dev, &cfg), -EINVAL);

	cfg.dai_cfg.i2s.frame_clk_freq = TEST_TA5112_FRAME_CLK_HZ_CEILING_ABOVE;
	zassert_equal(audio_codec_configure(fixture->dev, &cfg), -EINVAL);
}

static struct audio_codec_cfg controller_cfg(uint32_t fs, uint32_t mclk)
{
	struct audio_codec_cfg cfg = valid_codec_cfg();

	cfg.dai_cfg.i2s.options = 0U; /* codec drives both BCLK and FSYNC */
	cfg.dai_cfg.i2s.frame_clk_freq = fs;
	cfg.mclk_freq = mclk;

	return cfg;
}

ZTEST(tac5112, test_controller_calc_mclk_multiple_of_fs)
{
	struct audio_codec_cfg cfg = controller_cfg(TEST_TAC5112_FS_48K, TEST_TAC5112_CCLK_12M288);
	struct tac5112_controller_cfg out;

	zassert_ok(tac5112_controller_calc(&cfg, &out));

	/* 12.288 MHz is 256 times 48 kHz: CCLK synchronised with FSYNC, ratio programmed. */
	zassert_equal(out.clk_src, TAC5112_PLL_CLK_SRC_CCLK_PASI_FSYNC);
	zassert_equal(out.cclk_ratio, TEST_TAC5112_CCLK_FS_RATIO);
	zassert_equal(out.bclk_ratio, TEST_TAC5112_BCLK_FS_RATIO_16BIT_STEREO);
	zassert_equal(out.samp_rate_code, TEST_TAC5112_SAMP_RATE_CODE_48K);

	/* Controller mode, 48 kHz family, no fixed CCLK frequency. */
	zassert_equal(out.cnt_clk_cfg2_mask, TAC5112_PASI_CNT_CFG_BIT | TAC5112_FS_MODE_BIT);
	zassert_equal(out.cnt_clk_cfg2, TAC5112_PASI_CNT_CFG_BIT);
}

ZTEST(tac5112, test_controller_calc_44k1_family)
{
	struct audio_codec_cfg cfg =
		controller_cfg(TEST_TAC5112_FS_44K1, TEST_TAC5112_CCLK_11M2896);
	struct tac5112_controller_cfg out;

	zassert_ok(tac5112_controller_calc(&cfg, &out));

	zassert_equal(out.clk_src, TAC5112_PLL_CLK_SRC_CCLK_PASI_FSYNC);
	zassert_equal(out.cclk_ratio, TEST_TAC5112_CCLK_FS_RATIO);
	zassert_equal(out.samp_rate_code, TEST_TAC5112_SAMP_RATE_CODE_48K,
		      "44.1 kHz shares its code with 48 kHz");
	zassert_equal(out.cnt_clk_cfg2, TAC5112_PASI_CNT_CFG_BIT | TAC5112_FS_MODE_BIT,
		      "FS_MODE must select the 44.1 kHz family");
}

ZTEST(tac5112, test_controller_calc_fixed_cclk_frequency)
{
	/* 13 MHz is not a multiple of 48 kHz but is the third fixed CCLK frequency. */
	struct audio_codec_cfg cfg = controller_cfg(TEST_TAC5112_FS_48K, TEST_TAC5112_CCLK_13M);
	struct tac5112_controller_cfg out;

	zassert_ok(tac5112_controller_calc(&cfg, &out));

	/* Test the tac5112_controller_cfg has been correctly populated */
	zassert_equal(out.clk_src, TAC5112_PLL_CLK_SRC_FIXED_CCLK);
	zassert_equal(out.cclk_ratio, 0U, "the CCLK/FSYNC ratio is not used in fixed mode");
	zassert_equal(out.cnt_clk_cfg2_mask,
		      TAC5112_PASI_CNT_CFG_BIT | TAC5112_FS_MODE_BIT | TAC5112_CCLK_FREQ_SEL_MASK);
	zassert_equal(out.cnt_clk_cfg2,
		      TAC5112_PASI_CNT_CFG_BIT |
			      (TEST_TAC5112_CCLK_FREQ_SEL_13M << TAC5112_CCLK_FREQ_SEL_SHIFT),
		      "CCLK_FREQ_SEL must select 13 MHz");
}

ZTEST(tac5112, test_controller_calc_rejects_unusable_configurations)
{
	struct tac5112_controller_cfg out;
	struct audio_codec_cfg cfg;

	/* CCLK below and above the supported range. */
	cfg = controller_cfg(48000U, 255999U);
	zassert_equal(tac5112_controller_calc(&cfg, &out), -EINVAL);
	cfg = controller_cfg(48000U, 36864001U);
	zassert_equal(tac5112_controller_calc(&cfg, &out), -EINVAL);

	/* In range, but neither a multiple of the sample rate nor a fixed CCLK frequency. */
	cfg = controller_cfg(48000U, 13500000U);
	zassert_equal(tac5112_controller_calc(&cfg, &out), -EINVAL);

	/* 45 kHz is not a rate the codec generates, even with a matching CCLK. */
	cfg = controller_cfg(45000U, 11520000U);
	zassert_equal(tac5112_controller_calc(&cfg, &out), -EINVAL);

	/* No channels gives a zero BCLK ratio. */
	cfg = controller_cfg(TEST_TAC5112_FS_48K, TEST_TAC5112_CCLK_12M288);
	cfg.dai_cfg.i2s.channels = 0U;
	zassert_equal(tac5112_controller_calc(&cfg, &out), -EINVAL);
}

static uint8_t reg_read(const struct device *dev, struct tac5112_reg reg)
{
	uint8_t val;

	zassert_ok(tac5112_reg_read(dev, reg, &val));
	return val;
}

/* DAC channels that a test changes, as a mask (bit 0 = left, bit 1 = right). */
#define TEST_TAC5112_DAC_LEFT  (0x1U)
#define TEST_TAC5112_DAC_RIGHT (0x2U)

/*
 * A volume or mute change to some DAC channels must not reach the other DAC channels
 * or the ADC: they must still hold their reset 0 dB values.
 */
static void expect_untouched_volumes(const struct device *dev, uint8_t changed_dac_mask)
{
	static const struct tac5112_reg dac_regs[2][2] = {
		{TAC5112_REG_DAC_CH1A_CFG0, TAC5112_REG_DAC_CH1B_CFG0},
		{TAC5112_REG_DAC_CH2A_CFG0, TAC5112_REG_DAC_CH2B_CFG0},
	};

	for (int ch = 0; ch < ARRAY_SIZE(dac_regs); ch++) {
		if ((changed_dac_mask & BIT(ch)) != 0U) {
			continue;
		}

		for (int r = 0; r < ARRAY_SIZE(dac_regs[ch]); r++) {
			zassert_equal(reg_read(dev, dac_regs[ch][r]), TAC5112_DAC_DVOL_0DB,
				      "DAC channel %u register %c changed", (unsigned int)ch + 1U,
				      (r == 0U) ? 'A' : 'B');
		}
	}

	zassert_equal(reg_read(dev, TAC5112_REG_ADC_CH1_CFG2), TAC5112_ADC_DVOL_0DB,
		      "ADC channel 1 changed");
	zassert_equal(reg_read(dev, TAC5112_REG_ADC_CH2_CFG2), TAC5112_ADC_DVOL_0DB,
		      "ADC channel 2 changed");
}

ZTEST_F(tac5112, test_configure_target_mode_leaves_controller_setup_off)
{
	struct audio_codec_cfg cfg = valid_codec_cfg();

	zassert_ok(audio_codec_configure(fixture->dev, &cfg));

	zassert_equal(
		reg_read(fixture->dev, TAC5112_REG_PASI_TX_CFG0) &
			(TAC5112_PASI_TX_USE_INT_BCLK_BIT | TAC5112_PASI_TX_USE_INT_FSYNC_BIT),
		0U);
	zassert_equal(reg_read(fixture->dev, TAC5112_REG_CNT_CLK_CFG2) & TAC5112_PASI_CNT_CFG_BIT,
		      0U);
	zassert_equal(reg_read(fixture->dev, TAC5112_REG_INTF_CFG0) &
			      TAC5112_INTF_CFG0_CCLK_SEL_MASK,
		      0U);
	zassert_equal(reg_read(fixture->dev, TAC5112_REG_CLK_CFG0) & TAC5112_PASI_SAMP_RATE_MASK,
		      TAC5112_PASI_SAMP_RATE_AUTO, "target mode must auto-detect the rate");
}

ZTEST_F(tac5112, test_configure_controller_mode_with_mclk_multiple_of_fs)
{
	/* 12.288 MHz CCLK on GPIO2, 48 kHz, 2 x 16-bit slots. */
	struct audio_codec_cfg cfg = controller_cfg(TEST_TAC5112_FS_48K, TEST_TAC5112_CCLK_12M288);
	const struct device *dev = fixture->dev;

	zassert_ok(audio_codec_configure(dev, &cfg));

	expect_stereo_slots(dev);

	/* GPIO2 is an input carrying CCLK. */
	zassert_equal((reg_read(dev, TAC5112_REG_GPIO2_CFG0) & TAC5112_GPIO2_CFG_MASK) >>
			      TAC5112_GPIO2_CFG_SHIFT,
		      TAC5112_GPIO2_CFG_INPUT);
	zassert_equal((reg_read(dev, TAC5112_REG_INTF_CFG0) & TAC5112_INTF_CFG0_CCLK_SEL_MASK) >>
			      TAC5112_INTF_CFG0_CCLK_SEL_SHIFT,
		      TAC5112_INTF_CFG0_CCLK_SEL_GPIO2);

	/* Primary ASI is the controller, 48 kHz family. */
	zassert_equal(reg_read(dev, TAC5112_REG_CNT_CLK_CFG2) &
			      (TAC5112_PASI_CNT_CFG_BIT | TAC5112_FS_MODE_BIT),
		      TAC5112_PASI_CNT_CFG_BIT);

	/* CCLK/FSYNC ratio 12.288 MHz / 48 kHz = 256 = 0x0100, over two registers. */
	zassert_equal(reg_read(dev, TAC5112_REG_CNT_CLK_CFG0) & TAC5112_CCLK_FS_RATIO_MSB_MASK,
		      TEST_TAC5112_CCLK_FS_RATIO >> 8);
	zassert_equal(reg_read(dev, TAC5112_REG_CNT_CLK_CFG1), TEST_TAC5112_CCLK_FS_RATIO & 0xFFU);

	/* BCLK/FSYNC ratio 16 x 2 = 32 (only the low register is used) and the 48 kHz
	 * sample-rate setting.
	 */
	zassert_equal(reg_read(dev, TAC5112_REG_CNT_CLK_CFG3) & TAC5112_PASI_BCLK_FS_RATIO_MSB_MASK,
		      TEST_TAC5112_BCLK_FS_RATIO_16BIT_STEREO >> 8);
	zassert_equal(reg_read(dev, TAC5112_REG_CNT_CLK_CFG4),
		      TEST_TAC5112_BCLK_FS_RATIO_16BIT_STEREO & 0xFFU);
	zassert_equal((reg_read(dev, TAC5112_REG_CLK_CFG0) & TAC5112_PASI_SAMP_RATE_MASK) >>
			      TAC5112_PASI_SAMP_RATE_SHIFT,
		      TEST_TAC5112_SAMP_RATE_CODE_48K);

	/* CCLK synchronised with the primary FSYNC is the clock source. */
	zassert_equal((reg_read(dev, TAC5112_REG_CLK_CFG2) & TAC5112_CLK_SRC_SEL_MASK) >>
			      TAC5112_CLK_SRC_SEL_SHIFT,
		      TAC5112_PLL_CLK_SRC_CCLK_PASI_FSYNC);

	/* The codec generates its output data from the internal clocks. */
	zassert_equal(reg_read(dev, TAC5112_REG_PASI_TX_CFG0) & (TAC5112_PASI_TX_USE_INT_BCLK_BIT |
								 TAC5112_PASI_TX_USE_INT_FSYNC_BIT),
		      TAC5112_PASI_TX_USE_INT_BCLK_BIT | TAC5112_PASI_TX_USE_INT_FSYNC_BIT);
}

ZTEST_F(tac5112, test_configure_controller_mode_44k1_family_and_wide_slots)
{
	/* 11.2896 MHz = 256 x 44.1 kHz, 2 x 32-bit slots -> ratio 64. */
	struct audio_codec_cfg cfg =
		controller_cfg(TEST_TAC5112_FS_44K1, TEST_TAC5112_CCLK_11M2896);
	const struct device *dev = fixture->dev;

	cfg.dai_cfg.i2s.word_size = AUDIO_PCM_WIDTH_32_BITS;
	zassert_ok(audio_codec_configure(dev, &cfg));

	zassert_equal(reg_read(dev, TAC5112_REG_CNT_CLK_CFG2) & TAC5112_FS_MODE_BIT,
		      TAC5112_FS_MODE_BIT);
	zassert_equal(reg_read(dev, TAC5112_REG_CNT_CLK_CFG4),
		      TEST_TAC5112_BCLK_FS_RATIO_32BIT_STEREO);
}

ZTEST_F(tac5112, test_configure_controller_mode_programs_the_cclk_fsync_ratio)
{
	static const struct {
		uint32_t fs;
		uint32_t mclk;
		uint8_t msb;
		uint8_t lsb;
	} cases[] = {
		/* TI's reference: 22.5792 MHz / 44.1 kHz = 512 -> 0x02 / 0x00. */
		{44100U, 22579200U, 0x02U, 0x00U}, {48000U, 12288000U, 0x01U, 0x00U},
		{48000U, 24576000U, 0x02U, 0x00U}, {16000U, 12288000U, 0x03U, 0x00U}, /* 768 */
		{44100U, 11289600U, 0x01U, 0x00U},				      /* 256 */
		{48000U, 18432000U, 0x01U, 0x80U}, /* 384: a non-zero LSB */
		{8000U, 36864000U, 0x12U, 0x00U},  /* 4608: MSB above one bit */
	};

	for (int i = 0; i < ARRAY_SIZE(cases); i++) {
		struct audio_codec_cfg cfg = controller_cfg(cases[i].fs, cases[i].mclk);
		const struct device *dev = fixture->dev;
		int ret = audio_codec_configure(dev, &cfg);

		zassert_ok(ret, "%u Hz / %u Hz: configure returned %d", cases[i].mclk, cases[i].fs,
			   ret);
		zassert_equal(
			reg_read(dev, TAC5112_REG_CNT_CLK_CFG0) & TAC5112_CCLK_FS_RATIO_MSB_MASK,
			cases[i].msb, "%u/%u: wrong CNT_CLK_CFG0", cases[i].mclk, cases[i].fs);
		zassert_equal(reg_read(dev, TAC5112_REG_CNT_CLK_CFG1), cases[i].lsb,
			      "%u/%u: wrong CNT_CLK_CFG1", cases[i].mclk, cases[i].fs);
	}
}

ZTEST_F(tac5112, test_configure_controller_mode_fixed_cclk_frequency)
{
	/* 13 MHz is not a multiple of 48 kHz, so the fixed-CCLK mode is used. */
	struct audio_codec_cfg cfg = controller_cfg(TEST_TAC5112_FS_48K, TEST_TAC5112_CCLK_13M);
	const struct device *dev = fixture->dev;

	zassert_ok(audio_codec_configure(dev, &cfg));

	zassert_equal((reg_read(dev, TAC5112_REG_CLK_CFG2) & TAC5112_CLK_SRC_SEL_MASK) >>
			      TAC5112_CLK_SRC_SEL_SHIFT,
		      TAC5112_PLL_CLK_SRC_FIXED_CCLK);
	zassert_equal((reg_read(dev, TAC5112_REG_CNT_CLK_CFG2) & TAC5112_CCLK_FREQ_SEL_MASK) >>
			      TAC5112_CCLK_FREQ_SEL_SHIFT,
		      TEST_TAC5112_CCLK_FREQ_SEL_13M, "13 MHz is CCLK_FREQ_SEL 2");
	zassert_equal(reg_read(dev, TAC5112_REG_CNT_CLK_CFG2) & TAC5112_PASI_CNT_CFG_BIT,
		      TAC5112_PASI_CNT_CFG_BIT);

	/* No integer CCLK/FSYNC ratio exists, so the registers keep auto-detect. */
	zassert_equal(reg_read(dev, TAC5112_REG_CNT_CLK_CFG0) & TAC5112_CCLK_FS_RATIO_MSB_MASK, 0U);
	zassert_equal(reg_read(dev, TAC5112_REG_CNT_CLK_CFG1), 0U);
}

ZTEST_F(tac5112, test_configure_controller_mode_picks_rate_code_and_family_together)
{
	static const struct {
		uint32_t fs;
		uint8_t code;
		uint8_t fs_mode;
	} cases[] = {
		{TEST_TAC5112_FS_48K, TEST_TAC5112_SAMP_RATE_CODE_48K,
		 TEST_TAC5112_FS_MODE_48K_FAMILY},
		{TEST_TAC5112_FS_44K1, TEST_TAC5112_SAMP_RATE_CODE_48K,
		 TEST_TAC5112_FS_MODE_44K1_FAMILY},
		{16000U, 28U, TEST_TAC5112_FS_MODE_48K_FAMILY},
		{14700U, 28U, TEST_TAC5112_FS_MODE_44K1_FAMILY},
		{96000U, 15U, TEST_TAC5112_FS_MODE_48K_FAMILY},
		{88200U, 15U, TEST_TAC5112_FS_MODE_44K1_FAMILY},
		{22050U, 25U, TEST_TAC5112_FS_MODE_44K1_FAMILY},
	};

	for (int i = 0; i < ARRAY_SIZE(cases); i++) {
		/* 12 MHz is a fixed CCLK frequency but not a multiple of these rates. */
		struct audio_codec_cfg cfg = controller_cfg(cases[i].fs, TEST_TAC5112_CCLK_12M);
		const struct device *dev = fixture->dev;
		int ret = audio_codec_configure(dev, &cfg);

		zassert_ok(ret, "fs %u: configure returned %d", cases[i].fs, ret);
		zassert_equal((reg_read(dev, TAC5112_REG_CLK_CFG0) & TAC5112_PASI_SAMP_RATE_MASK) >>
				      TAC5112_PASI_SAMP_RATE_SHIFT,
			      cases[i].code, "fs %u: wrong PASI_SAMP_RATE", cases[i].fs);
		zassert_equal(reg_read(dev, TAC5112_REG_CNT_CLK_CFG2) & TAC5112_FS_MODE_BIT,
			      cases[i].fs_mode, "fs %u: wrong FS_MODE", cases[i].fs);
	}
}

ZTEST_F(tac5112, test_configure_controller_mode_rejects_rates_it_cannot_generate)
{
	/* These share a code and family with a supported rate but are different
	 * rates: 45 kHz would be generated as 44.1 kHz or 48 kHz, 15 kHz as
	 * 14.7 kHz or 16 kHz, and so on.
	 */
	static const uint32_t rates[] = {45000U, 15000U, 47000U, 44000U, 16500U, 30000U};

	for (int i = 0; i < ARRAY_SIZE(rates); i++) {
		struct audio_codec_cfg cfg = controller_cfg(rates[i], TEST_TAC5112_CCLK_13M);

		zassert_equal(audio_codec_configure(fixture->dev, &cfg), -EINVAL,
			      "%u Hz must be rejected", rates[i]);
	}
}

ZTEST_F(tac5112, test_configure_controller_mode_rejects_bad_requests)
{
	struct audio_codec_cfg cfg;

	/* Mixed clock directions: PASI_CNT_CFG is a single bit. */
	cfg = controller_cfg(TEST_TAC5112_FS_48K, TEST_TAC5112_CCLK_12M288);
	cfg.dai_cfg.i2s.options = I2S_OPT_FRAME_CLK_TARGET;
	zassert_equal(audio_codec_configure(fixture->dev, &cfg), -EINVAL);

	cfg = controller_cfg(TEST_TAC5112_FS_48K, TEST_TAC5112_CCLK_12M288);
	cfg.dai_cfg.i2s.options = I2S_OPT_BIT_CLK_TARGET;
	zassert_equal(audio_codec_configure(fixture->dev, &cfg), -EINVAL);

	/* No CCLK frequency supplied. */
	cfg = controller_cfg(48000U, 0U);
	zassert_equal(audio_codec_configure(fixture->dev, &cfg), -EINVAL);

	/* Above the 36.864 MHz CCLK limit. */
	cfg = controller_cfg(48000U, 49152000U);
	zassert_equal(audio_codec_configure(fixture->dev, &cfg), -EINVAL);

	/* Neither a multiple of fs nor a CCLK_FREQ_SEL frequency. */
	cfg = controller_cfg(48000U, 13500000U);
	zassert_equal(audio_codec_configure(fixture->dev, &cfg), -EINVAL);

	cfg = controller_cfg(4150U, TEST_TAC5112_CCLK_12M);
	zassert_equal(audio_codec_configure(fixture->dev, &cfg), -EINVAL);
}

ZTEST_F(tac5112, test_configure_rejects_lsb_first_data_order)
{
	struct audio_codec_cfg cfg = valid_codec_cfg();
	uint8_t before;

	zassert_ok(audio_codec_configure(fixture->dev, &cfg));
	before = reg_read(fixture->dev, TAC5112_REG_PASI_CFG0);

	cfg.dai_cfg.i2s.format |= I2S_FMT_DATA_ORDER_LSB;
	zassert_equal(audio_codec_configure(fixture->dev, &cfg), -EINVAL);

	/* Rejected before the codec is reset or reprogrammed. */
	zassert_equal(reg_read(fixture->dev, TAC5112_REG_PASI_CFG0), before);

	/* MSB-first, the codec's only order, is still accepted. */
	cfg.dai_cfg.i2s.format = I2S_FMT_DATA_FORMAT_I2S | I2S_FMT_DATA_ORDER_MSB;
	zassert_ok(audio_codec_configure(fixture->dev, &cfg));
}

ZTEST_F(tac5112, test_configure_rejects_unsupported_word_size)
{
	static const uint8_t sizes[] = {0U,  1U,  8U,  12U, 15U, 17U, 19U, 21U,
					23U, 25U, 31U, 33U, 48U, 64U, 255U};
	struct audio_codec_cfg cfg = valid_codec_cfg();
	uint8_t val;

	zassert_ok(
		tac5112_reg_write(fixture->dev, TAC5112_REG_CLK_CFG15, TEST_TAC5112_REG_CLK_CFG15));

	for (int i = 0; i < ARRAY_SIZE(sizes); i++) {
		cfg.dai_cfg.i2s.word_size = sizes[i];
		zassert_equal(audio_codec_configure(fixture->dev, &cfg), -EINVAL,
			      "word size %u must be rejected", sizes[i]);
	}

	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG15, &val));
	zassert_equal(val, TEST_TAC5112_REG_CLK_CFG15,
		      "a rejected configuration must not touch the codec");
}

ZTEST_F(tac5112, test_configure_accepts_every_supported_word_size)
{
	static const uint8_t sizes[] = {AUDIO_PCM_WIDTH_16_BITS, AUDIO_PCM_WIDTH_20_BITS,
					AUDIO_PCM_WIDTH_24_BITS, AUDIO_PCM_WIDTH_32_BITS};
	struct audio_codec_cfg cfg = valid_codec_cfg();

	for (int i = 0; i < ARRAY_SIZE(sizes); i++) {
		cfg.dai_cfg.i2s.word_size = sizes[i];
		zassert_ok(audio_codec_configure(fixture->dev, &cfg), "word size %u rejected",
			   sizes[i]);
	}
}

ZTEST_F(tac5112, test_start_stop_output_toggles_dac_pdz_only)
{
	uint8_t before;
	uint8_t after;

	configure_dut(fixture->dev);

	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_PWR_CFG, &before));
	zassert_equal(before & TAC5112_PWR_CFG_DAC_PDZ_BIT, 0U, "DAC should start powered down");

	audio_codec_start_output(fixture->dev);
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_PWR_CFG, &after));
	zassert_equal(after, before | TAC5112_PWR_CFG_DAC_PDZ_BIT);

	audio_codec_stop_output(fixture->dev);
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_PWR_CFG, &after));
	zassert_equal(after, before);
}

ZTEST_F(tac5112, test_start_stop_direction_bitmap_validation)
{
	configure_dut(fixture->dev);

	zassert_ok(audio_codec_start(fixture->dev, AUDIO_DAI_DIR_RX));
	zassert_ok(audio_codec_stop(fixture->dev, AUDIO_DAI_DIR_TXRX));

	/* 0 and any bit above AUDIO_DAI_DIR_TXRX (0x3) must be rejected. */
	zassert_equal(audio_codec_start(fixture->dev, 0U), -EINVAL);
	zassert_equal(audio_codec_start(fixture->dev, 0x04U), -EINVAL);
	zassert_equal(audio_codec_stop(fixture->dev, 0x80U), -EINVAL);
}

ZTEST_F(tac5112, test_output_volume_bounds_checking)
{
	audio_property_value_t val;
	uint8_t before;
	uint8_t after;

	configure_dut(fixture->dev);
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_DAC_CH1A_CFG0, &before));

	val.vol = TAC5112_DAC_VOL_HALF_DB_MIN - 1;
	zassert_equal(audio_codec_set_property(fixture->dev, AUDIO_PROPERTY_OUTPUT_VOLUME,
					       AUDIO_CHANNEL_FRONT_LEFT, val),
		      -EINVAL);
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_DAC_CH1A_CFG0, &after));
	zassert_equal(before, after, "rejected volume write must not touch hardware");

	val.vol = TAC5112_DAC_VOL_HALF_DB_MAX + 1;
	zassert_equal(audio_codec_set_property(fixture->dev, AUDIO_PROPERTY_OUTPUT_VOLUME,
					       AUDIO_CHANNEL_FRONT_LEFT, val),
		      -EINVAL);
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_DAC_CH1A_CFG0, &after));
	zassert_equal(before, after, "rejected volume write must not touch hardware");

	/* 0 dB (val.vol == 0) must land exactly on the documented 0 dB code. */
	val.vol = 0;
	zassert_ok(audio_codec_set_property(fixture->dev, AUDIO_PROPERTY_OUTPUT_VOLUME,
					    AUDIO_CHANNEL_FRONT_LEFT, val));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_DAC_CH1A_CFG0, &after));
	zassert_equal(after, TAC5112_DAC_DVOL_0DB);
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_DAC_CH1B_CFG0, &after));
	zassert_equal(after, TAC5112_DAC_DVOL_0DB);

	/* The extreme ends of the range must be accepted. */
	val.vol = (int)TAC5112_DAC_VOL_HALF_DB_MIN;
	zassert_ok(audio_codec_set_property(fixture->dev, AUDIO_PROPERTY_OUTPUT_VOLUME,
					    AUDIO_CHANNEL_FRONT_LEFT, val));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_DAC_CH1A_CFG0, &after));
	zassert_equal(after, TAC5112_DAC_DVOL_MIN);

	val.vol = (int)TAC5112_DAC_VOL_HALF_DB_MAX;
	zassert_ok(audio_codec_set_property(fixture->dev, AUDIO_PROPERTY_OUTPUT_VOLUME,
					    AUDIO_CHANNEL_FRONT_LEFT, val));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_DAC_CH1A_CFG0, &after));
	zassert_equal(after, TAC5112_DAC_DVOL_MAX);
}

ZTEST_F(tac5112, test_mute_then_unmute_restores_previous_volume)
{
	audio_property_value_t val;
	uint8_t reg;

	configure_dut(fixture->dev);

	val.vol = TEST_TAC5112_DVOL_DB;
	zassert_ok(audio_codec_set_property(fixture->dev, AUDIO_PROPERTY_OUTPUT_VOLUME,
					    AUDIO_CHANNEL_FRONT_RIGHT, val));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_DAC_CH2A_CFG0, &reg));
	zassert_equal(reg, TAC5112_DAC_DVOL_0DB + TEST_TAC5112_DVOL_DB);
	expect_untouched_volumes(fixture->dev, TEST_TAC5112_DAC_RIGHT);

	val.mute = true;
	zassert_ok(audio_codec_set_property(fixture->dev, AUDIO_PROPERTY_OUTPUT_MUTE,
					    AUDIO_CHANNEL_FRONT_RIGHT, val));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_DAC_CH2A_CFG0, &reg));
	zassert_equal(reg, TAC5112_DVOL_MUTE);
	expect_untouched_volumes(fixture->dev, TEST_TAC5112_DAC_RIGHT);

	val.mute = false;
	zassert_ok(audio_codec_set_property(fixture->dev, AUDIO_PROPERTY_OUTPUT_MUTE,
					    AUDIO_CHANNEL_FRONT_RIGHT, val));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_DAC_CH2A_CFG0, &reg));
	zassert_equal(reg, TAC5112_DAC_DVOL_0DB + TEST_TAC5112_DVOL_DB,
		      "unmute must restore the cached volume");
	expect_untouched_volumes(fixture->dev, TEST_TAC5112_DAC_RIGHT);
}

ZTEST_F(tac5112, test_left_channel_volume_and_mute_do_not_affect_other_channels)
{
	const struct device *dev = fixture->dev;
	audio_property_value_t val;

	configure_dut(dev);

	val.vol = TEST_TAC5112_DVOL_DB;
	zassert_ok(audio_codec_set_property(dev, AUDIO_PROPERTY_OUTPUT_VOLUME,
					    AUDIO_CHANNEL_FRONT_LEFT, val));
	zassert_equal(reg_read(dev, TAC5112_REG_DAC_CH1A_CFG0),
		      TAC5112_DAC_DVOL_0DB + TEST_TAC5112_DVOL_DB);
	zassert_equal(reg_read(dev, TAC5112_REG_DAC_CH1B_CFG0),
		      TAC5112_DAC_DVOL_0DB + TEST_TAC5112_DVOL_DB);
	expect_untouched_volumes(dev, TEST_TAC5112_DAC_LEFT);

	val.mute = true;
	zassert_ok(audio_codec_set_property(dev, AUDIO_PROPERTY_OUTPUT_MUTE,
					    AUDIO_CHANNEL_FRONT_LEFT, val));
	zassert_equal(reg_read(dev, TAC5112_REG_DAC_CH1A_CFG0), TAC5112_DVOL_MUTE);
	zassert_equal(reg_read(dev, TAC5112_REG_DAC_CH1B_CFG0), TAC5112_DVOL_MUTE);
	expect_untouched_volumes(dev, TEST_TAC5112_DAC_LEFT);

	val.mute = false;
	zassert_ok(audio_codec_set_property(dev, AUDIO_PROPERTY_OUTPUT_MUTE,
					    AUDIO_CHANNEL_FRONT_LEFT, val));
	zassert_equal(reg_read(dev, TAC5112_REG_DAC_CH1A_CFG0),
		      TAC5112_DAC_DVOL_0DB + TEST_TAC5112_DVOL_DB,
		      "unmute must restore the cached volume");
	zassert_equal(reg_read(dev, TAC5112_REG_DAC_CH1B_CFG0),
		      TAC5112_DAC_DVOL_0DB + TEST_TAC5112_DVOL_DB,
		      "unmute must restore the cached volume");
	expect_untouched_volumes(dev, TEST_TAC5112_DAC_LEFT);
}

ZTEST_F(tac5112, test_failed_mute_write_does_not_commit_mute_state)
{
	audio_property_value_t val;
	uint8_t reg;

	configure_dut(fixture->dev);

	/* Second DAC register of the right channel NACKs: mute fails part way. */
	tac5112_emul_fail_writes(EMUL_DT_GET(TAC5112_EMUL_NODE), TAC5112_REG_DAC_CH2B_CFG0, true);

	val.mute = true;
	zassert_equal(audio_codec_set_property(fixture->dev, AUDIO_PROPERTY_OUTPUT_MUTE,
					       AUDIO_CHANNEL_FRONT_RIGHT, val),
		      -EIO, "mute must report the failed write");

	/* The already-written first register is not written back. */
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_DAC_CH2A_CFG0, &reg));
	zassert_equal(reg, TAC5112_DVOL_MUTE, "first register changed unexpectedly, got 0x%02x",
		      reg);
	expect_untouched_volumes(fixture->dev, TEST_TAC5112_DAC_RIGHT);

	tac5112_emul_fail_writes(EMUL_DT_GET(TAC5112_EMUL_NODE), TAC5112_REG_DAC_CH2B_CFG0, false);

	/* The cache still says the channel is not muted, so the next volume update
	 * rewrites both registers and brings the codec back in step.
	 */
	val.vol = TEST_TAC5112_DVOL_DB;
	zassert_ok(audio_codec_set_property(fixture->dev, AUDIO_PROPERTY_OUTPUT_VOLUME,
					    AUDIO_CHANNEL_FRONT_RIGHT, val));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_DAC_CH2A_CFG0, &reg));
	zassert_equal(reg, TAC5112_DAC_DVOL_0DB + TEST_TAC5112_DVOL_DB);
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_DAC_CH2B_CFG0, &reg));
	zassert_equal(reg, TAC5112_DAC_DVOL_0DB + TEST_TAC5112_DVOL_DB);
	expect_untouched_volumes(fixture->dev, TEST_TAC5112_DAC_RIGHT);
}

ZTEST_F(tac5112, test_input_volume_uses_adc_range)
{
	audio_property_value_t val;
	uint8_t reg;

	configure_dut(fixture->dev);

	val.vol = (int)TAC5112_ADC_VOL_HALF_DB_MAX + 1;
	zassert_equal(audio_codec_set_property(fixture->dev, AUDIO_PROPERTY_INPUT_VOLUME,
					       AUDIO_CHANNEL_ALL, val),
		      -EINVAL);

	val.vol = 0;
	zassert_ok(audio_codec_set_property(fixture->dev, AUDIO_PROPERTY_INPUT_VOLUME,
					    AUDIO_CHANNEL_ALL, val));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_ADC_CH1_CFG2, &reg));
	zassert_equal(reg, TAC5112_ADC_DVOL_0DB);
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_ADC_CH2_CFG2, &reg));
	zassert_equal(reg, TAC5112_ADC_DVOL_0DB);
}

ZTEST_F(tac5112, test_set_property_rejects_unsupported_channel_and_property)
{
	audio_property_value_t val = {.vol = 0};

	configure_dut(fixture->dev);

	zassert_equal(audio_codec_set_property(fixture->dev, AUDIO_PROPERTY_OUTPUT_VOLUME,
					       AUDIO_CHANNEL_LFE, val),
		      -ENOTSUP);
	zassert_equal(audio_codec_set_property(fixture->dev, AUDIO_PROPERTY_OUTPUT_VOLUME,
					       (audio_channel_t)(AUDIO_CHANNEL_PRIV_START + 5),
					       val),
		      -ENOTSUP);
	zassert_equal(audio_codec_set_property(fixture->dev, TEST_AUDIO_PROPERTY_NOT_SUPPORTED,
					       AUDIO_CHANNEL_ALL, val),
		      -ENOTSUP);
}

ZTEST_F(tac5112, test_set_property_rejects_null_dev)
{
	const struct audio_codec_driver_api *api = DEVICE_API_GET(audio_codec, fixture->dev);
	audio_property_value_t val = {.vol = 0};

	zassert_equal(api->set_property(NULL, AUDIO_PROPERTY_OUTPUT_VOLUME, AUDIO_CHANNEL_ALL, val),
		      -EINVAL);
}

ZTEST_F(tac5112, test_apply_properties_is_a_no_op_success)
{
	zassert_ok(audio_codec_apply_properties(fixture->dev));
}

ZTEST_F(tac5112, test_pll_auto_mode_programs_clk_src_and_clears_custom_bit)
{
	struct tac5112_pll_config pll = {
		.auto_config = true,
		.fractional_allowed = false,
		.clk_src = TAC5112_PLL_CLK_SRC_SASI_BCLK,
	};
	uint8_t val;

	configure_dut(fixture->dev);
	zassert_ok(tac5112_pll_configure(fixture->dev, &pll));

	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG2, &val));
	zassert_equal((val & TAC5112_CLK_SRC_SEL_MASK) >> TAC5112_CLK_SRC_SEL_SHIFT,
		      TAC5112_PLL_CLK_SRC_SASI_BCLK);
	zassert_equal(val & TAC5112_AUTO_PLL_FR_ALLOW_BIT, 0U);
	zassert_equal(val & TAC5112_PLL_DIS_BIT, 0U, "auto mode must leave the PLL enabled");

	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG0, &val));
	zassert_equal(val & TAC5112_CUSTOM_CLK_CFG_BIT, 0U);
}

ZTEST_F(tac5112, test_pll_custom_mode_writes_all_dividers)
{
	struct tac5112_pll_config pll = {
		.auto_config = false,
		.clk_src = TAC5112_PLL_CLK_SRC_PASI_BCLK,
		.pdiv = 2U,
		.jmul = 384U, /* > 255, exercises the JMUL MSB bit */
		.dmul = TEST_TAC5112_CUSTOM_PLL,
		.ndiv = 3U,
		.mdiv = 15U,
		.pdm_div_sel = 2U,
		.adc_modclk_div_sel = 1U,
	};
	uint8_t val;

	configure_dut(fixture->dev);
	zassert_ok(tac5112_pll_configure(fixture->dev, &pll));

	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG0, &val));
	zassert_equal(val & TAC5112_CUSTOM_CLK_CFG_BIT, TAC5112_CUSTOM_CLK_CFG_BIT);

	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG15, &val));
	zassert_equal(val, 2U);

	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG18, &val));
	zassert_equal(val, (uint8_t)(384U & 0xFFU));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG16, &val));
	zassert_equal(val & TAC5112_PLL_JMUL_MSB_BIT, TAC5112_PLL_JMUL_MSB_BIT,
		      "JMUL=384 requires the MSB bit set");
	zassert_equal(val & TAC5112_PLL_DMUL_MSB_MASK,
		      (TEST_TAC5112_CUSTOM_PLL >> 8) & TAC5112_PLL_DMUL_MSB_MASK);

	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG17, &val));
	zassert_equal(val, (uint8_t)(TEST_TAC5112_CUSTOM_PLL & 0xFFU));

	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG19, &val));
	zassert_equal(val, (uint8_t)((3U << TAC5112_NDIV_SHIFT) | (2U << TAC5112_PDM_DIV_SHIFT)));

	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG20, &val));
	zassert_equal(val, (uint8_t)((15U << TAC5112_MDIV_SHIFT) | 1U));
}

ZTEST_F(tac5112, test_pll_rejects_out_of_range_fields_without_side_effects)
{
	struct tac5112_pll_config base = {
		.auto_config = false,
		.clk_src = TAC5112_PLL_CLK_SRC_PASI_BCLK,
		.pdiv = 1U,
		.jmul = 8U,
		.dmul = 0U,
		.ndiv = 1U,
		.mdiv = 1U,
	};
	struct tac5112_pll_config bad;
	uint8_t before;
	uint8_t after;

	configure_dut(fixture->dev);
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG15, &before));

	bad = base;
	bad.jmul = TEST_TAC5112_JMUL_MIN - 1;
	zassert_equal(tac5112_pll_configure(fixture->dev, &bad), -EINVAL);

	bad = base;
	bad.jmul = TEST_TAC5112_JMUL_MAX + 1;
	zassert_equal(tac5112_pll_configure(fixture->dev, &bad), -EINVAL);

	bad = base;
	bad.dmul = TAC5112_PLL_DMUL_MAX + 1;
	zassert_equal(tac5112_pll_configure(fixture->dev, &bad), -EINVAL);

	bad = base;
	bad.ndiv = 8U;
	zassert_equal(tac5112_pll_configure(fixture->dev, &bad), -EINVAL);

	bad = base;
	bad.mdiv = 64U;
	zassert_equal(tac5112_pll_configure(fixture->dev, &bad), -EINVAL);

	bad = base;
	bad.pdm_div_sel = 5U;
	zassert_equal(tac5112_pll_configure(fixture->dev, &bad), -EINVAL);

	bad = base;
	bad.adc_modclk_div_sel = 3U;
	zassert_equal(tac5112_pll_configure(fixture->dev, &bad), -EINVAL);

	bad = base;
	bad.clk_src = (enum tac5112_pll_clk_src)6;
	zassert_equal(tac5112_pll_configure(fixture->dev, &bad), -EINVAL);

	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG15, &after));
	zassert_equal(before, after);
}

static uint16_t read_dmul(const struct device *dev)
{
	uint8_t cfg16;
	uint8_t cfg17;

	zassert_ok(tac5112_reg_read(dev, TAC5112_REG_CLK_CFG16, &cfg16));
	zassert_ok(tac5112_reg_read(dev, TAC5112_REG_CLK_CFG17, &cfg17));

	return (uint16_t)(((cfg16 & TAC5112_PLL_DMUL_MSB_MASK) << 8) | cfg17);
}

static void trim_setup_dmul(const struct device *dev, uint16_t dmul)
{
	struct tac5112_pll_config pll = {
		.auto_config = false,
		.clk_src = TAC5112_PLL_CLK_SRC_PASI_BCLK,
		.pdiv = 1U,
		.jmul = 8U,
		.dmul = dmul,
		.ndiv = 1U,
		.mdiv = 1U,
	};

	configure_dut(dev);
	zassert_ok(tac5112_pll_configure(dev, &pll));
}

ZTEST_F(tac5112, test_trim_pll_failed_second_write_disables_trimming)
{
	const struct emul *emul = EMUL_DT_GET(TAC5112_EMUL_NODE);

	trim_setup_dmul(fixture->dev, TEST_TAC5112_DMUL_BELOW_MAX);
	zassert_equal(read_dmul(fixture->dev), TEST_TAC5112_DMUL_BELOW_MAX);

	/* 0x26FF -> 0x2700 goes LSB first, so the MSB write is the second. */
	tac5112_emul_fail_writes(emul, TAC5112_REG_CLK_CFG16, true);
	zassert_equal(tac5112_pll_trim(fixture->dev, 10), -EIO);
	tac5112_emul_clear_failures(emul);

	/* The first byte is not undone, but the multiplier is still a valid one. */
	zassert_true(read_dmul(fixture->dev) <= TAC5112_PLL_DMUL_MAX,
		     "DMUL %u above the valid maximum", read_dmul(fixture->dev));

	/* DMUL is unknown, so further trims are refused until reconfiguration. */
	zassert_equal(tac5112_pll_trim(fixture->dev, 0), -ENOTSUP);

	trim_setup_dmul(fixture->dev, TEST_TAC5112_DMUL_BELOW_MAX);
	zassert_equal(tac5112_pll_trim(fixture->dev, 1000), -ERANGE);
	zassert_equal(read_dmul(fixture->dev), TAC5112_PLL_DMUL_MAX);
}

ZTEST_F(tac5112, test_pll_baseline_get_reports_the_configured_baseline)
{
	const struct device *dev = fixture->dev;
	const struct emul *emul = EMUL_DT_GET(TAC5112_EMUL_NODE);
	uint16_t jmul;
	uint16_t dmul;

	/* Auto mode after audio_codec_configure(): there is no baseline. */
	configure_dut(dev);
	zassert_equal(tac5112_pll_baseline_get(dev, &jmul, &dmul), -ENOTSUP);

	zassert_equal(tac5112_pll_baseline_get(NULL, &jmul, &dmul), -EINVAL);

	/* A custom configuration sets it, and a trim does not change it. */
	trim_setup_dmul(dev, 5000U);
	zassert_ok(tac5112_pll_baseline_get(dev, &jmul, &dmul));
	zassert_equal(jmul, 8U);
	zassert_equal(dmul, 5000U);

	zassert_ok(tac5112_pll_trim(dev, 10));
	zassert_not_equal(read_dmul(dev), 5000U);
	zassert_ok(tac5112_pll_baseline_get(dev, &jmul, &dmul));
	zassert_equal(dmul, 5000U);

	/* Either output may be omitted. */
	zassert_ok(tac5112_pll_baseline_get(dev, NULL, &dmul));
	zassert_ok(tac5112_pll_baseline_get(dev, &jmul, NULL));
	zassert_ok(tac5112_pll_baseline_get(dev, NULL, NULL));

	/* A failed trim disables trimming, so there is no usable baseline either. */
	tac5112_emul_fail_writes(emul, TAC5112_REG_CLK_CFG16, true);
	zassert_equal(tac5112_pll_trim(dev, -10), -EIO);
	tac5112_emul_clear_failures(emul);
	zassert_equal(tac5112_pll_baseline_get(dev, &jmul, &dmul), -ENOTSUP);
}

ZTEST_F(tac5112, test_trim_pll_reports_range_saturation)
{
	const struct device *dev = fixture->dev;

	/* Top of the range: from DMUL TEST_TAC5112_DMUL_BELOW_MAX the maximum is
	 * TEST_TAC5112_DMUL_STEPS steps away. TEST_TAC5112_DMUL_TRIM_UP_PPM ppm results in exactly
	 * TEST_TAC5112_DMUL_MAX.
	 */
	trim_setup_dmul(dev, TEST_TAC5112_DMUL_BELOW_MAX);
	zassert_ok(tac5112_pll_trim(dev, TEST_TAC5112_DMUL_TRIM_UP_PPM));
	zassert_equal(read_dmul(dev), TAC5112_PLL_DMUL_MAX);

	/* TEST_TAC5112_DMUL_TRIM_UP_SATURATE_PPM ppm results in DMUL of TAC5112_PLL_DMUL_MAX + 1,
	 * the first value above the maximum. The maximum is applied and the overflow is reported.
	 */
	trim_setup_dmul(dev, TEST_TAC5112_DMUL_BELOW_MAX);
	zassert_equal(tac5112_pll_trim(dev, TEST_TAC5112_DMUL_TRIM_UP_SATURATE_PPM), -ERANGE);
	zassert_equal(read_dmul(dev), TAC5112_PLL_DMUL_MAX);

	/* Bottom of the range: from DMUL TEST_TAC5112_DMUL_ABOVE_MIN, TEST_TAC5112_DMUL_MIN
	 * is TEST_TAC5112_DMUL_STEPS steps away. -TEST_TAC5112_DMUL_TRIM_DOWN_PPM ppm results in
	 * exactly TEST_TAC5112_DMUL_MIN.
	 */
	trim_setup_dmul(dev, TEST_TAC5112_DMUL_ABOVE_MIN);
	zassert_ok(tac5112_pll_trim(dev, -TEST_TAC5112_DMUL_TRIM_DOWN_PPM));
	zassert_equal(read_dmul(dev), TEST_TAC5112_DMUL_MIN);

	/* -TEST_TAC5112_DMUL_TRIM_DOWN_SATURATE_PPM ppm results in the first value below
	 * TEST_TAC5112_DMUL_MIN. TEST_TAC5112_DMUL_MIN is applied and the underflow is reported.
	 */
	trim_setup_dmul(dev, TEST_TAC5112_DMUL_ABOVE_MIN);
	zassert_equal(tac5112_pll_trim(dev, -TEST_TAC5112_DMUL_TRIM_DOWN_SATURATE_PPM), -ERANGE);
	zassert_equal(read_dmul(dev), TEST_TAC5112_DMUL_MIN);

	/* Trimming keeps working after a saturated call: the baseline is intact. */
	zassert_ok(tac5112_pll_trim(dev, 0));
	zassert_equal(read_dmul(dev), TEST_TAC5112_DMUL_STEPS);
}

ZTEST_F(tac5112, test_trim_pll_never_passes_through_an_invalid_multiplier)
{
	const struct emul *emul = EMUL_DT_GET(TAC5112_EMUL_NODE);

	trim_setup_dmul(fixture->dev, TEST_TAC5112_DMUL_BELOW_MAX);
	tac5112_emul_fail_writes(emul, TAC5112_REG_CLK_CFG16, true);
	zassert_equal(tac5112_pll_trim(fixture->dev, 10), -EIO);
	tac5112_emul_clear_failures(emul);
	zassert_true(read_dmul(fixture->dev) <= TAC5112_PLL_DMUL_MAX,
		     "intermediate DMUL %u above the valid maximum", read_dmul(fixture->dev));

	trim_setup_dmul(fixture->dev, TEST_TAC5112_DMUL_BELOW_MAX);
	tac5112_emul_fail_writes(emul, TAC5112_REG_CLK_CFG17, true);
	zassert_equal(tac5112_pll_trim(fixture->dev, -TEST_TAC5112_DMUL_TRIM_ONE_STEP_PPM), -EIO);
	tac5112_emul_clear_failures(emul);
	zassert_true(read_dmul(fixture->dev) <= TAC5112_PLL_DMUL_MAX,
		     "intermediate DMUL %u above the valid maximum", read_dmul(fixture->dev));

	trim_setup_dmul(fixture->dev, TEST_TAC5112_DMUL_BELOW_MAX);
	zassert_ok(tac5112_pll_trim(fixture->dev, -TEST_TAC5112_DMUL_TRIM_ONE_STEP_PPM));
	zassert_equal(read_dmul(fixture->dev), TEST_TAC5112_DMUL_BELOW_MAX - 1);

	trim_setup_dmul(fixture->dev, TEST_TAC5112_DMUL_BELOW_MAX);
	zassert_equal(tac5112_pll_trim(fixture->dev, 1000), -ERANGE);
	zassert_equal(read_dmul(fixture->dev), TAC5112_PLL_DMUL_MAX);
}

ZTEST_F(tac5112, test_custom_pll_is_disabled_while_dividers_are_written)
{
	const struct emul *emul = EMUL_DT_GET(TAC5112_EMUL_NODE);
	const struct device *dev = fixture->dev;
	struct tac5112_pll_config pll = {
		.auto_config = false,
		.clk_src = TAC5112_PLL_CLK_SRC_PASI_BCLK,
		.pdiv = 1U,
		.jmul = 8U,
		.dmul = TEST_TAC5112_DMUL_BELOW_MAX,
		.ndiv = 1U,
		.mdiv = 1U,
	};
	uint8_t val;

	/* Start from 9983 (0x26FF) with the PLL running. */
	trim_setup_dmul(fixture->dev, TEST_TAC5112_DMUL_BELOW_MAX);
	zassert_ok(tac5112_reg_read(dev, TAC5112_REG_CLK_CFG2, &val));
	zassert_equal(val & TAC5112_PLL_DIS_BIT, 0U, "PLL should be enabled after a custom config");

	/* The MSB write lands, the LSB write fails: the multiplier is left at the
	 * invalid 0x27FF, so the PLL must not be left running on it.
	 */
	tac5112_emul_fail_writes(emul, TAC5112_REG_CLK_CFG17, true);
	zassert_equal(tac5112_pll_configure(dev, &pll), -EIO);
	tac5112_emul_clear_failures(emul);

	zassert_ok(tac5112_reg_read(dev, TAC5112_REG_CLK_CFG2, &val));
	zassert_equal(val & TAC5112_PLL_DIS_BIT, TAC5112_PLL_DIS_BIT,
		      "PLL must stay disabled after a failed divider write");
	zassert_equal(tac5112_pll_trim(dev, 0), -ENOTSUP, "failed config must not look active");

	/* A complete configuration enables the PLL again, with the new value. */
	zassert_ok(tac5112_pll_configure(dev, &pll));
	zassert_ok(tac5112_reg_read(dev, TAC5112_REG_CLK_CFG2, &val));
	zassert_equal(val & TAC5112_PLL_DIS_BIT, 0U, "PLL not re-enabled after success");
	zassert_equal(read_dmul(dev), TEST_TAC5112_DMUL_BELOW_MAX);
}

ZTEST_F(tac5112, test_auto_pll_stays_disabled_until_leaving_custom_mode_succeeds)
{
	const struct emul *emul = EMUL_DT_GET(TAC5112_EMUL_NODE);
	const struct device *dev = fixture->dev;
	struct tac5112_pll_config custom = {
		.auto_config = false,
		.clk_src = TAC5112_PLL_CLK_SRC_PASI_BCLK,
		.pdiv = 1U,
		.jmul = 8U,
		.dmul = TEST_TAC5112_DMUL_BELOW_MAX,
		.ndiv = 1U,
		.mdiv = 1U,
	};
	struct tac5112_pll_config auto_pll = {
		.auto_config = true,
		.fractional_allowed = true,
		.clk_src = TAC5112_PLL_CLK_SRC_PASI_BCLK,
	};
	uint8_t val;

	/* Leave the codec with the invalid 0x27FF multiplier and the PLL disabled
	 * (see test_custom_pll_is_disabled_while_dividers_are_written).
	 */
	trim_setup_dmul(fixture->dev, TEST_TAC5112_DMUL_BELOW_MAX);
	tac5112_emul_fail_writes(emul, TAC5112_REG_CLK_CFG17, true);
	zassert_equal(tac5112_pll_configure(dev, &custom), -EIO);
	tac5112_emul_clear_failures(emul);

	/* Switching to auto mode fails when CUSTOM_CLK_CFG cannot be cleared: the
	 * PLL must not have been re-enabled on the invalid multiplier.
	 */
	tac5112_emul_fail_writes(emul, TAC5112_REG_CLK_CFG0, true);
	zassert_equal(tac5112_pll_configure(dev, &auto_pll), -EIO);
	tac5112_emul_clear_failures(emul);

	zassert_ok(tac5112_reg_read(dev, TAC5112_REG_CLK_CFG2, &val));
	zassert_equal(val & TAC5112_PLL_DIS_BIT, TAC5112_PLL_DIS_BIT,
		      "PLL re-enabled although leaving custom mode failed");

	/* Once the mode change succeeds the PLL is enabled again. */
	zassert_ok(tac5112_pll_configure(dev, &auto_pll));
	zassert_ok(tac5112_reg_read(dev, TAC5112_REG_CLK_CFG2, &val));
	zassert_equal(val & TAC5112_PLL_DIS_BIT, 0U, "PLL not enabled after auto mode succeeded");
	zassert_ok(tac5112_reg_read(dev, TAC5112_REG_CLK_CFG0, &val));
	zassert_equal(val & TAC5112_CUSTOM_CLK_CFG_BIT, 0U);
}

ZTEST_F(tac5112, test_pll_auto_mode_rejects_internal_oscillator)
{
	struct tac5112_pll_config pll = {
		.auto_config = true,
		.clk_src = TAC5112_PLL_CLK_SRC_INTERNAL_OSC,
	};
	uint8_t before;
	uint8_t after;

	configure_dut(fixture->dev);
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG0, &before));

	zassert_equal(tac5112_pll_configure(fixture->dev, &pll), -EINVAL);

	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG0, &after));
	zassert_equal(before, after, "rejected config must not touch hardware");
}

ZTEST_F(tac5112, test_pll_rejects_null_pointers)
{
	struct tac5112_pll_config pll = {.auto_config = true};

	zassert_equal(tac5112_pll_configure(NULL, &pll), -EINVAL);
	zassert_equal(tac5112_pll_configure(fixture->dev, NULL), -EINVAL);
}

ZTEST(tac5112, test_dmul_trim)
{
	/* Zero offset leaves the baseline DMUL unchanged. */
	zassert_equal(tac5112_dmul_trim(8U, TEST_TAC5112_CUSTOM_PLL, 0), TEST_TAC5112_CUSTOM_PLL);

	/* +100 ppm at JMUL=8: dDMUL = 85000 * 100 / 1e6 = 8.5, rounds to 9. */
	zassert_equal(tac5112_dmul_trim(8U, TEST_TAC5112_CUSTOM_PLL, 100), 5009U);
	/* Symmetric in the negative direction. */
	zassert_equal(tac5112_dmul_trim(8U, TEST_TAC5112_CUSTOM_PLL, -100), 4991U);

	/* Corrections beyond the DMUL register span saturate, not wrap. */
	zassert_equal(tac5112_dmul_trim(8U, 9990U, 1000), TAC5112_PLL_DMUL_MAX);
	zassert_equal(tac5112_dmul_trim(8U, 5U, -1000), 0U);

	zassert_equal(tac5112_dmul_trim(8U, TEST_TAC5112_CUSTOM_PLL, 1), TEST_TAC5112_CUSTOM_PLL);
}

ZTEST_F(tac5112, test_trim_pll_runtime)
{
	struct tac5112_pll_config pll = {
		.auto_config = false,
		.clk_src = TAC5112_PLL_CLK_SRC_PASI_BCLK,
		.pdiv = 1U,
		.jmul = 384U, /* > 255, so CLK_CFG16 also carries the JMUL MSB */
		.dmul = TEST_TAC5112_CUSTOM_PLL,
		.ndiv = 1U,
		.mdiv = 1U,
	};
	struct tac5112_pll_config auto_pll = {
		.auto_config = true,
		.clk_src = TAC5112_PLL_CLK_SRC_PASI_BCLK,
	};
	uint8_t cfg16_before;
	uint8_t cfg16_after;
	uint8_t val;
	uint16_t expect;

	configure_dut(fixture->dev);

	/* NULL dev is rejected before the custom-mode check. */
	zassert_equal(tac5112_pll_trim(NULL, 0), -EINVAL);

	/* A custom PLL records the baseline and enables trimming. */
	zassert_ok(tac5112_pll_configure(fixture->dev, &pll));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG16, &cfg16_before));

	/* Trim up: the DMUL numerator becomes tac5112_dmul_trim(384, 5000, +100). */
	expect = tac5112_dmul_trim(384U, TEST_TAC5112_CUSTOM_PLL, 100);
	zassert_ok(tac5112_pll_trim(fixture->dev, 100));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG17, &val));
	zassert_equal(val, (uint8_t)(expect & 0xFFU));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG16, &cfg16_after));
	zassert_equal(cfg16_after & TAC5112_PLL_DMUL_MSB_MASK,
		      (expect >> 8) & TAC5112_PLL_DMUL_MSB_MASK);
	zassert_equal(cfg16_after & TAC5112_PLL_JMUL_MSB_BIT,
		      cfg16_before & TAC5112_PLL_JMUL_MSB_BIT,
		      "trim must not disturb the JMUL MSB bit");

	zassert_ok(tac5112_pll_trim(fixture->dev, 0));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG17, &val));
	zassert_equal(val, (uint8_t)(TEST_TAC5112_CUSTOM_PLL & 0xFFU));

	zassert_ok(tac5112_pll_configure(fixture->dev, &auto_pll));
	zassert_equal(tac5112_pll_trim(fixture->dev, 0), -ENOTSUP);
}

ZTEST_F(tac5112, test_clear_errors_and_register_callback)
{
	configure_dut(fixture->dev);

	zassert_ok(audio_codec_clear_errors(fixture->dev));

	/* NULL is a legal "unregister" callback value. */
	zassert_ok(audio_codec_register_error_callback(fixture->dev, NULL));
}

ZTEST_F(tac5112, test_configure_enables_fault_interrupts)
{
	uint8_t val;

	configure_dut(fixture->dev);

	/* INT_CFG programmed to active-low, assert-on-latched-event. */
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_INT_CFG, &val));
	zassert_equal(val, TAC5112_INT_CFG_FAULT_IRQ, "INT_CFG not set for fault IRQ");

	/* Output short-circuit and virtual-ground faults unmasked (bit clear). */
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_INT_MASK4, &val));
	zassert_equal(val & (TAC5112_INT_MASK4_OUT_SC_BIT | TAC5112_INT_MASK4_DRVR_VG_BIT), 0U,
		      "OUT SC / virtual-ground fault interrupts must be unmasked");

	/* Clock-error / PLL-lock (INT_MASK0) are intentionally left masked. */
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_INT_MASK0, &val));
	zassert_equal(val & TAC5112_INT_MASK0_CLK_ERR_BIT, TAC5112_INT_MASK0_CLK_ERR_BIT,
		      "clock-error interrupt should remain masked for now");
}

ZTEST_F(tac5112, test_reg_helpers_reject_null_pointers)
{
	uint8_t val;

	zassert_equal(tac5112_reg_write(NULL, TAC5112_REG_SW_RESET, 0U), -EINVAL);
	zassert_equal(tac5112_reg_read(NULL, TAC5112_REG_SW_RESET, &val), -EINVAL);
	zassert_equal(tac5112_reg_read(fixture->dev, TAC5112_REG_SW_RESET, NULL), -EINVAL);
}

ZTEST_F(tac5112, test_reg_update_preserves_untouched_bits)
{
	uint8_t before;
	uint8_t after;

	configure_dut(fixture->dev);

	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG2, &before));
	zassert_ok(tac5112_reg_update(fixture->dev, TAC5112_REG_CLK_CFG2,
				      TAC5112_AUTO_PLL_FR_ALLOW_BIT, 0U));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG2, &after));

	zassert_equal(after, (uint8_t)(before & (uint8_t)~TAC5112_AUTO_PLL_FR_ALLOW_BIT));
}

ZTEST_F(tac5112, test_registers_on_different_pages_are_independent)
{
	uint8_t page0_val;
	uint8_t page1_val;
	uint8_t page3_val;

	configure_dut(fixture->dev);

	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CH_EN, &page0_val));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_INT_MASK0, &page1_val));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG15, &page3_val));
	zassert_equal(page0_val, TEST_TAC5112_REG_CH_EN_RESET_VAL, "CH_EN reset default");
	zassert_equal(page1_val, TEST_TAC5112_REG_INT_MASK0_RESET_VAL, "INT_MASK0 reset default");
	zassert_equal(page3_val, TEST_TAC5112_REG_CLK_CFG15_RESET_VAL,
		      "CLK_CFG15 (PDIV) reset default");

	zassert_ok(
		tac5112_reg_write(fixture->dev, TAC5112_REG_CLK_CFG15, TEST_TAC5112_REG_CLK_CFG15));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CH_EN, &page0_val));
	zassert_equal(page0_val,
		      TAC5112_CH_EN_IN_CH1_BIT | TAC5112_CH_EN_IN_CH2_BIT |
			      TAC5112_CH_EN_OUT_CH1_BIT | TAC5112_CH_EN_OUT_CH2_BIT,
		      "page 0 register must be unaffected by a page 3 write");

	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG15, &page3_val));
	zassert_equal(page3_val, TEST_TAC5112_REG_CLK_CFG15);

	/* The same address on two pages must stay two registers. PASI_TX_CH1_CFG
	 * (page 0) and SASI_TX_CH1_CFG (page 3) are both at address 0x1E, so a write
	 * that went to the wrong page would show up as an overwrite of the other one.
	 * The accesses alternate between the pages to make the driver switch page
	 * every time.
	 */
	zassert_equal(TAC5112_REG_PASI_TX_CH1_CFG.addr, TAC5112_REG_SASI_TX_CH1_CFG.addr);
	zassert_not_equal(TAC5112_REG_PASI_TX_CH1_CFG.page, TAC5112_REG_SASI_TX_CH1_CFG.page);

	zassert_ok(tac5112_reg_write(fixture->dev, TAC5112_REG_PASI_TX_CH1_CFG, 0x11U));
	zassert_ok(tac5112_reg_write(fixture->dev, TAC5112_REG_SASI_TX_CH1_CFG, 0x22U));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_PASI_TX_CH1_CFG, &page0_val));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_SASI_TX_CH1_CFG, &page3_val));
	zassert_equal(page0_val, 0x11U, "page 0 register overwritten by the page 3 write");
	zassert_equal(page3_val, 0x22U, "page 3 register not written");

	zassert_ok(tac5112_reg_write(fixture->dev, TAC5112_REG_PASI_TX_CH1_CFG, 0x33U));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_SASI_TX_CH1_CFG, &page3_val));
	zassert_equal(page3_val, 0x22U, "page 3 register overwritten by a page 0 write");

	zassert_ok(tac5112_reg_write(fixture->dev, TAC5112_REG_SASI_TX_CH1_CFG, 0x44U));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_PASI_TX_CH1_CFG, &page0_val));
	zassert_equal(page0_val, 0x33U, "page 0 register overwritten by a page 3 write");
}

ZTEST_F(tac5112, test_reg_write_burst_writes_consecutive_registers)
{
	static const uint8_t vals[] = {0x11U, 0x22U, 0x33U};
	uint8_t before_first;
	uint8_t before_last;
	uint8_t val;

	configure_dut(fixture->dev);

	/* The registers on either side of the burst, CLK_CFG16 and CLK_CFG20. */
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG16, &before_first));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG20, &before_last));

	zassert_ok(tac5112_reg_write_burst(fixture->dev, TAC5112_REG_CLK_CFG17, vals,
					   ARRAY_SIZE(vals)));

	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG17, &val));
	zassert_equal(val, vals[0]);
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG18, &val));
	zassert_equal(val, vals[1]);
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG19, &val));
	zassert_equal(val, vals[2]);

	/* The neighbours of the burst are untouched. */
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG16, &val));
	zassert_equal(val, before_first, "register before the burst changed");
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG20, &val));
	zassert_equal(val, before_last, "register after the burst changed");
}

ZTEST_F(tac5112, test_reg_write_burst_rejects_bad_arguments)
{
	static const uint8_t vals[] = {0x11U, 0x22U};

	zassert_equal(tac5112_reg_write_burst(NULL, TAC5112_REG_CLK_CFG17, vals, ARRAY_SIZE(vals)),
		      -EINVAL);
	zassert_equal(tac5112_reg_write_burst(fixture->dev, TAC5112_REG_CLK_CFG17, NULL, 2U),
		      -EINVAL);
	zassert_equal(tac5112_reg_write_burst(fixture->dev, TAC5112_REG_CLK_CFG17, vals, 0U),
		      -EINVAL);
	zassert_equal(tac5112_reg_write_burst(fixture->dev, TAC5112_REG_CLK_CFG17, vals,
					      TAC5112_REG_ADDR_COUNT),
		      -EINVAL);
}

ZTEST_F(tac5112, test_emulator_rejects_a_transfer_past_the_end_of_the_page)
{
	static const struct i2c_dt_spec bus = I2C_DT_SPEC_GET(TAC5112_EMUL_NODE);
	uint8_t buf[4] = {0};

	configure_dut(fixture->dev);

	/* The I2C API is called directly, not tac5112_reg_write_burst(): that function
	 * rejects a burst past the end of the page itself (see
	 * test_reg_write_burst_rejects_bad_arguments), so it would never send one and this
	 * test could not reach the emulator's own check. This one checks that the emulator
	 * would catch a driver bug that sent such a transfer.
	 *
	 * 0x7E + 4 runs past register 0x7F. Without the guard it would wrap into PAGE_CFG.
	 */
	zassert_equal(i2c_burst_write_dt(&bus, 0x7EU, buf, sizeof(buf)), -EINVAL);
	zassert_equal(i2c_burst_read_dt(&bus, 0x7EU, buf, sizeof(buf)), -EINVAL);

	/* A transfer ending exactly on the last register is accepted. */
	zassert_ok(i2c_burst_read_dt(&bus, 0x7EU, buf, 2U));
}

ZTEST_F(tac5112, test_reg_write_burst_failure_leaves_earlier_registers_written)
{
	static const uint8_t vals[] = {0x44U, 0x55U, 0x66U};
	const struct emul *emul = EMUL_DT_GET(TAC5112_EMUL_NODE);
	uint8_t val;

	configure_dut(fixture->dev);
	tac5112_emul_fail_writes(emul, TAC5112_REG_CLK_CFG18, true);

	zassert_equal(tac5112_reg_write_burst(fixture->dev, TAC5112_REG_CLK_CFG17, vals,
					      ARRAY_SIZE(vals)),
		      -EIO);

	/* The codec applies each byte as it arrives: the first one landed. */
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG17, &val));
	zassert_equal(val, vals[0]);
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CLK_CFG19, &val));
	zassert_not_equal(val, vals[2]);

	tac5112_emul_clear_failures(emul);
}

struct volume_state {
	int16_t half_db;
	bool muted;
};

/* Check the cached volume of all four paths and channels, indexed [path][channel]: path 0 is
 * the output and 1 the input, channel 0 is left and 1 right.
 */
static void expect_volumes(const struct device *dev, struct volume_state expect[2][2])
{
	static const enum tac5112_path paths[2] = {TAC5112_PATH_OUTPUT, TAC5112_PATH_INPUT};
	static const audio_channel_t channels[2] = {AUDIO_CHANNEL_FRONT_LEFT,
						    AUDIO_CHANNEL_FRONT_RIGHT};

	for (int p = 0; p < 2; p++) {
		for (int c = 0; c < 2; c++) {
			int16_t half_db;
			bool muted;

			zassert_ok(
				tac5112_volume_get(dev, paths[p], channels[c], &half_db, &muted));
			zassert_equal(half_db, expect[p][c].half_db,
				      "%s %s: volume %d, expected %d",
				      (p == 0U) ? "output" : "input", (c == 0U) ? "left" : "right",
				      half_db, expect[p][c].half_db);
			zassert_equal(muted, expect[p][c].muted, "%s %s: wrong mute state",
				      (p == 0U) ? "output" : "input", (c == 0U) ? "left" : "right");
		}
	}
}

ZTEST_F(tac5112, test_volume_get_reports_the_applied_state)
{
	const struct device *dev = fixture->dev;
	audio_property_value_t val;
	/* [path][channel]: output left/right, then input left/right. */
	struct volume_state expect[2][2] = {{{0, false}, {0, false}}, {{0, false}, {0, false}}};

	configure_dut(dev);

	/* Reset state: 0 dB and unmuted on every path and channel. */
	expect_volumes(dev, expect);

	/* Output left volume: nothing else moves. */
	val.vol = TEST_TAC5112_DVOL_DB;
	zassert_ok(audio_codec_set_property(dev, AUDIO_PROPERTY_OUTPUT_VOLUME,
					    AUDIO_CHANNEL_FRONT_LEFT, val));
	expect[0][0].half_db = TEST_TAC5112_DVOL_DB;
	expect_volumes(dev, expect);

	/* Muting keeps the volume (the codec register would hold the mute code). */
	val.mute = true;
	zassert_ok(audio_codec_set_property(dev, AUDIO_PROPERTY_OUTPUT_MUTE,
					    AUDIO_CHANNEL_FRONT_LEFT, val));
	expect[0][0].muted = true;
	expect_volumes(dev, expect);

	/* Input right volume: the muted output and the other three are unchanged. */
	val.vol = TEST_TAC5112_DVOL_DB;
	zassert_ok(audio_codec_set_property(dev, AUDIO_PROPERTY_INPUT_VOLUME,
					    AUDIO_CHANNEL_FRONT_RIGHT, val));
	expect[1][1].half_db = TEST_TAC5112_DVOL_DB;
	expect_volumes(dev, expect);
}

ZTEST_F(tac5112, test_volume_get_rejects_bad_arguments)
{
	const struct device *dev = fixture->dev;
	int16_t half_db;

	configure_dut(dev);

	zassert_equal(tac5112_volume_get(NULL, TAC5112_PATH_OUTPUT, AUDIO_CHANNEL_FRONT_LEFT,
					 &half_db, NULL),
		      -EINVAL);
	zassert_equal(
		tac5112_volume_get(dev, TAC5112_PATH_OUTPUT, AUDIO_CHANNEL_FRONT_LEFT, NULL, NULL),
		-EINVAL);
	zassert_equal(tac5112_volume_get(dev, (enum tac5112_path)99, AUDIO_CHANNEL_FRONT_LEFT,
					 &half_db, NULL),
		      -EINVAL);
	zassert_equal(
		tac5112_volume_get(dev, TAC5112_PATH_OUTPUT, AUDIO_CHANNEL_ALL, &half_db, NULL),
		-ENOTSUP);
	zassert_equal(
		tac5112_volume_get(dev, TAC5112_PATH_OUTPUT, AUDIO_CHANNEL_LFE, &half_db, NULL),
		-ENOTSUP);
}

ZTEST(tac5112, test_dvol_conversion_dac_range)
{
	uint8_t dvol;

	zassert_ok(
		tac5112_dvol_from_half_db(TAC5112_PATH_OUTPUT, TAC5112_DAC_VOL_HALF_DB_MIN, &dvol));
	zassert_equal(dvol, TAC5112_DAC_DVOL_MIN);

	zassert_ok(tac5112_dvol_from_half_db(TAC5112_PATH_OUTPUT, 0, &dvol));
	zassert_equal(dvol, TAC5112_DAC_DVOL_0DB);

	zassert_ok(
		tac5112_dvol_from_half_db(TAC5112_PATH_OUTPUT, TAC5112_DAC_VOL_HALF_DB_MAX, &dvol));
	zassert_equal(dvol, TAC5112_DAC_DVOL_MAX);

	zassert_equal(tac5112_dvol_from_half_db(TAC5112_PATH_OUTPUT,
						TAC5112_DAC_VOL_HALF_DB_MIN - 1, &dvol),
		      -EINVAL);
	zassert_equal(tac5112_dvol_from_half_db(TAC5112_PATH_OUTPUT,
						TAC5112_DAC_VOL_HALF_DB_MAX + 1, &dvol),
		      -EINVAL);
}

ZTEST(tac5112, test_dvol_conversion_adc_range)
{
	uint8_t dvol;

	zassert_ok(
		tac5112_dvol_from_half_db(TAC5112_PATH_INPUT, TAC5112_ADC_VOL_HALF_DB_MIN, &dvol));
	zassert_equal(dvol, TAC5112_ADC_DVOL_MIN);

	zassert_ok(
		tac5112_dvol_from_half_db(TAC5112_PATH_INPUT, TAC5112_ADC_VOL_HALF_DB_MAX, &dvol));
	zassert_equal(dvol, TAC5112_ADC_DVOL_MAX);

	zassert_equal(tac5112_dvol_from_half_db(TAC5112_PATH_INPUT, TAC5112_ADC_VOL_HALF_DB_MAX + 1,
						&dvol),
		      -EINVAL);
}

ZTEST(tac5112, test_dvol_conversion_rejects_null_output)
{
	zassert_equal(tac5112_dvol_from_half_db(TAC5112_PATH_OUTPUT, 0, NULL), -EINVAL);
}

ZTEST(tac5112, test_dvol_conversion_does_not_truncate_before_bounds_check)
{
	uint8_t dvol = TEST_TAC5112_DVOL;

	zassert_equal(tac5112_dvol_from_half_db(TAC5112_PATH_OUTPUT,
						TEST_TAC5112_DVOL_CEILING_ABOVE, &dvol),
		      -EINVAL);
	zassert_equal(dvol, TEST_TAC5112_DVOL,
		      "rejected conversion must not touch "
		      "the output parameter");
}

ZTEST(tac5112, test_ch_en_from_masks)
{
	/* Stereo record + playback (the default) maps to CH1/CH2 in each nibble. */
	zassert_equal(tac5112_ch_en_from_masks(0x3U, 0x3U),
		      TAC5112_CH_EN_IN_CH1_BIT | TAC5112_CH_EN_IN_CH2_BIT |
			      TAC5112_CH_EN_OUT_CH1_BIT | TAC5112_CH_EN_OUT_CH2_BIT);

	/* Individual channels map to their documented bit positions. */
	zassert_equal(tac5112_ch_en_from_masks(0x1U, 0x0U), TAC5112_CH_EN_IN_CH1_BIT);
	zassert_equal(tac5112_ch_en_from_masks(0x2U, 0x0U), TAC5112_CH_EN_IN_CH2_BIT);
	zassert_equal(tac5112_ch_en_from_masks(0x0U, 0x1U), TAC5112_CH_EN_OUT_CH1_BIT);
	zassert_equal(tac5112_ch_en_from_masks(0x0U, 0x2U), TAC5112_CH_EN_OUT_CH2_BIT);

	/* Driver only supports two channels: higher mask bits are ignored. */
	zassert_equal(tac5112_ch_en_from_masks(0xCU, 0xCU), 0x00U);
	zassert_equal(tac5112_ch_en_from_masks(0x0U, 0x0U), 0x00U);
}

/* The second codec in the overlay has micbias-enable and no interrupt-gpios. */
static const struct device *second_dev(void)
{
	const struct device *dev = DEVICE_DT_GET(DT_ALIAS(tac5112_1));

	zassert_true(device_is_ready(dev), "second TAC5112 emulated device is not ready");

	return dev;
}

ZTEST_F(tac5112, test_micbias_enable_powers_the_bias_with_the_adc)
{
	const struct device *dev = second_dev();
	const uint8_t both = TAC5112_PWR_CFG_ADC_PDZ_BIT | TAC5112_PWR_CFG_MICBIAS_PDZ_BIT;
	uint8_t val;

	configure_dut(dev);

	/* This codec has micbias-enable. Its inputs are enabled by configure(), so the
	 * ADC and MICBIAS are powered. Without the property only the ADC would be (see
	 * test_set_channels_runtime, which uses the first codec).
	 */
	zassert_ok(tac5112_reg_read(dev, TAC5112_REG_PWR_CFG, &val));
	zassert_equal(val & both, both);

	/* Playback only (no inputs, both outputs): neither the ADC nor MICBIAS is powered.
	 * Enabling outputs never powers the bias.
	 */
	zassert_ok(tac5112_channels_set(dev, 0x0U, 0x3U));
	zassert_ok(tac5112_reg_read(dev, TAC5112_REG_PWR_CFG, &val));
	zassert_equal(val & both, 0U);

	/* Record only (both inputs, no outputs): the ADC and, because of micbias-enable,
	 * MICBIAS are powered again.
	 */
	zassert_ok(tac5112_channels_set(dev, 0x3U, 0x0U));
	zassert_ok(tac5112_reg_read(dev, TAC5112_REG_PWR_CFG, &val));
	zassert_equal(val & both, both);
}

ZTEST_F(tac5112, test_error_callback_needs_interrupt_gpios)
{
	const struct device *dev = second_dev();

	/* No interrupt line: a callback could never be called, so it is refused. */
	zassert_equal(audio_codec_register_error_callback(dev, fault_cb), -ENOTSUP);

	/* Unregistering is always allowed. */
	zassert_ok(audio_codec_register_error_callback(dev, NULL));
}

ZTEST_F(tac5112, test_set_channels_runtime)
{
	struct audio_codec_cfg cfg = valid_codec_cfg();
	uint8_t val;

	zassert_ok(audio_codec_configure(fixture->dev, &cfg));

	/* Re-select both record channels and no playback channels. */
	zassert_ok(tac5112_channels_set(fixture->dev, 0x3U, 0x0U));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CH_EN, &val));
	zassert_equal(val, TAC5112_CH_EN_IN_CH1_BIT | TAC5112_CH_EN_IN_CH2_BIT);
	/* Inputs enabled -> ADC powered, MICBIAS off (no micbias-enable). */
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_PWR_CFG, &val));
	zassert_equal(val & (TAC5112_PWR_CFG_ADC_PDZ_BIT | TAC5112_PWR_CFG_MICBIAS_PDZ_BIT),
		      TAC5112_PWR_CFG_ADC_PDZ_BIT);

	/* Switch to playback-only: outputs enabled, record path powered down. */
	zassert_ok(tac5112_channels_set(fixture->dev, 0x0U, 0x3U));
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CH_EN, &val));
	zassert_equal(val, TAC5112_CH_EN_OUT_CH1_BIT | TAC5112_CH_EN_OUT_CH2_BIT);
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_PWR_CFG, &val));
	zassert_equal(val & (TAC5112_PWR_CFG_ADC_PDZ_BIT | TAC5112_PWR_CFG_MICBIAS_PDZ_BIT), 0U);

	/* Out-of-range masks are rejected without changing CH_EN. */
	zassert_equal(tac5112_channels_set(fixture->dev, 0x4U, 0x0U), -EINVAL);
	zassert_equal(tac5112_channels_set(fixture->dev, 0x0U, 0x8U), -EINVAL);
	zassert_equal(tac5112_channels_set(fixture->dev, 0x10U, 0x0U), -EINVAL);
	zassert_equal(tac5112_channels_set(fixture->dev, 0x0U, 0xFFU), -EINVAL);
	zassert_equal(tac5112_channels_set(NULL, 0x1U, 0x1U), -EINVAL);
	zassert_ok(tac5112_reg_read(fixture->dev, TAC5112_REG_CH_EN, &val));
	zassert_equal(val, TAC5112_CH_EN_OUT_CH1_BIT | TAC5112_CH_EN_OUT_CH2_BIT,
		      "rejected set_channels must not change CH_EN");
}

/* --- Asynchronous fault path (IRQ -> work -> error callback) ------------ */

static const struct emul *fault_emul(void)
{
	return EMUL_DT_GET(TAC5112_EMUL_NODE);
}

/* Logical state of the IRQ line as gpio_pin_get_dt() reports it. The line is active low, so
 * "asserted" is the physical low level.
 */
#define TEST_TAC5112_IRQ_RELEASED (0)
#define TEST_TAC5112_IRQ_ASSERTED (1)

static int fault_irq_asserted(void)
{
	static const struct gpio_dt_spec irq = GPIO_DT_SPEC_GET(TAC5112_EMUL_NODE, interrupt_gpios);

	return gpio_pin_get_dt(&irq);
}

/* Mask the output fault interrupts (they are unmasked out of reset). */
static void fault_irqs_mask(const struct device *dev)
{
	zassert_ok(tac5112_reg_write(dev, TAC5112_REG_INT_MASK4, 0xFFU));
}

static void fault_arm(const struct device *dev)
{
	configure_dut(dev);
	zassert_ok(audio_codec_register_error_callback(dev, fault_cb));
	zassert_equal(fault_irq_asserted(), TEST_TAC5112_IRQ_RELEASED,
		      "IRQ line asserted with no fault pending");
}

static void expect_single_callback(const struct device *dev, uint32_t errors)
{
	fault_work_drain(dev);

	zassert_equal(fault_log.count, 1U, "expected 1 callback, got %u", fault_log.count);
	zassert_equal(fault_log.last_errors, errors, "errors 0x%x, expected 0x%x",
		      fault_log.last_errors, errors);
	zassert_equal(fault_log.last_dev, dev, "callback got the wrong device");
}

static void fault_inject_and_expect(const struct device *dev, struct tac5112_reg reg, uint8_t bits,
				    uint32_t errors)
{
	memset(&fault_log, 0, sizeof(fault_log));
	fault_arm(dev);

	zassert_ok(tac5112_emul_inject_latch(fault_emul(), reg, bits));
	expect_single_callback(dev, errors);

	zassert_ok(tac5112_reg_write(dev, TAC5112_REG_SW_RESET, 1U));
}

ZTEST_F(tac5112, test_fault_overcurrent_maps_to_callback)
{
	static const struct tac5112_reg regs[] = {TAC5112_REG_OUT_CH1_LTCH,
						  TAC5112_REG_OUT_CH2_LTCH};
	static const uint8_t bits[] = {TAC5112_OUT_CH_SC_OUTP_BIT, TAC5112_OUT_CH_SC_OUTM_BIT};

	for (int r = 0; r < ARRAY_SIZE(regs); r++) {
		for (int b = 0; b < ARRAY_SIZE(bits); b++) {
			fault_inject_and_expect(fixture->dev, regs[r], bits[b],
						AUDIO_CODEC_ERROR_OVERCURRENT);
		}
	}
}

ZTEST_F(tac5112, test_fault_virtual_ground_maps_to_dc)
{
	static const struct tac5112_reg regs[] = {TAC5112_REG_OUT_CH1_LTCH,
						  TAC5112_REG_OUT_CH2_LTCH};
	static const uint8_t bits[] = {TAC5112_OUT_CH_VG_FAULT_P_BIT,
				       TAC5112_OUT_CH_VG_FAULT_M_BIT};

	for (int r = 0; r < ARRAY_SIZE(regs); r++) {
		for (int b = 0; b < ARRAY_SIZE(bits); b++) {
			fault_inject_and_expect(fixture->dev, regs[r], bits[b],
						AUDIO_CODEC_ERROR_DC);
		}
	}
}

ZTEST_F(tac5112, test_fault_combined_errors_reported_in_one_callback)
{
	fault_arm(fixture->dev);

	k_sched_lock();
	zassert_ok(tac5112_emul_inject_latch(fault_emul(), TAC5112_REG_OUT_CH1_LTCH,
					     TAC5112_OUT_CH_SC_OUTP_BIT));
	zassert_ok(tac5112_emul_inject_latch(fault_emul(), TAC5112_REG_OUT_CH2_LTCH,
					     TAC5112_OUT_CH_VG_FAULT_M_BIT));
	k_sched_unlock();

	expect_single_callback(fixture->dev, AUDIO_CODEC_ERROR_OVERCURRENT | AUDIO_CODEC_ERROR_DC);
}

ZTEST_F(tac5112, test_fault_latches_clear_on_read)
{
	const struct tac5112_reg reg = TAC5112_REG_OUT_CH1_LTCH;
	const uint8_t bits = TAC5112_OUT_CH_SC_OUTP_BIT | TAC5112_OUT_CH_VG_FAULT_P_BIT;
	uint8_t val;

	fault_irqs_mask(fixture->dev);
	zassert_ok(tac5112_emul_inject_latch(fault_emul(), reg, bits));

	zassert_ok(tac5112_reg_read(fixture->dev, reg, &val));
	zassert_equal(val, bits, "latch bits not visible on first read, got 0x%02x", val);

	zassert_ok(tac5112_reg_read(fixture->dev, reg, &val));
	zassert_equal(val, 0U, "latch must clear on read, got 0x%02x", val);
}

ZTEST_F(tac5112, test_clear_errors_clears_all_latches)
{
	/* Interrupts masked, so the latches are populated but no IRQ consumes them. */
	fault_irqs_mask(fixture->dev);
	zassert_ok(tac5112_emul_inject_latch(fault_emul(), TAC5112_REG_INT_LTCH0, 0x81U));
	zassert_ok(tac5112_emul_inject_latch(fault_emul(), TAC5112_REG_OUT_CH1_LTCH,
					     TAC5112_OUT_CH_SC_OUTM_BIT));
	zassert_ok(tac5112_emul_inject_latch(fault_emul(), TAC5112_REG_OUT_CH2_LTCH,
					     TAC5112_OUT_CH_VG_FAULT_P_BIT));

	zassert_not_equal(tac5112_emul_latch_peek(fault_emul(), TAC5112_REG_INT_LTCH0), 0U);
	zassert_not_equal(tac5112_emul_latch_peek(fault_emul(), TAC5112_REG_OUT_CH1_LTCH), 0U);
	zassert_not_equal(tac5112_emul_latch_peek(fault_emul(), TAC5112_REG_OUT_CH2_LTCH), 0U);

	zassert_ok(audio_codec_clear_errors(fixture->dev));

	zassert_equal(tac5112_emul_latch_peek(fault_emul(), TAC5112_REG_INT_LTCH0), 0U);
	zassert_equal(tac5112_emul_latch_peek(fault_emul(), TAC5112_REG_OUT_CH1_LTCH), 0U);
	zassert_equal(tac5112_emul_latch_peek(fault_emul(), TAC5112_REG_OUT_CH2_LTCH), 0U);
}

ZTEST_F(tac5112, test_clear_errors_releases_irq_line)
{
	fault_arm(fixture->dev);

	/* Hold the scheduler so the work item cannot consume the latch first. */
	k_sched_lock();
	zassert_ok(tac5112_emul_inject_latch(fault_emul(), TAC5112_REG_OUT_CH1_LTCH,
					     TAC5112_OUT_CH_SC_OUTP_BIT));
	zassert_equal(fault_irq_asserted(), TEST_TAC5112_IRQ_ASSERTED,
		      "unmasked latched fault must assert the IRQ");

	zassert_ok(audio_codec_clear_errors(fixture->dev));
	zassert_equal(fault_irq_asserted(), TEST_TAC5112_IRQ_RELEASED,
		      "clear_errors() must release the IRQ line");
	k_sched_unlock();

	/* The queued work item finds nothing left to report. */
	fault_work_drain(fixture->dev);
	zassert_equal(fault_log.count, 0U, "callback fired for an already-cleared fault");
}

ZTEST_F(tac5112, test_fault_irq_releases_after_handling_and_rearms)
{
	fault_arm(fixture->dev);

	zassert_ok(tac5112_emul_inject_latch(fault_emul(), TAC5112_REG_OUT_CH1_LTCH,
					     TAC5112_OUT_CH_SC_OUTP_BIT));
	expect_single_callback(fixture->dev, AUDIO_CODEC_ERROR_OVERCURRENT);

	/* The handler's read cleared the latch, which de-asserts the line... */
	zassert_equal(tac5112_emul_latch_peek(fault_emul(), TAC5112_REG_OUT_CH1_LTCH), 0U);
	zassert_equal(fault_irq_asserted(), TEST_TAC5112_IRQ_RELEASED,
		      "IRQ still asserted after latch was read");

	/* ...so a new fault produces a fresh edge and a second callback. */
	zassert_ok(tac5112_emul_inject_latch(fault_emul(), TAC5112_REG_OUT_CH2_LTCH,
					     TAC5112_OUT_CH_VG_FAULT_M_BIT));
	fault_work_drain(fixture->dev);

	zassert_equal(fault_log.count, 2U, "second fault did not re-trigger the callback");
	zassert_equal(fault_log.last_errors, AUDIO_CODEC_ERROR_DC);
}

ZTEST_F(tac5112, test_fault_masked_sources_do_not_interrupt)
{
	/* Registered, but the fault interrupts are masked. */
	fault_irqs_mask(fixture->dev);
	zassert_ok(audio_codec_register_error_callback(fixture->dev, fault_cb));

	zassert_ok(tac5112_emul_inject_latch(fault_emul(), TAC5112_REG_OUT_CH1_LTCH,
					     TAC5112_OUT_CH_SC_OUTP_BIT));
	fault_work_drain(fixture->dev);

	zassert_equal(fault_log.count, 0U, "masked fault raised a callback");
	zassert_equal(fault_irq_asserted(), TEST_TAC5112_IRQ_RELEASED,
		      "masked fault asserted the IRQ line");
}

ZTEST_F(tac5112, test_fault_without_callback_is_consumed_silently)
{
	configure_dut(fixture->dev);
	zassert_ok(audio_codec_register_error_callback(fixture->dev, NULL));

	zassert_ok(tac5112_emul_inject_latch(fault_emul(), TAC5112_REG_OUT_CH1_LTCH,
					     TAC5112_OUT_CH_SC_OUTP_BIT));
	fault_work_drain(fixture->dev);

	zassert_equal(fault_log.count, 0U);
	zassert_equal(tac5112_emul_latch_peek(fault_emul(), TAC5112_REG_OUT_CH1_LTCH), 0U,
		      "handler must still read (clear) the latch with no callback registered");
	zassert_equal(fault_irq_asserted(), TEST_TAC5112_IRQ_RELEASED);
}

ZTEST_F(tac5112, test_fault_read_error_is_retried_without_losing_bits)
{
	fault_arm(fixture->dev);

	tac5112_emul_fail_reads(fault_emul(), TAC5112_REG_OUT_CH2_LTCH, 1U);
	zassert_ok(tac5112_emul_inject_latch(fault_emul(), TAC5112_REG_OUT_CH1_LTCH,
					     TAC5112_OUT_CH_SC_OUTP_BIT));

	expect_single_callback(fixture->dev, AUDIO_CODEC_ERROR_OVERCURRENT);
}

ZTEST_F(tac5112, test_fault_read_error_reports_partial_result_after_fast_retries)
{
	fault_arm(fixture->dev);

	tac5112_emul_fail_reads(fault_emul(), TAC5112_REG_OUT_CH2_LTCH, 0xFFU);
	zassert_ok(tac5112_emul_inject_latch(fault_emul(), TAC5112_REG_OUT_CH1_LTCH,
					     TAC5112_OUT_CH_VG_FAULT_P_BIT));

	/* The bits that could be read are reported once the fast retries run out. */
	for (int i = 0; (i < 10) && (fault_log.count == 0U); i++) {
		fault_work_drain(fixture->dev);
	}

	zassert_equal(fault_log.count, 1U, "expected the partial result to be reported");
	zassert_equal(fault_log.last_errors, AUDIO_CODEC_ERROR_DC);
}

ZTEST_F(tac5112, test_fault_unreadable_latch_is_recovered_by_slow_polling)
{
	fault_arm(fixture->dev);

	tac5112_emul_fail_reads(fault_emul(), TAC5112_REG_OUT_CH2_LTCH,
				1U + TAC5112_FAULT_RETRY_MAX);
	zassert_ok(tac5112_emul_inject_latch(fault_emul(), TAC5112_REG_OUT_CH2_LTCH,
					     TAC5112_OUT_CH_SC_OUTM_BIT));

	for (int i = 0; (i < 10) && (fault_log.count == 0U); i++) {
		fault_work_drain(fixture->dev);
	}

	zassert_equal(fault_log.count, 1U, "fault was lost after the fast retries");
	zassert_equal(fault_log.last_errors, AUDIO_CODEC_ERROR_OVERCURRENT);
	zassert_equal(tac5112_emul_latch_peek(fault_emul(), TAC5112_REG_OUT_CH2_LTCH), 0U);
	zassert_equal(fault_irq_asserted(), TEST_TAC5112_IRQ_RELEASED,
		      "IRQ must be released once the latch is read");
}

static void park_retry_after_first_attempt(struct tac5112_data *data)
{
	bool seen = false;

	for (int i = 0; (i < 1000) && !seen; i++) {
		zassert_ok(k_mutex_lock(&data->lock, K_FOREVER));
		seen = (data->fault_retries != 0U);
		if (!seen) {
			k_mutex_unlock(&data->lock);
			k_sleep(K_USEC(100));
		}
	}

	zassert_true(seen, "first worker attempt did not complete");
	zassert_equal(data->fault_retries, 1U);
	zassert_equal(data->fault_pending, AUDIO_CODEC_ERROR_OVERCURRENT,
		      "precondition: partial fault not collected");
}

ZTEST_F(tac5112, test_clear_errors_discards_partially_collected_fault)
{
	struct tac5112_data *data = fixture->dev->data;

	fault_arm(fixture->dev);

	/* CH1 is consumed, CH2's read fails once, so a retry is queued. */
	data->fault_retry_ms = TEST_TAC5112_PARKED_RETRY_MS;
	tac5112_emul_fail_reads(fault_emul(), TAC5112_REG_OUT_CH2_LTCH, 1U);
	zassert_ok(tac5112_emul_inject_latch(fault_emul(), TAC5112_REG_OUT_CH1_LTCH,
					     TAC5112_OUT_CH_SC_OUTP_BIT));
	park_retry_after_first_attempt(data);

	zassert_ok(audio_codec_clear_errors(fixture->dev));
	zassert_equal(data->fault_pending, 0U);
	k_mutex_unlock(&data->lock);

	fault_work_drain(fixture->dev);
	zassert_equal(fault_log.count, 0U, "stale fault reported after clear_errors()");
}

ZTEST_F(tac5112, test_configure_discards_partially_collected_fault)
{
	struct tac5112_data *data = fixture->dev->data;

	fault_arm(fixture->dev);

	data->fault_retry_ms = TEST_TAC5112_PARKED_RETRY_MS;
	tac5112_emul_fail_reads(fault_emul(), TAC5112_REG_OUT_CH2_LTCH, 1U);
	zassert_ok(tac5112_emul_inject_latch(fault_emul(), TAC5112_REG_OUT_CH1_LTCH,
					     TAC5112_OUT_CH_SC_OUTP_BIT));
	park_retry_after_first_attempt(data);

	configure_dut(fixture->dev);
	zassert_equal(data->fault_pending, 0U);
	zassert_equal(data->fault_retries, 0U);
	k_mutex_unlock(&data->lock);

	fault_work_drain(fixture->dev);
	zassert_equal(fault_log.count, 0U, "stale fault reported after configure()");
}

ZTEST_F(tac5112, test_failed_second_register_write_is_repaired_by_the_next_update)
{
	const struct emul *emul = EMUL_DT_GET(TAC5112_EMUL_NODE);
	const struct device *dev = fixture->dev;
	audio_property_value_t val;
	uint8_t reg;

	configure_dut(dev);

	val.mute = true;
	zassert_ok(audio_codec_set_property(dev, AUDIO_PROPERTY_OUTPUT_MUTE,
					    AUDIO_CHANNEL_FRONT_RIGHT, val));

	/* Unmute: A is written, then B fails. A is not written back. */
	tac5112_emul_fail_writes(emul, TAC5112_REG_DAC_CH2B_CFG0, true);
	val.mute = false;
	zassert_equal(audio_codec_set_property(dev, AUDIO_PROPERTY_OUTPUT_MUTE,
					       AUDIO_CHANNEL_FRONT_RIGHT, val),
		      -EIO);
	tac5112_emul_clear_failures(emul);

	zassert_ok(tac5112_reg_read(dev, TAC5112_REG_DAC_CH2A_CFG0, &reg));
	zassert_not_equal(reg, TAC5112_DVOL_MUTE, "precondition: A was left unmuted");

	/* The cache still says muted, because the failed unmute did not update it.
	 * Setting the volume writes A and B from the cache, so it puts both registers
	 * back into the muted state and stores the new volume for the next unmute.
	 */
	val.vol = TEST_TAC5112_DVOL_DB;
	zassert_ok(audio_codec_set_property(dev, AUDIO_PROPERTY_OUTPUT_VOLUME,
					    AUDIO_CHANNEL_FRONT_RIGHT, val));
	zassert_ok(tac5112_reg_read(dev, TAC5112_REG_DAC_CH2A_CFG0, &reg));
	zassert_equal(reg, TAC5112_DVOL_MUTE, "A not resynchronised to muted");
	zassert_ok(tac5112_reg_read(dev, TAC5112_REG_DAC_CH2B_CFG0, &reg));
	zassert_equal(reg, TAC5112_DVOL_MUTE, "B not resynchronised to muted");
	expect_untouched_volumes(dev, TEST_TAC5112_DAC_RIGHT);

	/* Unmute restores the volume requested while muted, on both registers. */
	val.mute = false;
	zassert_ok(audio_codec_set_property(dev, AUDIO_PROPERTY_OUTPUT_MUTE,
					    AUDIO_CHANNEL_FRONT_RIGHT, val));
	zassert_ok(tac5112_reg_read(dev, TAC5112_REG_DAC_CH2A_CFG0, &reg));
	zassert_equal(reg, TAC5112_DAC_DVOL_0DB + TEST_TAC5112_DVOL_DB);
	zassert_ok(tac5112_reg_read(dev, TAC5112_REG_DAC_CH2B_CFG0, &reg));
	zassert_equal(reg, TAC5112_DAC_DVOL_0DB + TEST_TAC5112_DVOL_DB);
	expect_untouched_volumes(dev, TEST_TAC5112_DAC_RIGHT);
}
