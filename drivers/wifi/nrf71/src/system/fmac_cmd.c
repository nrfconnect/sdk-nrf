/*
 * Copyright (c) 2024 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @brief Header containing command specific declarations for the
 * system mode in the FMAC IF Layer of the Wi-Fi driver.
 */

#include <common/mem_mgmt.h>
#include <system/fmac_structs.h>
#include <system/fmac_cmd.h>
#include <common/util.h>
#include <common/wifi_ipc.h>
#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(wifi_nrf, CONFIG_NRF71_WIFI_LOG_LEVEL);

enum nrf_wifi_status umac_cmd_sys_init(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
				       unsigned int *rf_params_addr,
				       unsigned int vtf_buffer_start_address,
				       struct nrf_wifi_data_config_params *config,
#ifdef CONFIG_NRF71_WIFI_LOW_POWER_SUPPORT
				       int sleep_type,
#endif /* CONFIG_NRF71_WIFI_LOW_POWER_SUPPORT */
				       unsigned int phy_calib,
				       unsigned char op_band,
				       bool beamforming,
				       struct nrf_wifi_tx_pwr_ctrl_params *tx_pwr_ctrl_params,
				       unsigned char *country_code)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	struct host_rpu_msg *umac_cmd = NULL;
	struct nrf_wifi_cmd_sys_init *umac_cmd_data = NULL;
	unsigned int len = 0;
	struct nrf_wifi_sys_fmac_priv *sys_fpriv = NULL;

	sys_fpriv = wifi_fmac_priv(fmac_dev_ctx->fpriv);

	len = sizeof(*umac_cmd_data);

	umac_cmd = umac_cmd_alloc(fmac_dev_ctx,
				  NRF_WIFI_HOST_RPU_MSG_TYPE_SYSTEM,
				  len);

	if (!umac_cmd) {
		LOG_ERR("%s: umac_cmd_alloc failed",
				      __func__);
		goto out;
	}

	umac_cmd_data = (struct nrf_wifi_cmd_sys_init *)(umac_cmd->msg);

	umac_cmd_data->sys_head.cmd_event = NRF_WIFI_CMD_INIT;
	umac_cmd_data->sys_head.len = len;

	umac_cmd_data->sys_params.phy_calib = phy_calib;
	umac_cmd_data->sys_params.hw_bringup_time = HW_DELAY;
	umac_cmd_data->sys_params.sw_bringup_time = SW_DELAY;
	umac_cmd_data->sys_params.bcn_time_out = BCN_TIMEOUT;
	umac_cmd_data->sys_params.calib_sleep_clk = CALIB_SLEEP_CLOCK_ENABLE;
#ifdef CONFIG_NRF71_WIFI_LOW_POWER_SUPPORT
	umac_cmd_data->sys_params.sleep_enable = sleep_type;
#endif /* CONFIG_NRF71_WIFI_LOW_POWER_SUPPORT */

	umac_cmd_data->discon_timeout = CONFIG_NRF71_WIFI_AP_DEAD_DETECT_TIMEOUT;
#ifdef CONFIG_NRF71_WIFI_RPU_RECOVERY
	umac_cmd_data->watchdog_timer_val =
		(CONFIG_NRF71_WIFI_RPU_RECOVERY_PS_ACTIVE_TIMEOUT_MS) / 1000;
#else
	/* Disable watchdog */
	umac_cmd_data->watchdog_timer_val = 0xFFFFFF;
#endif /* CONFIG_NRF71_WIFI_RPU_RECOVERY */

	LOG_DBG("RPU LPM type: %s",
		umac_cmd_data->sys_params.sleep_enable == 2 ? "HW" :
		umac_cmd_data->sys_params.sleep_enable == 1 ? "SW" : "DISABLED");

#ifdef CONFIG_NRF71_WIFI_MGMT_BUFF_OFFLOAD
	umac_cmd_data->mgmt_buff_offload =  1;
	LOG_DBG("Management buffer offload enabled");
#endif /* CONFIG_NRF71_WIFI_MGMT_BUFF_OFFLOAD */
#ifdef CONFIG_NRF71_WIFI_KEEPALIVE_SUPPORT
	umac_cmd_data->keep_alive_enable = KEEP_ALIVE_ENABLED;
	umac_cmd_data->keep_alive_period = CONFIG_NRF71_WIFI_KEEPALIVE_PERIOD_S;
	LOG_DBG("Keepalive enabled with period %d",
				   umac_cmd_data->keep_alive_enable);
#endif /* CONFIG_NRF71_WIFI_KEEPALIVE_SUPPORT */

	nrf_wifi_mem_cpy(umac_cmd_data->rx_buf_pools,
			      sys_fpriv->rx_buf_pools,
			      sizeof(umac_cmd_data->rx_buf_pools));

	nrf_wifi_mem_cpy(&umac_cmd_data->data_config_params,
			      config,
			      sizeof(umac_cmd_data->data_config_params));

	umac_cmd_data->temp_vbat_config_params.temp_based_calib_en = NRF_WIFI_TEMP_CALIB_ENABLE;
	umac_cmd_data->temp_vbat_config_params.temp_calib_bitmap = NRF_WIFI_DEF_PHY_TEMP_CALIB;
	umac_cmd_data->temp_vbat_config_params.vbat_calibp_bitmap = NRF_WIFI_DEF_PHY_VBAT_CALIB;
	umac_cmd_data->temp_vbat_config_params.temp_vbat_mon_period = NRF_WIFI_TEMP_CALIB_PERIOD;
	umac_cmd_data->temp_vbat_config_params.vth_low = NRF_WIFI_VBAT_LOW;
	umac_cmd_data->temp_vbat_config_params.vth_hi = NRF_WIFI_VBAT_HIGH;
	umac_cmd_data->temp_vbat_config_params.temp_threshold = NRF_WIFI_TEMP_CALIB_THRESHOLD;
	umac_cmd_data->temp_vbat_config_params.vth_very_low = NRF_WIFI_VBAT_VERYLOW;

	umac_cmd_data->op_band = op_band;

	umac_cmd_data->sys_params.vtf_buffer_addr = vtf_buffer_start_address;

	nrf_wifi_mem_cpy(&umac_cmd_data->sys_params.rf_params_addr,
			      rf_params_addr,
			      sizeof(umac_cmd_data->sys_params.rf_params_addr));

	nrf_wifi_mem_cpy(&umac_cmd_data->sys_params.tx_pwr_ctrl_params,
			      tx_pwr_ctrl_params,
			      sizeof(umac_cmd_data->sys_params.tx_pwr_ctrl_params));


	nrf_wifi_mem_cpy(umac_cmd_data->country_code,
			      country_code,
			      NRF_WIFI_COUNTRY_CODE_LEN);

#ifdef CONFIG_NRF71_WIFI_RPU_EXTEND_TWT_SP
	 umac_cmd_data->feature_flags |= TWT_EXTEND_SP_EDCA;
#endif
#ifdef CONFIG_NRF71_WIFI_SCAN_DISABLE_DFS_CHANNELS
	umac_cmd_data->feature_flags |= DISABLE_DFS_CHANNELS;
#endif /* CONFIG_NRF71_WIFI_SCAN_DISABLE_DFS_CHANNELS */

#ifndef CONFIG_NRF71_WIFI_VHT_HT_FALLBACK
	umac_cmd_data->nrf_wifi_11ac_downgrade_disable = 1;
#endif /* CONFIG_NRF71_WIFI_VHT_HT_FALLBACK */

	if (!beamforming) {
		umac_cmd_data->disable_beamforming = 1;
	}

#if defined(CONFIG_NRF71_WIFI_PS_INTELLIGENT_EXIT)
	umac_cmd_data->ps_exit_strategy = INT_PS;
#else
	umac_cmd_data->ps_exit_strategy = EVERY_TIM;
#endif  /* CONFIG_NRF71_WIFI_PS_INTELLIGENT_EXIT */

	umac_cmd_data->display_scan_bss_limit = CONFIG_NRF71_WIFI_DISPLAY_SCAN_BSS_LIMIT;

#ifdef CONFIG_NRF71_WIFI_COEX_DISABLE_PRIORITY_WINDOW_FOR_SCAN
	umac_cmd_data->coex_disable_ptiwin_for_wifi_scan = 1;
#else
	umac_cmd_data->coex_disable_ptiwin_for_wifi_scan = 0;
#endif /* CONFIG_NRF71_WIFI_COEX_DISABLE_PRIORITY_WINDOW_FOR_SCAN */

#ifdef CONFIG_WIFI_MGMT_RAW_SCAN_RESULTS
	umac_cmd_data->raw_scan_enable = 1;
#else
	umac_cmd_data->raw_scan_enable = 0;
#endif /* CONFIG_WIFI_MGMT_RAW_SCAN_RESULTS */

	umac_cmd_data->max_ps_poll_fail_cnt = CONFIG_NRF71_WIFI_MAX_PS_POLL_FAIL_CNT;

	#ifdef CONFIG_NRF71_WIFI_RX_STBC_HT_SUPPORT
		umac_cmd_data->stbc_enable_in_ht = 1;
	#endif /* CONFIG_NRF71_WIFI_RX_STBC_HT_SUPPORT */

	#ifdef CONFIG_NRF71_WIFI_LDPC_HT
		umac_cmd_data->ldpc_config |= NRF_WIFI_LDPC_ENABLE_HT;
	#endif /* CONFIG_NRF71_WIFI_LDPC_HT */

	#ifdef CONFIG_NRF71_WIFI_LDPC_VHT
		umac_cmd_data->ldpc_config |= NRF_WIFI_LDPC_ENABLE_VHT;
	#endif /* CONFIG_NRF71_WIFI_LDPC_VHT */

	#ifdef CONFIG_NRF71_WIFI_LDPC_HE
		umac_cmd_data->ldpc_config |= NRF_WIFI_LDPC_ENABLE_HE;
	#endif /* CONFIG_NRF71_WIFI_LDPC_HE */

	#ifdef CONFIG_NRF71_WIFI_DYN_BW_SIGNALLING_SUPPORT
		umac_cmd_data->dbs_war_ctrl = 1;
	#endif /* CONFIG_NRF71_WIFI_DYN_BW_SIGNALLING_SUPPORT */

	#ifdef CONFIG_NRF71_WIFI_DYNAMIC_ED_SUPPORT
		umac_cmd_data->dynamic_ed = 1;
	#endif /* CONFIG_NRF71_WIFI_DYNAMIC_ED_SUPPORT */

#ifdef CONFIG_NRF71_WIFI_DISPLAY_SCAN_ABORT_ON_BSS_LIMIT
	umac_cmd_data->display_scan_abort_on_bss_limit = 1;
#endif /* CONFIG_NRF71_WIFI_DISPLAY_SCAN_ABORT_ON_BSS_LIMIT */

	status = nrf_wifi_ipc_cmd_send(fmac_dev_ctx,
				       umac_cmd,
				       (sizeof(*umac_cmd) + len));

out:
	return status;
}

enum nrf_wifi_status umac_cmd_sys_prog_stats_get(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
						  enum rpu_stats_type stats_type)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	struct host_rpu_msg *umac_cmd = NULL;
	struct nrf_wifi_cmd_get_stats *umac_cmd_data = NULL;
	int len = 0;

	len = sizeof(*umac_cmd_data);

	umac_cmd = umac_cmd_alloc(fmac_dev_ctx,
				  NRF_WIFI_HOST_RPU_MSG_TYPE_SYSTEM,
				  len);

	if (!umac_cmd) {
		LOG_ERR("%s: umac_cmd_alloc failed",
				      __func__);
		goto out;
	}

	umac_cmd_data = (struct nrf_wifi_cmd_get_stats *)(umac_cmd->msg);

	umac_cmd_data->sys_head.cmd_event = NRF_WIFI_CMD_GET_STATS;
	umac_cmd_data->sys_head.len = len;
	umac_cmd_data->stats_type = stats_type;

	status = nrf_wifi_ipc_cmd_send(fmac_dev_ctx,
				       umac_cmd,
				       (sizeof(*umac_cmd) + len));

out:
	return status;
}

enum nrf_wifi_status umac_cmd_sys_clear_stats(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
					      enum rpu_stats_type stats_type)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	struct host_rpu_msg *umac_cmd = NULL;
	struct nrf_wifi_cmd_clear_stats *umac_cmd_data = NULL;
	int len = 0;

	len = sizeof(*umac_cmd_data);

	umac_cmd = umac_cmd_alloc(fmac_dev_ctx,
				  NRF_WIFI_HOST_RPU_MSG_TYPE_SYSTEM,
				  len);

	if (!umac_cmd) {
		LOG_ERR("%s: umac_cmd_alloc failed",
				      __func__);
		goto out;
	}

	umac_cmd_data = (struct nrf_wifi_cmd_clear_stats *)(umac_cmd->msg);

	umac_cmd_data->sys_head.cmd_event = NRF_WIFI_CMD_CLEAR_STATS;
	umac_cmd_data->sys_head.len = len;
	umac_cmd_data->stats_type = stats_type;

	status = nrf_wifi_ipc_cmd_send(fmac_dev_ctx,
				       umac_cmd,
				       (sizeof(*umac_cmd) + len));

out:
	return status;
}

enum nrf_wifi_status umac_cmd_sys_debug_stats_get(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
						  enum rpu_stats_type stats_type,
						  unsigned int stats_ctrl,
						  unsigned int periodic_count,
						  unsigned int periodic_interval)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	struct host_rpu_msg *umac_cmd = NULL;
	struct nrf_wifi_umac_cmd_debug_stats *umac_cmd_data = NULL;
	int len = 0;

	len = sizeof(*umac_cmd_data);

	umac_cmd = umac_cmd_alloc(fmac_dev_ctx,
				  NRF_WIFI_HOST_RPU_MSG_TYPE_SYSTEM,
				  len);

	if (!umac_cmd) {
		LOG_ERR("%s: umac_cmd_alloc failed",
				      __func__);
		goto out;
	}

	umac_cmd_data = (struct nrf_wifi_umac_cmd_debug_stats *)(umac_cmd->msg);

	umac_cmd_data->sys_head.cmd_event = NRF_WIFI_CMD_DEBUG_STATS;
	umac_cmd_data->sys_head.len = len;
	umac_cmd_data->stats_type = stats_type;
	umac_cmd_data->periodic_stats_enable = periodic_count;
	umac_cmd_data->periodic_stats_interval = periodic_count ? periodic_interval : 0;
	umac_cmd_data->stats_ctrl = stats_ctrl;
	umac_cmd_data->stats_addr = 0;

	status = nrf_wifi_ipc_cmd_send(fmac_dev_ctx,
				       umac_cmd,
				       (sizeof(*umac_cmd) + len));

out:
	return status;
}

enum nrf_wifi_status umac_cmd_sys_umac_int_stats_get(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	struct host_rpu_msg *umac_cmd = NULL;
	struct nrf_wifi_sys_head *sys_head = NULL;
	int len = 0;

	len = sizeof(*sys_head);

	umac_cmd = umac_cmd_alloc(fmac_dev_ctx,
				  NRF_WIFI_HOST_RPU_MSG_TYPE_SYSTEM,
				  len);

	if (!umac_cmd) {
		LOG_ERR("%s: umac_cmd_alloc failed",
				      __func__);
		goto out;
	}

	sys_head = (struct nrf_wifi_sys_head *)(umac_cmd->msg);

	sys_head->cmd_event = NRF_WIFI_CMD_UMAC_INT_STATS;
	sys_head->len = len;

	status = nrf_wifi_ipc_cmd_send(fmac_dev_ctx,
				       umac_cmd,
				       (sizeof(*umac_cmd) + len));

out:
	return status;
}

enum nrf_wifi_status umac_cmd_sys_coding_type(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
					      unsigned char coding_type)
{
	struct host_rpu_msg *umac_cmd = NULL;
	struct nrf_wifi_cmd_coding_type_config *umac_cmd_data = NULL;
	int len = 0;
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;

	len = sizeof(*umac_cmd_data);

	umac_cmd = umac_cmd_alloc(fmac_dev_ctx,
				  NRF_WIFI_HOST_RPU_MSG_TYPE_SYSTEM,
				  len);

	if (!umac_cmd) {
		LOG_ERR("%s: umac_cmd_alloc failed",
				      __func__);
		goto out;
	}

	umac_cmd_data = (struct nrf_wifi_cmd_coding_type_config *)(umac_cmd->msg);

	umac_cmd_data->sys_head.cmd_event = NRF_WIFI_CMD_CODING_TYPE_CONFIG;
	umac_cmd_data->sys_head.len = len;
	umac_cmd_data->coding_type = coding_type;

	status = nrf_wifi_ipc_cmd_send(fmac_dev_ctx,
				       umac_cmd,
				       (sizeof(*umac_cmd) + len));

out:
	return status;
}

enum nrf_wifi_status umac_cmd_sys_he_ltf_gi(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
					    unsigned char he_ltf,
					    unsigned char he_gi,
					    unsigned char enabled)
{
	struct host_rpu_msg *umac_cmd = NULL;
	struct nrf_wifi_cmd_he_gi_ltf_config *umac_cmd_data = NULL;
	int len = 0;
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;

	len = sizeof(*umac_cmd_data);

	umac_cmd = umac_cmd_alloc(fmac_dev_ctx,
				  NRF_WIFI_HOST_RPU_MSG_TYPE_SYSTEM,
				  len);

	if (!umac_cmd) {
		LOG_ERR("%s: umac_cmd_alloc failed",
				      __func__);
		goto out;
	}

	umac_cmd_data = (struct nrf_wifi_cmd_he_gi_ltf_config *)(umac_cmd->msg);

	umac_cmd_data->sys_head.cmd_event = NRF_WIFI_CMD_HE_GI_LTF_CONFIG;
	umac_cmd_data->sys_head.len = len;

	if (enabled) {
		nrf_wifi_mem_cpy(&umac_cmd_data->he_ltf,
				      &he_ltf,
				      sizeof(he_ltf));
		nrf_wifi_mem_cpy(&umac_cmd_data->he_gi_type,
				      &he_gi,
				      sizeof(he_gi));
	}

	nrf_wifi_mem_cpy(&umac_cmd_data->enable,
			      &enabled,
			      sizeof(enabled));

	status = nrf_wifi_ipc_cmd_send(fmac_dev_ctx,
				       umac_cmd,
				       (sizeof(*umac_cmd) + len));
out:
	return status;
}
