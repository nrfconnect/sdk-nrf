/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/**
 * @file
 * @brief Wi-Fi DFU sample
 *
 * Connects to a Wi-Fi network and serves MCUmgr SMP over UDP, so that the application and,
 * when stored as a separate image, the nRF70 firmware patch can be updated over Wi-Fi.
 */

#include <zephyr/kernel.h>
#include <zephyr/dfu/mcuboot.h>
#include <zephyr/logging/log.h>
#include <zephyr/logging/log_ctrl.h>
#include <zephyr/net/conn_mgr_connectivity.h>
#include <zephyr/net/conn_mgr_monitor.h>
#include <zephyr/storage/flash_map.h>
#include <zephyr/sys/reboot.h>
#include <zephyr/sys/util.h>

LOG_MODULE_REGISTER(wifi_dfu, CONFIG_WIFI_DFU_SAMPLE_LOG_LEVEL);

/* MCUboot image N boots from slot<2 * N>_partition */
#define PRIMARY_SLOT_ID(n)                                                                         \
	COND_CODE_1(DT_NODE_EXISTS(DT_NODELABEL(slot##n##_partition)),                             \
		    (PARTITION_ID(slot##n##_partition)), (-1))

/**
 * @brief Image updated through MCUboot.
 */
struct dfu_image {
	/** MCUboot image number, negative if the image is not updatable. */
	int image;
	/** Human readable name. */
	const char *name;
};

static const struct dfu_image dfu_images[] = {
	{ CONFIG_MCUBOOT_APPLICATION_IMAGE_NUMBER, "Application" },
	{ CONFIG_MCUBOOT_WIFI_PATCHES_IMAGE_NUMBER, "nRF70 firmware patch" },
};

static const int primary_slots[] = {
	PRIMARY_SLOT_ID(0),
	PRIMARY_SLOT_ID(2),
	PRIMARY_SLOT_ID(4),
	PRIMARY_SLOT_ID(6),
};

/**
 * @brief Log the version of an image and check whether it runs in test mode.
 *
 * @param img Image to check.
 *
 * @retval true The image was just swapped in and waits to be confirmed.
 * @retval false The image is confirmed, or it is not updatable.
 */
static bool dfu_image_in_test(const struct dfu_image *img)
{
	struct mcuboot_img_header hdr;
	int area_id;
	int swap_type;
	int err;

	if ((img->image < 0) || ((size_t)img->image >= ARRAY_SIZE(primary_slots))) {
		return false;
	}

	area_id = primary_slots[img->image];
	if (area_id < 0) {
		return false;
	}

	err = boot_read_bank_header(area_id, &hdr, sizeof(hdr));
	if (err != 0) {
		LOG_WRN("%s: failed to read image header: %d", img->name, err);
	} else {
		LOG_INF("%s: image %d, version %u.%u.%u+%u", img->name, img->image,
			hdr.h.v1.sem_ver.major, hdr.h.v1.sem_ver.minor,
			hdr.h.v1.sem_ver.revision, hdr.h.v1.sem_ver.build_num);
	}

	swap_type = mcuboot_swap_type_multi(img->image);

	return swap_type == BOOT_SWAP_TYPE_REVERT;
}

int main(void)
{
	bool in_test[ARRAY_SIZE(dfu_images)];
	bool any_in_test = false;
	int err;

	for (size_t i = 0; i < ARRAY_SIZE(dfu_images); i++) {
		in_test[i] = dfu_image_in_test(&dfu_images[i]);
		if (in_test[i]) {
			LOG_INF("%s: running in test mode", dfu_images[i].name);
			any_in_test = true;
		}
	}

	conn_mgr_all_if_up(true);
	conn_mgr_all_if_connect(true);

	LOG_INF("Waiting for Wi-Fi connectivity");

	/*
	 * A test image is confirmed only once the device is reachable again. If the new
	 * application or nRF70 firmware patch cannot bring Wi-Fi up, reboot without confirming so
	 * that MCUboot restores the previous images instead of leaving the device unreachable.
	 */
	err = conn_mgr_wait_ready(CONN_MGR_READY_IPV4, NULL,
				  any_in_test ? K_SECONDS(CONFIG_WIFI_DFU_SAMPLE_CONFIRM_TIMEOUT)
					      : K_FOREVER);
	if (err != 0) {
		LOG_ERR("No connectivity with the new images (%d), rebooting to revert", err);
		LOG_PANIC();
		sys_reboot(SYS_REBOOT_COLD);
	}

	for (size_t i = 0; i < ARRAY_SIZE(dfu_images); i++) {
		if (!in_test[i]) {
			continue;
		}

		err = boot_write_img_confirmed_multi(dfu_images[i].image);
		if (err != 0) {
			LOG_ERR("%s: failed to confirm image: %d", dfu_images[i].name, err);
		} else {
			LOG_INF("%s: image confirmed", dfu_images[i].name);
		}
	}

	LOG_INF("MCUmgr SMP server listening on UDP port %d", CONFIG_MCUMGR_TRANSPORT_UDP_PORT);

	return 0;
}
