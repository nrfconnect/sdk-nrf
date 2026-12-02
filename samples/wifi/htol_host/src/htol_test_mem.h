/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#ifndef HTOL_TEST_MEM_H__
#define HTOL_TEST_MEM_H__

#include <stdint.h>

/**
 * HTOL command and status regions in host–firmware shared memory.
 *
 * Fixed addresses for host read/write only; not programmed into WICR.
 * Update when the firmware memory map changes.
 */

/** Host → firmware command block (htol_cmd_mem). */
#define HTOL_CMD_MEM_BASE      0x2800c688U
#define HTOL_CMD_MEM_SIZE      HTOL_CMD_BLOCK_SIZE

/** Firmware → host status block (htol_status_mem). */
#define HTOL_STATUS_MEM_BASE   0x2800c668U
#define HTOL_STATUS_MEM_SIZE   HTOL_STATUS_BLOCK_SIZE

#define HTOL_CMD_BLOCK_SIZE    64U
#define HTOL_STATUS_BLOCK_SIZE 32U

/** Test status @ offset 0x00 (firmware). */
#define HTOL_STATUS_TEST_NOT_STARTED 0U
#define HTOL_STATUS_TEST_IN_PROGRESS 1U

/**
 * Status block at HTOL_STATUS_MEM_BASE (firmware write, host read).
 */
struct htol_status_mem {
	uint32_t test_status;
	uint32_t tx_packet_count;
	uint32_t crc_success_count;
	uint32_t crc_fail_count;
	uint8_t reserved[16];
} __packed;

#endif /* HTOL_TEST_MEM_H__ */