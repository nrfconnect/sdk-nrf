#
# Copyright (c) 2025 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: Apache-2.0
#

zephyr_library_named(nrf71_wifi)

set(nrf71_inc ${CMAKE_CURRENT_SOURCE_DIR}/inc)

zephyr_library_include_directories(
  ${nrf71_inc}
  ${ZEPHYR_BASE}/subsys/net/ip
)

# ---- Common sources ----
zephyr_library_sources(
  src/common/fmac_cmd_common.c
  src/common/fmac_api_common.c
  src/common/rf_params.c
  src/common/util.c
  src/common/mem_mgmt.c
  src/common/wifi_ipc.c
  src/common/mac_addr.c
)

if(CONFIG_NRF71_WIFI_RADIO_TEST_MODE)
  zephyr_library_sources(
    src/radio_test/fmac_api.c
    src/radio_test/fmac_cmd.c
    src/radio_test/fmac_event.c
    src/radio_test/main.c
    src/radio_test/api.c
  )

  zephyr_library_include_directories(
    ${ZEPHYR_NRF_MODULE_DIR}/include/drivers/wifi/nrf71
  )

  zephyr_library_sources_ifdef(CONFIG_NRF71_WIFI_RADIO_TEST_SHELL
    src/radio_test/shell.c
  )
endif()

if(CONFIG_NRF71_WIFI_OFFLOADED_RAW_TX_MODE)
  zephyr_library_sources(
    src/offload_raw_tx/fmac_api.c
    src/offload_raw_tx/fmac_cmd.c
    src/offload_raw_tx/fmac_event.c
    src/offload_raw_tx/api.c
  )
endif()

if(CONFIG_NRF71_WIFI_SYSTEM_MODE)
  zephyr_library_sources(
    src/common/nbuf_mgmt.c
    src/system/rx.c
    src/system/fmac_vif.c
    src/system/fmac_api.c
    src/system/fmac_cmd.c
    src/system/fmac_event.c
    src/system/main.c
    src/system/net_if.c
  )

  if(CONFIG_NRF71_WIFI_DATA_TX)
    zephyr_library_sources(
      src/system/tx.c
      src/system/fmac_peer.c
    )
  elseif(CONFIG_NRF71_WIFI_STA_SUPPORT)
    zephyr_library_sources(src/system/fmac_peer.c)
  endif()

  if(CONFIG_NRF71_WIFI_PROMISCUOUS_SUPPORT)
    zephyr_library_sources(src/system/fmac_promisc.c)
  endif()

  if(CONFIG_NRF71_WIFI_AP_SUPPORT)
    zephyr_library_sources(src/system/fmac_ap.c)
  endif()
endif()

# ---- Driver shim (Zephyr net_if, mgmt, wpa, etc.) ----
zephyr_library_sources_ifdef(CONFIG_NRF71_SR_COEX_DRIVER
  src/system/coex_transport.c
)


zephyr_library_sources_ifdef(CONFIG_NET_L2_WIFI_MGMT
  src/system/wifi_mgmt_scan.c
)

if(CONFIG_NRF71_WIFI_SYSTEM_MODE AND NOT CONFIG_NRF71_WIFI_SCAN_ONLY)
  zephyr_library_sources(src/system/wifi_mgmt.c)
endif()

zephyr_library_sources(src/system/wifi_pm.c)

zephyr_library_sources_ifdef(CONFIG_NRF71_WIFI_STA_SUPPORT
  src/system/wpa_supp_if.c
)

if(CONFIG_NRF71_WIFI_UTIL_SHELL OR CONFIG_NRF71_WIFI_DEBUG_SHELL)
  zephyr_library_sources(src/common/shell.c)
endif()

zephyr_library_sources_ifdef(CONFIG_NRF71_WIFI_UTIL_SHELL
  src/common/util_shell.c
  src/system/drv_dbg_stats.c
)

zephyr_library_sources_ifdef(CONFIG_NRF71_WIFI_DEBUG_SHELL
  src/common/debug_shell.c
)

if(CONFIG_NRF71_WIFI_FW_STATS_SHM_RESERVE)
  dt_nodelabel(nrf71_wifi_fw_stats_path NODELABEL nrf71_wifi_fw_stats_shm)
  if(nrf71_wifi_fw_stats_path)
    dt_reg_addr(nrf71_wifi_fw_stats_addr PATH ${nrf71_wifi_fw_stats_path})
    dt_reg_size(nrf71_wifi_fw_stats_size PATH ${nrf71_wifi_fw_stats_path})
    zephyr_linker_section(
      NAME .nrf71_wifi_fw_stats_shm
      GROUP NOINIT_REGION
      ADDRESS ${nrf71_wifi_fw_stats_addr}
      MIN_SIZE ${nrf71_wifi_fw_stats_size}
      NOINPUT
    )
  endif()
endif()
