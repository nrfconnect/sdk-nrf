/*
 * Copyright (c) 2025 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <stdint.h>
#include <stdbool.h>

#include <zephyr/kernel.h>
#include <zephyr/cache.h>
#include <zephyr/logging/log.h>

#include "bounce_buffers.h"

LOG_MODULE_REGISTER(psa_ssf_crypto_client, CONFIG_PSA_SSF_CRYPTO_CLIENT_LOG_LEVEL);

/* The remote writes out buffers to RAM directly. A local store to a D-cache line that holds part
 * of an out buffer can leave out buffer data dirty in the cache: on a miss, the nRF54H20 D-cache
 * allocates an 8-byte sector and marks the whole sector dirty. The flush after the call then writes
 * that stale data over what the remote wrote. An out buffer is therefore only cache-safe when it
 * occupies whole D-cache lines.
 */
#define OUT_BUFFER_ALIGNMENT CONFIG_DCACHE_LINE_SIZE

/* Before bouncing was extended to whole D-cache lines, any word-aligned out buffer was used in
 * place. Such a buffer is still used in place when its bounce buffer does not fit in the heap, so
 * that no call fails that used to succeed.
 */
#define LEGACY_OUT_BUFFER_ALIGNMENT sizeof(uintptr_t)

static K_HEAP_DEFINE(out_buffer_heap,
		     ROUND_UP(CONFIG_PSA_SSF_CRYPTO_CLIENT_OUT_HEAP_SIZE, OUT_BUFFER_ALIGNMENT));

static bool is_buffer_aligned(const void *buffer, size_t size, size_t alignment)
{
	return IS_ALIGNED(buffer, alignment) && IS_ALIGNED(size, alignment);
}

void *bounce_buffers_prepare(void *original_buffer, size_t size)
{
	void *out_buffer;

	if (size == 0 || is_buffer_aligned(original_buffer, size, OUT_BUFFER_ALIGNMENT)) {
		return original_buffer;
	}

	out_buffer = k_heap_aligned_alloc(&out_buffer_heap, OUT_BUFFER_ALIGNMENT,
					  ROUND_UP(size, OUT_BUFFER_ALIGNMENT), K_NO_WAIT);
	if (out_buffer == NULL) {
		if (is_buffer_aligned(original_buffer, size, LEGACY_OUT_BUFFER_ALIGNMENT)) {
			LOG_WRN_ONCE("Out buffer %p (%zu bytes) is not D-cache line aligned "
				     "and does not fit in the bounce buffer heap; using it in "
				     "place",
				     original_buffer, size);
			return original_buffer;
		}

		out_buffer = k_heap_alloc(&out_buffer_heap, size, K_NO_WAIT);
		if (out_buffer == NULL) {
			return NULL;
		}
	}

	memcpy(out_buffer, original_buffer, size);

	return out_buffer;
}

void bounce_buffers_release(void *original_buffer, void *out_buffer, size_t size)
{
	if (out_buffer == NULL || out_buffer == original_buffer) {
		return;
	}

	memcpy(original_buffer, out_buffer, size);
	/* Clear buffer before returning it to not leak sensitive data */
	memset(out_buffer, 0, size);
	sys_cache_data_flush_range(out_buffer, size);
	k_heap_free(&out_buffer_heap, out_buffer);
}
