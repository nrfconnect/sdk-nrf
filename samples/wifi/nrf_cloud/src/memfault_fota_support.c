/* Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <zephyr/dfu/mcuboot.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/logging/log_ctrl.h>
#include <zephyr/sys/reboot.h>
#include <memfault/components.h>
#include <net/fota_download.h>

#include "memfault_fota_support.h"
#include "cloud_connection.h"
#include "trace_events.h"

LOG_MODULE_REGISTER(memfault_fota_support, CONFIG_WIFI_NRF_CLOUD_LOG_LEVEL);

#define REBOOT_DELAY_MS 10000

/* Custom FOTA download callback (enabled through CONFIG_MEMFAULT_FOTA_DOWNLOAD_CALLBACK_CUSTOM)
 * so that the sample can cleanly disconnect from nRF Cloud before rebooting to apply the update.
 */
void memfault_fota_download_callback(const struct fota_download_evt *evt)
{
	switch (evt->id) {
	case FOTA_DOWNLOAD_EVT_FINISHED:
		LOG_INF("FOTA update downloaded, rebooting to apply it");
		disconnect_cloud();

		LOG_PANIC();
		k_msleep(REBOOT_DELAY_MS);
		sys_reboot(SYS_REBOOT_COLD);
		break;
	case FOTA_DOWNLOAD_EVT_ERROR:
		LOG_ERR("FOTA download failed, cause: %d", evt->cause);
		TRACE_EVENT(fota_download_failed, "FOTA download failed, cause: %d", evt->cause);
		break;
	case FOTA_DOWNLOAD_EVT_CANCELLED:
		LOG_ERR("FOTA download cancelled");
		break;
	default:
		break;
	}
}

void memfault_fota_support_init(void)
{
	/* Confirm the running image */
	if (!boot_is_img_confirmed()) {
		int err;

		LOG_INF("Confirming FOTA update image");

		err = boot_write_img_confirmed();
		if (err) {
			LOG_ERR("Failed to confirm FOTA update image, error: %d", err);
		}
	}
}
