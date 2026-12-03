#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

# MCUboot needs the boot request node of the board overlay. With a FILE_SUFFIX, the
# sysbuild/mcuboot_<suffix>.overlay file of the test includes it. Prepend it, so that overlays
# passed with mcuboot_EXTRA_DTC_OVERLAY_FILE are applied after it.
if(NOT FILE_SUFFIX)
  string(REPLACE "/" "_" board_overlay "${BOARD}/${BOARD_QUALIFIERS}")
  set(board_overlay "${APP_DIR}/boards/${board_overlay}.overlay")
  if(NOT "${board_overlay}" IN_LIST mcuboot_EXTRA_DTC_OVERLAY_FILE)
    set(mcuboot_EXTRA_DTC_OVERLAY_FILE "${board_overlay};${mcuboot_EXTRA_DTC_OVERLAY_FILE}"
        CACHE INTERNAL "MCUboot devicetree overlays" FORCE)
  endif()
endif()

# The extra image gives MCUboot a second image. Its content is not executed.
if(SB_CONFIG_MCUBOOT_EXTRA_IMAGES)
  include(${ZEPHYR_NRF_MODULE_DIR}/cmake/dfu_extra.cmake)

  set(ext_img1_path "${CMAKE_BINARY_DIR}/ext_img1.bin")
  file(WRITE ${ext_img1_path} "EXTRA_IMAGE_1_CONTENT_FOR_TESTING")

  dfu_extra_add_binary(
    BINARY_PATH ${ext_img1_path}
    NAME "ext_img1"
  )

  # MCUboot needs a valid image in the primary slot of every image. Flash it with the others.
  include(${ZEPHYR_NRF_MODULE_DIR}/sysbuild/image_flasher.cmake)
  add_image_flasher(NAME ext_img1 HEX_FILE "${CMAKE_BINARY_DIR}/ext_img1.signed.hex"
                    BASE_IMAGE mcuboot)
  sysbuild_add_dependencies(FLASH ext_img1 mcuboot)
endif()
