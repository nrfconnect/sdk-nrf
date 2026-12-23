/*
 * Copyright (c) 2018 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <zephyr/types.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/storage/flash_map.h>
#include <fw_info.h>
#if defined(CONFIG_FPROTECT)
#include <fprotect.h>
#else
#ifndef CONFIG_SOC_SERIES_NRF54L
#warning "FPROTECT not enabled, the bootloader will be unprotected."
#endif
#endif
#include <bl_storage.h>
#include <bl_boot.h>
#include <bl_validation.h>
#if defined(CONFIG_SOC_FLASH_NRF_UICR) || defined(CONFIG_SOC_FLASH_NRF_RRAM_UICR)
#include <zephyr/drivers/flash.h>
#elif defined(CONFIG_NRFX_NVMC)
#include <nrfx_nvmc.h>
#elif defined(CONFIG_NRFX_RRAMC)
#include <nrfx_rramc.h>
#elif defined(CONFIG_NRFX_MRAMC)
#include <nrfx_mramc.h>
#else
#error "No NRFX memory backend selected"
#endif
#ifdef CONFIG_SB_LCS_AWARE
#include <nrf_lcs/nrf_lcs.h>
#endif

/* When searching for fw_info, we get slot address as a base. The slot address,
 * equivalent to an offset of the partition the slot resides on, is the beginning
 * of a binary, which also includes non-executable header used by bootloaders.
 * The fw_info is offset, using linker script, within rom_start section
 * which is already, itself, offset by the header, if a header exists.
 * This means that fw_info is not placed at offset selected by
 * CONFIG_FW_INFO_OFFSET, in application configuration, but at the offset
 * equivalent to CONFIG_FW_INFO_OFFSET + CONFIG_ROM_START_OFFSET,
 * where CONFIG_ROM_START_OFFSET is also taken from application image.
 * We can not use CONFIG_ROM_START_OFFSET here, because here it is set for this
 * bootloader, and probably 0, so we have to rely on information set specific
 * for platform for Secure Bootloader via CONFIG_SB_IMAGE_BOOT_OFFSET,
 * or take it from Partition Manager padding.
 */
#if CONFIG_MCUBOOT_MCUBOOT_IMAGE_NUMBER == -1
#define APP_HEADER_SKIP	0
#else
#define APP_HEADER_SKIP	CONFIG_SB_IMAGE_BOOT_OFFSET
#endif

#if defined(CONFIG_FPROTECT)
/* Invoked from B0, FPROTECT will only protect B0 partition */
static const uint32_t b0_offset = PARTITION_OFFSET(b0_partition);
static const uint32_t b0_size = PARTITION_SIZE(b0_partition);
#endif

#if defined(CONFIG_HW_UNIQUE_KEY_LOAD)
#include <zephyr/init.h>
#include <hw_unique_key.h>

#define HUK_FLAG_OFFSET 0xFFC /* When this word is set, expect HUK to be written. */

/* huk_flag_addr is actually address in CPU address space, not offset within
 * flash device.
 */
static const uint32_t huk_flag_addr = PARTITION_ADDRESS(hw_unique_key_partition);

#if defined(CONFIG_SOC_FLASH_NRF_UICR) || defined(CONFIG_SOC_FLASH_NRF_RRAM_UICR)
#define HUK_BACKEND_FLASH_API
#elif defined(CONFIG_NRFX_NVMC)
#define HUK_BACKEND_NVMC
#elif defined(CONFIG_NRFX_RRAMC) || defined(CONFIG_NRFX_MRAMC)
#define HUK_BACKEND_XRAMC
#endif

#if defined(HUK_BACKEND_XRAMC)
#if defined(CONFIG_NRFX_RRAMC)
#define XRAMC_WORD_WRITE(address, value) nrfx_rramc_word_write(address, value)

static bool xramc_configure(void)
{
	nrfx_rramc_config_t config = NRFX_RRAMC_DEFAULT_CONFIG(0);

	config.preload_timeout_enable = false;
	config.preload_timeout = 0;

	int err = nrfx_rramc_init(&config, NULL);

	return err == 0 || err == -EALREADY;
}
#else /* CONFIG_NRFX_MRAMC */
#define XRAMC_WORD_WRITE(address, value) nrfx_mramc_word_write(address, value)

static bool xramc_configure(void)
{
	nrfx_mramc_config_t config = NRFX_MRAMC_DEFAULT_CONFIG();

	int err = nrfx_mramc_init(&config, NULL);

	return err == 0 || err == -EALREADY;
}
#endif
#endif /* HUK_BACKEND_XRAMC */

int load_huk(void)
{
	if (!hw_unique_key_is_written(HUK_KEYSLOT_KDR)) {
		/* Directly reading flag via CPU address space */
		if (*(uint32_t *)huk_flag_addr == 0xFFFFFFFF) {
			printk("First boot, expecting app to write HUK.\n");
			/* Write done via NRFX API */
#if defined(HUK_BACKEND_FLASH_API)
			const uint32_t data = 0;
			const struct device *dev =
				DEVICE_DT_GET(DT_CHOSEN(zephyr_flash_controller));

			if (device_is_ready(dev)) {
				flash_write(dev, huk_flag_addr, &data, 4);
			} else {
				printk("Error: Unable to set Hardware Unique Key.\n");
				k_panic();
				return -1;
			}
#elif defined(HUK_BACKEND_NVMC)
			nrfx_nvmc_word_write(huk_flag_addr, 0);
#elif defined(HUK_BACKEND_XRAMC)
			if (!xramc_configure()) {
				printk("Error: Unable to set Hardware Unique Key.\n");
				k_panic();
				return -1;
			}

			XRAMC_WORD_WRITE(huk_flag_addr, 0);
#endif
			return 0;
		}
		printk("Error: Hardware Unique Key not present.\n");
		k_panic();
		return -1;
	}

	if (hw_unique_key_load_kdr() != HW_UNIQUE_KEY_SUCCESS) {
		printk("Error: Cannot load the Hardware Unique Key into the KDR.\n");
		k_panic();
		return -1;
	}

	return 0;
}

SYS_INIT(load_huk, PRE_KERNEL_2, 0);
#endif

static void validate_and_boot(const struct fw_info *fw_info, counter_t slot)
{
	printk("Attempting to boot slot %d.\r\n", slot);

	if (fw_info == NULL) {
		printk("No fw_info struct found.\r\n");
		return;
	}

	printk("Attempting to boot from address 0x%x.\r\n",
		fw_info->boot_address);

	if (!bl_validate_firmware_local(fw_info->address,
					fw_info)) {
		printk("Failed to validate, permanently invalidating!\r\n");
		fw_info_invalidate(fw_info);
		return;
	}

	printk("Firmware version %d\r\n", fw_info->version);

#ifdef CONFIG_SB_MONOTONIC_COUNTER_ROLLBACK_PROTECTION
	counter_t stored_version;

	int err = get_monotonic_version(&stored_version);

	if (err) {
		printk("Failed to read the monotonic counter!\r\n");
		return;
	}

	if (fw_info->version > stored_version) {
		int err = set_monotonic_version(fw_info->version, slot);

		if (err) {
			return;
		}
	}
#endif

	/*
	 * We can lock the keys and other resources now, as any failures
	 * in the bl_boot function are considered fatal and would prevent
	 * the alternate image from booting as well.
	 * Thus, we meet the criteria for calling bl_validate_housekeeping.
	 */
	bl_validate_housekeeping();

	bl_boot(fw_info);
}

#define BOOT_SLOT_0 0
#define BOOT_SLOT_1 1

int main(void)
{

#if defined(CONFIG_FPROTECT)
	int err = fprotect_area(b0_offset, b0_size);

	if (err) {
		printk("Failed to protect B0 flash, cancel startup.\r\n");
		return 0;
	}
#else
	printk("Fprotect disabled. No protection applied.\r\n");
#endif

#ifdef CONFIG_SB_LCS_AWARE
	printk("LCS-awareness enabled. Current LCS: %x\n\r", nrf_lcs_get());

	switch (nrf_lcs_get()) {
	case NRF_LCS_ASSEMBLY_AND_TEST:
	case NRF_LCS_PSA_ROT_PROVISIONING:
	case NRF_LCS_SECURED:
		/* Boot and update logic is allowed only in these three states. */
		break;

	default:
		printk("Device in an unbootable state: %x\n\r", nrf_lcs_get());
		return 0;
	}
#else
	printk("LCS-awareness disabled.\n\r");
#endif /* CONFIG_SB_LCS_AWARE */

	/* Get slot/partition start address and offset it with
	 * application header size.
	 */
	uint32_t s0_addr = s0_address_read() + APP_HEADER_SKIP;
	uint32_t s1_addr = s1_address_read() + APP_HEADER_SKIP;
	const struct fw_info *s0_info = fw_info_find(s0_addr);
	const struct fw_info *s1_info = fw_info_find(s1_addr);

	if (s0_info && s1_info) {
		if (s0_info->version >= s1_info->version) {
			validate_and_boot(s0_info, BOOT_SLOT_0);
			validate_and_boot(s1_info, BOOT_SLOT_1);
		} else {
			validate_and_boot(s1_info, BOOT_SLOT_1);
			validate_and_boot(s0_info, BOOT_SLOT_0);
		}
	} else if (s0_info) {
		validate_and_boot(s0_info, BOOT_SLOT_0);
	} else if (s1_info) {
		validate_and_boot(s1_info, BOOT_SLOT_1);
	}

	printk("No bootable image found. Aborting boot.\r\n");
	bl_validate_housekeeping();
	return 0;
}
