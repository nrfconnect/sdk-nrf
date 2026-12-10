/**
 * @file
 *
 * @copyright Copyright (c) 2023 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <cracen_psa_hash.h>

#include <psa/crypto.h>
#include <psa/crypto_values.h>
#include <string.h>
#include <sxsymcrypt/hash.h>
#include <sxsymcrypt/internal.h>
#include <sxsymcrypt/hashdefs.h>
#include <cracen/statuscodes.h>
#include <zephyr/sys/__assert.h>
#include <cracen/common.h>
#include <nrf_security_mem_helpers.h>
#include "cracen_psa_primitives.h"

#if defined(PSA_NEED_CRACEN_AES_MMO_ZIGBEE)
#include <internal/aes/cracen_aes_mmo.h>
#endif

/* AES-MMO does not use the hash hardware, so it is the one algorithm in this file
 * that does not need an enabled sxsymcrypt hash algorithm.
 */
#if !defined(PSA_NEED_CRACEN_AES_MMO_ZIGBEE)
_Static_assert(SX_HASH_MAX_ENABLED_BLOCK_SIZE != 1,
	       "To compile this file you need at least one hash algorithm enabled in the driver "
	       "using the PSA_WANT_* configs.");
#endif

#if defined(PSA_NEED_CRACEN_AES_MMO_ZIGBEE)
static bool is_aes_mmo(psa_algorithm_t alg)
{
	return alg == PSA_ALG_AES_MMO_ZIGBEE;
}
#endif

psa_status_t cracen_hash_compute(psa_algorithm_t alg, const uint8_t *input, size_t input_length,
				 uint8_t *hash, size_t hash_size, size_t *hash_length)
{
	const struct sxhashalg *sx_hash_algo = NULL;

#if defined(PSA_NEED_CRACEN_AES_MMO_ZIGBEE)
	if (is_aes_mmo(alg)) {
		cracen_aes_mmo_operation_t operation = {0};
		psa_status_t psa_status = cracen_aes_mmo_update(&operation, input, input_length);

		if (psa_status == PSA_SUCCESS) {
			psa_status =
				cracen_aes_mmo_finish(&operation, hash, hash_size, hash_length);
		}

		safe_memzero(&operation, sizeof(operation));

		return psa_status;
	}
#endif

	psa_status_t psa_status = cracen_hash_get_algo(alg, &sx_hash_algo);

	if (psa_status != PSA_SUCCESS) {
		return psa_status;
	}

	if (sx_hash_get_alg_digestsz(sx_hash_algo) > hash_size) {
		return PSA_ERROR_BUFFER_TOO_SMALL;
	}

	*hash_length = sx_hash_get_alg_digestsz(sx_hash_algo);

	return silex_statuscodes_to_psa(cracen_hash_input(input, input_length, sx_hash_algo, hash));
}

psa_status_t cracen_hash_setup(cracen_hash_operation_t *operation, psa_algorithm_t alg)
{
	psa_status_t psa_status;

#if defined(PSA_NEED_CRACEN_AES_MMO_ZIGBEE)
	if (is_aes_mmo(alg)) {
		/* The PSA core has already zeroed the operation, which is all the
		 * state AES-MMO needs to start.
		 */
		operation->is_aes_mmo = true;

		return PSA_SUCCESS;
	}

	/* Internal callers do not zero the operation. */
	operation->is_aes_mmo = false;
#endif

	psa_status = cracen_hash_get_algo(alg, &operation->sx_hash_algo);
	if (psa_status != PSA_SUCCESS) {
		return psa_status;
	}
	operation->has_saved_state = false;

	operation->bytes_left_for_next_block = sx_hash_get_alg_blocksz(operation->sx_hash_algo);

	return PSA_SUCCESS;
}

static int init_or_resume_context(cracen_hash_operation_t *operation)
{
	int sx_status;

	/* The SX driver expects to have gotten some data, before being able to
	 * save the context; create or resume here.
	 */
	if (!operation->has_saved_state) {
		sx_status = sx_hash_create(&operation->sx_ctx, operation->sx_hash_algo,
					   sizeof(operation->sx_ctx));
		operation->has_saved_state = (sx_status == SX_OK);
	} else {
		sx_status = sx_hash_resume_state(&operation->sx_ctx);
	}
	return sx_status;
}

psa_status_t cracen_hash_update(cracen_hash_operation_t *operation, const uint8_t *input,
				const size_t input_length)
{
	int sx_status;
	size_t block_sz;
	size_t input_chunk_length = 0;
	size_t remaining_bytes = 0;

#if defined(PSA_NEED_CRACEN_AES_MMO_ZIGBEE)
	if (operation->is_aes_mmo) {
		return cracen_aes_mmo_update(&operation->aes_mmo, input, input_length);
	}
#endif

	/* Valid PSA call, just nothing to do */
	if (input_length == 0) {
		return PSA_SUCCESS;
	}

	/* After input_length check as it might be valid to have length 0 with
	 * input == NULL
	 */
	__ASSERT_NO_MSG(input != NULL);

	block_sz = sx_hash_get_alg_blocksz(operation->sx_hash_algo);
	if (input_length < operation->bytes_left_for_next_block) {
		/* sx_hash_feed doesn't buffer the input data until sx_hash_wait
		 * is called so a local buffer is used.
		 */
		size_t offset = block_sz - operation->bytes_left_for_next_block;
		memcpy(operation->input_buffer + offset, input, input_length);
		operation->bytes_left_for_next_block -= input_length;

		/* can't fill a full block so nothing more to do here */
		return PSA_SUCCESS;
	}

	sx_status = sx_hw_reserve(&operation->sx_ctx.dma, SX_HW_RESERVE_DEFAULT);
	if (sx_status != SX_OK) {
		return silex_statuscodes_to_psa(sx_status);
	}

	sx_status = init_or_resume_context(operation);
	if (sx_status != SX_OK) {
		goto exit;
	}

	/* Feed the data that are currently in the input buffer to the driver. */
	sx_status = sx_hash_feed(&operation->sx_ctx, operation->input_buffer,
				 block_sz - operation->bytes_left_for_next_block);
	if (sx_status != SX_OK) {
		goto exit;
	}

	/* Add as many full blocks as possible by adding as many input bytes as
	 * needed to get to be block aligned. The block size is not guaranteed to be
	 * power of two.
	 */
	input_chunk_length = input_length - ((input_length - operation->bytes_left_for_next_block) %
					     block_sz);
	remaining_bytes = input_length - input_chunk_length;

	/* forward the data to the driver and process the data */
	sx_status = sx_hash_feed(&operation->sx_ctx, input, input_chunk_length);
	if (sx_status != SX_OK) {
		goto exit;
	}

	sx_status = sx_hash_save_state(&operation->sx_ctx);
	if (sx_status != SX_OK) {
		goto exit;
	}

	/* Wait until partial processing is done */
	sx_status = sx_hash_wait(&operation->sx_ctx);
	if (sx_status != SX_OK) {
		goto exit;
	}
	/* As we just passed the last block reset the remaining size and clean
	 * input buffer
	 */
	operation->bytes_left_for_next_block = block_sz;
	safe_memzero(operation->input_buffer, sizeof(operation->input_buffer));

	/* Copy the remaining bytes to the local input buffer */
	if (remaining_bytes > 0) {
		memcpy(operation->input_buffer, input + input_chunk_length, remaining_bytes);
		operation->bytes_left_for_next_block -= remaining_bytes;
	}

exit:
	sx_hw_release(&operation->sx_ctx.dma);
	return silex_statuscodes_to_psa(sx_status);
}

psa_status_t cracen_hash_finish(cracen_hash_operation_t *operation, uint8_t *hash, size_t hash_size,
				size_t *hash_length)
{
	int sx_status;
	size_t block_sz;

	__ASSERT_NO_MSG(hash_length != NULL);

#if defined(PSA_NEED_CRACEN_AES_MMO_ZIGBEE)
	if (operation->is_aes_mmo) {
		return cracen_aes_mmo_finish(&operation->aes_mmo, hash, hash_size, hash_length);
	}
#endif

	if (sx_hash_get_alg_digestsz(operation->sx_hash_algo) > hash_size) {
		return PSA_ERROR_BUFFER_TOO_SMALL;
	}

	sx_status = sx_hw_reserve(&operation->sx_ctx.dma, SX_HW_RESERVE_DEFAULT);
	if (sx_status != SX_OK) {
		return silex_statuscodes_to_psa(sx_status);
	}

	sx_status = init_or_resume_context(operation);
	if (sx_status != SX_OK) {
		goto exit;
	}

	block_sz = sx_hash_get_alg_blocksz(operation->sx_hash_algo);
	sx_status = sx_hash_feed(&operation->sx_ctx, operation->input_buffer,
				 block_sz - operation->bytes_left_for_next_block);
	if (sx_status != SX_OK) {
		goto exit;
	}

	sx_status = sx_hash_digest(&operation->sx_ctx, hash);
	if (sx_status != SX_OK) {
		goto exit;
	}

	sx_status = sx_hash_wait(&operation->sx_ctx);
	if (sx_status != SX_OK) {
		goto exit;
	}

	*hash_length = sx_hash_get_alg_digestsz(operation->sx_hash_algo);

exit:
	sx_hw_release(&operation->sx_ctx.dma);
	return silex_statuscodes_to_psa(sx_status);
}
