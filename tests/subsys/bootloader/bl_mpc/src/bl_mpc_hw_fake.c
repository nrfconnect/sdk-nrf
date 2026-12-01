/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <string.h>

#include <zephyr/fff.h>
#include <zephyr/ztest.h>

#include "bl_mpc_hw.h"
#include "bl_mpc_hw_fake.h"

#define FAKE_OVERRIDE_COUNT (BL_MPC_REGION_COUNT_MAX + BL_MPC_HW_BLOCKING_OVERRIDE_COUNT)
#define NO_FAILURE_INDEX    UINT8_MAX

static struct fake_mpc_override overrides[FAKE_OVERRIDE_COUNT];
static uint8_t match_failure_index;
static uint8_t lock_readback_failure_index;
static uint8_t enable_readback_failure_index;

DEFINE_FFF_GLOBALS;

FAKE_VOID_FUNC3(bl_mpc_hw_override_config_get, size_t, bool *, bool *);
FAKE_VALUE_FUNC2(bool, bl_mpc_hw_override_matches, size_t, const struct bl_mpc_region *);
FAKE_VOID_FUNC2(bl_mpc_hw_override_write, size_t, const struct bl_mpc_region *);
FAKE_VOID_FUNC1(bl_mpc_hw_override_lock_disabled, size_t);
FAKE_VOID_FUNC(bl_mpc_hw_data_sync);
FAKE_VOID_FUNC(bl_mpc_hw_instruction_sync);

static struct fake_mpc_override *override_at(size_t index)
{
	zassert_true(index < FAKE_OVERRIDE_COUNT, "override index %zu out of range", index);

	return &overrides[index];
}

static void override_config_get(size_t index, bool *enabled, bool *locked)
{
	const struct fake_mpc_override *state = override_at(index);

	*enabled = state->enabled;
	*locked = state->locked;

	/* Inject failures only after the override has been configured. */
	if (state->locked) {
		if (index == lock_readback_failure_index) {
			*locked = false;
		}

		if (index == enable_readback_failure_index) {
			*enabled = !state->enabled;
		}
	}
}

static bool override_matches(size_t index, const struct bl_mpc_region *region)
{
	const struct bl_mpc_region *actual = &override_at(index)->region;

	if (index == match_failure_index) {
		return false;
	}

	return actual->start == region->start && actual->end == region->end &&
	       actual->permissions == region->permissions;
}

static void override_write(size_t index, const struct bl_mpc_region *region)
{
	struct fake_mpc_override *state = override_at(index);

	state->region = *region;
	state->enabled = true;
	state->locked = true;
}

static void override_lock_disabled(size_t index)
{
	struct fake_mpc_override *state = override_at(index);

	state->enabled = false;
	state->locked = true;
}

void fake_mpc_reset(void)
{
	memset(overrides, 0, sizeof(overrides));
	match_failure_index = NO_FAILURE_INDEX;
	lock_readback_failure_index = NO_FAILURE_INDEX;
	enable_readback_failure_index = NO_FAILURE_INDEX;

	RESET_FAKE(bl_mpc_hw_override_config_get);
	RESET_FAKE(bl_mpc_hw_override_matches);
	RESET_FAKE(bl_mpc_hw_override_write);
	RESET_FAKE(bl_mpc_hw_override_lock_disabled);
	RESET_FAKE(bl_mpc_hw_data_sync);
	RESET_FAKE(bl_mpc_hw_instruction_sync);
	FFF_RESET_HISTORY();

	bl_mpc_hw_override_config_get_fake.custom_fake = override_config_get;
	bl_mpc_hw_override_matches_fake.custom_fake = override_matches;
	bl_mpc_hw_override_write_fake.custom_fake = override_write;
	bl_mpc_hw_override_lock_disabled_fake.custom_fake = override_lock_disabled;
}

void fake_mpc_override_set(uint8_t index, const struct fake_mpc_override *state)
{
	*override_at(index) = *state;
}

const struct fake_mpc_override *fake_mpc_override_get(uint8_t index)
{
	return override_at(index);
}

void fake_mpc_set_match_failure(uint8_t index)
{
	match_failure_index = index;
}

void fake_mpc_set_lock_readback_failure(uint8_t index)
{
	lock_readback_failure_index = index;
}

void fake_mpc_set_enable_readback_failure(uint8_t index)
{
	enable_readback_failure_index = index;
}

uint32_t fake_mpc_write_count_get(void)
{
	return bl_mpc_hw_override_write_fake.call_count;
}

uint32_t fake_mpc_disable_count_get(void)
{
	return bl_mpc_hw_override_lock_disabled_fake.call_count;
}
