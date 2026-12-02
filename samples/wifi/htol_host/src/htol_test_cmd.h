/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#ifndef HTOL_TEST_CMD_H__
#define HTOL_TEST_CMD_H__

/**
 * @brief Program htol_cmd_mem and kick the firmware test.
 *
 * @return 0 on success, negative errno on failure.
 */
int htol_test_cmd_start(void);

#endif /* HTOL_TEST_CMD_H__ */