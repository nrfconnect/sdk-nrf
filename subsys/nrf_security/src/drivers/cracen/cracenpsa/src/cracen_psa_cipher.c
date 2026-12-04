/**
 *
 * @file
 *
 * @copyright Copyright (c) 2023 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <cracen_psa_cipher.h>

#include <cracen/common.h>
#include <nrf_security_mem_helpers.h>
#include <psa/crypto.h>
#include <psa/crypto_values.h>
#include <stdbool.h>
#include <string.h>
#include <sxsymcrypt/aes.h>
#include <sxsymcrypt/blkcipher.h>
#include <sxsymcrypt/chachapoly.h>
#include <sxsymcrypt/internal.h>
#include <sxsymcrypt/keyref.h>
#include <cracen/statuscodes.h>
#include <zephyr/sys/__assert.h>

#include "cracen_psa_primitives.h"

#include <internal/aes/cracen_aes_ecb.h>
#include <internal/aes/cracen_aes_cbc.h>

#if defined(PSA_NEED_CRACEN_CTR_SIZE_WORKAROUNDS) && defined(PSA_NEED_CRACEN_CTR_AES)
#include <cracen_sw_aes_ctr.h>
#endif

/* operation->iv is one cipher block holding the ChaCha20 block counter followed by
 * the nonce.
 */
#define CHACHA20_NONCE_LENGTH PSA_CIPHER_IV_LENGTH(PSA_KEY_TYPE_CHACHA20, PSA_ALG_STREAM_CIPHER)
#define CHACHA20_NONCE_OFFSET (SX_BLKCIPHER_IV_SZ - CHACHA20_NONCE_LENGTH)

static bool is_alg_supported(psa_algorithm_t alg, const psa_key_attributes_t *attributes)
{
	bool is_supported = false;

	switch (alg) {
	case PSA_ALG_STREAM_CIPHER:
		/* This is needed because in the PSA APIs the PSA_ALG_STREAM_CIPHER
		 *  relies on the key type to identify which algorithm to use. Here we
		 *  make sure that the key type is supported before we continue.
		 */
		if (IS_ENABLED(PSA_NEED_CRACEN_STREAM_CIPHER_CHACHA20)) {
			is_supported = (psa_get_key_type(attributes) == PSA_KEY_TYPE_CHACHA20)
					       ? true
					       : false;
		}
		break;
	case PSA_ALG_CBC_NO_PADDING:
		IF_ENABLED(PSA_NEED_CRACEN_CBC_NO_PADDING_AES,
			   (is_supported = psa_get_key_type(attributes) == PSA_KEY_TYPE_AES));
		break;
	case PSA_ALG_CBC_PKCS7:
		IF_ENABLED(PSA_NEED_CRACEN_CBC_PKCS7_AES,
			   (is_supported = psa_get_key_type(attributes) == PSA_KEY_TYPE_AES));
		break;
	case PSA_ALG_CTR:
		IF_ENABLED(PSA_NEED_CRACEN_CTR_AES,
			   (is_supported = psa_get_key_type(attributes) == PSA_KEY_TYPE_AES));
		break;
	case PSA_ALG_CCM_STAR_NO_TAG:
		IF_ENABLED(PSA_NEED_CRACEN_CCM_STAR_NO_TAG_AES,
			   (is_supported = psa_get_key_type(attributes) == PSA_KEY_TYPE_AES));
		break;
	case PSA_ALG_ECB_NO_PADDING:
		IF_ENABLED(PSA_NEED_CRACEN_ECB_NO_PADDING_AES,
			   (is_supported = psa_get_key_type(attributes) == PSA_KEY_TYPE_AES));
		break;
	default:
		is_supported = false;
		break;
	}

	return is_supported;
}

/** AES ciphers need countermeasures; ChaCha20 does not. */
static sx_hw_reserve_flags_t cipher_hw_reserve_flags(psa_algorithm_t alg)
{
	return (alg == PSA_ALG_STREAM_CIPHER) ? SX_HW_RESERVE_DEFAULT : SX_HW_RESERVE_CM_ENABLED;
}

static psa_status_t setup(enum cipher_operation dir, cracen_cipher_operation_t *operation,
			  const psa_key_attributes_t *attributes, const uint8_t *key_buffer,
			  size_t key_buffer_size, psa_algorithm_t alg)
{
	if (!is_alg_supported(alg, attributes)) {
		return PSA_ERROR_NOT_SUPPORTED;
	}

	/*
	 * Copy the key into the operation struct as it is not guaranteed
	 * to be valid longer than the function call.
	 */

	if (key_buffer_size > sizeof(operation->key_buffer)) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	memcpy(operation->key_buffer, key_buffer, key_buffer_size);

	psa_status_t status = cracen_load_keyref(attributes, operation->key_buffer, key_buffer_size,
						 &operation->keyref);
	if (status != PSA_SUCCESS) {
		return status;
	}

	operation->alg = alg;
	operation->dir = dir;
	operation->blk_size =
		(alg == PSA_ALG_STREAM_CIPHER) ? SX_BLKCIPHER_MAX_BLK_SZ : SX_BLKCIPHER_AES_BLK_SZ;

	return PSA_SUCCESS;
}

static psa_status_t cipher_crypt(cracen_cipher_operation_t *operation,
			  const uint8_t *input, size_t input_length,
			  uint8_t *output, size_t output_size, size_t *output_length)
{
	size_t update_output_length = 0;
	size_t finish_output_length = 0;

	if (IS_ENABLED(PSA_NEED_CRACEN_CBC_NO_PADDING_AES) &&
	    operation->alg == PSA_ALG_CBC_NO_PADDING &&
	    (input_length % SX_BLKCIPHER_AES_BLK_SZ) != 0) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	psa_status_t status = cracen_cipher_update(operation, input, input_length, output,
						   output_size, &update_output_length);
	if (status != PSA_SUCCESS) {
		return status;
	}

	status = cracen_cipher_finish(operation, output + update_output_length,
				      output_size - update_output_length, &finish_output_length);
	if (status != PSA_SUCCESS) {
		return status;
	}

	*output_length = update_output_length + finish_output_length;

	return status;
}

/* The AES ECB does not support multipart operations in Cracen. This means that keeping
 * the state between calls is not supported. This function is using the single part
 * APIs of Cracen to perform the AES ECB operations.
 */
static psa_status_t crypt_ecb(struct sxblkcipher *blkciph, const struct sxkeyref *key,
			      const uint8_t *input, size_t input_length, uint8_t *output,
			      size_t output_size, size_t *output_length, enum cipher_operation dir)
{
	int sx_status;
	psa_status_t status = PSA_ERROR_CORRUPTION_DETECTED;

	/* Acquire HW before calling the SX layer create functions */
	sx_status = sx_hw_reserve(&blkciph->dma, SX_HW_RESERVE_CM_ENABLED);
	if (sx_status != SX_OK) {
		return silex_statuscodes_to_psa(sx_status);
	}

	if (dir == CRACEN_ENCRYPT) {
		status = cracen_aes_ecb_encrypt(blkciph, key, input, input_length,
						output, output_size, output_length);
	} else {
		status = cracen_aes_ecb_decrypt(blkciph, key, input, input_length,
						output, output_size, output_length);
	}

	sx_hw_release(&blkciph->dma);
	return status;
}

psa_status_t cracen_cipher_encrypt(const psa_key_attributes_t *attributes,
				   const uint8_t *key_buffer, size_t key_buffer_size,
				   psa_algorithm_t alg, const uint8_t *iv, size_t iv_length,
				   const uint8_t *input, size_t input_length, uint8_t *output,
				   size_t output_size, size_t *output_length)
{
	__ASSERT_NO_MSG(iv != NULL);
	__ASSERT_NO_MSG(input != NULL || input_length == 0);
	__ASSERT_NO_MSG(output != NULL);
	__ASSERT_NO_MSG(output_length != NULL);

	psa_status_t status;
	cracen_cipher_operation_t operation = {0};
	*output_length = 0;

	if (!is_alg_supported(alg, attributes)) {
		return PSA_ERROR_NOT_SUPPORTED;
	}

	if (IS_ENABLED(PSA_NEED_CRACEN_ECB_NO_PADDING_AES) && alg == PSA_ALG_ECB_NO_PADDING &&
	    input_length == 0) {
		return PSA_SUCCESS;
	}

#if defined(PSA_NEED_CRACEN_CTR_SIZE_WORKAROUNDS) && defined(PSA_NEED_CRACEN_CTR_AES)
	/* Route AES_CTR to software implementation due to 16-bit counter limitation */
	if (alg == PSA_ALG_CTR) {
		if (output_size < input_length) {
			return PSA_ERROR_BUFFER_TOO_SMALL;
		}
		/* Handle inplace encryption by moving plaintext to the right by iv_length
		 * bytes. This is done because in inplace encryption the input and output
		 * should point to the same data so that the output can overwrite its own
		 * input. If they are not in sync the output will overwrite the input of
		 * another operation which is of course wrong.
		 *
		 */
		if (output == input + iv_length) {
			memmove(output, input, input_length);
			input = output;
		}
		return cracen_sw_aes_ctr_crypt(attributes, key_buffer, key_buffer_size, alg, iv,
					       iv_length, input, input_length, output, output_size,
					       output_length);
	}
#endif

	/* If ECB is not enabled in the configuration the encrypt setup will return an not supported
	 * error and thus we don't need to write an else here.
	 */
	if (IS_ENABLED(PSA_NEED_CRACEN_ECB_NO_PADDING_AES) && alg == PSA_ALG_ECB_NO_PADDING) {

		status = cracen_load_keyref(attributes, key_buffer, key_buffer_size,
					    &operation.keyref);
		if (status != PSA_SUCCESS) {
			return status;
		}

		return crypt_ecb(&operation.cipher, &operation.keyref, input, input_length, output,
				 output_size, output_length, CRACEN_ENCRYPT);
	}
	if (IS_ENABLED(PSA_NEED_CRACEN_CBC_PKCS7_AES) && alg == PSA_ALG_CBC_PKCS7) {
		status = cracen_load_keyref(attributes, key_buffer, key_buffer_size,
					    &operation.keyref);
		if (status != PSA_SUCCESS) {
			return status;
		}
		return cracen_aes_cbc_encrypt(&operation.keyref, input, input_length,
					      output, output_size,
					      output_length, iv);
	}

	status = setup(CRACEN_ENCRYPT, &operation, attributes, key_buffer, key_buffer_size, alg);
	if (status != PSA_SUCCESS) {
		goto exit;
	}

	status = cracen_cipher_set_iv(&operation, iv, iv_length);
	if (status != PSA_SUCCESS) {
		goto exit;
	}

	status = cipher_crypt(&operation, input, input_length, output, output_size, output_length);

exit:
	safe_memzero(&operation, sizeof(operation));
	return status;
}

psa_status_t cracen_cipher_decrypt(const psa_key_attributes_t *attributes,
				   const uint8_t *key_buffer, size_t key_buffer_size,
				   psa_algorithm_t alg, const uint8_t *input, size_t input_length,
				   uint8_t *output, size_t output_size, size_t *output_length)
{
	__ASSERT_NO_MSG(input != NULL || input_length == 0);
	__ASSERT_NO_MSG(output != NULL);
	__ASSERT_NO_MSG(output_length != NULL);

	cracen_cipher_operation_t operation = {0};
	psa_status_t status;
	/* 16 for the AES block modes, 13 for CCM*, 12 for ChaCha20, 0 for ECB. */
	const size_t iv_size = PSA_CIPHER_IV_LENGTH(psa_get_key_type(attributes), alg);
	*output_length = 0;

	if (!is_alg_supported(alg, attributes)) {
		return PSA_ERROR_NOT_SUPPORTED;
	}

	if (input_length < iv_size) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}

#if defined(PSA_NEED_CRACEN_CTR_SIZE_WORKAROUNDS) && defined(PSA_NEED_CRACEN_CTR_AES)
	/* Route AES_CTR to software implementation due to 16-bit counter limitation */
	if (alg == PSA_ALG_CTR) {
		return cracen_sw_aes_ctr_crypt(attributes, key_buffer, key_buffer_size, alg, input,
					       iv_size, input + iv_size, input_length - iv_size,
					       output, output_size, output_length);
	}
#endif

	if (input_length == 0) {
		return PSA_SUCCESS;
	}

	/* If ECB is not enabled in the configuration the decrypt setup will return an not supported
	 * error and thus we don't need to write an else here.
	 */
	if (IS_ENABLED(PSA_NEED_CRACEN_ECB_NO_PADDING_AES) && alg == PSA_ALG_ECB_NO_PADDING) {
		status = cracen_load_keyref(attributes, key_buffer, key_buffer_size,
					    &operation.keyref);
		if (status != PSA_SUCCESS) {
			return status;
		}
		return crypt_ecb(&operation.cipher, &operation.keyref, input, input_length, output,
				 output_size, output_length, CRACEN_DECRYPT);
	}
	if (IS_ENABLED(PSA_NEED_CRACEN_CBC_PKCS7_AES) && alg == PSA_ALG_CBC_PKCS7) {
		status = cracen_load_keyref(attributes, key_buffer, key_buffer_size,
					    &operation.keyref);
		if (status != PSA_SUCCESS) {
			return status;
		}
		return cracen_aes_cbc_decrypt(&operation.keyref, input + iv_size,
					      input_length - iv_size, output, output_size,
					      output_length, input);
	}

	status = setup(CRACEN_DECRYPT, &operation, attributes, key_buffer, key_buffer_size, alg);
	if (status != PSA_SUCCESS) {
		goto exit;
	}

	status = cracen_cipher_set_iv(&operation, input, iv_size);
	if (status != PSA_SUCCESS) {
		goto exit;
	}

	status = cipher_crypt(&operation, input + iv_size, input_length - iv_size, output,
			      output_size, output_length);

exit:
	safe_memzero(&operation, sizeof(operation));
	return status;
}

static int create_aescbc(cracen_cipher_operation_t *operation)
{
	return operation->dir == CRACEN_DECRYPT
		       ? sx_blkcipher_create_aescbc_dec(&operation->cipher, &operation->keyref,
							operation->iv)
		       : sx_blkcipher_create_aescbc_enc(&operation->cipher, &operation->keyref,
							operation->iv);
}

static int create_aesctr(cracen_cipher_operation_t *operation)
{
	return operation->dir == CRACEN_DECRYPT
		       ? sx_blkcipher_create_aesctr_dec(&operation->cipher, &operation->keyref,
							operation->iv)
		       : sx_blkcipher_create_aesctr_enc(&operation->cipher, &operation->keyref,
							operation->iv);
}

static psa_status_t initialize_cipher(cracen_cipher_operation_t *operation)
{
	int sx_status = SX_ERR_UNINITIALIZED_OBJ;

	/* Acquire HW before calling the SX layer create functions */
	sx_status = sx_hw_reserve(&operation->cipher.dma, cipher_hw_reserve_flags(operation->alg));
	if (sx_status != SX_OK) {
		return silex_statuscodes_to_psa(sx_status);
	}

	switch (operation->alg) {
	case PSA_ALG_CBC_NO_PADDING:
		if (IS_ENABLED(PSA_NEED_CRACEN_CBC_NO_PADDING_AES)) {
			sx_status = create_aescbc(operation);
		}
		break;
	case PSA_ALG_CBC_PKCS7:
		if (IS_ENABLED(PSA_NEED_CRACEN_CBC_PKCS7_AES)) {
			sx_status = create_aescbc(operation);
		}
		break;
	case PSA_ALG_CTR:
		if (IS_ENABLED(PSA_NEED_CRACEN_CTR_AES)) {
			sx_status = create_aesctr(operation);
		}
		break;
	case PSA_ALG_CCM_STAR_NO_TAG:
		if (IS_ENABLED(PSA_NEED_CRACEN_CCM_STAR_NO_TAG_AES)) {
			sx_status = create_aesctr(operation);
		}
		break;
	case PSA_ALG_STREAM_CIPHER:
		if (IS_ENABLED(PSA_NEED_CRACEN_STREAM_CIPHER_CHACHA20)) {
			sx_status = operation->dir == CRACEN_DECRYPT
					    ? sx_blkcipher_create_chacha20_dec(
						      &operation->cipher, &operation->keyref,
						      &operation->iv[0],
						      &operation->iv[CHACHA20_NONCE_OFFSET])
					    : sx_blkcipher_create_chacha20_enc(
						      &operation->cipher, &operation->keyref,
						      &operation->iv[0],
						      &operation->iv[CHACHA20_NONCE_OFFSET]);
		}
		break;
	default:
		sx_status = SX_ERR_INCOMPATIBLE_HW;
	}

	if (sx_status != SX_OK) {
		sx_hw_release(&operation->cipher.dma);
		return silex_statuscodes_to_psa(sx_status);
	}
	operation->initialized = true;

	return PSA_SUCCESS;
}

psa_status_t cracen_cipher_encrypt_setup(cracen_cipher_operation_t *operation,
					 const psa_key_attributes_t *attributes,
					 const uint8_t *key_buffer, size_t key_buffer_size,
					 psa_algorithm_t alg)
{
#if defined(PSA_NEED_CRACEN_CTR_SIZE_WORKAROUNDS) && defined(PSA_NEED_CRACEN_CTR_AES)
	/* Route AES_CTR to software implementation due to 16-bit counter limitation */
	if (alg == PSA_ALG_CTR) {
		if (!is_alg_supported(alg, attributes)) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		return cracen_sw_aes_ctr_setup(operation, attributes, key_buffer, key_buffer_size,
					       alg);
	}
#endif

	return setup(CRACEN_ENCRYPT, operation, attributes, key_buffer, key_buffer_size, alg);
}

psa_status_t cracen_cipher_decrypt_setup(cracen_cipher_operation_t *operation,
					 const psa_key_attributes_t *attributes,
					 const uint8_t *key_buffer, size_t key_buffer_size,
					 psa_algorithm_t alg)
{

#if defined(PSA_NEED_CRACEN_CTR_SIZE_WORKAROUNDS) && defined(PSA_NEED_CRACEN_CTR_AES)
	/* Route AES_CTR to software implementation due to 16-bit counter limitation */
	if (alg == PSA_ALG_CTR) {
		if (!is_alg_supported(alg, attributes)) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		return cracen_sw_aes_ctr_setup(operation, attributes, key_buffer, key_buffer_size,
					       alg);
	}
#endif

	return setup(CRACEN_DECRYPT, operation, attributes, key_buffer, key_buffer_size, alg);
}

psa_status_t cracen_cipher_set_iv(cracen_cipher_operation_t *operation, const uint8_t *iv,
				  size_t iv_length)
{
	__ASSERT_NO_MSG(iv != NULL);

#if defined(PSA_NEED_CRACEN_CTR_SIZE_WORKAROUNDS) && defined(PSA_NEED_CRACEN_CTR_AES)
	/* Route AES_CTR to software implementation due to 16-bit counter limitation */
	if (operation->alg == PSA_ALG_CTR) {
		return cracen_sw_aes_ctr_set_iv(operation, iv, iv_length);
	}
#endif

	/* ChaCha20 takes a 12-octet nonce and a zero block counter. The operation is
	 * zero-initialized, so placing the nonce at its offset leaves the counter alone.
	 */
	if (IS_ENABLED(PSA_NEED_CRACEN_STREAM_CIPHER_CHACHA20) &&
	    operation->alg == PSA_ALG_STREAM_CIPHER) {
		if (iv_length == CHACHA20_NONCE_LENGTH) {
			memcpy(&operation->iv[CHACHA20_NONCE_OFFSET], iv, iv_length);
			return PSA_SUCCESS;
		} else {
			return (iv_length == 8 || iv_length == 16)
				       ? PSA_ERROR_NOT_SUPPORTED
				       : PSA_ERROR_INVALID_ARGUMENT;
		}
	}

	/* Seed the AES-CTR primitive with A_1; it derives A_2, A_3, ... itself. */
	if (IS_ENABLED(PSA_NEED_CRACEN_CCM_STAR_NO_TAG_AES) &&
	    operation->alg == PSA_ALG_CCM_STAR_NO_TAG) {
		if (iv_length != CCM_STAR_NONCE_LENGTH) {
			return PSA_ERROR_INVALID_ARGUMENT;
		}

		cracen_ccm_star_build_a1(operation->iv, iv);

		return PSA_SUCCESS;
	}

	if (iv_length != SX_BLKCIPHER_IV_SZ) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	memcpy(operation->iv, iv, iv_length);
	return PSA_SUCCESS;
}

/* Stream modes keep unused keystream bytes instead of buffering input. */
static size_t consume_keystream(cracen_cipher_operation_t *operation, const uint8_t *input,
			       size_t input_length, uint8_t *output)
{
	size_t offset = operation->blk_size - operation->unprocessed_input_bytes;
	size_t length = MIN(input_length, operation->unprocessed_input_bytes);

	for (size_t i = 0; i < length; i++) {
		output[i] = input[i] ^ operation->unprocessed_input[offset + i];
	}
	operation->unprocessed_input_bytes -= length;

	return length;
}

psa_status_t cracen_cipher_update(cracen_cipher_operation_t *operation, const uint8_t *input,
				  size_t input_length, uint8_t *output, size_t output_size,
				  size_t *output_length)
{
	__ASSERT_NO_MSG(input != NULL || input_length == 0);
	__ASSERT_NO_MSG(output_length != NULL);

#if defined(PSA_NEED_CRACEN_CTR_SIZE_WORKAROUNDS) && defined(PSA_NEED_CRACEN_CTR_AES)
	/* Route AES_CTR to software implementation due to 16-bit counter limitation */
	if (operation->alg == PSA_ALG_CTR) {
		return cracen_sw_aes_ctr_update(operation, input, input_length, output, output_size,
						output_length);
	}
#endif

	int sx_status = SX_ERR_UNINITIALIZED_OBJ;
	psa_status_t psa_status = PSA_ERROR_CORRUPTION_DETECTED;
	bool is_stream = PSA_ALG_IS_STREAM_CIPHER(operation->alg);
	size_t buffered_input = is_stream ? 0 : operation->unprocessed_input_bytes;
	size_t required_output = input_length + buffered_input;
	*output_length = 0;

	if (input_length == 0) {
		return PSA_SUCCESS;
	}

	/* Block modes output whole blocks only, and CBC-PKCS7 decrypt keeps the last one */
	if (!is_stream) {
		bool keeps_last_block = IS_ENABLED(PSA_NEED_CRACEN_CBC_PKCS7_AES) &&
					operation->alg == PSA_ALG_CBC_PKCS7 &&
					operation->dir == CRACEN_DECRYPT &&
					(required_output % operation->blk_size) == 0;

		required_output -= required_output % operation->blk_size;
		if (keeps_last_block) {
			required_output -= operation->blk_size;
		}
	}

	if ((output == NULL && required_output != 0) || output_size < required_output) {
		return PSA_ERROR_BUFFER_TOO_SMALL;
	}

	/* The one-shot entry points funnel through here too, so this covers both. */
	psa_status = cracen_ccm_star_add_length(operation, input_length);
	if (psa_status != PSA_SUCCESS) {
		return psa_status;
	}

	if (is_stream && operation->unprocessed_input_bytes > 0) {
		size_t consumed = consume_keystream(operation, input, input_length, output);

		*output_length = consumed;
		input += consumed;
		input_length -= consumed;
		output += consumed;
		if (input_length == 0) {
			return PSA_SUCCESS;
		}
	}

	if (operation->unprocessed_input_bytes > 0) {
		size_t fill_block_bytes = operation->blk_size - operation->unprocessed_input_bytes;

		if (input_length < fill_block_bytes) {
			memcpy(operation->unprocessed_input + operation->unprocessed_input_bytes,
			       input, input_length);
			operation->unprocessed_input_bytes += input_length;
			return PSA_SUCCESS;
		}

		memcpy(operation->unprocessed_input + operation->unprocessed_input_bytes, input,
		       fill_block_bytes);
		operation->unprocessed_input_bytes += fill_block_bytes;

		/* Adjust input pointers */
		input += fill_block_bytes;
		input_length -= fill_block_bytes;
	}

	/* Clamp processed data to multiple of block size */
	size_t block_bytes = input_length & ~((uint32_t)operation->blk_size - 1);
	size_t stream_tail = is_stream ? input_length - block_bytes : 0;

	if (IS_ENABLED(PSA_NEED_CRACEN_CBC_PKCS7_AES) &&
	    operation->alg == PSA_ALG_CBC_PKCS7 &&
	    operation->dir == CRACEN_DECRYPT) {
		/* The last block contains padding. The block containing padding
		 * must be handled in finish operation. If input data is block
		 * aligned we must postpone processing of the last block. If the input
		 * only filled the buffered block, that block is the last one.
		 */
		if (input_length == 0) {
			return PSA_SUCCESS;
		}
		if (block_bytes == input_length) {
			block_bytes -= (uint32_t)operation->blk_size;
		}
	}

	if (block_bytes || operation->unprocessed_input_bytes || stream_tail) {
		size_t total_output =
			block_bytes + operation->unprocessed_input_bytes + stream_tail;

		/* sxsymcrypt doesn't support context saving for ECB, as each encrypted block is
		 * independent from the previous one we just encrypt the so far available full
		 * blocks.
		 */
		if (IS_ENABLED(PSA_NEED_CRACEN_ECB_NO_PADDING_AES) &&
		    operation->alg == PSA_ALG_ECB_NO_PADDING) {
			size_t ecb_length;

			if (operation->unprocessed_input_bytes) {
				__ASSERT_NO_MSG(operation->unprocessed_input_bytes ==
						operation->blk_size);
				psa_status = crypt_ecb(
					&operation->cipher, &operation->keyref,
					operation->unprocessed_input,
					operation->unprocessed_input_bytes, output,
					output_size, &ecb_length, operation->dir);
				if (psa_status != PSA_SUCCESS) {
					return psa_status;
				}
				output += (uint32_t)operation->unprocessed_input_bytes;
				output_size -= operation->unprocessed_input_bytes;
				operation->unprocessed_input_bytes = 0;
			}

			if (block_bytes) {
				psa_status =
					crypt_ecb(&operation->cipher, &operation->keyref,
							input, block_bytes, output, output_size,
							&ecb_length, operation->dir);
				if (psa_status != PSA_SUCCESS) {
					return psa_status;
				}
			}

		} else {
			if (operation->initialized) {
				/* Acquire HW before resuming state */
				sx_status = sx_hw_reserve(&operation->cipher.dma,
							  cipher_hw_reserve_flags(operation->alg));
				if (sx_status != SX_OK) {
					return silex_statuscodes_to_psa(sx_status);
				}
				sx_status = sx_blkcipher_resume_state(&operation->cipher);
				if (sx_status != SX_OK) {
					sx_hw_release(&operation->cipher.dma);
					return silex_statuscodes_to_psa(sx_status);
				}
			} else {
				psa_status = initialize_cipher(operation);

				if (psa_status != PSA_SUCCESS) {
					return psa_status;
				}
			}

			if (operation->unprocessed_input_bytes) {
				__ASSERT_NO_MSG(operation->unprocessed_input_bytes ==
						operation->blk_size);
				sx_status = sx_blkcipher_crypt(
					&operation->cipher, operation->unprocessed_input,
					operation->unprocessed_input_bytes, output);
				if (sx_status != SX_OK) {
					sx_hw_release(&operation->cipher.dma);
					return silex_statuscodes_to_psa(sx_status);
				}

				operation->unprocessed_input_bytes = 0;
				/* Adjust output pointer. */
				output += (uint32_t)operation->blk_size;
			}

			if (block_bytes) {
				sx_status = sx_blkcipher_crypt(&operation->cipher, input,
							       block_bytes, output);
				if (sx_status != SX_OK) {
					sx_hw_release(&operation->cipher.dma);
					return silex_statuscodes_to_psa(sx_status);
				}
			}

			if (stream_tail) {
				/* Saving state requires whole blocks. Encrypt a zero block for
				 * the tail's keystream and retain the unused bytes.
				 */
				memset(operation->unprocessed_input, 0, operation->blk_size);
				sx_status = sx_blkcipher_crypt(
					&operation->cipher, operation->unprocessed_input,
					operation->blk_size, operation->unprocessed_input);
				if (sx_status != SX_OK) {
					sx_hw_release(&operation->cipher.dma);
					return silex_statuscodes_to_psa(sx_status);
				}
			}

			sx_status = sx_blkcipher_save_state(&operation->cipher);
			if (sx_status != SX_OK) {
				sx_hw_release(&operation->cipher.dma);
				return silex_statuscodes_to_psa(sx_status);
			}

			sx_status = sx_blkcipher_wait(&operation->cipher);
			sx_hw_release(&operation->cipher.dma);
			if (sx_status != SX_OK) {
				return silex_statuscodes_to_psa(sx_status);
			}

			if (stream_tail) {
				operation->unprocessed_input_bytes = operation->blk_size;
				consume_keystream(operation, input + block_bytes, stream_tail,
						 output + block_bytes);
			}
		}

		*output_length += total_output;
	}

	/* Store unprocessed bytes until next update or finalization of crypto
	 * operation.
	 */
	if (!is_stream && block_bytes < input_length) {
		__ASSERT_NO_MSG(operation->unprocessed_input_bytes == 0);
		memcpy(operation->unprocessed_input, input + block_bytes,
		       input_length - block_bytes);
		operation->unprocessed_input_bytes = input_length - block_bytes;
	}

	(void)psa_status;
	return PSA_SUCCESS;
}

psa_status_t cracen_cipher_finish(cracen_cipher_operation_t *operation, uint8_t *output,
				  size_t output_size, size_t *output_length)
{
	__ASSERT_NO_MSG(output_length != NULL);

#if defined(PSA_NEED_CRACEN_CTR_SIZE_WORKAROUNDS) && defined(PSA_NEED_CRACEN_CTR_AES)
	/* Route AES_CTR to software implementation due to 16-bit counter limitation */
	if (operation->alg == PSA_ALG_CTR) {
		return cracen_sw_aes_ctr_finish(operation, output_length);
	}
#endif

	int sx_status;

	*output_length = 0;

	if (PSA_ALG_IS_STREAM_CIPHER(operation->alg)) {
		/* All message bytes were returned by update(); discard unused keystream. */
		safe_memzero(operation->unprocessed_input, sizeof(operation->unprocessed_input));
		operation->unprocessed_input_bytes = 0;
		return PSA_SUCCESS;
	}

	if (operation->unprocessed_input_bytes == 0 && operation->alg != PSA_ALG_CBC_PKCS7) {
		return PSA_SUCCESS;
	}

	__ASSERT_NO_MSG(output != NULL);

	sx_status = SX_ERR_UNINITIALIZED_OBJ;

	/* sxsymcrypt doesn't support context saving for ECB, as each encrypted block is
	 * independent from the previous one we just encrypt the so far available full
	 * blocks.
	 */
	if (IS_ENABLED(PSA_NEED_CRACEN_ECB_NO_PADDING_AES)) {
		if (operation->alg == PSA_ALG_ECB_NO_PADDING) {
			return crypt_ecb(&operation->cipher, &operation->keyref,
					 operation->unprocessed_input,
					 operation->unprocessed_input_bytes, output, output_size,
					 output_length, operation->dir);
		}
	}

	if (operation->initialized) {
		/* Acquire HW before resuming state */
		sx_status = sx_hw_reserve(&operation->cipher.dma, SX_HW_RESERVE_CM_ENABLED);
		if (sx_status != SX_OK) {
			return silex_statuscodes_to_psa(sx_status);
		}
		sx_status = sx_blkcipher_resume_state(&operation->cipher);
		if (sx_status != SX_OK) {
			goto exit;
		}
	} else {
		psa_status_t result = initialize_cipher(operation);

		if (result != PSA_SUCCESS) {
			return result;
		}
	}

	if (IS_ENABLED(PSA_NEED_CRACEN_CBC_PKCS7_AES) &&
	    operation->alg == PSA_ALG_CBC_PKCS7) {
		if (operation->dir == CRACEN_ENCRYPT) {
			uint8_t padding = (uint32_t)operation->blk_size -
						  operation->unprocessed_input_bytes;

			/* The value to pad which equals the number of
			 * padded bytes as described in PKCS7 (rfc2315).
			 */
			memset(&operation->unprocessed_input
					[operation->unprocessed_input_bytes],
				padding, padding);
			operation->unprocessed_input_bytes = SX_BLKCIPHER_AES_BLK_SZ;
		} else {
			__ASSERT_NO_MSG(operation->blk_size == SX_BLKCIPHER_AES_BLK_SZ);

			if (operation->unprocessed_input_bytes != SX_BLKCIPHER_AES_BLK_SZ) {
				sx_hw_release(&operation->cipher.dma);
				return PSA_ERROR_INVALID_ARGUMENT;
			}

			uint8_t out_with_padding[SX_BLKCIPHER_AES_BLK_SZ];

			sx_status = sx_blkcipher_crypt(
				&operation->cipher, operation->unprocessed_input,
				operation->unprocessed_input_bytes, out_with_padding);
			if (sx_status != SX_OK) {
				goto exit;
			}

			sx_status = sx_blkcipher_run(&operation->cipher);
			if (sx_status != SX_OK) {
				goto exit;
			}

			sx_status = sx_blkcipher_wait(&operation->cipher);
			sx_hw_release(&operation->cipher.dma);
			if (sx_status != SX_OK) {
				safe_memzero(out_with_padding, sizeof(out_with_padding));
				return silex_statuscodes_to_psa(sx_status);
			}

			psa_status_t status = PSA_ERROR_CORRUPTION_DETECTED;
			size_t padding = out_with_padding[SX_BLKCIPHER_AES_BLK_SZ - 1];
			size_t padding_index = SX_BLKCIPHER_AES_BLK_SZ - padding;
			size_t failure = 0;

			/* Verify the padding range and all padding bytes. */
			failure |= (padding > SX_BLKCIPHER_AES_BLK_SZ);
			failure |= (padding == 0);
			for (size_t i = 0; i < SX_BLKCIPHER_AES_BLK_SZ; i++) {
				failure |= (out_with_padding[i] ^ padding) * (i >= padding_index);
			}

			if (failure != 0) {
				status = PSA_ERROR_INVALID_PADDING;
			} else if (padding_index > output_size) {
				status = PSA_ERROR_BUFFER_TOO_SMALL;
			} else {
				/* Copy plaintext without padding. */
				memcpy(output, out_with_padding, padding_index);
				*output_length = padding_index;
				status = PSA_SUCCESS;
			}

			safe_memzero(out_with_padding, sizeof(out_with_padding));
			return status;
		}
	}

	*output_length = operation->unprocessed_input_bytes;
	if (*output_length > output_size) {
		sx_hw_release(&operation->cipher.dma);
		*output_length = 0;
		return PSA_ERROR_BUFFER_TOO_SMALL;
	}

	if (IS_ENABLED(PSA_NEED_CRACEN_CBC_NO_PADDING_AES) &&
	    operation->alg == PSA_ALG_CBC_NO_PADDING &&
	    (operation->unprocessed_input_bytes % SX_BLKCIPHER_AES_BLK_SZ) != 0) {
		sx_hw_release(&operation->cipher.dma);
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	sx_status = sx_blkcipher_crypt(&operation->cipher, operation->unprocessed_input,
				       operation->unprocessed_input_bytes, output);
	if (sx_status != SX_OK) {
		goto exit;
	}

	sx_status = sx_blkcipher_run(&operation->cipher);
	if (sx_status != SX_OK) {
		goto exit;
	}

	sx_status = sx_blkcipher_wait(&operation->cipher);

exit:
	sx_hw_release(&operation->cipher.dma);
	return silex_statuscodes_to_psa(sx_status);
}

psa_status_t cracen_cipher_abort(cracen_cipher_operation_t *operation)
{
#if defined(PSA_NEED_CRACEN_CTR_SIZE_WORKAROUNDS) && defined(PSA_NEED_CRACEN_CTR_AES)
	/* Route AES_CTR to software implementation due to 16-bit counter limitation */
	if (operation->alg == PSA_ALG_CTR) {
		/* Software AES CTR implementation doesn't allocate hardware resources to free */
		safe_memzero(operation, sizeof(cracen_cipher_operation_t));
		return PSA_SUCCESS;
	}
#endif

	int sx_status;

	sx_status = sx_blkcipher_free(&operation->cipher);
	if (sx_status != SX_OK) {
		return silex_statuscodes_to_psa(sx_status);
	}

	safe_memzero(operation, sizeof(cracen_cipher_operation_t));
	return PSA_SUCCESS;
}
