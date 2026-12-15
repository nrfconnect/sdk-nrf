#
# Copyright (c) 2025 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(flash)

target_include_directories(app PRIVATE src)

# Add test sources
target_sources(app PRIVATE src/main.c)

# Generate runner for the test
test_runner_generate(src/main.c)

# Add the actual flash backend implementation
target_sources(app PRIVATE
  ${ZEPHYR_NRF_MODULE_DIR}/lib/nrf_modem_lib/trace_backends/flash/flash.c)
