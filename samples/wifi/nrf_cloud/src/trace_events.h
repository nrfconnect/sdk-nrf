/* Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#ifndef _TRACE_EVENTS_H_
#define _TRACE_EVENTS_H_

#if defined(CONFIG_SAMPLE_MEMFAULT_TRACE_EVENTS)
#include <memfault/core/trace_event.h>

/* Report a Memfault trace event, with a reason from config/memfault_trace_reason_user_config.def */
#define TRACE_EVENT(reason, ...) MEMFAULT_TRACE_EVENT_WITH_LOG(reason, __VA_ARGS__)
#else
#define TRACE_EVENT(reason, ...)
#endif

#endif /* _TRACE_EVENTS_H_ */
