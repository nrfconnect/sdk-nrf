/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#ifndef NRF71_WIFI_FW_STATS_SHM_H__
#define NRF71_WIFI_FW_STATS_SHM_H__

/**
 * @file
 * @brief Firmware-owned statistics GDRAM (host must not access).
 *
 * Physical layout is defined in the SoC devicetree (nrf71_wifi_fw_stats_shm).
 * With CONFIG_NRF71_WIFI_FW_STATS_SHM_RESERVE, the Wi-Fi driver linker script
 * reserves this range. Do not map, memset, or read this region from the host.
 */

#include <zephyr/devicetree.h>

#if DT_NODE_HAS_STATUS(DT_NODELABEL(nrf71_wifi_fw_stats_shm), okay)

/** Devicetree node for the reserved stats region (documentation / LMAC alignment). */
#define NRF71_WIFI_FW_STATS_SHM_NODE DT_NODELABEL(nrf71_wifi_fw_stats_shm)

/** Base address of the firmware statistics area in GDRAM. */
#define NRF71_WIFI_FW_STATS_SHM_BASE DT_REG_ADDR(NRF71_WIFI_FW_STATS_SHM_NODE)

/** Size of the firmware statistics area in bytes (96 KiB by default). */
#define NRF71_WIFI_FW_STATS_SHM_SIZE DT_REG_SIZE(NRF71_WIFI_FW_STATS_SHM_NODE)

#else

#define NRF71_WIFI_FW_STATS_SHM_BASE 0U
#define NRF71_WIFI_FW_STATS_SHM_SIZE 0U

#endif

#endif /* NRF71_WIFI_FW_STATS_SHM_H__ */