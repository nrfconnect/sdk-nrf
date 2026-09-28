/*
 * Copyright (c) 2024 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @brief Header containing command specific declarations for the
 * system mode in the FMAC IF Layer of the Wi-Fi driver.
 */

#ifndef __FMAC_CMD_SYS_H__
#define __FMAC_CMD_SYS_H__

#include <common/fmac_cmd_common.h>

enum nrf_wifi_status
umac_cmd_sys_init(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx, unsigned int *rf_params_addr,
		  unsigned int vtf_buffer_start_address, struct nrf_wifi_data_config_params *config,
#ifdef CONFIG_NRF71_WIFI_LOW_POWER_SUPPORT
		  int sleep_type,
#endif /* CONFIG_NRF71_WIFI_LOW_POWER_SUPPORT */
		  unsigned int phy_calib, unsigned char op_band, bool beamforming,
		  struct nrf_wifi_tx_pwr_ctrl_params *tx_pwr_ctrl_params,
		  unsigned char *country_code);

enum nrf_wifi_status umac_cmd_sys_prog_stats_get(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
						  enum rpu_stats_type stats_type);

enum nrf_wifi_status umac_cmd_sys_clear_stats(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
					      enum rpu_stats_type stats_type);

enum nrf_wifi_status umac_cmd_sys_debug_stats_get(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
						  enum rpu_stats_type stats_type,
						  unsigned int stats_ctrl,
						  unsigned int periodic_count,
						  unsigned int periodic_interval);

enum nrf_wifi_status umac_cmd_sys_umac_int_stats_get(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx);

enum nrf_wifi_status umac_cmd_sys_he_ltf_gi(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
					    unsigned char he_ltf,
					    unsigned char he_gi,
					    unsigned char enabled);

enum nrf_wifi_status umac_cmd_sys_coding_type(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
					      unsigned char coding_type);

enum nrf_wifi_status umac_cmd_sys_lmac_tuning_params(
	struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx);
#endif /* __FMAC_CMD_SYS_H__ */
