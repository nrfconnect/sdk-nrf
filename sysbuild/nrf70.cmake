#
# Copyright (c) 2025 Nordic Semiconductor
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

if(SB_CONFIG_WIFI_PATCHES_EXT_FLASH_STORE)
  include(image_flasher.cmake)
  include(${ZEPHYR_NRF_MODULE_DIR}/cmake/sysbuild/nrf700x.cmake)

  if(SB_CONFIG_WIFI_PATCHES_DFU)
    include(${ZEPHYR_NRF_MODULE_DIR}/cmake/dfu_extra.cmake)

    # Registered before the application sysbuild.cmake is processed, so the patch is always the
    # first extra image and keeps a stable MCUboot image number across builds.
    get_property(extra_paths GLOBAL PROPERTY DFU_EXTRA_PATHS)
    list(LENGTH extra_paths extra_index)
    set_property(GLOBAL PROPERTY NRF70_FW_PATCH_DFU_EXTRA_INDEX ${extra_index})

    nrf70_fw_patch_bin(nrf70_patch)
    dfu_extra_add_binary(
      BINARY_PATH ${nrf70_patch}
      NAME nrf70
      VERSION ${SB_CONFIG_WIFI_PATCHES_DFU_VERSION}
    )
  elseif(SB_CONFIG_BOOTLOADER_MCUBOOT)
    add_image_flasher(NAME nrf70 HEX_FILE "${CMAKE_BINARY_DIR}/nrf70.signed.hex")
  else()
    add_image_flasher(NAME nrf70 HEX_FILE "${CMAKE_BINARY_DIR}/nrf70.hex")
  endif()
endif()
