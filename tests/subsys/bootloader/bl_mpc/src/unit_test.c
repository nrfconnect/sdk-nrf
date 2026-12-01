/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <errno.h>
#include <stdint.h>

#include <zephyr/fff.h>
#include <zephyr/ztest.h>

#include <bootloader/bl_mpc.h>

#include "bl_mpc_hw.h"
#include "bl_mpc_hw_fake.h"

#define BLOCKING_OVERRIDE_FIRST BL_MPC_REGION_COUNT_MAX
#define OVERRIDE_COUNT		(BL_MPC_REGION_COUNT_MAX + BL_MPC_HW_BLOCKING_OVERRIDE_COUNT)

static const struct bl_mpc_region regions[] = {
	{
		.start = 0x1000U,
		.end = 0x2000U,
		.permissions = BL_MPC_PERM_RX,
	},
	{
		.start = 0x3000U,
		.end = 0x5000U,
		.permissions = BL_MPC_PERM_RW,
	},
};

static void before(void *fixture)
{
	ARG_UNUSED(fixture);
	fake_mpc_reset();
}

static void assert_mpc_unmodified(void)
{
	zassert_equal(fake_mpc_write_count_get(), 0U);
	zassert_equal(fake_mpc_disable_count_get(), 0U);
}

static void valid_regions_fill(struct bl_mpc_region *list, size_t count)
{
	for (size_t i = 0; i < count; i++) {
		list[i].start = (2U * i + 1U) * BL_MPC_REGION_GRANULARITY;
		list[i].end = list[i].start + BL_MPC_REGION_GRANULARITY;
		list[i].permissions = BL_MPC_PERM_RX;
	}
}

ZTEST(bl_mpc, test_invalid_region_list)
{
	zassert_equal(bl_mpc_protect_and_lock(NULL, 1U), -EINVAL);
	zassert_equal(bl_mpc_protect_and_lock(regions, 0U), -EINVAL);
	assert_mpc_unmodified();
}

ZTEST(bl_mpc, test_too_many_regions)
{
	struct bl_mpc_region list[BL_MPC_REGION_COUNT_MAX + 1];

	valid_regions_fill(list, ARRAY_SIZE(list));
	zassert_equal(bl_mpc_protect_and_lock(list, ARRAY_SIZE(list)), -ENOSPC);
	assert_mpc_unmodified();
}

ZTEST(bl_mpc, test_misaligned_region)
{
	struct bl_mpc_region invalid = regions[0];

	/* Misaligned start address. */
	invalid.start++;
	zassert_equal(bl_mpc_protect_and_lock(&invalid, 1U), -EINVAL);

	/* Misaligned end address. */
	invalid = regions[0];
	invalid.end++;
	zassert_equal(bl_mpc_protect_and_lock(&invalid, 1U), -EINVAL);
	assert_mpc_unmodified();
}

ZTEST(bl_mpc, test_invalid_region_range)
{
	struct bl_mpc_region invalid = regions[0];

	/* End address same as start address. */
	invalid.end = invalid.start;
	zassert_equal(bl_mpc_protect_and_lock(&invalid, 1U), -EINVAL);

	/* End address before start address. */
	invalid = regions[0];
	invalid.end = invalid.start - BL_MPC_REGION_GRANULARITY;
	zassert_equal(bl_mpc_protect_and_lock(&invalid, 1U), -EINVAL);
	assert_mpc_unmodified();
}

ZTEST(bl_mpc, test_invalid_permissions)
{
	struct bl_mpc_region invalid = regions[0];

	/* Invalid permission bits. */
	invalid.permissions = ~(uint32_t)BL_MPC_PERM_ALL;
	zassert_equal(bl_mpc_protect_and_lock(&invalid, 1U), -EINVAL);
	assert_mpc_unmodified();
}

ZTEST(bl_mpc, test_invalid_region_after_valid)
{
	struct bl_mpc_region list[] = {regions[0], regions[1]};

	/* Every region must be validated before MPC is modified. */
	list[1].end++;
	zassert_equal(bl_mpc_protect_and_lock(list, ARRAY_SIZE(list)), -EINVAL);
	assert_mpc_unmodified();
}

ZTEST(bl_mpc, test_no_permissions)
{
	struct bl_mpc_region region = regions[0];

	/* A region without permissions is valid and denies read, write, and execute access. */
	region.permissions = 0U;
	zassert_ok(bl_mpc_protect_and_lock(&region, 1U));
	zassert_equal(fake_mpc_override_get(0U)->region.permissions, 0U);
}

ZTEST(bl_mpc, test_max_regions)
{
	struct bl_mpc_region list[BL_MPC_REGION_COUNT_MAX];

	valid_regions_fill(list, ARRAY_SIZE(list));

	/* All general overrides are assigned, so only access-blocking overrides are disabled. */
	zassert_ok(bl_mpc_protect_and_lock(list, ARRAY_SIZE(list)));
	zassert_equal(fake_mpc_write_count_get(), BL_MPC_REGION_COUNT_MAX);
	zassert_equal(fake_mpc_disable_count_get(), BL_MPC_HW_BLOCKING_OVERRIDE_COUNT);

	for (uint8_t i = BLOCKING_OVERRIDE_FIRST; i < OVERRIDE_COUNT; i++) {
		zassert_false(fake_mpc_override_get(i)->enabled, "override %u", i);
		zassert_true(fake_mpc_override_get(i)->locked, "override %u", i);
	}
}

ZTEST(bl_mpc, test_program_and_lock)
{
	zassert_ok(bl_mpc_protect_and_lock(regions, ARRAY_SIZE(regions)));
	zassert_equal(fake_mpc_write_count_get(), ARRAY_SIZE(regions));

	/* Requested overrides must be enabled, locked, and match their regions. */
	for (uint8_t i = 0; i < ARRAY_SIZE(regions); i++) {
		const struct fake_mpc_override *state = fake_mpc_override_get(i);

		zassert_true(state->enabled);
		zassert_true(state->locked);
		zassert_mem_equal(&state->region, &regions[i], sizeof(regions[i]));
	}

	/* Unassigned general overrides must be disabled and locked. */
	for (uint8_t i = ARRAY_SIZE(regions); i < BL_MPC_REGION_COUNT_MAX; i++) {
		const struct fake_mpc_override *state = fake_mpc_override_get(i);

		zassert_false(state->enabled);
		zassert_true(state->locked);
	}

	/* The access-blocking overrides must also be disabled and locked. */
	for (uint8_t i = BLOCKING_OVERRIDE_FIRST; i < OVERRIDE_COUNT; i++) {
		const struct fake_mpc_override *state = fake_mpc_override_get(i);

		zassert_false(state->enabled, "override %u", i);
		zassert_true(state->locked, "override %u", i);
	}
}

ZTEST(bl_mpc, test_barrier_order)
{
	int data_sync = -1;
	int instruction_sync = -1;

	zassert_ok(bl_mpc_protect_and_lock(regions, ARRAY_SIZE(regions)));
	zassert_true(fff.call_history_idx < FFF_CALL_HISTORY_LEN, "call history overflow");

	/* MPC writes must complete before the barriers, and readback must follow them. */
	for (int i = 0; i < (int)fff.call_history_idx; i++) {
		fff_function_t call = fff.call_history[i];

		if (call == (fff_function_t)bl_mpc_hw_data_sync) {
			zassert_equal(data_sync, -1, "data barrier issued twice");
			data_sync = i;
		} else if (call == (fff_function_t)bl_mpc_hw_instruction_sync) {
			zassert_equal(instruction_sync, -1, "instruction barrier issued twice");
			instruction_sync = i;
		} else if (call == (fff_function_t)bl_mpc_hw_override_write ||
			   call == (fff_function_t)bl_mpc_hw_override_lock_disabled) {
			zassert_equal(data_sync, -1, "MPC written after the data barrier");
		} else if (call == (fff_function_t)bl_mpc_hw_override_matches) {
			zassert_true(instruction_sync >= 0, "readback before instruction barrier");
		}
	}

	zassert_true(data_sync >= 0, "data barrier not issued");
	zassert_true(instruction_sync > data_sync, "instruction barrier not after data barrier");
}

ZTEST(bl_mpc, test_reject_repeat)
{
	zassert_ok(bl_mpc_protect_and_lock(regions, ARRAY_SIZE(regions)));

	uint32_t write_count = fake_mpc_write_count_get();
	uint32_t disable_count = fake_mpc_disable_count_get();

	/* A repeated call must be rejected without modifying MPC again. */
	zassert_equal(bl_mpc_protect_and_lock(regions, ARRAY_SIZE(regions)), -EACCES);
	zassert_equal(fake_mpc_write_count_get(), write_count);
	zassert_equal(fake_mpc_disable_count_get(), disable_count);
}

ZTEST(bl_mpc, test_locked_disabled_override)
{
	const struct fake_mpc_override state = {
		.locked = true,
	};

	/* A locked override must be rejected even when it is disabled. */
	fake_mpc_override_set(0U, &state);
	zassert_equal(bl_mpc_protect_and_lock(regions, ARRAY_SIZE(regions)), -EACCES);
	zassert_equal(fake_mpc_write_count_get(), 0U);
	zassert_equal(fake_mpc_disable_count_get(), 0U);
}

ZTEST(bl_mpc, test_enabled_override_in_each_index)
{
	const struct fake_mpc_override state = {
		.enabled = true,
	};

	/* Check all general overrides and the access-blocking overrides. */
	for (uint8_t i = 0; i < OVERRIDE_COUNT; i++) {
		fake_mpc_reset();
		fake_mpc_override_set(i, &state);

		/* A conflict must be rejected before MPC is modified. */
		zassert_equal(bl_mpc_protect_and_lock(regions, ARRAY_SIZE(regions)), -EACCES,
			      "override %u was not rejected", i);
		zassert_equal(fake_mpc_write_count_get(), 0U, "override %u was written", i);
		zassert_equal(fake_mpc_disable_count_get(), 0U, "override %u was disabled", i);
	}
}

ZTEST(bl_mpc, test_assigned_override_mismatch)
{
	/* A readback failure for a requested override. */
	fake_mpc_set_match_failure(0U);

	/* A readback mismatch is reported after MPC has been configured. */
	zassert_equal(bl_mpc_protect_and_lock(regions, ARRAY_SIZE(regions)), -EIO);

	/* Retrying is rejected because the overrides are already locked. */
	zassert_equal(bl_mpc_protect_and_lock(regions, ARRAY_SIZE(regions)), -EACCES);
}

ZTEST(bl_mpc, test_assigned_override_lock_readback_failure)
{
	/* A requested override reads back as unlocked. */
	fake_mpc_set_lock_readback_failure(0U);

	zassert_equal(bl_mpc_protect_and_lock(regions, ARRAY_SIZE(regions)), -EIO);
}

ZTEST(bl_mpc, test_assigned_override_enable_readback_failure)
{
	/* A requested override reads back as disabled. */
	fake_mpc_set_enable_readback_failure(0U);

	zassert_equal(bl_mpc_protect_and_lock(regions, ARRAY_SIZE(regions)), -EIO);
}

ZTEST(bl_mpc, test_unassigned_override_lock_readback_failure)
{
	/* An unrequested override reads back as unlocked. */
	fake_mpc_set_lock_readback_failure(ARRAY_SIZE(regions));

	zassert_equal(bl_mpc_protect_and_lock(regions, ARRAY_SIZE(regions)), -EIO);
}

ZTEST(bl_mpc, test_unassigned_override_enable_readback_failure)
{
	/* An unrequested override reads back as enabled. */
	fake_mpc_set_enable_readback_failure(ARRAY_SIZE(regions));

	zassert_equal(bl_mpc_protect_and_lock(regions, ARRAY_SIZE(regions)), -EIO);
}

ZTEST(bl_mpc, test_blocking_override_lock_readback_failure)
{
	for (uint8_t i = BLOCKING_OVERRIDE_FIRST; i < OVERRIDE_COUNT; i++) {
		fake_mpc_reset();

		/* An access-blocking override reads back as unlocked. */
		fake_mpc_set_lock_readback_failure(i);

		zassert_equal(bl_mpc_protect_and_lock(regions, ARRAY_SIZE(regions)), -EIO,
			      "override %u", i);
	}
}

ZTEST(bl_mpc, test_blocking_override_enable_readback_failure)
{
	for (uint8_t i = BLOCKING_OVERRIDE_FIRST; i < OVERRIDE_COUNT; i++) {
		fake_mpc_reset();

		/* An access-blocking override that was not preset reads back as enabled. */
		fake_mpc_set_enable_readback_failure(i);

		zassert_equal(bl_mpc_protect_and_lock(regions, ARRAY_SIZE(regions)), -EIO,
			      "override %u", i);
	}
}

ZTEST(bl_mpc, test_preset_blocking_override)
{
	const struct fake_mpc_override preset = {
		.enabled = true,
		.locked = true,
	};

	for (uint8_t i = BLOCKING_OVERRIDE_FIRST; i < OVERRIDE_COUNT; i++) {
		fake_mpc_reset();

		/* A preset access-blocking override is left unchanged. */
		fake_mpc_override_set(i, &preset);
		zassert_ok(bl_mpc_protect_and_lock(regions, ARRAY_SIZE(regions)), "override %u", i);
		zassert_equal(fake_mpc_write_count_get(), ARRAY_SIZE(regions), "override %u", i);
		zassert_equal(fake_mpc_disable_count_get(),
			      OVERRIDE_COUNT - ARRAY_SIZE(regions) - 1U, "override %u", i);

		/* The other access-blocking overrides are still locked disabled. */
		for (uint8_t j = BLOCKING_OVERRIDE_FIRST; j < OVERRIDE_COUNT; j++) {
			const struct fake_mpc_override *state = fake_mpc_override_get(j);

			zassert_equal(state->enabled, i == j, "override %u, preset %u", j, i);
			zassert_true(state->locked, "override %u, preset %u", j, i);
		}
	}
}

ZTEST(bl_mpc, test_all_blocking_overrides_preset)
{
	const struct fake_mpc_override preset = {
		.enabled = true,
		.locked = true,
	};

	for (uint8_t i = BLOCKING_OVERRIDE_FIRST; i < OVERRIDE_COUNT; i++) {
		fake_mpc_override_set(i, &preset);
	}

	/* Only the unassigned general overrides are disabled. */
	zassert_ok(bl_mpc_protect_and_lock(regions, ARRAY_SIZE(regions)));
	zassert_equal(fake_mpc_disable_count_get(), BL_MPC_REGION_COUNT_MAX - ARRAY_SIZE(regions));
}

ZTEST(bl_mpc, test_locked_disabled_blocking_override)
{
	const struct fake_mpc_override state = {
		.locked = true,
	};

	for (uint8_t i = BLOCKING_OVERRIDE_FIRST; i < OVERRIDE_COUNT; i++) {
		fake_mpc_reset();

		/* A locked disabled access-blocking override indicates a previous call. */
		fake_mpc_override_set(i, &state);
		zassert_equal(bl_mpc_protect_and_lock(regions, ARRAY_SIZE(regions)), -EACCES,
			      "override %u", i);
		assert_mpc_unmodified();
	}
}

ZTEST_SUITE(bl_mpc, NULL, NULL, before, NULL, NULL);
