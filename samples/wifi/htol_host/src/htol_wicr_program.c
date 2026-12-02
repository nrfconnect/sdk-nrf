/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <errno.h>
#include <stddef.h>
#include <stdint.h>

#include <zephyr/devicetree.h>
#include <zephyr/logging/log.h>

#include <nrfx_mramc.h>

#include "htol_wicr_data.h"
#include "htol_wicr_program.h"

LOG_MODULE_DECLARE(htol_host, CONFIG_LOG_DEFAULT_LEVEL);

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))
#endif

#define WICR_NODE DT_NODELABEL(wicr)
#define WICR_BASE   DT_REG_ADDR(WICR_NODE)
#define MRAM_CONFIGNVR_WICR_PAGE 0

struct htol_wicr_word {
	uint16_t offset;
	uint32_t value;
	const char *name;
};

static const struct htol_wicr_word htol_wicr_image[] = {
	{0x000, HTOL_WICR_LMAC_INIT_PC, "FIRMWARE.LMACINITPC"},
	{0x004, HTOL_WICR_UMAC_INIT_PC, "FIRMWARE.UMACINITPC"},
	{0x008, HTOL_WICR_LMAC_ROM_PATCH_ADDR, "FIRMWARE.LMACROMPATCHADDR"},
	{0x00C, HTOL_WICR_UMAC_ROM_PATCH_ADDR, "FIRMWARE.UMACROMPATCHADDR"},
	{0x080, HTOL_WICR_COMMAND_MBOX_ADDR, "IPCCONFIG.COMMANDMBOXADDR"},
	{0x084, HTOL_WICR_COMMAND_MBOX_SIZE, "IPCCONFIG.COMMANDMBOXSIZE"},
	{0x088, HTOL_WICR_EVENT_MBOX_ADDR, "IPCCONFIG.EVENTMBOXADDR"},
	{0x08C, HTOL_WICR_EVENT_MBOX_SIZE, "IPCCONFIG.EVENTMBOXSIZE"},
	{0x090, HTOL_WICR_SPARE_MBOX_ADDR, "IPCCONFIG.SPAREMBOXADDR"},
	{0x094, HTOL_WICR_SPARE_MBOX_SIZE, "IPCCONFIG.SPAREMBOXSIZE"},
	{0x100, HTOL_WICR_VTF_DATA_ADDR, "VTFDATA"},
};

static int htol_wicr_write_image(void)
{
	int err = 0;

	while (!nrfx_mramc_ready_check()) {
		/* Wait until MRAMC is ready. */
	}

	nrfx_mramc_confignvr_perm_set(true, MRAM_CONFIGNVR_WICR_PAGE);

	for (size_t i = 0; i < ARRAY_SIZE(htol_wicr_image); i++) {
		const struct htol_wicr_word *w = &htol_wicr_image[i];
		volatile uint32_t *reg = (uint32_t *)(WICR_BASE + w->offset);
		const uint32_t addr = (uint32_t)(WICR_BASE + w->offset);

		*reg = w->value;

		while (!nrfx_mramc_ready_check()) {
			/* Let the write commit before reading it back. */
		}

		if (*reg != w->value) {
			LOG_ERR("WICR 0x%08x [%s] verify failed (wanted 0x%08x, got 0x%08x)",
				addr, w->name, w->value, *reg);
			err = -EIO;
			break;
		}

		LOG_INF("WICR programmed 0x%08x [%s] = 0x%08x", addr, w->name, w->value);
	}

	while (!nrfx_mramc_ready_check()) {
		/* Do not lock the page with a write still in flight. */
	}

	nrfx_mramc_confignvr_perm_set(false, MRAM_CONFIGNVR_WICR_PAGE);

	return err;
}

int htol_wicr_program(void)
{
#if !DT_NODE_HAS_STATUS(WICR_NODE, okay)
	return -ENODEV;
#else
	return htol_wicr_write_image();
#endif
}