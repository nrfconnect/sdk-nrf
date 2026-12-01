/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <errno.h>
#include <stdint.h>

#include <zephyr/ztest.h>

#include <bootloader/bl_mpc.h>
#include <hal/nrf_mpc.h>

#define HW_PERM_ALL                                                                                \
	(NRF_MPC_PERM_READ_MASK | NRF_MPC_PERM_WRITE_MASK | NRF_MPC_PERM_EXECUTE_MASK |            \
	 NRF_MPC_PERM_SECURE_MASK)

static uint8_t conflict_page[BL_MPC_REGION_GRANULARITY] __aligned(BL_MPC_REGION_GRANULARITY);

ZTEST(bl_mpc, test_locked_conflict)
{
	const struct bl_mpc_region requested = {
		.start = (uint32_t)(uintptr_t)conflict_page,
		.end = (uint32_t)(uintptr_t)(conflict_page + sizeof(conflict_page)),
		.permissions = BL_MPC_PERM_RW,
	};
	const nrf_mpc_override_config_t config = {
		.lock = true,
		.enable = true,
	};
	nrf_mpc_override_config_t unassigned;

	/* Overlapping overrides only add access rights, so a Secure RWX override is harmless. */
	nrf_mpc_override_startaddr_set(NRF_MPC00, 0U, requested.start);
	nrf_mpc_override_endaddr_set(NRF_MPC00, 0U, requested.end);
	nrf_mpc_override_perm_set(NRF_MPC00, 0U, HW_PERM_ALL);
	nrf_mpc_override_permmask_set(NRF_MPC00, 0U, HW_PERM_ALL);
	nrf_mpc_override_config_set(NRF_MPC00, 0U, &config);

	zassert_equal(bl_mpc_protect_and_lock(&requested, 1U), -EACCES);

	/* The rejected call must not have modified MPC00. */
	zassert_equal(nrf_mpc_override_startaddr_get(NRF_MPC00, 0U), requested.start);
	zassert_equal(nrf_mpc_override_endaddr_get(NRF_MPC00, 0U), requested.end);
	zassert_equal(nrf_mpc_override_perm_get(NRF_MPC00, 0U), HW_PERM_ALL);

	unassigned = nrf_mpc_override_config_get(NRF_MPC00, 1U);
	zassert_false(unassigned.enable);
	zassert_false(unassigned.lock);
}

ZTEST_SUITE(bl_mpc, NULL, NULL, NULL, NULL, NULL);
