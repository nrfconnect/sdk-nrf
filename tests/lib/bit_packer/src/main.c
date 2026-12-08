/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <errno.h>
#include <limits.h>
#include <string.h>
#include <zephyr/ztest.h>
#include "bit_packer.h"

#define MAX_SYMBOLS 64

/**
 * @brief Pack symbols bit by bit, independent of the library.
 *
 * @param[in]	symbols		One symbol per byte.
 * @param[in]	num		Number of symbols; the total bits must be a multiple of 8.
 * @param[in]	bits		Bits per symbol.
 * @param[in]	msb_first	Pack the most significant bit first.
 * @param[out]	out		Packed output of @p num * @p bits / 8 bytes.
 */
static void ref_pack(const uint8_t *symbols, int num, int bits, bool msb_first, uint8_t *out)
{
	memset(out, 0, num * bits / 8);

	for (int i = 0; i < num; i++) {
		for (int b = 0; b < bits; b++) {
			int pos = i * bits + b;
			int bit = msb_first ? (symbols[i] >> (bits - 1 - b)) & 1
					    : (symbols[i] >> b) & 1;

			out[pos / 8] |= bit << (msb_first ? 7 - pos % 8 : pos % 8);
		}
	}
}

/** @brief Packing 6-bit symbols, from fixed vectors. */
ZTEST(bit_packer, test_vectors_6_bits)
{
	const struct bit_packer lsb = BIT_PACKER_LSB(6);
	const struct bit_packer msb = BIT_PACKER_MSB(6);
	/* 111111 000000 010101 101010 */
	const uint8_t symbols[] = {0x3f, 0x00, 0x15, 0x2a};
	const uint8_t lsb_expected[] = {0x3f, 0x50, 0xa9};
	const uint8_t msb_expected[] = {0xfc, 0x05, 0x6a};
	uint8_t packed[3];
	uint8_t unpacked[4];

	zassert_equal(bit_packer_pack(&lsb, symbols, 4, packed, sizeof(packed)), 3);
	zassert_mem_equal(packed, lsb_expected, sizeof(packed));
	zassert_equal(bit_packer_unpack(&lsb, lsb_expected, 3, unpacked, sizeof(unpacked)), 4);
	zassert_mem_equal(unpacked, symbols, sizeof(symbols));

	zassert_equal(bit_packer_pack(&msb, symbols, 4, packed, sizeof(packed)), 3);
	zassert_mem_equal(packed, msb_expected, sizeof(packed));
	zassert_equal(bit_packer_unpack(&msb, msb_expected, 3, unpacked, sizeof(unpacked)), 4);
	zassert_mem_equal(unpacked, symbols, sizeof(symbols));
}

/** @brief Packing 7-bit symbols, from fixed vectors. */
ZTEST(bit_packer, test_vectors_7_bits)
{
	const struct bit_packer lsb = BIT_PACKER_LSB(7);
	const struct bit_packer msb = BIT_PACKER_MSB(7);
	const uint8_t symbols[] = {0x7f, 0x00, 0x2a, 0x55, 0x01, 0x40, 0x7e, 0x03};
	const uint8_t lsb_expected[] = {0x7f, 0x80, 0xaa, 0x1a, 0x00, 0xfa, 0x07};
	const uint8_t msb_expected[] = {0xfe, 0x01, 0x55, 0x50, 0x30, 0x3f, 0x03};
	uint8_t packed[7];
	uint8_t unpacked[8];

	zassert_equal(bit_packer_pack(&lsb, symbols, 8, packed, sizeof(packed)), 7);
	zassert_mem_equal(packed, lsb_expected, sizeof(packed));
	zassert_equal(bit_packer_unpack(&lsb, lsb_expected, 7, unpacked, sizeof(unpacked)), 8);
	zassert_mem_equal(unpacked, symbols, sizeof(symbols));

	zassert_equal(bit_packer_pack(&msb, symbols, 8, packed, sizeof(packed)), 7);
	zassert_mem_equal(packed, msb_expected, sizeof(packed));
	zassert_equal(bit_packer_unpack(&msb, msb_expected, 7, unpacked, sizeof(unpacked)), 8);
	zassert_mem_equal(unpacked, symbols, sizeof(symbols));
}

/** @brief Every width of symbol and both orders agree with the reference, and round trip. */
ZTEST(bit_packer, test_all_widths_against_reference)
{
	for (int bits = 1; bits <= 8; bits++) {
		/* A multiple of 8 symbols fills whole bytes for every width. */
		int num = MAX_SYMBOLS;
		int size = num * bits / 8;

		for (int order = 0; order < 2; order++) {
			struct bit_packer p = {.bits = bits,
					       .order = order ? BIT_PACKER_MSB_FIRST
							      : BIT_PACKER_LSB_FIRST};
			uint8_t symbols[MAX_SYMBOLS];
			uint8_t unpacked[MAX_SYMBOLS];
			uint8_t packed[MAX_SYMBOLS];
			uint8_t expected[MAX_SYMBOLS];

			for (int i = 0; i < num; i++) {
				/* Always set bit 7. Below 8 bits per symbol it lies above the
				 * symbol, so the packer must ignore it.
				 */
				symbols[i] = (i * 29 + bits * 7 + i / 5) | 0x80;
			}

			ref_pack(symbols, num, bits, order, expected);

			zassert_equal(bit_packer_packed_size(&p, num), size);
			zassert_equal(bit_packer_pack(&p, symbols, num, packed, sizeof(packed)),
				      size, "%d bits", bits);
			zassert_mem_equal(packed, expected, size, "%d bits", bits);
			zassert_equal(bit_packer_unpack(&p, packed, size, unpacked,
							sizeof(unpacked)),
				      num);

			for (int i = 0; i < num; i++) {
				zassert_equal(unpacked[i], symbols[i] & BIT_MASK(bits),
					      "%d bits, symbol %d", bits, i);
			}
		}
	}
}

/** @brief Arguments that cannot be packed are rejected. */
ZTEST(bit_packer, test_errors)
{
	const struct bit_packer p = BIT_PACKER_LSB(6);
	const uint8_t symbols[4] = {1, 2, 3, 4};
	uint8_t packed[3] = {0};
	uint8_t out[4];

	/* The symbols do not fill whole bytes. */
	zassert_equal(bit_packer_pack(&p, symbols, 3, packed, sizeof(packed)), -EINVAL);
	zassert_equal(bit_packer_unpack(&p, packed, 2, out, sizeof(out)), -EINVAL);
	zassert_equal(bit_packer_packed_size(&p, 3), -EINVAL);
	zassert_equal(bit_packer_packed_size(&p, -4), -EINVAL);

	/* Large counts must not overflow the size calculation. */
	{
		const struct bit_packer p4 = BIT_PACKER_LSB(4);
		const struct bit_packer p1 = BIT_PACKER_LSB(1);
		const struct bit_packer p8 = BIT_PACKER_LSB(8);

		zassert_equal(bit_packer_packed_size(&p4, 1073741824), 536870912);
		zassert_equal(bit_packer_packed_size(&p4, INT_MAX), -EINVAL);
		zassert_equal(bit_packer_packed_size(&p1, INT_MAX - 7), (INT_MAX - 7) / 8);

		/* 8 * packed_len overflows an int; a small output must still be rejected. */
		zassert_equal(bit_packer_unpack(&p8, packed, 536870912, out, sizeof(out)), -EINVAL);
		/* 8 * packed_len exceeds INT_MAX; 1-bit symbols would exceed the int count. */
		zassert_equal(bit_packer_unpack(&p1, packed, INT_MAX, out, sizeof(out)), -EINVAL);
	}

	/* The output is too small. */
	zassert_equal(bit_packer_pack(&p, symbols, 4, packed, 2), -EINVAL);
	zassert_equal(bit_packer_unpack(&p, packed, 3, out, 3), -EINVAL);

	/* Missing arguments. */
	zassert_equal(bit_packer_pack(NULL, symbols, 4, packed, sizeof(packed)), -EINVAL);
	zassert_equal(bit_packer_pack(&p, NULL, 4, packed, sizeof(packed)), -EINVAL);
	zassert_equal(bit_packer_pack(&p, symbols, 4, NULL, sizeof(packed)), -EINVAL);
	zassert_equal(bit_packer_pack(&p, symbols, -4, packed, sizeof(packed)), -EINVAL);
	zassert_equal(bit_packer_unpack(&p, NULL, 3, out, sizeof(out)), -EINVAL);
	zassert_equal(bit_packer_unpack(&p, packed, 3, NULL, sizeof(out)), -EINVAL);
	zassert_equal(bit_packer_unpack(&p, packed, -3, out, sizeof(out)), -EINVAL);
}

/** @brief Number of bits and the functions of the user are checked. */
ZTEST(bit_packer, test_validity)
{
	struct bit_packer p = BIT_PACKER_LSB(8);
	struct bit_packer custom = BIT_PACKER_USER(6, NULL, NULL, NULL);

	zassert_true(bit_packer_is_valid(&p));
	p.bits = 1;
	zassert_true(bit_packer_is_valid(&p));
	p.bits = 0;
	zassert_false(bit_packer_is_valid(&p));
	p.bits = 9;
	zassert_false(bit_packer_is_valid(&p));
	zassert_false(bit_packer_is_valid(NULL));

	p.bits = 6;
	p.order = (enum bit_packer_order)99;
	zassert_false(bit_packer_is_valid(&p));

	/* A packer with functions of the user needs both. */
	zassert_false(bit_packer_is_valid(&custom));
}

/** Counters of the packer of the user, and the data it was given. */
struct custom_state {
	int packs;
	int unpacks;
	const struct bit_packer *seen;
};

/**
 * @brief Pack every symbol in a byte, in reverse order.
 *
 * @param[in]	packer		Packer, whose user data is a struct custom_state.
 * @param[in]	symbols		Symbols.
 * @param[in]	num_symbols	Number of symbols.
 * @param[out]	packed		Output.
 * @param[in]	packed_size	Size of the output.
 *
 * @return	Number of bytes written, or -ENOSPC.
 */
static int custom_pack(const struct bit_packer *packer, const uint8_t *symbols, int num_symbols,
		       uint8_t *packed, int packed_size)
{
	struct custom_state *state = packer->user_data;

	state->packs++;
	state->seen = packer;

	if (packed_size < num_symbols) {
		return -ENOSPC;
	}

	for (int i = 0; i < num_symbols; i++) {
		packed[i] = symbols[num_symbols - 1 - i];
	}

	return num_symbols;
}

/**
 * @brief Inverse of custom_pack().
 *
 * @param[in]	packer		Packer, whose user data is a struct custom_state.
 * @param[in]	packed		Input.
 * @param[in]	packed_len	Length of the input.
 * @param[out]	symbols		Symbols.
 * @param[in]	symbols_size	Size of the symbols.
 *
 * @return	Number of symbols written, or -ENOSPC.
 */
static int custom_unpack(const struct bit_packer *packer, const uint8_t *packed, int packed_len,
			 uint8_t *symbols, int symbols_size)
{
	struct custom_state *state = packer->user_data;

	state->unpacks++;

	if (symbols_size < packed_len) {
		return -ENOSPC;
	}

	for (int i = 0; i < packed_len; i++) {
		symbols[i] = packed[packed_len - 1 - i];
	}

	return packed_len;
}

/** @brief The functions of the user are called, with the packer, and their results are returned. */
ZTEST(bit_packer, test_custom_functions)
{
	struct custom_state state = {0};
	const struct bit_packer p = BIT_PACKER_USER(6, custom_pack, custom_unpack, &state);
	const uint8_t symbols[] = {1, 2, 3, 4};
	uint8_t packed[4];
	uint8_t unpacked[4];

	zassert_true(bit_packer_is_valid(&p));

	/* The library cannot tell the size of a layout it does not know. */
	zassert_equal(bit_packer_packed_size(&p, 4), -ENOTSUP);

	zassert_equal(bit_packer_pack(&p, symbols, 4, packed, sizeof(packed)), 4);
	zassert_equal(state.packs, 1);
	zassert_equal_ptr(state.seen, &p);
	zassert_equal(packed[0], 4);
	zassert_equal(packed[3], 1);

	zassert_equal(bit_packer_unpack(&p, packed, 4, unpacked, sizeof(unpacked)), 4);
	zassert_equal(state.unpacks, 1);
	zassert_mem_equal(unpacked, symbols, sizeof(symbols));

	/* The error of the function of the user is returned. */
	zassert_equal(bit_packer_pack(&p, symbols, 4, packed, 2), -ENOSPC);
	zassert_equal(bit_packer_unpack(&p, packed, 4, unpacked, 2), -ENOSPC);

	/* The arguments are checked before the functions are called. */
	zassert_equal(bit_packer_pack(&p, NULL, 4, packed, sizeof(packed)), -EINVAL);
	zassert_equal(state.packs, 2);
}

ZTEST_SUITE(bit_packer, NULL, NULL, NULL, NULL, NULL);
