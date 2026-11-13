/*
 * Copyright (c) 2024 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @brief File containing peer handling specific definitions for the
 * FMAC IF Layer of the Wi-Fi driver.
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/barrier.h>

#include <common/fw_if/nrf71_wifi_ctrl.h>
#include <common/mem_mgmt.h>
#include <common/util.h>
#include <system/fmac_peer.h>

LOG_MODULE_DECLARE(wifi_nrf, CONFIG_NRF71_WIFI_LOG_LEVEL);

BUILD_ASSERT(MAX_PEERS <= NRF_WIFI_MAX_SAP_CLIENTS,
	     "SoftAP pending frames bitmap has fewer slots than MAX_PEERS");

/* The UMAC shares host_rpu_umac_if_info with the host and reads the
 * per-client pending frames bitmap from it to build the TIM. Slot N
 * belongs to peer ID N.
 */
static volatile struct sap_pend_frames_bitmap *sap_pend_slot_get(int peer_id)
{
	volatile struct host_rpu_umac_if_info *umac_if_info =
		(volatile struct host_rpu_umac_if_info *)(uintptr_t)
		NRF_WICR->IPCCONFIG.SPAREMBOXADDR;

	if (!umac_if_info || peer_id < 0 || peer_id >= MAX_PEERS) {
		return NULL;
	}

	return &umac_if_info->sap_bitmap[peer_id];
}

static void sap_pend_slot_set(int peer_id, const unsigned char *mac_addr)
{
	volatile struct sap_pend_frames_bitmap *slot = sap_pend_slot_get(peer_id);
	int i;

	if (!slot) {
		return;
	}

	/* Never expose a new MAC address with a stale bitmap, or a stale MAC
	 * address with a set bitmap.
	 */
	slot->pend_frames_bitmap = 0;
	barrier_dmem_fence_full();

	for (i = 0; i < NRF_WIFI_ETH_ADDR_LEN; i++) {
		slot->mac_addr[i] = mac_addr ? mac_addr[i] : 0;
	}

	barrier_dmem_fence_full();
}

void nrf_wifi_fmac_peer_pend_bmp_set(int peer_id, unsigned char bmp)
{
	volatile struct sap_pend_frames_bitmap *slot = sap_pend_slot_get(peer_id);

	if (!slot) {
		return;
	}

	slot->pend_frames_bitmap = bmp;
	barrier_dmem_fence_full();
}

int nrf_wifi_fmac_peer_get_id(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
			      const unsigned char *mac_addr)
{
	int i;
	struct peers_info *peer;
	struct nrf_wifi_sys_fmac_dev_ctx *sys_dev_ctx = NULL;

	sys_dev_ctx = wifi_dev_priv(fmac_dev_ctx);

	if (nrf_wifi_util_is_multicast_addr(mac_addr)) {
		return MAX_PEERS;
	}

	for (i = 0; i < MAX_PEERS; i++) {
		peer = &sys_dev_ctx->tx_config.peers[i];
		if (peer->peer_id == -1) {
			continue;
		}

		if ((nrf_wifi_util_ether_addr_equal(mac_addr,
						    (void *)peer->ra_addr))) {
			return peer->peer_id;
		}
	}
	return -1;
}

int nrf_wifi_fmac_peer_add(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
			   unsigned char if_idx,
			   const unsigned char *mac_addr,
			   unsigned char is_legacy,
			   unsigned char qos_supported)
{
	int i;
	struct peers_info *peer;
	struct nrf_wifi_fmac_vif_ctx *vif_ctx = NULL;
	struct nrf_wifi_sys_fmac_dev_ctx *sys_dev_ctx = NULL;

	sys_dev_ctx = wifi_dev_priv(fmac_dev_ctx);

	vif_ctx = sys_dev_ctx->vif_ctx[if_idx];

	if (nrf_wifi_util_is_multicast_addr(mac_addr)
	    && (vif_ctx->if_type == NRF_WIFI_IFTYPE_AP)) {

		sys_dev_ctx->tx_config.peers[MAX_PEERS].if_idx = if_idx;
		sys_dev_ctx->tx_config.peers[MAX_PEERS].peer_id = MAX_PEERS;
		sys_dev_ctx->tx_config.peers[MAX_PEERS].is_legacy = 1;


		return MAX_PEERS;
	}

	for (i = 0; i < MAX_PEERS; i++) {
		peer = &sys_dev_ctx->tx_config.peers[i];

		if (peer->peer_id == -1) {
			nrf_wifi_mem_cpy(peer->ra_addr,
					      mac_addr,
					      NRF_WIFI_ETH_ADDR_LEN);
			peer->if_idx = if_idx;
			peer->peer_id = i;
			peer->is_legacy = is_legacy;
			peer->qos_supported = qos_supported;
			sys_dnode_init(&peer->wakeup_node);

			if (vif_ctx->if_type == NRF_WIFI_IFTYPE_AP) {
				sap_pend_slot_set(i, peer->ra_addr);
			}

			return i;
		}
	}
	LOG_ERR("%s: Failed !! No Space Available",
			      __func__);

	return -1;
}


void nrf_wifi_fmac_peer_remove(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
			       unsigned char if_idx,
			       int peer_id)
{
	struct peers_info *peer;
	struct nrf_wifi_fmac_vif_ctx *vif_ctx = NULL;
	struct nrf_wifi_sys_fmac_dev_ctx *sys_dev_ctx = NULL;

	if (peer_id == -1 || peer_id >= MAX_PEERS) {
		return;
	}

	sys_dev_ctx = wifi_dev_priv(fmac_dev_ctx);

	vif_ctx = sys_dev_ctx->vif_ctx[if_idx];
	peer = &sys_dev_ctx->tx_config.peers[peer_id];

	if (!peer || peer->peer_id == -1 || peer->peer_id >= MAX_PEERS ||
	    peer->if_idx != if_idx) {
		return;
	}

	if (vif_ctx->if_type == NRF_WIFI_IFTYPE_AP) {
		sap_pend_slot_set(peer_id, NULL);
	}

	/* The TX path walks wakeup_client_q under tx_lock, which only exists
	 * once TX is initialized.
	 */
	if (sys_dev_ctx->tx_config.tx_inited) {
		k_mutex_lock(&sys_dev_ctx->tx_config.tx_lock, K_FOREVER);
	}

	if (sys_dnode_is_linked(&peer->wakeup_node)) {
		sys_dlist_remove(&peer->wakeup_node);
	}

	nrf_wifi_mem_set(peer,
			      0x0,
			      sizeof(struct peers_info));
	peer->peer_id = -1;

	if (sys_dev_ctx->tx_config.tx_inited) {
		k_mutex_unlock(&sys_dev_ctx->tx_config.tx_lock);
	}
}


void nrf_wifi_fmac_peers_flush(struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx,
			       unsigned char if_idx)
{
}
