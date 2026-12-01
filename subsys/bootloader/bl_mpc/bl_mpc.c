/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <bootloader/bl_mpc.h>

#include "bl_mpc_hw.h"

/*
 * Index of the first access-blocking override. The access-blocking overrides directly
 * follow the general-purpose overrides 0 .. BL_MPC_REGION_COUNT_MAX - 1, for example
 * override 5 on nRF54L15, and override 7 on nRF54LM20B.
 */
#define BL_MPC_BLOCKING_OVERRIDE_FIRST BL_MPC_REGION_COUNT_MAX

static inline bool is_boundary_aligned(uint32_t address)
{
	return (address % BL_MPC_REGION_GRANULARITY) == 0U;
}

/**
 * @brief Validate the requested region list.
 *
 * Checks the region count, boundary alignment, range ordering, and permission
 * bits without accessing MPC.
 */
static int validate_requested_regions(const struct bl_mpc_region *regions, size_t region_count)
{
	if (regions == NULL || region_count == 0U) {
		return -EINVAL;
	}

	if (region_count > BL_MPC_REGION_COUNT_MAX) {
		return -ENOSPC;
	}

	for (size_t i = 0; i < region_count; i++) {
		if (!is_boundary_aligned(regions[i].start) ||
		    !is_boundary_aligned(regions[i].end) ||
		    regions[i].end <= regions[i].start ||
		    (regions[i].permissions & ~BL_MPC_PERM_ALL) != 0U) {
			return -EINVAL;
		}
	}

	return 0;
}

static bool override_is_configured(size_t index)
{
	bool enabled;
	bool locked;

	bl_mpc_hw_override_config_get(index, &enabled, &locked);

	return enabled || locked;
}

static bool override_is_locked_disabled(size_t index)
{
	bool enabled;
	bool locked;

	bl_mpc_hw_override_config_get(index, &enabled, &locked);

	return locked && !enabled;
}

/**
 * @brief Check whether an access-blocking override is locked enabled.
 */
static bool blocking_override_is_preset(size_t index)
{
	bool enabled;
	bool locked;

	bl_mpc_hw_override_config_get(index, &enabled, &locked);

	return enabled && locked;
}

/**
 * @brief Record which access-blocking overrides are preset.
 */
static void preset_blocking_overrides_get(bool preset[BL_MPC_HW_BLOCKING_OVERRIDE_COUNT])
{
	for (size_t i = 0; i < BL_MPC_HW_BLOCKING_OVERRIDE_COUNT; i++) {
		preset[i] = blocking_override_is_preset(BL_MPC_BLOCKING_OVERRIDE_FIRST + i);
	}
}

/**
 * @brief Check whether any software-configurable override is enabled or locked.
 *
 * Preset access-blocking overrides are not treated as configured.
 */
static bool any_override_configured(const bool preset[BL_MPC_HW_BLOCKING_OVERRIDE_COUNT])
{
	for (size_t i = 0; i < BL_MPC_REGION_COUNT_MAX; i++) {
		if (override_is_configured(i)) {
			return true;
		}
	}

	for (size_t i = 0; i < BL_MPC_HW_BLOCKING_OVERRIDE_COUNT; i++) {
		if (!preset[i] && override_is_configured(BL_MPC_BLOCKING_OVERRIDE_FIRST + i)) {
			return true;
		}
	}

	return false;
}

/**
 * @brief Verify that all software-configurable overrides match the target state.
 *
 * Assigned overrides must be enabled, locked, and match their requested regions.
 * Unassigned overrides must be locked disabled. Preset access-blocking overrides
 * must still be locked enabled, and the other access-blocking overrides must be
 * locked disabled.
 */
static int verify_target_state(const struct bl_mpc_region *regions, size_t region_count,
			       const bool preset[BL_MPC_HW_BLOCKING_OVERRIDE_COUNT])
{
	for (size_t i = 0; i < region_count; i++) {
		bool enabled;
		bool locked;

		bl_mpc_hw_override_config_get(i, &enabled, &locked);
		if (!locked || !enabled || !bl_mpc_hw_override_matches(i, &regions[i])) {
			return -EIO;
		}
	}

	for (size_t i = region_count; i < BL_MPC_REGION_COUNT_MAX; i++) {
		if (!override_is_locked_disabled(i)) {
			return -EIO;
		}
	}

	for (size_t i = 0; i < BL_MPC_HW_BLOCKING_OVERRIDE_COUNT; i++) {
		size_t index = BL_MPC_BLOCKING_OVERRIDE_FIRST + i;
		bool in_target_state = preset[i] ? blocking_override_is_preset(index)
						 : override_is_locked_disabled(index);

		if (!in_target_state) {
			return -EIO;
		}
	}

	return 0;
}

int bl_mpc_protect_and_lock(const struct bl_mpc_region *regions, size_t region_count)
{
	bool preset[BL_MPC_HW_BLOCKING_OVERRIDE_COUNT];
	int err = validate_requested_regions(regions, region_count);

	if (err != 0) {
		return err;
	}

	preset_blocking_overrides_get(preset);
	if (any_override_configured(preset)) {
		return -EACCES;
	}

	/* Program the requested overrides. */
	for (size_t i = 0; i < region_count; i++) {
		bl_mpc_hw_override_write(i, &regions[i]);
	}

	/* Disable and lock the unassigned overrides. */
	for (size_t i = region_count; i < BL_MPC_REGION_COUNT_MAX; i++) {
		bl_mpc_hw_override_lock_disabled(i);
	}

	/* Disable and lock the access-blocking overrides that are not preset. */
	for (size_t i = 0; i < BL_MPC_HW_BLOCKING_OVERRIDE_COUNT; i++) {
		if (!preset[i]) {
			bl_mpc_hw_override_lock_disabled(BL_MPC_BLOCKING_OVERRIDE_FIRST + i);
		}
	}

	bl_mpc_hw_data_sync();
	bl_mpc_hw_instruction_sync();

	return verify_target_state(regions, region_count, preset);
}
