set(mcuboot_APPLICATION_CONFIG_DIR
    ${ZEPHYR_NRF_MODULE_DIR}/samples/dfu/smp_svr/sysbuild/mcuboot
    CACHE PATH "SDK MCUboot configuration" FORCE)
set(mcuboot_DTC_OVERLAY_FILE ${APP_DIR}/mcuboot.overlay
    CACHE STRING "H20 recovery bootloader layout" FORCE)
set(mcuboot_EXTRA_CONF_FILE ${APP_DIR}/recovery.conf
    CACHE STRING "H20 serial recovery configuration" FORCE)

if(EXISTS "${ZEPHYR_BASE}/dts/bindings/mtd/zephyr,mapped-partition.yaml")
  foreach(image ${DEFAULT_IMAGE} mcuboot)
    set(${image}_DTS_EXTRA_CPPFLAGS -DBC_MAPPED_PARTITIONS
        CACHE STRING "SDK mapped partition support" FORCE)
  endforeach()
else()
  set(mcuboot_CONFIG_NRF_SECURITY y CACHE STRING "Released MCUboot crypto backend" FORCE)
endif()
