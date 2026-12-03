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
 * - Partitions listed in the node that /chosen nordic,mpc-partitions selects (see the
 *   @c nordic,mpc-partitions binding): rw-partitions are read-write, ro-partitions are
 *   read-only. Without that node, other partitions keep full access.
 * - The MCUboot partition is not covered. It is protected by RRAMC or BOOTCONF.
 * - The application confirms the booted image with a boot request, which MCUboot applies
 *   before the lock. Boot requests live in retained RAM, which is not covered.
 *
 * Contiguous regions with the same permissions are merged into one region. Memory between
 * two read-write regions that belongs to no partition of the partitions node of the slots is
 * added to them, so that they become one region and fewer overrides are used.
 * The scratch partition of the swap using scratch mode is not covered.
 * The number of regions after merging must not exceed @ref BL_MPC_REGION_COUNT_MAX.
 *
 * Every region boundary must be a multiple of @ref BL_MPC_REGION_GRANULARITY.
 * Partitions that are not aligned are rejected at build time, and
 * @ref bl_mpc_mcuboot_protect returns an error if a computed region is not aligned.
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

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <zephyr/devicetree.h>
#include <zephyr/sys/util.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup bl_mpc_mcuboot MCUboot MPC protection
 * @{
 */

/** @cond INTERNAL_HIDDEN */
#define BL_MPC_MCUBOOT_NODE_PRESENT(label) DT_NODE_EXISTS(DT_NODELABEL(label))
#define BL_MPC_MCUBOOT_NODE_START(label)                                                           \
	COND_CODE_1(DT_NODE_EXISTS(DT_NODELABEL(label)), (DT_REG_ADDR(DT_NODELABEL(label))), (0))
#define BL_MPC_MCUBOOT_NODE_END(label)                                                             \
	COND_CODE_1(DT_NODE_EXISTS(DT_NODELABEL(label)),                                           \
		    (DT_REG_ADDR(DT_NODELABEL(label)) + DT_REG_SIZE(DT_NODELABEL(label))), (0))
/** @endcond */

/** 1 if the devicetree has a node with the label @c ficr, otherwise 0. */
#define BL_MPC_MCUBOOT_FICR_PRESENT BL_MPC_MCUBOOT_NODE_PRESENT(ficr)
/** 1 if the devicetree has a node with the label @c uicr, otherwise 0. */
#define BL_MPC_MCUBOOT_UICR_PRESENT BL_MPC_MCUBOOT_NODE_PRESENT(uicr)
/** 1 if the devicetree has a node with the label @c sicr, otherwise 0. */
#define BL_MPC_MCUBOOT_SICR_PRESENT BL_MPC_MCUBOOT_NODE_PRESENT(sicr)

/** Start address of the FICR, UICR and SICR, or 0 if the node is not in the devicetree. */
#define BL_MPC_MCUBOOT_FICR_START BL_MPC_MCUBOOT_NODE_START(ficr)
#define BL_MPC_MCUBOOT_UICR_START BL_MPC_MCUBOOT_NODE_START(uicr)
#define BL_MPC_MCUBOOT_SICR_START BL_MPC_MCUBOOT_NODE_START(sicr)
/** End address (first address after) of the FICR, UICR and SICR, or 0 if there is no node. */
#define BL_MPC_MCUBOOT_FICR_END   BL_MPC_MCUBOOT_NODE_END(ficr)
#define BL_MPC_MCUBOOT_UICR_END   BL_MPC_MCUBOOT_NODE_END(uicr)
#define BL_MPC_MCUBOOT_SICR_END   BL_MPC_MCUBOOT_NODE_END(sicr)

/** @cond INTERNAL_HIDDEN */
/* The nodes that exist must form one contiguous range, because one region covers them. The FICR
 * and the SICR without the UICR between them are not contiguous.
 */
#define BL_MPC_MCUBOOT_INFO_CONTIGUOUS                                                             \
	((!BL_MPC_MCUBOOT_FICR_PRESENT || !BL_MPC_MCUBOOT_UICR_PRESENT ||                          \
	  BL_MPC_MCUBOOT_FICR_END == BL_MPC_MCUBOOT_UICR_START) &&                                 \
	 (!BL_MPC_MCUBOOT_UICR_PRESENT || !BL_MPC_MCUBOOT_SICR_PRESENT ||                          \
	  BL_MPC_MCUBOOT_UICR_END == BL_MPC_MCUBOOT_SICR_START) &&                                 \
	 !(BL_MPC_MCUBOOT_FICR_PRESENT && BL_MPC_MCUBOOT_SICR_PRESENT &&                           \
	   !BL_MPC_MCUBOOT_UICR_PRESENT))
#define BL_MPC_MCUBOOT_INFO_ANY                                                                    \
	(BL_MPC_MCUBOOT_FICR_PRESENT || BL_MPC_MCUBOOT_UICR_PRESENT || BL_MPC_MCUBOOT_SICR_PRESENT)
/** @endcond */

/** 1 if a read-only region for the FICR, UICR and SICR is added, otherwise 0. */
#define BL_MPC_MCUBOOT_INFO_PRESENT (BL_MPC_MCUBOOT_INFO_ANY && BL_MPC_MCUBOOT_INFO_CONTIGUOUS)

/** Start address of the read-only FICR, UICR and SICR region, 0 if there is none. */
#define BL_MPC_MCUBOOT_INFO_START                                                                  \
	(!BL_MPC_MCUBOOT_INFO_PRESENT                                                              \
		 ? 0                                                                               \
		 : (BL_MPC_MCUBOOT_FICR_PRESENT                                                    \
			    ? BL_MPC_MCUBOOT_FICR_START                                            \
			    : (BL_MPC_MCUBOOT_UICR_PRESENT ? BL_MPC_MCUBOOT_UICR_START             \
							   : BL_MPC_MCUBOOT_SICR_START)))
/** End address (first address after) of the read-only FICR, UICR and SICR region. */
#define BL_MPC_MCUBOOT_INFO_END                                                                    \
	(!BL_MPC_MCUBOOT_INFO_PRESENT                                                              \
		 ? 0                                                                               \
		 : (BL_MPC_MCUBOOT_SICR_PRESENT                                                    \
			    ? BL_MPC_MCUBOOT_SICR_END                                              \
			    : (BL_MPC_MCUBOOT_UICR_PRESENT ? BL_MPC_MCUBOOT_UICR_END               \
							   : BL_MPC_MCUBOOT_FICR_END)))

#if defined(CONFIG_BL_MPC_MCUBOOT) || defined(__DOXYGEN__)

#include <bootutil/bootutil_public.h>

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
 *                 a computed region is not aligned to BL_MPC_REGION_GRANULARITY, or regions
 *                 overlap.
 * @retval -ENOENT The booted slot of an image is not a valid slot.
 * @retval -ENOSPC More regions are needed than the SoC has overrides, after merging,
 *                 including the listed partitions.
 * @return Other negative errno from @ref bl_mpc_protect_and_lock.
 *
 * The caller must not hand off control after an error.
 */
int bl_mpc_mcuboot_protect(const enum boot_slot *active_slots, size_t image_count);

#endif /* CONFIG_BL_MPC_MCUBOOT */

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* BL_MPC_MCUBOOT_H_ */
