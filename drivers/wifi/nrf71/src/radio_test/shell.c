/*
 * Copyright (c) 2022 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/* @file
 * @brief nRF71 Wi-Fi radio test shell module
 */

#include <zephyr/kernel.h>
#include <stdio.h>
#include <stdlib.h>
#include <zephyr/shell/shell.h>
#include <zephyr/init.h>
#include <ctype.h>
#include <radio_test/core.h>
#include <radio_test/fmac_api.h>
#include <radio_test/fmac_structs.h>
#include <common/rf_params.h>
#include <common/status.h>
#include <vtf_monitoring/vtf_monitoring.h>

#define RX_CAP_BYTES_PER_SAMPLE 3
#define SAMPLES_PER_LINE 16
#define BYTES_PER_SAMPLE RX_CAP_BYTES_PER_SAMPLE
#define BYTES_PER_LINE (SAMPLES_PER_LINE * BYTES_PER_SAMPLE)

struct rx_cap_iq_sample {
	uint8_t bytes[RX_CAP_BYTES_PER_SAMPLE];
} __packed;

enum nrf_wifi_frequency_bands {
	NRF_WIFI_FREQ_BAND_2_4_GHZ = 0,
	NRF_WIFI_FREQ_BAND_5_GHZ,
	NRF_WIFI_FREQ_BAND_6_GHZ,
};

struct nrf_wifi_rt_drv_ctx *ctx = &rt_drv_priv.drv_ctx;

#define NRF_WIFI_RADIO_TEST_INIT_TIMEOUT_MS 5000

static bool check_test_in_prog(const struct shell *shell)
{
	if (ctx->conf_params.rx) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Disable RX\n");
		return false;
	}

	if (ctx->conf_params.tx) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Disable TX\n");
		return false;
	}

	if (ctx->rf_test_run) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Disable RF Test (%d)\n",
			      ctx->rf_test);
		return false;
	}
	return true;
}


static bool check_valid_data_rate(const struct shell *shell,
				  unsigned char tput_mode,
				  unsigned int nss,
				  int dr)
{
	bool is_mcs = dr & 0x80;
	bool ret = false;

	if (dr == -1)
		return true;

	if (is_mcs) {
		dr = dr & 0x7F;

		if (tput_mode & RPU_TPUT_MODE_HT) {
			if (nss == 2) {
				if ((dr >= 8) && (dr <= 15)) {
					ret = true;
				} else {
					shell_fprintf(shell,
						      SHELL_ERROR,
						      "Invalid MIMO HT MCS: %d\n",
						       dr);
				}
			}

			if (nss == 1) {
				if ((dr >= 0) && (dr <= 7)) {
					ret = true;
				} else {
					shell_fprintf(shell,
						      SHELL_ERROR,
						      "Invalid SISO HT MCS: %d\n",
						      dr);
				}
			}

		} else if (tput_mode == RPU_TPUT_MODE_VHT) {
			if ((dr >= 0 && dr <= 9)) {
				ret = true;
			} else {
				shell_fprintf(shell,
					      SHELL_ERROR,
					      "Invalid VHT MCS value: %d\n",
					      dr);
			}
		} else if (tput_mode == RPU_TPUT_MODE_HE_SU) {
			if ((dr >= 0 && dr <= 7)) {
				ret = true;
			} else {
				shell_fprintf(shell,
					      SHELL_ERROR,
					      "Invalid HE_SU MCS value: %d\n",
					      dr);
			}
		} else if (tput_mode == RPU_TPUT_MODE_HE_ER_SU) {
			if ((dr >= 0 && dr <= 2)) {
				ret = true;
			} else {
				shell_fprintf(shell,
					      SHELL_ERROR,
					      "Invalid HE_ER_SU MCS value: %d\n",
					      dr);
			}
		} else {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "%s: Invalid throughput mode: %d\n", __func__,
				      dr);
		}
	} else {
		if (tput_mode != RPU_TPUT_MODE_LEGACY) {
			ret = false;

			shell_fprintf(shell,
				      SHELL_ERROR,
				      "Invalid rate_flags for legacy: %d\n",
				      dr);
		}

		if ((dr == 1) ||
		    (dr == 2) ||
		    (dr == 55) ||
		    (dr == 11) ||
		    (dr == 6) ||
		    (dr == 9) ||
		    (dr == 12) ||
		    (dr == 18) ||
		    (dr == 24) ||
		    (dr == 36) ||
		    (dr == 48) ||
		    (dr == 54) ||
		    (dr == -1)) {
			ret = true;
		} else {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "Invalid Legacy Rate value: %d\n",
				      dr);
		}
	}

	return ret;
}


static bool check_valid_chan_2g(unsigned char chan_num)
{
	if ((chan_num >= 1) && (chan_num <= 14)) {
		return true;
	}

	return false;
}


static bool check_valid_chan_5g(unsigned char chan_num)
{
	if ((chan_num == 32) ||
	    (chan_num == 36) ||
	    (chan_num == 40) ||
	    (chan_num == 44) ||
	    (chan_num == 48) ||
	    (chan_num == 52) ||
	    (chan_num == 56) ||
	    (chan_num == 60) ||
	    (chan_num == 64) ||
	    (chan_num == 68) ||
	    (chan_num == 96) ||
	    (chan_num == 100) ||
	    (chan_num == 104) ||
	    (chan_num == 108) ||
	    (chan_num == 112) ||
	    (chan_num == 116) ||
	    (chan_num == 120) ||
	    (chan_num == 124) ||
	    (chan_num == 128) ||
	    (chan_num == 132) ||
	    (chan_num == 136) ||
	    (chan_num == 140) ||
	    (chan_num == 144) ||
	    (chan_num == 149) ||
	    (chan_num == 153) ||
	    (chan_num == 157) ||
	    (chan_num == 159) ||
	    (chan_num == 161) ||
	    (chan_num == 163) ||
	    (chan_num == 165) ||
	    (chan_num == 167) ||
	    (chan_num == 169) ||
	    (chan_num == 171) ||
	    (chan_num == 173) ||
	    (chan_num == 175) ||
	    (chan_num == 177)) {
		return true;
	}

	return false;
}

static bool check_valid_chan_6g(unsigned char chan_num)
{
	if ((chan_num == 1) ||
	    (chan_num == 5) ||
	    (chan_num == 9) ||
	    (chan_num == 13) ||
	    (chan_num == 17) ||
	    (chan_num == 21) ||
	    (chan_num == 25) ||
	    (chan_num == 29) ||
	    (chan_num == 33) ||
	    (chan_num == 37) ||
	    (chan_num == 41) ||
	    (chan_num == 45) ||
	    (chan_num == 49) ||
	    (chan_num == 53) ||
	    (chan_num == 57) ||
	    (chan_num == 61) ||
	    (chan_num == 65) ||
	    (chan_num == 69) ||
	    (chan_num == 73) ||
	    (chan_num == 77) ||
	    (chan_num == 81) ||
	    (chan_num == 85) ||
	    (chan_num == 89) ||
	    (chan_num == 93)) {
		return true;
	}

	return false;
}

static int check_channel_settings(const struct shell *shell,
				  unsigned char tput_mode,
				  struct chan_params *chan)
{
	if (tput_mode == RPU_TPUT_MODE_LEGACY) {
		if (chan->bw != RPU_CH_BW_20) {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "Invalid bandwidth setting for legacy channel = %d\n",
				      chan->primary_num);
			return -1;
		}
	} else if (tput_mode == RPU_TPUT_MODE_HT) {
		if (chan->bw != RPU_CH_BW_20) {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "Invalid bandwidth setting for HT channel = %d\n",
				      chan->primary_num);
			return -1;
		}
	} else if (tput_mode == RPU_TPUT_MODE_VHT) {
		if ((chan->primary_num >= 1) &&
		    (chan->primary_num <= 14)) {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "VHT setting not allowed in 2.4GHz band\n");
			return -1;
		}

		if (chan->bw != RPU_CH_BW_20) {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "Invalid bandwidth setting for VHT channel = %d\n",
				      chan->primary_num);
			return -1;
		}
	} else if ((tput_mode == RPU_TPUT_MODE_HE_SU) ||
		   (tput_mode == RPU_TPUT_MODE_HE_TB) ||
		   (tput_mode == RPU_TPUT_MODE_HE_ER_SU)) {
		if (chan->bw != RPU_CH_BW_20) {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "Invalid bandwidth setting for HE channel = %d\n",
				      chan->primary_num);
			return -1;
		}
	} else {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid throughput mode = %d\n",
			      tput_mode);
		return -1;
	}

	return 0;
}


enum nrf_wifi_status nrf_wifi_radio_test_conf_init(struct rpu_conf_params *conf_params)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	unsigned char country_code[NRF_WIFI_COUNTRY_CODE_LEN] = {0};

	/* Check and save regulatory country code currently set */
	if (strlen(conf_params->country_code)) {
		memcpy(country_code,
		       conf_params->country_code,
		       NRF_WIFI_COUNTRY_CODE_LEN);
	}

	memset(conf_params,
	       0,
	       sizeof(*conf_params));

	/* Initialize values which are other than 0 */
	conf_params->op_mode = RPU_OP_MODE_RADIO_TEST;

	{
		unsigned int rf_params_tmp[NUM_WIFI_PARAMS];

		status = nrf_wifi_fmac_config_rf_params(ctx->rpu_ctx, rf_params_tmp);
		if (status != NRF_WIFI_STATUS_SUCCESS) {
			goto out;
		}

		status = rf_params_apply_radio_test_disable_vt_calib();
		if (status != NRF_WIFI_STATUS_SUCCESS) {
			goto out;
		}

		memcpy(conf_params->rf_params_addr, rf_params_tmp,
		       sizeof(conf_params->rf_params_addr));

		/* Firmware reads 3 words from here; index 0 is the init word. */
		conf_params->vtf_buffer_addr =
			(unsigned int)&vtf_snapshots[VTF_CH_BATTERY_VOLTAGE];
	}

	conf_params->tx_pkt_nss = 1;
	conf_params->tx_pkt_gap_us = 0;

	conf_params->tx_power = MAX_TX_PWR_SYS;

	conf_params->chan.primary_num = 1;
	conf_params->tx_mode = 1;
	conf_params->tx_pkt_num = -1;
	conf_params->tx_pkt_len = 1400;
	conf_params->tx_pkt_preamble = 0;
	conf_params->tx_pkt_rate = 6;
	conf_params->he_ltf = 2;
	conf_params->he_gi = 2;
	conf_params->aux_adc_input_chain_id = 1;
	conf_params->ru_tone = 26;
	conf_params->ru_index = 1;
	conf_params->tx_pkt_cw = 15;
	conf_params->phy_calib = NRF_WIFI_DEF_PHY_CALIB;

	/* Store back the currently set country code */
	if (strlen(country_code)) {
		memcpy(conf_params->country_code,
		       country_code,
		       NRF_WIFI_COUNTRY_CODE_LEN);
	} else {
		memcpy(conf_params->country_code,
		       "00",
		       NRF_WIFI_COUNTRY_CODE_LEN);
	}
out:
	return status;
}


static int nrf_wifi_radio_test_set_defaults(const struct shell *shell,
					    size_t argc,
					    const char *argv[])
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	status = nrf_wifi_radio_test_conf_init(&ctx->conf_params);

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Configuration init failed\n");
		return -ENOEXEC;
	}

	return 0;
}


static int nrf_wifi_radio_test_set_he_ltf(const struct shell *shell,
					  size_t argc,
					  const char *argv[])
{
	char *ptr = NULL;
	unsigned long he_ltf = 0;

	he_ltf = strtoul(argv[1], &ptr, 10);

	if (he_ltf > 2) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid HE LTF value(%lu).\n",
			      he_ltf);
		shell_help(shell);
		return -ENOEXEC;
	}

	ctx->conf_params.he_ltf = he_ltf;

	return 0;
}


static int nrf_wifi_radio_test_set_he_gi(const struct shell *shell,
					 size_t argc,
					 const char *argv[])
{
	char *ptr = NULL;
	unsigned long he_gi = 0;

	he_gi = strtoul(argv[1], &ptr, 10);

	if (he_gi > 2) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid HE GI value(%lu).\n",
			      he_gi);
		shell_help(shell);
		return -ENOEXEC;
	}

	ctx->conf_params.he_gi = he_gi;

	return 0;
}


static int nrf_wifi_radio_test_set_tx_pkt_tput_mode(const struct shell *shell,
						    size_t argc,
						    const char *argv[])
{
	char *ptr = NULL;
	unsigned long val = 0;

	val = strtoul(argv[1], &ptr, 10);

	if (val >= RPU_TPUT_MODE_MAX) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid value %lu\n",
			      val);
		shell_help(shell);
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.tx_pkt_tput_mode = val;

	return 0;
}


static int nrf_wifi_radio_test_set_tx_pkt_sgi(const struct shell *shell,
					      size_t argc,
					      const char *argv[])
{
	char *ptr = NULL;
	unsigned long val = 0;

	val = strtoul(argv[1], &ptr, 10);

	if (val > 1) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid value %lu\n",
			      val);
		shell_help(shell);
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.tx_pkt_sgi = val;

	return 0;
}


static int nrf_wifi_radio_test_set_tx_pkt_preamble(const struct shell *shell,
						   size_t argc,
						   const char *argv[])
{
	char *ptr = NULL;
	unsigned long val = 0;

	val = strtoul(argv[1], &ptr, 10);

	if (val >= RPU_PKT_PREAMBLE_MAX) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid value %lu\n",
			      val);
		shell_help(shell);
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	if (ctx->conf_params.tx_pkt_tput_mode == 0) {
		if ((val != RPU_PKT_PREAMBLE_SHORT) &&
		    (val != RPU_PKT_PREAMBLE_LONG)) {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "Invalid value %lu for legacy mode\n",
				      val);
			return -ENOEXEC;
		}
	} else {
		if (val != RPU_PKT_PREAMBLE_MIXED) {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "Only mixed preamble mode supported in HT, VHT and HE modes\n");
			return -ENOEXEC;
		}
	}

	ctx->conf_params.tx_pkt_preamble = val;

	return 0;
}


static int nrf_wifi_radio_test_set_tx_pkt_mcs(const struct shell *shell,
					      size_t argc,
					      const char *argv[])
{
	char *ptr = NULL;
	long val = -1;

	val = strtol(argv[1], &ptr, 10);

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	if (!(check_valid_data_rate(shell,
				    ctx->conf_params.tx_pkt_tput_mode,
				    ctx->conf_params.tx_pkt_nss,
				    (val | 0x80)))) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid value %lu\n",
			      val);
		return -ENOEXEC;
	}

	ctx->conf_params.tx_pkt_mcs = val;

	return 0;
}


static int nrf_wifi_radio_test_set_tx_pkt_rate(const struct shell *shell,
					       size_t argc,
					       const char *argv[])
{
	char *ptr = NULL;
	long val = -1;

	val = strtol(argv[1], &ptr, 10);

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	if (!(check_valid_data_rate(shell,
				    ctx->conf_params.tx_pkt_tput_mode,
				    ctx->conf_params.tx_pkt_nss,
				    val))) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid value %lu\n",
			      val);
		return -ENOEXEC;
	}

	ctx->conf_params.tx_pkt_rate = val;

	return 0;
}


static int nrf_wifi_radio_test_set_tx_pkt_gap(const struct shell *shell,
					      size_t argc,
					      const char *argv[])
{
	char *ptr = NULL;
	unsigned long val = 0;

	val = strtoul(argv[1], &ptr, 10);

	if (val > 200000) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid value %lu\n",
			      val);
		shell_help(shell);
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.tx_pkt_gap_us = val;

	return 0;
}


static int nrf_wifi_radio_test_set_tx_pkt_num(const struct shell *shell,
					      size_t argc,
					      const char *argv[])
{
	char *ptr = NULL;
	long val = 0;

	val = strtol(argv[1], &ptr, 10);

	if ((val < -1) || (val == 0)) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid value %lu\n",
			      val);
		shell_help(shell);
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.tx_pkt_num = val;

	return 0;
}

static int nrf_wifi_radio_test_set_tx_pkt_len(const struct shell *shell,
					      size_t argc,
					      const char *argv[])
{
	char *ptr = NULL;
	unsigned long val = 0;

	val = strtoul(argv[1], &ptr, 10);

	if (val == 0) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid value %lu\n",
			      val);
		shell_help(shell);
		return -ENOEXEC;
	}

	if (ctx->conf_params.tx_pkt_tput_mode == RPU_TPUT_MODE_MAX) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Throughput mode not set\n");
		return -ENOEXEC;
	}

	if (ctx->conf_params.tx_pkt_tput_mode == RPU_TPUT_MODE_LEGACY) {
		if (val > 4000) {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "max 'tx_pkt_len' size for legacy is 4000 bytes\n");
			return -ENOEXEC;
		}
	} else if (ctx->conf_params.tx_pkt_tput_mode == RPU_TPUT_MODE_HE_TB) {
		if (ctx->conf_params.ru_tone == 26) {
			if (val >= 350) {
				shell_fprintf(shell,
					      SHELL_ERROR,
					      "'tx_pkt_len' has to be less than 350 bytes\n");
				return -ENOEXEC;
			}
		} else if (ctx->conf_params.ru_tone == 52) {
			if (val >= 800) {
				shell_fprintf(shell,
					      SHELL_ERROR,
					      "'tx_pkt_len' has to be less than 800 bytes\n");
				return -ENOEXEC;
			}
		} else if (ctx->conf_params.ru_tone == 106) {
			if (val >= 1800) {
				shell_fprintf(shell,
					      SHELL_ERROR,
					      "'tx_pkt_len' has to be less than 1800 bytes\n");
				return -ENOEXEC;
			}
		} else if (ctx->conf_params.ru_tone == 242) {
			if (val >= 4000) {
				shell_fprintf(shell,
					      SHELL_ERROR,
					      "'tx_pkt_len' has to be less than 4000 bytes\n");
				return -ENOEXEC;
			}
		} else {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "'ru_tone' not set\n");
			return -ENOEXEC;
		}
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.tx_pkt_len = val;

	return 0;
}


static int nrf_wifi_radio_test_set_tx_power(const struct shell *shell,
					    size_t argc,
					    const char *argv[])
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	char *ptr = NULL;
	unsigned long val = 0;

	val = strtoul(argv[1], &ptr, 10);

	if (((val > MAX_TX_PWR_RADIO_TEST) && (val != MAX_TX_PWR_SYS))) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid TX power setting\n");
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.tx_power = val;

	if (val == MAX_TX_PWR_SYS) {
		status = rf_params_apply_board_tx_ceilings();
	} else {
		status = rf_params_apply_radio_test_max_tx_ceilings(MAX_TX_PWR_RADIO_TEST);
	}

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Failed to apply TX power ceilings\n");
		return -ENOEXEC;
	}

	return 0;
}


static int nrf_wifi_radio_test_set_tx_tone_freq(const struct shell *shell,
						size_t argc,
						const char *argv[])
{
	char *ptr = NULL;
	signed char val = 0;

	val = strtoul(argv[1], &ptr, 10);

	if ((val > 10) || (val < -10)) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "'tx_tone_freq' has to be in between -10 to +10\n");
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.tx_tone_freq = val;

	return 0;
}


static int nrf_wifi_radio_test_set_rx_lna_gain(const struct shell *shell,
					       size_t argc,
					       const char *argv[])
{
	char *ptr = NULL;
	signed char val = 0;

	val = strtoul(argv[1], &ptr, 10);

	if ((val > 4) || (val < 0)) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "'lna_gain' has to be in between 0 to 4\n");
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.lna_gain = val;

	return 0;
}


static int nrf_wifi_radio_test_set_rx_bb_gain(const struct shell *shell,
					      size_t argc,
					      const char *argv[])
{
	char *ptr = NULL;
	signed char val = 0;

	val = strtoul(argv[1], &ptr, 10);

	if ((val > 31) || (val < 0)) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "'bb_gain' has to be in between 0 to 31\n");
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.bb_gain = val;

	return 0;
}


static int nrf_wifi_radio_test_set_rx_capture_length(const struct shell *shell,
						     size_t argc,
						     const char *argv[])
{
	char *ptr = NULL;
	unsigned short int val = 0;

	val = strtoul(argv[1], &ptr, 10);

	if ((val > MAX_CAPTURE_LEN)  || (val < MIN_CAPTURE_LEN)) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "'capture_length' has to be non-zero and less than 16384\n");
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.capture_length = val;

	return 0;
}

static int nrf_wifi_radio_test_set_rx_capture_timeout(const struct shell *shell, size_t argc,
						      const char *argv[])
{
	char *ptr = NULL;
	unsigned short int val = 0;

	val = strtoul(argv[1], &ptr, 10);

	if (val > CAPTURE_DURATION_IN_SEC) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "'capture_timeout' has to be less than 600 seconds\n");
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.capture_timeout = val;

	return 0;
}

static int nrf_wifi_radio_test_set_ru_tone(const struct shell *shell,
					   size_t argc,
					   const char *argv[])
{
	char *ptr = NULL;
	unsigned long val = 0;

	val = strtoul(argv[1], &ptr, 10);

	if ((val != 26) &&
	    (val != 52) &&
	    (val != 106) &&
	    (val != 242)) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid value %lu\n",
			      val);
		shell_help(shell);
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.ru_tone = val;

	return 0;
}


static int nrf_wifi_radio_test_set_ru_index(const struct shell *shell,
					    size_t argc,
					    const char *argv[])
{
	char *ptr = NULL;
	unsigned long val = 0;

	val = strtoul(argv[1], &ptr, 10);

	if (ctx->conf_params.ru_tone == 26) {
		if ((val < 1) || (val > 9)) {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "Invalid value %lu\n",
				      val);
			shell_help(shell);
			return -ENOEXEC;
		}
	} else if (ctx->conf_params.ru_tone == 52) {
		if ((val < 1) || (val > 4)) {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "Invalid value %lu\n",
				      val);
			shell_help(shell);
			return -ENOEXEC;
		}
	} else if (ctx->conf_params.ru_tone == 106) {
		if ((val < 1) || (val > 2)) {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "Invalid value %lu\n",
				      val);
			shell_help(shell);
			return -ENOEXEC;
		}
	} else if (ctx->conf_params.ru_tone == 242) {
		if ((val != 1)) {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "Invalid value %lu\n",
				      val);
			shell_help(shell);
			return -ENOEXEC;
		}
	} else {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "RU tone not set\n");
		shell_help(shell);
		return -ENOEXEC;
	}


	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.ru_index = val;

	return 0;
}


static int nrf_wifi_radio_test_init(const struct shell *shell,
				    size_t argc,
				    const char *argv[])
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	char *ptr = NULL;
	unsigned long band, chan_num = 0;

	band = strtoul(argv[1], &ptr, 10);
	chan_num = strtoul(argv[2], &ptr, 10);

	switch (band) {
	case NRF_WIFI_FREQ_BAND_2_4_GHZ:
		if (!check_valid_chan_2g(chan_num)) {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "Invalid channel number %lu on 2G band\n",
				      chan_num);
			return -ENOEXEC;
		}
	break;
	case NRF_WIFI_FREQ_BAND_5_GHZ:
		if (!check_valid_chan_5g(chan_num)) {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "Invalid channel number %lu on 5G band\n",
				      chan_num);
			return -ENOEXEC;
		}
	break;
	case NRF_WIFI_FREQ_BAND_6_GHZ:
		if (!check_valid_chan_6g(chan_num)) {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "Invalid channel number %lu on 6G band\n",
				      chan_num);
			return -ENOEXEC;
		}
	break;
	default:
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid band %lu (use 0=2.4 GHz, 1=5 GHz, 2=6 GHz)\n",
			      band);
		return -ENOEXEC;
	}

	if (ctx->conf_params.rx) {
		shell_fprintf(shell,
			      SHELL_INFO,
			      "Disabling ongoing RX test\n");

		ctx->conf_params.rx = 0;

		status = nrf_wifi_rt_fmac_prog_rx(ctx->rpu_ctx,
							  &ctx->conf_params);

		if (status != NRF_WIFI_STATUS_SUCCESS) {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "Disabling RX failed\n");
			return -ENOEXEC;
		}
	}

	if (ctx->conf_params.tx) {
		shell_fprintf(shell,
			      SHELL_INFO,
			      "Disabling ongoing TX test\n");

		ctx->conf_params.tx = 0;

		status = nrf_wifi_rt_fmac_prog_tx(ctx->rpu_ctx,
							  &ctx->conf_params);

		if (status != NRF_WIFI_STATUS_SUCCESS) {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "Disabling TX failed\n");
			return -ENOEXEC;
		}
	}

	if (ctx->rf_test_run) {
		if (ctx->rf_test != NRF_WIFI_RF_TEST_TX_TONE) {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "Unexpected: RF Test (%d) running\n",
				      ctx->rf_test);

			return -ENOEXEC;
		}

		shell_fprintf(shell,
			      SHELL_INFO,
			      "Disabling ongoing TX tone test\n");

		status = nrf_wifi_rt_fmac_rf_test_tx_tone(ctx->rpu_ctx,
						       0,
						       ctx->conf_params.tx_tone_freq,
						       ctx->conf_params.tx_power
						       ,
						       ctx->conf_params.tx_tone_type,
						       ctx->conf_params.tx_tone_dc_offset_i,
						       ctx->conf_params.tx_tone_dc_offset_q
						       );

		if (status != NRF_WIFI_STATUS_SUCCESS) {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "Disabling TX tone test failed\n");
			return -ENOEXEC;
		}

		ctx->rf_test_run = false;
		ctx->rf_test = NRF_WIFI_RF_TEST_MAX;

	}

	{
		unsigned int rx_bss_color = ctx->conf_params.rx_bss_color;
		unsigned int rx_station_id = ctx->conf_params.rx_station_id;
		unsigned char bss_check_enable = ctx->conf_params.bss_check_enable;

		status = nrf_wifi_radio_test_conf_init(&ctx->conf_params);

		if (status != NRF_WIFI_STATUS_SUCCESS) {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "Configuration init failed\n");
			return -ENOEXEC;
		}

		ctx->conf_params.rx_bss_color = rx_bss_color;
		ctx->conf_params.rx_station_id = rx_station_id;
		ctx->conf_params.bss_check_enable = bss_check_enable;
	}

	ctx->conf_params.chan.op_band = (1 << band);
	ctx->conf_params.chan.primary_num = chan_num;

	status = nrf_wifi_rt_fmac_radio_test_init(ctx->rpu_ctx,
					       &ctx->conf_params);

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Programming init failed\n");
		return -ENOEXEC;
	}

	return 0;
}

static int nrf_wifi_radio_test_set_tx_pkt_cw(const struct shell *shell,
					      size_t argc,
					      const char *argv[])
{
	char *ptr = NULL;
	long val = 0;

	val = strtol(argv[1], &ptr, 10);

	if (!((val == 0) ||
		  (val == 3) ||
		  (val == 7) ||
		  (val == 15) ||
		  (val == 31) ||
		  (val == 63) ||
		  (val == 127) ||
		  (val == 255) ||
		  (val == 511) ||
		  (val == 1023))) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid value %lu\n",
			      val);
		shell_help(shell);
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.tx_pkt_cw = val;

	return 0;
}

static int nrf_wifi_radio_test_set_tx(const struct shell *shell,
				      size_t argc,
				      const char *argv[])
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	char *ptr = NULL;
	unsigned long val = 0;

	val = strtoul(argv[1], &ptr, 10);

	if (val != 0 && val != 1) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid value %lu (must be 0 or 1)\n",
			      val);
		shell_help(shell);
		return -ENOEXEC;
	}

	if (val == 1) {
		if (!check_test_in_prog(shell)) {
			return -ENOEXEC;
		}

		if (check_channel_settings(shell,
					   ctx->conf_params.tx_pkt_tput_mode,
					   &ctx->conf_params.chan) != 0) {
			shell_fprintf(shell,
				      SHELL_ERROR,
				      "Invalid channel settings\n");
			return -ENOEXEC;
		}
	}

	ctx->conf_params.tx = val;

	status = nrf_wifi_rt_fmac_prog_tx(ctx->rpu_ctx,
						  &ctx->conf_params);

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Programming TX failed\n");
		return -ENOEXEC;
	}

	return 0;
}


static int nrf_wifi_radio_test_set_rx(const struct shell *shell,
				      size_t argc,
				      const char *argv[])
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	char *ptr = NULL;
	unsigned long val = 0;

	val = strtoul(argv[1], &ptr, 10);

	if (val != 0 && val != 1) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid value %lu (must be 0 or 1)\n",
			      val);
		shell_help(shell);
		return -ENOEXEC;
	}

	if (val == 1) {
		if (!check_test_in_prog(shell)) {
			return -ENOEXEC;
		}
	}

	ctx->conf_params.rx = val;

	status = nrf_wifi_rt_fmac_prog_rx(ctx->rpu_ctx,
						  &ctx->conf_params);

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Programming RX failed\n");
		return -ENOEXEC;
	}

	return 0;
}



static void rx_cap_print_iq_sample(const struct shell *shell,
				   const struct rx_cap_iq_sample *sample)
{
	shell_fprintf(shell,
		      SHELL_INFO,
		      "%02X%02X%02X ",
		      sample->bytes[2],
		      sample->bytes[1],
		      sample->bytes[0]);
}


static int nrf_wifi_radio_test_rx_cap(const struct shell *shell,
				      size_t argc,
				      const char *argv[])
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	unsigned long rx_cap_type = 0;
	unsigned char *rx_cap_buf = NULL;
	unsigned char capture_status = 0;
	char *ptr = NULL;
	unsigned int i = 0;
	int ret = -ENOEXEC;

	rx_cap_type = strtoul(argv[1], &ptr, 10);

	if ((rx_cap_type !=  NRF_WIFI_RF_TEST_RX_ADC_CAP) &&
	    (rx_cap_type != NRF_WIFI_RF_TEST_RX_STAT_PKT_CAP) &&
	    (rx_cap_type != NRF_WIFI_RF_TEST_RX_DYN_PKT_CAP)) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid value %lu\n",
			      rx_cap_type);
		shell_help(shell);
		return -ENOEXEC;
	}

	if (!ctx->conf_params.capture_length) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "%s: Invalid rx_capture_length %d\n",
			      __func__,
			      ctx->conf_params.capture_length);
		goto out;
	}

	if (rx_cap_type == NRF_WIFI_RF_TEST_RX_DYN_PKT_CAP) {
		if (!ctx->conf_params.capture_timeout) {
			shell_fprintf(shell,
				SHELL_ERROR,
				"%s: Invalid rx_capture_timeout %d\n",
				__func__,
				ctx->conf_params.capture_timeout);
			goto out;
		}
	}

	if (!check_test_in_prog(shell)) {
		goto out;
	}

	rx_cap_buf = k_malloc(ctx->conf_params.capture_length *
			      RX_CAP_BYTES_PER_SAMPLE);

	if (!rx_cap_buf) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "%s: Unable to allocate (%d) bytes for RX capture\n",
			      __func__,
			      (ctx->conf_params.capture_length *
			       RX_CAP_BYTES_PER_SAMPLE));
		goto out;
	}

	ctx->rf_test_run = true;
	ctx->rf_test = NRF_WIFI_RF_TEST_RX_ADC_CAP;

	status = nrf_wifi_rt_fmac_rf_test_rx_cap(ctx->rpu_ctx,
					      rx_cap_type,
					      rx_cap_buf,
					      ctx->conf_params.capture_length,
					      ctx->conf_params.capture_timeout,
					      ctx->conf_params.lna_gain,
					      ctx->conf_params.bb_gain,
					      ctx->conf_params.ed_thresh_ofdm,
					      ctx->conf_params.ed_thresh_dsss,
					      &capture_status);

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "RX ADC capture programming failed\n");
		goto out;
	}

	if (capture_status == 0) {
		const struct rx_cap_iq_sample *samples =
			(const struct rx_cap_iq_sample *)rx_cap_buf;
		unsigned int num_samples = ctx->conf_params.capture_length;
		unsigned int num_lines = (num_samples + SAMPLES_PER_LINE - 1) /
					 SAMPLES_PER_LINE;

		shell_fprintf(shell,
			      SHELL_INFO,
			      "\n************* RX capture data ***********\n");

		for (i = 0; i < num_lines; i++) {
			unsigned int line_start = i * SAMPLES_PER_LINE;
			unsigned int line_count = SAMPLES_PER_LINE;

			if (line_start + line_count > num_samples) {
				line_count = num_samples - line_start;
			}

			for (unsigned int j = 0; j < line_count; j++) {
				rx_cap_print_iq_sample(shell, &samples[line_start + j]);
			}

			shell_fprintf(shell,
				      SHELL_INFO,
				      "\n");
		}
	} else if (capture_status == 1) {
		shell_fprintf(shell,
			      SHELL_INFO,
			      "\n************* Capture failed ***********\n");
	} else {
		shell_fprintf(shell,
			      SHELL_INFO,
			      "\n************* Packet detection failed ***********\n");
	}

	ret = 0;
out:
	if (rx_cap_buf) {
		k_free(rx_cap_buf);
	}
	ctx->rf_test_run = false;
	ctx->rf_test = NRF_WIFI_RF_TEST_MAX;

	return ret;
}


static int nrf_wifi_radio_test_tx_tone(const struct shell *shell,
				       size_t argc,
				       const char *argv[])
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	char *ptr = NULL;
	unsigned long val = 0;
	int ret = -ENOEXEC;

	val = strtoul(argv[1], &ptr, 10);

	if (val > 1) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid value %lu\n",
			      val);
		shell_help(shell);
		goto out;

	}

	if (val == 1) {
		if (!check_test_in_prog(shell)) {
			goto out;
		}

	}

	status = nrf_wifi_rt_fmac_rf_test_tx_tone(ctx->rpu_ctx,
					       (unsigned char)val,
					       ctx->conf_params.tx_tone_freq,
					       ctx->conf_params.tx_power
					       ,
					       ctx->conf_params.tx_tone_type,
					       ctx->conf_params.tx_tone_dc_offset_i,
					       ctx->conf_params.tx_tone_dc_offset_q
					       );

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "TX tone programming failed\n");
		goto out;
	}

	if (val == 1) {
		ctx->rf_test_run = true;
		ctx->rf_test = NRF_WIFI_RF_TEST_TX_TONE;
	} else {
		ctx->rf_test_run = false;
		ctx->rf_test = NRF_WIFI_RF_TEST_MAX;
	}

	ret = 0;
out:
	return ret;
}



static int nrf_wifi_radio_comp_opt_xo_val(const struct shell *shell,
					  size_t argc,
					  const char *argv[])
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;

	int ret = -ENOEXEC;

	if (!check_test_in_prog(shell)) {
		goto out;
	}

	ctx->rf_test_run = true;
	ctx->rf_test = NRF_WIFI_RF_TEST_XO_TUNE;

	status = nrf_wifi_rt_fmac_rf_test_compute_xo(ctx->rpu_ctx);

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "XO value computation failed\n");
		goto out;
	}

	ret = 0;
out:
	ctx->rf_test_run = false;
	ctx->rf_test = NRF_WIFI_RF_TEST_MAX;

	return ret;
}

static int nrf_wifi_radio_test_set_rx_bss_color(const struct shell *shell,
						size_t argc,
						const char *argv[])
{
	char *ptr = NULL;
	unsigned long rx_bss_color = 0;

	rx_bss_color = strtoul(argv[1], &ptr, 10);

	if ((rx_bss_color < 0) || (rx_bss_color > 63)) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid rx bss color setting\n");
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.rx_bss_color = rx_bss_color;

	return 0;
}

static int nrf_wifi_radio_test_set_rx_station_id(const struct shell *shell,
						 size_t argc,
						 const char *argv[])
{
	char *ptr = NULL;
	unsigned long rx_station_id = 0;

	rx_station_id = strtoul(argv[1], &ptr, 10);

	if (rx_station_id > 2047) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid rx station id setting (0 to 2047)\n");
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.rx_station_id = rx_station_id;

	return 0;
}

static int nrf_wifi_radio_test_set_tx_dcm(const struct shell *shell,
					  size_t argc,
					  const char *argv[])
{
	char *ptr = NULL;
	unsigned long tx_dcm = 0;

	tx_dcm = strtoul(argv[1], &ptr, 10);

	if ((tx_dcm < 0) || (tx_dcm > 2)) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid tx dcm setting\n");
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.tx_dcm = tx_dcm;

	return 0;
}

static int nrf_wifi_radio_test_set_tx_doppler(const struct shell *shell,
					      size_t argc,
					      const char *argv[])
{
	char *ptr = NULL;
	unsigned long tx_doppler = 0;

	tx_doppler = strtoul(argv[1], &ptr, 10);

	if ((tx_doppler < 0) || (tx_doppler > 1)) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid tx doppler setting\n");
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.tx_doppler = tx_doppler;

	return 0;
}

static int nrf_wifi_radio_test_set_tx_midample_periodicity(const struct shell *shell,
							   size_t argc,
							   const char *argv[])
{
	char *ptr = NULL;
	unsigned long tx_midample_periodicity = 0;

	tx_midample_periodicity = strtoul(argv[1], &ptr, 10);

	if ((tx_midample_periodicity != 10) && (tx_midample_periodicity != 20)) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid tx midample periodicity setting\n");
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.tx_midamble_periodicity = tx_midample_periodicity;

	return 0;
}

static int nrf_wifi_radio_test_set_tx_106_tone(const struct shell *shell,
					       size_t argc,
					       const char *argv[])
{
	char *ptr = NULL;
	unsigned long tx_106_tone = 0;

	tx_106_tone = strtoul(argv[1], &ptr, 10);

	if ((tx_106_tone < 0) || (tx_106_tone > 2)) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid tx 106 tone setting\n");
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.tx_106_tone = tx_106_tone;

	return 0;
}

static int nrf_wifi_radio_test_set_tx_legacy_length(const struct shell *shell,
						    size_t argc,
						    const char *argv[])
{
	char *ptr = NULL;
	unsigned long tx_legacy_length = 0;

	tx_legacy_length = strtoul(argv[1], &ptr, 10);

	if ((tx_legacy_length < 0) || (tx_legacy_length > 4096)) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid tx legacy length setting\n");
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.tx_legacy_length = tx_legacy_length;

	return 0;
}

static int nrf_wifi_radio_test_set_tx_fec_padd_factor(const struct shell *shell,
						      size_t argc,
						      const char *argv[])
{
	char *ptr = NULL;
	unsigned long tx_fec_padd_factor = 0;

	tx_fec_padd_factor = strtoul(argv[1], &ptr, 10);

	if ((tx_fec_padd_factor < 0) || (tx_fec_padd_factor > 4)) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid tx fec padding factor setting\n");
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.tx_fec_padd_factor = tx_fec_padd_factor;

	return 0;
}

static int nrf_wifi_radio_test_set_tx_num_he_ltf(const struct shell *shell,
						 size_t argc,
						 const char *argv[])
{
	char *ptr = NULL;
	unsigned long tx_num_he_ltf = 0;

	tx_num_he_ltf = strtoul(argv[1], &ptr, 10);

	/*
	 * Valid encoding for NUM-HE-LTF (802.11ax, Table 27-20):
	 * 0 -> 1 HE-LTF symbol
	 * 1 -> 2 HE-LTF symbols
	 * 2 -> 4 HE-LTF symbols
	 * 3 -> 6 HE-LTF symbols
	 * 4 -> 8 HE-LTF symbols
	 * Other values are reserved
	 */
	if (tx_num_he_ltf > 4) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid tx_num_he_ltf value "
			      "(0=1LTF, 1=2LTF, 2=4LTF, 3=6LTF, 4=8LTF)\n");
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.tx_num_he_ltf =
		(unsigned char)tx_num_he_ltf;

	return 0;
}

static int nrf_wifi_radio_test_set_tx_fec_coding(const struct shell *shell,
						 size_t argc,
						 const char *argv[])
{
	char *ptr = NULL;
	unsigned long tx_fec_coding = 0;

	tx_fec_coding = strtoul(argv[1], &ptr, 10);

	/*
	 * FEC coding:
	 * 0 -> BCC
	 * 1 -> LDPC
	 */
	if (tx_fec_coding > 1) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid FEC coding value "
			      "(0=BCC, 1=LDPC)\n");
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.tx_pkt_fec_coding =
		(unsigned char)tx_fec_coding;

	return 0;
}

static int nrf_wifi_radio_test_set_tx_tone_type(const struct shell *shell,
						size_t argc,
						const char *argv[])
{
	char *ptr = NULL;
	unsigned long val = 0;

	val = strtoul(argv[1], &ptr, 10);

	if (val > 2) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "'tx_tone_type' has to be 0 (complex), "
			      "1 (real-only), or 2 (imag-only)\n");
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.tx_tone_type = (unsigned char)val;

	return 0;
}

static int nrf_wifi_radio_test_set_tx_tone_dc_offset(const struct shell *shell,
						     size_t argc,
						     const char *argv[])
{
	char *ptr = NULL;
	unsigned long mode = 0;
	long i_val = 0;
	long q_val = 0;

	mode = strtoul(argv[1], &ptr, 10);
	if (mode > 3) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "'mode' must be 0 (no offsets), 1 (I only), 2 (Q only), 3 (both)\n");
		return -ENOEXEC;
	}

	i_val = strtol(argv[2], &ptr, 10);
	q_val = strtol(argv[3], &ptr, 10);

	if ((i_val > 2047) || (i_val < -2048) || (q_val > 2047) || (q_val < -2048)) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "DC offset values must be in Q.11 range -2048 to 2047\n");
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	if (mode == 0) {
		ctx->conf_params.tx_tone_dc_offset_i = 0;
		ctx->conf_params.tx_tone_dc_offset_q = 0;
	} else if (mode == 1) {
		ctx->conf_params.tx_tone_dc_offset_i = (signed short int)i_val;
		ctx->conf_params.tx_tone_dc_offset_q = 0;
	} else if (mode == 2) {
		ctx->conf_params.tx_tone_dc_offset_i = 0;
		ctx->conf_params.tx_tone_dc_offset_q = (signed short int)q_val;
	} else {
		ctx->conf_params.tx_tone_dc_offset_i = (signed short int)i_val;
		ctx->conf_params.tx_tone_dc_offset_q = (signed short int)q_val;
	}

	return 0;
}

static int nrf_wifi_radio_test_set_rx_capture_ed_thresh(const struct shell *shell,
							size_t argc,
							const char *argv[])
{
	char *ptr = NULL;
	long ofdm = 0;
	long dsss = 0;

	ofdm = strtol(argv[1], &ptr, 10);
	if (ofdm < -100 || ofdm > 0) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "'ed_thresh_ofdm' must be in -100..0\n");
		return -ENOEXEC;
	}

	dsss = strtol(argv[2], &ptr, 10);
	if (dsss < -100 || dsss > 0) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "'ed_thresh_dsss' must be in -100..0\n");
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.ed_thresh_ofdm = (unsigned char)((signed char)ofdm);
	ctx->conf_params.ed_thresh_dsss = (unsigned char)((signed char)dsss);

	return 0;
}

static int nrf_wifi_radio_test_set_rx_bss_check(const struct shell *shell,
						size_t argc,
						const char *argv[])
{
	char *ptr = NULL;
	unsigned long rx_bss_check = 0;

	rx_bss_check = strtoul(argv[1], &ptr, 10);

	if ((rx_bss_check < 0) || (rx_bss_check > 1)) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid rx bss check setting\n");
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.bss_check_enable = rx_bss_check;

	return 0;
}

static int nrf_wifi_radio_test_show_cfg(const struct shell *shell,
					size_t argc,
					const char *argv[])
{
	struct rpu_conf_params *conf_params = NULL;

	conf_params = &ctx->conf_params;

	shell_fprintf(shell,
		      SHELL_INFO,
		      "************* Configured Parameters ***********\n");
	shell_fprintf(shell,
		      SHELL_INFO,
		      "\n");

	shell_fprintf(shell,
		      SHELL_INFO,
		      "tx_pkt_tput_mode = %d\n",
		      conf_params->tx_pkt_tput_mode);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "tx_pkt_sgi = %d\n",
		      conf_params->tx_pkt_sgi);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "tx_pkt_preamble = %d\n",
		      conf_params->tx_pkt_preamble);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "tx_pkt_mcs = %d\n",
		      conf_params->tx_pkt_mcs);

	if (conf_params->tx_pkt_rate == 5)
		shell_fprintf(shell,
			      SHELL_INFO,
			      "tx_pkt_rate = 5.5\n");
	else
		shell_fprintf(shell,
			      SHELL_INFO,
			      "tx_pkt_rate = %d\n",
			      conf_params->tx_pkt_rate);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "tx_pkt_gap = %d\n",
		      conf_params->tx_pkt_gap_us);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "tx_pkt_num = %d\n",
		      conf_params->tx_pkt_num);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "tx_pkt_len = %d\n",
		      conf_params->tx_pkt_len);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "tx_power = %d\n",
		      conf_params->tx_power);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "he_ltf = %d\n",
		      conf_params->he_ltf);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "he_gi = %d\n",
		      conf_params->he_gi);


	shell_fprintf(shell,
		      SHELL_INFO,
		      "init = %d\n",
		      conf_params->chan.primary_num);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "tx = %d\n",
		      conf_params->tx);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "rx = %d\n",
		      conf_params->rx);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "tx_tone_freq = %d\n",
		      conf_params->tx_tone_freq);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "rx_lna_gain = %d\n",
		      conf_params->lna_gain);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "rx_bb_gain = %d\n",
		      conf_params->bb_gain);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "rx_capture_length = %d\n",
		      conf_params->capture_length);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "rx_capture_timeout = %d\n",
		      conf_params->capture_timeout);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "tx_pkt_cw = %d\n",
		      conf_params->tx_pkt_cw);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "reg_domain = %c%c\n",
		      conf_params->country_code[0],
		      conf_params->country_code[1]);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "bypass_reg_domain = %d\n",
		      conf_params->bypass_regulatory);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "ru_tone = %d\n",
		      conf_params->ru_tone);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "ru_index = %d\n",
		      conf_params->ru_index);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "rx_bss_color = %d\n",
		      conf_params->rx_bss_color);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "rx_station_id = %d\n",
		      conf_params->rx_station_id);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "tx_dcm = %d\n",
		      conf_params->tx_dcm);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "tx_doppler = %d\n",
		      conf_params->tx_doppler);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "tx_midample_periodicity = %d\n",
		      conf_params->tx_midamble_periodicity);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "tx_106_tone = %d\n",
		      conf_params->tx_106_tone);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "tx_legacy_length = %d\n",
		      conf_params->tx_legacy_length);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "tx_fec_padd_factor = %d\n",
		      conf_params->tx_fec_padd_factor);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "tx_num_he_ltf = %d\n",
		      conf_params->tx_num_he_ltf);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "tx_tone_type = %d\n",
		      conf_params->tx_tone_type);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "tx_tone_dc_offset_i = %d\n",
		      conf_params->tx_tone_dc_offset_i);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "tx_tone_dc_offset_q = %d\n",
		      conf_params->tx_tone_dc_offset_q);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "ed_thresh_ofdm = %d\n",
		      conf_params->ed_thresh_ofdm);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "ed_thresh_dsss = %d\n",
		      conf_params->ed_thresh_dsss);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "rx_bss_check = %d\n",
		      conf_params->bss_check_enable);
	return 0;
}


static int nrf_wifi_radio_test_get_temperature(const struct shell *shell,
					       size_t argc,
					       const char *argv[])
{
	int32_t temp;

	if (!vtf_monitoring_is_ready()) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "VTF monitoring not ready\n");
		return -EAGAIN;
	}

	temp = vtf_snapshots[VTF_CH_DIE_TEMP].i32;

	shell_fprintf(shell,
		      SHELL_INFO,
		      "Temperature reading success:\n");
	shell_fprintf(shell,
		      SHELL_INFO,
		      "The temperature is = %d degree Celsius\n",
		      temp);

	if (!IS_ENABLED(CONFIG_VTF_DIE_TEMP_MONITOR)) {
		shell_fprintf(shell,
			      SHELL_WARNING,
			      "Live die temperature monitoring is disabled; "
			      "value is the VTF default, not the sensor\n");
	}

	return 0;
}

static int nrf_wifi_radio_test_get_stats(const struct shell *shell,
					 size_t argc,
					 const char *argv[])
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	struct rpu_rt_op_stats stats;

	memset(&stats,
	       0,
	       sizeof(stats));

	status = nrf_wifi_rt_fmac_stats_get(ctx->rpu_ctx,
					 ctx->conf_params.op_mode,
					 &stats);

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "nrf_wifi_rt_fmac_stats_get failed\n");
		return -ENOEXEC;
	}

	shell_fprintf(shell,
		      SHELL_INFO,
		      "************* PHY STATS ***********\n");

	shell_fprintf(shell,
		      SHELL_INFO,
		      "rssi_avg = %d dBm\n",
		      stats.fw.phy.rssi_avg);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "ofdm_crc32_pass_cnt=%d\n",
		      stats.fw.phy.ofdm_crc32_pass_cnt);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "ofdm_crc32_fail_cnt=%d\n",
		      stats.fw.phy.ofdm_crc32_fail_cnt);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "dsss_crc32_pass_cnt=%d\n",
		      stats.fw.phy.dsss_crc32_pass_cnt);

	shell_fprintf(shell,
		      SHELL_INFO,
		      "dsss_crc32_fail_cnt=%d\n",
		      stats.fw.phy.dsss_crc32_fail_cnt);

	return 0;
}

static int nrf_wifi_radio_test_set_reg_domain(const struct shell *shell,
					      size_t argc,
					      const char *argv[])
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	int ret = -ENOEXEC;
	struct nrf_wifi_fmac_reg_info reg_domain_info = {0};

	if (strlen(argv[1]) != 2) {
		shell_fprintf(shell, SHELL_WARNING,
			"Invalid reg domain: Length should be two letters/digits\n");
			goto out;
	}

	/* Two letter country code with special case of 00 for WORLD */
	if (((argv[1][0] < 'A' || argv[1][0] > 'Z') ||
	     (argv[1][1] < 'A' || argv[1][1] > 'Z')) &&
	     (argv[1][0] != '0' || argv[1][1] != '0')) {
		shell_fprintf(shell, SHELL_WARNING, "Invalid reg domain %c%c\n", argv[1][0],
			      argv[2][1]);
		goto out;
	}

	ctx->conf_params.country_code[0] = argv[1][0];
	ctx->conf_params.country_code[1] = argv[1][1];

	if (!check_test_in_prog(shell)) {
		goto out;
	}

	memcpy(reg_domain_info.alpha2, ctx->conf_params.country_code,
			NRF_WIFI_COUNTRY_CODE_LEN);

	status = nrf_wifi_fmac_set_reg(ctx->rpu_ctx, &reg_domain_info);

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Regulatory programming failed\n");
		goto out;
	}

	ret = 0;
out:
	return ret;
}


static int nrf_wifi_radio_test_set_bypass_reg(const struct shell *shell,
					      size_t argc,
					      const char *argv[])
{
	char *ptr = NULL;
	unsigned long val = 0;

	val = strtoul(argv[1], &ptr, 10);

	if (val > 1) {
		shell_fprintf(shell,
			      SHELL_ERROR,
			      "Invalid value %lu\n",
			      val);
		shell_help(shell);
		return -ENOEXEC;
	}

	if (!check_test_in_prog(shell)) {
		return -ENOEXEC;
	}

	ctx->conf_params.bypass_regulatory = val;

	return 0;
}


SHELL_STATIC_SUBCMD_SET_CREATE(
	nrf_wifi_radio_test_subcmds,
	SHELL_CMD_ARG(set_defaults,
		      NULL,
		      "Reset configuration parameter to their default values",
		      nrf_wifi_radio_test_set_defaults,
		      1,
		      0),
	SHELL_CMD_ARG(he_ltf,
		      NULL,
		      "0 - 1x HE LTF\n"
		      "1 - 2x HE LTF\n"
		      "2 - 4x HE LTF                                        ",
		      nrf_wifi_radio_test_set_he_ltf,
		      2,
		      0),
	SHELL_CMD_ARG(he_gi,
		      NULL,
		      "0 - 0.8 us\n"
		      "1 - 1.6 us\n"
		      "2 - 3.2 us                                           ",
		      nrf_wifi_radio_test_set_he_gi,
		      2,
		      0),
	SHELL_CMD_ARG(tx_pkt_tput_mode,
		      NULL,
		      "0 - Legacy mode\n"
		      "1 - HT mode\n"
		      "2 - VHT mode\n"
		      "3 - HE(SU) mode\n"
		      "4 - HE(ER SU) mode\n"
		      "5 - HE (TB) mode                                   ",
		      nrf_wifi_radio_test_set_tx_pkt_tput_mode,
		      2,
		      0),
	SHELL_CMD_ARG(tx_pkt_sgi,
		      NULL,
		      "0 - Disable\n"
		      "1 - Enable",
		      nrf_wifi_radio_test_set_tx_pkt_sgi,
		      2,
		      0),
	SHELL_CMD_ARG(tx_pkt_preamble,
		      NULL,
		      "0 - Long preamble\n"
		      "1 - Short preamble\n"
		      "2 - Mixed preamble                                   ",
		      nrf_wifi_radio_test_set_tx_pkt_preamble,
		      2,
		      0),
	SHELL_CMD_ARG(tx_pkt_mcs,
		      NULL,
		      "-1    - Not being used\n"
		      "<val> - MCS index to be used",
		      nrf_wifi_radio_test_set_tx_pkt_mcs,
		      2,
		      0),
	SHELL_CMD_ARG(tx_pkt_rate,
		      NULL,
		      "-1    - Not being used\n"
		      "<val> - Legacy rate to be used in Mbps (1, 2, 5.5, 11, 6, 9, 12, 18, 24, 36, 48, 54)",
		      nrf_wifi_radio_test_set_tx_pkt_rate,
		      2,
		      0),
	SHELL_CMD_ARG(tx_pkt_gap,
		      NULL,
		      "<val> - Interval between TX packets in us (Min: 200, Max: 200000, Default: 200)",
		      nrf_wifi_radio_test_set_tx_pkt_gap,
		      2,
		      0),
	SHELL_CMD_ARG(tx_pkt_num,
		      NULL,
		      "-1    - Transmit infinite packets\n"
		      "<val> - Number of packets to transmit",
		      nrf_wifi_radio_test_set_tx_pkt_num,
		      2,
		      0),
	SHELL_CMD_ARG(tx_pkt_len,
		      NULL,
		      "<val> - Length of the packet (in bytes) to be transmitted (Default: 1400)",
		      nrf_wifi_radio_test_set_tx_pkt_len,
		      2,
		      0),
	SHELL_CMD_ARG(tx_power,
		      NULL,
		      "<val> - Value in dBm",
		      nrf_wifi_radio_test_set_tx_power,
		      2,
		      0),
	SHELL_CMD_ARG(ru_tone,
		      NULL,
		      "<val> - Resource unit (RU) size (26,52,106 or 242)",
		      nrf_wifi_radio_test_set_ru_tone,
		      2,
		      0),
	SHELL_CMD_ARG(ru_index,
		      NULL,
		      "<val> - Location of resource unit (RU) in 20 MHz spectrum\n"
		      "        Valid Values:\n"
		      "           For 26 ru_tone: 1 to 9\n"
		      "           For 52 ru_tone:  1 to 4\n"
		      "           For 106 ru_tone:  1 to 2\n"
		      "           For 242 ru_tone:  1",
		      nrf_wifi_radio_test_set_ru_index,
		      2,
		      0),
	SHELL_CMD_ARG(init,
		      NULL,
		      "<band> - 0=2.4 GHz, 1=5 GHz, 2=6 GHz\n"
		      "<channel> - Primary channel number",
		      nrf_wifi_radio_test_init,
		      3,
		      0),
	SHELL_CMD_ARG(tx,
		      NULL,
		      "0 - Disable TX\n"
		      "1 - Enable TX",
		      nrf_wifi_radio_test_set_tx,
		      2,
		      0),
	SHELL_CMD_ARG(rx,
		      NULL,
		      "0 - Disable RX\n"
		      "1 - Enable RX",
		      nrf_wifi_radio_test_set_rx,
		      2,
		      0),


	SHELL_CMD_ARG(rx_lna_gain,
		      NULL,
		      "<val> - LNA gain to be configured.\n"
			  "0 = 24 dB\n"
			  "1 = 18 dB\n"
			  "2 = 12 dB\n"
			  "3 = 0 dB\n"
			  "4 = -12 dB                         ",
		      nrf_wifi_radio_test_set_rx_lna_gain,
		      2,
		      0),
	SHELL_CMD_ARG(rx_bb_gain,
		      NULL,
		      "<val> - Baseband gain to be configured\n"
			  "It is a 5 bit value. Supports 64dB range in steps of 2dB",
		      nrf_wifi_radio_test_set_rx_bb_gain,
		      2,
		      0),
	SHELL_CMD_ARG(rx_capture_length,
		      NULL,
		      "<val> - Number of RX samples to be captured\n"
		      "Max allowed length is 16384 complex samples",
		      nrf_wifi_radio_test_set_rx_capture_length,
		      2,
		      0),
	SHELL_CMD_ARG(rx_capture_timeout,
		      NULL,
		      "<val> - Wait time allowed in seconds\n"
		      "Max timeout allowed is 600 seconds",
		      nrf_wifi_radio_test_set_rx_capture_timeout,
		      2,
		      0),
	SHELL_CMD_ARG(rx_cap,
		      NULL,
		      "0 = ADC capture\n"
		      "1 = Filtered ADC capture\n"
		      "2 = Dynamic packet capture              ",
		      nrf_wifi_radio_test_rx_cap,
		      2,
		      0),
	SHELL_CMD_ARG(tx_tone_freq,
		      NULL,
		      "<val> - Frequency offset with respect to center frequency in the range of -10MHz to 10MHz (resolution 1MHz)",
		      nrf_wifi_radio_test_set_tx_tone_freq,
		      2,
		      0),
	SHELL_CMD_ARG(tx_tone,
		      NULL,
		      "<TONE CONTROL>\n"
		      "0: Disable tone\n"
		      "1: Enable tone                                       ",
		      nrf_wifi_radio_test_tx_tone,
		      2,
		      0),
	SHELL_CMD_ARG(compute_optimal_xo_val,
		      NULL,
		      "Compute optimal XO trim value",
		      nrf_wifi_radio_comp_opt_xo_val,
		      1,
		      0),
	SHELL_CMD_ARG(show_config,
		      NULL,
		      "Display the current configuration values",
		      nrf_wifi_radio_test_show_cfg,
		      1,
		      0),
	SHELL_CMD_ARG(get_stats,
		      NULL,
		      "Display statistics",
		      nrf_wifi_radio_test_get_stats,
		      1,
		      0),
	SHELL_CMD_ARG(get_temperature,
		      NULL,
		      "Get die temperature in degree Celsius",
		      nrf_wifi_radio_test_get_temperature,
		      1,
		      0),
	SHELL_CMD_ARG(tx_pkt_cw,
		      NULL,
		      "<val> - Contention window value to be configured (0, 3, 7, 15, 31, 63, 127, 255, 511, 1023)",
		      nrf_wifi_radio_test_set_tx_pkt_cw,
		      2,
		      0),
	SHELL_CMD_ARG(reg_domain,
		      NULL,
		      "Configure WLAN regulatory domain country code",
		      nrf_wifi_radio_test_set_reg_domain,
		      2,
		      0),
	SHELL_CMD_ARG(bypass_reg_domain,
		      NULL,
		      "Configure WLAN to bypass regulatory\n"
		      "0 - TX power of the channel will be set to "
			   "minimum between user configured TX power & "
			   "maximum TX power of channel in the configured regulatory domain.\n"
		      "1 - Configured TX power value will be used for the channel.				",
		      nrf_wifi_radio_test_set_bypass_reg,
		      2,
		      0),
	SHELL_CMD_ARG(rx_bss_color,
		      NULL,
		      "<val> - bss color (0 to 63)",
		      nrf_wifi_radio_test_set_rx_bss_color,
		      2,
		      0),
	SHELL_CMD_ARG(rx_station_id,
		      NULL,
		      "<val> - station id (0 to 2047, HE MU STA-ID)",
		      nrf_wifi_radio_test_set_rx_station_id,
		      2,
		      0),
	SHELL_CMD_ARG(tx_dcm,
		      NULL,
		      "<val> - dcm (0 or 1)",
		      nrf_wifi_radio_test_set_tx_dcm,
		      2,
		      0),
	SHELL_CMD_ARG(tx_doppler,
		      NULL,
		      "<val> - doppler (0 or 1)",
		      nrf_wifi_radio_test_set_tx_doppler,
		      2,
		      0),
	SHELL_CMD_ARG(tx_midample_periodicity,
		      NULL,
		      "<val> - tx_midample_periodicity (10 or 20)",
		      nrf_wifi_radio_test_set_tx_midample_periodicity,
		      2,
		      0),
	SHELL_CMD_ARG(tx_106_tone,
		      NULL,
		      "<val> - 106_tone (0 or 1)",
		      nrf_wifi_radio_test_set_tx_106_tone,
		      2,
		      0),
	SHELL_CMD_ARG(tx_legacy_length,
		      NULL,
		      "<val> - legacy_length (up to 4095)",
		      nrf_wifi_radio_test_set_tx_legacy_length,
		      2,
		      0),
	SHELL_CMD_ARG(tx_fec_padd_factor,
		      NULL,
		      "<val> - fec padding factor(1,2,3,4)",
		      nrf_wifi_radio_test_set_tx_fec_padd_factor,
		      2,
		      0),
	SHELL_CMD_ARG(tx_num_he_ltf,
		      NULL,
		      "<val> - tx_num_he_ltf (0=1LTF, 1=2LTF, 2=4LTF, 3=6LTF, 4=8LTF)",
		      nrf_wifi_radio_test_set_tx_num_he_ltf,
		      2,
		      0),
	SHELL_CMD_ARG(tx_fec_coding,
		      NULL,
		      "<val> -Set TX FEC coding (0=BCC, 1=LDPC)",
		      nrf_wifi_radio_test_set_tx_fec_coding,
		      2,
		      0),
	SHELL_CMD_ARG(tx_tone_type,
		      NULL,
		      "<val> - Tone type\n"
		      "0 = Complex\n"
		      "1 = Real-only\n"
		      "2 = Imag-only",
		      nrf_wifi_radio_test_set_tx_tone_type,
		      2,
		      0),
	SHELL_CMD_ARG(tx_tone_dc_offset,
		      NULL,
		      "<mode> <DC_offset_i> <DC_offset_q>\n"
		      "0 0 0 - No DC offsets\n"
		      "1 <DC_offset_i> 0 - I only\n"
		      "2 0 <DC_offset_q> - Q only\n"
		      "3 <DC_offset_i> <DC_offset_q> - Both",
		      nrf_wifi_radio_test_set_tx_tone_dc_offset,
		      4,
		      0),
	SHELL_CMD_ARG(rx_capture_ed_thresh,
		      NULL,
		      "<ofdm> <dsss> - ED thresholds in dBm (-100 to 0, 1 dBm steps)",
		      nrf_wifi_radio_test_set_rx_capture_ed_thresh,
		      3,
		      0),
	SHELL_CMD_ARG(rx_bss_check,
		      NULL,
		      "<val> - BSS check (0=disable, 1=enable)",
		      nrf_wifi_radio_test_set_rx_bss_check,
		      2,
		      0),
	SHELL_SUBCMD_SET_END);


SHELL_CMD_REGISTER(wifi_radio_test,
		   &nrf_wifi_radio_test_subcmds,
		   "nRF Wi-Fi radio test commands",
		   NULL);


static int nrf_wifi_radio_test_shell_init(void)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	unsigned int timeout = 0;

	while (!ctx->rpu_ctx && timeout < NRF_WIFI_RADIO_TEST_INIT_TIMEOUT_MS) {
		k_sleep(K_MSEC(100));
		timeout += 100;
	}

	if (!ctx->rpu_ctx) {
		printf("nRF Wi-Fi radio test shell init timedout waiting for driver: %d\n",
		       NRF_WIFI_RADIO_TEST_INIT_TIMEOUT_MS);
		return -ENOEXEC;
	}

	status = nrf_wifi_radio_test_conf_init(&ctx->conf_params);

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		return -ENOEXEC;
	}

	return 0;
}


SYS_INIT(nrf_wifi_radio_test_shell_init,
	 APPLICATION,
	 CONFIG_APPLICATION_INIT_PRIORITY);
