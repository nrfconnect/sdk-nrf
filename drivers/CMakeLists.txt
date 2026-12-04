#
# Copyright (c) 2018-2020 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

# zephyr-keep-sorted-start
add_subdirectory(hw_cc3xx)
add_subdirectory(serial)
# zephyr-keep-sorted-stop

# zephyr-keep-sorted-start
add_subdirectory_ifdef(CONFIG_CAN can)
add_subdirectory_ifdef(CONFIG_CLOCK_CONTROL clock_control)
add_subdirectory_ifdef(CONFIG_DECT_MDM dect)
add_subdirectory_ifdef(CONFIG_ENTROPY_GENERATOR entropy)
add_subdirectory_ifdef(CONFIG_FLASH flash)
add_subdirectory_ifdef(CONFIG_GPIO gpio)
add_subdirectory_ifdef(CONFIG_MSPI mspi)
add_subdirectory_ifdef(CONFIG_NETWORKING net)
add_subdirectory_ifdef(CONFIG_NRF71_SR_COEX_DRIVER nrf71_sr_coex)
add_subdirectory_ifdef(CONFIG_PPI_SEQ ppi_seq)
add_subdirectory_ifdef(CONFIG_PULSE_MEAS pulse_meas)
add_subdirectory_ifdef(CONFIG_SAADCT saadct)
add_subdirectory_ifdef(CONFIG_SDHC sdhc)
add_subdirectory_ifdef(CONFIG_SENSOR sensor)
add_subdirectory_ifdef(CONFIG_WIFI wifi)
# zephyr-keep-sorted-stop

# zephyr-keep-sorted-start
add_subdirectory_ifndef(CONFIG_MPSL_FEM_ONLY mpsl)
# zephyr-keep-sorted-stop
