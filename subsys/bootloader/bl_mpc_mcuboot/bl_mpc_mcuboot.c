/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <zephyr/devicetree.h>
#include <zephyr/devicetree/partitions.h>
#include <zephyr/sys/__assert.h>
#include <zephyr/sys/util.h>
#include <bootloader/bl_mpc.h>
#include <bootloader/bl_mpc_mcuboot.h>

#include "bl_mpc_mcuboot_info.h"
#include "mcuboot_config/mcuboot_config.h"
#include "bootutil/bootutil_log.h"
#include "bootutil/bootutil_public.h"

#if defined(MCUBOOT_SINGLE_APPLICATION_SLOT)
#define SINGLE_SLOT 1
#define SLOT_COUNT  1
#else
#define SINGLE_SLOT 0
#define SLOT_COUNT  BOOT_SLOT_COUNT
#endif

#if defined(MCUBOOT_FIRMWARE_LOADER) || defined(MCUBOOT_SINGLE_APPLICATION_SLOT_RAM_LOAD)
#error "bl_mpc_mcuboot: MCUboot mode not supported"
#endif

#if defined(MCUBOOT_IS_SECOND_STAGE)
#error "bl_mpc_mcuboot: second-stage MCUboot not supported"
#endif

#if defined(CONFIG_BASE_BOARD_IS_NON_SECURE)
#error "bl_mpc_mcuboot: TF-M (non-secure board targets) not supported"
#endif

/* The application confirms the booted image with a boot request, because its slot is read-only. */
#if defined(CONFIG_NRF_MCUBOOT_BOOT_REQUEST_IMPL_RETENTION)
/* Without a prefix and a checksum, MCUboot cannot detect an invalid area after power-on. */
BUILD_ASSERT(DT_NODE_HAS_PROP(DT_CHOSEN(nrf_bootloader_request), prefix) &&
		     DT_PROP(DT_CHOSEN(nrf_bootloader_request), checksum) != 0,
	     "bl_mpc_mcuboot requires a prefix and a checksum in the nrf,bootloader-request node");

/* The retention backend cannot clear a request that has a backup area. */
#if defined(CONFIG_NRF_MCUBOOT_BOOT_REQUEST_PREFERENCE_KEEP)
#error "bl_mpc_mcuboot does not support nrf,bootloader-request-backup with the retention backend"
#endif
#elif !defined(CONFIG_NRF_MCUBOOT_BOOT_REQUEST_IMPL_FLASH)
#error "bl_mpc_mcuboot requires boot requests with the retention or the flash backend"
#endif

BOOT_LOG_MODULE_DECLARE(mcuboot);

/* MPC00 covers only partitions of the memory-mapped zephyr,flash memory. */
#define PART_IN_FLASH(node)                                                                        \
	COND_CODE_1(DT_NODE_EXISTS(DT_MEM_FROM_PARTITION(node)),                                   \
		    (IS_EQ(DT_DEP_ORD(DT_MEM_FROM_PARTITION(node)),                               \
			   DT_DEP_ORD(DT_CHOSEN(zephyr_flash)))),                                  \
		    (0))
/* A disabled partition is not in the flash map, so it is not covered either. */
#define PART_COVERED(label)                                                                        \
	COND_CODE_1(DT_NODE_HAS_STATUS_OKAY(DT_NODELABEL(label)),                                  \
		    (PART_IN_FLASH(DT_NODELABEL(label))), (0))
#define PART_START(label)                                                                          \
	COND_CODE_1(PART_COVERED(label), (DT_PARTITION_ADDR(DT_NODELABEL(label))), (0))
#define PART_END(label)                                                                            \
	COND_CODE_1(PART_COVERED(label),                                                           \
		    ((DT_PARTITION_ADDR(DT_NODELABEL(label)) + DT_REG_SIZE(DT_NODELABEL(label)))), \
		    (0))
#define NODE_START(node) COND_CODE_1(PART_IN_FLASH(node), (DT_PARTITION_ADDR(node)), (0))
#define NODE_END(node)                                                                             \
	COND_CODE_1(PART_IN_FLASH(node), ((DT_PARTITION_ADDR(node) + DT_REG_SIZE(node))), (0))
#define RANGE_ALIGNED(start, end) ((((start) | (end)) % BL_MPC_REGION_GRANULARITY) == 0)
#define RANGES_OVERLAP(s1, e1, s2, e2) (((s1) < (e2)) && ((s2) < (e1)))
#define PART_ALIGNED(label)       RANGE_ALIGNED(PART_START(label), PART_END(label))
#define PART_RANGE(label) {.start = PART_START(label), .end = PART_END(label)}

/* User-defined partitions: every enabled nordic,mpc-partitions node lists them in the
 * rw-partitions and ro-partitions properties. The lists are optional.
 */
#define MPC_NODE_FOREACH(n, prop, fn, ...)                                                         \
	COND_CODE_1(DT_NODE_HAS_PROP(n, prop),                                                     \
		    (DT_FOREACH_PROP_ELEM_VARGS(n, prop, fn, __VA_ARGS__)), ())
#define MPC_NODE_COUNT(n)                                                                          \
	+ DT_PROP_LEN_OR(n, rw_partitions, 0) + DT_PROP_LEN_OR(n, ro_partitions, 0)
#define USER_COUNT (0 DT_FOREACH_STATUS_OKAY(nordic_mpc_partitions, MPC_NODE_COUNT))

/* Number of times a partition is listed in all nodes, found by its dependency ordinal. */
#define OCC_TERM(i, n, prop, ord) + IS_EQ(DT_DEP_ORD(DT_PROP_BY_IDX(n, prop, i)), ord)
#define OCC_NODE(n, prop, ord)    LISTIFY(DT_PROP_LEN_OR(n, prop, 0), OCC_TERM, (), n, prop, ord)
#define OCC_IN(prop, ord)                                                                          \
	(0 DT_FOREACH_STATUS_OKAY_VARGS(nordic_mpc_partitions, OCC_NODE, prop, ord))
#define OCC(ord) (OCC_IN(rw_partitions, ord) + OCC_IN(ro_partitions, ord))
#define STORAGE_ORD DT_DEP_ORD(DT_NODELABEL(storage_partition))
/* The storage partition is read-write without being listed. */
#define STORAGE_LISTED                                                                             \
	COND_CODE_1(DT_NODE_EXISTS(DT_NODELABEL(storage_partition)),                               \
		    (OCC_IN(rw_partitions, STORAGE_ORD)), (0))
#define STORAGE_LISTED_RO                                                                          \
	COND_CODE_1(DT_NODE_EXISTS(DT_NODELABEL(storage_partition)),                               \
		    (OCC_IN(ro_partitions, STORAGE_ORD)), (0))

#define SLOTS_PARENT DT_PARENT(DT_NODELABEL(slot0_partition))
#define IN_SLOTS_PARENT(node) IS_EQ(DT_DEP_ORD(DT_PARENT(node)), DT_DEP_ORD(SLOTS_PARENT))

#if defined(CONFIG_NRF_MCUBOOT_BOOT_REQUEST_IMPL_FLASH)
#define REQ_FLASH 1
#define REQ_NODE  DT_CHOSEN(nrf_bootloader_request)
#if DT_HAS_CHOSEN(nrf_bootloader_request_backup)
#define REQ_BACKUP_NODE DT_CHOSEN(nrf_bootloader_request_backup)
#else
#define REQ_BACKUP_NODE REQ_NODE
#endif
/* The boot request partitions are smaller than an MPC region, so their whole page is read-write. */
#define REQ_PAGE_START                                                                             \
	ROUND_DOWN(MIN(NODE_START(REQ_NODE), NODE_START(REQ_BACKUP_NODE)),                         \
		   BL_MPC_REGION_GRANULARITY)
#define REQ_PAGE_END                                                                               \
	ROUND_UP(MAX(NODE_END(REQ_NODE), NODE_END(REQ_BACKUP_NODE)), BL_MPC_REGION_GRANULARITY)
#define IS_REQ_NODE(node)                                                                          \
	(IS_EQ(DT_DEP_ORD(node), DT_DEP_ORD(REQ_NODE)) ||                                          \
	 IS_EQ(DT_DEP_ORD(node), DT_DEP_ORD(REQ_BACKUP_NODE)))
#define IN_REQ_PAGE_OR(node)                                                                       \
	|| (PART_IN_FLASH(node) && !IS_REQ_NODE(node) &&                                           \
	    RANGES_OVERLAP(DT_PARTITION_ADDR(node), DT_PARTITION_ADDR(node) + DT_REG_SIZE(node),   \
			   REQ_PAGE_START, REQ_PAGE_END))

BUILD_ASSERT(PART_IN_FLASH(REQ_NODE) && PART_IN_FLASH(REQ_BACKUP_NODE),
	     "The boot request partitions must be in the internal flash");
BUILD_ASSERT(IN_SLOTS_PARENT(REQ_NODE) && IN_SLOTS_PARENT(REQ_BACKUP_NODE),
	     "The boot request partitions must be in the partitions node of the slots");
BUILD_ASSERT(!(0 DT_FOREACH_CHILD_STATUS_OKAY(SLOTS_PARENT, IN_REQ_PAGE_OR)
		       DT_FOREACH_STATUS_OKAY(zephyr_mapped_partition, IN_REQ_PAGE_OR)),
	     "The 4 KB page of the boot request partitions must not contain other partitions");
BUILD_ASSERT(OCC(DT_DEP_ORD(REQ_NODE)) == 0 && OCC(DT_DEP_ORD(REQ_BACKUP_NODE)) == 0,
	     "The boot request partitions must not be listed in nordic,mpc-partitions");
#else
#define REQ_FLASH 0
#endif

/* Each image has one region per slot. */
#define REGIONS_PER_IMAGE SLOT_COUNT
/* Upper bound before merging, which sizes the region array. The number of regions after merging
 * is checked against BL_MPC_REGION_COUNT_MAX at run time.
 */
#define REGION_COUNT_MAX                                                                           \
	(REGIONS_PER_IMAGE * MCUBOOT_IMAGE_NUMBER + PART_COVERED(storage_partition) + USER_COUNT + \
	 REQ_FLASH + 1)

#if defined(MCUBOOT_RAM_LOAD)
#define CODE_PERM BL_MPC_PERM_R
#else
#define CODE_PERM BL_MPC_PERM_RX
#endif

/* Boot requests store entries for two images. */
BUILD_ASSERT(MCUBOOT_IMAGE_NUMBER <= 2, "bl_mpc_mcuboot supports up to 2 images");
#if SINGLE_SLOT
BUILD_ASSERT(MCUBOOT_IMAGE_NUMBER == 1,
	     "bl_mpc_mcuboot supports one image in the single-slot mode");
BUILD_ASSERT(PART_COVERED(slot0_partition),
	     "slot0_partition must exist and be in the internal flash in the single-slot mode");
BUILD_ASSERT(PART_ALIGNED(slot0_partition), "Slots must be aligned to BL_MPC_REGION_GRANULARITY");
#else
BUILD_ASSERT(PART_COVERED(slot0_partition) &&
		     (MCUBOOT_IMAGE_NUMBER < 2 || PART_COVERED(slot2_partition)),
	     "The primary slots must be in the internal flash");
#if defined(MCUBOOT_DIRECT_XIP) || defined(MCUBOOT_RAM_LOAD)
BUILD_ASSERT(PART_COVERED(slot1_partition) &&
		     (MCUBOOT_IMAGE_NUMBER < 2 || PART_COVERED(slot3_partition)),
	     "The secondary slots must be in the internal flash in Direct-XIP and RAM-load modes");
#endif
/* Any slot can be the booted one, whose permissions differ from its neighbors. Other partitions
 * only need aligned boundaries after merging, which is checked at run time.
 */
BUILD_ASSERT(PART_ALIGNED(slot0_partition) && PART_ALIGNED(slot1_partition) &&
		     PART_ALIGNED(slot2_partition) && PART_ALIGNED(slot3_partition),
	     "Slots must be aligned to BL_MPC_REGION_GRANULARITY");
#endif
BUILD_ASSERT(RANGE_ALIGNED(BL_MPC_MCUBOOT_INFO_START, BL_MPC_MCUBOOT_INFO_END),
	     "FICR, UICR and SICR must be aligned to BL_MPC_REGION_GRANULARITY");

#define OVERLAPS_LABEL(label, s, e) RANGES_OVERLAP(s, e, PART_START(label), PART_END(label))
#if SINGLE_SLOT
/* Slot 1 is not covered in the single-slot mode, so it is not reserved. */
#define OVERLAPS_SLOTS(s, e) OVERLAPS_LABEL(slot0_partition, s, e)
#else
#define OVERLAPS_SLOTS(s, e)                                                                       \
	(OVERLAPS_LABEL(slot0_partition, s, e) || OVERLAPS_LABEL(slot1_partition, s, e) ||         \
	 OVERLAPS_LABEL(slot2_partition, s, e) || OVERLAPS_LABEL(slot3_partition, s, e))
#endif
#define OVERLAPS_RESERVED(s, e)                                                                    \
	(OVERLAPS_SLOTS(s, e) || OVERLAPS_LABEL(boot_partition, s, e) ||                           \
	 RANGES_OVERLAP(s, e, BL_MPC_MCUBOOT_INFO_START, BL_MPC_MCUBOOT_INFO_END))
BUILD_ASSERT(!OVERLAPS_RESERVED(PART_START(storage_partition), PART_END(storage_partition)),
	     "storage_partition overlaps a slot, MCUboot, FICR, UICR or SICR");
/* The storage partition can only be listed as itself. */
#define OVERLAPS_STORAGE(node, s, e)                                                               \
	(!IS_EQ(DT_DEP_ORD(node), STORAGE_ORD) && OVERLAPS_LABEL(storage_partition, s, e))

#define USER_PART_CHECK(n, prop, idx, ...)                                                         \
	BUILD_ASSERT(DT_NODE_HAS_STATUS_OKAY(DT_PROP_BY_IDX(n, prop, idx)),                        \
		     "MPC partition " #prop " is disabled");                                       \
	BUILD_ASSERT(PART_IN_FLASH(DT_PROP_BY_IDX(n, prop, idx)) &&                                \
			     IN_SLOTS_PARENT(DT_PROP_BY_IDX(n, prop, idx)),                        \
		     "MPC partition " #prop " is not in the internal flash"                        \
		     " or not in the partitions node of the slots");                               \
	BUILD_ASSERT(!OVERLAPS_RESERVED(NODE_START(DT_PROP_BY_IDX(n, prop, idx)),                  \
					NODE_END(DT_PROP_BY_IDX(n, prop, idx))),                   \
		     "MPC partition overlaps a slot, MCUboot, FICR, UICR or SICR");                \
	BUILD_ASSERT(!OVERLAPS_STORAGE(DT_PROP_BY_IDX(n, prop, idx),                               \
				       NODE_START(DT_PROP_BY_IDX(n, prop, idx)),                   \
				       NODE_END(DT_PROP_BY_IDX(n, prop, idx))),                    \
		     "MPC partition overlaps the storage partition");                              \
	BUILD_ASSERT(OCC(DT_DEP_ORD(DT_PROP_BY_IDX(n, prop, idx))) == 1,                           \
		     "MPC partition is listed more than once");

#define USER_NODE_CHECK(n)                                                                         \
	MPC_NODE_FOREACH(n, rw_partitions, USER_PART_CHECK, 0)                                     \
	MPC_NODE_FOREACH(n, ro_partitions, USER_PART_CHECK, 0)

DT_FOREACH_STATUS_OKAY(nordic_mpc_partitions, USER_NODE_CHECK)
BUILD_ASSERT(STORAGE_LISTED_RO == 0, "The storage partition is read-write and cannot be read-only");

struct part_range {
	uint32_t start;
	uint32_t end;
};

/* An empty range marks a partition not covered by MPC00. */
static const struct part_range slots[MCUBOOT_IMAGE_NUMBER][SLOT_COUNT] = {
#if SINGLE_SLOT
	{PART_RANGE(slot0_partition)},
#else
	{PART_RANGE(slot0_partition), PART_RANGE(slot1_partition)},
#if MCUBOOT_IMAGE_NUMBER > 1
	{PART_RANGE(slot2_partition), PART_RANGE(slot3_partition)},
#endif
#endif
};

static const struct part_range storage = PART_RANGE(storage_partition);

#if REQ_FLASH
/* The application writes boot requests after the lock. */
static const struct part_range boot_request_page = {
	.start = REQ_PAGE_START,
	.end = REQ_PAGE_END,
};
#endif

struct user_part {
	struct part_range range;
	uint32_t permissions;
};

#define USER_PART_ENTRY(n, prop, idx, perm)                                                        \
	{.range = {.start = NODE_START(DT_PROP_BY_IDX(n, prop, idx)),                              \
		   .end = NODE_END(DT_PROP_BY_IDX(n, prop, idx))},                                 \
	 .permissions = perm},

#define USER_NODE_ENTRIES(n)                                                                       \
	MPC_NODE_FOREACH(n, rw_partitions, USER_PART_ENTRY, BL_MPC_PERM_RW)                        \
	MPC_NODE_FOREACH(n, ro_partitions, USER_PART_ENTRY, BL_MPC_PERM_R)

/* Partitions listed in the nordic,mpc-partitions nodes. */
static const struct user_part user_parts[USER_COUNT + 1] = {
	DT_FOREACH_STATUS_OKAY(nordic_mpc_partitions, USER_NODE_ENTRIES)
};

/* Every enabled partition of the zephyr,flash memory: the partitions node of the slots, and
 * mapped partitions defined elsewhere in the devicetree. Memory between two read-write regions
 * is only added to them if it is not part of any of these, so the MCUboot partition and other
 * partitions (for example code that must stay executable) are never touched.
 */
#define PART_RANGE_OF(node) {.start = DT_PARTITION_ADDR(node),                                     \
			     .end = DT_PARTITION_ADDR(node) + DT_REG_SIZE(node)},
#define FLASH_PART_RANGE_OF(node) COND_CODE_1(PART_IN_FLASH(node), (PART_RANGE_OF(node)), ())
static const struct part_range all_parts[] = {
	DT_FOREACH_CHILD_STATUS_OKAY(SLOTS_PARENT, PART_RANGE_OF)
	DT_FOREACH_STATUS_OKAY(zephyr_mapped_partition, FLASH_PART_RANGE_OF)
};

/* FICR, UICR and SICR that are in the devicetree, read-only after boot. Empty if none, or if
 * they are not contiguous.
 */
static const struct part_range info = {
	.start = BL_MPC_MCUBOOT_INFO_START,
	.end = BL_MPC_MCUBOOT_INFO_END,
};

static void region_add(struct bl_mpc_region *regions, size_t *count, uint32_t start,
		       uint32_t end, uint32_t permissions)
{
	if (start >= end) {
		return;
	}

	__ASSERT_NO_MSG(*count < REGION_COUNT_MAX);
	regions[*count] = (struct bl_mpc_region){
		.start = start,
		.end = end,
		.permissions = permissions,
	};
	(*count)++;
}

static int regions_build(const enum boot_slot *active_slots, struct bl_mpc_region *regions,
			 size_t *count)
{
	*count = 0;

	for (size_t image = 0; image < MCUBOOT_IMAGE_NUMBER; image++) {
		if (active_slots[image] >= SLOT_COUNT) {
			BOOT_LOG_ERR("Booted slot %u of image %zu is not valid",
				     (unsigned int)active_slots[image], image);
			return -ENOENT;
		}

		for (size_t slot = 0; slot < SLOT_COUNT; slot++) {
			const struct part_range *part = &slots[image][slot];

			region_add(regions, count, part->start, part->end,
				   slot == active_slots[image] ? CODE_PERM : BL_MPC_PERM_RW);
		}
	}

	if (!STORAGE_LISTED) {
		region_add(regions, count, storage.start, storage.end, BL_MPC_PERM_RW);
	}

	for (size_t i = 0; i < USER_COUNT; i++) {
		region_add(regions, count, user_parts[i].range.start, user_parts[i].range.end,
			   user_parts[i].permissions);
	}

#if REQ_FLASH
	region_add(regions, count, boot_request_page.start, boot_request_page.end, BL_MPC_PERM_RW);
#endif

	/* The FICR, UICR and SICR must not be changed after boot. One region covers all of them. */
	region_add(regions, count, info.start, info.end, BL_MPC_PERM_R);

	return 0;
}

static bool gap_is_free(uint32_t start, uint32_t end)
{
	for (size_t i = 0; i < ARRAY_SIZE(all_parts); i++) {
		if (all_parts[i].start < end && start < all_parts[i].end) {
			return false;
		}
	}

	return true;
}

static int regions_merge(struct bl_mpc_region *regions, size_t *count)
{
	size_t last = 0;

	if (*count == 0) {
		return 0;
	}

	for (size_t i = 1; i < *count; i++) {
		struct bl_mpc_region region = regions[i];
		size_t j = i;

		for (; j > 0 && regions[j - 1].start > region.start; j--) {
			regions[j] = regions[j - 1];
		}
		regions[j] = region;
	}

	for (size_t i = 1; i < *count; i++) {
		if (regions[last].end > regions[i].start) {
			BOOT_LOG_ERR("MPC regions 0x%08x-0x%08x and 0x%08x-0x%08x overlap",
				     regions[last].start, regions[last].end, regions[i].start,
				     regions[i].end);
			return -EINVAL;
		}

		/* Contiguous regions with equal permissions become one region. Memory that no
		 * partition uses between two read-write regions is also made read-write, which
		 * saves an override and removes execute access from it.
		 */
		if (regions[last].permissions == regions[i].permissions &&
		    (regions[last].end == regions[i].start ||
		     (regions[i].permissions == BL_MPC_PERM_RW &&
		      gap_is_free(regions[last].end, regions[i].start)))) {
			regions[last].end = regions[i].end;
		} else {
			regions[++last] = regions[i];
		}
	}

	*count = last + 1;
	return 0;
}

/* Partitions with equal permissions can share a page, so only merged regions must be aligned. */
static int regions_aligned_check(const struct bl_mpc_region *regions, size_t count)
{
	for (size_t i = 0; i < count; i++) {
		if (!RANGE_ALIGNED(regions[i].start, regions[i].end)) {
			BOOT_LOG_ERR("MPC region 0x%08x-0x%08x not aligned to 0x%lx",
				     regions[i].start, regions[i].end, BL_MPC_REGION_GRANULARITY);
			return -EINVAL;
		}
	}

	return 0;
}

static int regions_get(const enum boot_slot *active_slots, struct bl_mpc_region *regions,
		       size_t *count)
{
	int rc;

	rc = regions_build(active_slots, regions, count);
	if (rc) {
		return rc;
	}

	rc = regions_merge(regions, count);
	if (rc) {
		return rc;
	}

	rc = regions_aligned_check(regions, *count);
	if (rc) {
		return rc;
	}

	if (*count > BL_MPC_REGION_COUNT_MAX) {
		BOOT_LOG_ERR("%zu MPC regions needed, SoC supports %d", *count,
			     BL_MPC_REGION_COUNT_MAX);
		return -ENOSPC;
	}

	return 0;
}

#if defined(MCUBOOT_DIRECT_XIP) || defined(MCUBOOT_RAM_LOAD)
/* MCUboot can boot either slot of each image. Every combination must fit, otherwise a layout
 * that boots from slot 0 stops booting after an update selects slot 1.
 */
static int slot_combinations_check(void)
{
	for (uint32_t combination = 0; combination < BIT(MCUBOOT_IMAGE_NUMBER); combination++) {
		enum boot_slot slots_booted[MCUBOOT_IMAGE_NUMBER];
		struct bl_mpc_region regions[REGION_COUNT_MAX];
		size_t count;
		int rc;

		for (size_t image = 0; image < MCUBOOT_IMAGE_NUMBER; image++) {
			slots_booted[image] = (combination & BIT(image)) ? BOOT_SLOT_SECONDARY
									 : BOOT_SLOT_PRIMARY;
		}

		rc = regions_get(slots_booted, regions, &count);
		if (rc) {
			for (size_t image = 0; image < MCUBOOT_IMAGE_NUMBER; image++) {
				BOOT_LOG_ERR("MPC regions fail with image %zu booted from slot %u",
					     image, (unsigned int)slots_booted[image]);
			}
			return rc;
		}
	}

	return 0;
}
#else
static int slot_combinations_check(void)
{
	return 0;
}
#endif

int bl_mpc_mcuboot_protect(const enum boot_slot *active_slots, size_t image_count)
{
	struct bl_mpc_region regions[REGION_COUNT_MAX];
	size_t count;
	int rc;

	if (active_slots == NULL || image_count != MCUBOOT_IMAGE_NUMBER) {
		BOOT_LOG_ERR("Invalid booted slots (images: %zu, expected: %d)", image_count,
			     MCUBOOT_IMAGE_NUMBER);
		return -EINVAL;
	}

	rc = slot_combinations_check();
	if (rc) {
		return rc;
	}

	rc = regions_get(active_slots, regions, &count);
	if (rc) {
		return rc;
	}

	rc = bl_mpc_protect_and_lock(regions, count);
	if (rc) {
		BOOT_LOG_ERR("Locking the MPC regions failed (err: %d)", rc);
		return rc;
	}

	BOOT_LOG_INF("MPC regions locked: %zu", count);

	return 0;
}
