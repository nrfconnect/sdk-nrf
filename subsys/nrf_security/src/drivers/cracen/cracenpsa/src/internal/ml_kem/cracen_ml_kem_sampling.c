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
#include <string.h>
#include <zephyr/sys/util.h>

#define ML_KEM_XOF_BLOCK_SZ_BYTES	CONFIG_CRACEN_XOF_OUT_POOL_BUF_SIZE

/* The number of bytes reqired by a single iteration of the rejection loop. */
#define ML_KEM_XOF_BYTES_PER_SQUEEZE	3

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

psa_status_t cracen_ml_kem_sample_ntt(const uint8_t *rho, uint8_t index0, uint8_t index1,
				      ml_kem_poly_t *out)
{
	cracen_xof_operation_t operation;
	psa_status_t status;
	uint8_t seed[ML_KEM_XOF_SEED_SZ_BYTES];
	uint8_t bytes[ML_KEM_XOF_BYTES_PER_SQUEEZE * ML_KEM_XOF_BLOCK_SZ_BYTES];
	size_t available = sizeof(bytes);
	size_t pos = 0;
	uint32_t j = 0;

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

	while (j < ML_KEM_POLY_COEFFS_COUNT) {
		/* FIPS 203, Algorithm 7: three bytes carry two 12-bit candidates. */
		uint32_t d1;
		uint32_t d2;

		if (pos == available) {
			/* Rejections exhausted the buffer: squeeze one more block. */
			available = sizeof(bytes);
			status = cracen_xof_output(&operation, bytes, available);
			if (status != PSA_SUCCESS) {
				goto exit;
			}
			pos = 0;
		}

		d1 = bytes[pos] + 256u * ((uint32_t)bytes[pos + 1] & 0x0Fu);
		d2 = ((uint32_t)bytes[pos + 1] >> 4) + 16u * bytes[pos + 2];
		pos += ML_KEM_XOF_BYTES_PER_SQUEEZE;

		if (d1 < ML_KEM_PRIME_NUM) {
			out->coeffs[j] = (int16_t)d1;
			j++;
		}

		if (d2 < ML_KEM_PRIME_NUM && j < ML_KEM_POLY_COEFFS_COUNT) {
			out->coeffs[j] = (int16_t)d2;
			j++;
		}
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
