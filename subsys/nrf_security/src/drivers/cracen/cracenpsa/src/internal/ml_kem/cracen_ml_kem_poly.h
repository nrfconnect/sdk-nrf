/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/** @file
 * @brief Polynomial arithmetic of the CRACEN ML-KEM (FIPS 203) implementation.
 *
 * @note These APIs are for internal use only. Applications must use the
 *          PSA Crypto API (psa_* functions) instead of calling these functions
 *          directly.
 *
 * @details
 * Similarly to the ML-DSA implementation, NTT-domain values use lazy reduction.
 * This means that every multiplication is a single multiply-and-reduce.
 * A multiplication by a known constant (the NTT twiddles, the zetas of the
 * multiplication cache and the scalings) is a Plantard multiplication, which
 * returns the product itself, in [-(q + 1) / 2, (q - 1) / 2].
 * A product of two variables is a Montgomery reduction,
 * and the R^(-1) factor it introduces is cancelled either by the final
 * scaling of the inverse NTT or by cracen_ml_kem_to_montgomery().
 * The cancellation by cracen_ml_kem_to_montgomery() is used
 * for values that stay in the NTT domain.
 *
 * However, Montgomery domain uses R = 2^16, which is different from ML-DSA.
 */

#ifndef CRACEN_ML_KEM_POLY_H
#define CRACEN_ML_KEM_POLY_H

#include "cracen_ml_kem_internal.h"

#include <stdbool.h>

/** @brief Compute ̂the NTT representation of a polynomial, in place
 *         (FIPS 203, Algorithm 9).
 *
 * @param[in,out] poly  Polynomial with coefficients in (-q, q). On return the
 *                      coefficients are the NTT representation, reduced to
 *                      (-q, q).
 */
void cracen_ml_kem_ntt(ml_kem_poly_t *poly);

/** @brief Perform inverse number-theoretic transform, in place (FIPS 203, Algorithm 10).
 *
 * The final scaling by 128^(-1) * R^2 also cancels the R^(-1) factor that
 * cracen_ml_kem_poly_acc_reduce() leaves behind. Consequently, a product formed in the NTT
 * domain and transformed back needs no further correction using cracen_ml_kem_to_montgomery().
 *
 * @param[in,out] poly  Polynomial in the NTT domain.
 */
void cracen_ml_kem_ntt_inversed(ml_kem_poly_t *poly);

/** @brief Compute the multiplication cache of a polynomial in the NTT domain.
 *
 * @param[out] cache  Cache, computed as b[2 * i + 1] * gamma_i, reduced to (-q, q).
 * @param[in] b       Polynomial in the NTT domain, coefficients in (-q, q).
 */
void cracen_ml_kem_poly_gamma_prod_compute(ml_kem_poly_gamma_prod_t *cache, const ml_kem_poly_t *b);

/** @brief Multiply two polynomials in the NTT domain (FIPS 203, Algorithms 11 and 12)
 *         and add the product to an accumulator.
 *
 * @note No reduction is done: up to 4 products (k <= 4) are summed in 32 bits and the
 *       sum is reduced once by cracen_ml_kem_poly_acc_reduce(). With |a| < 2^12 and
 *       |b|, |b_cache| < q, each coefficient of the sum stays below
 *       2 * 4 * 2^12 * q < 2^15 * q, the input range of the Montgomery reduction.
 *
 * @param[in,out] acc  Accumulator.
 * @param[in] a        First operand in the NTT domain, |coefficients| < 2^12.
 * @param[in] b        Second operand in the NTT domain, coefficients in (-q, q).
 * @param[in] b_cache  Multiplication cache of @p b.
 * @param[in] first    True to set @p acc to the product, false to add the product to it.
 */
void cracen_ml_kem_poly_mult_acc_ntt(ml_kem_poly_acc_t *acc, const ml_kem_poly_t *a,
				     const ml_kem_poly_t *b,
				     const ml_kem_poly_gamma_prod_t *b_cache,
				     bool first);

/** @brief Reduce an accumulated sum of products.
 *
 * The result carries an extra R^(-1) factor, as a product of FIPS 203,
 * Algorithm 11 computed with Montgomery multiplications would. See
 * cracen_ml_kem_ntt_inversed() and cracen_ml_kem_to_montgomery().
 *
 * @param[out] out  Reduced sum, coefficients in (-q, q).
 * @param[in] acc   Accumulator filled by cracen_ml_kem_poly_mult_acc_ntt().
 */
void cracen_ml_kem_poly_acc_reduce(ml_kem_poly_t *out, const ml_kem_poly_acc_t *acc);

/** @brief Add two polynomials coefficient-wise, without reduction.
 *
 * @param[out] out  Sum. May be the same value as @p a or @p b.
 * @param[in] a     First operand.
 * @param[in] b     Second operand.
 */
void cracen_ml_kem_add(ml_kem_poly_t *out, const ml_kem_poly_t *a, const ml_kem_poly_t *b);

/** @brief Subtract two polynomials coefficient-wise, without reduction.
 *
 * @param[out] out  Difference @p a - @p b. May be the same value as @p a or @p b.
 * @param[in] a     Minuend.
 * @param[in] b     Subtrahend.
 */
void cracen_ml_kem_subtract(ml_kem_poly_t *out, const ml_kem_poly_t *a, const ml_kem_poly_t *b);

/** @brief Reduce every coefficient to (-q, q), in place.
 *
 * @param[in,out] poly  Polynomial to reduce.
 */
void cracen_ml_kem_reduce(ml_kem_poly_t *poly);

/** @brief Multiply every coefficient by R, in place.
 *
 * Applied to a product that stays in the NTT domain, this cancels the R^(-1)
 * factor of cracen_ml_kem_poly_acc_reduce().
 *
 * @param[in,out] poly  Polynomial to convert.
 */
void cracen_ml_kem_to_montgomery(ml_kem_poly_t *poly);

#endif /* CRACEN_ML_KEM_POLY_H */
