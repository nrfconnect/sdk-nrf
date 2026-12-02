#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(dfu_target)

set(dfu_target_sample_dir ${ZEPHYR_NRF_MODULE_DIR}/samples/dfu/dfu_target)

target_sources(app PRIVATE
  ${dfu_target_sample_dir}/src/main.c
  ${dfu_target_sample_dir}/src/dfu_target_shell.c
)
