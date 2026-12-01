#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(bl_mpc)

set(bl_mpc_dir ${ZEPHYR_NRF_MODULE_DIR}/subsys/bootloader/bl_mpc)

target_include_directories(app PRIVATE ${bl_mpc_dir})

# CONFIG_BL_MPC depends on an nRF54L SoC, so host builds compile the library directly.
if(CONFIG_TEST_BL_MPC_FAKE OR CONFIG_TEST_BL_MPC_HW_REGS)
  set(nrfx_dir ${ZEPHYR_HAL_NORDIC_MODULE_DIR}/nrfx)

  target_sources(app PRIVATE ${bl_mpc_dir}/bl_mpc.c)
  target_include_directories(app PRIVATE src/host_stubs ${nrfx_dir} ${nrfx_dir}/bsp/stable/mdk)
  target_compile_definitions(app PRIVATE ${CONFIG_TEST_BL_MPC_HOST_SOC} NRF_APPLICATION)
endif()

if(CONFIG_TEST_BL_MPC_FAKE)
  target_sources(app PRIVATE src/unit_test.c src/bl_mpc_hw_fake.c)
elseif(CONFIG_TEST_BL_MPC_HW_REGS)
  target_sources(app PRIVATE src/hw_nrf_test.c)
elseif(CONFIG_TEST_BL_MPC_LOCKED_CONFLICT)
  target_sources(app PRIVATE src/locked_conflict_test.c)
elseif(CONFIG_TEST_BL_MPC_PRESET_BLOCKING)
  target_sources(app PRIVATE src/preset_blocking_test.c)
elseif(CONFIG_TEST_BL_MPC_FAULT)
  target_sources(app PRIVATE src/fault_test.c)
endif()
