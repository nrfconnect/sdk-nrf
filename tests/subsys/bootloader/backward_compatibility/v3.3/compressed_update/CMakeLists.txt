#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})

# The application name matches the released sample.dfu.compressed_update sample.
project(compressed_update)

set(compressed_update_dir ${ZEPHYR_NRF_MODULE_DIR}/samples/dfu/compressed_update)
set(smp_svr_dir ${ZEPHYR_BASE}/samples/subsys/mgmt/mcumgr/smp_svr)

target_sources(app PRIVATE ${compressed_update_dir}/src/hook.c ${smp_svr_dir}/src/main.c)
target_sources_ifdef(CONFIG_MCUMGR_TRANSPORT_BT app PRIVATE ${smp_svr_dir}/src/bluetooth.c)
zephyr_link_libraries(MCUBOOT_BOOTUTIL)
