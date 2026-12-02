/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/** @file
 *  @brief nRF71 HTOL host-only test harness (no patch merge at build)
 *
 *  LMAC/UMAC ROM patches must already be in flash (program once with nrfutil
 *  or west flash from samples/wifi/htol). This image is zephyr.hex only.
 *  The Zephyr nRF71 Wi-Fi driver and WPA supplicant are disabled.
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "htol_test_cmd.h"
#include "htol_test_status.h"
#include "htol_wicr_program.h"
#include "wifi_subsys_bringup.h"

LOG_MODULE_REGISTER(htol_host, CONFIG_LOG_DEFAULT_LEVEL);

int main(void)
{
	int err;

	err = htol_wicr_program();
	if (err != 0) {
		LOG_ERR("WICR programming failed (%d)", err);
		return err;
	}

	htol_wicr_log();

	err = htol_wifi_subsys_bringup();
	if (err != 0) {
		LOG_ERR("Bring-up failed (%d)", err);
		return err;
	}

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