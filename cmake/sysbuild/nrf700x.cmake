#
# Copyright (c) 2024 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

# Usage:
#   nrf70_fw_patch_bin(<var>)
#
# Return the path of the nRF70 firmware patch binary for the selected nRF70 operating mode.
function(nrf70_fw_patch_bin var)
  set(nrf70_fw_bins ${ZEPHYR_NRFXLIB_MODULE_DIR}/nrf_wifi/bin/ncs)

  if(SB_CONFIG_WIFI_NRF70_SYSTEM_MODE)
    if(SB_CONFIG_WIFI_NRF70_SYSTEM_WITH_RAW_MODES)
      set(patch ${nrf70_fw_bins}/system_with_raw/nrf70.bin)
    else()
      set(patch ${nrf70_fw_bins}/default/nrf70.bin)
    endif()
  elseif(SB_CONFIG_WIFI_NRF70_RADIO_TEST)
    set(patch ${nrf70_fw_bins}/radio_test/nrf70.bin)
  elseif(SB_CONFIG_WIFI_NRF70_SCAN_ONLY)
    set(patch ${nrf70_fw_bins}/scan_only/nrf70.bin)
  elseif(SB_CONFIG_WIFI_NRF70_OFFLOADED_RAW_TX)
    set(patch ${nrf70_fw_bins}/offloaded_raw_tx/nrf70.bin)
  else()
    message(FATAL_ERROR "Unsupported nRF70 patch configuration")
  endif()

  set(${var} ${patch} PARENT_SCOPE)
endfunction()

# The driver reads the patch from the start of nrf70_wifi_fw_partition, while MCUboot signs the
# patch as an image that starts at its primary slot. Both only agree if the partition starts
# right after the MCUboot header of that slot.
function(nrf70_fw_patch_dfu_check_layout patch_addr patch_size)
  set(image_id ${NCS_MCUBOOT_WIFI_PATCHES_IMAGE_NUMBER})
  math(EXPR primary_slot "${image_id} * 2")
  math(EXPR secondary_slot "${primary_slot} + 1")

  foreach(slot ${primary_slot} ${secondary_slot})
    dt_nodelabel(slot_node TARGET ${DEFAULT_IMAGE} NODELABEL "slot${slot}_partition")
    if(NOT DEFINED slot_node)
      message(FATAL_ERROR "nRF70 firmware patch is MCUboot image ${image_id}, but the "
        "slot${slot}_partition devicetree partition is missing"
      )
    endif()
  endforeach()

  dt_nodelabel(slot_node TARGET ${DEFAULT_IMAGE} NODELABEL "slot${primary_slot}_partition")
  dt_reg_addr(slot_addr TARGET ${DEFAULT_IMAGE} PATH "${slot_node}")
  dt_reg_size(slot_size TARGET ${DEFAULT_IMAGE} PATH "${slot_node}")
  sysbuild_get(build_with_tfm IMAGE ${DEFAULT_IMAGE} VAR CONFIG_BUILD_WITH_TFM KCONFIG)
  if(build_with_tfm)
    sysbuild_get(header_size IMAGE ${DEFAULT_IMAGE} VAR CONFIG_TFM_MCUBOOT_HEADER_SIZE KCONFIG)
  else()
    sysbuild_get(header_size IMAGE ${DEFAULT_IMAGE} VAR CONFIG_ROM_START_OFFSET KCONFIG)
  endif()

  math(EXPR expected_addr "${slot_addr} + ${header_size}" OUTPUT_FORMAT HEXADECIMAL)
  math(EXPR patch_addr_hex "${patch_addr}" OUTPUT_FORMAT HEXADECIMAL)
  if(NOT patch_addr_hex STREQUAL expected_addr)
    message(FATAL_ERROR "nrf70_wifi_fw_partition must start at ${expected_addr}, right after "
      "the ${header_size} byte MCUboot header of slot${primary_slot}_partition, but it "
      "starts at ${patch_addr_hex}"
    )
  endif()

  math(EXPR patch_end "${patch_addr} + ${patch_size}")
  math(EXPR slot_end "${slot_addr} + ${slot_size}")
  if(patch_end GREATER slot_end)
    message(FATAL_ERROR "nrf70_wifi_fw_partition does not fit in slot${primary_slot}_partition")
  endif()

  message(STATUS "nRF70 firmware patch is MCUboot image ${image_id} "
    "(slot${primary_slot}_partition/slot${secondary_slot}_partition)"
  )
endfunction()

function(setup_nrf700x_xip_data)
  dt_nodelabel(qspi_nodelabel TARGET ${DEFAULT_IMAGE} NODELABEL "qspi")
  dt_reg_addr(qspi_xip_address TARGET ${DEFAULT_IMAGE} PATH "${qspi_nodelabel}" NAME "qspi_mm")

  nrf70_fw_patch_bin(NRF70_PATCH)

  message(STATUS "nRF WiFi FW patch binary will be stored in external flash")

  if(NOT SB_CONFIG_BOOTLOADER_MCUBOOT)
    add_custom_target(nrf70_wifi_fw_patch_target
      ALL
      DEPENDS ${CMAKE_BINARY_DIR}/nrf70.hex
    )

    if(SB_CONFIG_MERGED_HEX_FILES)
      set(board_target)
      sysbuild_get(board_target IMAGE ${DEFAULT_IMAGE} VAR CONFIG_BOARD_TARGET KCONFIG)
      string(REPLACE "/" "_" board_target ${board_target})
      string(REPLACE "@" "_" board_target ${board_target})

      set_property(GLOBAL APPEND
        PROPERTY sysbuild_merged_hex_dependencies_${board_target} nrf70_wifi_fw_patch_target
      )
    endif()
  else()
    add_custom_target(nrf70_wifi_fw_patch_target
      DEPENDS ${CMAKE_BINARY_DIR}/nrf70.hex
    )
  endif()

  dt_nodelabel(nrf70_wifi_fw_partition_nodelabel TARGET ${DEFAULT_IMAGE} NODELABEL
    "nrf70_wifi_fw_partition"
  )
  dt_reg_addr(nrf70_wifi_fw_partition_addr TARGET ${DEFAULT_IMAGE} PATH
    "${nrf70_wifi_fw_partition_nodelabel}"
  )

  add_custom_command(OUTPUT ${CMAKE_BINARY_DIR}/nrf70.hex
    COMMAND ${Python3_EXECUTABLE}
      -c "import sys; import intelhex; intelhex.bin2hex(sys.argv[1], sys.argv[2], int(sys.argv[3], 16) + int(sys.argv[4], 16)) "
      ${NRF70_PATCH}
      ${CMAKE_BINARY_DIR}/nrf70.hex
      ${nrf70_wifi_fw_partition_addr}
      ${qspi_xip_address}
      VERBATIM
    )

  if(SB_CONFIG_WIFI_PATCHES_DFU)
    # Signed, packaged and flashed as an MCUboot extra image, see sysbuild/nrf70.cmake.
    dt_reg_size(nrf70_wifi_fw_partition_size TARGET ${DEFAULT_IMAGE} PATH
      "${nrf70_wifi_fw_partition_nodelabel}"
    )
    nrf70_fw_patch_dfu_check_layout(${nrf70_wifi_fw_partition_addr}
      ${nrf70_wifi_fw_partition_size}
    )
  elseif(SB_CONFIG_BOOTLOADER_MCUBOOT)
    # Delegate merging WiFi FW patch to mcuboot because we need to merge signed hex instead of
    # raw nrf70.hex.
    include(${ZEPHYR_NRF_MODULE_DIR}/cmake/sysbuild/image_signing_nrf700x.cmake)
    nrf7x_signing_tasks(${CMAKE_BINARY_DIR}/nrf70.hex ${CMAKE_BINARY_DIR}/nrf70.signed.hex
      nrf70_wifi_fw_patch_target
    )
  endif()
endfunction()
