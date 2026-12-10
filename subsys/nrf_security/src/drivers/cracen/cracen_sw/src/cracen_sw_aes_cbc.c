/*
 * Copyright (c) 2025 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <nrf_security_mem_helpers.h>
#include <psa/crypto.h>
#include <psa/crypto_values.h>
#include <stdbool.h>
#include <string.h>
#include <sxsymcrypt/aes.h>
#include <sxsymcrypt/blkcipher.h>
#include <sxsymcrypt/internal.h>
#include <sxsymcrypt/keyref.h>
#include <cracen/statuscodes.h>
#include <zephyr/sys/__assert.h>
#include <zephyr/sys/util.h>

#include <cracen_psa_primitives.h>
#include <cracen/common.h>
#include <cracen_sw_common.h>
#include <cracen_sw_aes_cbc.h>

psa_status_t cracen_sw_aes_cbc_setup(cracen_cipher_operation_t *operation,
				     const psa_key_attributes_t *attributes,
				     const uint8_t *key_buffer, size_t key_buffer_size,
				     psa_algorithm_t alg, enum cipher_operation dir)
{
	psa_status_t status;

	/* Verify key buffer fits in operation structure */
	if (key_buffer_size > sizeof(operation->key_buffer)) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	/* Copy the key into the operation struct */
	memcpy(operation->key_buffer, key_buffer, key_buffer_size);

	/* Load the key reference for ECB operations */
	status = cracen_load_keyref(attributes, operation->key_buffer, key_buffer_size,
				    &operation->keyref);
	if (status != PSA_SUCCESS) {
		return status;
	}

	/* Initialize the operation */
	operation->alg = alg;
	operation->dir = dir;
	operation->blk_size = SX_BLKCIPHER_AES_BLK_SZ;
	operation->unprocessed_input_bytes = 0;
	/* We don't consider the initialization finalized until IV is set */
	operation->initialized = false;

	return PSA_SUCCESS;
}

psa_status_t cracen_sw_aes_cbc_set_iv(cracen_cipher_operation_t *operation, const uint8_t *iv,
				      size_t iv_length)
{
	if (iv_length != SX_BLKCIPHER_AES_BLK_SZ) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	operation->unprocessed_input_bytes = 0;
	memcpy(operation->iv, iv, iv_length);
	operation->initialized = true;

	return PSA_SUCCESS;
}

/* Longest CBC job in bytes. The DMA limit is 16 MiB, so any multiple of 16 up to that works;
 * a longer update runs as several jobs.
 */
#define CBC_MAX_JOB_SZ (1u << 16)

static psa_status_t cbc_blocks(cracen_cipher_operation_t *operation, const uint8_t *input,
			       uint8_t *output, size_t length)
{
	return cracen_sw_aes_cbc_blocks(&operation->cipher, &operation->keyref,
					operation->dir == CRACEN_DECRYPT, operation->iv, input,
					output, length);
}

/* One block for finish(), reserving CRACEN for the call */
static psa_status_t cbc_finish_block(cracen_cipher_operation_t *operation, const uint8_t *input,
				     uint8_t *output)
{
	psa_status_t status;

	status = silex_statuscodes_to_psa(
		sx_hw_reserve(&operation->cipher.dma, SX_HW_RESERVE_CM_ENABLED));
	if (status != PSA_SUCCESS) {
		return status;
	}

	status = cbc_blocks(operation, input, output, SX_BLKCIPHER_AES_BLK_SZ);
	sx_hw_release(&operation->cipher.dma);
	return status;
}

/* Runs the blocks that update() outputs, with CRACEN reserved by the caller */
static psa_status_t cbc_update_blocks(cracen_cipher_operation_t *operation, bool keep_last,
				      const uint8_t *input, size_t input_length, uint8_t *output)
{
	psa_status_t status;
	size_t whole_length;

	/* Complete the buffered block and run it */
	if (operation->unprocessed_input_bytes > 0) {
		size_t fill = MIN(input_length,
				  SX_BLKCIPHER_AES_BLK_SZ - operation->unprocessed_input_bytes);

		memcpy(operation->unprocessed_input + operation->unprocessed_input_bytes, input,
		       fill);
		operation->unprocessed_input_bytes += fill;
		input += fill;
		input_length -= fill;

		/* update() buffers input that completes no block to output, so the block is
		 * full here, and CBC-PKCS7 decrypt has more input after it to keep instead.
		 */
		__ASSERT_NO_MSG(operation->unprocessed_input_bytes == SX_BLKCIPHER_AES_BLK_SZ);
		__ASSERT_NO_MSG(!keep_last || input_length > 0);

		status = cbc_blocks(operation, operation->unprocessed_input, output,
				    SX_BLKCIPHER_AES_BLK_SZ);
		if (status != PSA_SUCCESS) {
			return status;
		}
		output += SX_BLKCIPHER_AES_BLK_SZ;
		operation->unprocessed_input_bytes = 0;
	}

	/* Whole blocks go straight from input to output */
	whole_length = input_length - (input_length % SX_BLKCIPHER_AES_BLK_SZ);
	if (keep_last && whole_length == input_length && whole_length > 0) {
		whole_length -= SX_BLKCIPHER_AES_BLK_SZ;
	}

	while (whole_length > 0) {
		size_t job_length = MIN(whole_length, CBC_MAX_JOB_SZ);

		status = cbc_blocks(operation, input, output, job_length);
		if (status != PSA_SUCCESS) {
			return status;
		}
		input += job_length;
		output += job_length;
		input_length -= job_length;
		whole_length -= job_length;
	}

	memcpy(operation->unprocessed_input, input, input_length);
	operation->unprocessed_input_bytes = input_length;

	return PSA_SUCCESS;
}

psa_status_t cracen_sw_aes_cbc_update(cracen_cipher_operation_t *operation, const uint8_t *input,
				      size_t input_length, uint8_t *output, size_t output_size,
				      size_t *output_length)
{
	psa_status_t status;
	size_t required_output;
	bool keep_last;

	*output_length = 0;

	if (!operation->initialized) {
		return PSA_ERROR_BAD_STATE;
	}

	/* Valid operation, we just don't do anything */
	if (input_length == 0) {
		return PSA_SUCCESS;
	}

	if (output == NULL || output_size < input_length + operation->unprocessed_input_bytes) {
		return PSA_ERROR_BUFFER_TOO_SMALL;
	}

	/* Only whole blocks are output, and CBC-PKCS7 decrypt keeps the last one for finish */
	keep_last = operation->dir == CRACEN_DECRYPT && operation->alg == PSA_ALG_CBC_PKCS7;
	required_output = input_length + operation->unprocessed_input_bytes;
	if (keep_last && (required_output % SX_BLKCIPHER_AES_BLK_SZ) == 0) {
		required_output -= SX_BLKCIPHER_AES_BLK_SZ;
	}
	required_output -= required_output % SX_BLKCIPHER_AES_BLK_SZ;

	/* Input that does not complete a block to output is only buffered */
	if (required_output == 0) {
		memcpy(operation->unprocessed_input + operation->unprocessed_input_bytes, input,
		       input_length);
		operation->unprocessed_input_bytes += input_length;
		return PSA_SUCCESS;
	}

	status = silex_statuscodes_to_psa(
		sx_hw_reserve(&operation->cipher.dma, SX_HW_RESERVE_CM_ENABLED));
	if (status != PSA_SUCCESS) {
		return status;
	}

	status = cbc_update_blocks(operation, keep_last, input, input_length, output);
	sx_hw_release(&operation->cipher.dma);
	if (status != PSA_SUCCESS) {
		return status;
	}

	*output_length = required_output;
	return PSA_SUCCESS;
}

static psa_status_t verify_and_remove_pkcs7_padding(const uint8_t *block, uint8_t *output,
						    size_t output_size, size_t *output_length)
{
	uint8_t padding = block[SX_BLKCIPHER_AES_BLK_SZ - 1];
	size_t padding_index = SX_BLKCIPHER_AES_BLK_SZ - padding;
	uint32_t failure = 0;

	failure |= (padding > SX_BLKCIPHER_AES_BLK_SZ);
	failure |= (padding == 0);

	for (size_t i = 0; i < SX_BLKCIPHER_AES_BLK_SZ; i++) {
		failure |= (block[i] ^ padding) * (i >= padding_index);
	}

	*output_length = SX_BLKCIPHER_AES_BLK_SZ - padding;

	if (failure != 0) {
		*output_length = 0;
		return PSA_ERROR_INVALID_PADDING;
	}

	if (*output_length > output_size) {
		*output_length = 0;
		return PSA_ERROR_BUFFER_TOO_SMALL;
	}

	memcpy(output, block, *output_length);

	return PSA_SUCCESS;
}

static psa_status_t finish_pkcs7_encrypt(cracen_cipher_operation_t *operation, uint8_t *output,
					 size_t output_size, size_t *output_length)
{
	psa_status_t status;
	uint8_t padding = (uint8_t)(SX_BLKCIPHER_AES_BLK_SZ - operation->unprocessed_input_bytes);

	/* We always use a temp buffer due to the need to handle inplace encryption */
	uint8_t temp_output[SX_BLKCIPHER_AES_BLK_SZ];

	if (output_size < SX_BLKCIPHER_AES_BLK_SZ) {
		return PSA_ERROR_BUFFER_TOO_SMALL;
	}

	memset(operation->unprocessed_input + operation->unprocessed_input_bytes, padding, padding);

	status = cbc_finish_block(operation, operation->unprocessed_input, temp_output);
	if (status != PSA_SUCCESS) {
		goto exit;
	}
	memcpy(output, temp_output, SX_BLKCIPHER_AES_BLK_SZ);

	*output_length = SX_BLKCIPHER_AES_BLK_SZ;

exit:
	safe_memzero(temp_output, sizeof(temp_output));
	return status;
}

static psa_status_t finish_pkcs7_decrypt(cracen_cipher_operation_t *operation, uint8_t *output,
					 size_t output_size, size_t *output_length)
{
	psa_status_t status;
	uint8_t decrypted_block[SX_BLKCIPHER_AES_BLK_SZ];

	if (operation->unprocessed_input_bytes != SX_BLKCIPHER_AES_BLK_SZ) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	status = cbc_finish_block(operation, operation->unprocessed_input, decrypted_block);
	if (status != PSA_SUCCESS) {
		goto exit;
	}

	status = verify_and_remove_pkcs7_padding(decrypted_block, output, output_size,
						 output_length);

exit:
	safe_memzero(decrypted_block, sizeof(decrypted_block));
	return status;
}

static psa_status_t finish_no_padding(cracen_cipher_operation_t *operation, uint8_t *output,
				      size_t output_size, size_t *output_length)
{
	psa_status_t status;
	/* We always use a temp buffer due to the need to handle inplace encryption */
	uint8_t temp_output[SX_BLKCIPHER_AES_BLK_SZ];

	*output_length = 0;

	if (operation->unprocessed_input_bytes == 0) {
		return PSA_SUCCESS;
	}

	if (operation->unprocessed_input_bytes != SX_BLKCIPHER_AES_BLK_SZ) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	if (output_size < SX_BLKCIPHER_AES_BLK_SZ) {
		return PSA_ERROR_BUFFER_TOO_SMALL;
	}

	status = cbc_finish_block(operation, operation->unprocessed_input, temp_output);
	if (status != PSA_SUCCESS) {
		goto exit;
	}
	memcpy(output, temp_output, SX_BLKCIPHER_AES_BLK_SZ);

	*output_length = SX_BLKCIPHER_AES_BLK_SZ;

exit:
	safe_memzero(temp_output, sizeof(temp_output));
	return status;
}

psa_status_t cracen_sw_aes_cbc_finish(cracen_cipher_operation_t *operation, uint8_t *output,
				      size_t output_size, size_t *output_length)
{
	psa_status_t status;

	*output_length = 0;

	if (!operation->initialized) {
		return PSA_ERROR_BAD_STATE;
	}

	if (operation->alg == PSA_ALG_CBC_PKCS7) {
		status = (operation->dir == CRACEN_ENCRYPT)
				 ? finish_pkcs7_encrypt(operation, output, output_size,
							output_length)
				 : finish_pkcs7_decrypt(operation, output, output_size,
							output_length);
	} else {
		status = finish_no_padding(operation, output, output_size, output_length);
	}

	if (status != PSA_SUCCESS) {
		return status;
	}

	operation->unprocessed_input_bytes = 0;
	safe_memzero(operation->unprocessed_input, SX_BLKCIPHER_AES_BLK_SZ);
	operation->initialized = false;

	return PSA_SUCCESS;
}

static psa_status_t cbc_crypt(const psa_key_attributes_t *attributes, const uint8_t *key_buffer,
			      size_t key_buffer_size, psa_algorithm_t alg, const uint8_t *iv,
			      size_t iv_length, const uint8_t *input, size_t input_length,
			      uint8_t *output, size_t output_size, size_t *output_length,
			      enum cipher_operation dir)
{
	psa_status_t status;
	cracen_cipher_operation_t operation = {0};
	size_t update_length;
	size_t finish_length;

	if (input_length > 0 && input == NULL) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	if (output_size > 0 && output == NULL) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	*output_length = 0;
	operation.alg = alg;

	status = cracen_sw_aes_cbc_setup(&operation, attributes, key_buffer, key_buffer_size, alg,
					 dir);
	if (status != PSA_SUCCESS) {
		goto exit;
	}

	status = cracen_sw_aes_cbc_set_iv(&operation, iv, iv_length);
	if (status != PSA_SUCCESS) {
		goto exit;
	}

	status = cracen_sw_aes_cbc_update(&operation, input, input_length, output, output_size,
					  &update_length);
	if (status != PSA_SUCCESS) {
		goto exit;
	}

	status = cracen_sw_aes_cbc_finish(&operation, output + update_length,
					  output_size - update_length, &finish_length);
	if (status != PSA_SUCCESS) {
		goto exit;
	}

	*output_length = update_length + finish_length;

exit:
	if (status != PSA_SUCCESS && output != NULL) {
		safe_memzero(output, output_size);
	}
	safe_memzero(&operation, sizeof(operation));
	return status;
}

psa_status_t cracen_sw_aes_cbc_encrypt(const psa_key_attributes_t *attributes,
				       const uint8_t *key_buffer, size_t key_buffer_size,
				       psa_algorithm_t alg, const uint8_t *iv, size_t iv_length,
				       const uint8_t *input, size_t input_length, uint8_t *output,
				       size_t output_size, size_t *output_length)
{
	return cbc_crypt(attributes, key_buffer, key_buffer_size, alg, iv, iv_length, input,
			 input_length, output, output_size, output_length, CRACEN_ENCRYPT);
}

psa_status_t cracen_sw_aes_cbc_decrypt(const psa_key_attributes_t *attributes,
				       const uint8_t *key_buffer, size_t key_buffer_size,
				       psa_algorithm_t alg, const uint8_t *iv, size_t iv_length,
				       const uint8_t *input, size_t input_length, uint8_t *output,
				       size_t output_size, size_t *output_length)
{
	return cbc_crypt(attributes, key_buffer, key_buffer_size, alg, iv, iv_length, input,
			 input_length, output, output_size, output_length, CRACEN_DECRYPT);
}
