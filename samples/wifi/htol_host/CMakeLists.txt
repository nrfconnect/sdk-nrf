#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(nrf_wifi_htol_host)

target_sources(app PRIVATE
	src/main.c
	src/htol_test_cmd.c
	src/htol_test_status.c
	src/wifi_subsys_bringup.c
	src/htol_wicr_program.c
)