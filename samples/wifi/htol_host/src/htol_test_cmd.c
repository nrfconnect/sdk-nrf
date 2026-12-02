/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <zephyr/autoconf.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>

#include "htol_test_cmd.h"
#include "htol_test_mem.h"

LOG_MODULE_DECLARE(htol_host, CONFIG_LOG_DEFAULT_LEVEL);

BUILD_ASSERT(HTOL_CMD_MEM_SIZE >= HTOL_CMD_BLOCK_SIZE,
	     "HTOL command shared memory too small");

/** Command block (64 bytes) at htol_cmd_mem — host write. */
struct htol_fw_cmd {
	uint32_t channel;
	uint32_t operating_band;
	uint64_t tx_period_ms;
	uint64_t rx_time_ms;
	uint32_t tx_gain_dbm;
	uint8_t reserved[32];
	uint32_t kick;
} __packed;

BUILD_ASSERT(sizeof(struct htol_fw_cmd) == 64);
BUILD_ASSERT(offsetof(struct htol_fw_cmd, kick) == 0x3C);

static void cmd_write_field(volatile uint8_t *base, size_t offset,
			    const void *src, size_t len)
{
	memcpy((void *)(base + offset), src, len);
	__DSB();
}

int htol_test_cmd_start(void)
{
	volatile uint8_t *cmd_mem = (volatile uint8_t *)(uintptr_t)HTOL_CMD_MEM_BASE;
	uint32_t u32;
	uint64_t u64;

	memset((void *)cmd_mem, 0, sizeof(struct htol_fw_cmd));

	u32 = (uint32_t)CONFIG_HTOL_TEST_CHANNEL;
	cmd_write_field(cmd_mem, offsetof(struct htol_fw_cmd, channel), &u32, sizeof(u32));

	u32 = (uint32_t)CONFIG_HTOL_TEST_OPERATING_BAND;
	cmd_write_field(cmd_mem, offsetof(struct htol_fw_cmd, operating_band), &u32, sizeof(u32));

	u64 = (uint64_t)CONFIG_HTOL_TEST_TX_PERIOD_MS;
	cmd_write_field(cmd_mem, offsetof(struct htol_fw_cmd, tx_period_ms), &u64, sizeof(u64));

	u64 = (uint64_t)CONFIG_HTOL_TEST_RX_TIME_MS;
	cmd_write_field(cmd_mem, offsetof(struct htol_fw_cmd, rx_time_ms), &u64, sizeof(u64));

	u32 = (uint32_t)CONFIG_HTOL_TEST_TX_GAIN_DBM;
	cmd_write_field(cmd_mem, offsetof(struct htol_fw_cmd, tx_gain_dbm), &u32, sizeof(u32));

	u32 = (uint32_t)CONFIG_HTOL_TEST_KICK_VALUE;
	cmd_write_field(cmd_mem, offsetof(struct htol_fw_cmd, kick), &u32, sizeof(u32));

	LOG_DBG("htol_cmd_mem programmed @ 0x%08x", HTOL_CMD_MEM_BASE);

	return 0;
}