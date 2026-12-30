/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include "cracen_ml_kem_internal.h"
#include "cracen_ml_kem_poly.h"

#include <stdbool.h>
#include <zephyr/toolchain.h>

/** The arithmetic below works on pairs of coefficients (ml_kem_poly_t.pairs)
 *  so two int16_t lanes in one 32-bit word, lane 0 in bits 15...0.
 */
#if    (defined(__GNUC__) || defined(__clang__)) && \
	defined(__ARM_ARCH) && (__ARM_ARCH >= 7) && \
	defined(__ARM_FEATURE_DSP) && defined(__ARM_FEATURE_SIMD32)
#include <cmsis_compiler.h>
#define ML_KEM_POLY_USE_DSP
#endif

_Static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__,
	       "ml_kem_poly_t.pairs keeps coeffs[2 * i] in the low half of a word");

/* q^(-1) mod 2^16, used by the Montgomery reduction. The value is 62209, given
 * here as its int16_t representative.
 */
#define ML_KEM_QINV_NEG		3327
/* round(2^26 / q), used by the Barrett reduction */
#define ML_KEM_BARRETT_V	20159
/* (128^(-1) * R^2) mod q, the final scaling of the inverse NTT */
#define ML_KEM_INV_128_R2	1441
/* R^2 mod q = 2^32 mod q, converts a plain value into the Montgomery domain */
#define ML_KEM_R2		1353
/* zetas[1] * R^(-1) * ML_KEM_INV_128_R2 mod q,
 * the zeta of the last inverse NTT layer merged with the final scaling
 */
#define ML_KEM_INV_128_R2_ZETA1 1397

/* zeta[k] * R mod q, i.e. zetas[k] = 17^brv(k) * 2^16 mod q, with the signed
 * representative closest to 0 (FIPS 203, Section 4.3).
 * Pre-scaling by R lets the transforms multiply by a zeta with
 * a single montgomery_reduce() call.
 */
static const int16_t zetas[ML_KEM_POLY_COEFFS_COUNT / 2] = {
	-1044, -758, -359, -1517, 1493, 1422, 287, 202,
	-171, 622, 1577, 182, 962, -1202, -1474, 1468,
	573, -1325, 264, 383, -829, 1458, -1602, -130,
	-681, 1017, 732, 608, -1542, 411, -205, -1571,
	1223, 652, -552, 1015, -1293, 1491, -282, -1544,
	516, -8, -320, -666, -1618, -1162, 126, 1469,
	-853, -90, -271, 830, 107, -1421, -247, -951,
	-398, 961, -1508, -725, 448, -1065, 677, -1275,
	-1103, 430, 555, 843, -1251, 871, 1550, 105,
	422, 587, 177, -235, -291, -460, 1574, 1653,
	-246, 778, 1159, -147, -777, 1483, -602, 1119,
	-1590, 644, -872, 349, 418, 329, -156, -75,
	817, 1097, 603, 610, 1322, -1285, -1465, 384,
	-1215, -136, 1218, -1335, -874, 220, -1187, -1659,
	-1185, -1530, -1278, 794, -1510, -854, -870, 478,
	-108, -308, 996, 991, 958, -1460, 1522, 1628,
};

/* Data lane 0 of the SIMD instruction */
static ALWAYS_INLINE int32_t lane0(uint32_t w)
{
	return (int16_t)(w & 0xFFFFu);
}

/* Data lane 1 of the SIMD instruction */
static ALWAYS_INLINE __maybe_unused int32_t lane1(uint32_t w)
{
	return (int16_t)(w >> 16);
}

static ALWAYS_INLINE uint32_t make_pair(int32_t lo, int32_t hi)
{
	return (uint32_t)(uint16_t)lo | ((uint32_t)(uint16_t)hi << 16);
}

static ALWAYS_INLINE uint32_t pair_of_high_halves(int32_t lo, int32_t hi)
{
	return ((uint32_t)hi & 0xFFFF0000u) | ((uint32_t)lo >> 16);
}

/** Lane-wise a - b, wrapping to 16 bits.
 *  Note: the caller must keep the lanes in range.
 */
static ALWAYS_INLINE uint32_t pair_add(uint32_t a, uint32_t b)
{
#if defined(ML_KEM_POLY_USE_DSP)
	return (uint32_t)__sadd16((int16x2_t)a, (int16x2_t)b);
#else
	return make_pair(lane0(a) + lane0(b), lane1(a) + lane1(b));
#endif /* ML_KEM_POLY_USE_DSP */
}

/** Lane-wise a + bb, wrapping to 16 bits.
 *  Note: the caller must keep the lanes in range.
 */
static ALWAYS_INLINE uint32_t pair_sub(uint32_t a, uint32_t b)
{
#if defined(ML_KEM_POLY_USE_DSP)
	return (uint32_t)__ssub16((int16x2_t)a, (int16x2_t)b);
#else
	return make_pair(lane0(a) - lane0(b), lane1(a) - lane1(b));
#endif /* ML_KEM_POLY_USE_DSP */
}

/* Multiply-accumulate bottom halfwords */
static ALWAYS_INLINE int32_t mac_bb(uint32_t a, uint32_t b, int32_t acc)
{
#if defined(ML_KEM_POLY_USE_DSP)
	return __smlabb((int32_t)a, (int32_t)b, acc);
#else
	return lane0(a) * lane0(b) + acc;
#endif /* ML_KEM_POLY_USE_DSP */
}

/* Multiply-accumulate top halfword with bottom halfword */
static ALWAYS_INLINE int32_t mac_tb(uint32_t a, uint32_t b, int32_t acc)
{
#if defined(ML_KEM_POLY_USE_DSP)
	return __smlatb((int32_t)a, (int32_t)b, acc);
#else
	return lane1(a) * lane0(b) + acc;
#endif /* ML_KEM_POLY_USE_DSP */
}

/* Multiply-accumulate top halfwords */
static ALWAYS_INLINE int32_t mac_tt(uint32_t a, uint32_t b, int32_t acc)
{
#if defined(ML_KEM_POLY_USE_DSP)
	return __smlatt((int32_t)a, (int32_t)b, acc);
#else
	return lane1(a) * lane1(b) + acc;
#endif /* ML_KEM_POLY_USE_DSP */
}

static ALWAYS_INLINE int32_t mac_cross(uint32_t a, uint32_t b, int32_t acc)
{
#if defined(ML_KEM_POLY_USE_DSP)
	return __smladx((int32_t)a, (int32_t)b, acc);
#else
	return lane0(a) * lane1(b) + lane1(a) * lane0(b) + acc;
#endif /* ML_KEM_POLY_USE_DSP */
}

/* Montgomery reduction, for |a| < 2^15 * q */
static ALWAYS_INLINE int32_t montgomery_high(int32_t a)
{
	int32_t t = lane0((uint32_t)a) * ML_KEM_QINV_NEG;

	return mac_bb((uint32_t)t, ML_KEM_PRIME_NUM, a);
}

static ALWAYS_INLINE uint32_t pair_montgomery_mul(uint32_t a, int16_t zeta)
{
	uint32_t z = (uint32_t)(int32_t)zeta;

	return pair_of_high_halves(montgomery_high(mac_bb(a, z, 0)),
				   montgomery_high(mac_tb(a, z, 0)));
}

/* Barrett reduction of both lanes, from any int16_t to (-q, q). */
static ALWAYS_INLINE uint32_t pair_barrett_reduce(uint32_t a)
{
	int32_t t0 = mac_bb(a, ML_KEM_BARRETT_V, 1 << 25) >> 26;
	int32_t t1 = mac_tb(a, ML_KEM_BARRETT_V, 1 << 25) >> 26;

	return pair_sub(a, make_pair(t0 * ML_KEM_PRIME_NUM, t1 * ML_KEM_PRIME_NUM));
}

void cracen_ml_kem_ntt(ml_kem_poly_t *poly)
{
	uint32_t *w = poly->pairs;
	uint32_t k = 1;

	/* The first six layers.
	 * Note: len counts pairs, from 64 (128 coefficients) down to 2 (4 coefficients).
	 */
	for (uint32_t len = ML_KEM_POLY_COEFFS_COUNT / 4; len >= 2; len >>= 1) {
		for (uint32_t start = 0; start < ML_KEM_POLY_COEFFS_COUNT / 2; start += 2 * len) {
			int16_t zeta = zetas[k++];

			for (uint32_t j = start; j < start + len; j++) {
				uint32_t t = pair_montgomery_mul(w[j + len], zeta);

				/** Lazy reduction: |t| < q, so each of the seven stages
				 *  grows the coefficient bound by at most q. With
				 *  |input| < q the output stays below 8q since NTT for ML-KEM
				 *  has seven layers: 8 * 3329 = 26632 < 32767
				 *  (so no lane overflows int16).
				 */
				w[j + len] = pair_sub(w[j], t);
				w[j] = pair_add(w[j], t);
			}
		}
	}

	/* The last layermerged with the final reduction to (-q, q). */
	for (uint32_t j = 0; j < ML_KEM_POLY_COEFFS_COUNT / 2; j += 2) {
		int16_t zeta = zetas[k++];
		uint32_t t = pair_montgomery_mul(w[j + 1], zeta);

		w[j + 1] = pair_barrett_reduce(pair_sub(w[j], t));
		w[j] = pair_barrett_reduce(pair_add(w[j], t));
	}
}

/** One layer of the inverse NTT (FIPS 203, Algorithm 10, lines 5...10), @p len in pairs,
 * with the sums reduced only if requested explicitly (with @p reduce).
 */
static ALWAYS_INLINE void invntt_layer(uint32_t *w, uint32_t len, uint32_t *k, bool reduce)
{
	for (uint32_t start = 0; start < ML_KEM_POLY_COEFFS_COUNT / 2; start += 2 * len) {
		int16_t zeta = zetas[(*k)--];

		for (uint32_t j = start; j < start + len; j++) {
			uint32_t t = w[j];
			uint32_t u = w[j + len];
			uint32_t sum = pair_add(t, u);

			/* A sum at most doubles per layer, so reducing it before it can
			 * exceed the int16_t range.
			 */
			w[j] = reduce ? pair_barrett_reduce(sum) : sum;
			w[j + len] = pair_montgomery_mul(pair_sub(u, t), zeta);
		}
	}
}

void cracen_ml_kem_ntt_inversed(ml_kem_poly_t *poly)
{
	uint32_t *w = poly->pairs;
	uint32_t k = (ML_KEM_POLY_COEFFS_COUNT / 2) - 1;
	const size_t last_lyr_len = ML_KEM_POLY_COEFFS_COUNT / 4;

	/** Lazy reduction.
	 *  With inputs in (-q, q), a sum grows by a factor of at most
	 *  two per layer while a difference is brought back to (-q, q) by its
	 *  Montgomery multiplication. Three layers keep the sums below 8q = 26632,
	 *  within int16_t, so they are reduced on the third and the sixth layer only.
	 *  The sums and differences of the last layer stay below 2q.
	 */
	invntt_layer(w, 1, &k, false);
	invntt_layer(w, 2, &k, false);
	invntt_layer(w, 4, &k, true);
	invntt_layer(w, 8, &k, false);
	invntt_layer(w, 16, &k, false);
	invntt_layer(w, 32, &k, true);

	/** The last layer (len = 128 coefficients, zeta = zetas[1]) is merged with the final
	 *  scaling by 128^(-1) * R^2.
	 */
	for (uint32_t j = 0; j < last_lyr_len; j++) {
		uint32_t t = w[j];
		uint32_t u = w[j + last_lyr_len];

		w[j] = pair_montgomery_mul(pair_add(t, u), ML_KEM_INV_128_R2);
		w[j + last_lyr_len] = pair_montgomery_mul(pair_sub(u, t), ML_KEM_INV_128_R2_ZETA1);
	}
}

void cracen_ml_kem_poly_gamma_prod_compute(ml_kem_poly_gamma_prod_t *cache, const ml_kem_poly_t *b)
{
	for (uint32_t i = 0; i < ML_KEM_POLY_COEFFS_COUNT / 4; i++) {
		/* gamma = zeta^(2 BitRev7(i) + 1) = +/- zetas[64 + i], times R
		 * (FIPS 203, Section 4.3.1).
		 * The Montgomery reduction removes the R.
		 */
		int32_t zeta = zetas[(ML_KEM_POLY_COEFFS_COUNT / 4) + i];

		cache->pairs[i] =
			pair_of_high_halves(montgomery_high(mac_tb(b->pairs[2 * i],
								   (uint32_t)zeta, 0)),
					    montgomery_high(mac_tb(b->pairs[2 * i + 1],
								   (uint32_t)-zeta, 0)));
	}
}

/** BaseCaseMultiply (FIPS 203, Algorithm 12) of two pairs of coefficient pairs, without
 *  the reductions: c0 = a0 * b0 + a1 * (b1 * gamma), c1 = a0 * b1 + a1 * b0, where b1 * gamma
 *  is lane 0 of the cache word for the first pair and lane 1 for the second one.
 *  @p first is a constant in each of the two inlined copies.
 */
void cracen_ml_kem_poly_mult_acc_ntt(ml_kem_poly_acc_t *acc, const ml_kem_poly_t *a,
				     const ml_kem_poly_t *b,
				     const ml_kem_poly_gamma_prod_t *b_cache,
				     bool first)
{
	for (uint32_t i = 0; i < ML_KEM_POLY_COEFFS_COUNT / 4; i++) {
		uint32_t a_0 = a->pairs[2 * i];
		uint32_t a_1 = a->pairs[2 * i + 1];
		uint32_t b_0 = b->pairs[2 * i];
		uint32_t b_1 = b->pairs[2 * i + 1];
		uint32_t g = b_cache->pairs[i];
		int32_t *c = &acc->coeffs[4 * i];

		c[0] = mac_tb(a_0, g, mac_bb(a_0, b_0, first ? 0 : c[0]));
		c[1] = mac_cross(a_0, b_0, first ? 0 : c[1]);
		c[2] = mac_tt(a_1, g, mac_bb(a_1, b_1, first ? 0 : c[2]));
		c[3] = mac_cross(a_1, b_1, first ? 0 : c[3]);
	}
}

void cracen_ml_kem_poly_acc_reduce(ml_kem_poly_t *out, const ml_kem_poly_acc_t *acc)
{
	for (uint32_t i = 0; i < ML_KEM_POLY_COEFFS_COUNT / 2; i++) {
		out->pairs[i] = pair_of_high_halves(montgomery_high(acc->coeffs[2 * i]),
						    montgomery_high(acc->coeffs[2 * i + 1]));
	}
}

void cracen_ml_kem_add(ml_kem_poly_t *out, const ml_kem_poly_t *a, const ml_kem_poly_t *b)
{
	for (uint32_t i = 0; i < ML_KEM_POLY_COEFFS_COUNT / 2; i++) {
		out->pairs[i] = pair_add(a->pairs[i], b->pairs[i]);
	}
}

void cracen_ml_kem_subtract(ml_kem_poly_t *out, const ml_kem_poly_t *a, const ml_kem_poly_t *b)
{
	for (uint32_t i = 0; i < ML_KEM_POLY_COEFFS_COUNT / 2; i++) {
		out->pairs[i] = pair_sub(a->pairs[i], b->pairs[i]);
	}
}

void cracen_ml_kem_reduce(ml_kem_poly_t *poly)
{
	for (uint32_t i = 0; i < ML_KEM_POLY_COEFFS_COUNT / 2; i++) {
		poly->pairs[i] = pair_barrett_reduce(poly->pairs[i]);
	}
}

void cracen_ml_kem_to_montgomery(ml_kem_poly_t *poly)
{
	for (uint32_t i = 0; i < ML_KEM_POLY_COEFFS_COUNT / 2; i++) {
		poly->pairs[i] = pair_montgomery_mul(poly->pairs[i], ML_KEM_R2);
	}
}
