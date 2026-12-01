/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#ifndef BL_MPC_HW_H__
#define BL_MPC_HW_H__

#include <stdbool.h>
#include <stddef.h>

#include <bootloader/bl_mpc.h>

/* Access-blocking MPC00 overrides directly follow the general-purpose overrides. */
#if defined(NRF54L05_XXAA) || defined(NRF54L10_XXAA) || defined(NRF54L15_XXAA)
#define BL_MPC_HW_BLOCKING_OVERRIDE_COUNT 1
#elif defined(NRF54LM20A_XXAA) || defined(NRF54LM20B_XXAA) || defined(NRF54LV10A_XXAA) ||          \
	defined(NRF54LC10A_XXAA)
#define BL_MPC_HW_BLOCKING_OVERRIDE_COUNT 2
#else
#error "bl_mpc: MPC00 access-blocking override layout not defined for this SoC"
#endif

/**
 * @brief Read the enable and lock state of an MPC00 override.
 *
 * @param index   Override index.
 * @param enabled Set to true if the override is enabled.
 * @param locked  Set to true if the override is locked.
 */
void bl_mpc_hw_override_config_get(size_t index, bool *enabled, bool *locked);

/**
 * @brief Check whether an MPC00 override holds the configuration for a region.
 *
 * Compares the start address, end address, permissions and permission mask
 * that bl_mpc_hw_override_write() programs for @p region.
 *
 * @param index  Override index.
 * @param region Expected region.
 *
 * @return true if the override matches @p region, false otherwise.
 */
bool bl_mpc_hw_override_matches(size_t index, const struct bl_mpc_region *region);

/**
 * @brief Program a region into an MPC00 override, then enable and lock it.
 *
 * The region is mapped Secure, with a permission mask covering READ, WRITE,
 * EXECUTE and SECATTR.
 *
 * @param index  Override index.
 * @param region Region to program.
 */
void bl_mpc_hw_override_write(size_t index, const struct bl_mpc_region *region);

/**
 * @brief Disable and lock an MPC00 override.
 *
 * @param index Override index.
 */
void bl_mpc_hw_override_lock_disabled(size_t index);

/** @brief Wait until all MPC00 register writes have completed. */
void bl_mpc_hw_data_sync(void);

/** @brief Make sure later instructions are fetched under the new MPC00 configuration. */
void bl_mpc_hw_instruction_sync(void);

#endif /* BL_MPC_HW_H__ */
