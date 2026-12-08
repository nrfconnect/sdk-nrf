/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include "bit_packer.h"

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>

/* The low bits of a symbol. The library needs nothing of the kernel, so a host test can use it. */
#define PACKER_MASK(bits) ((1U << (bits)) - 1U)

bool bit_packer_is_valid(const struct bit_packer *packer)
{
	if (packer == NULL || packer->bits < 1 || packer->bits > 8) {
		return false;
	}

	switch (packer->order) {
	case BIT_PACKER_LSB_FIRST:
	case BIT_PACKER_MSB_FIRST:
		return true;
	case BIT_PACKER_CUSTOM:
		return packer->pack != NULL && packer->unpack != NULL;
	default:
		return false;
	}
}

int bit_packer_packed_size(const struct bit_packer *packer, int num_symbols)
{
	if (!bit_packer_is_valid(packer) || num_symbols < 0) {
		return -EINVAL;
	}

	if (packer->order == BIT_PACKER_CUSTOM) {
		return -ENOTSUP;
	}

	/* Widen first: num_symbols * bits does not fit in an int for a large count. */
	int64_t total_bits = (int64_t)num_symbols * packer->bits;

	if (total_bits % 8 != 0) {
		return -EINVAL;
	}

	/* At most 8 bits per symbol, so the size in bytes never exceeds num_symbols. */
	return (int)(total_bits / 8);
}

/**
 * @brief Pack symbols, least significant bit first.
 *
 * @param[in]	bits		Bits of a symbol.
 * @param[in]	symbols		Symbols, one per byte.
 * @param[in]	num_symbols	Number of symbols.
 * @param[out]	packed		Packed output, large enough for the symbols.
 *
 * @return	Number of bytes written.
 */
static int pack_lsb_first(int bits, const uint8_t *symbols, int num_symbols, uint8_t *packed)
{
	uint32_t acc = 0;
	int acc_bits = 0;
	int out = 0;

	for (int i = 0; i < num_symbols; i++) {
		acc |= (uint32_t)(symbols[i] & PACKER_MASK(bits)) << acc_bits;
		acc_bits += bits;

		if (acc_bits >= 8) {
			packed[out++] = acc & 0xff;
			acc >>= 8;
			acc_bits -= 8;
		}
	}

	return out;
}

/**
 * @brief Pack symbols, most significant bit first.
 *
 * @param[in]	bits		Bits of a symbol.
 * @param[in]	symbols		Symbols, one per byte.
 * @param[in]	num_symbols	Number of symbols.
 * @param[out]	packed		Packed output, large enough for the symbols.
 *
 * @return	Number of bytes written.
 */
static int pack_msb_first(int bits, const uint8_t *symbols, int num_symbols, uint8_t *packed)
{
	uint32_t acc = 0;
	int acc_bits = 0;
	int out = 0;

	for (int i = 0; i < num_symbols; i++) {
		acc = (acc << bits) | (symbols[i] & PACKER_MASK(bits));
		acc_bits += bits;

		if (acc_bits >= 8) {
			acc_bits -= 8;
			packed[out++] = (acc >> acc_bits) & 0xff;
			acc &= PACKER_MASK(acc_bits);
		}
	}

	return out;
}

/**
 * @brief Unpack symbols, least significant bit first.
 *
 * @param[in]	bits		Bits of a symbol.
 * @param[in]	packed		Packed input.
 * @param[in]	packed_len	Length of the input in bytes.
 * @param[out]	symbols		Symbols, large enough for the input.
 *
 * @return	Number of symbols written.
 */
static int unpack_lsb_first(int bits, const uint8_t *packed, int packed_len, uint8_t *symbols)
{
	uint32_t acc = 0;
	int acc_bits = 0;
	int out = 0;

	for (int i = 0; i < packed_len; i++) {
		acc |= (uint32_t)packed[i] << acc_bits;
		acc_bits += 8;

		while (acc_bits >= bits) {
			symbols[out++] = acc & PACKER_MASK(bits);
			acc >>= bits;
			acc_bits -= bits;
		}
	}

	return out;
}

/**
 * @brief Unpack symbols, most significant bit first.
 *
 * @param[in]	bits		Bits of a symbol.
 * @param[in]	packed		Packed input.
 * @param[in]	packed_len	Length of the input in bytes.
 * @param[out]	symbols		Symbols, large enough for the input.
 *
 * @return	Number of symbols written.
 */
static int unpack_msb_first(int bits, const uint8_t *packed, int packed_len, uint8_t *symbols)
{
	uint32_t acc = 0;
	int acc_bits = 0;
	int out = 0;

	for (int i = 0; i < packed_len; i++) {
		acc = (acc << 8) | packed[i];
		acc_bits += 8;

		while (acc_bits >= bits) {
			acc_bits -= bits;
			symbols[out++] = (acc >> acc_bits) & PACKER_MASK(bits);
			acc &= PACKER_MASK(acc_bits);
		}
	}

	return out;
}

int bit_packer_pack(const struct bit_packer *packer, const uint8_t *symbols, int num_symbols,
		    uint8_t *packed, int packed_size)
{
	int size;

	if (!bit_packer_is_valid(packer) || symbols == NULL || packed == NULL || num_symbols < 0) {
		return -EINVAL;
	}

	if (packer->order == BIT_PACKER_CUSTOM) {
		return packer->pack(packer, symbols, num_symbols, packed, packed_size);
	}

	size = bit_packer_packed_size(packer, num_symbols);

	if (size < 0 || packed_size < size) {
		return -EINVAL;
	}

	if (packer->order == BIT_PACKER_LSB_FIRST) {
		return pack_lsb_first(packer->bits, symbols, num_symbols, packed);
	}

	return pack_msb_first(packer->bits, symbols, num_symbols, packed);
}

int bit_packer_unpack(const struct bit_packer *packer, const uint8_t *packed, int packed_len,
		      uint8_t *symbols, int symbols_size)
{
	if (!bit_packer_is_valid(packer) || packed == NULL || symbols == NULL || packed_len < 0) {
		return -EINVAL;
	}

	if (packer->order == BIT_PACKER_CUSTOM) {
		return packer->unpack(packer, packed, packed_len, symbols, symbols_size);
	}

	/* Widen first: packed_len * 8 does not fit in an int for a large length. */
	int64_t total_bits = (int64_t)packed_len * 8;
	int64_t num_symbols = total_bits / packer->bits;

	if (total_bits % packer->bits != 0 || num_symbols > INT_MAX ||
	    symbols_size < num_symbols) {
		return -EINVAL;
	}

	if (packer->order == BIT_PACKER_LSB_FIRST) {
		return unpack_lsb_first(packer->bits, packed, packed_len, symbols);
	}

	return unpack_msb_first(packer->bits, packed, packed_len, symbols);
}
