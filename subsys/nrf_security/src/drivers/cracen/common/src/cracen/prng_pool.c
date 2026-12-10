/*
 * Copyright (c) 2023 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <stddef.h>
#include <stdint.h>
#include <cracen_psa.h>
#include <cracen_psa_ctr_drbg.h>
#include <cracen/statuscodes.h>
#include <cracen/hardware.h>
#include <zephyr/kernel.h>
#include <nrf_security_mutexes.h>
#include <nrf_security_mem_helpers.h>
#include <string.h>

/* We want to avoid reserving excessive RAM and invoking
 * the PRNG too often. 32 was arbitrarily chosen here
 * and can be freely adjusted later when we test this
 * in practice.
 *
 * Memory-constrained platforms use a smaller pool.
 */
#ifdef CONFIG_CRACEN_SMALL_PRNG_POOL
#define PRNG_POOL_SIZE (8)
#else
#define PRNG_POOL_SIZE (32)
#endif

static uint32_t prng_pool[PRNG_POOL_SIZE];
static uint32_t prng_pool_remaining;


/* Protects the pool only. It is never held while another mutex is taken. */
NRF_SECURITY_MUTEX_DEFINE(cracen_prng_pool_mutex);

int cracen_prng_value_from_pool(uint32_t *prng_value)
{
	nrf_security_mutex_lock(cracen_prng_pool_mutex);

	while (prng_pool_remaining == 0) {
		uint32_t refill[PRNG_POOL_SIZE];
		psa_status_t psa_status = PSA_ERROR_CORRUPTION_DETECTED;

		/* The PRNG takes other mutexes, so generate the refill without the pool mutex. */
		nrf_security_mutex_unlock(cracen_prng_pool_mutex);

		psa_status = cracen_get_random(NULL, (uint8_t *)refill, sizeof(refill));
		if (psa_status != PSA_SUCCESS) {
			safe_memzero(refill, sizeof(refill));
			return SX_ERR_UNKNOWN_ERROR;
		}

		nrf_security_mutex_lock(cracen_prng_pool_mutex);

		/* Another thread can have refilled the pool in the meantime. */
		if (prng_pool_remaining == 0) {
			memcpy(prng_pool, refill, sizeof(prng_pool));
			prng_pool_remaining = PRNG_POOL_SIZE;
		}
		safe_memzero(refill, sizeof(refill));
	}

	*prng_value = prng_pool[prng_pool_remaining - 1];
	prng_pool_remaining--;

	nrf_security_mutex_unlock(cracen_prng_pool_mutex);
	return SX_OK;
}
