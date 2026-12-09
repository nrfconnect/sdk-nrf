/*
 * Copyright (c) 2024 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @brief File containing API definitions for the
 * FMAC IF Layer of the Wi-Fi driver.
 */

#include <common/fw_if/nrf71_wifi_ctrl.h>
#include <common/mem_mgmt.h>
#include <offload_raw_tx/fmac_api.h>
#include <offload_raw_tx/fmac_cmd.h>
#include <offload_raw_tx/fmac_event.h>
#include <offload_raw_tx/fmac_structs.h>
#include <common/util.h>
#include <stdio.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(wifi_nrf, CONFIG_NRF71_WIFI_LOG_LEVEL);

static enum nrf_wifi_status nrf_wifi_fmac_off_raw_tx_fw_init(
	struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx, unsigned int *rf_params_addr,
	unsigned int vtf_buffer_start_address,
#ifdef CONFIG_NRF71_WIFI_LOW_POWER_SUPPORT
	int sleep_type,
#endif /* CONFIG_NRF71_WIFI_LOW_POWER_SUPPORT */
	unsigned int phy_calib, unsigned char op_band, bool beamforming,
	struct nrf_wifi_tx_pwr_ctrl_params *tx_pwr_ctrl,
	unsigned char *country_code)
{
	uint64_t start_time_us = 0;
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;

	if (!fmac_dev_ctx) {
		LOG_ERR("%s: Invalid device context",
				      __func__);
		goto out;
	}

	status = umac_cmd_off_raw_tx_init(fmac_dev_ctx, rf_params_addr, vtf_buffer_start_address,
#ifdef CONFIG_NRF71_WIFI_LOW_POWER_SUPPORT
					  sleep_type,
#endif /* CONFIG_NRF71_WIFI_LOW_POWER_SUPPORT */
					  phy_calib, op_band, beamforming, tx_pwr_ctrl,
					  country_code);

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		LOG_ERR("%s: UMAC init failed",
				      __func__);
		goto out;
	}

	start_time_us = k_ticks_to_us_floor64(k_uptime_ticks());
	while (!fmac_dev_ctx->fw_init_done) {
		k_msleep(1);
#define MAX_INIT_WAIT (5 * 1000 * 1000)
		if ((k_ticks_to_us_floor64(k_uptime_ticks()) - start_time_us) >= MAX_INIT_WAIT) {
			break;
		}
	}

	if (!fmac_dev_ctx->fw_init_done) {
		LOG_ERR("%s: UMAC init timed out",
				      __func__);
		status = NRF_WIFI_STATUS_FAIL;
		goto out;
	}

	status = NRF_WIFI_STATUS_SUCCESS;
out:
	return status;
}


static void nrf_wifi_off_raw_tx_fmac_fw_deinit(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx)
{
	if (!fmac_dev_ctx) {
		LOG_ERR("%s: Invalid device context",
				      __func__);
		return;
	}

	if (fmac_dev_ctx->op_mode != NRF_WIFI_OP_MODE_OFF_RAW_TX) {
		LOG_ERR("%s: Invalid op mode",
				      __func__);
		return;
	}
}


struct nrf_wifi_fmac_priv *nrf_wifi_off_raw_tx_fmac_init(void)
{
	struct nrf_wifi_fmac_priv *fpriv = NULL;

	fpriv = nrf_wifi_mem_zalloc(NRF_WIFI_MEM_POOL_TYPE_CTRL, sizeof(*fpriv));
	if (!fpriv) {
		LOG_ERR("%s: Unable to allocate fpriv",
				      __func__);
		goto out;
	}

	fpriv->rpu_event_cb = &nrf_wifi_off_raw_tx_fmac_event_callback;
	fpriv->op_mode = NRF_WIFI_OP_MODE_OFF_RAW_TX;
out:
	return fpriv;
}


struct nrf_wifi_fmac_dev_ctx *nrf_wifi_off_raw_tx_fmac_dev_add(struct nrf_wifi_fmac_priv *fpriv,
							       void *os_dev_ctx)
{
	struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx = NULL;
	struct nrf_wifi_off_raw_tx_fmac_dev_ctx *off_raw_tx_fmac_dev_ctx;

	if (!fpriv || !os_dev_ctx) {
		return NULL;
	}

	if (fpriv->op_mode != NRF_WIFI_OP_MODE_OFF_RAW_TX) {
		LOG_ERR("%s: Invalid op mode",
				      __func__);
		goto out;
	}

	fmac_dev_ctx = nrf_wifi_mem_zalloc(NRF_WIFI_MEM_POOL_TYPE_CTRL, sizeof(*fmac_dev_ctx) +
						sizeof(*off_raw_tx_fmac_dev_ctx));

	if (!fmac_dev_ctx) {
		LOG_ERR("%s: Unable to allocate fmac_dev_ctx",
				      __func__);
		goto out;
	}

	fmac_dev_ctx->fpriv = fpriv;
	fmac_dev_ctx->os_dev_ctx = os_dev_ctx;

	off_raw_tx_fmac_dev_ctx = wifi_dev_priv(fmac_dev_ctx);
	k_sem_init(&off_raw_tx_fmac_dev_ctx->off_raw_tx_ctrl_sem, 0, 1);

	fmac_dev_ctx->op_mode = NRF_WIFI_OP_MODE_OFF_RAW_TX;
out:
	return fmac_dev_ctx;
}

enum nrf_wifi_status
nrf_wifi_off_raw_tx_fmac_dev_init(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
#ifdef CONFIG_NRF71_WIFI_LOW_POWER_SUPPORT
				  int sleep_type,
#endif /* CONFIG_NRF71_WIFI_LOW_POWER_SUPPORT */
				  unsigned int phy_calib,
				  unsigned char op_band,
				  bool beamforming,
				  struct nrf_wifi_tx_pwr_ctrl_params *tx_pwr_ctrl_params,
				  struct nrf_wifi_tx_pwr_ceil_params *tx_pwr_ceil_params,
				  unsigned char *country_code,
				  unsigned int *rf_params_addr,
				  unsigned int vtf_buffer_start_address)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;

	if (!fmac_dev_ctx) {
		LOG_ERR("%s: Invalid device context",
				      __func__);
		goto out;
	}

	if (fmac_dev_ctx->op_mode != NRF_WIFI_OP_MODE_OFF_RAW_TX) {
		LOG_ERR("%s: Invalid op mode",
				      __func__);
		goto out;
	}

	status = nrf_wifi_ipc_open(fmac_dev_ctx);
	if (status != NRF_WIFI_STATUS_SUCCESS) {
		LOG_ERR("%s: nrf_wifi_ipc_open failed",
				      __func__);
		goto out;
	}

	fmac_dev_ctx->tx_pwr_ceil_params =
		nrf_wifi_mem_alloc(NRF_WIFI_MEM_POOL_TYPE_CTRL,
				   sizeof(*tx_pwr_ceil_params));
	nrf_wifi_mem_cpy(fmac_dev_ctx->tx_pwr_ceil_params,
			      tx_pwr_ceil_params,
			      sizeof(*tx_pwr_ceil_params));

	status = nrf_wifi_fmac_off_raw_tx_fw_init(
		fmac_dev_ctx, rf_params_addr, vtf_buffer_start_address,
#ifdef CONFIG_NRF71_WIFI_LOW_POWER_SUPPORT
		sleep_type,
#endif /* CONFIG_NRF71_WIFI_LOW_POWER_SUPPORT */
		phy_calib, op_band, beamforming, tx_pwr_ctrl_params, country_code);

	if (status == NRF_WIFI_STATUS_FAIL) {
		LOG_ERR("%s: nrf_wifi_fmac_off_raw_tx_fw_init failed",
				      __func__);
		goto out;
	}
out:
	return status;
}


void nrf_wifi_off_raw_tx_fmac_dev_deinit(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx)
{
	if (fmac_dev_ctx->op_mode != NRF_WIFI_OP_MODE_OFF_RAW_TX) {
		LOG_ERR("%s: Invalid op mode",
				      __func__);
		return;
	}

	nrf_wifi_mem_free(NRF_WIFI_MEM_POOL_TYPE_CTRL, fmac_dev_ctx->tx_pwr_ceil_params);
	fmac_dev_ctx->tx_pwr_ceil_params = NULL;
	nrf_wifi_off_raw_tx_fmac_fw_deinit(fmac_dev_ctx);
}


enum nrf_wifi_status nrf_wifi_off_raw_tx_fmac_conf(
	struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
	struct nrf_wifi_offload_ctrl_params *off_ctrl_params,
	struct nrf_wifi_offload_tx_ctrl *off_tx_params)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	struct nrf_wifi_off_raw_tx_fmac_dev_ctx *dev_ctx_off_raw_tx;
	struct nrf_wifi_fmac_reg_info reg_domain_info = {0};
	unsigned int count = 0;

	if (!fmac_dev_ctx) {
		LOG_ERR("%s: Invalid device context",
				      __func__);
		goto out;
	}

	if (fmac_dev_ctx->op_mode != NRF_WIFI_OP_MODE_OFF_RAW_TX) {
		LOG_ERR("%s: Invalid op mode",
				      __func__);
		goto out;
	}

	dev_ctx_off_raw_tx = wifi_dev_priv(fmac_dev_ctx);
	dev_ctx_off_raw_tx->off_raw_tx_cmd_done = true;

	if (!off_ctrl_params || !off_tx_params) {
		LOG_ERR("%s: Invalid offloaded raw tx params",
				      __func__);
		goto out;
	}

	status = umac_cmd_off_raw_tx_conf(fmac_dev_ctx,
					  off_ctrl_params,
					  off_tx_params);

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		LOG_ERR("%s: umac_cmd_offload_raw_tx_conf failed", __func__);
		goto out;
	}

	do {
		k_msleep(1);
		count++;
	} while ((dev_ctx_off_raw_tx->off_raw_tx_cmd_done == true) &&
		 (count < NRF_WIFI_FMAC_PARAMS_RECV_TIMEOUT));

	if (dev_ctx_off_raw_tx->off_raw_tx_cmd_done) {
		LOG_ERR("%s: Timed out",
				      __func__);
		status = NRF_WIFI_STATUS_FAIL;
		goto out;
	}

	if (dev_ctx_off_raw_tx->off_raw_tx_cmd_status != NRF_WIFI_UMAC_CMD_SUCCESS) {
		status = nrf_wifi_fmac_get_reg(fmac_dev_ctx, &reg_domain_info);
		if (status != NRF_WIFI_STATUS_SUCCESS) {
			LOG_ERR("%s: Failed to get regulatory domain",
					      __func__);
			goto out;
		}

		LOG_ERR("%s: Failed to set config, check against %.2s reg domain",
				      __func__,
				      fmac_dev_ctx->alpha2);
		status = NRF_WIFI_STATUS_FAIL;
		goto out;
	}

	status = NRF_WIFI_STATUS_SUCCESS;
out:
	nrf_wifi_fmac_reg_info_free(&reg_domain_info);
	return status;
}

static enum nrf_wifi_status off_raw_tx_fmac_ctrl(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
						 unsigned char ctrl_type)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	struct nrf_wifi_off_raw_tx_fmac_dev_ctx *dev_ctx_off_raw_tx;

	if (!fmac_dev_ctx) {
		LOG_ERR("%s: Invalid device context",
				      __func__);
		goto out;
	}

	if (fmac_dev_ctx->op_mode != NRF_WIFI_OP_MODE_OFF_RAW_TX) {
		LOG_ERR("%s: Invalid op mode",
				      __func__);
		goto out;
	}

	dev_ctx_off_raw_tx = wifi_dev_priv(fmac_dev_ctx);
	k_sem_reset(&dev_ctx_off_raw_tx->off_raw_tx_ctrl_sem);

	status = umac_cmd_off_raw_tx_ctrl(fmac_dev_ctx, ctrl_type);

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		LOG_ERR("%s: umac_cmd_off_raw_tx_ctrl failed", __func__);
		goto out;
	}

	if (k_sem_take(&dev_ctx_off_raw_tx->off_raw_tx_ctrl_sem,
		       K_MSEC(NRF_WIFI_FMAC_OFF_RAW_TX_CTRL_STATUS_TIMEOUT)) != 0) {
		LOG_ERR("%s: Timed out waiting for ctrl %u status",
				      __func__,
				      ctrl_type);
		status = NRF_WIFI_STATUS_FAIL;
	}
out:
	return status;
}

enum nrf_wifi_status nrf_wifi_off_raw_tx_fmac_start(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx)
{
	return off_raw_tx_fmac_ctrl(fmac_dev_ctx, 1);
}

enum nrf_wifi_status nrf_wifi_off_raw_tx_fmac_stop(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx)
{
	return off_raw_tx_fmac_ctrl(fmac_dev_ctx, 0);
}


enum nrf_wifi_status nrf_wifi_off_raw_tx_fmac_stats_get(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
							enum rpu_op_mode op_mode,
							struct rpu_off_raw_tx_op_stats *stats)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	unsigned char count = 0;

	ARG_UNUSED(op_mode);

	if (fmac_dev_ctx->op_mode != NRF_WIFI_OP_MODE_OFF_RAW_TX) {
		LOG_ERR("%s: Invalid op mode",
				      __func__);
		goto out;
	}

	if (fmac_dev_ctx->stats_req == true) {
		LOG_ERR("%s: Stats request already pending",
				      __func__);
		goto out;
	}

	fmac_dev_ctx->stats_req = true;
	fmac_dev_ctx->fw_stats = &stats->fw;

	status = umac_cmd_off_raw_tx_debug_stats_get(fmac_dev_ctx);

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		goto abort;
	}

	do {
		k_msleep(1);
		count++;
	} while ((fmac_dev_ctx->stats_req == true) &&
		 (count < NRF_WIFI_FMAC_STATS_RECV_TIMEOUT));

	if (fmac_dev_ctx->stats_req == true) {
		LOG_ERR("%s: Timed out",
				      __func__);
		status = NRF_WIFI_STATUS_FAIL;
		goto abort;
	}

	fmac_dev_ctx->fw_stats = NULL;

	return NRF_WIFI_STATUS_SUCCESS;
abort:
	fmac_dev_ctx->stats_req = false;
	fmac_dev_ctx->fw_stats = NULL;
out:
	return status;
}
