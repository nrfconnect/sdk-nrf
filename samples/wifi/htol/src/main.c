/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/** @file
 *  @brief Minimal nRF71 HTOL / Wi-Fi ROM patch test harness
 *
 *  Wi-Fi ROM patches are merged into the application image (see
 *  CONFIG_WIFI_NRF71_PATCH). The Zephyr nRF71 Wi-Fi driver and WPA
 *  supplicant are intentionally disabled; use this sample to exercise
 *  host-to-LMAC patch loading before pulling in the full Wi-Fi stack.
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "htol_test_cmd.h"
#include "htol_test_status.h"
#include "wifi_subsys_bringup.h"

LOG_MODULE_REGISTER(htol, CONFIG_LOG_DEFAULT_LEVEL);

int main(void)
{
	int err;

	err = htol_wifi_subsys_bringup();
	if (err != 0) {
		LOG_ERR("Bring-up failed (%d)", err);
		return err;
	}

	htol_wicr_log();

	if (CONFIG_HTOL_TEST_START_DELAY_MS > 0) {
		k_sleep(K_MSEC(CONFIG_HTOL_TEST_START_DELAY_MS));
	}

	err = htol_test_cmd_start();
	if (err != 0) {
		LOG_ERR("HTOL test start failed (%d)", err);
		return err;
	}

	/* Periodic output: firmware statistics from htol_status_mem only. */
	while (true) {
		k_sleep(K_SECONDS(CONFIG_HTOL_STATUS_POLL_INTERVAL_S));
		htol_test_status_log();
	}

	return 0;
}