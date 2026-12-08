/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/**
 * @file
 * @brief nRF71 Wi-Fi driver API for applications.
 */

#ifndef NRF71_WIFI_H__
#define NRF71_WIFI_H__

#include <stdbool.h>
#include <zephyr/net/net_if.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Ignore or honor the broadcast TIM in power save.
 *
 * With the broadcast TIM ignored, the station still wakes at each DTIM beacon
 * and stays awake for buffered unicast, but goes back to sleep straight away
 * when the TIM shows only buffered broadcast/multicast. Broadcast/multicast
 * frames received while awake for another reason still go to the host.
 * Unlike the listen interval wakeup mode, which skips DTIM beacons, unicast
 * latency stays at the DTIM interval; the two can be combined.
 *
 * While it is ignored, nothing on the LAN can reach the station through
 * broadcast (ARP, DHCP, DNS, service discovery, IPv6 neighbor discovery), so
 * ignore it only once the application no longer needs broadcast traffic.
 *
 * The setting lasts for one connection: the firmware honors the broadcast TIM
 * again on every BSSID change (connect, roam, disconnect) and on init.
 *
 * @param iface Station interface of the nRF71 driver.
 * @param ignore true to ignore the broadcast TIM, false to honor it (default).
 *
 * @retval 0 On success.
 * @retval -EINVAL @p iface is not a station interface of the nRF71 driver.
 * @retval -ENODEV The driver or the interface is not up.
 * @retval -ENOTCONN The interface is not connected.
 * @retval -EIO The firmware command failed.
 */
int nrf71_wifi_bcast_tim_ignore(struct net_if *iface, bool ignore);

/**
 * @brief Get whether the broadcast TIM is ignored.
 *
 * See nrf71_wifi_bcast_tim_ignore().
 *
 * @param iface Station interface of the nRF71 driver.
 * @param ignored Set to true if the broadcast TIM is ignored on the current
 *                connection, false if it is honored.
 *
 * @retval 0 On success.
 * @retval -EINVAL @p iface is not a station interface of the nRF71 driver, or
 *                 @p ignored is NULL.
 * @retval -ENODEV The driver or the interface is not up.
 */
int nrf71_wifi_bcast_tim_is_ignored(struct net_if *iface, bool *ignored);

#ifdef __cplusplus
}
#endif

#endif /* NRF71_WIFI_H__ */
