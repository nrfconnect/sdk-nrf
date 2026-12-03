#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

# The extra image gives MCUboot a second image. Its content is not executed.
if(SB_CONFIG_MCUBOOT_EXTRA_IMAGES)
  include(${ZEPHYR_NRF_MODULE_DIR}/cmake/dfu_extra.cmake)

  set(ext_img1_path "${CMAKE_BINARY_DIR}/ext_img1.bin")
  file(WRITE ${ext_img1_path} "EXTRA_IMAGE_1_CONTENT_FOR_TESTING")

  dfu_extra_add_binary(
    BINARY_PATH ${ext_img1_path}
    NAME "ext_img1"
  )
endif()
