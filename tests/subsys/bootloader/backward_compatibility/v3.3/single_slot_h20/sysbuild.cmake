set(single_slot_source ${ZEPHYR_NRF_MODULE_DIR}/samples/dfu/single_slot)
set(bc_suffix "")
if(FILE_SUFFIX STREQUAL "boot_req")
  set(bc_suffix "_boot_req")
endif()

foreach(image mcuboot ble_mcumgr installer)
  set(${image}_APPLICATION_CONFIG_DIR ${single_slot_source}/sysbuild/${image}
      CACHE PATH "SDK single-slot child configuration" FORCE)
endforeach()

set(mcuboot_DTC_OVERLAY_FILE ${APP_DIR}/mcuboot${bc_suffix}.overlay
    CACHE STRING "Released H20 MCUboot layout" FORCE)
set(ble_mcumgr_DTC_OVERLAY_FILE ${APP_DIR}/loader${bc_suffix}.overlay
    CACHE STRING "Released H20 firmware-loader layout" FORCE)
set(installer_DTC_OVERLAY_FILE ${APP_DIR}/app${bc_suffix}.overlay
    CACHE STRING "Released H20 installer layout" FORCE)
set(fw_loader_ipc_radio_DTC_OVERLAY_FILE ${APP_DIR}/radio${bc_suffix}.overlay
    CACHE STRING "Released H20 loader radio layout" FORCE)

include(${single_slot_source}/sysbuild.cmake)
