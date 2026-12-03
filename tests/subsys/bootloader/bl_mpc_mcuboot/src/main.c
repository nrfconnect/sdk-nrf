/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <errno.h>
#include <string.h>
#include <zephyr/ztest.h>
#include <zephyr/ztest_error_hook.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/retained_mem.h>
#include <zephyr/init.h>
#include <zephyr/storage/flash_map.h>
#include <zephyr/sys/reboot.h>
#include <zephyr/sys/sys_io.h>
#include <zephyr/sys/util.h>
#include <hal/nrf_mpc.h>
#include <hal/nrf_rramc.h>
#include <nrfx_rramc.h>
#include <bootutil/bootutil_public.h>
#include <bootutil/image.h>
#include <bootloader/bl_mpc.h>

#include "bl_mpc_mcuboot_info.h"

/* General-purpose overrides plus the access-blocking override. */
#define MPC_OVERRIDES_CHECKED (BL_MPC_REGION_COUNT_MAX + 1)

#define PART_START(label) DT_PARTITION_ADDR(DT_NODELABEL(label))
#define PART_END(label)	  (PART_START(label) + DT_REG_SIZE(DT_NODELABEL(label)))

#define INFO_START BL_MPC_MCUBOOT_INFO_START
#define INFO_END   BL_MPC_MCUBOOT_INFO_END

/* Size of the image trailer area that boot_set_next() must not write. */
#define SLOT_TAIL_SIZE 32

#define PERM_R	(NRF_MPC_PERM_READ_MASK | NRF_MPC_PERM_SECURE_MASK)
#define PERM_RX (PERM_R | NRF_MPC_PERM_EXECUTE_MASK)
#define PERM_RW (PERM_R | NRF_MPC_PERM_WRITE_MASK)

struct expected_override {
	uint32_t start;
	uint32_t end;
	uint32_t perm;
};

#define MULTI_IMAGE DT_NODE_EXISTS(DT_NODELABEL(slot2_partition))
#define SINGLE_SLOT IS_ENABLED(CONFIG_MCUBOOT_BOOTLOADER_MODE_SINGLE_APP)
#define RAM_LOAD                                                                                   \
	(IS_ENABLED(CONFIG_MCUBOOT_BOOTLOADER_MODE_RAM_LOAD) ||                                    \
	 IS_ENABLED(CONFIG_MCUBOOT_BOOTLOADER_MODE_RAM_LOAD_WITH_REVERT))
/* Partitions my_rw (read-write) and my_ro (read-only) listed in nordic,mpc-partitions. */
#define USER_PARTS DT_NODE_EXISTS(DT_NODELABEL(my_rw))
#define FLASH_REQUEST IS_ENABLED(CONFIG_NRF_MCUBOOT_BOOT_REQUEST_IMPL_FLASH)

#if FLASH_REQUEST
/* The 4 KB page with the boot_request and boot_request_backup partitions, after the storage
 * partition.
 */
#define REQ_PAGE_START ROUND_DOWN(PART_START(boot_request), BL_MPC_REGION_GRANULARITY)
#define REQ_PAGE_END   ROUND_UP(PART_END(boot_request_backup), BL_MPC_REGION_GRANULARITY)
#define BOOT_REQUEST_PREFIX 0x0B01
#endif

#if defined(CONFIG_TEST_BL_MPC_INVALID_REQUEST)
#define REQ_NODE DT_CHOSEN(nrf_bootloader_request)

/* Last 16-byte block of the storage partition, which test_rw_regions_writable does not write. */
static const uint8_t marker[] = "invalid_request";

/* Bad prefix and checksum around entries that select the secondary slot. */
static const uint8_t bad_request[] = {
	0xff, 0xff,
	0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02,
	0xff, 0xff, 0xff, 0xff,
};
BUILD_ASSERT(sizeof(bad_request) == DT_REG_SIZE(REQ_NODE),
	     "bad_request must fill the nrf,bootloader-request node");

static bool invalid_request_seen;

static int invalid_request_write(const struct flash_area *fa)
{
	int rc;

	rc = flash_area_write(fa, fa->fa_size - sizeof(marker), marker, sizeof(marker));
	if (rc) {
		printk("Writing the marker failed: %d\n", rc);
		return rc;
	}

	rc = retained_mem_write(DEVICE_DT_GET(DT_PARENT(REQ_NODE)), DT_REG_ADDR(REQ_NODE),
				bad_request, sizeof(bad_request));
	if (rc) {
		printk("Writing the invalid boot request area failed: %d\n", rc);
	}

	return rc;
}

/* The first boot writes an invalid boot request area that selects slot 1 and reboots. MCUboot
 * must clear it, so that the second boot, which finds the marker, runs from slot 0.
 */
static int invalid_request_init(void)
{
	const struct flash_area *fa;
	uint8_t stored[sizeof(marker)];
	int rc;

	rc = flash_area_open(PARTITION_ID(storage_partition), &fa);
	if (rc) {
		printk("Opening the storage partition failed: %d\n", rc);
		return rc;
	}

	rc = flash_area_read(fa, fa->fa_size - sizeof(marker), stored, sizeof(stored));
	if (rc) {
		printk("Reading the marker failed: %d\n", rc);
	} else if (memcmp(stored, marker, sizeof(marker)) == 0) {
		invalid_request_seen = true;
	} else if (sys_read32(PART_START(slot1_partition)) != IMAGE_MAGIC) {
		printk("Slot 1 has no image\n");
		rc = -ENOENT;
	} else {
		rc = invalid_request_write(fa);
		if (rc == 0) {
			printk("Invalid boot request area written, rebooting\n");
			sys_reboot(SYS_REBOOT_WARM);
		}
	}

	flash_area_close(fa);

	return rc;
}

SYS_INIT(invalid_request_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
#endif

static void perm_print(uint32_t perm, char *str)
{
	str[0] = (perm & NRF_MPC_PERM_READ_MASK) ? 'R' : '-';
	str[1] = (perm & NRF_MPC_PERM_WRITE_MASK) ? 'W' : '-';
	str[2] = (perm & NRF_MPC_PERM_EXECUTE_MASK) ? 'X' : '-';
	str[3] = '\0';
}

static void rram_word_write_back(uint32_t address)
{
	nrf_rramc_word_write(address, *(volatile uint32_t *)address);
	__DSB();
}

/* The fault ends the test case, so the MPC must have reported it. A fault for another reason, for
 * example executing erased memory, fails the test case.
 */
void ztest_post_fatal_error_hook(unsigned int reason, const struct arch_esf *esf)
{
	ARG_UNUSED(esf);

	bool memaccerr = nrf_mpc_event_check(NRF_MPC00, NRF_MPC_EVENT_MEMACCERR);

	printk("Expected fault caught, reason %u, MPC access error %d\n", reason, memaccerr);
	nrfx_rramc_write_enable_set(false, 0);

	if (memaccerr) {
		ztest_test_pass();
	} else {
		ztest_test_fail();
	}
}

ZTEST(bl_mpc_mcuboot, test_overrides_locked)
{
	/* The booted slots of a freshly flashed device are slot 0 and, for image 1, slot 2. */
	const struct expected_override expected[] = {
#if SINGLE_SLOT
		/* Slot 1 is ignored in the single-slot mode. */
		{PART_START(slot0_partition), PART_END(slot0_partition), PERM_RX},
		{PART_START(storage_partition), PART_END(storage_partition), PERM_RW},
#elif RAM_LOAD
		{PART_START(slot0_partition), PART_END(slot0_partition), PERM_R},
		/* The unused memory between slot1 and the storage partition is added to the
		 * read-write region.
		 */
		{PART_START(slot1_partition), PART_END(storage_partition), PERM_RW},
#elif MULTI_IMAGE
		/* The unused memory between slot3 and the storage partition is added to the last
		 * read-write region.
		 */
		{PART_START(slot0_partition), PART_END(slot0_partition), PERM_RX},
		{PART_START(slot1_partition), PART_END(slot1_partition), PERM_RW},
		{PART_START(slot2_partition), PART_END(slot2_partition), PERM_RX},
		{PART_START(slot3_partition), PART_END(storage_partition), PERM_RW},
#elif USER_PARTS
		/* The read-write partitions follow slot 1 and join its region. They share a page,
		 * so only the merged region is aligned. The read-only partition has its own
		 * region. The memory between it and the storage partition belongs to no
		 * partition, and is added to neither.
		 */
		{PART_START(slot0_partition), PART_END(slot0_partition), PERM_RX},
		{PART_START(slot1_partition), PART_END(my_rw_tail), PERM_RW},
		{PART_START(my_ro), PART_END(my_ro), PERM_R},
		{PART_START(storage_partition), PART_END(storage_partition), PERM_RW},
#elif FLASH_REQUEST
		/* The boot request page follows the storage partition and joins its region. */
		{PART_START(slot0_partition), PART_END(slot0_partition), PERM_RX},
		{PART_START(slot1_partition), REQ_PAGE_END, PERM_RW},
#else
		{PART_START(slot0_partition), PART_END(slot0_partition), PERM_RX},
		{PART_START(slot1_partition), PART_END(storage_partition), PERM_RW},
#endif
#if BL_MPC_MCUBOOT_INFO_PRESENT
		{INFO_START, INFO_END, PERM_R},
#endif
	};

	for (uint8_t i = 0; i < MPC_OVERRIDES_CHECKED; i++) {
		nrf_mpc_override_config_t config = nrf_mpc_override_config_get(NRF_MPC00, i);

		zassert_true(config.lock, "Override %u not locked", i);

		if (i >= ARRAY_SIZE(expected)) {
			zassert_false(config.enable, "Override %u enabled", i);
			continue;
		}

		uint32_t start = nrf_mpc_override_startaddr_get(NRF_MPC00, i);
		uint32_t end = nrf_mpc_override_endaddr_get(NRF_MPC00, i);
		uint32_t perm = nrf_mpc_override_perm_get(NRF_MPC00, i);
		char perm_str[4];

		perm_print(perm, perm_str);
		printk("MPC override %u start 0x%08x end 0x%08x perm %s locked\n", i, start, end,
		       perm_str);

		zassert_true(config.enable, "Override %u disabled", i);
		zassert_equal(start, expected[i].start, "Override %u start", i);
		zassert_equal(end, expected[i].end, "Override %u end", i);
		zassert_equal(perm, expected[i].perm, "Override %u perm", i);
	}

	printk("MPC overrides %u-%u locked disabled\n", (unsigned int)ARRAY_SIZE(expected),
	       MPC_OVERRIDES_CHECKED - 1);
}

ZTEST(bl_mpc_mcuboot, test_rw_regions_writable)
{
	nrfx_rramc_write_enable_set(true, 0);

#if !SINGLE_SLOT
	rram_word_write_back(PART_START(slot1_partition));
#endif
	rram_word_write_back(PART_START(storage_partition));
#if MULTI_IMAGE
	rram_word_write_back(PART_START(slot3_partition));
	/* Memory between slot3 and storage, which no partition uses. */
	rram_word_write_back(PART_END(slot3_partition));
#elif RAM_LOAD
	/* Memory between slot1 and storage, which no partition uses. */
	rram_word_write_back(PART_END(slot1_partition));
#endif

	nrfx_rramc_write_enable_set(false, 0);
}

static void write_blocked_check(uint32_t addr, const char *name)
{
	nrfx_rramc_write_enable_set(true, 0);
	nrf_mpc_event_clear(NRF_MPC00, NRF_MPC_EVENT_MEMACCERR);
	ztest_set_fault_valid(true);

	rram_word_write_back(addr);

	ztest_set_fault_valid(false);
	nrfx_rramc_write_enable_set(false, 0);
	zassert_true(nrf_mpc_event_check(NRF_MPC00, NRF_MPC_EVENT_MEMACCERR),
		     "Write to the %s was not blocked", name);
}

static void __maybe_unused execute_blocked_check(uint32_t addr, const char *name)
{
	nrf_mpc_event_clear(NRF_MPC00, NRF_MPC_EVENT_MEMACCERR);
	ztest_set_fault_valid(true);

	/* Thumb code is entered with the least significant bit set. */
	((void (*)(void))(addr | 1U))();

	ztest_set_fault_valid(false);
	zassert_true(nrf_mpc_event_check(NRF_MPC00, NRF_MPC_EVENT_MEMACCERR),
		     "Execute from the %s was not blocked", name);
}

/* The fault ends the test case, so every blocked access is checked in its own test case. */
ZTEST(bl_mpc_mcuboot, test_active_slot_start_write_blocked)
{
	write_blocked_check(PART_START(slot0_partition), "start of the active slot");
}

ZTEST(bl_mpc_mcuboot, test_active_slot_end_write_blocked)
{
	/* The last word of the slot holds the image trailer in the modes that have one. */
	write_blocked_check(PART_END(slot0_partition) - sizeof(uint32_t), "end of the active slot");
}

#if !SINGLE_SLOT
ZTEST(bl_mpc_mcuboot, test_secondary_slot_execute_blocked)
{
	execute_blocked_check(PART_START(slot1_partition), "secondary slot");
}
#endif

/* The booted image is confirmed with a boot request, because its slot is read-only. */
ZTEST(bl_mpc_mcuboot, test_confirm_writes_boot_request)
{
	const struct flash_area *fa;
	uint8_t before[SLOT_TAIL_SIZE];
	uint8_t after[SLOT_TAIL_SIZE];
	uint8_t image_ok;
	int rc;

	rc = flash_area_open(PARTITION_ID(slot0_partition), &fa);
	zassert_equal(rc, 0, "Opening slot 0 failed: %d", rc);

	rc = flash_area_read(fa, fa->fa_size - sizeof(before), before, sizeof(before));
	zassert_equal(rc, 0, "Reading the slot tail failed: %d", rc);

	rc = boot_set_next(fa, true, true);
	zassert_equal(rc, 0, "boot_set_next() failed: %d", rc);

	rc = boot_read_image_ok(fa, &image_ok);
	zassert_equal(rc, 0, "boot_read_image_ok() failed: %d", rc);
	zassert_equal(image_ok, BOOT_FLAG_SET, "The confirmation is not pending");

	rc = flash_area_read(fa, fa->fa_size - sizeof(after), after, sizeof(after));
	zassert_equal(rc, 0, "Reading the slot tail failed: %d", rc);
	zassert_mem_equal(before, after, sizeof(before), "The slot tail was written");

	flash_area_close(fa);

#if FLASH_REQUEST
	zassert_equal(sys_read16(PART_START(boot_request)), BOOT_REQUEST_PREFIX,
		      "The boot request partition was not written");
#endif
}

#if FLASH_REQUEST
/* The application writes boot requests after the lock, so the whole page is read-write. */
ZTEST(bl_mpc_mcuboot, test_boot_request_page_writable)
{
	nrfx_rramc_write_enable_set(true, 0);
	rram_word_write_back(REQ_PAGE_START);
	/* Memory after the boot request partitions, which no partition uses. */
	rram_word_write_back(REQ_PAGE_END - sizeof(uint32_t));
	nrfx_rramc_write_enable_set(false, 0);
}

ZTEST(bl_mpc_mcuboot, test_boot_request_page_execute_blocked)
{
	execute_blocked_check(REQ_PAGE_END - BL_MPC_REGION_GRANULARITY / 2, "boot request page");
}
#endif

#if defined(CONFIG_TEST_BL_MPC_INVALID_REQUEST)
ZTEST(bl_mpc_mcuboot, test_invalid_request_ignored)
{
	zassert_true(invalid_request_seen, "The invalid boot request area was not written");
	zassert_true((uintptr_t)invalid_request_init >= PART_START(slot0_partition) &&
			     (uintptr_t)invalid_request_init < PART_END(slot0_partition),
		     "The application does not run from slot 0");
}
#endif

#if BL_MPC_MCUBOOT_INFO_PRESENT && BL_MPC_MCUBOOT_FICR_PRESENT
ZTEST(bl_mpc_mcuboot, test_ficr_write_blocked)
{
	write_blocked_check(BL_MPC_MCUBOOT_FICR_START, "FICR");
}
#endif

#if BL_MPC_MCUBOOT_INFO_PRESENT && BL_MPC_MCUBOOT_UICR_PRESENT
ZTEST(bl_mpc_mcuboot, test_uicr_write_blocked)
{
	write_blocked_check(BL_MPC_MCUBOOT_UICR_START, "UICR");
}
#endif

#if BL_MPC_MCUBOOT_INFO_PRESENT && BL_MPC_MCUBOOT_SICR_PRESENT
ZTEST(bl_mpc_mcuboot, test_sicr_write_blocked)
{
	write_blocked_check(BL_MPC_MCUBOOT_SICR_START, "SICR");
}
#endif

#if USER_PARTS
ZTEST(bl_mpc_mcuboot, test_user_rw_partition_writable)
{
	nrfx_rramc_write_enable_set(true, 0);
	rram_word_write_back(PART_START(my_rw));
	rram_word_write_back(PART_END(my_rw) - sizeof(uint32_t));
	rram_word_write_back(PART_START(my_rw_tail));
	rram_word_write_back(PART_END(my_rw_tail) - sizeof(uint32_t));
	nrfx_rramc_write_enable_set(false, 0);
}

ZTEST(bl_mpc_mcuboot, test_user_rw_partition_execute_blocked)
{
	execute_blocked_check(PART_START(my_rw), "read-write partition");
}

ZTEST(bl_mpc_mcuboot, test_user_ro_partition_readable)
{
	volatile uint32_t word = *(volatile uint32_t *)PART_START(my_ro);

	ARG_UNUSED(word);
}

ZTEST(bl_mpc_mcuboot, test_user_ro_partition_write_blocked)
{
	write_blocked_check(PART_START(my_ro), "read-only partition");
}
#endif

ZTEST_SUITE(bl_mpc_mcuboot, NULL, NULL, NULL, NULL, NULL);
