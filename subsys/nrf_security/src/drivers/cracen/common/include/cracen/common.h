	/*
 * Copyright (c) 2023 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/** @file
 * @addtogroup cracen_common_utils
 * @{
 * @brief Shared internal utilities for the CRACEN PSA layer.
 *
 * @note These APIs are for internal use only. Applications must use the
 *          PSA Crypto API (psa_* functions) instead of calling these functions
 *          directly.
 */

#pragma once

#include "cracen_psa.h"
#include "sxsymcrypt/internal.h"

#include <stddef.h>
#include <stdint.h>
#include <zephyr/sys/util.h>
#include <silexpk/sxbuf/sxbufop.h>
#include <sxsymcrypt/hashdefs.h>
#include <silexpk/core.h>

#define CRACEN_PSA_IS_KEY_FLAG(flag, attr) ((flag) == (psa_get_key_usage_flags((attr)) & (flag)))
#define CRACEN_PSA_IS_KEY_TYPE(flag, attr) ((flag) == (psa_get_key_type((attr)) & (flag)))

#if defined(__has_builtin) && __has_builtin(__builtin_abs)
#define cracen_abs(x) __builtin_abs(x)
#else
#define cracen_abs(x) ((x) < 0 ? -(x) : (x))
#endif


typedef struct {
	uint8_t slot_number;
	uint8_t owner_id;
} ikg_opaque_key;

__must_check psa_status_t silex_statuscodes_to_psa(int sx_status);

__must_check psa_status_t
cracen_hash_get_algo(psa_algorithm_t alg, const struct sxhashalg **sx_hash_algo);

__must_check psa_status_t
cracen_xof_get_algo(psa_algorithm_t alg, const struct sxhashalg **sx_xof_algo);

/**
 * @brief Use cracen_get_random up to generate a random number in the range [1, upperlimit).
 *
 * @param[out] n           Output number.
 * @param[in]  sz          Size of number in bytes.
 * @param[in]  upperlimit  Upper limit for generated number.
 * @param[in]  retrylimit  Maximum number of attempts to generate a number in the range.
 *
 * @note Output number and upper limit must be big endian numbers of size @p sz.
 *
 * @return PSA status code.
 */
psa_status_t cracen_rnd_in_range(uint8_t *n, size_t sz, const uint8_t *upperlimit,
				 size_t retrylimit);

/**
 * @brief XOR two byte buffers and store result in first buffer
 *
 * @param[in,out] a First buffer of size sz
 * @param[in] b Second buffer of size sz
 * @param[in] sz Size of the buffers
 */
void cracen_xorbytes(uint8_t *a, const uint8_t *b, size_t sz);

/**
 * @brief Check if a key is an AES key of a size that the CRACEN hardware does not support.
 *
 * @param[in] attributes Key attributes.
 * @param[in] key_bits   Key size in bits.
 *
 * @return true for a 192-bit AES key on CRACEN Lite, false otherwise.
 */
bool cracen_is_unsupported_aes_key(const psa_key_attributes_t *attributes, size_t key_bits);

/**
 * @brief Loads key buffer and attributes.
 *
 * @return PSA status code.
 */
psa_status_t cracen_load_keyref(const psa_key_attributes_t *attributes, const uint8_t *key_buffer,
				size_t key_buffer_size, struct sxkeyref *k);

/**
 * @brief Prepare ik key.
 *
 * @param[in] user_data Owner ID, one 32-bit word. Used as the IKG key bundle when
 *                      @kconfig{CONFIG_CRACEN_IKG_PERSONALIZED_KEYS} is enabled,
 *                      ignored otherwise.
 *
 * @return sxsymcrypt status code.
 */
int cracen_prepare_ik_key(const uint8_t *user_data);

/**
 * @brief Compute v = v + summand.
 * \note  v is an unsigned integer stored as a big endian byte array of sz bytes.
 *        Summand must be less than or equal to the maximum value of a size_t minus 255.
 *        The final carry is discarded: addition is modulo 2^(sz*8).
 *
 * @param v		Big-endian Value
 * @param v_size	size of v
 * @param summand	Summand.
 *
 */
void cracen_be_add(uint8_t *v, size_t v_size, size_t summand);

/**
 * @brief Compute c = a - b.
 *
 * @param a	Big-endian value a.
 * @param b	Big-endian value b.
 * @param c	The substraction result.
 * @param sz	Size of the buffers.
 *
 * @retval 0 Success.
 * @retval -1 For a < b.
 */
int cracen_be_sub(const uint8_t *a, const uint8_t *b, uint8_t *c, size_t sz);

/**
 * @brief Compute r = a >> n.
 *
 * @param a	Big-endian value a.
 * @param n	Number of bits.
 * @param r	Bitshift result.
 * @param sz	Size of the buffers.
 *
 */
void cracen_be_rshift(const uint8_t *a, int n, uint8_t *r, size_t sz);

/**
 * @brief Big-Endian compare with carry.
 * \note
 *
 * @param a		First value to be compared
 * @param b		Second value to be compared
 * @param sz		Size of a and b.
 * @param carry		Value of the carry.
 *
 * \retval 0 if equal.
 * \retval 1 if a > b.
 * \retval -1 if a < b.
 */
int cracen_be_cmp(const uint8_t *a, const uint8_t *b, size_t sz, int carry);

/**
 * @brief Compute buf = buf ^ xor_val.
 *
 * @param buf		Big-endian value.
 * @param buf_sz	size of buf.
 * @param xor_val	A value to XOR buf with.
 */
void cracen_be_xor(uint8_t *buf, size_t buf_sz, size_t xor_val);

/**
 *  @brief Put a 16-bit integer as little-endian to arbitrary location.
 *
 *  @param val 16-bit integer.
 *  @param dst Destination memory address to store the result.
 */
static inline void cracen_put_le16(uint16_t val, uint8_t *dst)
{
	dst[0] = val;
	dst[1] = val >> 8;
}

/**
 *  @brief Get a 16-bit integer stored in little-endian format.
 *
 *  @param src Location of the little-endian 16-bit integer to get.
 *
 *  @return 16-bit integer in little endian.
 */
static inline uint16_t cracen_get_le16(const uint8_t *src)
{
	return ((uint16_t)src[1] << 8) | src[0];
}

/**
 *  @brief Put a 32-bit integer as little-endian to arbitrary location.
 *
 *  @param val 32-bit integer.
 *  @param dst Destination memory address to store the result.
 */
static inline void cracen_put_le32(uint32_t val, uint8_t *dst)
{
	cracen_put_le16(val, dst);
	cracen_put_le16(val >> 16, &dst[2]);
}

/**
 *  @brief Get a 32-bit integer stored in little-endian format.
 *
 *  @param src Location of the little-endian 32-bit integer to get.
 *
 *  @return 32-bit integer in little endian.
 */
static inline uint32_t cracen_get_le32(const uint8_t src[4])
{
	return ((uint32_t)cracen_get_le16(&src[2]) << 16) | cracen_get_le16(&src[0]);
}

/**
 *  @brief Put a 16-bit integer as big-endian to arbitrary location.
 *
 *  @param val 16-bit integer.
 *  @param dst Destination memory address to store the result.
 */
static inline void cracen_put_be16(uint16_t val, uint8_t *dst)
{
	dst[0] = val >> 8;
	dst[1] = val;
}

/**
 *  @brief Get a 16-bit integer stored in big-endian format.
 *
 *  @param src Location of the big-endian 16-bit integer to get.
 *
 *  @return 16-bit integer in big endian.
 */
static inline uint16_t cracen_get_be16(const uint8_t *src)
{
	return ((uint16_t)src[0] << 8) | src[1];
}

/**
 *  @brief Put a 32-bit integer as big-endian to arbitrary location.
 *
 *  @param val 32-bit integer.
 *  @param dst Destination memory address to store the result.
 */
static inline void cracen_put_be32(uint32_t val, uint8_t *dst)
{
	cracen_put_be16(val >> 16, dst);
	cracen_put_be16(val, &dst[2]);
}

/**
 *  @brief Get a 32-bit integer stored in big-endian format.
 *
 *  @param src Location of the big-endian 32-bit integer to get.
 *
 *  @return 32-bit integer in big endian.
 */
static inline uint32_t cracen_get_be32(const uint8_t src[4])
{
	return ((uint32_t)cracen_get_be16(&src[0]) << 16) | cracen_get_be16(&src[2]);
}

/**
 * @brief Hash several elements at different locations in memory with a previously created hash
 * context(sxhash)
 *
 * @param[in]  sxhashopctx		Pointer to the sxhash context.
 * @param[in]  inputs			Array of pointers to elements that will be hashed.
 * @param[in]  input_lengths	Array of lengths of elements to be hashed.
 * @param[in]  input_count		Number of elements to be hashed.
 * @param[in]  hashalg			Hash algorithm to be used in sxhashalg format.
 * @param[out] digest			Buffer of at least sx_hash_get_alg_digestsz(hashalg) bytes.
 *
 * @return sxsymcrypt status code.
 */
int cracen_hash_all_inputs_with_context(struct sxhash *sxhashopctx, const uint8_t *inputs[],
					const size_t input_lengths[], size_t input_count,
					const struct sxhashalg *hashalg, uint8_t *digest);

/**
 * @brief Hash a single element with a previously created hash context(sxhash)
 *
 * @param[in]  hashopctx	Pointer to the sxhash context.
 * @param[in]  input		Pointer to element that will be hashed.
 * @param[in]  input_length	Length of element to be hashed.
 * @param[in]  hashalg		Hash algorithm to be used in sxhashalg format.
 * @param[out] digest		Buffer of at least sx_hash_get_alg_digestsz(hashalg) bytes.
 *
 * @return sxsymcrypt status code.
 */
int cracen_hash_input_with_context(struct sxhash *hashopctx, const uint8_t *input,
				   const size_t input_length, const struct sxhashalg *hashalg,
				   uint8_t *digest);

/**
 * @brief Hash several elements, managing hardware reservation internally.
 *
 * Convenience wrapper that reserves the cryptomaster hardware, hashes all
 * inputs using @ref cracen_hash_all_inputs_with_context, and releases the
 * hardware. Must only be used when a single hardware reservation is needed
 * for the entire call, do not use if the caller needs to hold the hardware
 * across multiple operations. This operation should never be used more than once.
 *
 * @param[in]  inputs		Array of pointers to elements that will be hashed.
 * @param[in]  input_lengths	Array of lengths of elements to be hashed.
 * @param[in]  input_count	Number of elements to be hashed.
 * @param[in]  hashalg		Hash algorithm to be used in sxhashalg format.
 * @param[out] digest		Buffer of at least sx_hash_get_alg_digestsz(hashalg) bytes.
 *
 * @return sxsymcrypt status code.
 */
int cracen_hash_all_inputs(const uint8_t *inputs[], const size_t input_lengths[],
			   size_t input_count, const struct sxhashalg *hashalg, uint8_t *digest);

/**
 * @brief Hash a single input, managing hardware reservation internally.
 *
 * Convenience wrapper that reserves the cryptomaster hardware, hashes the
 * input using @ref cracen_hash_input_with_context, and releases the hardware.
 * Must only be used when a single hardware reservation is needed for the
 * entire call, do not use if the caller needs to hold the hardware across
 * multiple operations This operation should never be used more than once.
 *
 * @param[in]  input		Pointer to element that will be hashed.
 * @param[in]  input_length	Length of element to be hashed.
 * @param[in]  hashalg		Hash algorithm to be used in sxhashalg format.
 * @param[out] digest		Buffer of at least sx_hash_get_alg_digestsz(hashalg) bytes.
 *
 * @return sxsymcrypt status code.
 */
int cracen_hash_input(const uint8_t *input, const size_t input_length,
		      const struct sxhashalg *hashalg, uint8_t *digest);

/**
 * @brief Generate a random number within the specified range.
 *
 * \note  This function generates a random number strictly less than the given upper limit (`n`).
 *        The generated random number is evenly distributed over the range [0, n-1]. If the range
 *        is invalid (e.g., `n` is zero, less than three, or even), an error code is returned.
 *
 * @param[in]  n    Pointer to a buffer holding the upper limit of the random range.
 *                  The upper limit must be a non-zero odd number.
 * @param[in]  nsz  Size of the upper limit buffer in bytes.
 * @param[out] out  Buffer to store the generated random number.
 *                  The size of @p out should be at least @p nsz.
 *
 * @return sxsymcrypt status code.
 */
int cracen_get_rnd_in_range(const uint8_t *n, size_t nsz, uint8_t *out);

/** @} */
