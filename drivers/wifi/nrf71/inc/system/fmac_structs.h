/*
 * Copyright (c) 2024 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/** @file
 *
 * @addtogroup nrf_wifi_api FMAC API
 * @{
 *
 * @brief Header containing declarations for utility functions for
 * FMAC IF Layer of the Wi-Fi driver.
 */

#ifndef __FMAC_STRUCTS_H__
#define __FMAC_STRUCTS_H__

#include <zephyr/kernel.h>
#include <zephyr/sys/dlist.h>
#include <common/fw_if/nrf71_wifi_ctrl.h>
#include <common/fmac_structs_common.h>

#define MAX_PEERS NRF_WIFI_MAX_SAP_CLIENTS
#define MAX_SW_PEERS (MAX_PEERS + 1)
#define NRF_WIFI_AC_TWT_PRIORITY_EMERGENCY 0xFF
#define NRF_WIFI_MAGIC_NUM_RAWTX 0x12345678

/**
 * @brief WLAN access categories.
 *
 */
enum nrf_wifi_fmac_ac {
	/** Background access category. */
	NRF_WIFI_FMAC_AC_BK,
	/** Best-effort access category. */
	NRF_WIFI_FMAC_AC_BE,
	/** Video access category. */
	NRF_WIFI_FMAC_AC_VI,
	/** Voice access category. */
	NRF_WIFI_FMAC_AC_VO,
	/** Multicast access category. */
	NRF_WIFI_FMAC_AC_MC,
	/** Maximum number of WLAN access categories. */
	NRF_WIFI_FMAC_AC_MAX
};


/**
 * @brief The operational state of an interface.
 *
 */
enum nrf_wifi_fmac_if_op_state {
	/** Interface is non-operational. */
	NRF_WIFI_FMAC_IF_OP_STATE_DOWN,
	/** Interface is operational. */
	NRF_WIFI_FMAC_IF_OP_STATE_UP,
	/** Invalid value. Used for error checks. */
	NRF_WIFI_FMAC_IF_OP_STATE_INVALID
};


/**
 * @brief The carrier state of an interface.
 *
 */
enum nrf_wifi_fmac_if_carr_state {
	/** Interface is not ready. */
	NRF_WIFI_FMAC_IF_CARR_STATE_OFF,
	/** Interface is ready. */
	NRF_WIFI_FMAC_IF_CARR_STATE_ON,
	/** Invalid value. Used for error checks. */
	NRF_WIFI_FMAC_IF_CARR_STATE_INVALID
};

#if defined(CONFIG_NRF71_WIFI_MONITOR_SUPPORT) || defined(CONFIG_NRF71_WIFI_PROMISCUOUS_SUPPORT)
/**
 * @brief Structure to hold raw rx packet information.
 *
 * This structure holds the information to be sent to higher
 * layers on receive of a raw frame.
 */
struct raw_rx_pkt_header {
	/** Frequency on which this packet received. */
	unsigned short frequency;
	/** Signal strength of received packet. */
	signed short signal;
	/** Received packet type */
	unsigned char rate_flags;
	/** Data rate of the packet (MCS or Legacy). */
	unsigned char rate;
};
#endif /* CONFIG_NRF71_WIFI_MONITOR_SUPPORT || CONFIG_NRF71_WIFI_PROMISCUOUS_SUPPORT */

/**
 * @brief Callback functions to be invoked by UMAC IF layer when a particular event occurs.
 *
 * This structure contains function pointers to all the callback functions that
 * the UMAC IF layer needs to invoke for various events.
 */
struct nrf_wifi_fmac_callbk_fns {
	/** Callback function to be called when RPU recovery is required. */
	void (*rpu_recovery_callbk_fn)(void *os_vif_ctx,
	      void *event_data,
	      unsigned int event_len);

	/** Callback function to be called when a scan is started. */
	void (*scan_start_callbk_fn)(void *os_vif_ctx,
	      struct nrf_wifi_umac_event_trigger_scan *scan_start_event,
	      unsigned int event_len);

	/** Callback function to be called when a scan is done. */
	void (*scan_done_callbk_fn)(void *os_vif_ctx,
	      struct nrf_wifi_umac_event_scan_done *scan_done_event,
	      unsigned int event_len);

	/** Callback function to be called when a scan is aborted. */
	void (*scan_abort_callbk_fn)(void *os_vif_ctx,
	      struct nrf_wifi_umac_event_trigger_scan *scan_done_event,
	      unsigned int event_len);

	/** Callback function to be called when a scan result is received. */
	void (*scan_res_callbk_fn)(void *os_vif_ctx,
	      struct nrf_wifi_umac_event_new_scan_results *scan_res,
	      unsigned int event_len,
	      bool more_res);

	/** Callback function to be called when a display scan result is received. */
	void (*disp_scan_res_callbk_fn)(void *os_vif_ctx,
	      void *scan_res,
	      unsigned int event_len,
	      bool more_res);

#if defined(CONFIG_WIFI_MGMT_RAW_SCAN_RESULTS) || defined(__DOXYGEN__)
	/** Callback function to be called when a beacon/probe response is received. */
	void (*rx_bcn_prb_resp_callbk_fn)(void *os_vif_ctx,
	      void *frm,
	      unsigned short frequency,
	      signed short signal);
#endif /* CONFIG_WIFI_MGMT_RAW_SCAN_RESULTS */

	/** Callback function to be called when a get regulatory response is received. */
	void (*event_get_reg)(void *if_priv,
	      struct nrf_wifi_reg *get_reg,
	      unsigned int event_len);

#if defined(CONFIG_NRF71_WIFI_STA_SUPPORT) || defined(CONFIG_NRF71_WIFI_MONITOR_SUPPORT) || \
	defined(__DOXYGEN__)
	/** Callback function to be called when a set interface response is received. */
	void (*set_if_callbk_fn)(void *os_vif_ctx,
	      struct nrf_wifi_umac_event_set_interface *set_if_event,
	      unsigned int event_len);
#endif

#if defined(CONFIG_NRF71_WIFI_STA_SUPPORT) || defined(__DOXYGEN__)
	/** Callback function to be called when an interface association state changes. */
	enum nrf_wifi_status (*if_carr_state_chg_callbk_fn)(void *os_vif_ctx,
			      enum nrf_wifi_fmac_if_carr_state cs);

	/** Callback function to be called when a frame is received. */
	void (*rx_frm_callbk_fn)(void *os_vif_ctx,
	      void *frm);

	/** Callback function to be called when an authentication response is received. */
	void (*auth_resp_callbk_fn)(void *os_vif_ctx,
	      struct nrf_wifi_umac_event_mlme *auth_resp_event,
	      unsigned int event_len);

	/** Callback function to be called when an association response is received. */
	void (*assoc_resp_callbk_fn)(void *os_vif_ctx,
	      struct nrf_wifi_umac_event_mlme *assoc_resp_event,
	      unsigned int event_len);

	/** Callback function to be called when a deauthentication frame is received. */
	void (*deauth_callbk_fn)(void *os_vif_ctx,
	      struct nrf_wifi_umac_event_mlme *deauth_event,
	      unsigned int event_len);

	/** Callback function to be called when a disassociation frame is received. */
	void (*disassoc_callbk_fn)(void *os_vif_ctx,
	      struct nrf_wifi_umac_event_mlme *disassoc_event,
	      unsigned int event_len);

	/** Callback function to be called when a management frame is received. */
	void (*mgmt_rx_callbk_fn)(void *os_vif_ctx,
	      struct nrf_wifi_umac_event_mlme *mgmt_rx_event,
	      unsigned int event_len);

	/** Callback function to be called when an unprotected management frame is received. */
	void (*unprot_mlme_mgmt_rx_callbk_fn)(void *os_vif_ctx,
	      struct nrf_wifi_umac_event_mlme *unprot_mlme_event,
	      unsigned int event_len);

	/** Callback function to be called when a get TX power response is received. */
	void (*tx_pwr_get_callbk_fn)(void *os_vif_ctx,
	      struct nrf_wifi_umac_event_get_tx_power *info,
	      unsigned int event_len);

	/** Callback function to be called when a get channel response is received. */
	void (*chnl_get_callbk_fn)(void *os_vif_ctx,
	      struct nrf_wifi_umac_event_get_channel *info,
	      unsigned int event_len);

	/** Callback function to be called when a cookie response is received. */
	void (*cookie_rsp_callbk_fn)(void *os_vif_ctx,
	      struct nrf_wifi_umac_event_cookie_rsp *cookie_rsp,
	      unsigned int event_len);

	/** Callback function to be called when a TX status is received. */
	void (*tx_status_callbk_fn)(void *os_vif_ctx,
	      struct nrf_wifi_umac_event_mlme *tx_status_event,
	      unsigned int event_len);

	/** Callback function to be called when a remain on channel response is received. */
	void (*roc_callbk_fn)(void *os_vif_ctx,
	      struct nrf_wifi_event_remain_on_channel *roc_event,
	      unsigned int event_len);

	/** Callback function to be called when a remain on channel cancel response is received. */
	void (*roc_cancel_callbk_fn)(void *os_vif_ctx,
	      struct nrf_wifi_event_remain_on_channel *roc_cancel_event,
	      unsigned int event_len);

	/** Callback function to be called when a get station response is received. */
	void (*get_station_callbk_fn)(void *os_vif_ctx,
	      struct nrf_wifi_umac_event_new_station *info,
	      unsigned int event_len);

	/** Callback function to be called after a new station event has updated the peer table. */
	void (*new_station_callbk_fn)(void *os_vif_ctx,
	      struct nrf_wifi_umac_event_new_station *info,
	      unsigned int event_len);

	/** Callback function to be called when a get interface response is received. */
	void (*get_interface_callbk_fn)(void *os_vif_ctx,
	      struct nrf_wifi_interface_info *info,
	      unsigned int event_len);

	/** Callback function to be called when a management TX status is received. */
	void (*mgmt_tx_status)(void *if_priv,
	      struct nrf_wifi_umac_event_mlme *mlme_event,
	      unsigned int event_len);

	/** Callback function to be called when a TWT configuration response is received. */
	void (*twt_config_callbk_fn)(void *if_priv,
	      struct nrf_wifi_umac_cmd_config_twt *twt_config_event_info,
	      unsigned int event_len);

	/** Callback function to be called when a TWT teardown response is received. */
	void (*twt_teardown_callbk_fn)(void *if_priv,
	      struct nrf_wifi_umac_cmd_teardown_twt *twt_teardown_event_info,
	      unsigned int event_len);

	/** Callback function to be called when a get wiphy response is received. */
	void (*event_get_wiphy)(void *if_priv,
	      struct nrf_wifi_event_get_wiphy *get_wiphy,
	      unsigned int event_len);

	/** Callback function to be called when a TWT sleep response is received. */
	void (*twt_sleep_callbk_fn)(void *if_priv,
	      struct nrf_wifi_umac_event_twt_sleep *twt_sleep_event_info,
	      unsigned int event_len);

	/** Callback function to be called when a get power save information
	 * response is received.
	 */
	void (*event_get_ps_info)(void *if_priv,
	      struct nrf_wifi_umac_event_power_save_info *get_ps_config,
	      unsigned int event_len);

	/** Callback function to be called when a get connection info response is received. */
	void (*get_conn_info_callbk_fn)(void *os_vif_ctx,
	      struct nrf_wifi_umac_event_conn_info *info,
	      unsigned int event_len);

	/** Callback function to be called when rssi is to be processed from the received frame. */
	void (*process_rssi_from_rx)(void *os_vif_ctx,
	      signed short signal);

	/** Callback function to be called when TX PHY rate is to be processed from TX done. */
	void (*process_tx_rate_from_tx_done)(void *os_vif_ctx,
	      unsigned int tx_rate_kbps);
#endif /* CONFIG_NRF71_WIFI_STA_SUPPORT */
#if defined(CONFIG_NRF71_WIFI_MONITOR_SUPPORT) || defined(CONFIG_NRF71_WIFI_PROMISCUOUS_SUPPORT)
	/**
	 * Callback on raw RX in monitor or promiscuous mode.
	 *
	 * @p os_vif_ctx OS VIF context registered at interface add.
	 * @p frm Received frame payload (may be freed when @p pkt_free is true).
	 * @p raw_hdr PHY/MAC metadata for the frame.
	 * @p pkt_free When true, the driver may free @p frm after the callback returns.
	 */
	void (*sniffer_callbk_fn)(void *os_vif_ctx,
	      void *frm,
	      struct raw_rx_pkt_header *,
	      bool pkt_free);
#endif /* CONFIG_NRF71_WIFI_MONITOR_SUPPORT || CONFIG_NRF71_WIFI_PROMISCUOUS_SUPPORT */
	/**
	 * Callback on regulatory domain change events from the firmware.
	 *
	 * @p os_vif_ctx OS VIF context registered at interface add.
	 * @p reg_change Regulatory change event payload from the RPU.
	 * @p event_len Length of @p reg_change in bytes.
	 */
	void (*reg_change_callbk_fn)(void *os_vif_ctx,
	      struct nrf_wifi_event_regulatory_change *reg_change,
	      unsigned int event_len);
#if defined(CONFIG_NRF71_WIFI_TX_INJECTION_SUPPORT) || defined(CONFIG_NRF71_WIFI_MONITOR_SUPPORT)
	/** Callback when NRF_WIFI_EVENT_CHANNEL_SET_DONE is received. */
	void (*channel_set_done_callbk_fn)(void *os_vif_ctx,
	      struct nrf_wifi_event_set_channel *channel_event,
	      unsigned int event_len);
#endif /* CONFIG_NRF71_WIFI_TX_INJECTION_SUPPORT || CONFIG_NRF71_WIFI_MONITOR_SUPPORT */
	/** Callback when a coexistence (CM2CD) event NRF_WIFI_EVENT_COEX_CONFIG
	 *  is received. Delivers the coexistence event payload to the host
	 *  coexistence driver.
	 */
	void (*coex_event_callbk_fn)(void *os_dev_ctx, void *coex_event, unsigned int event_len);
};

#if defined(CONFIG_NRF71_WIFI_STA_SUPPORT) || defined(__DOXYGEN__)
/**
 * @brief The TWT sleep state of device.
 *
 */
enum nrf_wifi_fmac_twt_state {
	/** RPU in TWT sleep state. */
	NRF_WIFI_FMAC_TWT_STATE_SLEEP,
	/** RPU in TWT awake state. */
	NRF_WIFI_FMAC_TWT_STATE_AWAKE
};
#endif /* CONFIG_NRF71_WIFI_STA_SUPPORT */

#if defined(CONFIG_NRF71_WIFI_STA_SUPPORT) || defined(CONFIG_NRF71_WIFI_MONITOR_SUPPORT) || \
	defined(__DOXYGEN__)
/**
 * @brief Structure to hold peer context information.
 *
 * This structure holds context information for a peer that the RPU is
 * connected with.
 */
struct peers_info {
	/** Link when peer is on @ref tx_config::wakeup_client_q. */
	sys_dnode_t wakeup_node;
	/** Peer ID. */
	int peer_id;
	/** VIF index. */
	unsigned char if_idx;
	/** Power save state. */
	unsigned char ps_state;
	/** Legacy or HT/VHT/HE. */
	unsigned char is_legacy;
	/** QoS supported. */
	unsigned char qos_supported;
	/** Pending queue bitmap. */
	unsigned char pend_q_bmp __NRF_WIFI_ALIGN_4;
	/** Receiver address, this is programmed to nRF70, so, should be aligned to 4. */
	unsigned char ra_addr[NRF_WIFI_ETH_ADDR_LEN] __NRF_WIFI_ALIGN_4;
	/** Pairwise cipher. */
	unsigned int pairwise_cipher;
	/** 802.11 power save token count. */
	int ps_token_count;
	/** Port authorized */
	bool authorized;
};

#if defined(__DOXYGEN__) && !defined(CONFIG_NRF71_WIFI_MAX_TX_TOKENS)
/** Maximum number of TX tokens (comes from CONFIG_NRF71_WIFI_MAX_TX_TOKENS). */
#define CONFIG_NRF71_WIFI_MAX_TX_TOKENS 12
#endif

/**
 * @brief Structure to hold TX token (descriptor) debug statistics.
 *
 * These counters are purely for debugging TX performance issues: they show
 * how the TX tokens are being used, how well packets are being aggregated
 * into a single TX command and where packets are being held back or dropped
 * in the host.
 */
/** Number of buckets in the per-command token fill level histogram. */
#define TX_TOKEN_FILL_BUCKETS 10

struct tx_token_stats {
	/** Number of times each TX token (descriptor) was acquired from the free pool. */
	unsigned int token_acq[CONFIG_NRF71_WIFI_MAX_TX_TOKENS];
	/** Number of TX commands issued on each TX token. */
	unsigned int token_cmds[CONFIG_NRF71_WIFI_MAX_TX_TOKENS];
	/** Number of packets carried by each TX token. */
	unsigned int token_pkts[CONFIG_NRF71_WIFI_MAX_TX_TOKENS];
	/** Occupancy (packet data + per-packet headroom) carried by each token, in bytes. */
	unsigned long long token_bytes[CONFIG_NRF71_WIFI_MAX_TX_TOKENS];
	/** Highest number of packets carried by a single command, per token. */
	unsigned int token_max_pkts[CONFIG_NRF71_WIFI_MAX_TX_TOKENS];
	/** Highest occupancy carried by a single command, per token, in bytes. */
	unsigned int token_max_bytes[CONFIG_NRF71_WIFI_MAX_TX_TOKENS];
	/** Cycle stamp of the command in flight on each token, 0 if idle. */
	unsigned int token_issue_cyc[CONFIG_NRF71_WIFI_MAX_TX_TOKENS];
	/** Accumulated in-flight time (command issued to TX done), per token, in us. */
	unsigned long long token_inflight_us[CONFIG_NRF71_WIFI_MAX_TX_TOKENS];
	/** Longest in-flight time of a single command, per token, in us. */
	unsigned int token_max_inflight_us[CONFIG_NRF71_WIFI_MAX_TX_TOKENS];
	/** Number of commands currently in flight. */
	unsigned int cmds_in_flight;
	/** Highest number of commands in flight at once. */
	unsigned int max_cmds_in_flight;
	/** Cycle stamp of the last transition of cmds_in_flight through zero. */
	unsigned int pipe_transition_cyc;
	/** Time with at least one command in flight, in us. */
	unsigned long long pipe_busy_us;
	/** Time with no command in flight, in us. */
	unsigned long long pipe_idle_us;
	/** Cycle stamp of the start of the measurement window (last clear). */
	unsigned int window_start_cyc;
	/** Number of TX commands which carried (index + 1) packets. */
	unsigned int pkts_per_cmd[MAX_TX_AGG_SIZE];
	/** Per-command token fill level, in buckets of 10% of the per-token size cap. */
	unsigned int fill_hist[TX_TOKEN_FILL_BUCKETS];
	/** Number of TX commands passed to the RPU firmware. */
	unsigned int tx_cmds;
	/** Number of packets passed to the RPU firmware in all TX commands. */
	unsigned int tx_cmd_pkts;
	/** Total occupancy (data + headroom) of all TX commands, in bytes. */
	unsigned long long tx_cmd_bytes;
	/** Total packet data of all TX commands, in bytes. */
	unsigned long long tx_cmd_data_bytes;
	/** Highest occupancy of a single TX command, in bytes. */
	unsigned int max_cmd_bytes;
	/** Aggregation stopped because the per-token size cap was reached. */
	unsigned int aggr_stop_size;
	/** Aggregation stopped because the maximum aggregation count was reached. */
	unsigned int aggr_stop_count;
	/** Aggregation stopped because the next packet had a different SA/RA or peer is legacy. */
	unsigned int aggr_stop_mismatch;
	/** Aggregation stopped because the device entered TWT sleep. */
	unsigned int aggr_stop_twt;
	/** Aggregation stopped because the pending queue ran empty. */
	unsigned int aggr_stop_q_empty;
	/** Commands which had to fall back to a single packet. */
	unsigned int aggr_forced_single;
	/** Number of TX done events processed. */
	unsigned int tx_dones;
	/** Number of reserved (per-AC) token acquisitions, per AC. */
	unsigned int reserved_token_get[NRF_WIFI_FMAC_AC_MAX];
	/** Number of spare (shared) token acquisitions, per AC. */
	unsigned int spare_token_get[NRF_WIFI_FMAC_AC_MAX];
	/** Number of token requests which found all tokens busy, per AC.
	 *
	 * This is not an error: the packet is left on the pending queue and is
	 * picked up when a token completes, so under sustained traffic almost
	 * every request lands here while the tokens are in flight.
	 */
	unsigned int token_get_busy[NRF_WIFI_FMAC_AC_MAX];
	/** Number of token requests which found no token while the AC had none
	 *  in flight, per AC. Unlike @ref token_get_busy this is an anomaly:
	 *  the AC can make no progress at all.
	 */
	unsigned int token_get_starved[NRF_WIFI_FMAC_AC_MAX];
	/** Number of times a spare token was re-assigned to another AC on TX done. */
	unsigned int spare_token_ac_switch;
	/** Highest number of outstanding tokens seen, per AC. */
	unsigned int max_outstanding_descs[NRF_WIFI_FMAC_AC_MAX];
	/** Highest pending TX queue length seen, per AC. */
	unsigned int max_pending_qlen[NRF_WIFI_FMAC_AC_MAX];
	/** Packets dropped because the pending TX queue was full, per AC. */
	unsigned int pend_q_full_drops[NRF_WIFI_FMAC_AC_MAX];
	/** Packets queued in the host because no token was available. */
	unsigned int pkts_queued;
	/** Calls into the network interface TX entry point. */
	unsigned int if_send_calls;
	/** Network interface TX calls accepted by the FMAC TX path.
	 *
	 * Accepted only means the packet was taken over: nrf_wifi_fmac_tx()
	 * reports a packet held on the pending queue as success, so use
	 * @ref pkts_queued and the token counters to tell whether it was
	 * handed to the RPU firmware straight away.
	 */
	unsigned int if_send_accepted;
	/** Network interface TX drops due to network buffer allocation failure. */
	unsigned int if_drop_no_nbuf;
	/** Network interface TX drops due to an unknown peer. */
	unsigned int if_drop_unknown_peer;
	/** Network interface TX drops due to carrier down or unauthorized port. */
	unsigned int if_drop_not_ready;
	/** Network interface TX drops reported by the FMAC TX path. */
	unsigned int if_drop_fmac_fail;
};

/**
 * @brief Structure to hold transmit path context information.
 *
 */
struct tx_config {
	/** Mutex for atomic sections in the TX path. */
	struct k_mutex tx_lock;
	/** Set after @ref tx_init completes successfully. */
	bool tx_inited;
	/** Context information about peers that the RPU firmware is connected to. */
	struct peers_info peers[MAX_SW_PEERS];
	/** Coalesce count of TX frames. */
	unsigned int *send_pkt_coalesce_count_p;
	/** per-peer/per-AC queue for frames waiting to be passed to the RPU firmware for TX. */
	sys_dlist_t pend_pkt_q[MAX_SW_PEERS][NRF_WIFI_FMAC_AC_MAX];
	/** Peers which have woken up from 802.11 power save. */
	sys_dlist_t wakeup_client_q;
	/** Used to store tx descs(buff pool ids). */
	unsigned long *buf_pool_bmp_p;
	/** TX descriptors which have been queued to the RPU firmware. */
	unsigned int outstanding_descs[NRF_WIFI_FMAC_AC_MAX];
	/** Peer who will be get the next opportunity for TX. */
	unsigned int curr_peer_opp[NRF_WIFI_FMAC_AC_MAX];
	/** Access category which will get the next spare descriptor. */
	unsigned int next_spare_desc_ac;
	/** Frame context information. */
	struct tx_pkt_info *pkt_info_p;
	/** Map for the spare descriptor queues
	 *  - First four bits : Spare desc1 queue number,
	 *  - Second four bits: Spare desc2 queue number.
	 */
	unsigned int spare_desc_queue_map;
#if defined(CONFIG_NRF71_WIFI_TX_DONE_WQ_ENABLED) || defined(__DOXYGEN__)
	/** Deferred TX-done events for the TX-done work queue. */
	sys_dlist_t tx_done_event_q;
#endif /* CONFIG_NRF71_WIFI_TX_DONE_WQ_ENABLED */
	/** TX token debug statistics. */
	struct tx_token_stats token_stats;
};
#endif /* CONFIG_NRF71_WIFI_STA_SUPPORT || CONFIG_NRF71_WIFI_MONITOR_SUPPORT */

#if defined(CONFIG_NRF71_WIFI_RX_WQ_ENABLED) || defined(__DOXYGEN__)
/** RX work-queue list element (CTRL-pool copy of UMAC @c nrf_wifi_rx_buff). */
struct nrf_wifi_fmac_rx_node {
	sys_dnode_t node;
	struct nrf_wifi_rx_buff buff;
};
#endif /* CONFIG_NRF71_WIFI_RX_WQ_ENABLED */

#if defined(CONFIG_NRF71_WIFI_TX_DONE_WQ_ENABLED) || defined(__DOXYGEN__)
/** TX-done work-queue list element (CTRL-pool copy of UMAC @c nrf_wifi_tx_buff_done). */
struct nrf_wifi_fmac_tx_done_node {
	sys_dnode_t node;
	struct nrf_wifi_tx_buff_done buff;
};
#endif /* CONFIG_NRF71_WIFI_TX_DONE_WQ_ENABLED */

/**
 * @brief Structure to hold context information for the UMAC IF layer.
 *
 * This structure maintains the context information necessary for the
 * operation of the UMAC IF layer.
 */
struct nrf_wifi_sys_fmac_priv {
	/** Callback functions to be called on various events. */
	struct nrf_wifi_fmac_callbk_fns callbk_fns;
	/** Data path configuration parameters. */
	struct nrf_wifi_data_config_params data_config;
	/** RX buffer pool configuration data. */
	struct rx_buf_pool_params rx_buf_pools[MAX_NUM_OF_RX_QUEUES];
	/** Starting RX descriptor number for a RX buffer pool. */
	unsigned int rx_desc[MAX_NUM_OF_RX_QUEUES];
	/** Maximum number of host buffers needed for RX frames. */
	unsigned int num_rx_bufs;
#if defined(CONFIG_NRF71_WIFI_STA_SUPPORT)
	/** Maximum number of tokens available for TX. */
	unsigned char num_tx_tokens;
	/** Maximum number of TX tokens available reserved per AC. */
	unsigned char num_tx_tokens_per_ac;
	/** Number of spare tokens (common to all ACs) available for TX. */
	unsigned char num_tx_tokens_spare;
	/** Maximum supported AMPDU length per token. */
	unsigned int max_ampdu_len_per_token;
	/** Available (remaining) AMPDU length per token. */
	unsigned int avail_ampdu_len_per_token;
#endif /* CONFIG_NRF71_WIFI_STA_SUPPORT */
};

#ifdef CONFIG_NRF71_WIFI_TX_INJECTION_SUPPORT

/**
 * @brief Transmit modes for raw packets.
 *
 */
enum nrf_wifi_fmac_rawtx_mode {
	/** Legacy mode. */
	NRF_WIFI_FMAC_RAWTX_MODE_LEGACY,
	/** HT mode. */
	NRF_WIFI_FMAC_RAWTX_MODE_HT,
	/** VHT mode. */
	NRF_WIFI_FMAC_RAWTX_MODE_VHT,
	/** HE SU mode. */
	NRF_WIFI_FMAC_RAWTX_MODE_HE_SU,
	/** HE ER SU mode. */
	NRF_WIFI_FMAC_RAWTX_MODE_HE_ER_SU,
	/** HE TB mode. */
	NRF_WIFI_FMAC_RAWTX_MODE_HE_TB,
	/** Throughput max. */
	NRF_WIFI_FMAC_RAWTX_MODE_MAX
};

/**
 * @brief Structure to hold raw tx packet information.
 *
 * This structure holds the information sent by higher
 * layers to transmit a raw frame.
 */
struct raw_tx_pkt_header {
	/** magic number to identify a raw packet. */
	unsigned int magic_num;
	/** Data rate at which packet is to be transmitted. */
	unsigned char data_rate;
	/** Packet length. */
	unsigned short packet_length;
	/** Mode describing if packet is VHT, HT, HE or Legacy @ref nrf_wifi_fmac_mode. */
	unsigned char tx_mode;
	/** Wi-Fi access category mapping for packet @ref nrf_wifi_fmac_ac. */
	unsigned char queue;
	/**
	 * Padding to ensure sizeof(struct raw_tx_pkt_header) is 12 bytes
	 * (multiple of 4). This maintains 4-byte alignment of frame data
	 * after header is pulled, which is required for DMA operations.
	 */
	unsigned char reserved[3];
} __NRF_WIFI_PKD;

/**
 * @brief Structure to hold raw packet transmit statistics.
 *
 * This structure holds the raw packet
 * transmit statistics.
 */
struct raw_tx_stats {
	/** Total number of raw packets from stack. */
	unsigned int raw_pkts_from_stack;
	/** Total number of raw packets dropped. */
	unsigned int raw_pkt_send_failure;
	/** Total number of raw packets sent. */
	unsigned int raw_pkt_send_success;
};
#endif /* CONFIG_NRF71_WIFI_TX_INJECTION_SUPPORT */

/**
 * @brief Structure to hold per device context information for the UMAC IF layer.
 *
 * This structure maintains the context information necessary for
 * a single instance of a FullMAC-based RPU.
 */
struct nrf_wifi_sys_fmac_dev_ctx {
	/** Array of pointers to virtual interfaces created on this device. */
	struct nrf_wifi_fmac_vif_ctx *vif_ctx[MAX_NUM_VIFS];
#if defined(CONFIG_NRF71_WIFI_RX_WQ_ENABLED)
	/** Deferred RX processing work item. */
	struct k_work rx_work;
	/** Deferred RX events for @ref rx_work. */
	sys_dlist_t rx_event_q;
#endif /* CONFIG_NRF71_WIFI_RX_WQ_ENABLED */
	/** Host statistics. */
	struct rpu_host_stats host_stats;
	/** Number of interfaces in STA mode. */
	unsigned char num_sta;
	/** Number of interfaces in AP mode. */
	unsigned char num_ap;
	/** Queue for storing mapping info of RX buffers. */
	struct nrf_wifi_fmac_buf_map_info *rx_buf_info;
#if defined(CONFIG_NRF71_WIFI_STA_SUPPORT) || defined(CONFIG_NRF71_WIFI_MONITOR_SUPPORT)
	/** Context information related to TX path. */
	struct tx_config tx_config;
#endif
#if defined(CONFIG_NRF71_WIFI_STA_SUPPORT)
	/** TWT state of the RPU. */
	enum nrf_wifi_fmac_twt_state twt_sleep_status;
#if defined(CONFIG_NRF71_WIFI_TX_DONE_WQ_ENABLED)
	/** Deferred TX-done processing work item. */
	struct k_work tx_done_work;
#endif /* CONFIG_NRF71_WIFI_TX_DONE_WQ_ENABLED */
#endif /* CONFIG_NRF71_WIFI_STA_SUPPORT */
#ifdef CONFIG_NRF71_WIFI_TX_INJECTION_SUPPORT
	/** Last raw TX header fields used for offloaded raw transmission. */
	struct raw_tx_pkt_header raw_tx_config;
	/** Cumulative raw TX success and failure counters for the device. */
	struct raw_tx_stats raw_pkt_stats;
#endif /* CONFIG_NRF71_WIFI_TX_INJECTION_SUPPORT */
};

/**
 * @brief Structure to hold per VIF context information for the UMAC IF layer.
 *
 * This structure maintains the context information necessary for
 * a single instance of an VIF.
 */
struct nrf_wifi_fmac_vif_ctx {
	/** Handle to the FMAC IF abstraction layer. */
	struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx;
	/** Handle to the OS abstraction layer. */
	void *os_vif_ctx;
	/** MAC address of the VIF. */
	char mac_addr[NRF_WIFI_ETH_ADDR_LEN];
	/** Groupwise cipher being used on this VIF. */
	int groupwise_cipher;
	/** Set when the RPU has answered the last set interface flags command. */
	bool ifflags;
	/** Status the RPU returned for the last set interface flags command. */
	int ifflags_status;
	/** Interface type of this VIF. */
	int if_type;
	/** BSSID of the AP to which this VIF is connected (applicable only in STA mode). */
	unsigned char bssid[NRF_WIFI_ETH_ADDR_LEN];
	/** Mode setting for the current VIF */
	unsigned char mode;
#if defined(CONFIG_NRF71_WIFI_TX_INJECTION_SUPPORT) || defined(CONFIG_NRF71_WIFI_MONITOR_SUPPORT)
	/** Channel setting for the current VIF */
	unsigned char channel;
	/** TX injection mode setting */
	bool txinjection_mode;
#endif /* CONFIG_NRF71_WIFI_TX_INJECTION_SUPPORT || CONFIG_NRF71_WIFI_MONITOR_SUPPORT */
#if defined(CONFIG_NRF71_WIFI_MONITOR_SUPPORT) || defined(CONFIG_NRF71_WIFI_PROMISCUOUS_SUPPORT)
	/** Filter setting for Monitor and Promiscuous modes */
	unsigned char packet_filter;
#endif /* CONFIG_NRF71_WIFI_MONITOR_SUPPORT || CONFIG_NRF71_WIFI_PROMISCUOUS_SUPPORT */
#ifdef CONFIG_NRF71_WIFI_PROMISCUOUS_SUPPORT
	/** Promiscuous mode setting */
	bool promisc_mode;
#endif /* CONFIG_NRF71_WIFI_PROMISCUOUS_SUPPORT */
};

/**
 * @brief Structure to hold TX/RX buffer pool configuration data.
 *
 */
struct nrf_wifi_fmac_buf_map_info {
	/** Flag indicating whether the buffer is mapped or not. */
	bool mapped;
	/** The number of words in the buffer. */
	unsigned long nwb;
};


/**
 * @brief - Structure to hold per device host and firmware statistics.
 *
 */
struct rpu_sys_op_stats {
	/** Host statistics. */
	struct rpu_host_stats host;
	/** Firmware statistics. */
	struct rpu_sys_fw_stats fw;
};

/**
 * @}
 */
#endif /* __FMAC_STRUCTS_H__ */
