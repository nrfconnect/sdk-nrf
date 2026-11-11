/*
 * Copyright (c) 2024 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @brief File containing FMAC interface specific definitions for the
 * Zephyr OS layer of the Wi-Fi driver.
 */

#include <common/mem_mgmt.h>
#include <stdlib.h>
#include <string.h>

#include <zephyr/init.h>
#include <zephyr/kernel.h>
#ifdef CONFIG_NET_L2_ETHERNET
#include <zephyr/net/ethernet.h>
#endif /* CONFIG_NET_L2_ETHERNET */

#include <zephyr/logging/log.h>
#include <zephyr/net/wifi_mgmt.h>

#ifdef CONFIG_NET_CONNECTION_MANAGER_CONNECTIVITY_WIFI_MGMT
#include <zephyr/net/conn_mgr_connectivity.h>
#include <zephyr/net/conn_mgr_connectivity_impl.h>
#include <zephyr/net/conn_mgr/connectivity_wifi_mgmt.h>
#endif /* CONFIG_NET_CONNECTION_MANAGER_CONNECTIVITY_WIFI_MGMT */

#include <common/status.h>
#include <common/rf_params.h>
#include <common/util.h>
#include <system/core.h>
#include <system/coex_notify.h>
#include <vtf_monitoring/vtf_monitoring.h>
#include <drivers/wifi/nrf71/nrf71_wifi_coex.h>

#ifdef CONFIG_NRF71_STA_SUPPORT
#include <zephyr/net/wifi_nm.h>
#include <system/wifi_mgmt_scan.h>
#include <system/wifi_mgmt.h>
#include <system/wpa_supp_if.h>
#else /* CONFIG_NRF71_STA_SUPPORT */
#include <system/wifi_mgmt_scan.h>
#include <system/wifi_mgmt.h>
#endif /* !CONFIG_NRF71_STA_SUPPORT */

#include <system/fmac_api.h>
#include <common/fw_if/nrf71_wifi_rf.h>

#define DT_DRV_COMPAT nordic_wlan
LOG_MODULE_REGISTER(wifi_nrf, CONFIG_WIFI_NRF71_LOG_LEVEL);

#define NRF_WIFI_SCAN_ABORT_TIMEOUT_MS 5000

struct nrf_wifi_drv_priv_zep rpu_drv_priv_zep;

#ifdef CONFIG_NET_L2_WIFI_MGMT
/* Priority of the thread that runs net_mgmt event handlers, as chosen by net_mgmt */
#if defined(CONFIG_NET_MGMT_EVENT_SYSTEM_WORKQUEUE)
#define NET_MGMT_HANDLER_PRIO CONFIG_SYSTEM_WORKQUEUE_PRIORITY
#elif defined(CONFIG_NET_MGMT_THREAD_PRIO_CUSTOM)
#define NET_MGMT_HANDLER_PRIO CONFIG_NET_MGMT_THREAD_PRIORITY
#elif defined(CONFIG_NET_TC_THREAD_COOPERATIVE)
#define NET_MGMT_HANDLER_PRIO K_PRIO_COOP(CONFIG_NUM_COOP_PRIORITIES - 1)
#else
#define NET_MGMT_HANDLER_PRIO K_PRIO_PREEMPT(CONFIG_NUM_PREEMPT_PRIORITIES - 1)
#endif

#if defined(CONFIG_NRF71_DISP_SCAN_RES_WQ_PRIO_CUSTOM)
#define DISP_SCAN_RES_WQ_PRIO CONFIG_NRF71_DISP_SCAN_RES_WQ_PRIORITY
#else
#define DISP_SCAN_RES_WQ_PRIO NET_MGMT_HANDLER_PRIO
#endif

BUILD_ASSERT(DISP_SCAN_RES_WQ_PRIO >= -CONFIG_NUM_COOP_PRIORITIES &&
	     DISP_SCAN_RES_WQ_PRIO < CONFIG_NUM_PREEMPT_PRIORITIES,
	     "Invalid display scan results workqueue priority");
#if !defined(CONFIG_NET_MGMT_EVENT_DIRECT)
BUILD_ASSERT(DISP_SCAN_RES_WQ_PRIO >= NET_MGMT_HANDLER_PRIO,
	     "Display scan results workqueue must not preempt the net_mgmt event handler");
#endif

K_THREAD_STACK_DEFINE(nrf_wifi_disp_scan_res_wq_stack, CONFIG_NRF71_DISP_SCAN_RES_WQ_STACK_SIZE);
static struct k_work_q nrf_wifi_disp_scan_res_wq;

static int nrf_wifi_disp_scan_res_wq_init(void)
{
	k_work_queue_init(&nrf_wifi_disp_scan_res_wq);
	k_work_queue_start(&nrf_wifi_disp_scan_res_wq,
			   nrf_wifi_disp_scan_res_wq_stack,
			   K_THREAD_STACK_SIZEOF(nrf_wifi_disp_scan_res_wq_stack),
			   DISP_SCAN_RES_WQ_PRIO,
			   NULL);
	k_thread_name_set(nrf_wifi_disp_scan_res_wq.thread_id, "nrf71_scan_res_wq");

	return 0;
}

SYS_INIT(nrf_wifi_disp_scan_res_wq_init, POST_KERNEL, 0);
#endif /* CONFIG_NET_L2_WIFI_MGMT */

/* 3 bytes for addreess, 3 bytes for length */
#define MAX_PKT_RAM_TX_ALIGN_OVERHEAD 6

#ifdef CONFIG_NRF71_DATA_TX

#define MAX_TX_FRAME_SIZE \
	(CONFIG_NRF_WIFI_IFACE_MTU + NRF_WIFI_FMAC_ETH_HDR_LEN + TX_BUF_HEADROOM)
#define TOTAL_TX_SIZE \
	(CONFIG_NRF71_MAX_TX_TOKENS * CONFIG_NRF71_TX_MAX_DATA_SIZE)
#define TOTAL_RX_SIZE \
	(CONFIG_NRF71_RX_NUM_BUFS * CONFIG_NRF71_RX_MAX_DATA_SIZE)

BUILD_ASSERT(CONFIG_NRF71_MAX_TX_TOKENS >= NRF_WIFI_FMAC_AC_MAX,
	     "At least one TX token per access category is required");
BUILD_ASSERT(CONFIG_NRF71_MAX_TX_AGGREGATION <= 15,
	     "Max TX aggregation is 15");
BUILD_ASSERT(CONFIG_NRF71_TX_MAX_DATA_SIZE >= MAX_TX_FRAME_SIZE,
	     "TX buffer size must be at least as big as the MTU and headroom");

BUILD_ASSERT(CONFIG_NRF71_TX_MAX_DATA_SIZE % 4 == 0,
	     "TX buffer size must be a multiple of 4");

static const unsigned char aggregation = 1;
static const unsigned char max_num_tx_agg_sessions = 4;
static const unsigned char max_num_rx_agg_sessions = 8;
static const unsigned char reorder_buf_size = CONFIG_NRF71_RX_NUM_BUFS / 2;
static const unsigned char max_rxampdu_size = MAX_RX_AMPDU_SIZE_64KB;

static const unsigned char max_tx_aggregation = CONFIG_NRF71_MAX_TX_AGGREGATION;

static const unsigned char rate_protection_type;
#endif /* CONFIG_NRF71_DATA_TX */

BUILD_ASSERT(CONFIG_NRF71_RX_MAX_DATA_SIZE % 4 == 0,
	     "RX buffer size must be a multiple of 4");

#define MAX_RX_QUEUES 3

static const unsigned int rx1_num_bufs = CONFIG_NRF71_RX_NUM_BUFS / MAX_RX_QUEUES;
static const unsigned int rx2_num_bufs = CONFIG_NRF71_RX_NUM_BUFS / MAX_RX_QUEUES;
static const unsigned int rx3_num_bufs = CONFIG_NRF71_RX_NUM_BUFS / MAX_RX_QUEUES;

static const unsigned int rx1_buf_sz = CONFIG_NRF71_RX_MAX_DATA_SIZE;
static const unsigned int rx2_buf_sz = CONFIG_NRF71_RX_MAX_DATA_SIZE;
static const unsigned int rx3_buf_sz = CONFIG_NRF71_RX_MAX_DATA_SIZE;

struct nrf_wifi_drv_priv_zep rpu_drv_priv_zep;
static K_MUTEX_DEFINE(reg_lock);

static void nrf_wifi_event_proc_scan_start_zep(
	void *if_priv,
	struct nrf_wifi_umac_event_trigger_scan *scan_start_event,
	unsigned int event_len)
{
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = NULL;

	vif_ctx_zep = if_priv;

	if (vif_ctx_zep->scan_type == SCAN_DISPLAY) {
		return;
	}

#ifdef CONFIG_NRF71_STA_SUPPORT
	nrf_wifi_wpa_supp_event_proc_scan_start(if_priv);
#endif /* CONFIG_NRF71_STA_SUPPORT */
}

bool nrf_wifi_scan_db_held(struct nrf_wifi_vif_ctx_zep *vif_ctx_zep)
{
	k_spinlock_key_t key = k_spin_lock(&vif_ctx_zep->scan_lock);
	bool held = vif_ctx_zep->scan_db_rpu != 0;

	k_spin_unlock(&vif_ctx_zep->scan_lock, key);

	return held;
}

int nrf_wifi_scan_db_alloc(struct nrf_wifi_vif_ctx_zep *vif_ctx_zep,
			   struct nrf_wifi_umac_scan_info *scan_info, unsigned int len)
{
	k_spinlock_key_t key;
	void *db;

	scan_info->scan_db_addr = 0;
	scan_info->scan_db_len = 0;

	if (!len) {
		return 0;
	}

	db = nrf_wifi_mem_zalloc(NRF_WIFI_MEM_POOL_TYPE_CTRL, len);
	if (!db) {
		LOG_ERR("%s: Unable to allocate %u bytes", __func__, len);
		return -ENOMEM;
	}

	scan_info->scan_db_addr = (unsigned int)(uintptr_t)db;
	scan_info->scan_db_len = len;

	/* Recorded before the command is sent: its scan done can arrive before
	 * nrf_wifi_sys_fmac_scan() returns.
	 */
	key = k_spin_lock(&vif_ctx_zep->scan_lock);
	vif_ctx_zep->scan_db_rpu = scan_info->scan_db_addr;
	k_spin_unlock(&vif_ctx_zep->scan_lock, key);

	return 0;
}

void nrf_wifi_scan_db_unsent(struct nrf_wifi_vif_ctx_zep *vif_ctx_zep,
			     struct nrf_wifi_umac_scan_info *scan_info)
{
	k_spinlock_key_t key;

	if (!scan_info->scan_db_addr) {
		return;
	}

	key = k_spin_lock(&vif_ctx_zep->scan_lock);
	vif_ctx_zep->scan_db_rpu = 0;
	k_spin_unlock(&vif_ctx_zep->scan_lock, key);

	nrf_wifi_mem_free(NRF_WIFI_MEM_POOL_TYPE_CTRL,
			  (void *)(uintptr_t)scan_info->scan_db_addr);
	scan_info->scan_db_addr = 0;
}

void nrf_wifi_scan_db_release(struct nrf_wifi_vif_ctx_zep *vif_ctx_zep)
{
	k_spinlock_key_t key = k_spin_lock(&vif_ctx_zep->scan_lock);
	unsigned int db = vif_ctx_zep->scan_db_rpu;

	vif_ctx_zep->scan_db_rpu = 0;
	vif_ctx_zep->scan_abort_sent = false;
	k_spin_unlock(&vif_ctx_zep->scan_lock, key);

	if (db) {
		LOG_WRN("%s: Freeing scan results database 0x%x the RPU never handed back",
			__func__, db);
		nrf_wifi_mem_free(NRF_WIFI_MEM_POOL_TYPE_CTRL, (void *)(uintptr_t)db);
	}
}

void nrf_wifi_event_proc_scan_done_zep(void *vif_ctx,
				       struct nrf_wifi_umac_event_scan_done *scan_done_event,
				       unsigned int event_len)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = NULL;
	unsigned int scan_db_addr;
	k_spinlock_key_t key;

	vif_ctx_zep = vif_ctx;

	if (!vif_ctx_zep) {
		LOG_ERR("%s: vif_ctx_zep is NULL", __func__);
		return;
	}

	LOG_DBG("%s: scan_done_event->scan_results_cnt = %d, scan_type = %d",
		__func__, scan_done_event->scan_results_cnt, vif_ctx_zep->scan_type);

	/* The database recorded at scan start is the one handed back, so a
	 * duplicate or stray scan done cannot free it twice or free a buffer
	 * the host never allocated.
	 */
	key = k_spin_lock(&vif_ctx_zep->scan_lock);
	scan_db_addr = vif_ctx_zep->scan_db_rpu;
	vif_ctx_zep->scan_db_rpu = 0;
	vif_ctx_zep->scan_abort_sent = false;
	k_spin_unlock(&vif_ctx_zep->scan_lock, key);

	if (scan_done_event->scan_db_addr != scan_db_addr) {
		LOG_WRN("%s: Scan done database 0x%x, expected 0x%x", __func__,
			scan_done_event->scan_db_addr, scan_db_addr);
	}

	switch (vif_ctx_zep->scan_type) {
#ifdef CONFIG_NET_L2_WIFI_MGMT
	case SCAN_DISPLAY: {
		unsigned int stale_db_addr;

		key = k_spin_lock(&vif_ctx_zep->scan_lock);
		stale_db_addr = vif_ctx_zep->scan_done_event.scan_db_addr;
		memcpy(&vif_ctx_zep->scan_done_event, scan_done_event,
		       MIN(event_len, sizeof(vif_ctx_zep->scan_done_event)));
		vif_ctx_zep->scan_done_event.scan_db_addr = scan_db_addr;
		k_spin_unlock(&vif_ctx_zep->scan_lock, key);

		if (stale_db_addr) {
			nrf_wifi_mem_free(NRF_WIFI_MEM_POOL_TYPE_CTRL,
					  (void *)(uintptr_t)stale_db_addr);
		}
		/* Deliver results outside the event context to avoid deadlock. Not on the
		 * system workqueue: delivery can block on a full net_mgmt queue, and the
		 * event consumers may need the system workqueue to make progress.
		 */
		k_work_submit_to_queue(&nrf_wifi_disp_scan_res_wq,
				       &vif_ctx_zep->disp_scan_res_work);
		break;
	}
#endif /* CONFIG_NET_L2_WIFI_MGMT */
#ifdef CONFIG_NRF71_STA_SUPPORT
	case SCAN_CONNECT:
#ifdef CONFIG_NRF_WIFI_CONNECT_SCAN_RESULTS_GDRAM
		/* Cache for the get scan results call, under vif_lock as the
		 * supplicant path reads and frees it; free any unread previous one.
		 */
		k_mutex_lock(&vif_ctx_zep->vif_lock, K_FOREVER);
		if (vif_ctx_zep->connect_scan_db_addr) {
			nrf_wifi_mem_free(NRF_WIFI_MEM_POOL_TYPE_CTRL,
					  (void *)(uintptr_t)vif_ctx_zep->connect_scan_db_addr);
		}
		vif_ctx_zep->connect_scan_db_addr = scan_db_addr;
		vif_ctx_zep->connect_scan_res_cnt = scan_done_event->scan_results_cnt;
		k_mutex_unlock(&vif_ctx_zep->vif_lock);
#endif /* CONFIG_NRF_WIFI_CONNECT_SCAN_RESULTS_GDRAM */
		nrf_wifi_wpa_supp_event_proc_scan_done(vif_ctx_zep,
						       scan_done_event,
						       event_len,
						       0);
		break;
#endif /* CONFIG_NRF71_STA_SUPPORT */
	default:
		LOG_ERR("%s: Scan type = %d not supported yet", __func__, vif_ctx_zep->scan_type);
		if (scan_db_addr) {
			nrf_wifi_mem_free(NRF_WIFI_MEM_POOL_TYPE_CTRL,
					  (void *)(uintptr_t)scan_db_addr);
		}
		return;
	}

	status = NRF_WIFI_STATUS_SUCCESS;
}

/* A timed out scan leaves its results database with the RPU, which may still
 * write to it. Ask the RPU to abort the scan: its scan done hands the database
 * back. The scan timeout work runs again after NRF_WIFI_SCAN_ABORT_TIMEOUT_MS
 * to report an RPU that answers neither.
 */
static void nrf_wifi_scan_db_reclaim(struct nrf_wifi_vif_ctx_zep *vif_ctx_zep,
				     struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx)
{
	k_spinlock_key_t key;

	if (!fmac_dev_ctx || !nrf_wifi_scan_db_held(vif_ctx_zep)) {
		return;
	}

	key = k_spin_lock(&vif_ctx_zep->scan_lock);
	vif_ctx_zep->scan_abort_sent = true;
	k_spin_unlock(&vif_ctx_zep->scan_lock, key);

	/* Armed before sending, so a quick scan done cancels it rather than
	 * racing with the next scan's timeout.
	 */
	k_work_schedule(&vif_ctx_zep->scan_timeout_work, K_MSEC(NRF_WIFI_SCAN_ABORT_TIMEOUT_MS));

	if (nrf_wifi_sys_fmac_abort_scan(fmac_dev_ctx, vif_ctx_zep->vif_idx) !=
	    NRF_WIFI_STATUS_SUCCESS) {
		LOG_ERR("%s: Failed to abort the timed out scan", __func__);
	}
}

static void nrf_wifi_scan_timeout_work(struct k_work *work)
{
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = NULL;
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = NULL;
	struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx = NULL;
	k_spinlock_key_t key;
	bool abort_sent;

	vif_ctx_zep = CONTAINER_OF(work, struct nrf_wifi_vif_ctx_zep, scan_timeout_work.work);
	rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;

	key = k_spin_lock(&vif_ctx_zep->scan_lock);
	abort_sent = vif_ctx_zep->scan_abort_sent;
	vif_ctx_zep->scan_abort_sent = false;
	k_spin_unlock(&vif_ctx_zep->scan_lock, key);

	if (abort_sent) {
		if (nrf_wifi_scan_db_held(vif_ctx_zep)) {
			nrf_wifi_drv_dbg_tmo(rpu_ctx_zep, NRF_WIFI_DRV_DBG_TMO_SCAN_ABORT);
			LOG_ERR("%s: RPU did not abort the scan, scans fail until interface reset",
				__func__);
		}
		return;
	}

	if (!vif_ctx_zep->scan_in_progress) {
		LOG_INF("%s: Scan not in progress", __func__);
		return;
	}

	fmac_dev_ctx = rpu_ctx_zep->rpu_ctx;
	nrf_wifi_drv_dbg_tmo(rpu_ctx_zep, NRF_WIFI_DRV_DBG_TMO_SCAN);

#ifdef CONFIG_NET_L2_WIFI_MGMT
	if (vif_ctx_zep->scan_type == SCAN_DISPLAY) {
		scan_result_cb_t cb;

		key = k_spin_lock(&vif_ctx_zep->scan_lock);
		cb = vif_ctx_zep->disp_scan_cb;
		/* A NULL callback means the result work already owns this scan */
		vif_ctx_zep->disp_scan_cb = NULL;
		k_spin_unlock(&vif_ctx_zep->scan_lock, key);

		if (!cb) {
			return;
		}

		cb(vif_ctx_zep->zep_net_if_ctx, -ETIMEDOUT, NULL);
	} else {
#endif /* CONFIG_NET_L2_WIFI_MGMT */
#ifdef CONFIG_NRF71_STA_SUPPORT
		/* WPA supplicant scan */
		union wpa_event_data event;
		struct scan_info *info = NULL;

		memset(&event, 0, sizeof(event));

		info = &event.scan_info;

		info->aborted = 0;
		info->external_scan = 0;
		info->nl_scan_event = 1;

		if (vif_ctx_zep->supp_drv_if_ctx &&
			vif_ctx_zep->supp_callbk_fns.scan_done) {
			vif_ctx_zep->supp_callbk_fns.scan_done(vif_ctx_zep->supp_drv_if_ctx,
							       &event);
		}
#endif /* CONFIG_NRF71_STA_SUPPORT */
#ifdef CONFIG_NET_L2_WIFI_MGMT
	}
#endif /* CONFIG_NET_L2_WIFI_MGMT */

	key = k_spin_lock(&vif_ctx_zep->scan_lock);
	vif_ctx_zep->scan_in_progress = false;
	k_spin_unlock(&vif_ctx_zep->scan_lock, key);

	nrf_wifi_scan_db_reclaim(vif_ctx_zep, fmac_dev_ctx);
#ifdef CONFIG_NRF_WIFI_RPU_RECOVERY
	if (fmac_dev_ctx && fmac_dev_ctx->fw_init_done && !fmac_dev_ctx->fw_deinit_done) {
		LOG_ERR("Scan response timeout, scheduling RPU recovery");
		nrf_wifi_sys_fmac_rpu_recovery_callback(fmac_dev_ctx, NULL, 0);
	}
#endif
}

void nrf_wifi_disp_scan_res_work_handler(struct k_work *work)
{
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = NULL;

	vif_ctx_zep = CONTAINER_OF(work, struct nrf_wifi_vif_ctx_zep, disp_scan_res_work);

	if (!vif_ctx_zep) {
		LOG_ERR("%s: vif_ctx_zep is NULL", __func__);
		return;
	}

	nrf_wifi_event_proc_disp_scan_res_zep(vif_ctx_zep,
					      &vif_ctx_zep->scan_done_event,
					      sizeof(vif_ctx_zep->scan_done_event));
}

#ifdef CONFIG_NRF71_STA_SUPPORT
static void nrf_wifi_process_rssi_from_rx(void *vif_ctx,
					  signed short signal)
{
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = vif_ctx;
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = NULL;
	struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx = NULL;

	vif_ctx_zep = vif_ctx;

	if (!vif_ctx_zep) {
		LOG_ERR("%s: vif_ctx_zep is NULL", __func__);
		return;
	}

	rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;

	if (!(rpu_ctx_zep && rpu_ctx_zep->rpu_ctx)) {
		LOG_ERR("%s: rpu_ctx_zep is NULL", __func__);
		return;
	}

	fmac_dev_ctx = rpu_ctx_zep->rpu_ctx;

	vif_ctx_zep->rssi = MBM_TO_DBM(signal);
	vif_ctx_zep->rssi_record_timestamp_us =
		k_ticks_to_us_floor64(k_uptime_ticks());
}

static void nrf_wifi_process_tx_rate_from_tx_done(void *vif_ctx,
						  unsigned int tx_rate_kbps)
{
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = vif_ctx;

	if (!vif_ctx_zep) {
		LOG_ERR("%s: vif_ctx_zep is NULL", __func__);
		return;
	}

	if (vif_ctx_zep->if_type != NRF_WIFI_IFTYPE_STATION) {
		return;
	}

	vif_ctx_zep->tx_rate_kbps = tx_rate_kbps;
}
#endif /* CONFIG_NRF71_STA_SUPPORT */

void nrf_wifi_event_get_reg_zep(void *vif_ctx,
				struct nrf_wifi_reg *get_reg_event,
				unsigned int event_len)
{
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = NULL;
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = NULL;
	struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx = NULL;

	LOG_DBG("%s: alpha2 = %c%c", __func__,
		get_reg_event->nrf_wifi_alpha2[0],
		get_reg_event->nrf_wifi_alpha2[1]);
	vif_ctx_zep = vif_ctx;

	if (!vif_ctx_zep) {
		LOG_ERR("%s: vif_ctx_zep is NULL", __func__);
		return;
	}

	rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;
	fmac_dev_ctx = rpu_ctx_zep->rpu_ctx;

	if (fmac_dev_ctx->alpha2_valid) {
		LOG_ERR("%s: Unsolicited regulatory get!", __func__);
		return;
	}

	memcpy(&fmac_dev_ctx->alpha2,
	       &get_reg_event->nrf_wifi_alpha2,
	       sizeof(get_reg_event->nrf_wifi_alpha2));

	fmac_dev_ctx->reg_chan_count = get_reg_event->num_channels;
	memcpy(fmac_dev_ctx->reg_chan_info,
	       &get_reg_event->chn_info,
	       fmac_dev_ctx->reg_chan_count *
	       sizeof(struct nrf_wifi_get_reg_chn_info));

	fmac_dev_ctx->alpha2_valid = true;
}

int nrf_wifi_reg_domain(const struct device *dev,
			struct net_if *iface __unused,
			struct wifi_reg_domain *reg_domain)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = NULL;
	struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx = NULL;
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = NULL;
	struct nrf_wifi_fmac_reg_info reg_domain_info = {0};
	struct wifi_reg_chan_info *chan_info = NULL;
	struct nrf_wifi_get_reg_chn_info *reg_domain_chan_info = NULL;
	int ret = -1;
	int chan_idx = 0;

	k_mutex_lock(&reg_lock, K_FOREVER);

	if (!dev || !reg_domain) {
		goto out;
	}

	vif_ctx_zep = dev->data;

	if (!vif_ctx_zep) {
		LOG_ERR("%s: vif_ctx_zep is NULL", __func__);
		goto out;
	}

	rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;

	if (!rpu_ctx_zep) {
		LOG_ERR("%s: rpu_ctx_zep is NULL", __func__);
		goto out;
	}

	fmac_dev_ctx = rpu_ctx_zep->rpu_ctx;
	if (!fmac_dev_ctx) {
		LOG_ERR("%s: fmac_dev_ctx is NULL", __func__);
		goto out;
	}

#if defined(CONFIG_NRF71_SCAN_ONLY) || defined(CONFIG_NRF71_MONITOR_SUPPORT)
	if (reg_domain->oper == WIFI_MGMT_SET) {
		memcpy(reg_domain_info.alpha2, reg_domain->country_code, WIFI_COUNTRY_CODE_LEN);

		reg_domain_info.force = reg_domain->force;

		status = nrf_wifi_fmac_set_reg(fmac_dev_ctx, &reg_domain_info);
		if (status != NRF_WIFI_STATUS_SUCCESS) {
			LOG_ERR("%s: Failed to set regulatory domain", __func__);
			goto out;
		}

		ret = 0;
		goto out;
	}
#endif /* CONFIG_NRF71_SCAN_ONLY || CONFIG_NRF71_MONITOR_SUPPORT */
	if (reg_domain->oper != WIFI_MGMT_GET) {
		LOG_ERR("%s: Invalid operation: %d", __func__, reg_domain->oper);
		goto out;
	}

	if (!reg_domain->chan_info)	{
		LOG_ERR("%s: Invalid regulatory info (NULL)\n", __func__);
		goto out;
	}

	status = nrf_wifi_fmac_get_reg(fmac_dev_ctx, &reg_domain_info);
	if (status != NRF_WIFI_STATUS_SUCCESS) {
		LOG_ERR("%s: Failed to get regulatory domain", __func__);
		goto out;
	}

	memcpy(reg_domain->country_code, reg_domain_info.alpha2, WIFI_COUNTRY_CODE_LEN);
	reg_domain->num_channels = reg_domain_info.reg_chan_count;

	for (chan_idx = 0; chan_idx < reg_domain_info.reg_chan_count; chan_idx++) {
		chan_info = &(reg_domain->chan_info[chan_idx]);
		reg_domain_chan_info = &(reg_domain_info.reg_chan_info[chan_idx]);
		chan_info->center_frequency = reg_domain_chan_info->center_frequency;
		chan_info->dfs = !!reg_domain_chan_info->dfs;
		chan_info->max_power = reg_domain_chan_info->max_power;
		chan_info->passive_only = !!reg_domain_chan_info->passive_channel;
		chan_info->supported = !!reg_domain_chan_info->supported;
	}

	ret = 0;
out:
	k_mutex_unlock(&reg_lock);
	return ret;
}

#ifdef CONFIG_NRF71_STA_SUPPORT
void nrf_wifi_event_proc_cookie_rsp(void *vif_ctx,
				    struct nrf_wifi_umac_event_cookie_rsp *cookie_rsp_event,
				    unsigned int event_len)
{
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = NULL;
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = NULL;
	struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx = NULL;

	vif_ctx_zep = vif_ctx;

	if (!vif_ctx_zep) {
		LOG_ERR("%s: vif_ctx_zep is NULL", __func__);
		return;
	}

	rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;
	fmac_dev_ctx = rpu_ctx_zep->rpu_ctx;

	LOG_DBG("%s: cookie_rsp_event->cookie = %llx", __func__, cookie_rsp_event->cookie);
	LOG_DBG("%s: host_cookie = %llx", __func__, cookie_rsp_event->host_cookie);
	LOG_DBG("%s: mac_addr = %x:%x:%x:%x:%x:%x", __func__,
		cookie_rsp_event->mac_addr[0],
		cookie_rsp_event->mac_addr[1],
		cookie_rsp_event->mac_addr[2],
		cookie_rsp_event->mac_addr[3],
		cookie_rsp_event->mac_addr[4],
		cookie_rsp_event->mac_addr[5]);

	vif_ctx_zep->cookie_resp_received = true;
	/* TODO: When supp_callbk_fns.mgmt_tx_status is implemented, add logic
	 * here to use the cookie and host_cookie to map requests to responses.
	 */
	if (vif_ctx_zep->supp_drv_if_ctx &&
	    vif_ctx_zep->supp_callbk_fns.cookie_event) {
		vif_ctx_zep->supp_callbk_fns.cookie_event(vif_ctx_zep->supp_drv_if_ctx,
							  cookie_rsp_event->host_cookie,
							  cookie_rsp_event->cookie);
	}
}
#endif /* CONFIG_NRF71_STA_SUPPORT */

void reg_change_callbk_fn(void *vif_ctx,
			  struct nrf_wifi_event_regulatory_change *reg_change_event,
			  unsigned int event_len)
{
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = NULL;
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = NULL;
	struct nrf_wifi_fmac_dev_ctx *fmac_dev_ctx = NULL;

	LOG_DBG("%s: Regulatory change event received", __func__);

	vif_ctx_zep = vif_ctx;

	if (!vif_ctx_zep) {
		LOG_ERR("%s: vif_ctx_zep is NULL", __func__);
		return;
	}

	rpu_ctx_zep = vif_ctx_zep->rpu_ctx_zep;
	if (!rpu_ctx_zep) {
		LOG_ERR("%s: rpu_ctx_zep is NULL", __func__);
		return;
	}

	fmac_dev_ctx = rpu_ctx_zep->rpu_ctx;
	if (!fmac_dev_ctx) {
		LOG_ERR("%s: fmac_dev_ctx is NULL", __func__);
		return;
	}

	if (!fmac_dev_ctx->waiting_for_reg_event) {
		LOG_DBG("%s: Unsolicited regulatory change event", __func__);
		/* TODO: Handle unsolicited regulatory change event */
		return;
	}

	fmac_dev_ctx->reg_change = nrf_wifi_mem_alloc(NRF_WIFI_MEM_POOL_TYPE_CTRL, sizeof(struct
							   nrf_wifi_event_regulatory_change));
	if (!fmac_dev_ctx->reg_change) {
		LOG_ERR("%s: Failed to allocate memory for reg_change", __func__);
		return;
	}

	memcpy(fmac_dev_ctx->reg_change,
	       reg_change_event,
	       sizeof(struct nrf_wifi_event_regulatory_change));
	fmac_dev_ctx->reg_set_status = true;
}

#if defined(CONFIG_NRF71_TX_INJECTION_SUPPORT) || defined(CONFIG_NRF71_MONITOR_SUPPORT)
void nrf_wifi_event_proc_channel_set_done_zep(void *os_vif_ctx,
					      struct nrf_wifi_event_set_channel *channel_event,
					      unsigned int event_len)
{
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = NULL;
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = NULL;

	(void)event_len;
	if (!channel_event) {
		return;
	}
	vif_ctx_zep = os_vif_ctx;
	rpu_ctx_zep = vif_ctx_zep ? vif_ctx_zep->rpu_ctx_zep : &rpu_drv_priv_zep.rpu_ctx_zep;
	if (rpu_ctx_zep) {
		rpu_ctx_zep->channel_set_status = channel_event->status;
		k_sem_give(&rpu_ctx_zep->channel_set_done_sem);
	}
}
#endif /* CONFIG_NRF71_TX_INJECTION_SUPPORT || CONFIG_NRF71_MONITOR_SUPPORT */

/**
 * @brief Get operating band bitmap from Kconfig (see NRF_WIFI_OP_BAND_* in
 * nrf71_wifi_ctrl.h / nrf71_wifi_common.h).
 *
 * @return Bitmap of bands (NRF_WIFI_OP_BAND_2GHZ, NRF_WIFI_OP_BAND_5GHZ,
 *         NRF_WIFI_OP_BAND_6GHZ).
 */
			    unsigned char get_nrf_wifi_op_band(void)
			    {
			    if (IS_ENABLED(CONFIG_NRF_WIFI_2G_BAND)) {
			    return NRF_WIFI_OP_BAND_2GHZ;
			    }
			    if (IS_ENABLED(CONFIG_NRF_WIFI_5G_BAND)) {
			    return NRF_WIFI_OP_BAND_5GHZ;
			    }
			    if (IS_ENABLED(CONFIG_NRF_WIFI_6G_BAND)) {
			    return NRF_WIFI_OP_BAND_6GHZ;
			    }
			    if (IS_ENABLED(CONFIG_NRF_WIFI_DUAL_BAND)) {
			    return NRF_WIFI_OP_BAND_2GHZ | NRF_WIFI_OP_BAND_5GHZ;
			    }
			    if (IS_ENABLED(CONFIG_NRF_WIFI_6G_SUPPORT)) {
			    return NRF_WIFI_OP_BAND_2GHZ | NRF_WIFI_OP_BAND_5GHZ | NRF_WIFI_OP_BAND_6GHZ;
			    }
			    return NRF_WIFI_OP_BAND_2GHZ | NRF_WIFI_OP_BAND_5GHZ;
			    }

enum nrf_wifi_status nrf_wifi_sys_fmac_dev_add_zep(struct nrf_wifi_drv_priv_zep *drv_priv_zep)
{
	enum nrf_wifi_status status = NRF_WIFI_STATUS_FAIL;
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = NULL;
	void *rpu_ctx = NULL;
	unsigned char op_band = nrf_wifi_utils_get_op_band();
#ifdef CONFIG_NRF71_LOW_POWER_SUPPORT
	int sleep_type = HW_SLEEP_ENABLE;
#endif /* CONFIG_NRF71_LOW_POWER_SUPPORT */
	struct nrf_wifi_tx_pwr_ctrl_params tx_pwr_ctrl_params;
	struct nrf_wifi_tx_pwr_ceil_params tx_pwr_ceil_params;
	unsigned int fw_ver = 0;

	rpu_ctx_zep = &drv_priv_zep->rpu_ctx_zep;

	rpu_ctx_zep->drv_priv_zep = drv_priv_zep;

	rpu_ctx = nrf_wifi_sys_fmac_dev_add(drv_priv_zep->fmac_priv, rpu_ctx_zep);

	if (!rpu_ctx) {
		LOG_ERR("%s: nrf_wifi_fmac_dev_add failed", __func__);
		rpu_ctx_zep = NULL;
		goto err;
	}

	rpu_ctx_zep->rpu_ctx = rpu_ctx;

	status = nrf_wifi_fmac_ver_get(rpu_ctx,
				       &fw_ver);

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		LOG_ERR("%s: FW version read failed", __func__);
		goto err;
	}

	LOG_DBG("Firmware (v%d.%d.%d.%d) booted successfully",
		NRF_WIFI_UMAC_VER(fw_ver),
		NRF_WIFI_UMAC_VER_MAJ(fw_ver),
		NRF_WIFI_UMAC_VER_MIN(fw_ver),
		NRF_WIFI_UMAC_VER_EXTRA(fw_ver));

	configure_tx_pwr_settings(&tx_pwr_ctrl_params,
				  &tx_pwr_ceil_params);

	status = nrf_wifi_fmac_config_rf_params(rpu_ctx_zep->rpu_ctx,
						rpu_ctx_zep->phy_rf_params_addr);
	if (status != NRF_WIFI_STATUS_SUCCESS) {
		LOG_ERR("%s: Failed to configure RF params", __func__);
		goto err;
	}

	/* Firmware reads 3 words from here; index 0 is the init word. */
	rpu_ctx_zep->vtf_buffer_start_address =
		(unsigned int)&vtf_snapshots[VTF_CH_BATTERY_VOLTAGE];

	status = nrf_wifi_sys_fmac_dev_init(
		rpu_ctx_zep->rpu_ctx,
#ifdef CONFIG_NRF71_LOW_POWER_SUPPORT
		sleep_type,
#endif /* CONFIG_NRF71_LOW_POWER_SUPPORT */
		NRF_WIFI_DEF_PHY_CALIB, op_band, IS_ENABLED(CONFIG_NRF_WIFI_BEAMFORMING),
		&tx_pwr_ctrl_params, &tx_pwr_ceil_params,
		STRINGIFY(CONFIG_NRF71_REG_DOMAIN), rpu_ctx_zep->phy_rf_params_addr,
			  rpu_ctx_zep->vtf_buffer_start_address);

	if (status != NRF_WIFI_STATUS_SUCCESS) {
		LOG_ERR("%s: nrf_wifi_sys_fmac_dev_init failed", __func__);
		goto err;
	}

	return status;
err:
	if (rpu_ctx) {
		nrf_wifi_fmac_dev_rem(rpu_ctx);
		rpu_ctx_zep->rpu_ctx = NULL;
	}
	return status;
}

enum nrf_wifi_status nrf_wifi_sys_fmac_dev_rem_zep(struct nrf_wifi_drv_priv_zep *drv_priv_zep)
{
	struct nrf_wifi_ctx_zep *rpu_ctx_zep = NULL;

	rpu_ctx_zep = &drv_priv_zep->rpu_ctx_zep;

	nrf_wifi_coex_dev_rem();

	nrf_wifi_sys_fmac_dev_deinit(rpu_ctx_zep->rpu_ctx);

	nrf_wifi_fmac_dev_rem(rpu_ctx_zep->rpu_ctx);

	memset(rpu_ctx_zep->phy_rf_params_addr, 0,
	       sizeof(rpu_ctx_zep->phy_rf_params_addr));
	/* vtf_snapshots is static, not heap: never free. */
	rpu_ctx_zep->vtf_buffer_start_address = 0;
	nrf_wifi_mem_free(NRF_WIFI_MEM_POOL_TYPE_CTRL, rpu_ctx_zep->extended_capa);
	rpu_ctx_zep->extended_capa = NULL;
	nrf_wifi_mem_free(NRF_WIFI_MEM_POOL_TYPE_CTRL, rpu_ctx_zep->extended_capa_mask);
	rpu_ctx_zep->extended_capa_mask = NULL;

	rpu_ctx_zep->rpu_ctx = NULL;
	LOG_DBG("%s: FMAC device removed", __func__);

	return NRF_WIFI_STATUS_SUCCESS;
}

#if defined(CONFIG_NRF71_SR_COEX_DRIVER) && !defined(CONFIG_NRF71_RADIO_TEST_MODE)
/* FMAC delivers CM2CD coexistence events (NRF_WIFI_EVENT_COEX_CONFIG) here;
 * forward the payload to the coexistence driver.
 */
static void nrf_wifi_coex_event_cb(void *os_dev_ctx, void *event, unsigned int len)
{
	ARG_UNUSED(os_dev_ctx);
	nrf71_wifi_coex_on_event(event, (size_t)len);
}
#endif /* CONFIG_NRF71_SR_COEX_DRIVER && !CONFIG_NRF71_RADIO_TEST_MODE */

static int nrf_wifi_sys_drv_main_zep(const struct device *dev)
{
	struct nrf_wifi_fmac_callbk_fns callbk_fns = { 0 };
	struct nrf_wifi_data_config_params data_config = { 0 };
	struct rx_buf_pool_params rx_buf_pools[MAX_NUM_OF_RX_QUEUES];
	struct nrf_wifi_vif_ctx_zep *vif_ctx_zep = dev->data;
	static unsigned char fixed_vif_cnt;

	if (fixed_vif_cnt >= MAX_NUM_VIFS) {
		LOG_ERR("%s: Max number of VIFs reached", __func__);
		return -ENOMEM;
	}

	/* Setup the linkage between the FMAC and the VIF contexts */
	vif_ctx_zep->rpu_ctx_zep = &rpu_drv_priv_zep.rpu_ctx_zep;
	k_mutex_init(&vif_ctx_zep->vif_lock);
	k_work_init_delayable(&vif_ctx_zep->scan_timeout_work,
			      nrf_wifi_scan_timeout_work);
	k_work_init(&vif_ctx_zep->disp_scan_res_work,
		    nrf_wifi_disp_scan_res_work_handler);

	vif_ctx_zep->bss_max_idle_period = USHRT_MAX;

	if (fixed_vif_cnt++ > 0) {
		/* FMAC is already initialized for VIF-0 */
		return 0;
	}

#ifdef CONFIG_NRF71_DATA_TX
	data_config.aggregation = aggregation;
	data_config.wmm = IS_ENABLED(CONFIG_NRF_WIFI_FEAT_WMM);
	data_config.max_num_tx_agg_sessions = max_num_tx_agg_sessions;
	data_config.max_num_rx_agg_sessions = max_num_rx_agg_sessions;
	data_config.max_tx_aggregation = max_tx_aggregation;
	data_config.reorder_buf_size = reorder_buf_size;
	data_config.max_rxampdu_size = max_rxampdu_size;
	data_config.rate_protection_type = rate_protection_type;
	callbk_fns.if_carr_state_chg_callbk_fn = nrf_wifi_if_carr_state_chg;
	callbk_fns.rx_frm_callbk_fn = nrf_wifi_if_rx_frm;
#endif /* CONFIG_NRF71_DATA_TX */
#if defined(CONFIG_NRF71_MONITOR_SUPPORT) || defined(CONFIG_NRF71_PROMISCUOUS_SUPPORT)
	callbk_fns.sniffer_callbk_fn = nrf_wifi_if_sniffer_rx_frm;
#endif /* CONFIG_NRF71_MONITOR_SUPPORT || CONFIG_NRF71_PROMISCUOUS_SUPPORT */
	rx_buf_pools[0].num_bufs = rx1_num_bufs;
	rx_buf_pools[1].num_bufs = rx2_num_bufs;
	rx_buf_pools[2].num_bufs = rx3_num_bufs;
	rx_buf_pools[0].buf_sz = rx1_buf_sz;
	rx_buf_pools[1].buf_sz = rx2_buf_sz;
	rx_buf_pools[2].buf_sz = rx3_buf_sz;

#ifdef CONFIG_NRF_WIFI_RPU_RECOVERY
	callbk_fns.rpu_recovery_callbk_fn = nrf_wifi_rpu_recovery_cb;
#endif /* CONFIG_NRF_WIFI_RPU_RECOVERY */
	callbk_fns.scan_start_callbk_fn = nrf_wifi_event_proc_scan_start_zep;
	callbk_fns.scan_done_callbk_fn = nrf_wifi_event_proc_scan_done_zep;
	callbk_fns.reg_change_callbk_fn = reg_change_callbk_fn;
	callbk_fns.event_get_reg = nrf_wifi_event_get_reg_zep;
#ifdef CONFIG_WIFI_MGMT_RAW_SCAN_RESULTS
	callbk_fns.rx_bcn_prb_resp_callbk_fn = nrf_wifi_rx_bcn_prb_resp_frm;
#endif /* CONFIG_WIFI_MGMT_RAW_SCAN_RESULTS */
#if defined(CONFIG_NRF71_STA_SUPPORT) || defined(CONFIG_NRF71_MONITOR_SUPPORT)
	callbk_fns.set_if_callbk_fn = nrf_wifi_set_iface_event_handler;
#endif /* CONFIG_NRF71_STA_SUPPORT || CONFIG_NRF71_MONITOR_SUPPORT */
#ifdef CONFIG_NRF71_STA_SUPPORT
	callbk_fns.twt_config_callbk_fn = nrf_wifi_event_proc_twt_setup_zep;
	callbk_fns.twt_teardown_callbk_fn = nrf_wifi_event_proc_twt_teardown_zep;
	callbk_fns.twt_sleep_callbk_fn = nrf_wifi_event_proc_twt_sleep_zep;
	callbk_fns.event_get_ps_info = nrf_wifi_event_proc_get_power_save_info;
	callbk_fns.cookie_rsp_callbk_fn = nrf_wifi_event_proc_cookie_rsp;
	callbk_fns.process_rssi_from_rx = nrf_wifi_process_rssi_from_rx;
	callbk_fns.process_tx_rate_from_tx_done = nrf_wifi_process_tx_rate_from_tx_done;
	callbk_fns.scan_res_callbk_fn = nrf_wifi_wpa_supp_event_proc_scan_res;
	callbk_fns.auth_resp_callbk_fn = nrf_wifi_wpa_supp_event_proc_auth_resp;
	callbk_fns.assoc_resp_callbk_fn = nrf_wifi_wpa_supp_event_proc_assoc_resp;
	callbk_fns.deauth_callbk_fn = nrf_wifi_wpa_supp_event_proc_deauth;
	callbk_fns.disassoc_callbk_fn = nrf_wifi_wpa_supp_event_proc_disassoc;
	callbk_fns.get_station_callbk_fn = nrf_wifi_wpa_supp_event_proc_get_sta;
	callbk_fns.get_interface_callbk_fn = nrf_wifi_wpa_supp_event_proc_get_if;
	callbk_fns.mgmt_tx_status = nrf_wifi_wpa_supp_event_mgmt_tx_status;
	callbk_fns.unprot_mlme_mgmt_rx_callbk_fn = nrf_wifi_wpa_supp_event_proc_unprot_mgmt;
	callbk_fns.event_get_wiphy = nrf_wifi_wpa_supp_event_get_wiphy;
	callbk_fns.mgmt_rx_callbk_fn = nrf_wifi_wpa_supp_event_mgmt_rx_callbk_fn;
	callbk_fns.get_conn_info_callbk_fn = nrf_wifi_supp_event_proc_get_conn_info;
	callbk_fns.roc_callbk_fn = nrf_wifi_supp_event_remain_on_channel;
	callbk_fns.roc_cancel_callbk_fn = nrf_wifi_supp_event_roc_cancel_complete;
#ifdef CONFIG_NRF71_AP_MODE
	callbk_fns.new_station_callbk_fn = nrf_wifi_wpa_supp_event_proc_new_sta;
#endif /* CONFIG_NRF71_AP_MODE */
#endif /* CONFIG_NRF71_STA_SUPPORT */
#if defined(CONFIG_NRF71_TX_INJECTION_SUPPORT) || defined(CONFIG_NRF71_MONITOR_SUPPORT)
	callbk_fns.channel_set_done_callbk_fn = nrf_wifi_event_proc_channel_set_done_zep;
#endif /* CONFIG_NRF71_TX_INJECTION_SUPPORT || CONFIG_NRF71_MONITOR_SUPPORT */
#if defined(CONFIG_NRF71_SR_COEX_DRIVER)
	callbk_fns.coex_event_callbk_fn = nrf_wifi_coex_event_cb;
#endif

	rpu_drv_priv_zep.fmac_priv = nrf_wifi_sys_fmac_init(&data_config,
							    rx_buf_pools,
							    &callbk_fns);

	if (rpu_drv_priv_zep.fmac_priv == NULL) {
		LOG_ERR("%s: nrf_wifi_fmac_init failed",
			__func__);
		goto err;
	}

#ifdef CONFIG_NRF71_DATA_TX
	struct nrf_wifi_sys_fmac_priv *sys_fpriv = NULL;

	sys_fpriv = wifi_fmac_priv(rpu_drv_priv_zep.fmac_priv);
	/* TODO: Revisit this */
	sys_fpriv->max_ampdu_len_per_token = 8192;
	/* Align to 4-byte */
	sys_fpriv->max_ampdu_len_per_token &= ~0x3;

	/* Alignment overhead for size based coalesce */
	sys_fpriv->avail_ampdu_len_per_token =
	sys_fpriv->max_ampdu_len_per_token -
		(MAX_PKT_RAM_TX_ALIGN_OVERHEAD * max_tx_aggregation);
#endif /* CONFIG_NRF71_DATA_TX */

	k_mutex_init(&rpu_drv_priv_zep.rpu_ctx_zep.rpu_lock);
#if defined(CONFIG_NRF71_TX_INJECTION_SUPPORT) || defined(CONFIG_NRF71_MONITOR_SUPPORT)
	k_sem_init(&rpu_drv_priv_zep.rpu_ctx_zep.channel_set_done_sem, 0, 1);
#endif /* CONFIG_NRF71_TX_INJECTION_SUPPORT || CONFIG_NRF71_MONITOR_SUPPORT */

	return 0;
err:
	return -1;
}

#ifdef CONFIG_NET_L2_WIFI_MGMT
static const struct wifi_mgmt_ops nrf_wifi_mgmt_ops = {
	.scan = nrf_wifi_disp_scan_zep,
#ifdef CONFIG_NET_STATISTICS_WIFI
	.get_stats = nrf_wifi_stats_get,
	.reset_stats = nrf_wifi_stats_reset,
#endif /* CONFIG_NET_STATISTICS_WIFI */
#if defined(CONFIG_NRF71_STA_SUPPORT) || defined(CONFIG_NRF71_MONITOR_SUPPORT)
	.reg_domain = nrf_wifi_reg_domain,
#endif /* CONFIG_NRF71_STA_SUPPORT || CONFIG_NRF71_MONITOR_SUPPORT */
#ifdef CONFIG_NRF71_STA_SUPPORT
	.set_power_save = nrf_wifi_set_power_save,
	.set_twt = nrf_wifi_set_twt,
	.get_power_save_config = nrf_wifi_get_power_save_config,
	.set_rts_threshold = nrf_wifi_set_rts_threshold,
	.get_rts_threshold = nrf_wifi_get_rts_threshold,
	.set_bss_max_idle_period = nrf_wifi_set_bss_max_idle_period,
#endif /* CONFIG_NRF71_STA_SUPPORT */
#ifdef CONFIG_NRF71_RAW_DATA_SUPPORT
	.mode = nrf_wifi_mode,
#endif /* CONFIG_NRF71_RAW_DATA_SUPPORT */
#if defined(CONFIG_NRF71_TX_INJECTION_SUPPORT) || defined(CONFIG_NRF71_MONITOR_SUPPORT)
	.channel = nrf_wifi_channel,
#endif /* CONFIG_NRF71_TX_INJECTION_SUPPORT || CONFIG_NRF71_MONITOR_SUPPORT */
#if defined(CONFIG_NRF71_MONITOR_SUPPORT) || defined(CONFIG_NRF71_PROMISCUOUS_SUPPORT)
	.filter = nrf_wifi_filter,
#endif /* CONFIG_NRF71_MONITOR_SUPPORT || CONFIG_NRF71_PROMISCUOUS_SUPPORT */
};
#endif /* CONFIG_NET_L2_WIFI_MGMT */

#ifdef CONFIG_NRF71_STA_SUPPORT
static const struct zep_wpa_supp_dev_ops wpa_supp_ops = {
	.init = nrf_wifi_wpa_supp_dev_init,
	.deinit = nrf_wifi_wpa_supp_dev_deinit,
	.scan2 = nrf_wifi_wpa_supp_scan2,
	.scan_abort = nrf_wifi_wpa_supp_scan_abort,
	.get_scan_results2 = nrf_wifi_wpa_supp_scan_results_get,
	.deauthenticate = nrf_wifi_wpa_supp_deauthenticate,
	.authenticate = nrf_wifi_wpa_supp_authenticate,
	.associate = nrf_wifi_wpa_supp_associate,
	.set_supp_port = nrf_wifi_wpa_set_supp_port,
	.tx_control_port = nrf_wifi_wpa_tx_control_port,
	.set_key = nrf_wifi_wpa_supp_set_key,
	.signal_poll = nrf_wifi_wpa_supp_signal_poll,
	.send_mlme = nrf_wifi_nl80211_send_mlme,
	.get_wiphy = nrf_wifi_supp_get_wiphy,
	.register_frame = nrf_wifi_supp_register_frame,
	.get_capa = nrf_wifi_supp_get_capa,
	.get_conn_info = nrf_wifi_supp_get_conn_info,
	.set_country = nrf_wifi_supp_set_country,
	.get_country = nrf_wifi_supp_get_country,
	.remain_on_channel = nrf_wifi_supp_remain_on_channel,
	.cancel_remain_on_channel = nrf_wifi_supp_cancel_remain_on_channel,
	.set_p2p_powersave = nrf_wifi_supp_set_p2p_powersave,
#ifdef CONFIG_NRF71_AP_SUPPORT
	.init_ap = nrf_wifi_wpa_supp_init_ap,
	.start_ap = nrf_wifi_wpa_supp_start_ap,
	.change_beacon = nrf_wifi_wpa_supp_change_beacon,
	.stop_ap = nrf_wifi_wpa_supp_stop_ap,
	.deinit_ap = nrf_wifi_wpa_supp_deinit_ap,
	.sta_add = nrf_wifi_wpa_supp_sta_add,
	.sta_remove = nrf_wifi_wpa_supp_sta_remove,
	.register_mgmt_frame = nrf_wifi_supp_register_mgmt_frame,
	.sta_set_flags = nrf_wifi_wpa_supp_sta_set_flags,
	.get_inact_sec = nrf_wifi_wpa_supp_sta_get_inact_sec,
#endif /* CONFIG_NRF71_AP_SUPPORT */
};
#endif /* CONFIG_NRF71_STA_SUPPORT */

#ifdef CONFIG_NET_L2_ETHERNET
static const struct net_wifi_mgmt_offload wifi_offload_ops = {
	.wifi_iface.iface_api.init = nrf_wifi_if_init_zep,
	.wifi_iface.start = nrf_wifi_if_start_zep,
	.wifi_iface.stop = nrf_wifi_if_stop_zep,
	.wifi_iface.set_config = nrf_wifi_if_set_config_zep,
	.wifi_iface.get_config = nrf_wifi_if_get_config_zep,
	.wifi_iface.get_capabilities = nrf_wifi_if_caps_get,
	.wifi_iface.send = nrf_wifi_if_send,
#ifdef CONFIG_NET_STATISTICS_ETHERNET
	.wifi_iface.get_stats_type = nrf_wifi_eth_stats_get_type,
#endif /* CONFIG_NET_STATISTICS_ETHERNET */
#ifdef CONFIG_NET_L2_WIFI_MGMT
	.wifi_mgmt_api = &nrf_wifi_mgmt_ops,
#endif /* CONFIG_NET_L2_WIFI_MGMT */
#ifdef CONFIG_NRF71_STA_SUPPORT
	.wifi_drv_ops = &wpa_supp_ops,
#endif /* CONFIG_NRF71_STA_SUPPORT */
};

ETH_NET_DEVICE_DT_INST_DEFINE(0,
			      nrf_wifi_sys_drv_main_zep, /* init_fn */
			      NULL, /* pm_action_cb */
			      &rpu_drv_priv_zep.rpu_ctx_zep.vif_ctx_zep[0], /* data */
			      NULL, /* cfg */
			      CONFIG_WIFI_INIT_PRIORITY, /* prio */
			      &wifi_offload_ops, /* api */
			      CONFIG_NRF_WIFI_IFACE_MTU); /*mtu */
#ifdef CONFIG_NRF71_DUAL_VIF_SUPPORT
/* Register second interface */
ETH_NET_DEVICE_DT_INST_DEFINE(1,
			      nrf_wifi_sys_drv_main_zep, /* init_fn */
			      NULL, /* pm_action_cb */
			      &rpu_drv_priv_zep.rpu_ctx_zep.vif_ctx_zep[1], /* data */
			      NULL, /* cfg */
			      CONFIG_WIFI_INIT_PRIORITY, /* prio */
			      &wifi_offload_ops, /* api */
			      CONFIG_NRF_WIFI_IFACE_MTU); /*mtu */
#endif /* CONFIG_NRF71_DUAL_VIF_SUPPORT */
#endif /* CONFIG_NET_L2_ETHERNET */

#ifdef CONFIG_NET_CONNECTION_MANAGER_CONNECTIVITY_WIFI_MGMT
CONNECTIVITY_WIFI_MGMT_BIND(Z_DEVICE_DT_DEV_ID(DT_DRV_INST(0)));
#endif /* CONFIG_NET_CONNECTION_MANAGER_CONNECTIVITY_WIFI_MGMT */
