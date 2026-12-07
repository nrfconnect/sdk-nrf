#
# Copyright (c) 2018 Nordic Semiconductor
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

# zephyr-keep-sorted-start
add_subdirectory_ifdef(CONFIG_NRF_CURL curl)
add_subdirectory_ifdef(CONFIG_NRF_IPERF3 iperf3)
# zephyr-keep-sorted-stop

if(CONFIG_SUPL_CLIENT_LIB)
  if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/lib/bin/supl)
    message(FATAL_ERROR "Cannot locate SUPL Client library, should be located in your nrf repo ext/lib/bin/supl.")
  else()
    add_subdirectory(lib/bin/supl)
  endif()
endif()
