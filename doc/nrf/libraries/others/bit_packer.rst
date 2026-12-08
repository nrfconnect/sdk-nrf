.. _lib_bit_packer:

Bit packer
##########

.. contents::
   :local:
   :depth: 2

The bit packer library packs symbols of fewer than eight bits into bytes, and unpacks them.
It is useful for audio codecs and protocols that send codewords of a few bits, for example the 6-bit and 7-bit codewords of G.722 at 48 kbit/s and 56 kbit/s.

Symbols are held one per byte, in the low bits of the byte.
When packing, the library uses only the lowest bits of each byte, as many as the symbol width, and ignores any higher bits.
For example, with 6-bit symbols the byte ``0xFF`` is packed as ``0x3F``.
When unpacking, the higher bits of each output byte are zero.

The library packs them in one of the following orders:

* Least significant bit first: the first symbol is in the least significant bits of the first byte.
  This is the layout of the packed mode of libg722.
* Most significant bit first: the first symbol is in the most significant bits of the first byte.
  This is the order of the bits of a bit stream, for example Table 98-5 of the MFi Accessory Interface Specification.
* Custom: the library calls the packing and unpacking functions that the user gives, for any other layout.

The symbols of a packer from the library must fill whole bytes.

Configuration
*************

To enable the library, set the :kconfig:option:`CONFIG_BIT_PACKER` Kconfig option to ``y`` in the project configuration file :file:`prj.conf`.
The G.722 codec of the nRF Audio application enables it.

Usage
*****

A packer is a constant that holds the bits of a symbol and the order:

.. code-block:: c

   static const struct bit_packer lsb_6 = BIT_PACKER_LSB(6);
   static const struct bit_packer msb_6 = BIT_PACKER_MSB(6);
   static const struct bit_packer user_6 = BIT_PACKER_USER(6, my_pack, my_unpack, &my_data);

   int size = bit_packer_pack(&msb_6, symbols, 4, packed, sizeof(packed));

API documentation
*****************

| Header file: :ncs-file:`/include/bit_packer.h`
| Source file: :ncs-file:`/lib/bit_packer/bit_packer.c`

.. doxygengroup:: bit_packer
