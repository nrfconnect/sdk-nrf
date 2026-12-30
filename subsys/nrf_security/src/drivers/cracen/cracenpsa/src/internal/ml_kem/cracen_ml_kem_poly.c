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

#define ML_KEM_PL_ONE		  1290167
/* c = 128^(-1) * R mod q = 512 */
#define ML_KEM_PL_INV_128_R	  660565712
/* c = zeta^BitRev7(1) * 128^(-1) * R mod q = 3063 */
#define ML_KEM_PL_INV_128_R_ZETA1 (-343184530)
/* c = R mod q = 2285, cancels the R^(-1) */
#define ML_KEM_PL_R		  (-1346934772)

/* c = zeta^BitRev7(k) = 17^BitRev7(k) mod q (FIPS 203, Section 4.3), in the
 * form of pair_plantard_mul().
 */
static const int32_t zetas[ML_KEM_POLY_COEFFS_COUNT / 2] = {
	1290167, -2064267850, -966335387, -51606696,
	-886345008, 812805466, -1847519726, 1094061961,
	1370157786, -1819136043, 249002309, 1028263423,
	-700560902, -89021551, 734105254, -2042335004,
	381889552, -1137927652, 1727534157, 1904287092,
	-365117376, 72249375, -1404992306, 1719793153,
	1839778722, -1593356747, 690239562, -576704831,
	-1207596692, -580575333, -1748176836, 1059227441,
	372858380, 427045412, -98052723, -2029433330,
	1544330385, -1322421592, -1357256112, -1643673276,
	838608814, -1744306333, -1052776604, 815385801,
	-598637677, 42575524, 1703020976, -1824296713,
	-1303069080, 1851390228, 1041165097, 583155668,
	1855260730, -594767174, 1979116801, -1195985186,
	-879894171, -918599193, 1910737929, 836028479,
	-1103093132, -282546662, 1583035408, 1174052340,
	21932846, -732815087, 752167598, -877313836,
	2112004044, 932791035, -1343064270, 1419184147,
	1817845876, -860541660, -61928036, 300609006,
	975366559, -1513366368, -405112566, -359956706,
	-2097812203, 2130066388, -696690399, -1986857806,
	-1912028096, 1228239371, 1884934581, -828287475,
	1211467195, -1317260922, -1150829327, -1214047529,
	945692709, -1279846067, 345764865, 826997308,
	2043625172, -1330162596, -1666896289, -140628247,
	483812777, -1006330577, -1598517417, 2122325384,
	1371447953, 411563403, -717333078, 976656727,
	-1586905910, 723783915, -1113414472, -948273044,
	-677337888, 1408862808, 519937465, 1323711759,
	1474661346, -1521107372, -714752743, 1143088322,
	-2073299022, 1563682897, -1877193576, 1327582261,
	-1572714068, -508325958, 1141798155, -1515946703,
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

/* Montgomery reduction of a product of two variables, for |a| < 2^15 * q */
static ALWAYS_INLINE int32_t montgomery_high(int32_t a)
{
	int32_t t = lane0((uint32_t)a) * ML_KEM_QINV_NEG;

	return mac_bb((uint32_t)t, ML_KEM_PRIME_NUM, a);
}

/* Plantard multiplication by a constant (improved Plantard arithmetic, Huang et al.,
 * TCHES 2022(4), with alpha = 3), in two steps per lane.
 */
static ALWAYS_INLINE int32_t plantard_t_lane0(uint32_t a, int32_t b_qinv)
{
#if defined(ML_KEM_POLY_USE_DSP)
	return __smlawb(b_qinv, (int32_t)a, 0);
#else
	return (int32_t)((uint32_t)lane0(a) * (uint32_t)b_qinv) >> 16;
#endif /* ML_KEM_POLY_USE_DSP */
}

static ALWAYS_INLINE int32_t plantard_t_lane1(uint32_t a, int32_t b_qinv)
{
#if defined(ML_KEM_POLY_USE_DSP)
	return __smlawt(b_qinv, (int32_t)a, 0);
#else
	return (int32_t)((uint32_t)lane1(a) * (uint32_t)b_qinv) >> 16;
#endif /* ML_KEM_POLY_USE_DSP */
}

static ALWAYS_INLINE int32_t plantard_finish(int32_t t)
{
#if defined(ML_KEM_POLY_USE_DSP)
	return __smlabt(t, ML_KEM_PRIME_NUM << 16, (1 << 3) * ML_KEM_PRIME_NUM);
#else
	return lane0((uint32_t)t) * ML_KEM_PRIME_NUM + (1 << 3) * ML_KEM_PRIME_NUM;
#endif /* ML_KEM_POLY_USE_DSP */
}

/* Returns both lanes of @p a multiplied by the constant c (given as @p b_qinv), mod q. */
static ALWAYS_INLINE uint32_t pair_plantard_mul(uint32_t a, int32_t b_qinv)
{
	return pair_of_high_halves(plantard_finish(plantard_t_lane0(a, b_qinv)),
				   plantard_finish(plantard_t_lane1(a, b_qinv)));
}

/* Reduces both lanes to [-(q + 1) / 2, (q - 1) / 2] (a Plantard multiplication by 1). */
static ALWAYS_INLINE uint32_t pair_reduce(uint32_t a)
{
	return pair_plantard_mul(a, ML_KEM_PL_ONE);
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
			int32_t zeta = zetas[k++];

			for (uint32_t j = start; j < start + len; j++) {
				uint32_t t = pair_plantard_mul(w[j + len], zeta);

				/** Lazy reduction: |t| <= (q + 1) / 2, so each of the seven
				 *  stages grows the coefficient bound by at most (q + 1) / 2.
				 *  With |input| < q the output stays below
				 *  q + 7 * 1665 = 14984 < 32767 (so no lane overflows int16).
				 */
				w[j + len] = pair_sub(w[j], t);
				w[j] = pair_add(w[j], t);
			}
		}
	}

	/* The last layer merged with the final reduction to [-(q + 1) / 2, (q - 1) / 2]. */
	for (uint32_t j = 0; j < ML_KEM_POLY_COEFFS_COUNT / 2; j += 2) {
		int32_t zeta = zetas[k++];
		uint32_t t = pair_plantard_mul(w[j + 1], zeta);

		w[j + 1] = pair_reduce(pair_sub(w[j], t));
		w[j] = pair_reduce(pair_add(w[j], t));
	}
}

/** One layer of the inverse NTT (FIPS 203, Algorithm 10, lines 5...10), @p len in pairs,
 * with the sums reduced only if requested explicitly (with @p reduce).
 */
static ALWAYS_INLINE void invntt_layer(uint32_t *w, uint32_t len, uint32_t *k, bool reduce)
{
	for (uint32_t start = 0; start < ML_KEM_POLY_COEFFS_COUNT / 2; start += 2 * len) {
		int32_t zeta = zetas[(*k)--];

		for (uint32_t j = start; j < start + len; j++) {
			uint32_t t = w[j];
			uint32_t u = w[j + len];
			uint32_t sum = pair_add(t, u);

			w[j] = reduce ? pair_reduce(sum) : sum;
			w[j + len] = pair_plantard_mul(pair_sub(u, t), zeta);
		}
	}
}

void cracen_ml_kem_ntt_inversed(ml_kem_poly_t *poly)
{
	uint32_t *w = poly->pairs;
	uint32_t k = (ML_KEM_POLY_COEFFS_COUNT / 2) - 1;
	const size_t last_lyr_len = ML_KEM_POLY_COEFFS_COUNT / 4;

	/** Lazy reduction.
	 *  With inputs in (-q, q), a sum or a difference grows by a factor of at most two
	 *  per layer, while a difference is brought back to [-1665, 1664] by its
	 *  Plantard multiplication. Three layers keep them below 8q = 26632, so the
	 *  sums are reduced to [-1665, 1664] on the third layer. The next three layers
	 *  keep them below 8 * 1665 = 13320, and the sums and differences of the last
	 *  layer below 16 * 1665 = 26640 < 32767: no second reduction is needed.
	 */
	invntt_layer(w, 1, &k, false);
	invntt_layer(w, 2, &k, false);
	invntt_layer(w, 4, &k, true);
	invntt_layer(w, 8, &k, false);
	invntt_layer(w, 16, &k, false);
	invntt_layer(w, 32, &k, false);

	/** The last layer (len = 128 coefficients, zeta = zetas[1]) is merged with the final
	 *  scaling by 128^(-1) * R.
	 */
	for (uint32_t j = 0; j < last_lyr_len; j++) {
		uint32_t t = w[j];
		uint32_t u = w[j + last_lyr_len];

		w[j] = pair_plantard_mul(pair_add(t, u), ML_KEM_PL_INV_128_R);
		w[j + last_lyr_len] = pair_plantard_mul(pair_sub(u, t), ML_KEM_PL_INV_128_R_ZETA1);
	}
}

void cracen_ml_kem_poly_gamma_prod_compute(ml_kem_poly_gamma_prod_t *cache, const ml_kem_poly_t *b)
{
	for (uint32_t i = 0; i < ML_KEM_POLY_COEFFS_COUNT / 4; i++) {
		/* gamma = zeta^(2 BitRev7(i) + 1) = +/- zetas[64 + i]
		 * (FIPS 203, Section 4.3.1).
		 */
		int32_t zeta = zetas[(ML_KEM_POLY_COEFFS_COUNT / 4) + i];

		cache->pairs[i] =
			pair_of_high_halves(plantard_finish(plantard_t_lane1(b->pairs[2 * i], zeta)),
					    plantard_finish(plantard_t_lane1(b->pairs[2 * i + 1],
									     -zeta)));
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
		poly->pairs[i] = pair_reduce(poly->pairs[i]);
	}
}

void cracen_ml_kem_to_montgomery(ml_kem_poly_t *poly)
{
	for (uint32_t i = 0; i < ML_KEM_POLY_COEFFS_COUNT / 2; i++) {
		poly->pairs[i] = pair_plantard_mul(poly->pairs[i], ML_KEM_PL_R);
	}
}
