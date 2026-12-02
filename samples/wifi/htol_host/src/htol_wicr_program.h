/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#ifndef HTOL_WICR_PROGRAM_H__
#define HTOL_WICR_PROGRAM_H__

/**
 * Program WICR NVR from @c htol_wicr_data.h (firmware, IPC, VTF; not HTOL mem).
 *
 * Called explicitly from main; does not use SoC @c wicr_setup().
 *
 * @return 0 on success, negative errno on failure.
 */
int htol_wicr_program(void);

#endif /* HTOL_WICR_PROGRAM_H__ */