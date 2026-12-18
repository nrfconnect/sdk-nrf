/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <stdbool.h>
#include <bootutil/image.h>
#include <zephyr/sys/printk.h>

fih_ret __real_bootutil_img_validate(struct boot_loader_state *state, struct image_header *header,
				     const struct flash_area *area, uint8_t *buffer,
				     uint32_t buffer_size, uint8_t *seed, int seed_size,
				     uint8_t *hash);

fih_ret __wrap_bootutil_img_validate(struct boot_loader_state *state, struct image_header *header,
				     const struct flash_area *area, uint8_t *buffer,
				     uint32_t buffer_size, uint8_t *seed, int seed_size,
				     uint8_t *hash)
{
	static bool injected;
	FIH_DECLARE(result, FIH_FAILURE);

	if (header->ih_ver.iv_major == 9 && !injected) {
		injected = true;
		printk("BC_RETRY: injected transient failure for dev image\n");
		FIH_RET(result);
	}

	FIH_CALL(__real_bootutil_img_validate, result, state, header, area, buffer, buffer_size,
		 seed, seed_size, hash);
	FIH_RET(result);
}
