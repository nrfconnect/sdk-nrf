zephyr_library()
zephyr_library_include_directories(
  ${ZEPHYR_MCUBOOT_MODULE_DIR}/boot/bootutil/include
  ${ZEPHYR_MCUBOOT_MODULE_DIR}/boot/zephyr/include
)
zephyr_library_sources(retry.c)
zephyr_link_libraries(-Wl,--wrap=bootutil_img_validate)
