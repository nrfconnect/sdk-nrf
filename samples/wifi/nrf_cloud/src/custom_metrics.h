/* Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#ifndef _CUSTOM_METRICS_H_
#define _CUSTOM_METRICS_H_

/* Update the custom Memfault metrics defined in config/memfault_metrics_heartbeat_config.def */
#if defined(CONFIG_MEMFAULT)
#include <memfault/metrics/metrics.h>

#define METRIC_SET_SIGNED(key, value) MEMFAULT_METRIC_SET_SIGNED(key, value)
#define METRIC_ADD(key, amount) MEMFAULT_METRIC_ADD(key, amount)
#define METRIC_TIMER_START(key) MEMFAULT_METRIC_TIMER_START(key)
#define METRIC_TIMER_STOP(key) MEMFAULT_METRIC_TIMER_STOP(key)
#define METRIC_SET_STRING(key, value) MEMFAULT_METRIC_SET_STRING(key, value)
#else
#define METRIC_SET_SIGNED(key, value)
#define METRIC_ADD(key, amount)
#define METRIC_TIMER_START(key)
#define METRIC_TIMER_STOP(key)
#define METRIC_SET_STRING(key, value)
#endif

#endif /* _CUSTOM_METRICS_H_ */
