/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include "cracen_ml_kem_internal.h"
#include "cracen_ml_kem_sampling.h"

#include <internal/pqc/cracen_pqc_xof.h>
#include <cracen_psa_primitives.h>
#include <cracen_psa_xof.h>
#include <cracen/common.h>
#include <nrf_security_mem_helpers.h>
#include <stdbool.h>
#include <string.h>
#include <zephyr/sys/util.h>
#include <zephyr/toolchain.h>

#define ML_KEM_XOF_BLOCK_SZ_BYTES	CONFIG_CRACEN_XOF_OUT_POOL_BUF_SIZE

/* The XOF output is squeezed in ML_KEM_XOF_BYTES_PER_SQUEEZE blocks at a time. */
#define ML_KEM_XOF_BYTES_PER_SQUEEZE	3

#define ML_KEM_XOF_BYTES_PER_GROUP	12
#define ML_KEM_XOF_CANDIDATES_PER_GROUP	8

/* The eta values of the parameter sets (FIPS 203, Table 2). The largest one
 * bounds the PRF output (64 * eta bytes).
 */
#define ML_KEM_ETA_2			2
#define ML_KEM_ETA_MAX			3

/* Bit masks selecting every second (eta = 2) or every third (eta = 3) bit. */
#define ML_KEM_CBD2_MASK		0x55555555u
#define ML_KEM_CBD3_MASK		0x00249249u

/* FIPS203, Section 4.1: PRF_eta returns (64*eta)-byte output. */
#define ML_KEM_MAX_PRF_OUT_SZ_BYTES	(64u * ML_KEM_ETA_MAX)

/* The XOF seed of SampleNTT: rho || i || j */
#define ML_KEM_XOF_SEED_SZ_BYTES	(ML_KEM_SEED_HALF_SZ_BYTES + 2)

/* The PRF seed of SamplePolyCBD: sigma || nonce */
#define ML_KEM_PRF_SEED_SZ_BYTES	(ML_KEM_SEED_HALF_SZ_BYTES + 1)

/** Stores one SampleNTT candidate d if it is below q (FIPS 203, Algorithm 7, lines 8...15).
 *
 *  With @p room (at least 8 free coefficients for the 8 candidates of a group) the candidate
 *  is stored in any case and kept by incrementing @p j; the next candidate then overwrites a
 *  rejected one.
 */
static ALWAYS_INLINE void sample_ntt_keep(ml_kem_poly_t *out, uint32_t *j, uint32_t d, bool room)
{
	if (room) {
		out->coeffs[*j] = (int16_t)d;
		*j += (d < ML_KEM_PRIME_NUM) ? 1 : 0;
	} else if (d < ML_KEM_PRIME_NUM && *j < ML_KEM_POLY_COEFFS_COUNT) {
		out->coeffs[*j] = (int16_t)d;
		*j += 1;
	}
}

/* Parses 12 bytes of XOF output into eight 12-bit candidates
 * (FIPS 203, Algorithm 7, lines 5 and 6 for four consecutive groups of three bytes).
 */
static ALWAYS_INLINE void sample_ntt_group(ml_kem_poly_t *out, uint32_t *j, const uint8_t *bytes,
					   bool room)
{
	uint32_t w0 = cracen_get_le32(&bytes[0]);
	uint32_t w1 = cracen_get_le32(&bytes[4]);
	uint32_t w2 = cracen_get_le32(&bytes[8]);

	sample_ntt_keep(out, j, w0 & 0xFFFu, room);
	sample_ntt_keep(out, j, (w0 >> 12) & 0xFFFu, room);
	sample_ntt_keep(out, j, (w0 >> 24) | ((w1 & 0xFu) << 8), room);
	sample_ntt_keep(out, j, (w1 >> 4) & 0xFFFu, room);
	sample_ntt_keep(out, j, (w1 >> 16) & 0xFFFu, room);
	sample_ntt_keep(out, j, (w1 >> 28) | ((w2 & 0xFFu) << 4), room);
	sample_ntt_keep(out, j, (w2 >> 8) & 0xFFFu, room);
	sample_ntt_keep(out, j, w2 >> 20, room);
}

psa_status_t cracen_ml_kem_sample_ntt(const uint8_t *rho, uint8_t index0, uint8_t index1,
				      ml_kem_poly_t *out)
{
	cracen_xof_operation_t operation;
	psa_status_t status;
	uint8_t seed[ML_KEM_XOF_SEED_SZ_BYTES];
	uint8_t bytes[ML_KEM_XOF_BYTES_PER_SQUEEZE * ML_KEM_XOF_BLOCK_SZ_BYTES] __aligned(4);
	size_t available = sizeof(bytes);
	size_t pos = 0;
	uint32_t j = 0;
	bool room;

	_Static_assert(sizeof(bytes) % ML_KEM_XOF_BYTES_PER_GROUP == 0,
		       "The XOF output is parsed in groups of 12 bytes");

	memcpy(seed, rho, ML_KEM_SEED_HALF_SZ_BYTES);
	seed[ML_KEM_SEED_HALF_SZ_BYTES] = index0;
	seed[ML_KEM_SEED_HALF_SZ_BYTES + 1] = index1;

	status = cracen_xof_setup(&operation, PSA_ALG_SHAKE128);
	if (status != PSA_SUCCESS) {
		return status;
	}

	status = cracen_xof_update(&operation, seed, sizeof(seed));
	if (status != PSA_SUCCESS) {
		goto exit;
	}

	status = cracen_xof_output(&operation, bytes, available);
	if (status != PSA_SUCCESS) {
		goto exit;
	}

	/* FIPS 203, Algorithm 7, eight candidates at a time. */
	while (j < ML_KEM_POLY_COEFFS_COUNT) {
		if (pos == available) {
			/* Rejections exhausted the buffer: squeeze one more block. */
			available = sizeof(bytes);
			status = cracen_xof_output(&operation, bytes, available);
			if (status != PSA_SUCCESS) {
				goto exit;
			}
			pos = 0;
		}

		room = (j <= ML_KEM_POLY_COEFFS_COUNT - ML_KEM_XOF_CANDIDATES_PER_GROUP);

		sample_ntt_group(out, &j, &bytes[pos], room);
		pos += ML_KEM_XOF_BYTES_PER_GROUP;
	}

exit:
	/* Note: no need to clear XOF output (bytes array) as it contains intermediate data used
	 * to compute public matrix A_hat from the public seed rho.
	 * Rationale: FIPS 203, Section 3.3.
	 */
	(void)cracen_xof_abort(&operation);
	return status;
}

/* FIPS 203, Algorithm 8 for eta = 2. */
static void cbd2(const uint8_t *buf, ml_kem_poly_t *out)
{
	for (uint32_t i = 0; i < ML_KEM_POLY_COEFFS_COUNT / 8; i++) {
		uint32_t t = cracen_get_le32(&buf[4 * i]);
		uint32_t d = (t & ML_KEM_CBD2_MASK) + ((t >> 1) & ML_KEM_CBD2_MASK);

		for (uint32_t j = 0; j < 8; j++) {
			int16_t x = (d >> (4 * j)) & 0x3u;
			int16_t y = (d >> (4 * j + 2)) & 0x3u;

			out->coeffs[8 * i + j] = x - y;
		}
	}
}

/* FIPS 203, Algorithm 8 for eta = 3. */
static void cbd3(const uint8_t *buf, ml_kem_poly_t *out)
{
	for (uint32_t i = 0; i < ML_KEM_POLY_COEFFS_COUNT / 4; i++) {
		uint32_t t = (uint32_t)buf[3 * i] |
			      ((uint32_t)buf[3 * i + 1] << 8) |
			      ((uint32_t)buf[3 * i + 2] << 16);
		uint32_t d = (t & ML_KEM_CBD3_MASK) + ((t >> 1) & ML_KEM_CBD3_MASK) +
			     ((t >> 2) & ML_KEM_CBD3_MASK);

		for (uint32_t j = 0; j < 4; j++) {
			int16_t x = (d >> (6 * j)) & 0x7u;
			int16_t y = (d >> (6 * j + 3)) & 0x7u;

			out->coeffs[4 * i + j] = x - y;
		}
	}
}

psa_status_t cracen_ml_kem_sample_poly_cbd(const uint8_t *seed, uint8_t nonce, uint8_t eta,
					   ml_kem_poly_t *out)
{
	psa_status_t status = PSA_ERROR_CORRUPTION_DETECTED;
	uint8_t prf_seed[ML_KEM_PRF_SEED_SZ_BYTES];
	uint8_t prf_out_bytes[ML_KEM_MAX_PRF_OUT_SZ_BYTES];
	size_t prf_out_bytes_len = 64u * eta;

	if (eta != ML_KEM_ETA_2 && eta != ML_KEM_ETA_MAX) {
		return PSA_ERROR_NOT_SUPPORTED;
	}

	memcpy(prf_seed, seed, ML_KEM_SEED_HALF_SZ_BYTES);
	prf_seed[ML_KEM_SEED_HALF_SZ_BYTES] = nonce;

	const uint8_t *const prf_chunks[] = {prf_seed};
	const size_t prf_chunk_lengths[]  = {sizeof(prf_seed)};

	status = cracen_pqc_xof_compute(PSA_ALG_SHAKE256,
					prf_chunks, prf_chunk_lengths, ARRAY_SIZE(prf_chunks),
					prf_out_bytes, prf_out_bytes_len);
	if (status != PSA_SUCCESS) {
		goto exit;
	}

	/** FIPS 203, Algorithm 8: two sums of eta consecutive bits each. Their
	 *  difference lies in [-eta, eta], which is already a signed
	 *  representative of (x - y) mod q; the canonical form is produced when
	 *  the coefficient is encoded or compressed (e.g. by calling cracen_ml_kem_ntt()).
	 *  eta is a parameter of the set, so this branch does not depend on secret data.
	 */
	if (eta == ML_KEM_ETA_2) {
		cbd2(prf_out_bytes, out);
	} else {
		cbd3(prf_out_bytes, out);
	}

exit:
	safe_memzero(prf_out_bytes, sizeof(prf_out_bytes));
	safe_memzero(prf_seed, sizeof(prf_seed));
	return status;
}
