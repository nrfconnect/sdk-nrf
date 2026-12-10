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
#include <sxsymcrypt/internal.h>
#include <sxsymcrypt/keyref.h>
#include <cracen/statuscodes.h>
#include <zephyr/sys/util.h>
#include <zephyr/sys/__assert.h>

#include <cracen_psa_primitives.h>
#include <cracen/common.h>
#include <cracen_sw_common.h>
#include <cracen_sw_aead.h>
#include <cracen_sw_aes_ccm.h>

#define CCM_NONCE_MIN_LEN		7u
#define CCM_NONCE_MAX_LEN		13u
/* Adata indicator bit in B0 flags byte (bit 6) */
#define CCM_B0_ADATA_BIT		0x40u
/* M' is encoded as (tag_length - 2)/2 and placed at bits [3:5] */
#define CCM_M_PRIME_SHIFT		3u
/* Compute Q (length field size) from nonce length: Q = 15 - nonce_len */
#define CCM_Q_LEN_FROM_NONCE(nonce_len) (SX_BLKCIPHER_AES_BLK_SZ - 1 - (nonce_len))
/* AAD length encoding boundaries and markers per RFC3610 */
#define CCM_AAD_SHORT_MAX		0xFF00u
#define CCM_AAD_MARKER0			0xFFu
#define CCM_AAD_MARKER1			0xFEu
/* Longest AAD length encoding: the two markers and a 32-bit length */
#define CCM_AAD_LEN_ENC_MAX_SZ		6u

static bool is_nonce_length_valid(size_t nonce_length)
{
	return nonce_length >= CCM_NONCE_MIN_LEN && nonce_length <= CCM_NONCE_MAX_LEN;
}

/* Format CCM B0 block: Flags | Nonce | Message_Length (RFC 3610) */
static void format_ccm_b0(uint8_t *b0, size_t nonce_length, const uint8_t *nonce,
			  size_t plaintext_length, size_t ad_length, size_t tag_length)
{
	size_t length_field_size = CCM_Q_LEN_FROM_NONCE(nonce_length);
	uint8_t flags = 0;

	/* Flags: [Reserved | Adata | M' | L-1] */
	if (ad_length > 0) {
		flags |= CCM_B0_ADATA_BIT;
	}
	flags |= ((tag_length - 2) / 2) << CCM_M_PRIME_SHIFT;
	flags |= length_field_size - 1;

	memset(b0, 0, SX_BLKCIPHER_AES_BLK_SZ);
	b0[0] = flags;
	memcpy(&b0[1], nonce, nonce_length);
	cracen_sw_encode_value_be(b0, SX_BLKCIPHER_AES_BLK_SZ, plaintext_length, length_field_size);
}

/* Format CCM counter block: Flags | Nonce | Counter (RFC 3610) */
static void format_ccm_ctr_block(uint8_t *ctr, size_t nonce_length, const uint8_t *nonce,
				 uint32_t counter)
{
	size_t length_field_size = CCM_Q_LEN_FROM_NONCE(nonce_length);

	memset(ctr, 0, SX_BLKCIPHER_AES_BLK_SZ);
	ctr[0] = length_field_size - 1;
	memcpy(&ctr[1], nonce, nonce_length);
	cracen_sw_encode_value_be(ctr, SX_BLKCIPHER_AES_BLK_SZ, counter, length_field_size);
}

/* Encode AAD length per RFC 3610: 0 bytes (none), 2 bytes (<65280), or 6 bytes (>=65280) */
static size_t encode_ccm_ad_length(uint8_t *output, size_t ad_length)
{
	if (ad_length == 0) {
		return 0;
	}

	if (ad_length < CCM_AAD_SHORT_MAX) {
		cracen_sw_encode_value_be(output, 2, ad_length, 2);
		return 2;
	}

	output[0] = CCM_AAD_MARKER0;
	output[1] = CCM_AAD_MARKER1;
	cracen_sw_encode_value_be(output + 2, 4, ad_length, 4);
	return 6;
}

static psa_status_t setup(cracen_aead_operation_t *operation, enum cipher_operation dir,
			  const psa_key_attributes_t *attributes, const uint8_t *key_buffer,
			  size_t key_buffer_size, psa_algorithm_t alg)
{
	psa_status_t status;
	size_t tag_size;

	memset(&operation->sw_ccm_ctx, 0, sizeof(operation->sw_ccm_ctx));

	/* Validate tag size: CCM requires even tag sizes from 4 to 16 bytes (RFC 3610) */
	tag_size = PSA_AEAD_TAG_LENGTH(PSA_KEY_TYPE_AES, PSA_BYTES_TO_BITS(key_buffer_size), alg);
	if ((tag_size & 1) || (tag_size < 4) || (tag_size > 16)) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	/* Same checks the HW path applies in cracen_psa_aead.c setup(): CCM is AES only, and the
	 * key must fit operation->key_buffer. Both must precede the copy.
	 */
	if (psa_get_key_type(attributes) != PSA_KEY_TYPE_AES) {
		return PSA_ERROR_NOT_SUPPORTED;
	}

	if (key_buffer_size > sizeof(operation->key_buffer)) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	memcpy(operation->key_buffer, key_buffer, key_buffer_size);
	status = cracen_load_keyref(attributes, operation->key_buffer, key_buffer_size,
				    &operation->keyref);
	if (status != PSA_SUCCESS) {
		return status;
	}
	operation->alg = PSA_ALG_AEAD_WITH_DEFAULT_LENGTH_TAG(alg);
	operation->dir = dir;
	operation->tag_size = tag_size;
	return PSA_SUCCESS;
}

psa_status_t cracen_sw_aes_ccm_encrypt_setup(cracen_aead_operation_t *operation,
					     const psa_key_attributes_t *attributes,
					     const uint8_t *key_buffer, size_t key_buffer_size,
					     psa_algorithm_t alg)
{
	return setup(operation, CRACEN_ENCRYPT, attributes, key_buffer, key_buffer_size, alg);
}

psa_status_t cracen_sw_aes_ccm_decrypt_setup(cracen_aead_operation_t *operation,
					     const psa_key_attributes_t *attributes,
					     const uint8_t *key_buffer, size_t key_buffer_size,
					     psa_algorithm_t alg)
{
	return setup(operation, CRACEN_DECRYPT, attributes, key_buffer, key_buffer_size, alg);
}

psa_status_t cracen_sw_aes_ccm_set_nonce(cracen_aead_operation_t *operation, const uint8_t *nonce,
					 size_t nonce_length)
{
	if (!is_nonce_length_valid(nonce_length)) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}
	memcpy(operation->nonce, nonce, nonce_length);
	operation->nonce_length = nonce_length;
	return PSA_SUCCESS;
}

psa_status_t cracen_sw_aes_ccm_set_lengths(cracen_aead_operation_t *operation, size_t ad_length,
					   size_t plaintext_length)
{
	operation->ad_length = ad_length;
	operation->plaintext_length = plaintext_length;
	return PSA_SUCCESS;
}

/* CBC-MAC over the CCM input stream of B0, the encoded AD length, the AD and the data */
static psa_status_t mac_update(cracen_aead_operation_t *operation, struct sxblkcipher *cipher,
			       const uint8_t *input, size_t length)
{
	cracen_sw_ccm_context_t *ccm_ctx = &operation->sw_ccm_ctx;

	return cracen_sw_cbc_mac_update(cipher, &operation->keyref, ccm_ctx->cbc_mac,
					ccm_ctx->partial_block, &ccm_ctx->partial_len, input,
					length, false);
}

/* Zero-pad the CBC-MAC input to a block boundary, after the AD and after the data */
static psa_status_t mac_pad(cracen_aead_operation_t *operation, struct sxblkcipher *cipher)
{
	static const uint8_t zeros[SX_BLKCIPHER_AES_BLK_SZ];
	size_t partial_len = operation->sw_ccm_ctx.partial_len;

	if (partial_len == 0) {
		return PSA_SUCCESS;
	}
	return mac_update(operation, cipher, zeros, SX_BLKCIPHER_AES_BLK_SZ - partial_len);
}

static psa_status_t initialize_cbc_mac(cracen_aead_operation_t *operation,
				       struct sxblkcipher *cipher)
{
	cracen_sw_ccm_context_t *ccm_ctx = &operation->sw_ccm_ctx;
	uint8_t b0[SX_BLKCIPHER_AES_BLK_SZ];
	uint8_t ad_length[CCM_AAD_LEN_ENC_MAX_SZ];
	size_t length_field_size;
	psa_status_t status;

	if (ccm_ctx->cbc_mac_initialized) {
		return PSA_SUCCESS;
	}
	/* The message length must fit in the length field, which also sizes the counter */
	length_field_size = CCM_Q_LEN_FROM_NONCE(operation->nonce_length);
	if (length_field_size < sizeof(operation->plaintext_length) &&
	    (operation->plaintext_length >> (length_field_size * 8)) != 0) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}
	format_ccm_b0(b0, operation->nonce_length, operation->nonce, operation->plaintext_length,
		      operation->ad_length, operation->tag_size);
	status = mac_update(operation, cipher, b0, sizeof(b0));
	if (status != PSA_SUCCESS) {
		return status;
	}
	if (operation->ad_length > 0) {
		status = mac_update(operation, cipher, ad_length,
				    encode_ccm_ad_length(ad_length, operation->ad_length));
		if (status != PSA_SUCCESS) {
			return status;
		}
	}
	ccm_ctx->cbc_mac_initialized = true;
	return PSA_SUCCESS;
}

/* Pad the AD once, before the first data or the tag */
static psa_status_t finish_ad(cracen_aead_operation_t *operation, struct sxblkcipher *cipher)
{
	if (operation->ad_finished) {
		return PSA_SUCCESS;
	}
	operation->ad_finished = true;
	return mac_pad(operation, cipher);
}

/* Complete the CBC-MAC for the tag */
static psa_status_t finalize_mac(cracen_aead_operation_t *operation, struct sxblkcipher *cipher)
{
	psa_status_t status;

	status = initialize_cbc_mac(operation, cipher);
	if (status != PSA_SUCCESS) {
		return status;
	}
	status = finish_ad(operation, cipher);
	if (status != PSA_SUCCESS) {
		return status;
	}
	return mac_pad(operation, cipher);
}

static void initialize_ctr(cracen_aead_operation_t *operation)
{
	cracen_sw_ccm_context_t *ccm_ctx = &operation->sw_ccm_ctx;

	if (ccm_ctx->ctr_initialized) {
		return;
	}
	/* A_0 encrypts the tag, the data starts at A_1 */
	format_ccm_ctr_block(ccm_ctx->ctr_block, operation->nonce_length, operation->nonce, 1);
	ccm_ctx->keystream_offset = SX_BLKCIPHER_AES_BLK_SZ;
	ccm_ctx->ctr_initialized = true;
}

/* Generate authentication tag by encrypting CBC-MAC with A0 block (counter=0) */
static psa_status_t generate_tag(cracen_aead_operation_t *operation, uint8_t *tag,
				 struct sxblkcipher *cipher)
{
	uint8_t a0_block[SX_BLKCIPHER_AES_BLK_SZ];
	uint8_t s0[SX_BLKCIPHER_AES_BLK_SZ] = {0};
	psa_status_t status;

	format_ccm_ctr_block(a0_block, operation->nonce_length, operation->nonce, 0);
	status = cracen_sw_aes_primitive(cipher, &operation->keyref, a0_block, s0);
	if (status != PSA_SUCCESS) {
		safe_memzero(s0, sizeof(s0));
		return status;
	}
	memcpy(tag, operation->sw_ccm_ctx.cbc_mac, operation->tag_size);
	cracen_xorbytes(tag, s0, operation->tag_size);
	safe_memzero(s0, sizeof(s0));
	return PSA_SUCCESS;
}

psa_status_t cracen_sw_aes_ccm_update_ad(cracen_aead_operation_t *operation, const uint8_t *input,
					 size_t input_length)
{
	struct sxblkcipher cipher;
	psa_status_t status;

	/* CRACEN stays reserved for all blocks of this call */
	status = silex_statuscodes_to_psa(sx_hw_reserve(&cipher.dma, SX_HW_RESERVE_CM_ENABLED));
	if (status != PSA_SUCCESS) {
		return status;
	}

	status = initialize_cbc_mac(operation, &cipher);
	if (status != PSA_SUCCESS) {
		goto exit;
	}
	status = mac_update(operation, &cipher, input, input_length);

exit:
	sx_hw_release(&cipher.dma);
	return status;
}

psa_status_t cracen_sw_aes_ccm_update(cracen_aead_operation_t *operation, const uint8_t *input,
				      size_t input_length, uint8_t *output, size_t output_size,
				      size_t *output_length)
{
	cracen_sw_ccm_context_t *ccm_ctx = &operation->sw_ccm_ctx;
	size_t counter_start_pos =
		SX_BLKCIPHER_AES_BLK_SZ - CCM_Q_LEN_FROM_NONCE(operation->nonce_length);
	struct sxblkcipher cipher;
	psa_status_t status;

	if (output_size < input_length) {
		return PSA_ERROR_BUFFER_TOO_SMALL;
	}

	/* CRACEN stays reserved for all blocks of this call */
	status = silex_statuscodes_to_psa(sx_hw_reserve(&cipher.dma, SX_HW_RESERVE_CM_ENABLED));
	if (status != PSA_SUCCESS) {
		return status;
	}

	status = initialize_cbc_mac(operation, &cipher);
	if (status != PSA_SUCCESS) {
		goto exit;
	}
	status = finish_ad(operation, &cipher);
	if (status != PSA_SUCCESS) {
		goto exit;
	}
	initialize_ctr(operation);

	/* The CBC-MAC covers the plaintext, so MAC it before encrypting and after decrypting */
	if (operation->dir == CRACEN_ENCRYPT) {
		status = mac_update(operation, &cipher, input, input_length);
		if (status != PSA_SUCCESS) {
			goto exit;
		}
	}
	status = cracen_sw_ctr_xor(&cipher, &operation->keyref, ccm_ctx->ctr_block,
				   counter_start_pos, ccm_ctx->keystream,
				   &ccm_ctx->keystream_offset, input, output, input_length);
	if (status != PSA_SUCCESS) {
		goto exit;
	}
	if (operation->dir != CRACEN_ENCRYPT) {
		status = mac_update(operation, &cipher, output, input_length);
		if (status != PSA_SUCCESS) {
			goto exit;
		}
	}
	*output_length = input_length;

exit:
	sx_hw_release(&cipher.dma);
	return status;
}

psa_status_t cracen_sw_aes_ccm_finish(cracen_aead_operation_t *operation, uint8_t *ciphertext,
				      size_t ciphertext_size, size_t *ciphertext_length,
				      uint8_t *tag, size_t tag_size, size_t *tag_length)
{
	struct sxblkcipher cipher;
	psa_status_t status;

	*ciphertext_length = 0;

	if (tag_size < operation->tag_size) {
		return PSA_ERROR_BUFFER_TOO_SMALL;
	}

	/* CRACEN stays reserved for all blocks of this call */
	status = silex_statuscodes_to_psa(sx_hw_reserve(&cipher.dma, SX_HW_RESERVE_CM_ENABLED));
	if (status != PSA_SUCCESS) {
		return status;
	}

	status = finalize_mac(operation, &cipher);
	if (status != PSA_SUCCESS) {
		goto exit;
	}
	status = generate_tag(operation, tag, &cipher);
	if (status != PSA_SUCCESS) {
		goto exit;
	}
	*tag_length = operation->tag_size;

exit:
	sx_hw_release(&cipher.dma);
	return status;
}

psa_status_t cracen_sw_aes_ccm_verify(cracen_aead_operation_t *operation, uint8_t *plaintext,
				      size_t plaintext_size, size_t *plaintext_length,
				      const uint8_t *tag, size_t tag_length)
{
	struct sxblkcipher cipher;
	psa_status_t status;
	uint8_t computed_tag[SX_BLKCIPHER_AES_BLK_SZ] = {0};
	uint32_t tag_mismatch = 0;

	/* CRACEN stays reserved for all blocks of this call */
	status = silex_statuscodes_to_psa(sx_hw_reserve(&cipher.dma, SX_HW_RESERVE_CM_ENABLED));
	if (status != PSA_SUCCESS) {
		return status;
	}

	status = finalize_mac(operation, &cipher);
	if (status != PSA_SUCCESS) {
		goto exit;
	}
	status = generate_tag(operation, computed_tag, &cipher);
	if (status != PSA_SUCCESS) {
		goto exit;
	}

	/* Constant-time tag comparison to prevent timing attacks */
	for (size_t i = 0; i < operation->tag_size; i++) {
		tag_mismatch |= computed_tag[i] ^ tag[i];
	}
	if (tag_mismatch != 0) {
		status = PSA_ERROR_INVALID_SIGNATURE;
	}

exit:
	sx_hw_release(&cipher.dma);
	safe_memzero(computed_tag, sizeof(computed_tag));
	return status;
}

psa_status_t cracen_sw_aes_ccm_abort(cracen_aead_operation_t *operation)
{
	safe_memzero(operation, sizeof(*operation));
	return PSA_SUCCESS;
}

psa_status_t cracen_sw_aes_ccm_encrypt(const psa_key_attributes_t *attributes,
				       const uint8_t *key_buffer, size_t key_buffer_size,
				       psa_algorithm_t alg, const uint8_t *nonce,
				       size_t nonce_length, const uint8_t *additional_data,
				       size_t additional_data_length, const uint8_t *plaintext,
				       size_t plaintext_length, uint8_t *ciphertext,
				       size_t ciphertext_size, size_t *ciphertext_length)
{
	psa_status_t status;
	cracen_aead_operation_t operation = {0};
	size_t update_length = 0;
	size_t finish_ciphertext_length = 0;
	size_t tag_length = 0;

	*ciphertext_length = 0;
	if (ciphertext_size <
	    plaintext_length + PSA_AEAD_TAG_LENGTH(PSA_KEY_TYPE_AES,
						   PSA_BYTES_TO_BITS(key_buffer_size), alg)) {
		return PSA_ERROR_BUFFER_TOO_SMALL;
	}
	status = cracen_sw_aes_ccm_encrypt_setup(&operation, attributes, key_buffer,
						 key_buffer_size, alg);
	if (status != PSA_SUCCESS) {
		goto exit;
	}
	cracen_sw_aes_ccm_set_lengths(&operation, additional_data_length, plaintext_length);
	status = cracen_sw_aes_ccm_set_nonce(&operation, nonce, nonce_length);
	if (status != PSA_SUCCESS) {
		goto exit;
	}
	if (additional_data_length > 0) {
		status = cracen_sw_aes_ccm_update_ad(&operation, additional_data,
						     additional_data_length);
		if (status != PSA_SUCCESS) {
			goto exit;
		}
	}
	if (plaintext_length > 0) {
		status = cracen_sw_aes_ccm_update(&operation, plaintext, plaintext_length,
						  ciphertext, ciphertext_size, &update_length);
		if (status != PSA_SUCCESS) {
			goto exit;
		}
	}
	/* CCM finish produces no additional ciphertext, only the tag */
	status = cracen_sw_aes_ccm_finish(&operation, NULL, 0, &finish_ciphertext_length,
					  ciphertext + update_length,
					  ciphertext_size - update_length, &tag_length);
	if (status != PSA_SUCCESS) {
		goto exit;
	}
	*ciphertext_length = update_length + tag_length;

exit:
	if (status != PSA_SUCCESS && ciphertext != NULL && ciphertext_size > 0) {
		safe_memzero(ciphertext, ciphertext_size);
	}
	cracen_sw_aes_ccm_abort(&operation);
	return status;
}

psa_status_t cracen_sw_aes_ccm_decrypt(const psa_key_attributes_t *attributes,
				       const uint8_t *key_buffer, size_t key_buffer_size,
				       psa_algorithm_t alg, const uint8_t *nonce,
				       size_t nonce_length, const uint8_t *additional_data,
				       size_t additional_data_length, const uint8_t *ciphertext,
				       size_t ciphertext_length, uint8_t *plaintext,
				       size_t plaintext_size, size_t *plaintext_length)
{
	psa_status_t status;
	cracen_aead_operation_t operation = {0};
	size_t update_length = 0;
	size_t tag_size;
	const uint8_t *tag;
	uint8_t tag_buffer[SX_BLKCIPHER_AES_BLK_SZ];

	tag_size = PSA_AEAD_TAG_LENGTH(PSA_KEY_TYPE_AES, PSA_BYTES_TO_BITS(key_buffer_size), alg);
	if (ciphertext_length < tag_size || tag_size > sizeof(tag_buffer)) {
		*plaintext_length = 0;
		return PSA_ERROR_INVALID_ARGUMENT;
	}
	*plaintext_length = ciphertext_length - tag_size;
	if (plaintext_size < *plaintext_length) {
		*plaintext_length = 0;
		return PSA_ERROR_BUFFER_TOO_SMALL;
	}

	/* Copy tag to local buffer to avoid issues if ciphertext and plaintext overlap */
	tag = ciphertext + *plaintext_length;
	memcpy(tag_buffer, tag, tag_size);
	tag = tag_buffer;
	status = cracen_sw_aes_ccm_decrypt_setup(&operation, attributes, key_buffer,
						 key_buffer_size, alg);
	if (status != PSA_SUCCESS) {
		goto exit;
	}
	cracen_sw_aes_ccm_set_lengths(&operation, additional_data_length, *plaintext_length);
	status = cracen_sw_aes_ccm_set_nonce(&operation, nonce, nonce_length);
	if (status != PSA_SUCCESS) {
		goto exit;
	}
	if (additional_data_length > 0) {
		status = cracen_sw_aes_ccm_update_ad(&operation, additional_data,
						     additional_data_length);
		if (status != PSA_SUCCESS) {
			goto exit;
		}
	}
	if (*plaintext_length > 0) {
		status = cracen_sw_aes_ccm_update(&operation, ciphertext, *plaintext_length,
						  plaintext, plaintext_size, &update_length);
		if (status != PSA_SUCCESS) {
			goto exit;
		}
	}
	status = cracen_sw_aes_ccm_verify(&operation, NULL, 0, &update_length, tag, tag_size);
	if (status != PSA_SUCCESS) {
		safe_memzero(plaintext, *plaintext_length);
		*plaintext_length = 0;
		goto exit;
	}
exit:
	safe_memzero(tag_buffer, sizeof(tag_buffer));
	cracen_sw_aes_ccm_abort(&operation);
	return status;
}
