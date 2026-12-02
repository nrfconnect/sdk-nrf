/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>

#include "htol_test_mem.h"
#include "htol_test_status.h"

LOG_MODULE_DECLARE(htol_host, CONFIG_LOG_DEFAULT_LEVEL);

BUILD_ASSERT(sizeof(struct htol_status_mem) == HTOL_STATUS_BLOCK_SIZE,
	     "htol_status_mem must match HTOL_STATUS_BLOCK_SIZE");
BUILD_ASSERT(offsetof(struct htol_status_mem, test_status) == 0x00);
BUILD_ASSERT(offsetof(struct htol_status_mem, tx_packet_count) == 0x04);
BUILD_ASSERT(offsetof(struct htol_status_mem, crc_success_count) == 0x08);
BUILD_ASSERT(offsetof(struct htol_status_mem, crc_fail_count) == 0x0C);
BUILD_ASSERT(offsetof(struct htol_status_mem, reserved) == 0x10);

static void status_snapshot(struct htol_status_mem *dst,
			    const volatile uint8_t *base)
{
	__DSB();
	memcpy(dst, (const void *)base, sizeof(*dst));
}

static const char *test_status_str(uint32_t test_status)
{
	switch (test_status) {
	case HTOL_STATUS_TEST_NOT_STARTED:
		return "not started";
	case HTOL_STATUS_TEST_IN_PROGRESS:
		return "in progress";
	default:
		return "unknown";
	}
}

void htol_test_status_log(void)
{
	const volatile uint8_t *stat_mem =
		(const volatile uint8_t *)(uintptr_t)HTOL_STATUS_MEM_BASE;
	struct htol_status_mem st;

	status_snapshot(&st, stat_mem);

	LOG_INF("htol_status: test=%u (%s) tx_pkts=%u crc_ok=%u crc_fail=%u",
		st.test_status, test_status_str(st.test_status), st.tx_packet_count,
		st.crc_success_count, st.crc_fail_count);
}