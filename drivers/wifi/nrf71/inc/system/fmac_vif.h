/*
 * Copyright (c) 2024 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @brief Header containing virtual interface (VIF) specific declarations for
 * the FMAC IF Layer of the Wi-Fi driver.
 */

#ifndef __FMAC_VIF_H__
#define __FMAC_VIF_H__

#include <system/fmac_structs.h>

static inline bool nrf_wifi_fmac_is_ap_or_go(int if_type)
{
	return if_type == NRF_WIFI_IFTYPE_AP || if_type == NRF_WIFI_IFTYPE_P2P_GO;
}

int nrf_wifi_fmac_vif_check_if_limit(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
				     int if_type);

void nrf_wifi_fmac_vif_incr_if_type(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
				    int if_type);

void nrf_wifi_fmac_vif_decr_if_type(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
				    int if_type);

void nrf_wifi_fmac_vif_clear_ctx(void *fmac_dev_ctx,
				 unsigned char if_idx);

void nrf_wifi_fmac_vif_update_if_type(void *fmac_dev_ctx,
				      unsigned char if_idx,
				      int if_type);

unsigned int nrf_wifi_fmac_get_num_vifs(void *fmac_dev_ctx);

#endif /* __FMAC_VIF_H__ */
