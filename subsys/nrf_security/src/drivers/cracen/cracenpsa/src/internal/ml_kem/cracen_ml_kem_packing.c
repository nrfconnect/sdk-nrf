/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include "cracen_ml_kem_internal.h"
#include "cracen_ml_kem_packing.h"

#include <cracen/common.h>
#include <internal/pqc/cracen_pqc_bits.h>

/** ByteEncode_12 and ByteDecode_12 (FIPS 203, Algorithms 5 and 6, with d = 12)
 *  work on groups of 8 coefficients, which are 96 bits, which is 3 little-endian
 *  32-bit words.
 */
#define ML_KEM_PACK12_GROUP_COEFFS 8
#define ML_KEM_PACK12_GROUP_BYTES  12

/** Division by q, expressed as a multiplication by ceil(2^33 / q) followed by a
 *  shift, inspired by way mlkem-native implementation for Compress_d, where
 *  d = 11 (which is the maximum possible value).
 *
 *  A hardware divide instruction is not used on purpose: UDIV on Cortex-M33
 *  terminates early, so this might violate constant time execution requirement.
 */
#define ML_KEM_Q_RECIPROCAL	  2580335u /* round(2^33 / ML_KEM_PRIME_NUM) */
#define ML_KEM_Q_RECIPROCAL_SHIFT 33
#define ML_KEM_HALF_PRIMENUM	  1664 /* ML_KEM_PRIME_NUM / 2 */

/* Maps a coefficient in (-q, q) to its representative in [0, q). */
static uint16_t to_positive(int16_t coeff)
{
	return (uint16_t)(coeff + (ML_KEM_PRIME_NUM & (coeff >> 15)));
}

/* Compress_d: round(2^d / q * x) mod 2^d, round to the nearest integer. */
static uint32_t compress(int16_t coeff, uint8_t d)
{
	uint32_t numerator = ((uint32_t)to_positive(coeff) << d) + ML_KEM_HALF_PRIMENUM;
	uint32_t quotient = (uint32_t)(((uint64_t)numerator * ML_KEM_Q_RECIPROCAL) >>
				       ML_KEM_Q_RECIPROCAL_SHIFT);

	return quotient & ((1u << d) - 1u);
}

/* Decompress_d: round(q / 2^d * y), round to the nearest integer. */
static int16_t decompress(uint32_t y, uint8_t d)
{
	return (int16_t)((y * ML_KEM_PRIME_NUM + (1u << (d - 1))) >> d);
}

void cracen_ml_kem_poly_pack(const ml_kem_poly_t *poly, uint8_t *out)
{
	for (uint32_t i = 0; i < ML_KEM_POLY_COEFFS_COUNT / ML_KEM_PACK12_GROUP_COEFFS; i++) {
		const int16_t *c = &poly->coeffs[ML_KEM_PACK12_GROUP_COEFFS * i];
		uint8_t *o = &out[ML_KEM_PACK12_GROUP_BYTES * i];
		uint32_t c0 = to_positive(c[0]);
		uint32_t c1 = to_positive(c[1]);
		uint32_t c2 = to_positive(c[2]);
		uint32_t c3 = to_positive(c[3]);
		uint32_t c4 = to_positive(c[4]);
		uint32_t c5 = to_positive(c[5]);
		uint32_t c6 = to_positive(c[6]);
		uint32_t c7 = to_positive(c[7]);

		cracen_put_le32(c0 | (c1 << 12) | (c2 << 24), &o[0]);
		cracen_put_le32((c2 >> 8) | (c3 << 4) | (c4 << 16) | (c5 << 28), &o[4]);
		cracen_put_le32((c5 >> 4) | (c6 << 8) | (c7 << 20), &o[8]);
	}
}

void cracen_ml_kem_poly_unpack(const uint8_t *in, ml_kem_poly_t *poly)
{
	for (uint32_t i = 0; i < ML_KEM_POLY_COEFFS_COUNT / ML_KEM_PACK12_GROUP_COEFFS; i++) {
		const uint8_t *p = &in[ML_KEM_PACK12_GROUP_BYTES * i];
		uint32_t *c = &poly->pairs[ML_KEM_PACK12_GROUP_COEFFS / 2 * i];
		uint32_t w0 = cracen_get_le32(&p[0]);
		uint32_t w1 = cracen_get_le32(&p[4]);
		uint32_t w2 = cracen_get_le32(&p[8]);

		/* Two 12-bit coefficients per pair, in [0, 4095]. */
		c[0] = (w0 & 0xFFFu) | (((w0 >> 12) & 0xFFFu) << 16);
		c[1] = ((w0 >> 24) | ((w1 & 0xFu) << 8)) | (((w1 >> 4) & 0xFFFu) << 16);
		c[2] = ((w1 >> 16) & 0xFFFu) | (((w1 >> 28) | ((w2 & 0xFFu) << 4)) << 16);
		c[3] = ((w2 >> 8) & 0xFFFu) | ((w2 >> 20) << 16);
	}
}

void cracen_ml_kem_poly_compress_encode(const ml_kem_poly_t *poly, uint8_t d, uint8_t *out)
{
	struct pqc_bit_writer w = {.next = out, .acc = 0, .acc_bits = 0};

	for (uint32_t i = 0; i < ML_KEM_POLY_COEFFS_COUNT; i++) {
		cracen_pqc_write_bits(&w, compress(poly->coeffs[i], d), d);
	}
}

void cracen_ml_kem_poly_decode_decompress(const uint8_t *in, uint8_t d, ml_kem_poly_t *poly)
{
	struct pqc_bit_reader r = {.next = in, .acc = 0, .acc_bits = 0};

	for (uint32_t i = 0; i < ML_KEM_POLY_COEFFS_COUNT; i++) {
		poly->coeffs[i] = decompress(cracen_pqc_read_bits(&r, d), d);
	}
}
