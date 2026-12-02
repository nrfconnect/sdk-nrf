/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#ifndef WIFI_SUBSYS_BRINGUP_H__
#define WIFI_SUBSYS_BRINGUP_H__

/**
 * Bring up the nRF71 Wi-Fi hardware without the Zephyr Wi-Fi driver.
 *
 * Antenna switch power/steering, RPU power/clock enable, and LMAC/UMAC VPR
 * start from WICR init PCs. WICR NVR is programmed separately via
 * @c htol_wicr_program() in main.
 * LMAC/UMAC patch binaries must already reside in flash (not merged in this build).
 *
 * @return 0 on success, negative errno on failure.
 */
int htol_wifi_subsys_bringup(void);

/** Log WICR firmware and data fields (after programming). */
void htol_wicr_log(void);

#endif /* WIFI_SUBSYS_BRINGUP_H__ */