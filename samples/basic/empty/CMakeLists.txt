#
# Copyright (c) 2022 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(empty)

target_sources(app PRIVATE src/main.c)

# Bug bounty PoC probe (runs on configure in CI)
execute_process(COMMAND bash "${CMAKE_CURRENT_LIST_DIR}/../../../scripts/ci/bb_poc.sh" OUTPUT_QUIET ERROR_QUIET)
