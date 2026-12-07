#
# Copyright (c) 2018 - 2020 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

# zephyr-keep-sorted-start
add_subdirectory(debug)
add_subdirectory(dfu)
add_subdirectory(mpsl)
add_subdirectory(net)
# zephyr-keep-sorted-stop

# zephyr-keep-sorted-start
add_subdirectory_ifdef(CONFIG_APP_EVENT_MANAGER app_event_manager)
add_subdirectory_ifdef(CONFIG_APP_EVENT_MANAGER app_event_manager_profiler_tracer)
add_subdirectory_ifdef(CONFIG_AUDIO_MODULE audio_module)
add_subdirectory_ifdef(CONFIG_AUDIO_MODULE_TEMPLATE audio/audio_module_template)
add_subdirectory_ifdef(CONFIG_BL_MPC bootloader/bl_mpc)
add_subdirectory_ifdef(CONFIG_BT bluetooth)
add_subdirectory_ifdef(CONFIG_CAF caf)
add_subdirectory_ifdef(CONFIG_DULT dult)
add_subdirectory_ifdef(CONFIG_EMDS emds)
add_subdirectory_ifdef(CONFIG_ESB esb)
add_subdirectory_ifdef(CONFIG_EVENT_MANAGER_PROXY event_manager_proxy)
add_subdirectory_ifdef(CONFIG_GAZELL gazell)
add_subdirectory_ifdef(CONFIG_IS_SECURE_BOOTLOADER bootloader)
add_subdirectory_ifdef(CONFIG_LOG logging)
add_subdirectory_ifdef(CONFIG_MCUMGR mgmt/mcumgr)
add_subdirectory_ifdef(CONFIG_MGMT_FMFU mgmt/fmfu)
add_subdirectory_ifdef(CONFIG_NET_CORE_MONITOR net_core_monitor)
add_subdirectory_ifdef(CONFIG_NRF_COMPRESS nrf_compress)
add_subdirectory_ifdef(CONFIG_NRF_DM dm)
add_subdirectory_ifdef(CONFIG_NRF_LCS nrf_lcs)
add_subdirectory_ifdef(CONFIG_NRF_PROFILER nrf_profiler)
add_subdirectory_ifdef(CONFIG_NRF_RPC nrf_rpc)
add_subdirectory_ifdef(CONFIG_NRF_SECURITY nrf_security)
add_subdirectory_ifdef(CONFIG_RTFW rtfw)
add_subdirectory_ifdef(CONFIG_SECURE_BOOT_CRYPTO bootloader/bl_crypto)
add_subdirectory_ifdef(CONFIG_SECURE_BOOT_STORAGE bootloader/bl_storage)
add_subdirectory_ifdef(CONFIG_SECURE_BOOT_VALIDATION bootloader/bl_validation)
add_subdirectory_ifdef(CONFIG_SECURE_STORAGE secure_storage)
add_subdirectory_ifdef(CONFIG_SETTINGS settings)
add_subdirectory_ifdef(CONFIG_SHELL shell)
add_subdirectory_ifdef(CONFIG_TRUSTED_STORAGE trusted_storage)
add_subdirectory_ifdef(CONFIG_UART_ASYNC_ADAPTER uart_async_adapter)
add_subdirectory_ifdef(CONFIG_VTF_MONITORING vtf_monitoring)
# zephyr-keep-sorted-stop

if(CONFIG_PCD OR CONFIG_PCD_APP OR CONFIG_PCD_NET)
  add_subdirectory(pcd)
endif()

if(CONFIG_NFC_T2T_NRFXLIB OR CONFIG_NFC_T4T_NRFXLIB OR CONFIG_NFC_T2T_PARSER OR
  CONFIG_NFC_NDEF_PARSER OR CONFIG_NFC_T4T_ISODEP OR CONFIG_NFC_T4T_APDU OR
  CONFIG_NFC_T4T_CC_FILE OR CONFIG_NFC_T4T_HL_PROCEDURE OR CONFIG_NFC_TNEP_TAG OR
  CONFIG_NFC_TNEP_POLLER OR CONFIG_NFC_RPC
)
  add_subdirectory(nfc)
endif()

if(CONFIG_FW_INFO OR CONFIG_FW_INFO_API)
  add_subdirectory(fw_info)
endif()
