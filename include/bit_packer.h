/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/**
 * @file
 * @brief Bit packer library header.
 */

#ifndef BIT_PACKER_H_
#define BIT_PACKER_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @defgroup bit_packer Bit packer
 * @brief Pack symbols of fewer than eight bits into bytes, and unpack them.
 *
 * Symbols are held one per byte, in the low bits of the byte. The library packs them least
 * significant bit first or most significant bit first, or calls a function of the user to pack
 * them in another layout.
 *
 * @{
 */

/** Order in which the bits of a symbol are packed into the bytes. */
enum bit_packer_order {
	/** The first symbol is in the least significant bits of the first byte. */
	BIT_PACKER_LSB_FIRST,
	/** The first symbol is in the most significant bits of the first byte. */
	BIT_PACKER_MSB_FIRST,
	/** The packing functions of the user are used. */
	BIT_PACKER_CUSTOM,
};

struct bit_packer;

/**
 * @brief Function of the user that packs symbols.
 *
 * @param[in]   packer       The packer that is used, for its @c bits and @c user_data.
 * @param[in]   symbols      Symbols, one per byte.
 * @param[in]   num_symbols  Number of symbols.
 * @param[out]  packed       Packed output.
 * @param[in]   packed_size  Size of @p packed in bytes.
 *
 * @return Number of bytes written, or a negative error code.
 */
typedef int (*bit_packer_pack_fn)(const struct bit_packer *packer, const uint8_t *symbols,
				  int num_symbols, uint8_t *packed, int packed_size);

/**
 * @brief Function of the user that unpacks symbols.
 *
 * @param[in]   packer        The packer that is used, for its @c bits and @c user_data.
 * @param[in]   packed        Packed input.
 * @param[in]   packed_len    Length of @p packed in bytes.
 * @param[out]  symbols       Symbols, one per byte.
 * @param[in]   symbols_size  Size of @p symbols in bytes.
 *
 * @return Number of symbols written, or a negative error code.
 */
typedef int (*bit_packer_unpack_fn)(const struct bit_packer *packer, const uint8_t *packed,
				    int packed_len, uint8_t *symbols, int symbols_size);

/** A way of packing symbols. */
struct bit_packer {
	/** Bits of a symbol, 1 to 8. */
	uint8_t bits;
	/** Order of the bits. */
	enum bit_packer_order order;
	/** Packs, for BIT_PACKER_CUSTOM only. */
	bit_packer_pack_fn pack;
	/** Unpacks, for BIT_PACKER_CUSTOM only. */
	bit_packer_unpack_fn unpack;
	/** Passed to the functions of the user through the packer. */
	void *user_data;
};

/** Initializer for a packer of symbols of @p _bits bits, least significant bit first. */
#define BIT_PACKER_LSB(_bits) {.bits = (_bits), .order = BIT_PACKER_LSB_FIRST}

/** Initializer for a packer of symbols of @p _bits bits, most significant bit first. */
#define BIT_PACKER_MSB(_bits) {.bits = (_bits), .order = BIT_PACKER_MSB_FIRST}

/** Initializer for a packer of symbols of @p _bits bits, with functions of the user. */
#define BIT_PACKER_USER(_bits, _pack, _unpack, _user_data)                                         \
	{.bits = (_bits),                                                                          \
	 .order = BIT_PACKER_CUSTOM,                                                               \
	 .pack = (_pack),                                                                          \
	 .unpack = (_unpack),                                                                      \
	 .user_data = (_user_data)}

/**
 * @brief Check a packer.
 *
 * A packer is valid if it specifies between 1 and 8 bits and, for custom packing,
 * provides both pack and unpack functions.
 *
 * @param[in]  packer  Packer to check.
 *
 * @return true if the packer can be used, false otherwise.
 */
bool bit_packer_is_valid(const struct bit_packer *packer);

/**
 * @brief Get the size of the packed form of a number of symbols.
 *
 * Built-in packers know the size of the packed output. Custom packers must calculate
 * it themselves and return -ENOTSUP from this function.
 *
 * @param[in]  packer       Packer.
 * @param[in]  num_symbols  Number of symbols.
 *
 * @retval >=0       Size of the packed form in bytes.
 * @retval -EINVAL   The number of symbols does not fill a whole
 *                   number of bytes, or the packer is invalid.
 * @retval -ENOTSUP  The packer uses user-defined packing functions.
 */
int bit_packer_packed_size(const struct bit_packer *packer, int num_symbols);

/**
 * @brief Pack symbols.
 *
 * Each symbol is one byte. Only its lowest @c packer->bits bits are packed; any higher bits
 * are ignored, so a symbol with extra bits set is packed as if they were zero.
 * For example, with 6-bit symbols the value 0xFF is packed as 0x3F.
 *
 * @param[in]   packer       Packer.
 * @param[in]   symbols      Symbols, one per byte.
 * @param[in]   num_symbols  Number of symbols. For the packers of the library, they
 *                           fill whole bytes.
 * @param[out]  packed       Packed output.
 * @param[in]   packed_size  Size of @p packed in bytes.
 *
 * @retval >=0     Number of bytes written
 * @retval -EINVA  Number of symbols that do not fill a whole bytes, or an
 *                 output that is too small, or the packer is invalid.
 */
int bit_packer_pack(const struct bit_packer *packer, const uint8_t *symbols, int num_symbols,
		    uint8_t *packed, int packed_size);

/**
 * @brief Unpack symbols.
 *
 * Inverse of bit_packer_pack().
 *
 * @param[in]   packer        Packer.
 * @param[in]   packed        Packed input.
 * @param[in]   packed_len    Length of @p packed in bytes. For the packers of the
 *                            library, the bits fill a whole number of symbols.
 * @param[out]  symbols       Symbols, one per byte.
 * @param[in]   symbols_size  Size of @p symbols in bytes.
 *
 * @retval >=0      Size of the packed form in bytes.
 * @retval -EINVAL  The number of symbols does not fill a whole number of bytes,
 *                  or the packer is invalid.
 */
int bit_packer_unpack(const struct bit_packer *packer, const uint8_t *packed, int packed_len,
		      uint8_t *symbols, int symbols_size);

/**
 * @}
 */

#endif /* BIT_PACKER_H_ */
