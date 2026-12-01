/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <string.h>

#include <zephyr/ztest.h>

#include <bootloader/bl_mpc.h>
#include <hal/nrf_mpc.h>

static NRF_MPC_Type fake_mpc;

#undef NRF_MPC00
#define NRF_MPC00 (&fake_mpc)

/* Built here so that MPC_INSTANCE, which expands NRF_MPC00 at each use, targets fake_mpc. */
#include "bl_mpc_hw_nrf.c"

#define BLOCKING_OVERRIDE_FIRST BL_MPC_REGION_COUNT_MAX
#define OVERRIDE_COUNT		(BL_MPC_REGION_COUNT_MAX + BL_MPC_HW_BLOCKING_OVERRIDE_COUNT)

#define PERM_R	     MPC_OVERRIDE_PERM_READ_Msk
#define PERM_W	     MPC_OVERRIDE_PERM_WRITE_Msk
#define PERM_X	     MPC_OVERRIDE_PERM_EXECUTE_Msk
#define PERM_SECATTR MPC_OVERRIDE_PERM_SECATTR_Msk

#define PERMMASK_ALL                                                                               \
	(MPC_OVERRIDE_PERMMASK_READ_Msk | MPC_OVERRIDE_PERMMASK_WRITE_Msk |                        \
	 MPC_OVERRIDE_PERMMASK_EXECUTE_Msk | MPC_OVERRIDE_PERMMASK_SECATTR_Msk)

#define OVERRIDE_LOCKED		MPC_OVERRIDE_CONFIG_LOCK_Msk
#define OVERRIDE_LOCKED_ENABLED (MPC_OVERRIDE_CONFIG_LOCK_Msk | MPC_OVERRIDE_CONFIG_ENABLE_Msk)

static void before(void *fixture)
{
	ARG_UNUSED(fixture);
	memset((void *)&fake_mpc, 0, sizeof(fake_mpc));
}

static void assert_override_programmed(uint8_t index, const struct bl_mpc_region *region,
				       uint32_t perm)
{
	zassert_equal(fake_mpc.OVERRIDE[index].STARTADDR, region->start, "override %u", index);
	zassert_equal(fake_mpc.OVERRIDE[index].ENDADDR, region->end, "override %u", index);
	zassert_equal(fake_mpc.OVERRIDE[index].PERM, perm, "override %u", index);
	zassert_equal(fake_mpc.OVERRIDE[index].PERMMASK, PERMMASK_ALL, "override %u", index);
	zassert_equal(fake_mpc.OVERRIDE[index].CONFIG, OVERRIDE_LOCKED_ENABLED, "override %u",
		      index);
}

ZTEST(bl_mpc_hw_nrf, test_write_encodes_region)
{
	static const struct {
		uint32_t permissions;
		uint32_t perm;
	} cases[] = {
		{0U, PERM_SECATTR},
		{BL_MPC_PERM_READ, PERM_SECATTR | PERM_R},
		{BL_MPC_PERM_WRITE, PERM_SECATTR | PERM_W},
		{BL_MPC_PERM_EXECUTE, PERM_SECATTR | PERM_X},
		{BL_MPC_PERM_ALL, PERM_SECATTR | PERM_R | PERM_W | PERM_X},
	};

	BUILD_ASSERT(ARRAY_SIZE(cases) <= BL_MPC_REGION_COUNT_MAX);

	/* Every region is Secure, and PERMMASK applies all permission bits. */
	for (uint8_t i = 0; i < ARRAY_SIZE(cases); i++) {
		const struct bl_mpc_region region = {
			.start = (i + 1U) * 0x10000U,
			.end = (i + 1U) * 0x10000U + BL_MPC_REGION_GRANULARITY,
			.permissions = cases[i].permissions,
		};

		bl_mpc_hw_override_write(i, &region);
		assert_override_programmed(i, &region, cases[i].perm);
	}
}

ZTEST(bl_mpc_hw_nrf, test_matches_detects_each_register)
{
	const struct bl_mpc_region region = {
		.start = 0x20000U,
		.end = 0x22000U,
		.permissions = BL_MPC_PERM_RX,
	};
	struct bl_mpc_region other = region;
	const struct {
		volatile uint32_t *reg;
		uint32_t flip;
	} changes[] = {
		{&fake_mpc.OVERRIDE[0].STARTADDR, BL_MPC_REGION_GRANULARITY},
		{&fake_mpc.OVERRIDE[0].ENDADDR, BL_MPC_REGION_GRANULARITY},
		{&fake_mpc.OVERRIDE[0].PERM, PERM_W},
		{&fake_mpc.OVERRIDE[0].PERM, PERM_SECATTR},
		{&fake_mpc.OVERRIDE[0].PERMMASK, MPC_OVERRIDE_PERMMASK_SECATTR_Msk},
	};

	bl_mpc_hw_override_write(0U, &region);
	zassert_true(bl_mpc_hw_override_matches(0U, &region));

	/* A change in any compared register is a mismatch. */
	for (size_t i = 0; i < ARRAY_SIZE(changes); i++) {
		uint32_t saved = *changes[i].reg;

		*changes[i].reg = saved ^ changes[i].flip;
		zassert_false(bl_mpc_hw_override_matches(0U, &region), "change %zu", i);
		*changes[i].reg = saved;
	}

	other.permissions = BL_MPC_PERM_RW;
	zassert_false(bl_mpc_hw_override_matches(0U, &other));
}

ZTEST(bl_mpc_hw_nrf, test_config_get_decodes_config)
{
	static const struct {
		uint32_t config;
		bool enabled;
		bool locked;
	} cases[] = {
		{0U, false, false},
		{MPC_OVERRIDE_CONFIG_ENABLE_Msk, true, false},
		{MPC_OVERRIDE_CONFIG_LOCK_Msk, false, true},
		{OVERRIDE_LOCKED_ENABLED, true, true},
	};

	for (size_t i = 0; i < ARRAY_SIZE(cases); i++) {
		bool enabled;
		bool locked;

		fake_mpc.OVERRIDE[1].CONFIG = cases[i].config;
		bl_mpc_hw_override_config_get(1U, &enabled, &locked);
		zassert_equal(enabled, cases[i].enabled, "case %zu", i);
		zassert_equal(locked, cases[i].locked, "case %zu", i);
	}
}

ZTEST(bl_mpc_hw_nrf, test_lock_disabled_clears_enable)
{
	fake_mpc.OVERRIDE[2].CONFIG = MPC_OVERRIDE_CONFIG_ENABLE_Msk;

	bl_mpc_hw_override_lock_disabled(2U);
	zassert_equal(fake_mpc.OVERRIDE[2].CONFIG, OVERRIDE_LOCKED);
}

ZTEST(bl_mpc_hw_nrf, test_protect_and_lock_registers)
{
	const struct bl_mpc_region regions[] = {
		{
			.start = 0x00000000U,
			.end = 0x00010000U,
			.permissions = BL_MPC_PERM_RX,
		},
		{
			.start = 0x20000000U,
			.end = 0x20004000U,
			.permissions = BL_MPC_PERM_RW,
		},
	};

	zassert_ok(bl_mpc_protect_and_lock(regions, ARRAY_SIZE(regions)));

	assert_override_programmed(0U, &regions[0], PERM_SECATTR | PERM_R | PERM_X);
	assert_override_programmed(1U, &regions[1], PERM_SECATTR | PERM_R | PERM_W);

	/* Unassigned general overrides and the access-blocking overrides are locked disabled. */
	for (uint8_t i = ARRAY_SIZE(regions); i < OVERRIDE_COUNT; i++) {
		zassert_equal(fake_mpc.OVERRIDE[i].CONFIG, OVERRIDE_LOCKED, "override %u", i);
	}

	/* Reserved overrides are not touched. */
	for (uint8_t i = OVERRIDE_COUNT; i < MPC_OVERRIDE_MaxCount; i++) {
		zassert_equal(fake_mpc.OVERRIDE[i].CONFIG, 0U, "override %u", i);
		zassert_equal(fake_mpc.OVERRIDE[i].STARTADDR, 0U, "override %u", i);
		zassert_equal(fake_mpc.OVERRIDE[i].ENDADDR, 0U, "override %u", i);
		zassert_equal(fake_mpc.OVERRIDE[i].PERM, 0U, "override %u", i);
		zassert_equal(fake_mpc.OVERRIDE[i].PERMMASK, 0U, "override %u", i);
	}
}

ZTEST(bl_mpc_hw_nrf, test_preset_blocking_override_registers)
{
	const struct bl_mpc_region region = {
		.start = 0x00000000U,
		.end = 0x00010000U,
		.permissions = BL_MPC_PERM_RX,
	};

	for (uint8_t i = BLOCKING_OVERRIDE_FIRST; i < OVERRIDE_COUNT; i++) {
		memset((void *)&fake_mpc, 0, sizeof(fake_mpc));

		/* An access-blocking override blocks its range even with all permissions set. */
		fake_mpc.OVERRIDE[i].PERM = PERM_SECATTR | PERM_R | PERM_W | PERM_X;
		fake_mpc.OVERRIDE[i].PERMMASK = PERMMASK_ALL;
		fake_mpc.OVERRIDE[i].CONFIG = OVERRIDE_LOCKED_ENABLED;

		zassert_ok(bl_mpc_protect_and_lock(&region, 1U), "override %u", i);
		zassert_equal(fake_mpc.OVERRIDE[i].CONFIG, OVERRIDE_LOCKED_ENABLED, "override %u",
			      i);
		zassert_equal(fake_mpc.OVERRIDE[i].PERMMASK, PERMMASK_ALL, "override %u", i);

		/* The other access-blocking overrides are locked disabled. */
		for (uint8_t j = BLOCKING_OVERRIDE_FIRST; j < OVERRIDE_COUNT; j++) {
			if (j != i) {
				zassert_equal(fake_mpc.OVERRIDE[j].CONFIG, OVERRIDE_LOCKED,
					      "override %u, preset %u", j, i);
			}
		}
	}
}

ZTEST_SUITE(bl_mpc_hw_nrf, NULL, NULL, before, NULL, NULL);
