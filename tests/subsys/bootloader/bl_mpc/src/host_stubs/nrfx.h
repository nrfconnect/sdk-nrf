/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/* Minimal replacement for nrfx.h, sufficient for hal/nrf_mpc.h on a host build. */

#ifndef HOST_STUBS_NRFX_H_
#define HOST_STUBS_NRFX_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <nrf.h>

#define NRF_STATIC_INLINE static inline
#define NRFX_ASSERT(expression)
#define NRFX_STATIC_ASSERT(expression) _Static_assert(expression, "assertion failed")

static inline bool nrf_event_check(void const *p_reg, uint32_t event)
{
	return *(volatile uint32_t const *)((uint8_t const *)p_reg + event) != 0U;
}

static inline void nrf_event_readback(void *p_event_reg)
{
	(void)*(volatile uint32_t *)p_event_reg;
}

static inline uint32_t nrf_task_event_address_get(void const *p_reg, uint32_t task_event)
{
	return (uint32_t)(uintptr_t)p_reg + task_event;
}

#endif /* HOST_STUBS_NRFX_H_ */
