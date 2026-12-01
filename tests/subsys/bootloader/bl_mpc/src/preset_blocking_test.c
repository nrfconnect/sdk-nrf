/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <stdint.h>

#include <zephyr/ztest.h>

#include <bootloader/bl_mpc.h>
#include <hal/nrf_mpc.h>

#include "bl_mpc_hw.h"

#define BLOCKING_OVERRIDE_FIRST BL_MPC_REGION_COUNT_MAX
#define OVERRIDE_COUNT		(BL_MPC_REGION_COUNT_MAX + BL_MPC_HW_BLOCKING_OVERRIDE_COUNT)
#define PRESET_OVERRIDE_INDEX	(OVERRIDE_COUNT - 1U)
#define HW_PERM_ALL                                                                                \
	(NRF_MPC_PERM_READ_MASK | NRF_MPC_PERM_WRITE_MASK | NRF_MPC_PERM_EXECUTE_MASK |            \
	 NRF_MPC_PERM_SECURE_MASK)

static uint8_t preset_page[BL_MPC_REGION_GRANULARITY] __aligned(BL_MPC_REGION_GRANULARITY);
static uint8_t requested_page[BL_MPC_REGION_GRANULARITY] __aligned(BL_MPC_REGION_GRANULARITY);

ZTEST(bl_mpc, test_preset_blocking_override)
{
	const struct bl_mpc_region requested = {
		.start = (uint32_t)(uintptr_t)requested_page,
		.end = (uint32_t)(uintptr_t)(requested_page + sizeof(requested_page)),
		.permissions = BL_MPC_PERM_RW,
	};
	const nrf_mpc_override_config_t config = {
		.lock = true,
		.enable = true,
	};
	nrf_mpc_override_config_t blocking;

	/* The access-blocking override blocks its range even with all permissions set. */
	nrf_mpc_override_startaddr_set(NRF_MPC00, PRESET_OVERRIDE_INDEX,
				       (uint32_t)(uintptr_t)preset_page);
	nrf_mpc_override_endaddr_set(NRF_MPC00, PRESET_OVERRIDE_INDEX,
				     (uint32_t)(uintptr_t)(preset_page + sizeof(preset_page)));
	nrf_mpc_override_perm_set(NRF_MPC00, PRESET_OVERRIDE_INDEX, HW_PERM_ALL);
	nrf_mpc_override_permmask_set(NRF_MPC00, PRESET_OVERRIDE_INDEX, HW_PERM_ALL);
	nrf_mpc_override_config_set(NRF_MPC00, PRESET_OVERRIDE_INDEX, &config);

	zassert_ok(bl_mpc_protect_and_lock(&requested, 1U));

	blocking = nrf_mpc_override_config_get(NRF_MPC00, PRESET_OVERRIDE_INDEX);
	zassert_true(blocking.enable);
	zassert_true(blocking.lock);
	zassert_equal(nrf_mpc_override_perm_get(NRF_MPC00, PRESET_OVERRIDE_INDEX), HW_PERM_ALL);
	zassert_equal(nrf_mpc_override_permmask_get(NRF_MPC00, PRESET_OVERRIDE_INDEX), HW_PERM_ALL);

	/* The other access-blocking overrides are locked disabled. */
	for (uint8_t i = BLOCKING_OVERRIDE_FIRST; i < PRESET_OVERRIDE_INDEX; i++) {
		blocking = nrf_mpc_override_config_get(NRF_MPC00, i);
		zassert_false(blocking.enable, "override %u", i);
		zassert_true(blocking.lock, "override %u", i);
	}
}

ZTEST_SUITE(bl_mpc, NULL, NULL, NULL, NULL, NULL);
