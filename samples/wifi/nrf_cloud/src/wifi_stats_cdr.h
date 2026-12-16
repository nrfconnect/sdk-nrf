/* Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#ifndef _WIFI_STATS_CDR_H_
#define _WIFI_STATS_CDR_H_

/**
 * @brief Capture the Wi-Fi interface statistics as a Memfault Custom Data Recording.
 *
 * The recording is uploaded with the next Memfault chunks post.
 *
 * @return 0 on success, -EBUSY if the previous recording is not uploaded yet,
 *         or another negative error code.
 */
int wifi_stats_cdr_capture(void);

#endif /* _WIFI_STATS_CDR_H_ */
