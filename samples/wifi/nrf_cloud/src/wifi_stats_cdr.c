/* Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/init.h>
#include <zephyr/logging/log.h>
#include <zephyr/net/net_if.h>
#include <zephyr/net/net_stats.h>
#include <memfault/core/custom_data_recording.h>

#include "wifi_stats_cdr.h"

LOG_MODULE_REGISTER(wifi_stats_cdr, CONFIG_WIFI_NRF_CLOUD_LOG_LEVEL);

static const char * const mimetypes[] = { "application/json" };

static char cdr_buf[512];
static size_t cdr_len;
/* Set once a snapshot is in cdr_buf, cleared when Memfault has read all of it */
static atomic_t cdr_pending;

static bool has_cdr_cb(sMemfaultCdrMetadata *metadata)
{
	if (!atomic_get(&cdr_pending)) {
		return false;
	}

	*metadata = (sMemfaultCdrMetadata){
		.start_time = { .type = kMemfaultCurrentTimeType_Unknown },
		.mimetypes = (const char **)mimetypes,
		.num_mimetypes = ARRAY_SIZE(mimetypes),
		.data_size_bytes = cdr_len,
		.collection_reason = "wifi_stats",
	};

	return true;
}

static bool read_data_cb(uint32_t offset, void *data, size_t data_len)
{
	if (offset + data_len > cdr_len) {
		return false;
	}

	memcpy(data, &cdr_buf[offset], data_len);

	return true;
}

static void mark_cdr_read_cb(void)
{
	atomic_clear(&cdr_pending);
}

static const sMemfaultCdrSourceImpl wifi_stats_cdr_source = {
	.has_cdr_cb = has_cdr_cb,
	.read_data_cb = read_data_cb,
	.mark_cdr_read_cb = mark_cdr_read_cb,
};

int wifi_stats_cdr_capture(void)
{
	struct net_if *iface = net_if_get_first_wifi();
	struct net_stats_wifi stats = { 0 };
	int len;
	int err;

	/* Don't overwrite a snapshot Memfault may be reading */
	if (atomic_get(&cdr_pending)) {
		LOG_WRN("Previous Wi-Fi statistics recording not uploaded yet");
		return -EBUSY;
	}

	if (!iface) {
		return -ENODEV;
	}

	err = net_mgmt(NET_REQUEST_STATS_GET_WIFI, iface, &stats, sizeof(stats));
	if (err) {
		LOG_ERR("Failed to get Wi-Fi statistics, error: %d", err);
		return err;
	}

	/* Format the statistics as JSON, matching mimetypes */
	len = snprintk(cdr_buf, sizeof(cdr_buf),
		       "{\"bytes_rx\":%llu,\"bytes_tx\":%llu,"
		       "\"pkts_rx\":%u,\"pkts_tx\":%u,"
		       "\"errors_rx\":%u,\"errors_tx\":%u,"
		       "\"unicast_rx\":%u,\"unicast_tx\":%u,"
		       "\"broadcast_rx\":%u,\"broadcast_tx\":%u,"
		       "\"multicast_rx\":%u,\"multicast_tx\":%u,"
		       "\"beacons_rx\":%u,\"beacons_missed\":%u,"
		       "\"overrun_count\":%u}",
		       (unsigned long long)stats.bytes.received,
		       (unsigned long long)stats.bytes.sent,
		       stats.pkts.rx, stats.pkts.tx,
		       stats.errors.rx, stats.errors.tx,
		       stats.unicast.rx, stats.unicast.tx,
		       stats.broadcast.rx, stats.broadcast.tx,
		       stats.multicast.rx, stats.multicast.tx,
		       stats.sta_mgmt.beacons_rx, stats.sta_mgmt.beacons_miss,
		       stats.overrun_count);
	if (len < 0 || len >= sizeof(cdr_buf)) {
		return -ENOMEM;
	}

	cdr_len = len;
	atomic_set(&cdr_pending, 1);

	LOG_INF("Captured Wi-Fi statistics recording (%d bytes)", len);

	return 0;
}

static int wifi_stats_cdr_init(void)
{
	if (!memfault_cdr_register_source(&wifi_stats_cdr_source)) {
		LOG_ERR("Failed to register the Wi-Fi statistics CDR source");
	}

	return 0;
}

SYS_INIT(wifi_stats_cdr_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
