/*
 * Copyright (c) 2024 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @brief File containing API definitions for the
 * FMAC IF Layer of the Wi-Fi driver.
 */

#include <common/mem_mgmt.h>
#include <common/fw_if/nrf71_wifi_ctrl.h>
#include <common/fmac_api_common.h>
#include <common/util.h>
#include <common/fmac_cmd_common.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(wifi_nrf, CONFIG_NRF71_WIFI_LOG_LEVEL);


void nrf_wifi_fmac_deinit(struct nrf_wifi_fmac_priv *fpriv)
{
	fpriv->rpu_event_cb = NULL;

	nrf_wifi_mem_free(NRF_WIFI_MEM_POOL_TYPE_CTRL, fpriv);
}


/*
 * Protects reg_chan_info, reg_chan_count and reg_get_pending between the event handler and the
 * caller. Only held for pointer updates, never while waiting or allocating.
 */
static K_MUTEX_DEFINE(reg_chan_info_lock);

/* Drop the channel list stored from the get regulatory event, if any. */
static void nrf_wifi_fmac_reg_chan_info_drop(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx)
{
	k_mutex_lock(&reg_chan_info_lock, K_FOREVER);
	nrf_wifi_mem_free(NRF_WIFI_MEM_POOL_TYPE_CTRL, fmac_dev_ctx->reg_chan_info);
	fmac_dev_ctx->reg_chan_info = NULL;
	fmac_dev_ctx->reg_chan_count = 0;
	k_mutex_unlock(&reg_chan_info_lock);
}

void nrf_wifi_fmac_dev_rem(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx)
{
	nrf_wifi_ipc_close(fmac_dev_ctx);

	nrf_wifi_fmac_reg_chan_info_drop(fmac_dev_ctx);

	nrf_wifi_mem_free(NRF_WIFI_MEM_POOL_TYPE_CTRL, fmac_dev_ctx);
}



enum nrf_wifi_status nrf_wifi_fmac_ver_get(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
					  unsigned int *fw_ver)
{
	uintptr_t umac_if_addr =
		(uintptr_t)NRF_WICR->IPCCONFIG.SPAREMBOXADDR;
	volatile struct host_rpu_umac_if_info *umac_if_info =
		(volatile struct host_rpu_umac_if_info *)umac_if_addr;

	ARG_UNUSED(fmac_dev_ctx);

	if (!fw_ver || !umac_if_info) {
		return NRF_WIFI_STATUS_FAIL;
	}

	*fw_ver = umac_if_info->version;

	return NRF_WIFI_STATUS_SUCCESS;
}


/* Serializes get regulatory requests: the response is stored in the shared device context */
static K_MUTEX_DEFINE(reg_get_lock);

/* Longest the get regulatory event handler waits for the heap, in milliseconds */
#define REG_CHAN_INFO_ALLOC_TIMEOUT_MS 100

enum nrf_wifi_status nrf_wifi_fmac_get_reg(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
					   struct nrf_wifi_fmac_reg_info *reg_info)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	struct nrf_wifi_umac_cmd_get_reg *get_reg_cmd = NULL;
	unsigned int count = 0;

	if (!fmac_dev_ctx || !reg_info) {
		LOG_ERR("%s: Invalid parameters",
				      __func__);
		return NRF_WIFI_STATUS_FAIL;
	}

	LOG_DBG("%s: Get regulatory information", __func__);

	k_mutex_lock(&reg_get_lock, K_FOREVER);

	get_reg_cmd = nrf_wifi_mem_zalloc(NRF_WIFI_MEM_POOL_TYPE_CTRL, sizeof(*get_reg_cmd));

	if (!get_reg_cmd) {
		LOG_ERR("%s: Unable to allocate memory",
				      __func__);
		goto err;
	}

	get_reg_cmd->umac_hdr.cmd_evnt = NRF_WIFI_UMAC_CMD_GET_REG;
	get_reg_cmd->umac_hdr.ids.valid_fields = 0;

	fmac_dev_ctx->alpha2_valid = false;
	fmac_dev_ctx->reg_get_failed = false;

	nrf_wifi_fmac_reg_chan_info_drop(fmac_dev_ctx);
	k_mutex_lock(&reg_chan_info_lock, K_FOREVER);
	fmac_dev_ctx->reg_get_pending = true;
	k_mutex_unlock(&reg_chan_info_lock);

	status = umac_cmd_cfg(fmac_dev_ctx,
			      get_reg_cmd,
			      sizeof(*get_reg_cmd));

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		LOG_ERR("%s: Failed to get regulatory information",	__func__);
		goto err;
	}

	do {
		k_msleep(100);
	} while (count++ < 100 && !fmac_dev_ctx->alpha2_valid && !fmac_dev_ctx->reg_get_failed);

	if (!fmac_dev_ctx->alpha2_valid) {
		LOG_ERR("%s: Failed to get regulatory information",
				      __func__);
		status = NRF_WIFI_STATUS_FAIL;
		goto err;
	}

	nrf_wifi_mem_cpy(reg_info->alpha2,
			      fmac_dev_ctx->alpha2,
			      sizeof(reg_info->alpha2));

	/* The caller takes over the channel list */
	k_mutex_lock(&reg_chan_info_lock, K_FOREVER);
	fmac_dev_ctx->reg_get_pending = false;
	reg_info->reg_chan_count = fmac_dev_ctx->reg_chan_count;
	reg_info->reg_chan_info = fmac_dev_ctx->reg_chan_info;
	fmac_dev_ctx->reg_chan_count = 0;
	fmac_dev_ctx->reg_chan_info = NULL;
	k_mutex_unlock(&reg_chan_info_lock);

	status = NRF_WIFI_STATUS_SUCCESS;
err:
	if (status != NRF_WIFI_STATUS_SUCCESS) {
		/* Stop accepting the list, and free one the handler published meanwhile */
		k_mutex_lock(&reg_chan_info_lock, K_FOREVER);
		fmac_dev_ctx->reg_get_pending = false;
		k_mutex_unlock(&reg_chan_info_lock);
		nrf_wifi_fmac_reg_chan_info_drop(fmac_dev_ctx);
	}

	if (get_reg_cmd) {
		nrf_wifi_mem_free(NRF_WIFI_MEM_POOL_TYPE_CTRL, get_reg_cmd);
	}

	k_mutex_unlock(&reg_get_lock);
	return status;
}

void nrf_wifi_fmac_reg_info_free(struct nrf_wifi_fmac_reg_info *reg_info)
{
	if (!reg_info) {
		return;
	}

	nrf_wifi_mem_free(NRF_WIFI_MEM_POOL_TYPE_CTRL, reg_info->reg_chan_info);
	reg_info->reg_chan_info = NULL;
	reg_info->reg_chan_count = 0;
}

/* Fail the get regulatory request waiting for the event, if there is one */
static void nrf_wifi_fmac_reg_get_fail(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx)
{
	k_mutex_lock(&reg_chan_info_lock, K_FOREVER);
	if (fmac_dev_ctx->reg_get_pending) {
		fmac_dev_ctx->reg_get_failed = true;
	}
	k_mutex_unlock(&reg_chan_info_lock);
}

bool nrf_wifi_fmac_reg_chan_info_store(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
				       const struct nrf_wifi_get_reg_chn_info *chn_info,
				       unsigned int num_channels, unsigned int event_len)
{
	size_t hdr_len = offsetof(struct nrf_wifi_reg, chn_info);
	struct nrf_wifi_get_reg_chn_info *copy = NULL;
	bool pending;

	/* num_channels comes from the firmware: check it fits in the event before copying */
	if (event_len < hdr_len ||
	    num_channels > (event_len - hdr_len) / sizeof(*chn_info)) {
		LOG_ERR("%s: %u channels do not fit in a %u byte event", __func__,
			num_channels, event_len);
		/* Let the waiting get_reg fail now instead of timing out */
		nrf_wifi_fmac_reg_get_fail(fmac_dev_ctx);
		return false;
	}

	/* Allocate and copy outside the lock, so the caller is never blocked behind the heap */
	if (num_channels) {
		copy = nrf_wifi_mem_alloc_timeout(NRF_WIFI_MEM_POOL_TYPE_CTRL,
			num_channels * sizeof(*chn_info), K_MSEC(REG_CHAN_INFO_ALLOC_TIMEOUT_MS));
		if (!copy) {
			LOG_ERR("%s: Unable to allocate memory for %u channels within %u ms",
				__func__, num_channels, REG_CHAN_INFO_ALLOC_TIMEOUT_MS);
			nrf_wifi_fmac_reg_get_fail(fmac_dev_ctx);
			return false;
		}

		nrf_wifi_mem_cpy(copy, chn_info, num_channels * sizeof(*chn_info));
	}

	/* Publish only if get_reg is still waiting; it clears the flag under this lock */
	k_mutex_lock(&reg_chan_info_lock, K_FOREVER);
	pending = fmac_dev_ctx->reg_get_pending;
	if (pending) {
		nrf_wifi_mem_free(NRF_WIFI_MEM_POOL_TYPE_CTRL, fmac_dev_ctx->reg_chan_info);
		fmac_dev_ctx->reg_chan_info = copy;
		fmac_dev_ctx->reg_chan_count = num_channels;
	}
	k_mutex_unlock(&reg_chan_info_lock);

	if (!pending) {
		nrf_wifi_mem_free(NRF_WIFI_MEM_POOL_TYPE_CTRL, copy);
	}

	return pending;
}

enum nrf_wifi_status nrf_wifi_fmac_stats_reset(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	unsigned char count = 0;

	status = umac_cmd_prog_stats_reset(fmac_dev_ctx);
	if (status != NRF_WIFI_STATUS_SUCCESS) {
		goto out;
	}

	do {
		k_msleep(1);
	} while ((fmac_dev_ctx->stats_req == true) &&
		 (count++ < NRF_WIFI_FMAC_STATS_RECV_TIMEOUT));

	if (count == NRF_WIFI_FMAC_STATS_RECV_TIMEOUT) {
		LOG_ERR("%s: Timed out",
				      __func__);
		goto out;
	}

	status = NRF_WIFI_STATUS_SUCCESS;

out:
	return status;
}


enum nrf_wifi_status nrf_wifi_fmac_conf_srcoex(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
					       void *cmd, unsigned int cmd_len)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;

	status = umac_cmd_srcoex(fmac_dev_ctx, cmd, cmd_len);

	return status;
}

enum nrf_wifi_status nrf_wifi_fmac_set_reg(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
					   struct nrf_wifi_fmac_reg_info *reg_info)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	struct nrf_wifi_cmd_req_set_reg *set_reg_cmd = NULL;
	unsigned int count = 0, max_count = NRF_WIFI_FMAC_REG_SET_TIMEOUT_MS / 20;
	enum nrf_wifi_reg_initiator exp_initiator = NRF_WIFI_REGDOM_SET_BY_USER;
	enum nrf_wifi_reg_type exp_reg_type = NRF_WIFI_REGDOM_TYPE_COUNTRY;
	char exp_alpha2[NRF_WIFI_COUNTRY_CODE_LEN] = {0};
	struct nrf_wifi_fmac_reg_info cur_reg_info = {0};
	struct nrf_wifi_event_regulatory_change *reg_change = NULL;

	if (!fmac_dev_ctx || !reg_info) {
		LOG_ERR("%s: Invalid parameters",
				      __func__);
		goto out;
	}

	LOG_DBG("%s: Setting regulatory information: %c%c", __func__,
			      reg_info->alpha2[0],
			      reg_info->alpha2[1]);

	/* No change event from UMAC for same regd */
	status = nrf_wifi_fmac_get_reg(fmac_dev_ctx, &cur_reg_info);
	if (status != NRF_WIFI_STATUS_SUCCESS) {
		LOG_ERR("%s: Failed to get current regulatory information",
				      __func__);
		goto out;
	}

	if (nrf_wifi_mem_cmp(cur_reg_info.alpha2,
				  reg_info->alpha2,
				  NRF_WIFI_COUNTRY_CODE_LEN) == 0) {
		LOG_DBG("%s: Regulatory domain already set to %c%c",
				      __func__,
				      reg_info->alpha2[0],
				      reg_info->alpha2[1]);
		status = NRF_WIFI_STATUS_SUCCESS;
		goto out;
	}

	set_reg_cmd = nrf_wifi_mem_zalloc(NRF_WIFI_MEM_POOL_TYPE_CTRL, sizeof(*set_reg_cmd));

	if (!set_reg_cmd) {
		LOG_ERR("%s: Unable to allocate memory",
				      __func__);
		goto out;
	}

	set_reg_cmd->umac_hdr.cmd_evnt = NRF_WIFI_UMAC_CMD_REQ_SET_REG;
	set_reg_cmd->umac_hdr.ids.valid_fields = 0;

	nrf_wifi_mem_cpy(set_reg_cmd->nrf_wifi_alpha2,
			      reg_info->alpha2,
			      NRF_WIFI_COUNTRY_CODE_LEN);

	exp_alpha2[0] = reg_info->alpha2[0];
	exp_alpha2[1] = reg_info->alpha2[1];

	if (reg_info->alpha2[0] == '0' && reg_info->alpha2[1] == '0') {
		exp_reg_type = NRF_WIFI_REGDOM_TYPE_WORLD;
	}

	set_reg_cmd->valid_fields = NRF_WIFI_CMD_REQ_SET_REG_ALPHA2_VALID;

	/* New feature in rev B patch */
	if (reg_info->force) {
		set_reg_cmd->valid_fields |= NRF_WIFI_CMD_REQ_SET_REG_USER_REG_FORCE;
	}

	fmac_dev_ctx->reg_set_status = false;
	fmac_dev_ctx->waiting_for_reg_event = true;

	status = umac_cmd_cfg(fmac_dev_ctx,
			      set_reg_cmd,
			      sizeof(*set_reg_cmd));
	if (status != NRF_WIFI_STATUS_SUCCESS) {
		LOG_ERR("%s: Failed to set regulatory information",
				      __func__);
		goto out;
	}

	LOG_DBG("%s: Waiting for regulatory domain change event", __func__);
	while (!fmac_dev_ctx->reg_set_status && count++ <= max_count) {
		k_msleep(100);
	}

	if (!fmac_dev_ctx->reg_set_status) {
		LOG_ERR("%s: Failed to set regulatory information",
				      __func__);
		status = NRF_WIFI_STATUS_FAIL;
		goto out;
	}

	fmac_dev_ctx->waiting_for_reg_event = false;
	reg_change = fmac_dev_ctx->reg_change;

	if (reg_change->intr != exp_initiator) {
		LOG_ERR("%s: Non-user initiated reg domain change: exp: %d, got: %d",
				      __func__,
				      exp_initiator,
				      reg_change->intr);
		status = NRF_WIFI_STATUS_FAIL;
		goto out;
	}

	if (reg_change->regulatory_type != exp_reg_type) {
		LOG_ERR("%s: Unexpected reg domain change: exp: %d, got: %d",
				      __func__,
				      exp_reg_type,
				      reg_change->regulatory_type);
		status = NRF_WIFI_STATUS_FAIL;
		goto out;
	}

	if ((reg_change->regulatory_type == NRF_WIFI_REGDOM_TYPE_COUNTRY) &&
		 nrf_wifi_mem_cmp(reg_change->nrf_wifi_alpha2,
				       exp_alpha2,
				       NRF_WIFI_COUNTRY_CODE_LEN) != 0) {
		LOG_ERR("%s: Unexpected alpha2 reg domain change: "
				      "exp: %c%c, got: %c%c",
				      __func__,
				      exp_alpha2[0],
				      exp_alpha2[1],
				      reg_change->nrf_wifi_alpha2[0],
				      reg_change->nrf_wifi_alpha2[1]);
		status = NRF_WIFI_STATUS_FAIL;
		goto out;
	}

out:
	nrf_wifi_fmac_reg_info_free(&cur_reg_info);

	if (set_reg_cmd) {
		nrf_wifi_mem_free(NRF_WIFI_MEM_POOL_TYPE_CTRL, set_reg_cmd);
	}

	if (reg_change) {
		nrf_wifi_mem_free(NRF_WIFI_MEM_POOL_TYPE_CTRL, reg_change);
		fmac_dev_ctx->reg_change = NULL;
	}

	return status;
}
