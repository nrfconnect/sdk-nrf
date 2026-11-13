/*
 * Copyright (c) 2024 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @brief Header containing core system mode declarations for the nRF71 driver.
 */

#ifndef __SYSTEM_CORE_H__
#define __SYSTEM_CORE_H__

#include <common/log_cfg.h>
#include <stdio.h>

#include <zephyr/version.h>

#include <zephyr/kernel.h>
#include <zephyr/net/net_if.h>
#include <zephyr/net/wifi_mgmt.h>
#include <zephyr/net/ethernet.h>

#ifdef CONFIG_NETWORKING
#include <system/net_if.h>
#endif /* CONFIG_NETWORKING */

#ifdef CONFIG_NRF71_WIFI_STA_SUPPORT
#include <drivers/driver_zephyr.h>
#endif /* CONFIG_NRF71_WIFI_STA_SUPPORT */

#include <system/fmac_api.h>
#include <system/drv_dbg_stats.h>
#include <common/util.h>
#include <common/fw_if/nrf71_wifi_ctrl.h>
#include <common/rf_params.h>

#define NRF71_DRIVER_VERSION "1."KERNEL_VERSION_STRING

/* Calculate compile-time maximum for vendor stats */
#ifdef CONFIG_NET_STATISTICS_ETHERNET_VENDOR
#define MAX_VENDOR_STATS ((sizeof(struct rpu_sys_fw_stats) / sizeof(uint32_t)) + 1)
#endif /* CONFIG_NET_STATISTICS_ETHERNET_VENDOR */

struct nrf_wifi_vif_ctx_zep {
	const struct device *zep_dev_ctx;
	struct net_if *zep_net_if_ctx;
	void *supp_drv_if_ctx;
	void *rpu_ctx_zep;
	unsigned char vif_idx;
	struct k_mutex vif_lock;

	scan_result_cb_t disp_scan_cb;
	bool scan_in_progress;
	int scan_type;
	uint16_t max_bss_cnt;
	unsigned int scan_res_cnt;
	struct k_work_delayable scan_timeout_work;
	struct k_work disp_scan_res_work;
	/* Scan results database the RPU is filling, 0 if none. Set before the
	 * scan command is sent and cleared only by the scan done event or by
	 * interface stop once the RPU can no longer write to it. A timed out
	 * scan keeps it set, so no new scan starts on top of it.
	 */
	unsigned int scan_db_rpu;
	/* Scan timeout sent an abort and is waiting for its scan done */
	bool scan_abort_sent;
	/* Guards disp_scan_cb, scan_in_progress, scan_done_event, scan_db_rpu
	 * and scan_abort_sent between the scan start paths, the scan done event
	 * and the scan timeout and display scan result works. Not vif_lock:
	 * interface teardown holds vif_lock while synchronously cancelling both
	 * works.
	 */
	struct k_spinlock scan_lock;

	struct net_eth_addr mac_addr;
	int if_type;
	char ifname[16];
	enum nrf_wifi_fmac_if_op_state if_op_state;
	bool set_if_event_received;
	int set_if_status;
#ifdef CONFIG_NET_L2_WIFI_MGMT
	struct nrf_wifi_umac_event_scan_done scan_done_event;
#endif /* CONFIG_NET_L2_WIFI_MGMT */
#ifdef CONFIG_NET_STATISTICS_ETHERNET
#ifdef CONFIG_NET_STATISTICS_ETHERNET_VENDOR
	struct net_stats_eth_vendor eth_stats_vendor_data[MAX_VENDOR_STATS];
	char vendor_key_strings[MAX_VENDOR_STATS][16];
#endif /* CONFIG_NET_STATISTICS_ETHERNET_VENDOR */
	struct net_stats_eth eth_stats;
#endif /* CONFIG_NET_STATISTICS_ETHERNET */
#ifdef CONFIG_NRF71_WIFI_DATA_TX
	bool authorized;
	enum nrf_wifi_fmac_if_carr_state if_carr_state;
	struct k_work nrf_wifi_net_iface_work;
#endif /* CONFIG_NRF71_WIFI_DATA_TX */
#ifdef CONFIG_NRF71_WIFI_TX_INJECTION_SUPPORT
	/** Last base mode from WiFi mgmt set_mode (e.g. MONITOR/STA). Used when
	 *  building combined mode for TX injection so we send the intended base
	 *  even before the async mode event has been applied.
	 */
	unsigned char requested_wifi_mode;
#endif
#ifdef CONFIG_NRF71_WIFI_STA_SUPPORT
	unsigned int assoc_freq;
	struct wpa_signal_info *signal_info;
	struct wpa_conn_info *conn_info;
	struct zep_wpa_supp_dev_callbk_fns supp_callbk_fns;
	unsigned char twt_flows_map;
	unsigned char twt_flow_in_progress_map;
	struct wifi_ps_config *ps_info;
	bool ps_config_info_evnt;
	bool cookie_resp_received;
	uint64_t rssi_record_timestamp_us;
	signed short rssi;
	unsigned int tx_rate_kbps;
	/* Connect scan results database cached from the scan done event, read
	 * on the supplicant's get scan results call and freed right after.
	 */
	unsigned int connect_scan_db_addr;
	unsigned int connect_scan_res_cnt;
#endif /* CONFIG_NRF71_WIFI_STA_SUPPORT */
#ifdef CONFIG_NRF71_WIFI_AP_SUPPORT
	int inactive_time_sec;
	unsigned char pending_sta_addr[NRF_WIFI_ETH_ADDR_LEN];
#endif /* CONFIG_NRF71_WIFI_AP_SUPPORT */
#ifdef CONFIG_NRF71_WIFI_RPU_RECOVERY
	struct k_work nrf_wifi_rpu_recovery_work;
	struct k_work_delayable nrf_wifi_rpu_recovery_bringup_work;
#endif /* CONFIG_NRF71_WIFI_RPU_RECOVERY */
	int rts_threshold_value;
	unsigned short bss_max_idle_period;
};

struct nrf_wifi_vif_ctx_map {
	const char *ifname;
	struct nrf_wifi_vif_ctx_zep *vif_ctx;
};

struct nrf_wifi_ctx_zep {
	void *drv_priv_zep;
	void *rpu_ctx;
	struct nrf_wifi_vif_ctx_zep vif_ctx_zep[MAX_NUM_VIFS];
#ifdef CONFIG_NRF71_WIFI_UTIL_SHELL
	struct rpu_conf_params conf_params;
	unsigned int extended_sleep_sec;
	struct nrf_wifi_drv_dbg_stats drv_dbg_stats;
#endif /* CONFIG_NRF71_WIFI_UTIL_SHELL */
	unsigned char *extended_capa, *extended_capa_mask;
	unsigned int extended_capa_len;
	struct k_mutex rpu_lock;
#ifdef CONFIG_NRF71_WIFI_RPU_RECOVERY
	bool rpu_recovery_in_progress;
	k_timepoint_t rpu_recovery_quiet_end;
	k_timepoint_t rpu_recovery_retry_window_end;
	unsigned int rpu_recovery_retries;
	int rpu_recovery_success;
	int rpu_recovery_failure;
	int wdt_irq_received;
	int wdt_irq_ignored;
#endif /* CONFIG_NRF71_WIFI_RPU_RECOVERY */
	unsigned int phy_rf_params_addr[NUM_RF_PARAM_ADDRS];
	unsigned int vtf_buffer_start_address;
#if defined(CONFIG_NRF71_WIFI_TX_INJECTION_SUPPORT) || defined(CONFIG_NRF71_WIFI_MONITOR_SUPPORT)
	struct k_sem channel_set_done_sem;
	volatile int channel_set_status;
#endif
};

static inline struct nrf_wifi_fmac_vif_ctx *nrf_wifi_get_fmac_vif_ctx(
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep)
{
	struct nrf_wifi_ctx_zep *rpu_ctx_zep;
	struct nrf_wifi_sys_fmac_dev_ctx *sys_dev_ctx;

	/* "net iface down" parks vif_idx at MAX_NUM_VIFS but keeps the RPU context */
	if (!vif_ctx_zep || vif_ctx_zep->vif_idx >= MAX_NUM_VIFS) {
		return NULL;
	}

	rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;
	if (!rpu_ctx_zep || !rpu_ctx_zep->rpu_ctx) {
		return NULL;
	}

	sys_dev_ctx = wifi_dev_priv(rpu_ctx_zep->rpu_ctx);

	return sys_dev_ctx ? sys_dev_ctx->vif_ctx[vif_ctx_zep->vif_idx] : NULL;
}

/**
 * @brief Whether TKIP is in use for the group key or any peer on this VIF.
 *
 * With TKIP the UMAC computes the Michael MIC in software and writes it right
 * after the payload in the host TX buffer.
 */
static inline bool nrf_wifi_fmac_tkip_in_use(struct nrf_wifi_fmac_vif_ctx *fmac_vif)
{
	if (!fmac_vif || !fmac_vif->fmac_dev_ctx) {
		return false;
	}

	if (fmac_vif->groupwise_cipher == NRF_WIFI_FMAC_CIPHER_SUITE_TKIP) {
		return true;
	}

#if defined(CONFIG_NRF71_WIFI_STA_SUPPORT) || defined(CONFIG_NRF71_WIFI_MONITOR_SUPPORT)
	{
		struct nrf_wifi_sys_fmac_dev_ctx *sys_dev_ctx;
		unsigned int i;

		sys_dev_ctx = wifi_dev_priv(fmac_vif->fmac_dev_ctx);

		if (!sys_dev_ctx) {
			return false;
		}

		for (i = 0; i < MAX_PEERS; i++) {
			if (sys_dev_ctx->tx_config.peers[i].pairwise_cipher ==
			    NRF_WIFI_FMAC_CIPHER_SUITE_TKIP) {
				return true;
			}
		}
	}
#endif /* CONFIG_NRF71_WIFI_STA_SUPPORT || CONFIG_NRF71_WIFI_MONITOR_SUPPORT */

	return false;
}

#ifdef CONFIG_NRF71_WIFI_TCP_IP_CHKSUM_OFFLOAD_SUPPORT
/**
 * @brief Whether TCP/IP checksum offload to the RPU is allowed on this VIF.
 *
 * TKIP data uses software Michael MIC; do not offload checksums for TKIP PTK/GTK.
 */
static inline bool nrf_wifi_fmac_tcp_ip_chksum_offload_ok(struct nrf_wifi_fmac_vif_ctx *fmac_vif)
{
	return !nrf_wifi_fmac_tkip_in_use(fmac_vif);
}
#endif /* CONFIG_NRF71_WIFI_TCP_IP_CHKSUM_OFFLOAD_SUPPORT */

static inline bool nrf_wifi_txinjection_active(struct nrf_wifi_vif_ctx_zep *vif_ctx_zep)
{
#ifdef CONFIG_NRF71_WIFI_TX_INJECTION_SUPPORT
	struct nrf_wifi_fmac_vif_ctx *fmac_vif_ctx = nrf_wifi_get_fmac_vif_ctx(vif_ctx_zep);

	return fmac_vif_ctx && fmac_vif_ctx->txinjection_mode;
#else
	ARG_UNUSED(vif_ctx_zep);

	return false;
#endif /* CONFIG_NRF71_WIFI_TX_INJECTION_SUPPORT */
}

static inline void nrf_wifi_clear_txinjection(struct nrf_wifi_vif_ctx_zep *vif_ctx_zep)
{
#ifdef CONFIG_NRF71_WIFI_TX_INJECTION_SUPPORT
	struct nrf_wifi_fmac_vif_ctx *fmac_vif_ctx = nrf_wifi_get_fmac_vif_ctx(vif_ctx_zep);

	if (fmac_vif_ctx) {
		fmac_vif_ctx->txinjection_mode = false;
	}
#else
	ARG_UNUSED(vif_ctx_zep);
#endif /* CONFIG_NRF71_WIFI_TX_INJECTION_SUPPORT */
}

static inline void nrf_wifi_clear_session_state(struct nrf_wifi_vif_ctx_zep *vif_ctx_zep)
{
	nrf_wifi_clear_txinjection(vif_ctx_zep);
#ifdef CONFIG_NRF71_WIFI_DATA_TX
	vif_ctx_zep->authorized = false;
	vif_ctx_zep->if_carr_state = NRF_WIFI_FMAC_IF_CARR_STATE_OFF;
#endif /* CONFIG_NRF71_WIFI_DATA_TX */
}

static inline void nrf_wifi_refresh_oper_state(struct nrf_wifi_vif_ctx_zep *vif_ctx_zep)
{
#ifdef CONFIG_NRF71_WIFI_DATA_TX
	k_work_submit(&vif_ctx_zep->nrf_wifi_net_iface_work);
#else
	ARG_UNUSED(vif_ctx_zep);
#endif /* CONFIG_NRF71_WIFI_DATA_TX */
}

#ifdef CONFIG_NRF71_WIFI_DATA_TX
/* Single decision point for the dormant gate. Callers must hold vif_lock: this
 * reaches the FMAC device context through rpu_ctx, which is freed under that
 * lock.
 */
static inline bool nrf_wifi_iface_operational(struct nrf_wifi_vif_ctx_zep *vif_ctx_zep)
{
	if (vif_ctx_zep->if_carr_state != NRF_WIFI_FMAC_IF_CARR_STATE_ON) {
		return false;
	}

	if (vif_ctx_zep->if_type != NRF_WIFI_IFTYPE_STATION) {
		return true;
	}

	return vif_ctx_zep->authorized || nrf_wifi_txinjection_active(vif_ctx_zep);
}
#endif /* CONFIG_NRF71_WIFI_DATA_TX */

struct nrf_wifi_drv_priv_zep {
	struct nrf_wifi_fmac_priv *fmac_priv;
	struct nrf_wifi_ctx_zep rpu_ctx_zep;
};

extern struct nrf_wifi_drv_priv_zep rpu_drv_priv_zep;

#ifdef CONFIG_NRF71_WIFI_RPU_RECOVERY
void nrf_wifi_rpu_recovery_cb(void *vif_ctx,
			      void *event_data,
			      unsigned int event_len);
#endif /* CONFIG_NRF71_WIFI_RPU_RECOVERY */

enum nrf_wifi_status nrf_wifi_sys_fmac_dev_add_zep(struct nrf_wifi_drv_priv_zep *drv_priv_zep);
enum nrf_wifi_status nrf_wifi_sys_fmac_dev_rem_zep(struct nrf_wifi_drv_priv_zep *drv_priv_zep);

/**
 * @brief Check whether the RPU still holds a scan results database.
 *
 * @param vif_ctx_zep VIF context.
 *
 * @return true if a previous scan has not handed its database back yet.
 */
bool nrf_wifi_scan_db_held(struct nrf_wifi_vif_ctx_zep *vif_ctx_zep);

/**
 * @brief Allocate the scan results database for a scan about to be started.
 *
 * Fills in scan_db_addr and scan_db_len of @p scan_info and records the
 * database as owned by the RPU. The caller holds vif_lock and has checked
 * nrf_wifi_scan_db_held(). Call right before nrf_wifi_sys_fmac_scan() and
 * call nrf_wifi_scan_db_unsent() if the command could not be sent.
 *
 * @param vif_ctx_zep VIF context.
 * @param scan_info Scan command parameters.
 * @param len Database length in bytes, 0 if the scan needs none.
 *
 * @retval 0 On success.
 * @retval -ENOMEM Out of control pool memory.
 */
int nrf_wifi_scan_db_alloc(struct nrf_wifi_vif_ctx_zep *vif_ctx_zep,
			   struct nrf_wifi_umac_scan_info *scan_info, unsigned int len);

/**
 * @brief Free the scan results database of a scan command that was not sent.
 *
 * @param vif_ctx_zep VIF context.
 * @param scan_info Scan command parameters passed to nrf_wifi_scan_db_alloc().
 */
void nrf_wifi_scan_db_unsent(struct nrf_wifi_vif_ctx_zep *vif_ctx_zep,
			     struct nrf_wifi_umac_scan_info *scan_info);

/**
 * @brief Free a scan results database the RPU never handed back.
 *
 * Only call once the RPU can no longer write to it, i.e. after the VIF is
 * deleted or the RPU is powered off.
 *
 * @param vif_ctx_zep VIF context.
 */
void nrf_wifi_scan_db_release(struct nrf_wifi_vif_ctx_zep *vif_ctx_zep);
#endif /* __SYSTEM_CORE_H__ */
