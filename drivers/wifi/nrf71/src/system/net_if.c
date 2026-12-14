/*
 * Copyright (c) 2024 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @brief File containing netowrk stack interface specific definitions for the
 * Zephyr OS layer of the Wi-Fi driver.
 */

#include <common/mem_mgmt.h>
#include <common/nbuf_mgmt.h>
#include <stdlib.h>

#ifdef CONFIG_NRF71_WIFI_RANDOM_MAC_ADDRESS
#include <zephyr/random/random.h>
#endif

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(wifi_nrf, CONFIG_NRF71_WIFI_LOG_LEVEL);

#include <zephyr/net/conn_mgr_monitor.h>
#include <zephyr/sys/byteorder.h>
#include <zephyr/sys/reboot.h>

#include <net_private.h>

#include <common/util.h>
#include <common/wifi_ipc.h>
#include <system/fmac_peer.h>
#include <system/fmac_tx.h>
#include <system/core.h>
#include <system/coex_notify.h>
#include <system/wpa_supp_if.h>
#include <system/net_if.h>
#include <common/mac_addr.h>
#include <system/wifi_pm.h>
#include <drivers/wifi/nrf71/nrf71_wifi.h>

void nrf_wifi_set_iface_event_handler(void *os_vif_ctx,
						struct nrf_wifi_umac_event_set_interface *event,
						unsigned int event_len)
{
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = NULL;

	if (!os_vif_ctx) {
		LOG_ERR("%s: Invalid parameters",
			__func__);
		goto out;
	}

	if (!event) {
		LOG_ERR("%s: event is NULL",
			__func__);
		goto out;
	}

	(void)event_len;

	vif_ctx_zep = os_vif_ctx;

	vif_ctx_zep->set_if_event_received = true;
	vif_ctx_zep->set_if_status = event->return_value;

out:
	return;
}

#ifdef CONFIG_NRF71_WIFI_RPU_RECOVERY
static void nrf_wifi_rpu_recovery_work_handler(struct k_work *work)
{
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = CONTAINER_OF(work,
								struct nrf_wifi_vif_ctx_zep,
								nrf_wifi_rpu_recovery_work);
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = NULL;
	struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx = NULL;
	int ret;

	if (!vif_ctx_zep) {
		LOG_ERR("%s: vif_ctx_zep is NULL", __func__);
		return;
	}

	if (!vif_ctx_zep->zep_net_if_ctx) {
		LOG_ERR("%s: zep_net_if_ctx is NULL", __func__);
		return;
	}

	rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;
	if (!rpu_ctx_zep || !rpu_ctx_zep->rpu_ctx) {
		LOG_ERR("%s: rpu_ctx_zep is NULL", __func__);
		return;
	}

	fmac_dev_ctx = rpu_ctx_zep->rpu_ctx;
	if (!fmac_dev_ctx) {
		LOG_ERR("%s: fmac_dev_ctx is NULL", __func__);
		return;
	}

	if (!nrf_wifi_ipc_is_open(fmac_dev_ctx)) {
		LOG_ERR("%s: host-RPU transport not open", __func__);
		return;
	}

	if (rpu_ctx_zep->rpu_recovery_in_progress) {
#ifdef CONFIG_NRF71_WIFI_RPU_RECOVERY_DEBUG
		LOG_ERR("%s: RPU recovery already in progress", __func__);
#else
		LOG_DBG("%s: RPU recovery already in progress", __func__);
#endif
		return;
	}

	if (!sys_timepoint_expired(rpu_ctx_zep->rpu_recovery_quiet_end)) {
#ifdef CONFIG_NRF71_WIFI_RPU_RECOVERY_DEBUG
		LOG_ERR("%s: In quiet period, ignoring", __func__);
#else
		LOG_DBG("%s: In quiet period, ignoring", __func__);
#endif
		return;
	}

#ifdef CONFIG_NRF71_WIFI_RPU_RECOVERY_DEBUG
	LOG_ERR("%s: Starting RPU recovery", __func__);
#else
	LOG_DBG("%s: Starting RPU recovery", __func__);
#endif
	k_mutex_lock(&rpu_ctx_zep->rpu_lock, K_FOREVER);
#if CONFIG_NRF71_WIFI_RPU_RECOVERY_MAX_RETRIES > 0
	if (sys_timepoint_expired(rpu_ctx_zep->rpu_recovery_retry_window_end)) {
		rpu_ctx_zep->rpu_recovery_retries = 0;
	}
	if (rpu_ctx_zep->rpu_recovery_retries >= CONFIG_NRF71_WIFI_RPU_RECOVERY_MAX_RETRIES) {
		LOG_ERR("%s: Maximum recovery retries reached, rebooting system", __func__);
		sys_reboot(SYS_REBOOT_COLD);
	}
	rpu_ctx_zep->rpu_recovery_retries++;
#endif
	rpu_ctx_zep->rpu_recovery_in_progress = true;
	rpu_ctx_zep->wdt_irq_received += fmac_dev_ctx->wdt_irq_recd;
	rpu_ctx_zep->wdt_irq_ignored += fmac_dev_ctx->wdt_irq_ignored;
#ifdef CONFIG_NRF71_WIFI_RPU_RECOVERY_DEBUG
	LOG_ERR("%s: Bringing the interface down", __func__);
#else
	LOG_DBG("%s: Bringing the interface down", __func__);
#endif
	/* This indirectly does a cold-boot of RPU */
	ret = net_if_down(vif_ctx_zep->zep_net_if_ctx);
	if (ret) {
		rpu_ctx_zep->rpu_recovery_failure++;
		LOG_ERR("%s: net_if_down failed: %d", __func__, ret);
		/* Continue with the recovery */
	} else {
		rpu_ctx_zep->rpu_recovery_success++;
	}
	/* Continue recovery process after delay without blocking system workqueue.
	 * Mutex is released in the next phase.
	 */
	k_work_reschedule(&vif_ctx_zep->nrf_wifi_rpu_recovery_bringup_work,
			  K_MSEC(CONFIG_NRF71_WIFI_RPU_RECOVERY_PROPAGATION_DELAY_MS));
}

static void nrf_wifi_rpu_recovery_bringup_work_handler(struct k_work *work)
{
	struct k_work_delayable *dwork = k_work_delayable_from_work(work);
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = CONTAINER_OF(dwork,
							struct nrf_wifi_vif_ctx_zep,
							nrf_wifi_rpu_recovery_bringup_work);
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;
	int ret;

#ifdef CONFIG_NRF71_WIFI_RPU_RECOVERY_DEBUG
	LOG_ERR("%s: Bringing the interface up", __func__);
#else
	LOG_DBG("%s: Bringing the interface up", __func__);
#endif
	ret = net_if_up(vif_ctx_zep->zep_net_if_ctx);
	if (ret) {
		LOG_ERR("%s: net_if_up failed: %d", __func__, ret);
	}
	rpu_ctx_zep->rpu_recovery_in_progress = false;
	rpu_ctx_zep->rpu_recovery_quiet_end =
		sys_timepoint_calc(K_MSEC(CONFIG_NRF71_WIFI_RPU_RECOVERY_QUIET_PERIOD_MS));
	rpu_ctx_zep->rpu_recovery_retry_window_end =
		sys_timepoint_calc(K_SECONDS(CONFIG_NRF71_WIFI_RPU_RECOVERY_RETRY_WINDOW_S));
	k_mutex_unlock(&rpu_ctx_zep->rpu_lock);
#ifdef CONFIG_NRF71_WIFI_RPU_RECOVERY_DEBUG
	LOG_ERR("%s: RPU recovery done", __func__);
#else
	LOG_DBG("%s: RPU recovery done", __func__);
#endif
}

void nrf_wifi_rpu_recovery_cb(void *vif_ctx_handle,
		void *event_data,
		unsigned int event_len)
{
	struct nrf_wifi_fmac_vif_ctx *vif_ctx = vif_ctx_handle;
	struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx = NULL;
	struct nrf_wifi_sys_fmac_dev_ctx *sys_dev_ctx = NULL;
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = NULL;
	struct nrf_wifi_ctx_zep *rpu_ctx_zep;

	if (!vif_ctx) {
		LOG_ERR("%s: vif_ctx is NULL",
			__func__);
		goto out;
	}

	fmac_dev_ctx = vif_ctx->fmac_dev_ctx;
	sys_dev_ctx = wifi_dev_priv(fmac_dev_ctx);
	if (!sys_dev_ctx) {
		LOG_ERR("%s: sys_dev_ctx is NULL",
			__func__);
		goto out;
	}

	vif_ctx_zep = vif_ctx->os_vif_ctx;
	(void)event_data;

	if (!vif_ctx_zep || vif_ctx_zep->if_op_state != NRF_WIFI_FMAC_IF_OP_STATE_UP) {
		goto out;
	}
	rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;
	if (!rpu_ctx_zep || rpu_ctx_zep->rpu_ctx != fmac_dev_ctx ||
	    rpu_ctx_zep->rpu_recovery_in_progress) {
		goto out;
	}

	k_work_submit(&vif_ctx_zep->nrf_wifi_rpu_recovery_work);
out:
	return;
}
#endif /* CONFIG_NRF71_WIFI_RPU_RECOVERY */

#ifdef CONFIG_NRF71_WIFI_DATA_TX
static void nrf_wifi_net_iface_work_handler(struct k_work *work)
{
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = CONTAINER_OF(work,
								struct nrf_wifi_vif_ctx_zep,
								nrf_wifi_net_iface_work);
	bool operational;

	if (!vif_ctx_zep) {
		LOG_ERR("%s: vif_ctx_zep is NULL", __func__);
		return;
	}

	if (!vif_ctx_zep->zep_net_if_ctx) {
		LOG_ERR("%s: zep_net_if_ctx is NULL", __func__);
		return;
	}

	/* The FMAC device context this reads through is freed under vif_lock,
	 * so hold it for the decision. Release it before touching the net_if:
	 * net_if_down() holds the iface lock across nrf_wifi_if_stop_zep(),
	 * which takes vif_lock, so keeping both here would invert that order.
	 */
	k_mutex_lock(&vif_ctx_zep->vif_lock, K_FOREVER);
	operational = nrf_wifi_iface_operational(vif_ctx_zep);
	k_mutex_unlock(&vif_ctx_zep->vif_lock);

	if (operational) {
		net_if_dormant_off(vif_ctx_zep->zep_net_if_ctx);
	} else {
		net_if_dormant_on(vif_ctx_zep->zep_net_if_ctx);
	}
}

void nrf_wifi_if_rx_frm(void *os_vif_ctx, void *frm)
{
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = os_vif_ctx;
	struct net_if *iface = vif_ctx_zep->zep_net_if_ctx;
	struct net_pkt *pkt;
	int status;
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;
	struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx = rpu_ctx_zep->rpu_ctx;
	struct nrf_wifi_sys_fmac_dev_ctx *sys_dev_ctx = NULL;
	struct rpu_host_stats *host_stats = NULL;

	sys_dev_ctx = wifi_dev_priv(fmac_dev_ctx);
	host_stats = &sys_dev_ctx->host_stats;
	host_stats->total_rx_pkts++;

	pkt = nrf_wifi_net_pkt_from_nbuf(iface, frm);
	if (!pkt) {
		LOG_DBG("Failed to allocate net_pkt");
		host_stats->total_rx_drop_pkts++;
		return;
	}

#ifdef CONFIG_NRF71_WIFI_TCP_IP_CHKSUM_OFFLOAD_SUPPORT
	if (nrf_wifi_fmac_tcp_ip_chksum_offload_ok(nrf_wifi_get_fmac_vif_ctx(vif_ctx_zep))) {
		net_pkt_set_chksum_done(pkt, true);
	}
#endif /* CONFIG_NRF71_WIFI_TCP_IP_CHKSUM_OFFLOAD_SUPPORT */

	status = net_recv_data(iface, pkt);

	if (status < 0) {
		LOG_DBG("RCV Packet dropped by NET stack: %d", status);
		host_stats->total_rx_drop_pkts++;
		net_pkt_unref(pkt);
	}
}

enum nrf_wifi_status nrf_wifi_if_carr_state_chg(void *os_vif_ctx,
						enum nrf_wifi_fmac_if_carr_state carr_state)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = NULL;

	if (!os_vif_ctx) {
		LOG_ERR("%s: Invalid parameters",
			__func__);
		goto out;
	}

	vif_ctx_zep = os_vif_ctx;

	vif_ctx_zep->if_carr_state = carr_state;

	LOG_DBG("%s: Carrier state: %d", __func__, carr_state);

	nrf_wifi_refresh_oper_state(vif_ctx_zep);

	status = NRF_WIFI_STATUS_SUCCESS;

out:
	return status;
}

static bool is_eapol(struct net_pkt *pkt)
{
	struct net_eth_hdr *hdr;
	uint16_t ethertype;

	hdr = NET_ETH_HDR(pkt);
	ethertype = net_ntohs(hdr->type);

	return ethertype == NET_ETH_PTYPE_EAPOL;
}
#endif /* CONFIG_NRF71_WIFI_DATA_TX */

#if defined(CONFIG_NRF71_WIFI_MONITOR_SUPPORT) || defined(CONFIG_NRF71_WIFI_PROMISCUOUS_SUPPORT)
void nrf_wifi_if_sniffer_rx_frm(void *os_vif_ctx, void *frm,
				struct raw_rx_pkt_header *raw_rx_hdr,
				bool pkt_free)
{
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = os_vif_ctx;
	struct net_if *iface = vif_ctx_zep->zep_net_if_ctx;
	struct net_pkt *pkt;
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;
	struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx = rpu_ctx_zep->rpu_ctx;
	struct nrf_wifi_sys_fmac_dev_ctx *sys_dev_ctx = NULL;
	int ret;

	sys_dev_ctx = wifi_dev_priv(fmac_dev_ctx);

	pkt = nrf_wifi_net_raw_pkt_from_nbuf(iface, frm, sizeof(struct raw_rx_pkt_header),
				    raw_rx_hdr,
				    pkt_free);
	if (!pkt) {
		LOG_DBG("Failed to allocate net_pkt");
		return;
	}

	net_capture_pkt(iface, pkt);

	ret = net_recv_data(iface, pkt);
	if (ret < 0) {
		LOG_DBG("RCV Packet dropped by NET stack: %d", ret);
		net_pkt_unref(pkt);
	}
}
#endif /* CONFIG_NRF71_WIFI_MONITOR_SUPPORT || CONFIG_NRF71_WIFI_PROMISCUOUS_SUPPORT */

enum ethernet_hw_caps nrf_wifi_if_caps_get(const struct device *dev,
					   struct net_if *iface __unused)
{
	enum ethernet_hw_caps caps = (ETHERNET_LINK_10BASE |
			ETHERNET_LINK_100BASE | ETHERNET_LINK_1000BASE);

#ifdef CONFIG_NRF71_WIFI_TCP_IP_CHKSUM_OFFLOAD_SUPPORT
	if (nrf_wifi_fmac_tcp_ip_chksum_offload_ok(nrf_wifi_get_fmac_vif_ctx(dev->data))) {
		caps |= ETHERNET_HW_TX_CHKSUM_OFFLOAD |
			ETHERNET_HW_RX_CHKSUM_OFFLOAD;
	}
#endif /* CONFIG_NRF71_WIFI_TCP_IP_CHKSUM_OFFLOAD_SUPPORT */

#ifdef CONFIG_NRF71_WIFI_TX_INJECTION_SUPPORT
	caps |= ETHERNET_TXINJECTION_MODE;
#endif
#ifdef CONFIG_NRF71_WIFI_PROMISCUOUS_SUPPORT
	caps |= ETHERNET_PROMISC_MODE;
#endif
#ifdef CONFIG_NRF71_WIFI_STA_SUPPORT
	caps |= ETHERNET_HW_FILTERING;
#endif
	return caps;
}

#if defined(CONFIG_NRF71_WIFI_DATA_TX) && defined(CONFIG_NRF71_WIFI_STA_SUPPORT)
static struct tx_token_stats *tx_token_stats_get(struct nrf_wifi_sys_fmac_dev_ctx *sys_dev_ctx)
{
	return sys_dev_ctx ? &sys_dev_ctx->tx_config.token_stats : NULL;
}

#define TX_TOKEN_STAT_INC(_sys_dev_ctx, _field)                                             \
	do {                                                                                \
		struct tx_token_stats *_ts = tx_token_stats_get(_sys_dev_ctx);              \
		if (_ts != NULL) {                                                          \
			_ts->_field++;                                                      \
		}                                                                           \
	} while (false)
#else
#define TX_TOKEN_STAT_INC(_sys_dev_ctx, _field) ((void)0)
#endif /* CONFIG_NRF71_WIFI_DATA_TX && CONFIG_NRF71_WIFI_STA_SUPPORT */

int nrf_wifi_if_send(const struct device *dev,
		     struct net_pkt *pkt)
{
	int ret = -EINVAL;
#ifdef CONFIG_NRF71_WIFI_DATA_TX
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = NULL;
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = NULL;
	struct nrf_wifi_sys_fmac_dev_ctx *sys_dev_ctx = NULL;
	struct nrf_wifi_fmac_vif_ctx *fmac_vif_ctx = NULL;
	struct rpu_host_stats *host_stats = NULL;
	void *nbuf = NULL;
	bool locked = false;
	unsigned char *ra = NULL;
	int peer_id = -1;
	bool authorized;
	bool tkip;

	if (!dev || !pkt) {
		LOG_ERR("%s: vif_ctx_zep is NULL", __func__);
		goto out;
	}

	vif_ctx_zep = dev->data;

	if (!vif_ctx_zep) {
		LOG_ERR("%s: vif_ctx_zep is NULL", __func__);
		goto out;
	}

	/* Allocate packet before locking mutex (blocks until allocation success) */
	tkip = nrf_wifi_fmac_tkip_in_use(nrf_wifi_get_fmac_vif_ctx(vif_ctx_zep));
	nbuf = nrf_wifi_net_pkt_to_nbuf(pkt, tkip);

	ret = k_mutex_lock(&vif_ctx_zep->vif_lock, K_FOREVER);
	if (ret != 0) {
		LOG_ERR("%s: Failed to lock vif_lock", __func__);
		goto drop;
	}
	locked = true;

	rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;
	if (!rpu_ctx_zep || !rpu_ctx_zep->rpu_ctx) {
		goto drop;
	}

	sys_dev_ctx = wifi_dev_priv(rpu_ctx_zep->rpu_ctx);
	host_stats = &sys_dev_ctx->host_stats;

	TX_TOKEN_STAT_INC(sys_dev_ctx, if_send_calls);

	if (nbuf == NULL) {
		LOG_ERR("%s: allocation failed", __func__);
		ret = -ENOMEM;
		TX_TOKEN_STAT_INC(sys_dev_ctx, if_drop_no_nbuf);
		goto drop;
	}

#ifdef CONFIG_NRF71_WIFI_TX_INJECTION_SUPPORT
	/*
	 * Check for raw TX magic number in both byte orders:
	 * - Little-endian: programmatic API stores native uint32_t
	 * - Big-endian: shell hex input "12345678" stores bytes 0x12,0x34,0x56,0x78
	 */
	if (sys_get_le32(pkt->frags->data) == NRF_WIFI_MAGIC_NUM_RAWTX ||
	    sys_get_be32(pkt->frags->data) == NRF_WIFI_MAGIC_NUM_RAWTX) {
		if (vif_ctx_zep->if_carr_state != NRF_WIFI_FMAC_IF_CARR_STATE_ON) {
			goto drop;
		}

		ret = nrf_wifi_fmac_start_rawpkt_xmit(rpu_ctx_zep->rpu_ctx,
						      vif_ctx_zep->vif_idx,
						      nbuf);
	} else {
#endif /* CONFIG_NRF71_WIFI_TX_INJECTION_SUPPORT */

		fmac_vif_ctx = nrf_wifi_get_fmac_vif_ctx(vif_ctx_zep);
		if (!fmac_vif_ctx) {
			ret = -ENETDOWN;
			goto drop;
		}

		ra = nrf_wifi_util_get_ra(fmac_vif_ctx, nbuf);
		peer_id = nrf_wifi_fmac_peer_get_id(rpu_ctx_zep->rpu_ctx, ra);
		if (peer_id == -1) {
			/* TODO: Make this an error once we fix ping_work sending packets despite
			 * the interface being dormant
			 */
#if CONFIG_NRF71_WIFI_LOG_LEVEL >= LOG_LEVEL_DBG
			char ra_buf[18] = {0};

			LOG_DBG("%s: Got packet for unknown PEER: %s", __func__,
				net_sprint_ll_addr_buf(ra, NET_ETH_ADDR_LEN, ra_buf,
						       sizeof(ra_buf)));
#endif
			TX_TOKEN_STAT_INC(sys_dev_ctx, if_drop_unknown_peer);
			goto drop;
		}

		/* Use authorized from vif_ctx_zep for STA mode, or per-peer for AP/GO */
		if (vif_ctx_zep->if_type == NRF_WIFI_IFTYPE_STATION) {
			authorized = vif_ctx_zep->authorized;
		} else if (peer_id != MAX_PEERS) {
			authorized = sys_dev_ctx->tx_config.peers[peer_id].authorized;
		} else {
			/* non-STA modes always allow group frames */
			authorized = true;
		}

		if ((vif_ctx_zep->if_carr_state != NRF_WIFI_FMAC_IF_CARR_STATE_ON) ||
		    (!authorized && !is_eapol(pkt))) {
			LOG_DBG("%s: carrier state: %d, authorized: %d, is_eapol: %d",
				__func__, vif_ctx_zep->if_carr_state, authorized, is_eapol(pkt));
			ret = -EPERM;
			TX_TOKEN_STAT_INC(sys_dev_ctx, if_drop_not_ready);
			goto drop;
		}
		ret = nrf_wifi_fmac_start_xmit(rpu_ctx_zep->rpu_ctx,
					       vif_ctx_zep->vif_idx,
					       nbuf);
#ifdef CONFIG_NRF71_WIFI_TX_INJECTION_SUPPORT
	}
#endif /* CONFIG_NRF71_WIFI_TX_INJECTION_SUPPORT */
	if (ret == NRF_WIFI_STATUS_FAIL) {
		/* FMAC API takes care of freeing the nbuf */
		host_stats->total_tx_drop_pkts++;
		TX_TOKEN_STAT_INC(sys_dev_ctx, if_drop_fmac_fail);
		/* Could be many reasons, but likely no space in the queue */
		ret = -ENOBUFS;
	} else {
		/* nrf_wifi_fmac_start_xmit() reports both "sent to the RPU" and
		 * "queued in the host" as success, so this only tracks that the
		 * packet was accepted.
		 */
		TX_TOKEN_STAT_INC(sys_dev_ctx, if_send_accepted);
	}
	goto unlock;
drop:
	if (host_stats != NULL) {
		host_stats->total_tx_drop_pkts++;
	}
	if (nbuf != NULL) {
		nrf_wifi_nbuf_free(nbuf);
	}
unlock:
	if (locked) {
		k_mutex_unlock(&vif_ctx_zep->vif_lock);
	}
#else
	ARG_UNUSED(dev);
	ARG_UNUSED(pkt);
	goto out;
#endif /* CONFIG_NRF71_WIFI_DATA_TX */

out:
	return ret;
}

int nrf_wifi_wpa_tx_control_port(void *if_priv, const unsigned char *dest, unsigned short proto,
				 const unsigned char *buf, size_t len, int no_encrypt)
{
	int ret = -EINVAL;
#ifdef CONFIG_NRF71_WIFI_DATA_TX
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = if_priv;
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = NULL;
	struct nrf_wifi_sys_fmac_dev_ctx *sys_dev_ctx = NULL;
	struct rpu_host_stats *host_stats = NULL;
	struct net_linkaddr *link_addr = NULL;
	struct net_if *iface = NULL;
	struct net_eth_hdr eth_hdr;
	struct net_pkt *pkt = NULL;
	void *nbuf = NULL;
	bool locked = false;
	bool tkip;

	ARG_UNUSED(no_encrypt);

	if (!vif_ctx_zep || !dest || !buf) {
		LOG_ERR("%s: Invalid params", __func__);
		goto out;
	}

	iface = vif_ctx_zep->zep_net_if_ctx;
	if (!iface) {
		LOG_ERR("%s: iface is NULL", __func__);
		goto out;
	}

	link_addr = net_if_get_link_addr(iface);

	/* Build the Ethernet frame and hand it straight to the FMAC TX path.
	 * This bypasses the networking stack so the 4-way handshake is not
	 * gated by the interface dormant state.
	 */
	pkt = net_pkt_alloc_with_buffer(iface, sizeof(struct net_eth_hdr) + len,
					NET_AF_UNSPEC, 0, K_MSEC(100));
	if (!pkt) {
		LOG_ERR("%s: Failed to allocate net_pkt", __func__);
		ret = -ENOMEM;
		goto out;
	}

	memcpy(eth_hdr.dst.addr, dest, sizeof(eth_hdr.dst.addr));
	memcpy(eth_hdr.src.addr, link_addr->addr, sizeof(eth_hdr.src.addr));
	eth_hdr.type = net_htons(proto);

	if (net_pkt_write(pkt, &eth_hdr, sizeof(eth_hdr)) ||
	    net_pkt_write(pkt, buf, len)) {
		LOG_ERR("%s: Failed to write EAPOL frame", __func__);
		net_pkt_unref(pkt);
		ret = -ENOBUFS;
		goto out;
	}

	net_pkt_cursor_init(pkt);

	tkip = nrf_wifi_fmac_tkip_in_use(nrf_wifi_get_fmac_vif_ctx(vif_ctx_zep));
	nbuf = nrf_wifi_net_pkt_to_nbuf(pkt, tkip);
	net_pkt_unref(pkt);
	if (!nbuf) {
		LOG_ERR("%s: nbuf allocation failed", __func__);
		ret = -ENOMEM;
		goto out;
	}

	ret = k_mutex_lock(&vif_ctx_zep->vif_lock, K_FOREVER);
	if (ret != 0) {
		LOG_ERR("%s: Failed to lock vif_lock", __func__);
		goto drop;
	}
	locked = true;

	rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;
	if (!rpu_ctx_zep || !rpu_ctx_zep->rpu_ctx) {
		ret = -ENODEV;
		goto drop;
	}

	sys_dev_ctx = wifi_dev_priv(rpu_ctx_zep->rpu_ctx);
	host_stats = &sys_dev_ctx->host_stats;

	if (vif_ctx_zep->if_carr_state != NRF_WIFI_FMAC_IF_CARR_STATE_ON) {
		LOG_DBG("%s: Carrier not ON, dropping EAPOL frame", __func__);
		ret = -ENETDOWN;
		goto drop;
	}

	ret = nrf_wifi_fmac_start_xmit(rpu_ctx_zep->rpu_ctx, vif_ctx_zep->vif_idx, nbuf);
	/* FMAC owns the nbuf from here on (and frees it on failure) */
	nbuf = NULL;
	if (ret == NRF_WIFI_STATUS_FAIL) {
		host_stats->total_tx_drop_pkts++;
		ret = -ENOBUFS;
		goto unlock;
	}

	ret = 0;
	goto unlock;
drop:
	if (host_stats != NULL) {
		host_stats->total_tx_drop_pkts++;
	}
	if (nbuf != NULL) {
		nrf_wifi_nbuf_free(nbuf);
	}
unlock:
	if (locked) {
		k_mutex_unlock(&vif_ctx_zep->vif_lock);
	}
out:
#else
	ARG_UNUSED(if_priv);
	ARG_UNUSED(dest);
	ARG_UNUSED(proto);
	ARG_UNUSED(buf);
	ARG_UNUSED(len);
	ARG_UNUSED(no_encrypt);
#endif /* CONFIG_NRF71_WIFI_DATA_TX */

	return ret;
}

#ifdef CONFIG_NRF71_WIFI_STA_SUPPORT
/* The caller holds vif_lock and has checked that the RPU context exists. */
static int nrf_wifi_mcast_filter_set(struct nrf_wifi_vif_ctx_zep *vif_ctx_zep,
				     const struct net_eth_addr *mac_addr, bool add)
{
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;
	struct nrf_wifi_umac_mcast_cfg mcast_info = { 0 };
	enum nrf_wifi_status status;

	mcast_info.type = add ? MCAST_ADDR_ADD : MCAST_ADDR_DEL;
	memcpy(mcast_info.mac_addr, mac_addr->addr, NRF_WIFI_ETH_ADDR_LEN);

	status = nrf_wifi_sys_fmac_set_mcast_addr(rpu_ctx_zep->rpu_ctx, vif_ctx_zep->vif_idx,
						  &mcast_info);
	if (status != NRF_WIFI_STATUS_SUCCESS) {
		char mac_string_buf[sizeof("xx:xx:xx:xx:xx:xx")];

		LOG_ERR("%s: Failed to %s multicast filter %s", __func__, add ? "add" : "remove",
			net_sprint_ll_addr_buf(mac_addr->addr, WIFI_MAC_ADDR_LEN,
					       mac_string_buf, sizeof(mac_string_buf)));
		return -EIO;
	}

	return 0;
}

static void nrf_wifi_mcast_replay_cb(struct net_if *iface __unused,
				     const struct net_eth_mcast_addr *maddr, void *user_data)
{
	/* A failure is logged by the helper, the remaining groups are still programmed. */
	(void)nrf_wifi_mcast_filter_set(user_data, &maddr->addr, true);
}

static int nrf_wifi_bcast_tim_vif_get(struct net_if *iface,
				      struct nrf_wifi_vif_ctx_zep **vif_ctx_zep)
{
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = &rpu_drv_priv_zep.rpu_ctx_zep;

	if (!iface) {
		return -EINVAL;
	}

	if (!rpu_ctx_zep->rpu_ctx) {
		return -ENODEV;
	}

	for (int i = 0; i < ARRAY_SIZE(rpu_ctx_zep->vif_ctx_zep); i++) {
		struct nrf_wifi_vif_ctx_zep *vif = &rpu_ctx_zep->vif_ctx_zep[i];

		if (vif->zep_net_if_ctx != iface) {
			continue;
		}

		if (vif->if_type != NRF_WIFI_IFTYPE_STATION) {
			return -EINVAL;
		}

		if (vif->if_op_state != NRF_WIFI_FMAC_IF_OP_STATE_UP) {
			return -ENODEV;
		}

		*vif_ctx_zep = vif;
		return 0;
	}

	return -EINVAL;
}

int nrf71_wifi_bcast_tim_ignore(struct net_if *iface, bool ignore)
{
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = &rpu_drv_priv_zep.rpu_ctx_zep;
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep;
	int ret;

	ret = nrf_wifi_bcast_tim_vif_get(iface, &vif_ctx_zep);
	if (ret) {
		return ret;
	}

	/* The firmware resets it on connect, so it must be set while connected */
	if (net_if_is_dormant(iface)) {
		return -ENOTCONN;
	}

	k_mutex_lock(&rpu_ctx_zep->rpu_lock, K_FOREVER);
	if (!rpu_ctx_zep->rpu_ctx) {
		ret = -ENODEV;
	} else if (nrf_wifi_sys_fmac_bcast_tim_ignore(rpu_ctx_zep->rpu_ctx,
						      vif_ctx_zep->vif_idx,
						      ignore) != NRF_WIFI_STATUS_SUCCESS) {
		ret = -EIO;
	} else {
		ret = 0;
	}
	k_mutex_unlock(&rpu_ctx_zep->rpu_lock);

	return ret;
}

int nrf71_wifi_bcast_tim_is_ignored(struct net_if *iface, bool *ignored)
{
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = &rpu_drv_priv_zep.rpu_ctx_zep;
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep;
	int ret;

	if (!ignored) {
		return -EINVAL;
	}

	ret = nrf_wifi_bcast_tim_vif_get(iface, &vif_ctx_zep);
	if (ret) {
		return ret;
	}

	k_mutex_lock(&rpu_ctx_zep->rpu_lock, K_FOREVER);
	if (!rpu_ctx_zep->rpu_ctx) {
		ret = -ENODEV;
	} else {
		*ignored = nrf_wifi_sys_fmac_bcast_tim_is_ignored(rpu_ctx_zep->rpu_ctx,
								  vif_ctx_zep->vif_idx);
	}
	k_mutex_unlock(&rpu_ctx_zep->rpu_lock);

	return ret;
}
#endif /* CONFIG_NRF71_WIFI_STA_SUPPORT */

#ifdef CONFIG_NRF71_WIFI_FIXED_MAC_ADDRESS_ENABLED
BUILD_ASSERT(sizeof(CONFIG_NRF71_WIFI_FIXED_MAC_ADDRESS) - 1 == ((WIFI_MAC_ADDR_LEN * 2) + 5),
					"Invalid fixed MAC address length");
#endif

enum nrf_wifi_status nrf_wifi_get_mac_addr(struct nrf_wifi_vif_ctx_zep *vif_ctx_zep)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx = NULL;
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = NULL;
	int ret;

	if (!vif_ctx_zep) {
		LOG_ERR("%s: vif_ctx_zep is NULL",
			__func__);
		goto out;
	}

	ret = k_mutex_lock(&vif_ctx_zep->vif_lock, K_FOREVER);
	if (ret != 0) {
		LOG_ERR("%s: Failed to lock vif_lock", __func__);
		goto out;
	}

	rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;
	if (!rpu_ctx_zep || !rpu_ctx_zep->rpu_ctx) {
		LOG_DBG("%s: rpu_ctx_zep or rpu_ctx is NULL",
			__func__);
		goto unlock;
	}

	fmac_dev_ctx = rpu_ctx_zep->rpu_ctx;

#ifdef CONFIG_NRF71_WIFI_FIXED_MAC_ADDRESS_ENABLED
	char fixed_mac_addr[WIFI_MAC_ADDR_LEN];

	ret = net_bytes_from_str(fixed_mac_addr,
			WIFI_MAC_ADDR_LEN,
			CONFIG_NRF71_WIFI_FIXED_MAC_ADDRESS);
	if (ret < 0) {
		LOG_ERR("%s: Failed to parse MAC address: %s",
			__func__,
			CONFIG_NRF71_WIFI_FIXED_MAC_ADDRESS);
		goto unlock;
	}

	memcpy(vif_ctx_zep->mac_addr.addr,
		fixed_mac_addr,
		WIFI_MAC_ADDR_LEN);

	/* The configured address serves the first interface, the others derive
	 * their address from it to avoid a duplicate address on the air.
	 */
	if (vif_ctx_zep->vif_idx > 0) {
		nrf_wifi_mac_addr_derive(vif_ctx_zep->mac_addr.addr,
					 vif_ctx_zep->vif_idx);
	}
#elif CONFIG_NRF71_WIFI_RANDOM_MAC_ADDRESS
	char random_mac_addr[WIFI_MAC_ADDR_LEN];

	sys_rand_get(random_mac_addr, WIFI_MAC_ADDR_LEN);
	random_mac_addr[0] = (random_mac_addr[0] & UNICAST_MASK) | LOCAL_BIT;

	memcpy(vif_ctx_zep->mac_addr.addr,
		random_mac_addr,
		WIFI_MAC_ADDR_LEN);
#elif CONFIG_NRF71_WIFI_XICR_MAC_ADDRESS
	ret = nrf_wifi_xicr_mac_addr_get(vif_ctx_zep->vif_idx,
					 vif_ctx_zep->mac_addr.addr,
					 NULL);
	if (ret) {
		LOG_ERR("%s: Failed to get MAC address from xICR: %d",
			__func__,
			ret);
		goto unlock;
	}
#else
#error "No Wi-Fi MAC address type selected, see choice NRF71_WIFI_MAC_ADDRESS"
#endif

	if (!nrf_wifi_utils_is_mac_addr_valid(vif_ctx_zep->mac_addr.addr)) {
		LOG_ERR("%s: Invalid MAC address: %s",
			__func__,
			net_sprint_ll_addr(vif_ctx_zep->mac_addr.addr,
					WIFI_MAC_ADDR_LEN));
		status = NRF_WIFI_STATUS_FAIL;
		memset(vif_ctx_zep->mac_addr.addr,
			0,
			WIFI_MAC_ADDR_LEN);
		goto unlock;
	}
	status = NRF_WIFI_STATUS_SUCCESS;
unlock:
	k_mutex_unlock(&vif_ctx_zep->vif_lock);
out:
	return status;
}

void nrf_wifi_if_init_zep(struct net_if *iface)
{
	const struct device *dev = NULL;
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = NULL;
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = NULL;
	struct ethernet_context *eth_ctx = net_if_l2_data(iface);

	if (!iface) {
		LOG_ERR("%s: Invalid parameters",
			__func__);
		return;
	}

	dev = net_if_get_device(iface);

	if (!dev) {
		LOG_ERR("%s: Invalid dev",
			__func__);
		return;
	}

	vif_ctx_zep = dev->data;

	if (!vif_ctx_zep) {
		LOG_ERR("%s: vif_ctx_zep is NULL",
			__func__);
		return;
	}

	rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;

	if (!rpu_ctx_zep) {
		LOG_ERR("%s: rpu_ctx_zep is NULL",
			__func__);
		return;
	}

	vif_ctx_zep->zep_net_if_ctx = iface;
	vif_ctx_zep->zep_dev_ctx = dev;

	eth_ctx->eth_if_type = L2_ETH_IF_TYPE_WIFI;
	ethernet_init(iface);
	net_eth_carrier_on(iface);
	net_if_dormant_on(iface);

#ifdef CONFIG_NRF71_WIFI_DATA_TX
	k_work_init(&vif_ctx_zep->nrf_wifi_net_iface_work,
		    nrf_wifi_net_iface_work_handler);
#endif /* CONFIG_NRF71_WIFI_DATA_TX */

#ifdef CONFIG_NRF71_WIFI_SCAN_ONLY
	/* In scan-only mode this interface should be ignored by the connectivity manager */
	conn_mgr_ignore_iface(iface);
#endif /* CONFIG_NRF71_WIFI_SCAN_ONLY */

#ifdef CONFIG_NRF71_WIFI_RPU_RECOVERY
	k_work_init(&vif_ctx_zep->nrf_wifi_rpu_recovery_work,
		    nrf_wifi_rpu_recovery_work_handler);
	k_work_init_delayable(&vif_ctx_zep->nrf_wifi_rpu_recovery_bringup_work,
			      nrf_wifi_rpu_recovery_bringup_work_handler);
#endif /* CONFIG_NRF71_WIFI_RPU_RECOVERY */

#if !defined(CONFIG_NRF71_WIFI_IF_AUTO_START_SUPPORT)
	net_if_flag_set(iface, NET_IF_NO_AUTO_START);
#endif /* CONFIG_NRF71_WIFI_IF_AUTO_START_SUPPORT */
	net_if_flag_set(iface, NET_IF_NO_TX_LOCK);
}

/* Board-specific Wi-Fi startup code to run before the Wi-Fi device is started */
__weak int nrf_wifi_if_zep_start_board(const struct device *dev)
{
	ARG_UNUSED(dev);
	return 0;
}

/* Board-specific Wi-Fi shutdown code to run after the Wi-Fi device is stopped */
__weak int nrf_wifi_if_zep_stop_board(const struct device *dev)
{
	ARG_UNUSED(dev);
	return 0;
}

/* Reset state that must not persist across an interface down/up cycle. Cancel
 * asynchronous scan work and release cached scan data before FMAC teardown.
 */
static void nrf_wifi_if_reset_vif_state(struct nrf_wifi_vif_ctx_zep *vif_ctx_zep)
{
	struct k_work_sync work_sync;

	k_work_cancel_delayable_sync(&vif_ctx_zep->scan_timeout_work, &work_sync);
	k_work_cancel_sync(&vif_ctx_zep->disp_scan_res_work, &work_sync);

	if (vif_ctx_zep->scan_done_event.scan_db_addr) {
		nrf_wifi_mem_free(NRF_WIFI_MEM_POOL_TYPE_CTRL,
				  (void *)(uintptr_t)vif_ctx_zep->scan_done_event.scan_db_addr);
		vif_ctx_zep->scan_done_event.scan_db_addr = 0;
	}

	vif_ctx_zep->scan_in_progress = false;
	vif_ctx_zep->scan_type = 0;
	vif_ctx_zep->scan_res_cnt = 0;
	vif_ctx_zep->disp_scan_cb = NULL;
	vif_ctx_zep->set_if_event_received = false;
	vif_ctx_zep->set_if_status = 0;
	vif_ctx_zep->if_op_state = NRF_WIFI_FMAC_IF_OP_STATE_DOWN;

	nrf_wifi_clear_session_state(vif_ctx_zep);

#ifdef CONFIG_NRF71_WIFI_STA_SUPPORT
	vif_ctx_zep->assoc_freq = 0;
	vif_ctx_zep->twt_flows_map = 0;
	vif_ctx_zep->twt_flow_in_progress_map = 0;
	vif_ctx_zep->ps_config_info_evnt = false;
	vif_ctx_zep->cookie_resp_received = false;
	if (vif_ctx_zep->connect_scan_db_addr) {
		nrf_wifi_mem_free(NRF_WIFI_MEM_POOL_TYPE_CTRL,
				  (void *)(uintptr_t)vif_ctx_zep->connect_scan_db_addr);
		vif_ctx_zep->connect_scan_db_addr = 0;
	}
	vif_ctx_zep->connect_scan_res_cnt = 0;
#endif /* CONFIG_NRF71_WIFI_STA_SUPPORT */
}

int nrf_wifi_if_start_zep(const struct device *dev, struct net_if *iface)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = NULL;
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = NULL;
	struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx = NULL;
	struct nrf_wifi_umac_chg_vif_state_info vif_info;
	struct nrf_wifi_umac_add_vif_info add_vif_info;
	char *mac_addr = NULL;
	unsigned int mac_addr_len = 0;
	int ret = -1;
	bool fmac_dev_added = false;
	bool wifi_powered_on = false;
	bool locked = false;

	if (!dev) {
		LOG_ERR("%s: Invalid parameters",
			__func__);
		goto out;
	}

	if (!device_is_ready(dev)) {
		LOG_ERR("%s: Device %s is not ready",
			__func__, dev->name);
		goto out;
	}

	ret = nrf_wifi_if_zep_start_board(dev);
	if (ret) {
		LOG_ERR("nrf_wifi_if_zep_start_board failed with error: %d",
			ret);
		goto out;
	}

	vif_ctx_zep = dev->data;

	if (!vif_ctx_zep) {
		LOG_ERR("%s: vif_ctx_zep is NULL",
			__func__);
		goto out;
	}

	rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;

	if (!rpu_ctx_zep) {
		LOG_ERR("%s: rpu_ctx_zep is NULL",
			__func__);
		ret = -EIO;
		goto out;
	}

	ret = k_mutex_lock(&vif_ctx_zep->vif_lock, K_FOREVER);
	if (ret != 0) {
		LOG_ERR("%s: Failed to lock vif_lock", __func__);
		goto out;
	}
	locked = true;

	if (!rpu_ctx_zep->rpu_ctx) {
		ret = nrf_wifi_power_on();
		if (ret) {
			LOG_ERR("%s: nrf_wifi_power_on failed: %d",
				__func__, ret);
			goto out;
		}
		wifi_powered_on = true;

		status = nrf_wifi_sys_fmac_dev_add_zep(&rpu_drv_priv_zep);

		if (status != NRF_WIFI_STATUS_SUCCESS) {
			LOG_ERR("%s: nrf_wifi_fmac_dev_add_zep failed",
				__func__);
			ret = -EIO;
			goto dev_rem;
		}
		fmac_dev_added = true;
		LOG_DBG("%s: FMAC device added", __func__);
	}

	fmac_dev_ctx = rpu_ctx_zep->rpu_ctx;

	memset(&add_vif_info,
	       0,
	       sizeof(add_vif_info));

	/* TODO: This should be configurable */
	add_vif_info.iftype = NRF_WIFI_IFTYPE_STATION;

	memcpy(add_vif_info.ifacename,
	       dev->name,
	       strlen(dev->name));

	vif_ctx_zep->vif_idx = nrf_wifi_sys_fmac_add_vif(fmac_dev_ctx,
						     vif_ctx_zep,
						     &add_vif_info);
	if (vif_ctx_zep->vif_idx >= MAX_NUM_VIFS) {
		LOG_ERR("%s: FMAC returned invalid interface index",
			__func__);
		ret = -EIO;
		goto dev_rem;
	}

	vif_ctx_zep->if_type = add_vif_info.iftype;

	nrf_wifi_clear_session_state(vif_ctx_zep);

	/* Check if user has provided a valid MAC address, if not
	 * fetch it from the configured source.
	 */
	mac_addr = net_if_get_link_addr(vif_ctx_zep->zep_net_if_ctx)->addr;
	mac_addr_len = net_if_get_link_addr(vif_ctx_zep->zep_net_if_ctx)->len;

	if (!nrf_wifi_utils_is_mac_addr_valid(mac_addr)) {
		status = nrf_wifi_get_mac_addr(vif_ctx_zep);
		if (status != NRF_WIFI_STATUS_SUCCESS) {
			LOG_ERR("%s: Failed to get MAC address",
				__func__);
			ret = -EIO;
			goto del_vif;
		}
		net_if_set_link_addr(vif_ctx_zep->zep_net_if_ctx,
					vif_ctx_zep->mac_addr.addr,
					WIFI_MAC_ADDR_LEN,
					NET_LINK_ETHERNET);
		mac_addr = vif_ctx_zep->mac_addr.addr;
		mac_addr_len = WIFI_MAC_ADDR_LEN;
	}

	status = nrf_wifi_sys_fmac_set_vif_macaddr(rpu_ctx_zep->rpu_ctx,
					       vif_ctx_zep->vif_idx,
					       mac_addr);

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		LOG_ERR("%s: MAC address change failed",
			__func__);
		ret = -EIO;
		goto del_vif;
	}

	memset(&vif_info,
	       0,
	       sizeof(vif_info));

	vif_info.state = NRF_WIFI_FMAC_IF_OP_STATE_UP;
	vif_info.if_index = vif_ctx_zep->vif_idx;

	memcpy(vif_ctx_zep->ifname,
	       dev->name,
	       strlen(dev->name));

	status = nrf_wifi_sys_fmac_chg_vif_state(rpu_ctx_zep->rpu_ctx,
					     vif_ctx_zep->vif_idx,
					     &vif_info);

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		LOG_ERR("%s: nrf_wifi_sys_fmac_chg_vif_state failed",
			__func__);
		ret = -EIO;
		goto del_vif;
	}

#ifdef CONFIG_NRF71_WIFI_STA_SUPPORT
	nrf_wifi_wpa_supp_event_mac_chgd(vif_ctx_zep);

	/* Groups joined while the interface was down are only tracked by the L2. */
	net_eth_mcast_addr_foreach(iface, nrf_wifi_mcast_replay_cb, vif_ctx_zep);

#ifdef CONFIG_NRF71_WIFI_LOW_POWER_SUPPORT
	status = nrf_wifi_sys_fmac_set_power_save(rpu_ctx_zep->rpu_ctx,
					      vif_ctx_zep->vif_idx,
					      NRF_WIFI_PS_ENABLED);

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		LOG_ERR("%s: nrf_wifi_sys_fmac_set_power_save failed",
			__func__);
		ret = -EIO;
		goto dev_rem;
	}
#endif /* CONFIG_NRF71_WIFI_LOW_POWER_SUPPORT */
#endif /* CONFIG_NRF71_WIFI_STA_SUPPORT */

	vif_ctx_zep->if_op_state = NRF_WIFI_FMAC_IF_OP_STATE_UP;

	nrf_wifi_coex_vif_up();

	ret = 0;

	goto out;
del_vif:
	status = nrf_wifi_sys_fmac_del_vif(rpu_ctx_zep->rpu_ctx, vif_ctx_zep->vif_idx);
	if (status != NRF_WIFI_STATUS_SUCCESS) {
		LOG_ERR("%s: nrf_wifi_sys_fmac_del_vif failed",
			__func__);
	}
	vif_ctx_zep->vif_idx = MAX_NUM_VIFS;
dev_rem:
	if (fmac_dev_added) {
		nrf_wifi_ipc_shutdown(rpu_ctx_zep->rpu_ctx);
	}
	if (wifi_powered_on) {
		if (nrf_wifi_power_off()) {
			LOG_ERR("%s: nrf_wifi_power_off failed", __func__);
		}
	}
	/* Free only if we added above i.e., for 1st VIF */
	if (fmac_dev_added) {
		nrf_wifi_sys_fmac_dev_rem_zep(&rpu_drv_priv_zep);
	}
out:
	if (locked) {
		k_mutex_unlock(&vif_ctx_zep->vif_lock);
		nrf_wifi_refresh_oper_state(vif_ctx_zep);
	}
	return ret;
}


int nrf_wifi_if_stop_zep(const struct device *dev, struct net_if *iface __unused)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = NULL;
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = NULL;
	struct nrf_wifi_umac_chg_vif_state_info vif_info;
	bool rpu_quiesced = false;
	int ret = -1;

	if (!dev) {
		LOG_ERR("%s: Invalid parameters",
			__func__);
		goto out;
	}

	vif_ctx_zep = dev->data;

	if (!vif_ctx_zep) {
		LOG_ERR("%s: vif_ctx_zep is NULL",
			__func__);
		goto out;
	}

	ret = k_mutex_lock(&vif_ctx_zep->vif_lock, K_FOREVER);
	if (ret != 0) {
		LOG_ERR("%s: Failed to lock vif_lock", __func__);
		goto out;
	}

	/* Drop any operation still outstanding on this VIF before the FMAC state
	 * goes away. vif_ctx_zep is device data and survives the down/up cycle,
	 * so state left behind here is state the next bring-up inherits.
	 */
	if (vif_ctx_zep->if_op_state == NRF_WIFI_FMAC_IF_OP_STATE_UP) {
		if (vif_ctx_zep->if_type == NRF_WIFI_IFTYPE_STATION) {
			nrf_wifi_coex_sta_disconnected();
		}
		/* Coex must stop posting CD2CM before the VIF goes away in the RPU. */
		nrf_wifi_coex_vif_down();
	}

	nrf_wifi_if_reset_vif_state(vif_ctx_zep);

	rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;
	if (!rpu_ctx_zep || !rpu_ctx_zep->rpu_ctx) {
		LOG_ERR("%s: rpu_ctx_zep is NULL",
			__func__);
		rpu_quiesced = true;
		goto unlock;
	}

#ifdef CONFIG_NRF71_WIFI_STA_SUPPORT
#ifdef CONFIG_NRF71_WIFI_LOW_POWER_SUPPORT
	status = nrf_wifi_sys_fmac_set_power_save(rpu_ctx_zep->rpu_ctx,
					      vif_ctx_zep->vif_idx,
					      NRF_WIFI_PS_DISABLED);

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		LOG_ERR("%s: nrf_wifi_sys_fmac_set_power_save failed",
			__func__);
	}
#endif /* CONFIG_NRF71_WIFI_LOW_POWER_SUPPORT */
#endif /* CONFIG_NRF71_WIFI_STA_SUPPORT */

	memset(&vif_info,
	       0,
	       sizeof(vif_info));

	vif_info.state = NRF_WIFI_FMAC_IF_OP_STATE_DOWN;
	vif_info.if_index = vif_ctx_zep->vif_idx;

	status = nrf_wifi_sys_fmac_chg_vif_state(rpu_ctx_zep->rpu_ctx,
					     vif_ctx_zep->vif_idx,
					     &vif_info);

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		LOG_ERR("%s: nrf_wifi_sys_fmac_chg_vif_state failed",
			__func__);
	}

	status = nrf_wifi_sys_fmac_del_vif(rpu_ctx_zep->rpu_ctx,
				       vif_ctx_zep->vif_idx);

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		LOG_ERR("%s: nrf_wifi_sys_fmac_del_vif failed",
			__func__);
	} else if (vif_ctx_zep->vif_idx != 0) {
		/* The firmware keeps VIF 0 alive across del_vif, only other VIFs
		 * are really deleted and stop using their scan results database.
		 */
		rpu_quiesced = true;
	}

	vif_ctx_zep->vif_idx = MAX_NUM_VIFS;

	if (nrf_wifi_fmac_get_num_vifs(rpu_ctx_zep->rpu_ctx) == 0) {
		/* Closing the IPC instance rings the UMAC doorbell, so it must
		 * happen while the UMAC can still service it. Buffers shared with
		 * the UMAC are only freed once the cores are halted.
		 */
		nrf_wifi_ipc_shutdown(rpu_ctx_zep->rpu_ctx);
		if (nrf_wifi_power_off()) {
			LOG_ERR("%s: nrf_wifi_power_off failed", __func__);
		}
		nrf_wifi_sys_fmac_dev_rem_zep(&rpu_drv_priv_zep);
		rpu_quiesced = true;
	}

	ret = 0;
unlock:
	if (rpu_quiesced) {
		nrf_wifi_scan_db_release(vif_ctx_zep);
	} else if (nrf_wifi_scan_db_held(vif_ctx_zep)) {
		LOG_WRN("%s: RPU still holds a scan results database, kept until power off",
			__func__);
	}
	k_mutex_unlock(&vif_ctx_zep->vif_lock);
	nrf_wifi_refresh_oper_state(vif_ctx_zep);

	ret = nrf_wifi_if_zep_stop_board(dev);
	if (ret) {
		LOG_ERR("nrf_wifi_if_zep_stop_board failed with error: %d",
			ret);
	}
out:
	return ret;
}

int nrf_wifi_if_get_config_zep(const struct device *dev,
			       struct net_if *iface __unused,
			       enum ethernet_config_type type,
			       struct ethernet_config *config)
{
	int ret = -1;

	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = NULL;
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = NULL;
	struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx = NULL;
	struct nrf_wifi_sys_fmac_dev_ctx *sys_dev_ctx = NULL;

	if (!dev || !config) {
		LOG_ERR("%s: Invalid parameters",
			__func__);
		goto out;
	}

	vif_ctx_zep = dev->data;
	if (!vif_ctx_zep) {
		LOG_ERR("%s: vif_ctx_zep is NULL",
			__func__);
		goto out;
	}

	ret = k_mutex_lock(&vif_ctx_zep->vif_lock, K_FOREVER);
	if (ret != 0) {
		LOG_ERR("%s: Failed to lock vif_lock", __func__);
		goto out;
	}

	rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;
	if (!rpu_ctx_zep || !rpu_ctx_zep->rpu_ctx) {
		LOG_DBG("%s: rpu_ctx_zep or rpu_ctx is NULL",
			__func__);
		ret = -ENODEV;
		goto unlock;
	}
	fmac_dev_ctx = rpu_ctx_zep->rpu_ctx;
	sys_dev_ctx = wifi_dev_priv(fmac_dev_ctx);
	if (!sys_dev_ctx) {
		LOG_ERR("%s: sys_dev_ctx is NULL",
			__func__);
		ret = -ENODEV;
		goto unlock;
	}

	memset(config, 0, sizeof(struct ethernet_config));
#ifdef CONFIG_NRF71_WIFI_TX_INJECTION_SUPPORT
	if (type == ETHERNET_CONFIG_TYPE_TXINJECTION_MODE) {
		struct nrf_wifi_fmac_vif_ctx *vif = nrf_wifi_get_fmac_vif_ctx(vif_ctx_zep);

		if (!vif) {
			ret = -ENODEV;
			goto unlock;
		}

		config->txinjection_mode = vif->txinjection_mode;
	}
#endif
#ifdef CONFIG_NRF71_WIFI_TCP_IP_CHKSUM_OFFLOAD_SUPPORT
	if (type  == ETHERNET_CONFIG_TYPE_TX_CHECKSUM_SUPPORT ||
	    type == ETHERNET_CONFIG_TYPE_RX_CHECKSUM_SUPPORT) {
		if (nrf_wifi_fmac_tcp_ip_chksum_offload_ok(
			    nrf_wifi_get_fmac_vif_ctx(vif_ctx_zep))) {
			config->chksum_support = ETHERNET_CHECKSUM_SUPPORT_IPV4_HEADER |
						 ETHERNET_CHECKSUM_SUPPORT_IPV4_ICMP |
						 ETHERNET_CHECKSUM_SUPPORT_IPV6_HEADER |
						 ETHERNET_CHECKSUM_SUPPORT_IPV6_ICMP |
						 ETHERNET_CHECKSUM_SUPPORT_TCP |
						 ETHERNET_CHECKSUM_SUPPORT_UDP;
		}
	}
#endif
#ifdef CONFIG_NRF71_WIFI_ZERO_COPY_TX
	if (type == ETHERNET_CONFIG_TYPE_EXTRA_TX_PKT_HEADROOM) {
		config->extra_tx_pkt_headroom = NRF_WIFI_EXTRA_TX_HEADROOM;
	}
#endif
	ret = 0;
unlock:
	k_mutex_unlock(&vif_ctx_zep->vif_lock);
out:
	return ret;
}

int nrf_wifi_if_set_config_zep(const struct device *dev,
			       struct net_if *iface __unused,
			       enum ethernet_config_type type,
			       const struct ethernet_config *config)
{
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = NULL;
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = NULL;
	struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx = NULL;
	struct nrf_wifi_sys_fmac_dev_ctx *sys_dev_ctx = NULL;
	int ret = -1;

	if (!dev) {
		LOG_ERR("%s: Invalid parameters",
			__func__);
		goto out;
	}

	vif_ctx_zep = dev->data;
	if (!vif_ctx_zep) {
		LOG_ERR("%s: vif_ctx_zep is NULL",
			__func__);
		goto out;
	}

	ret = k_mutex_lock(&vif_ctx_zep->vif_lock, K_FOREVER);
	if (ret != 0) {
		LOG_ERR("%s: Failed to lock vif_lock", __func__);
		goto out;
	}

	/* Commands without FMAC interaction */
	if (type == ETHERNET_CONFIG_TYPE_MAC_ADDRESS) {
		if (!net_eth_is_addr_valid((struct net_eth_addr *)&config->mac_address)) {
			LOG_ERR("%s: Invalid MAC address",
				__func__);
			ret = -EINVAL;
			goto unlock;
		}
		memcpy(vif_ctx_zep->mac_addr.addr,
		       config->mac_address.addr,
		       sizeof(vif_ctx_zep->mac_addr.addr));

		net_if_set_link_addr(vif_ctx_zep->zep_net_if_ctx,
				     vif_ctx_zep->mac_addr.addr,
				     sizeof(vif_ctx_zep->mac_addr.addr),
				     NET_LINK_ETHERNET);
		ret = 0;
		goto unlock;
	}

#ifdef CONFIG_NRF71_WIFI_STA_SUPPORT
	if (type == ETHERNET_CONFIG_TYPE_FILTER) {
		if (config->filter.type != ETHERNET_FILTER_TYPE_DST_MAC_ADDRESS) {
			ret = -ENOTSUP;
			goto unlock;
		}

		rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;
		if (rpu_ctx_zep == NULL || rpu_ctx_zep->rpu_ctx == NULL) {
			/* Programmed by nrf_wifi_if_start_zep() from the L2 list */
			ret = 0;
			goto unlock;
		}

		ret = nrf_wifi_mcast_filter_set(vif_ctx_zep, &config->filter.mac_address,
						config->filter.set);
		goto unlock;
	}
#endif /* CONFIG_NRF71_WIFI_STA_SUPPORT */

	rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;
	if (!rpu_ctx_zep || !rpu_ctx_zep->rpu_ctx) {
		LOG_DBG("%s: rpu_ctx_zep or rpu_ctx is NULL",
			__func__);
		ret = -ENODEV;
		goto unlock;
	}

	fmac_dev_ctx = rpu_ctx_zep->rpu_ctx;
	sys_dev_ctx = wifi_dev_priv(fmac_dev_ctx);
	if (!sys_dev_ctx) {
		LOG_ERR("%s: sys_dev_ctx is NULL",
			__func__);
		ret = -ENODEV;
		goto unlock;
	}

#ifdef CONFIG_NRF71_WIFI_TX_INJECTION_SUPPORT
	if (type == ETHERNET_CONFIG_TYPE_TXINJECTION_MODE) {
		unsigned char mode;
		struct nrf_wifi_fmac_vif_ctx *vif = nrf_wifi_get_fmac_vif_ctx(vif_ctx_zep);

		if (!vif) {
			ret = -ENODEV;
			goto unlock;
		}

		/* When enabling TX injection, never skip: a pending set_mode(MONITOR)
		 * from the same test can downgrade us to MONITOR later; we must send
		 * (MONITOR | TX_INJECTION) so we stay in MONITOR_TX_INJECTOR.
		 * When disabling, skip only if already disabled.
		 */
		if (!config->txinjection_mode &&
		    vif->txinjection_mode == config->txinjection_mode) {
			LOG_INF("%s: Driver TX injection setting is same as configured setting",
				__func__);
			ret = 0;
			goto unlock;
		}
		/**
		 * Since UMAC wishes to use the same mode command as previously
		 * used for mode, OR the primary mode with TX-Injection and send
		 * to the UMAC. Use requested_wifi_mode when set so we send the
		 * intended base (e.g. MONITOR) even before the async mode event
		 * has been applied; otherwise vif->mode can be stale.
		 */
		{
			unsigned char base = vif_ctx_zep->requested_wifi_mode ?
					    vif_ctx_zep->requested_wifi_mode :
					    vif->mode;

			if (config->txinjection_mode) {
				mode = base | NRF_WIFI_TX_INJECTION_MODE;
			} else {
				mode = base ^ NRF_WIFI_TX_INJECTION_MODE;
			}
		}

		ret = nrf_wifi_sys_fmac_set_mode(rpu_ctx_zep->rpu_ctx,
						 vif_ctx_zep->vif_idx, mode);

		if (ret != NRF_WIFI_STATUS_SUCCESS) {
			LOG_ERR("%s: Mode set operation failed", __func__);
			goto unlock;
		}

		vif->txinjection_mode = config->txinjection_mode;
		nrf_wifi_refresh_oper_state(vif_ctx_zep);
		ret = 0;
		goto unlock;
	}
#endif
#ifdef CONFIG_NRF71_WIFI_PROMISCUOUS_SUPPORT
	else if (type == ETHERNET_CONFIG_TYPE_PROMISC_MODE) {
		unsigned char mode;
		struct nrf_wifi_fmac_vif_ctx *vif = nrf_wifi_get_fmac_vif_ctx(vif_ctx_zep);

		if (!vif) {
			ret = -ENODEV;
			goto unlock;
		}

		if (vif->promisc_mode == config->promisc_mode) {
			LOG_ERR("%s: Driver promisc mode setting is same as configured setting",
				__func__);
			goto unlock;
		}

		if (config->promisc_mode) {
			mode = (vif->mode) | (NRF_WIFI_PROMISCUOUS_MODE);
		} else {
			mode = (vif->mode) ^ (NRF_WIFI_PROMISCUOUS_MODE);
		}

		ret = nrf_wifi_sys_fmac_set_mode(rpu_ctx_zep->rpu_ctx,
						 vif_ctx_zep->vif_idx, mode);

		if (ret != NRF_WIFI_STATUS_SUCCESS) {
			LOG_ERR("%s: mode set operation failed", __func__);
			goto unlock;
		}
	}
#endif
	ret = 0;
unlock:
	k_mutex_unlock(&vif_ctx_zep->vif_lock);
out:
	return ret;
}

#ifdef CONFIG_NET_STATISTICS_ETHERNET
struct net_stats_eth *nrf_wifi_eth_stats_get_type(const struct device *dev,
						  struct net_if *iface __unused,
						  uint32_t type)
{
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = NULL;
#ifdef CONFIG_NET_STATISTICS_ETHERNET_VENDOR
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = NULL;
	struct rpu_sys_op_stats stats;
	enum nrf_wifi_status status;
	size_t fw_stats_size;
	size_t num_uint32;
	const uint8_t *fw_stats_bytes;
	size_t i;
	int vendor_idx = 0;
	const char **key_ptr;
	uint32_t *val_ptr;
	uint32_t val;
#endif

	if (!dev) {
		LOG_ERR("%s Device not found", __func__);
		goto err;
	}

	vif_ctx_zep = dev->data;
	if (!vif_ctx_zep) {
		LOG_ERR("%s: vif_ctx_zep is NULL", __func__);
		goto err;
	}

	if (!(type & ETHERNET_STATS_TYPE_VENDOR)) {
#ifdef CONFIG_NET_STATISTICS_ETHERNET_VENDOR
		vif_ctx_zep->eth_stats.vendor = NULL;
#endif
		goto done;
	}

#ifdef CONFIG_NET_STATISTICS_ETHERNET_VENDOR
	rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;
	if (!rpu_ctx_zep || !rpu_ctx_zep->rpu_ctx) {
		LOG_ERR("%s: rpu_ctx_zep or rpu_ctx is NULL", __func__);
		goto err;
	}

	memset(&stats, 0, sizeof(stats));
	status = nrf_wifi_sys_fmac_stats_get(rpu_ctx_zep->rpu_ctx,
					     RPU_STATS_TYPE_ALL,
					     &stats);
	if (status != NRF_WIFI_STATUS_SUCCESS) {
		LOG_ERR("%s: Failed to get RPU stats", __func__);
		goto done;
	}

	/* Treat stats.fw as a blob and divide into uint32_t chunks */
	fw_stats_size = sizeof(stats.fw);
	num_uint32 = fw_stats_size / sizeof(uint32_t);
	fw_stats_bytes = (const uint8_t *)&stats.fw;

	vendor_idx = 0;
	for (i = 0; i < num_uint32 && vendor_idx < MAX_VENDOR_STATS - 1; i++) {
		memcpy(&val, fw_stats_bytes + i * sizeof(uint32_t),
		       sizeof(uint32_t));

		snprintk(vif_ctx_zep->vendor_key_strings[vendor_idx], 16,
			 "fw_%zu", i);

		key_ptr = (const char **) &vif_ctx_zep->eth_stats_vendor_data[vendor_idx].key;
		*key_ptr = vif_ctx_zep->vendor_key_strings[vendor_idx];

		val_ptr = (uint32_t *) &vif_ctx_zep->eth_stats_vendor_data[vendor_idx].value;
		*val_ptr = val;

		vendor_idx++;
	}

	key_ptr = (const char **) &vif_ctx_zep->eth_stats_vendor_data[vendor_idx].key;
	val_ptr = (uint32_t *) &vif_ctx_zep->eth_stats_vendor_data[vendor_idx].value;
	*key_ptr = NULL;
	*val_ptr = 0;

	vif_ctx_zep->eth_stats.vendor = vif_ctx_zep->eth_stats_vendor_data;
#endif

done:
	return &vif_ctx_zep->eth_stats;

err:
	return NULL;
}
#endif /* CONFIG_NET_STATISTICS_ETHERNET */

#ifdef CONFIG_NET_STATISTICS_WIFI
int nrf_wifi_stats_get(const struct device *dev,
		       struct net_if *iface __unused,
		       struct net_stats_wifi *zstats)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = NULL;
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = NULL;
	struct nrf_wifi_sys_fmac_dev_ctx *sys_dev_ctx = NULL;
	struct rpu_sys_op_stats stats;
	int ret = -1;

	if (!dev) {
		LOG_ERR("%s Device not found", __func__);
		goto out;
	}

	if (!zstats) {
		LOG_ERR("%s Stats buffer not allocated", __func__);
		goto out;
	}

	vif_ctx_zep = dev->data;
	if (!vif_ctx_zep) {
		LOG_ERR("%s: vif_ctx_zep is NULL", __func__);
		goto out;
	}

	ret = k_mutex_lock(&vif_ctx_zep->vif_lock, K_FOREVER);
	if (ret != 0) {
		LOG_ERR("%s: Failed to lock vif_lock", __func__);
		goto out;
	}
	rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;
	if (!rpu_ctx_zep || !rpu_ctx_zep->rpu_ctx) {
		LOG_DBG("%s: rpu_ctx_zep or rpu_ctx is NULL",
			__func__);
		ret = -ENODEV;
		goto unlock;
	}
	sys_dev_ctx = wifi_dev_priv(rpu_ctx_zep->rpu_ctx);
	if (!sys_dev_ctx) {
		LOG_ERR("%s: sys_dev_ctx is NULL", __func__);
		ret = -ENODEV;
		goto unlock;
	}

	memset(&stats, 0, sizeof(struct rpu_sys_op_stats));
	/* Host statistics */
	nrf_wifi_mem_cpy(&stats.host,
			      &sys_dev_ctx->host_stats,
			      sizeof(sys_dev_ctx->host_stats));
	zstats->pkts.tx = stats.host.total_tx_pkts;
	zstats->pkts.rx = stats.host.total_rx_pkts;
	zstats->errors.tx = stats.host.total_tx_drop_pkts;
	zstats->errors.rx = stats.host.total_rx_drop_pkts +
			stats.fw.umac.interface_data_stats.rx_checksum_error_count;
	zstats->overrun_count = stats.host.total_tx_drop_pkts + stats.host.total_rx_drop_pkts;
#ifdef CONFIG_NRF71_WIFI_TX_INJECTION_SUPPORT
	zstats->errors.tx += sys_dev_ctx->raw_pkt_stats.raw_pkt_send_failure;
#endif /* CONFIG_NRF71_WIFI_TX_INJECTION_SUPPORT */

	/* FMAC statistics */
	status = nrf_wifi_sys_fmac_stats_get(rpu_ctx_zep->rpu_ctx,
					     RPU_STATS_TYPE_ALL,
					     &stats);
	if (status != NRF_WIFI_STATUS_SUCCESS) {
		LOG_WRN("%s: nrf_wifi_fmac_stats_get failed", __func__);
		/* Special value to indicate that
		 * statistics are not available.
		 */
		memset(&stats.fw.umac.interface_data_stats, 0xAA,
		       sizeof(stats.fw.umac.interface_data_stats));
	}

	zstats->bytes.received = stats.fw.umac.interface_data_stats.rx_bytes;
	zstats->bytes.sent = stats.fw.umac.interface_data_stats.tx_bytes;
	zstats->sta_mgmt.beacons_rx = stats.fw.umac.interface_data_stats.rx_beacon_success_count;
	zstats->sta_mgmt.beacons_miss = stats.fw.umac.interface_data_stats.rx_beacon_miss_count;
	zstats->broadcast.rx = stats.fw.umac.interface_data_stats.rx_broadcast_pkt_count;
	zstats->broadcast.tx = stats.fw.umac.interface_data_stats.tx_broadcast_pkt_count;
	zstats->multicast.rx = stats.fw.umac.interface_data_stats.rx_multicast_pkt_count;
	zstats->multicast.tx = stats.fw.umac.interface_data_stats.tx_multicast_pkt_count;
	zstats->unicast.rx   = stats.fw.umac.interface_data_stats.rx_unicast_pkt_count;
	zstats->unicast.tx   = stats.fw.umac.interface_data_stats.tx_unicast_pkt_count;

	ret = 0;
unlock:
	k_mutex_unlock(&vif_ctx_zep->vif_lock);
out:
	return ret;
}

int nrf_wifi_stats_reset(const struct device *dev, struct net_if *iface __unused)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = NULL;
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = NULL;
	struct nrf_wifi_sys_fmac_dev_ctx *sys_dev_ctx = NULL;
	int ret = -1;

	if (!dev) {
		LOG_ERR("%s Device not found", __func__);
		goto out;
	}

	vif_ctx_zep = dev->data;
	if (!vif_ctx_zep) {
		LOG_ERR("%s: vif_ctx_zep is NULL", __func__);
		goto out;
	}

	ret = k_mutex_lock(&vif_ctx_zep->vif_lock, K_FOREVER);
	if (ret != 0) {
		LOG_ERR("%s: Failed to lock vif_lock", __func__);
		goto out;
	}

	rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;
	if (!rpu_ctx_zep || !rpu_ctx_zep->rpu_ctx) {
		LOG_DBG("%s: rpu_ctx_zep or rpu_ctx is NULL",
			__func__);
		ret = -ENODEV;
		goto unlock;
	}

	status = nrf_wifi_fmac_stats_reset(rpu_ctx_zep->rpu_ctx);
	if (status != NRF_WIFI_STATUS_SUCCESS) {
		LOG_ERR("%s: nrf_wifi_fmac_stats_reset failed", __func__);
		ret = -EIO;
		goto unlock;
	}

	sys_dev_ctx = wifi_dev_priv(rpu_ctx_zep->rpu_ctx);
	memset(&sys_dev_ctx->host_stats, 0, sizeof(struct rpu_host_stats));

	ret = 0;
unlock:
	k_mutex_unlock(&vif_ctx_zep->vif_lock);
out:
	return ret;
}
#endif /* CONFIG_NET_STATISTICS_WIFI */
