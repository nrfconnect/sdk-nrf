/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/**
 * @file bl_mpc_mcuboot.h
 * @brief MCUboot-side MPC protection for nRF54L Series.
 *
 * Builds MPC00 regions from the devicetree slot and storage partitions, plus the FICR, UICR
 * and SICR, and locks them with @ref bl_mpc_protect_and_lock.
 *
 * MCUboot calls @ref bl_mpc_mcuboot_protect directly, once, after it has selected
 * the image to boot and before hand-off.
 *
 * Resulting layout:
 * - Booted slot of each image: the whole slot is read-execute (read-only in RAM-load modes).
 * - Other slot of each image and the storage partition: read-write.
 * - FICR, UICR and SICR: read-only, in one region. Only the ones that have a devicetree node
 *   (labels @c ficr, @c uicr, @c sicr) are covered, and the region is added only if they are
 *   contiguous. Without the UICR node, the FICR and the SICR are not contiguous and neither
 *   is covered, because that would need a second override.
 * - Partitions listed in the enabled @c nordic,mpc-partitions nodes (see the binding):
 *   rw-partitions are read-write, ro-partitions are read-only. Other partitions keep full
 *   access.
 * - Partitions with a status other than okay are not covered. Listing one fails the build.
 * - The MCUboot partition is not covered. It is protected by RRAMC or BOOTCONF.
 * - The application confirms the booted image with a boot request, which MCUboot applies
 *   before the lock. With the retention backend, boot requests live in retained RAM, which is
 *   not covered. With the flash backend, the 4 KB page that holds the nrf,bootloader-request
 *   and nrf,bootloader-request-backup partitions is read-write, and must not hold other
 *   partitions.
 *
 * Contiguous regions with the same permissions are merged into one region. Memory between
 * two read-write regions that belongs to no enabled partition of the zephyr,flash memory is
 * added to them, so that they become one region and fewer overrides are used.
 * The scratch partition of the swap using scratch mode is not covered.
 * The number of regions after merging must not exceed @ref BL_MPC_REGION_COUNT_MAX.
 * In the Direct-XIP and RAM-load modes, this is checked for every combination of booted
 * slots, so that a layout that boots before an update also boots after it.
 *
 * Every region boundary must be a multiple of @ref BL_MPC_REGION_GRANULARITY.
 * Slots that are not aligned are rejected at build time. Other partitions only need aligned
 * boundaries after merging, so @ref bl_mpc_mcuboot_protect returns an error if a merged
 * region is not aligned.
 *
 * Up to two images are supported, because boot requests store entries for two images.
 *
 * Single-slot mode (MCUBOOT_SINGLE_APPLICATION_SLOT, one image): slot 0 is always the booted
 * slot and is covered as one read-execute region. Confirming the image writes a boot request,
 * not the slot. The slot can only be updated through MCUboot, for example with serial recovery
 * or USB DFU, before the lock. Slot 1, if the devicetree has it, is not covered and keeps full
 * access. It can be listed in rw-partitions.
 *
 * Not supported: firmware-loader, single-slot RAM-load and second-stage MCUboot, and TF-M.
 */

#ifndef BL_MPC_MCUBOOT_H_
#define BL_MPC_MCUBOOT_H_

#include <stddef.h>
#include <bootutil/bootutil_public.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup bl_mpc_mcuboot MCUboot MPC protection
 * @{
 */

/**
 * @brief Build the MPC regions for the booted images and lock them.
 *
 * Call after the images to boot have been selected and validated, and after all
 * MCUboot writes to the protected ranges are complete.
 *
 * @param active_slots Booted slot of each image, indexed by image number.
 * @param image_count  Number of entries in @p active_slots, equal to the number of images.
 *
 * @retval 0       Regions programmed, locked and verified.
 * @retval -EINVAL @p active_slots is NULL, @p image_count is not the number of images,
 *                 a merged region is not aligned to BL_MPC_REGION_GRANULARITY, or regions
 *                 overlap.
 * @retval -ENOENT The booted slot of an image is not a valid slot.
 * @retval -ENOSPC More regions are needed than the SoC has overrides, after merging,
 *                 including the listed partitions. In the Direct-XIP and RAM-load modes,
 *                 for any combination of booted slots, not only for @p active_slots.
 * @return Other negative errno from @ref bl_mpc_protect_and_lock.
 *
 * The caller must not hand off control after an error.
 */
int bl_mpc_mcuboot_protect(const enum boot_slot *active_slots, size_t image_count);

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* BL_MPC_MCUBOOT_H_ */
