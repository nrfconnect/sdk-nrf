#!/usr/bin/env python3
#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#
"""Configurations that bl_mpc_mcuboot must reject at build time.

Twister cannot expect a failing build, so every case runs the sysbuild
configuration of this test and checks that it fails with the expected message.

Run from a west workspace with the environment set up:

    pytest nrf/tests/subsys/bootloader/bl_mpc_mcuboot/negative_build -v

Override the board with --board (default nrf54lm20dk/nrf54lm20b/cpuapp).
"""

import re
import shutil
import subprocess
from pathlib import Path

import pytest

TEST_DIR = Path(__file__).resolve().parent.parent
HERE = Path(__file__).resolve().parent

# A misaligned slot is already rejected by the Zephyr erase block size check, which has the
# same 4 KB granularity on RRAM, so only the storage partition reaches the bl_mpc_mcuboot assert.
# (id, extra west build arguments, regular expression that the output must match)
CASES = [
    (
        "misaligned_storage",
        [f"-Dmcuboot_EXTRA_DTC_OVERLAY_FILE={HERE / 'misaligned_storage.overlay'}"],
        r"MPC-covered partitions must be aligned to BL_MPC_REGION_GRANULARITY",
    ),
    (
        "user_not_in_flash",
        [f"-Dmcuboot_EXTRA_DTC_OVERLAY_FILE={HERE / 'user_not_in_flash.overlay'}"],
        r"is not in the internal flash",
    ),
    (
        "user_misaligned",
        [f"-Dmcuboot_EXTRA_DTC_OVERLAY_FILE={HERE / 'user_misaligned.overlay'}"],
        r"MPC partition must be aligned to BL_MPC_REGION_GRANULARITY",
    ),
    (
        "user_overlaps_slot",
        [f"-Dmcuboot_EXTRA_DTC_OVERLAY_FILE={HERE / 'user_overlaps_slot.overlay'}"],
        r"MPC partition overlaps a slot, MCUboot, FICR, UICR or SICR",
    ),
    (
        "user_overlaps_mcuboot",
        [f"-Dmcuboot_EXTRA_DTC_OVERLAY_FILE={HERE / 'user_overlaps_mcuboot.overlay'}"],
        r"MPC partition overlaps a slot, MCUboot, FICR, UICR or SICR",
    ),
    (
        "user_overlaps_info",
        [f"-Dmcuboot_EXTRA_DTC_OVERLAY_FILE={HERE / 'user_overlaps_info.overlay'}"],
        r"MPC partition overlaps a slot, MCUboot, FICR, UICR or SICR",
    ),
    (
        "user_disabled",
        [f"-Dmcuboot_EXTRA_DTC_OVERLAY_FILE={HERE / 'user_disabled.overlay'}"],
        r"MPC partition rw_partitions is disabled",
    ),
    (
        "user_listed_twice",
        [f"-Dmcuboot_EXTRA_DTC_OVERLAY_FILE={HERE / 'user_listed_twice.overlay'}"],
        r"MPC partition is listed more than once",
    ),
    (
        "user_storage_read_only",
        [f"-Dmcuboot_EXTRA_DTC_OVERLAY_FILE={HERE / 'user_storage_read_only.overlay'}"],
        r"storage partition is read-write and cannot be read-only",
    ),
    (
        "boot_requests_disabled_mcuboot",
        [f"-Dmcuboot_EXTRA_DTC_OVERLAY_FILE={HERE / 'boot_requests_disabled.overlay'}"],
        r"bl_mpc_mcuboot requires boot requests with the retention backend",
    ),
    (
        "boot_requests_disabled_app",
        [f"-DEXTRA_DTC_OVERLAY_FILE={HERE / 'boot_requests_disabled.overlay'}"],
        # CMake wraps the message.
        r"requires\s+boot\s+requests\s+with\s+the\s+retention\s+backend\s+in\s+image\s+"
        r"bl_mpc_mcuboot",
    ),
    (
        "flash_backend_mcuboot",
        [f"-Dmcuboot_EXTRA_DTC_OVERLAY_FILE={HERE / 'flash_backend.overlay'}"],
        r"bl_mpc_mcuboot requires boot requests with the retention backend",
    ),
    (
        "flash_backend_app",
        [f"-DEXTRA_DTC_OVERLAY_FILE={HERE / 'flash_backend.overlay'}"],
        r"requires\s+boot\s+requests\s+with\s+the\s+retention\s+backend\s+in\s+image\s+"
        r"bl_mpc_mcuboot",
    ),
    (
        "boot_request_backup",
        [f"-Dmcuboot_EXTRA_DTC_OVERLAY_FILE={HERE / 'boot_request_backup.overlay'}"],
        r"does not support nrf,bootloader-request-backup with the retention backend",
    ),
    (
        "boot_request_no_checksum",
        [f"-Dmcuboot_EXTRA_DTC_OVERLAY_FILE={HERE / 'boot_request_no_checksum.overlay'}"],
        r"requires a prefix and a checksum in the nrf,bootloader-request node",
    ),
    (
        "boot_request_no_prefix",
        [f"-Dmcuboot_EXTRA_DTC_OVERLAY_FILE={HERE / 'boot_request_no_prefix.overlay'}"],
        r"requires a prefix and a checksum in the nrf,bootloader-request node",
    ),
    (
        "firmware_loader",
        ["-DSB_CONFIG_MCUBOOT_MODE_FIRMWARE_UPDATER=y"],
        # CMake wraps the message.
        r"does\s+not\s+support\s+the\s+firmware\s+loader\s+mode",
    ),
    (
        "second_stage_mcuboot",
        ["-DSB_CONFIG_SECURE_BOOT_APPCORE=y"],
        r"does not support second-stage MCUboot",
    ),
    (
        "single_slot_ram_load",
        ["-DSB_CONFIG_MCUBOOT_MODE_SINGLE_APP_RAM_LOAD=y"],
        r"does\s+not\s+support\s+the\s+single-slot\s+RAM-load\s+mode",
    ),
]


@pytest.mark.parametrize("name, args, expected", CASES, ids=[c[0] for c in CASES])
def test_build_fails(name, args, expected, board, tmp_path):
    build_dir = tmp_path / name
    cmd = [
        "west",
        "build",
        "--sysbuild",
        "-p",
        "always",
        "-b",
        board,
        "-d",
        str(build_dir),
        str(TEST_DIR),
        "--",
    ] + args
    result = subprocess.run(cmd, capture_output=True, text=True)
    output = result.stdout + result.stderr
    shutil.rmtree(build_dir, ignore_errors=True)

    assert result.returncode != 0, "build succeeded but must fail"
    assert re.search(expected, output), f"expected '{expected}' not found in:\n{output[-3000:]}"
