/*
 * Copyright (c) 2024 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @brief File containing event specific definitions in the
 * Offloaded raw TX modefor the FMAC IF Layer of the Wi-Fi driver.
 */

#include <common/fmac_api_common.h>
#include <common/mem_mgmt.h>
#include <common/fw_if/nrf71_wifi_ctrl.h>
#include <offload_raw_tx/fmac_structs.h>
#include <common/util.h>
#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(wifi_nrf, CONFIG_NRF71_WIFI_LOG_LEVEL);
static enum nrf_wifi_status umac_event_off_raw_tx_debug_stats_process(
	struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
	void *event)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	struct nrf_wifi_umac_event_debug_stats *ev = event;
	struct lmac_offload_raw_tx_stats src;
	struct rpu_off_raw_tx_fw_stats *dst = NULL;

	if (!event) {
		LOG_ERR("%s: Invalid parameters",
				      __func__);
		goto out;
	}

	if (!fmac_dev_ctx->stats_req) {
		LOG_ERR("%s: Stats recd when req was not sent!",
				      __func__);
		goto out;
	}

	nrf_wifi_mem_cpy(&src,
			      (const char *)&ev->stats.lmac_stats +
			      offsetof(struct lmac_debug_stats, offload_raw_tx_stats),
			      sizeof(src));

	LOG_DBG("%s: RPU debug stats: category=0x%x state=%u tx_cnt=%u tx_complete_cnt=%u "
		"warm_boot_cnt=%u",
		__func__,
		ev->stats.lmac_stats.stats_category,
		src.offLoad_raw_tx_state,
		src.offload_raw_tx_cnt,
		src.offload_raw_tx_complete_cnt,
		src.warm_boot_cnt);

	if (!fmac_dev_ctx->fw_stats) {
		LOG_ERR("%s: Stats destination is NULL", __func__);
		goto out;
	}

	dst = (struct rpu_off_raw_tx_fw_stats *)fmac_dev_ctx->fw_stats;
	dst->offload_raw_tx_state = src.offLoad_raw_tx_state;
	dst->offload_raw_tx_cnt = src.offload_raw_tx_cnt;
	dst->offload_raw_tx_complete_cnt = src.offload_raw_tx_complete_cnt;
	dst->warm_boot_cnt = src.warm_boot_cnt;

	fmac_dev_ctx->stats_req = false;

	status = NRF_WIFI_STATUS_SUCCESS;

out:
	return status;
}




static enum nrf_wifi_status umac_event_off_raw_tx_proc_events(
	struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
	struct host_rpu_msg *rpu_msg)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	unsigned char *sys_head = NULL;
	struct nrf_wifi_off_raw_tx_fmac_dev_ctx *dev_ctx_off_raw_tx;
	struct nrf_wifi_umac_event_err_status *umac_status;

	if (!fmac_dev_ctx || !rpu_msg) {
		return status;
	}

	dev_ctx_off_raw_tx = wifi_dev_priv(fmac_dev_ctx);
	sys_head = (unsigned char *)rpu_msg->msg;

	switch (((struct nrf_wifi_sys_head *)sys_head)->cmd_event) {
	case NRF_WIFI_EVENT_DEBUG_STATS:
		status = umac_event_off_raw_tx_debug_stats_process(fmac_dev_ctx,
								   sys_head);
		break;
	case NRF_WIFI_EVENT_INIT_DONE:
		fmac_dev_ctx->fw_init_done = 1;
		status = NRF_WIFI_STATUS_SUCCESS;
		break;
	case NRF_WIFI_EVENT_DEINIT_DONE:
		fmac_dev_ctx->fw_deinit_done = 1;
		status = NRF_WIFI_STATUS_SUCCESS;
		break;
	case NRF_WIFI_EVENT_OFFLOADED_RAWTX_STATUS:
		umac_status = ((struct nrf_wifi_umac_event_err_status *)sys_head);
		dev_ctx_off_raw_tx->off_raw_tx_cmd_status = umac_status->status;
		dev_ctx_off_raw_tx->off_raw_tx_cmd_done = false;
		status = NRF_WIFI_STATUS_SUCCESS;
		break;
	default:
		LOG_ERR("%s: Unknown event recd: %d",
				      __func__,
				      ((struct nrf_wifi_sys_head *)sys_head)->cmd_event);
		break;
	}
	return status;
}


static enum nrf_wifi_status umac_event_ctrl_process(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
						    void *event_data,
						    unsigned int event_len)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_SUCCESS;
	struct nrf_wifi_umac_hdr *umac_hdr = NULL;
	struct nrf_wifi_reg *get_reg_event = NULL;
	struct nrf_wifi_umac_event_cmd_status *cmd_status = NULL;
	struct nrf_wifi_off_raw_tx_fmac_dev_ctx *dev_ctx_off_raw_tx = NULL;
	unsigned char if_id = 0;
	unsigned int event_num = 0;

	if (!fmac_dev_ctx || !event_data) {
		LOG_ERR("%s: Invalid parameters",
				      __func__);
		goto out;
	}

	umac_hdr = event_data;
	if_id = umac_hdr->ids.wdev_id;
	event_num = umac_hdr->cmd_evnt;

	if (if_id >= MAX_NUM_VIFS) {
		LOG_ERR("%s: Invalid wdev_id recd from UMAC %d",
				      __func__,
				      if_id);

		goto out;
	}

#ifdef CONFIG_NRF71_WIFI_CMD_EVENT_LOG
	LOG_INF("%s: Event %d received from UMAC",
			      __func__,
			      event_num);
#else
	LOG_DBG("%s: Event %d received from UMAC",
			      __func__,
			      event_num);
#endif /* CONFIG_NRF71_WIFI_CMD_EVENT_LOG */

	switch (umac_hdr->cmd_evnt) {
	case NRF_WIFI_UMAC_EVENT_CMD_STATUS:
		cmd_status = (struct nrf_wifi_umac_event_cmd_status *)event_data;

		if (cmd_status->cmd_id == NRF_WIFI_CMD_OFFLOAD_RAW_TX_CTRL) {
			dev_ctx_off_raw_tx = wifi_dev_priv(fmac_dev_ctx);
			k_sem_give(&dev_ctx_off_raw_tx->off_raw_tx_ctrl_sem);
		}
		break;
	case NRF_WIFI_UMAC_EVENT_GET_REG:
		get_reg_event = (struct nrf_wifi_reg *)event_data;

		nrf_wifi_mem_cpy(&fmac_dev_ctx->alpha2,
				      &get_reg_event->nrf_wifi_alpha2,
				      sizeof(get_reg_event->nrf_wifi_alpha2));

		if (!nrf_wifi_fmac_reg_chan_info_store(fmac_dev_ctx,
						       get_reg_event->chn_info,
						       get_reg_event->num_channels,
						       event_len)) {
			break;
		}

		fmac_dev_ctx->alpha2_valid = true;
		break;
	default:
		LOG_DBG("%s: No callback registered for event %d",
				      __func__,
				      umac_hdr->cmd_evnt);
		break;
	}

	LOG_DBG("%s: Event %d processed",
			      __func__,
			      event_num);

out:
	return status;
}


enum nrf_wifi_status nrf_wifi_off_raw_tx_fmac_event_callback(void *mac_dev_ctx,
							     void *rpu_event_data,
							     unsigned int rpu_event_len)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx = NULL;
	struct host_rpu_msg *rpu_msg = NULL;
	struct nrf_wifi_umac_hdr *umac_hdr = NULL;
	unsigned int umac_msg_len = 0;
	int umac_msg_type = NRF_WIFI_UMAC_EVENT_UNSPECIFIED;

	fmac_dev_ctx = (struct nrf_wifi_fmac_dev_ctx *)mac_dev_ctx;

	rpu_msg = (struct host_rpu_msg *)rpu_event_data;
	umac_hdr = (struct nrf_wifi_umac_hdr *)rpu_msg->msg;
	umac_msg_len = rpu_msg->hdr.len;
	umac_msg_type = umac_hdr->cmd_evnt;

#ifdef CONFIG_NRF71_WIFI_CMD_EVENT_LOG
	LOG_INF("%s: Event type %d recd",
			      __func__,
			      rpu_msg->type);
#else
	LOG_DBG("%s: Event type %d recd",
			      __func__,
			      rpu_msg->type);
#endif /* CONFIG_NRF71_WIFI_CMD_EVENT_LOG */

	switch (rpu_msg->type) {
	case NRF_WIFI_HOST_RPU_MSG_TYPE_UMAC:
		status = umac_event_ctrl_process(fmac_dev_ctx,
						 rpu_msg->msg,
						 rpu_msg->hdr.len - sizeof(struct host_rpu_msg));

		if (status != NRF_WIFI_STATUS_SUCCESS) {
			LOG_ERR("%s: umac_event_ctrl_process failed",
					      __func__);
			goto out;
		}
		break;
	case NRF_WIFI_HOST_RPU_MSG_TYPE_SYSTEM:
		status = umac_event_off_raw_tx_proc_events(fmac_dev_ctx,
							   rpu_msg);
		break;
	default:
		LOG_DBG("%s: Unhandled message type %d (len %d), dropping",
				      __func__,
				      rpu_msg->type,
				      rpu_msg->hdr.len);
		goto out;
	}

out:
	return status;
}
