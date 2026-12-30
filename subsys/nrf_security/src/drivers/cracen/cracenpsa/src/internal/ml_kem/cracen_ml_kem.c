/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <internal/ml_kem/cracen_ml_kem.h>
#include "cracen_ml_kem_internal.h"
#include "cracen_ml_kem_packing.h"
#include "cracen_ml_kem_poly.h"
#include "cracen_ml_kem_sampling.h"

#include <internal/pqc/cracen_pqc_xof.h>
#include <cracen/common.h>
#include <cracen/statuscodes.h>
#include <cracen_psa_ctr_drbg.h>
#include <nrf_security_mem_helpers.h>
#include <psa/crypto_extra.h>
#include <psa/crypto_values.h>
#include <string.h>
#include <zephyr/sys/util.h>
#include <zephyr/toolchain.h>

/** The constant-time properties of this implementation are claimed for Cortex-M33 only.
 *
 *  - On Cortex-M33 MUL, MLA and UMULL are fixed latency, which is what lets the Montgomery and
 *    Plantard reductions and the reciprocal of Compress_d (see cracen_ml_kem_packing.c)
 *    run in constant time. So are the multiplies and SIMD adds of the DSP extension that
 *    cracen_ml_kem_poly.c uses (SMULBB, SMLABB, SMLATB, SMLATT,
 *    SMLAWB, SMLAWT, SMLADX, SADD16, SSUB16), which are single-cycle.
 *  - Division operations (UDIV and SDIV) terminate early on all Cortex-M cores that
 *    implement them, so these are omitted.
 */
#ifndef CONFIG_CPU_CORTEX_M33
#error "ML-KEM is currently supported on Cortex-M33 devices only."
#endif

#define ML_KEM_DK_PKE_MAX_SZ_BYTES (ML_KEM_MATRIX_DIM_MAX * ML_KEM_POLY_PACKED_SZ_BYTES)

_Static_assert(ML_KEM_MATRIX_DIM_MAX != 1,
	       "To compile this file you need at least one ML-KEM key size "
	       "(ML-KEM-512/768/1024) enabled in the driver using the PSA_WANT_* configs.");

/** Returns its argument, but hides the value from the optimizer.
 *
 * Inspired by mlkem-native (mlk_value_barrier_u8).
 */
static inline uint8_t value_barrier_u8(uint8_t x)
{
	volatile uint8_t v = x;

	return v;
}

/* Returns the size in bytes of one compressed polynomial of the u vector. */
static size_t ciphertext_compressed_poly_size(uint8_t bits_per_coefficient)
{
	return (size_t)ML_KEM_POLY_COEFFS_COUNT * bits_per_coefficient / 8;
}

static psa_status_t hash_chunks(psa_algorithm_t alg,
				const uint8_t *chunks[], const size_t chunk_lengths[],
				size_t chunk_count, uint8_t *digest)
{
	const struct sxhashalg *sx_alg;
	psa_status_t status = PSA_ERROR_CORRUPTION_DETECTED;

	status = cracen_hash_get_algo(alg, &sx_alg);
	if (status != PSA_SUCCESS) {
		return status;
	}

	return silex_statuscodes_to_psa(
		cracen_hash_all_inputs(chunks, chunk_lengths, chunk_count, sx_alg, digest));
}

/** Combines two algorithms:
 *  1. SampleNTT(rho || j || i) to expand one cell of the A matrix at a time in NTT form (A_hat),
 *     see Algorithms 7 (SampleNTT) and lines 4...8 of Algorithms 13 and 14 of FIPS203.
 *     Note:  A_hat or its row is never held in memory.
 *
 *  2. Calculate output vector per cell as follows: out = sum_j A_hat[i][j] (.) vec_in[j]
 *     (or A_hat^T when transposed).
 *     Note: The output vector is in NTT domain.
 *
 *  The k products are summed unreduced in @p acc and reduced once.
 *
 *  @param[in] cache_in  Multiplication caches of vec_in.
 *  @param[out] tmp      Scratch polynomial; on return it holds a cell of A_hat (public).
 *  @param[out] acc      Scratch accumulator; on return it holds the unreduced row,
 *                       must be cleared afterwards if vec_in is secret.
 */
static psa_status_t matrix_row_multiply(const ml_kem_params_t *params, const uint8_t *rho,
					uint8_t i, bool transposed, const ml_kem_poly_vec_t vec_in,
					const ml_kem_poly_gamma_prod_vec_t cache_in,
					ml_kem_poly_t *out, ml_kem_poly_t *tmp,
					ml_kem_poly_acc_t *acc)
{
	psa_status_t status = PSA_ERROR_CORRUPTION_DETECTED;

	for (uint8_t j = 0; j < params->k; j++) {
		status = cracen_ml_kem_sample_ntt(rho,
						  transposed ? i : j,
						  transposed ? j : i,
						  tmp);
		if (status != PSA_SUCCESS) {
			return status;
		}

		cracen_ml_kem_poly_mult_acc_ntt(acc, tmp, &vec_in[j], &cache_in[j], j == 0);
	}
	cracen_ml_kem_poly_acc_reduce(out, acc);

	return status;
}

/**
 * @brief Uses randomness to generate an encryption key and a corresponding decryption key.
 *        FIPS 203, Algorithm 13 (K-PKE.KeyGen).
 *
 * @param[in] params Algorithm-specific parameter set.
 * @param[in] d Randomness, 32 bytes.
 * @param[out] ek Encapsulation key ek_pke.
 * @param[out] dk Decapsulation key dk_pke. May be NULL when only the encapsulation key is needed.
 */
static psa_status_t kpke_keygen(const ml_kem_params_t *params, const uint8_t *d, uint8_t *ek,
				uint8_t *dk)
{
	psa_status_t status = PSA_ERROR_CORRUPTION_DETECTED;
	uint8_t g_output[ML_KEM_G_OUTPUT_SZ_BYTES];
	const uint8_t *rho;
	const uint8_t *sigma;

	ml_kem_poly_vec_t s_hat;
	ml_kem_poly_gamma_prod_vec_t s_cache;
	ml_kem_poly_acc_t acc;
	ml_kem_poly_t t_hat_i;
	ml_kem_poly_t tmp;

	/* (rho, sigma) = G(d || k) */
	const uint8_t *g_inputs[]      = {d, &params->k};
	const size_t g_input_lengths[] = {ML_KEM_SEED_HALF_SZ_BYTES, sizeof(params->k)};

	status = hash_chunks(PSA_ALG_SHA3_512, g_inputs, g_input_lengths, ARRAY_SIZE(g_inputs),
			     g_output);
	if (status != PSA_SUCCESS) {
		goto exit;
	}

	rho = g_output;
	sigma = g_output + ML_KEM_SEED_HALF_SZ_BYTES;

	/* Lines 8...11: s[i] = SamplePolyCBD(PRF(sigma, N = i)), s_hat = NTT(s) */
	for (uint8_t i = 0; i < params->k; i++) {
		status = cracen_ml_kem_sample_poly_cbd(sigma, i, params->eta1, &s_hat[i]);
		if (status != PSA_SUCCESS) {
			goto exit;
		}

		cracen_ml_kem_ntt(&s_hat[i]);
		cracen_ml_kem_poly_gamma_prod_compute(&s_cache[i], &s_hat[i]);
	}

	for (uint8_t i = 0; i < params->k; i++) {
		/** Line 18: t_hat[i] = sum_j A_hat[i][j] (.) s_hat[j] */
		status = matrix_row_multiply(params, rho, i, false, s_hat, s_cache, &t_hat_i, &tmp,
					     &acc);
		if (status != PSA_SUCCESS) {
			goto exit;
		}

		/** t_hat is in the NTT domain, but the R^(-1) factor left by the
		 *  products has to be cancelled here by a call to cracen_ml_kem_to_montgomery().
		 */
		cracen_ml_kem_to_montgomery(&t_hat_i);

		/* Lines 12...15 and 18: e[i] = SamplePolyCBD(PRF(sigma, N = k + i)), + NTT(e[i]) */
		status = cracen_ml_kem_sample_poly_cbd(sigma, params->k + i, params->eta1, &tmp);
		if (status != PSA_SUCCESS) {
			goto exit;
		}
		cracen_ml_kem_ntt(&tmp);
		cracen_ml_kem_add(&t_hat_i, &t_hat_i, &tmp);
		cracen_ml_kem_reduce(&t_hat_i);

		/* ek_pke = ByteEncode_12(t_hat) || rho */
		cracen_ml_kem_poly_pack(&t_hat_i, &ek[(size_t)i * ML_KEM_POLY_PACKED_SZ_BYTES]);
	}
	memcpy(&ek[(size_t)params->k * ML_KEM_POLY_PACKED_SZ_BYTES], rho,
	       ML_KEM_SEED_HALF_SZ_BYTES);

	/* dk_pke = ByteEncode_12(s_hat) */
	if (dk != NULL) {
		for (uint8_t i = 0; i < params->k; i++) {
			cracen_ml_kem_poly_pack(&s_hat[i],
						&dk[(size_t)i * ML_KEM_POLY_PACKED_SZ_BYTES]);
		}
	}

exit:
	safe_memzero(s_hat, sizeof(s_hat));
	safe_memzero(s_cache, sizeof(s_cache));
	safe_memzero(&acc, sizeof(acc));
	safe_memzero(&t_hat_i, sizeof(t_hat_i));
	safe_memzero(&tmp, sizeof(tmp));
	safe_memzero(g_output, sizeof(g_output));
	return status;
}

static void ciphertext_put(const ml_kem_poly_t *poly, uint8_t d, size_t offset,
			   uint8_t *ciphertext, const uint8_t *ciphertext_cmp, uint8_t *chunk,
			   uint8_t *diff)
{
	if (ciphertext_cmp == NULL) {
		cracen_ml_kem_poly_compress_encode(poly, d, &ciphertext[offset]);
	} else {
		size_t len = ciphertext_compressed_poly_size(d);

		cracen_ml_kem_poly_compress_encode(poly, d, chunk);
		*diff |= constant_memcmp_words(chunk, &ciphertext_cmp[offset], len);
	}
}

/** @brief FIPS 203, Algorithm 14 (K-PKE.Encrypt).
 *
 * In the comparison mode used by decapsulation, the ciphertext is not stored.
 * Instead, each compressed polynomial is compared with the same bytes of the given
 * @p ciphertext_cmp.
 * This allows to optimize stack usage.
 *
 * @param[in] ek             Encapsulation key ek_pke, from which t_hat and seed rho are decoded.
 *                           Its modulus check is the caller's responsibility.
 * @param[out] ciphertext    params->ciphertext_size bytes.
 *                           Not used if @p ciphertext_cmp is not NULL.
 * @param[in] ciphertext_cmp NULL, or the ciphertext to compare the re-encryption with.
 * @param[out] diff          Not used if @p ciphertext_cmp is NULL.
 *                           Set to 0 if the re-encryption equals given @p ciphertext_cmp
 *                           and any other value if it does not.
 *                           The caller sets it to 0 beforehand.
 */
static psa_status_t kpke_encrypt(const ml_kem_params_t *params, const uint8_t *ek,
				 const uint8_t *msg, const uint8_t *randomness,
				 uint8_t *ciphertext, const uint8_t *ciphertext_cmp,
				 uint8_t *diff)
{
	psa_status_t status = PSA_ERROR_CORRUPTION_DETECTED;
	size_t u_poly_size = ciphertext_compressed_poly_size(params->du);
	const uint8_t *seed_rho = ek + (size_t)params->k * ML_KEM_POLY_PACKED_SZ_BYTES;

	ml_kem_poly_vec_t y_hat;
	ml_kem_poly_gamma_prod_vec_t y_cache;
	ml_kem_poly_acc_t acc;
	ml_kem_poly_t poly; /* u[i], then v */
	ml_kem_poly_t tmp;
	uint8_t ct_chunk[ML_KEM_CT_PACKED_MAX_SZ_BYTES] __aligned(4);

	/* Lines 9...12: y[i] = SamplePolyCBD(PRF(r, N = i)), y_hat = NTT(y) */
	for (uint8_t i = 0; i < params->k; i++) {
		status = cracen_ml_kem_sample_poly_cbd(randomness, i, params->eta1, &y_hat[i]);
		if (status != PSA_SUCCESS) {
			goto exit;
		}

		cracen_ml_kem_ntt(&y_hat[i]);
		cracen_ml_kem_poly_gamma_prod_compute(&y_cache[i], &y_hat[i]);
	}

	for (uint8_t i = 0; i < params->k; i++) {
		/* Line 19: u[i] = NTT^(-1)(sum_j A_hat^T[i][j] (.) y_hat[j]) + e1[i] */
		status = matrix_row_multiply(params, seed_rho, i, true, y_hat, y_cache, &poly, &tmp,
					     &acc);
		if (status != PSA_SUCCESS) {
			goto exit;
		}
		cracen_ml_kem_ntt_inversed(&poly);

		/* Lines 13...16: e1[i] = SamplePolyCBD(PRF(r, N = k + i)) */
		status = cracen_ml_kem_sample_poly_cbd(randomness, params->k + i, params->eta2,
						       &tmp);
		if (status != PSA_SUCCESS) {
			goto exit;
		}

		cracen_ml_kem_add(&poly, &poly, &tmp);
		/** u[i] is compressed next (Compress_du(u)), for which it must be reduced to
		 *  have coefficients in range (-q, q).
		 */
		cracen_ml_kem_reduce(&poly);

		/* Line 22: c1 = ByteEncode_du(Compress_du(u)) */
		ciphertext_put(&poly, params->du, i * u_poly_size,
			       ciphertext, ciphertext_cmp, ct_chunk, diff);
	}

	/* Line 21: v = NTT^(-1)(t_hat^T (.) y_hat), with t_hat[i] = ByteDecode_12(&ek[384 * i]) */
	for (uint8_t i = 0; i < params->k; i++) {
		cracen_ml_kem_poly_unpack(&ek[(size_t)i * ML_KEM_POLY_PACKED_SZ_BYTES], &tmp);
		cracen_ml_kem_poly_mult_acc_ntt(&acc, &tmp, &y_hat[i], &y_cache[i], i == 0);
	}
	cracen_ml_kem_poly_acc_reduce(&poly, &acc);
	cracen_ml_kem_ntt_inversed(&poly);

	/* Lines 17 and 21: e2 = SamplePolyCBD(PRF(r, N = 2k)), v = v + e2 */
	status = cracen_ml_kem_sample_poly_cbd(randomness, 2 * params->k, params->eta2, &tmp);
	if (status != PSA_SUCCESS) {
		goto exit;
	}
	cracen_ml_kem_add(&poly, &poly, &tmp);

	/** Lines 20 and 21: v = v + mu.
	 *  mu = Decompress_1(ByteDecode_1(msg)).
	 */
	cracen_ml_kem_poly_decode_decompress(msg, 1, &tmp);
	cracen_ml_kem_add(&poly, &poly, &tmp);
	cracen_ml_kem_reduce(&poly);

	/* Line 23: c2 = ByteEncode_dv(Compress_dv(v)) */
	ciphertext_put(&poly, params->dv, params->k * u_poly_size,
		       ciphertext, ciphertext_cmp, ct_chunk, diff);

exit:
	safe_memzero(y_hat, sizeof(y_hat));
	safe_memzero(y_cache, sizeof(y_cache));
	safe_memzero(&acc, sizeof(acc));
	safe_memzero(&poly, sizeof(poly));
	safe_memzero(&tmp, sizeof(tmp));
	safe_memzero(ct_chunk, sizeof(ct_chunk));
	return status;
}

/**
 * @brief Uses the decryption key to decrypt a ciphertext.
 *        FIPS 203, Algorithm 15 (K-PKE.Decrypt).
 *
 * @param[in] params Algorithm-specific parameter set.
 * @param[in] dk Decapsulation key dk_pke, from which s_hat is decoded.
 * @param[in] ciphertext Ciphertext
 * @param[out] msg Decrypted message, 32 bytes.
 */
static void kpke_decrypt(const ml_kem_params_t *params, const uint8_t *dk,
			 const uint8_t *ciphertext, uint8_t *msg)
{
	size_t u_poly_size = ciphertext_compressed_poly_size(params->du);

	ml_kem_poly_acc_t acc;
	ml_kem_poly_gamma_prod_t u_cache;
	ml_kem_poly_t poly_w;
	ml_kem_poly_t s_hat_j;
	ml_kem_poly_t tmp;

	/* Line 6: w = NTT^(-1)(sum_j s_hat[j] (.) NTT(u'[j])) */
	for (uint8_t j = 0; j < params->k; j++) {
		/* Lines 3 and 5: u'[j] = Decompress_du(ByteDecode_du(c1[j])),
		 * s_hat[j] = ByteDecode_12(dk_pke[384j:])
		 */
		cracen_ml_kem_poly_decode_decompress(&ciphertext[j * u_poly_size], params->du,
						     &tmp);
		cracen_ml_kem_ntt(&tmp);
		cracen_ml_kem_poly_gamma_prod_compute(&u_cache, &tmp);
		cracen_ml_kem_poly_unpack(&dk[(size_t)j * ML_KEM_POLY_PACKED_SZ_BYTES], &s_hat_j);

		cracen_ml_kem_poly_mult_acc_ntt(&acc, &s_hat_j, &tmp, &u_cache, j == 0);
	}
	cracen_ml_kem_poly_acc_reduce(&poly_w, &acc);
	cracen_ml_kem_ntt_inversed(&poly_w);

	/* Line 4: v' = Decompress_dv(ByteDecode_dv(c2)) */
	cracen_ml_kem_poly_decode_decompress(&ciphertext[params->k * u_poly_size],
					     params->dv,
					     &tmp);
	/* Line 6: w = v' - w */
	cracen_ml_kem_subtract(&poly_w, &tmp, &poly_w);
	cracen_ml_kem_reduce(&poly_w);

	/* Line 7: msg = ByteEncode_1(Compress_1(w)) */
	cracen_ml_kem_poly_compress_encode(&poly_w, 1, msg);

	safe_memzero(&acc, sizeof(acc));
	safe_memzero(&u_cache, sizeof(u_cache));
	safe_memzero(&poly_w, sizeof(poly_w));
	safe_memzero(&s_hat_j, sizeof(s_hat_j));
	safe_memzero(&tmp, sizeof(tmp));
}

/** Encapsulation key modulus check required by FIPS 203, Section 7.2:
 *  ek is rejected unless ek == ByteEncode_12(ByteDecode_12(ek)).
 *
 *  This check ensures that the integers encoded in the public key
 *  are in the valid range [0, q−1].
 */
bool cracen_ml_kem_check_encapsulation_key(const ml_kem_params_t *params, const uint8_t *ek)
{
	ml_kem_poly_t poly;
	uint8_t reencoded_poly_buf[ML_KEM_POLY_PACKED_SZ_BYTES] __aligned(4);
	bool valid = true;

	for (uint8_t i = 0; i < params->k; i++) {
		size_t poly_offset = (size_t)i * ML_KEM_POLY_PACKED_SZ_BYTES;

		cracen_ml_kem_poly_unpack(&ek[poly_offset], &poly);
		cracen_ml_kem_reduce(&poly);
		cracen_ml_kem_poly_pack(&poly, reencoded_poly_buf);

		valid &= (constant_memcmp_words(&ek[poly_offset], reencoded_poly_buf,
						sizeof(reencoded_poly_buf)) == 0);
	}

	return valid;
}

static psa_status_t validate_parameter_set(const psa_key_attributes_t *attributes,
					   psa_algorithm_t alg,
					   size_t key_length, size_t output_key_size,
					   const ml_kem_params_t *params)
{
	psa_key_type_t key_type = psa_get_key_type(attributes);

	if (alg != PSA_ALG_ML_KEM || params == NULL || !PSA_KEY_TYPE_IS_ML_KEM(key_type)) {
		return PSA_ERROR_NOT_SUPPORTED;
	}

	if ((key_type == PSA_KEY_TYPE_ML_KEM_KEY_PAIR && key_length != ML_KEM_SEED_SZ_BYTES) ||
	    (key_type == PSA_KEY_TYPE_ML_KEM_PUBLIC_KEY && key_length != params->pk_size)) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	if (output_key_size < ML_KEM_SHARED_SECRET_SZ_BYTES) {
		return PSA_ERROR_BUFFER_TOO_SMALL;
	}

	return PSA_SUCCESS;
}

psa_status_t cracen_ml_kem_public_key_from_seed(size_t key_bits, const uint8_t *seed, uint8_t *ek,
					       size_t ek_size, size_t *ek_length)
{
	const ml_kem_params_t *params = cracen_ml_kem_params_get(key_bits);
	psa_status_t status = PSA_ERROR_CORRUPTION_DETECTED;

	if (params == NULL) {
		return PSA_ERROR_NOT_SUPPORTED;
	}

	if (ek_size < params->pk_size) {
		return PSA_ERROR_BUFFER_TOO_SMALL;
	}

	status = kpke_keygen(params, seed, ek, NULL);
	if (status == PSA_SUCCESS) {
		*ek_length = params->pk_size;
	}

	return status;
}

psa_status_t cracen_ml_kem_encapsulate(const psa_key_attributes_t *attributes, const uint8_t *key,
				       size_t key_length, psa_algorithm_t alg,
				       const psa_key_attributes_t *output_attributes,
				       uint8_t *output_key, size_t output_key_size,
				       size_t *output_key_length, uint8_t *ciphertext,
				       size_t ciphertext_size, size_t *ciphertext_length)
{
	psa_status_t status = PSA_ERROR_CORRUPTION_DETECTED;
	psa_key_type_t key_type = psa_get_key_type(attributes);
	const ml_kem_params_t *alg_params;
	/* ek */
	const uint8_t *encapsulation_key;
	uint8_t encapsulation_key_buf[ML_KEM_PK_MAX_SZ_BYTES] __aligned(4);
	/* m */
	uint8_t randomness_m[ML_KEM_MSG_SZ_BYTES];
	uint8_t pk_digest[ML_KEM_PK_DIGEST_SZ_BYTES];
	/* K */
	const uint8_t *shared_secret_K;
	/* r */
	const uint8_t *randomness_r;
	uint8_t g_output[ML_KEM_G_OUTPUT_SZ_BYTES];

	(void)output_attributes;

	alg_params = cracen_ml_kem_params_get(psa_get_key_bits(attributes));
	status = validate_parameter_set(attributes, alg, key_length, output_key_size, alg_params);
	if (status != PSA_SUCCESS) {
		return status;
	}

	if (ciphertext_size < alg_params->ciphertext_size) {
		return PSA_ERROR_BUFFER_TOO_SMALL;
	}

	if (key_type == PSA_KEY_TYPE_ML_KEM_KEY_PAIR) {
		/** Key pair is stored as the seed value (d || z),
		 * so the encapsulation key must be regenerated.
		 */
		status = kpke_keygen(alg_params, key, encapsulation_key_buf, NULL);
		if (status != PSA_SUCCESS) {
			goto exit;
		}
		encapsulation_key = encapsulation_key_buf;
	} else if (key_type == PSA_KEY_TYPE_ML_KEM_PUBLIC_KEY) {
		encapsulation_key = key;
	} else {
		status = PSA_ERROR_NOT_SUPPORTED;
		goto exit;
	}

	/** FIPS 203, Section 7.2:
	 *  "checking of the encapsulation key need not be performed by the encapsulating
	 *  party, nor with every execution of ML-KEM.Encaps. Instead, assurance that these
	 *  checks have been performed can be acquired through other means".
	 *
	 *  A public key given as input is checked on every call.
	 *  An ek regenerated above from the key pair seed passes the modulus check by construction,
	 *  which is the assurance used here instead of the check.
	 */
	if (key_type == PSA_KEY_TYPE_ML_KEM_PUBLIC_KEY &&
	    !cracen_ml_kem_check_encapsulation_key(alg_params, encapsulation_key)) {
		status = PSA_ERROR_INVALID_ARGUMENT;
		goto exit;
	}

	if (IS_ENABLED(PSA_NEED_CRACEN_CTR_DRBG_DRIVER)) {
		/* FIPS 203, Algorithm 20 (ML-KEM.Encaps), step 1. */
		status = cracen_get_random(NULL, randomness_m, sizeof(randomness_m));
		if (status != PSA_SUCCESS) {
			goto exit;
		}
	} else {
		status = PSA_ERROR_NOT_SUPPORTED;
		goto exit;
	}

	/* FIPS 203, Algorithm 17 (ML-KEM.Encaps_internal) */
	/* Hashing encapulation key: pk_digest = H(ek) */
	const uint8_t *h_inputs[]      = {encapsulation_key};
	const size_t h_input_lengths[] = {alg_params->pk_size};

	status = hash_chunks(PSA_ALG_SHA3_256, h_inputs, h_input_lengths, ARRAY_SIZE(h_inputs),
			     pk_digest);
	if (status != PSA_SUCCESS) {
		goto exit;
	}

	/** Derive shared secret key and randomness:
	 * (K, r) = G(m || pk_digest)
	 */
	const uint8_t *g_inputs[] =      {randomness_m,         pk_digest};
	const size_t g_input_lengths[] = {sizeof(randomness_m), sizeof(pk_digest)};

	status = hash_chunks(PSA_ALG_SHA3_512, g_inputs, g_input_lengths, ARRAY_SIZE(g_inputs),
			     g_output);
	if (status != PSA_SUCCESS) {
		goto exit;
	}

	shared_secret_K = g_output;
	randomness_r = g_output + ML_KEM_SEED_HALF_SZ_BYTES;

	/* c = K-PKE.Encrypt(ek, m, r) */
	status = kpke_encrypt(alg_params, encapsulation_key, randomness_m, randomness_r,
			      ciphertext, NULL, NULL);
	if (status != PSA_SUCCESS) {
		goto exit;
	}

	memcpy(output_key, shared_secret_K, ML_KEM_SHARED_SECRET_SZ_BYTES);
	*output_key_length = ML_KEM_SHARED_SECRET_SZ_BYTES;
	*ciphertext_length = alg_params->ciphertext_size;

exit:
	safe_memzero(randomness_m, sizeof(randomness_m));
	safe_memzero(g_output, sizeof(g_output));
	safe_memzero(encapsulation_key_buf, sizeof(encapsulation_key_buf));
	return status;
}

psa_status_t cracen_ml_kem_decapsulate(const psa_key_attributes_t *attributes, const uint8_t *key,
				       size_t key_length, psa_algorithm_t alg,
				       const uint8_t *ciphertext, size_t ciphertext_length,
				       const psa_key_attributes_t *output_attributes,
				       uint8_t *output_key, size_t output_key_size,
				       size_t *output_key_length)
{
	psa_status_t status = PSA_ERROR_CORRUPTION_DETECTED;
	const ml_kem_params_t *alg_params;
	/* ek and dk_pke, both regenerated from the seed */
	uint8_t encapsulation_key_buf[ML_KEM_PK_MAX_SZ_BYTES] __aligned(4);
	uint8_t decapsulation_key_buf[ML_KEM_DK_PKE_MAX_SZ_BYTES] __aligned(4);
	/* m' */
	uint8_t message_m[ML_KEM_MSG_SZ_BYTES];
	uint8_t pk_digest[ML_KEM_PK_DIGEST_SZ_BYTES];
	/* K' and r' */
	const uint8_t *shared_secret_K;
	const uint8_t *randomness_r;
	uint8_t g_output[ML_KEM_G_OUTPUT_SZ_BYTES];
	/* K_bar, returned instead of K' when the ciphertext is rejected */
	uint8_t rejection_secret[ML_KEM_SHARED_SECRET_SZ_BYTES];
	/* z, the implicit rejection seed, is the second half of the key pair seed */
	const uint8_t *rejection_seed_z;
	uint8_t secret_cmp_res = 0;
	uint8_t secret_sel_mask;

	(void)output_attributes;

	alg_params = cracen_ml_kem_params_get(psa_get_key_bits(attributes));
	status = validate_parameter_set(attributes, alg, key_length, output_key_size, alg_params);
	if (status != PSA_SUCCESS) {
		return status;
	}

	if (psa_get_key_type(attributes) != PSA_KEY_TYPE_ML_KEM_KEY_PAIR) {
		return PSA_ERROR_NOT_SUPPORTED;
	}

	if (ciphertext_length != alg_params->ciphertext_size) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	/** Key pair is stored as the seed value (d || z),
	 *  so the encapsulation key must be regenerated.
	 *
	 *  Since they key is generated and not provided as input and taking into account that
	 *  this function is used by the decapulating party, checking of the decapsulation key
	 *  need not be performed (FIPS 203, section 7.3).
	 */
	status = kpke_keygen(alg_params, key, encapsulation_key_buf, decapsulation_key_buf);
	if (status != PSA_SUCCESS) {
		goto exit;
	}

	/* FIPS 203, Algorithm 18 (ML-KEM.Decaps_internal). */
	/* m' = K-PKE.Decrypt(dk_pke, c) */
	kpke_decrypt(alg_params, decapsulation_key_buf, ciphertext, message_m);

	/* Line 3: extracting hash of PKE encryption key */
	const uint8_t *h_inputs[] = {encapsulation_key_buf};
	size_t h_input_lengths[]  = {alg_params->pk_size};

	status = hash_chunks(PSA_ALG_SHA3_256, h_inputs, h_input_lengths, ARRAY_SIZE(h_inputs),
			     pk_digest);
	if (status != PSA_SUCCESS) {
		goto exit;
	}

	/* Line 6: (K', r') = G(m' || h) */
	const uint8_t *g_inputs[] =	 {message_m,	     pk_digest};
	const size_t g_input_lengths[] = {sizeof(message_m), sizeof(pk_digest)};

	status = hash_chunks(PSA_ALG_SHA3_512, g_inputs, g_input_lengths, ARRAY_SIZE(g_inputs),
			     g_output);
	if (status != PSA_SUCCESS) {
		goto exit;
	}

	shared_secret_K = g_output;
	randomness_r = g_output + ML_KEM_SEED_HALF_SZ_BYTES;

	/* K_bar = J(z || c) */
	rejection_seed_z = key + ML_KEM_SEED_HALF_SZ_BYTES;

	const uint8_t *j_inputs[] = {rejection_seed_z,          ciphertext};
	size_t j_input_lengths[]  = {ML_KEM_SEED_HALF_SZ_BYTES, ciphertext_length};

	status = cracen_pqc_xof_compute(PSA_ALG_SHAKE256, j_inputs, j_input_lengths,
					ARRAY_SIZE(j_inputs), rejection_secret,
					sizeof(rejection_secret));
	if (status != PSA_SUCCESS) {
		goto exit;
	}

	/** c' = K-PKE.Encrypt(ek_pke, m', r').
	 *  Note: The whole c' is not stored, it is instead compared with c in produced chunks.
	 */
	status = kpke_encrypt(alg_params, encapsulation_key_buf, message_m, randomness_r,
			      NULL, ciphertext, &secret_cmp_res);
	if (status != PSA_SUCCESS) {
		goto exit;
	}

	/** Implicit rejection: a ciphertext that does not re-encrypt to itself yields
	 *  K_bar instead of K', without revealing which of the two was returned.
	 */
	secret_cmp_res = value_barrier_u8(secret_cmp_res);

	/* Spread any set bit of diff over the whole mask: for a non-zero diff either
	 * diff or its two's complement has the most significant bit set.
	 */
	secret_sel_mask = 0u - (uint32_t)((secret_cmp_res | (uint8_t)(0u - secret_cmp_res)) >> 7);
	secret_sel_mask = value_barrier_u8(secret_sel_mask);
	constant_mask_select_bin(secret_sel_mask, rejection_secret, shared_secret_K, output_key,
				 ML_KEM_SHARED_SECRET_SZ_BYTES);

	*output_key_length = ML_KEM_SHARED_SECRET_SZ_BYTES;

exit:
	safe_memzero(encapsulation_key_buf, sizeof(encapsulation_key_buf));
	safe_memzero(decapsulation_key_buf, sizeof(decapsulation_key_buf));
	safe_memzero(message_m, sizeof(message_m));
	safe_memzero(pk_digest, sizeof(pk_digest));
	safe_memzero(g_output, sizeof(g_output));
	safe_memzero(rejection_secret, sizeof(rejection_secret));
	safe_memzero(&secret_cmp_res, sizeof(secret_cmp_res));
	safe_memzero(&secret_sel_mask, sizeof(secret_sel_mask));
	return status;
}
