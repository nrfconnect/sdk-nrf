#
# Copyright (c) 2025 Nordic Semiconductor
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

set(dfu_multi_image_sample_dir ${ZEPHYR_NRF_MODULE_DIR}/samples/dfu/dfu_multi_image)

set(empty_net_core_EXTRA_ZEPHYR_MODULES
  ${dfu_multi_image_sample_dir}/modules/net_build_time_log
  CACHE INTERNAL ""
)

if(SB_CONFIG_SOC_NRF5340_CPUAPP)
  if(SB_CONFIG_PARTITION_MANAGER)
    set(PM_STATIC_YML_FILE
      ${dfu_multi_image_sample_dir}/pm_static_nrf5340dk_nrf5340_cpuapp.yml
      CACHE FILEPATH "" FORCE
    )
  else()
    set(dfu_multi_image_DTC_OVERLAY_FILE
      ${APP_DIR}/boards/nrf5340dk_nrf5340_cpuapp_dts.overlay CACHE STRING "" FORCE)
    set(mcuboot_DTC_OVERLAY_FILE
      ${APP_DIR}/sysbuild/mcuboot_nrf5340.overlay CACHE STRING "" FORCE)
    set(empty_net_core_DTC_OVERLAY_FILE
      ${APP_DIR}/sysbuild/empty_net_core_nrf5340.overlay CACHE STRING "" FORCE)
    set(b0n_DTC_OVERLAY_FILE
      ${APP_DIR}/sysbuild/b0n_nrf5340.overlay CACHE STRING "" FORCE)
  endif()
endif()
