#!/usr/bin/env python3
#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#
"""Configurations that bl_mpc_mcuboot must reject at build time.

Twister cannot expect a failing build, so every case runs the sysbuild
configuration of this test and checks that it fails with the expected message.
Cases whose overlay has addresses of one board are skipped on other boards.
The MCUboot modes that SB_CONFIG_BL_MPC_MCUBOOT does not support are checked
to turn the option off.

Run from a west workspace with the environment set up:

    pytest nrf/tests/subsys/bootloader/bl_mpc_mcuboot/negative_build -v \\
        --board nrf54lm20dk/nrf54lm20b/cpuapp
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
# (id, (CMake variable, overlay file in this directory), regular expression that the output must
# match). {board} in the file name is the board target with "_" instead of "/".
CASES = [
    (
        "misaligned_storage",
        ("mcuboot_EXTRA_DTC_OVERLAY_FILE", "{board}_misaligned_storage.overlay"),
        r"MPC-covered partitions must be aligned to BL_MPC_REGION_GRANULARITY",
    ),
    (
        "user_not_in_flash",
        ("mcuboot_EXTRA_DTC_OVERLAY_FILE", "{board}_user_not_in_flash.overlay"),
        r"is not in the internal flash",
    ),
    (
        "user_misaligned",
        ("mcuboot_EXTRA_DTC_OVERLAY_FILE", "{board}_user_misaligned.overlay"),
        r"MPC partition must be aligned to BL_MPC_REGION_GRANULARITY",
    ),
    (
        "user_overlaps_slot",
        ("mcuboot_EXTRA_DTC_OVERLAY_FILE", "{board}_user_overlaps_slot.overlay"),
        r"MPC partition overlaps a slot, MCUboot, FICR, UICR or SICR",
    ),
    (
        "user_overlaps_mcuboot",
        ("mcuboot_EXTRA_DTC_OVERLAY_FILE", "{board}_user_overlaps_mcuboot.overlay"),
        r"MPC partition overlaps a slot, MCUboot, FICR, UICR or SICR",
    ),
    (
        "user_overlaps_info",
        ("mcuboot_EXTRA_DTC_OVERLAY_FILE", "{board}_user_overlaps_info.overlay"),
        r"MPC partition overlaps a slot, MCUboot, FICR, UICR or SICR",
    ),
    (
        "user_disabled",
        ("mcuboot_EXTRA_DTC_OVERLAY_FILE", "{board}_user_disabled.overlay"),
        r"MPC partition rw_partitions is disabled",
    ),
    (
        "user_listed_twice",
        ("mcuboot_EXTRA_DTC_OVERLAY_FILE", "{board}_user_listed_twice.overlay"),
        r"MPC partition is listed more than once",
    ),
    (
        "user_storage_read_only",
        ("mcuboot_EXTRA_DTC_OVERLAY_FILE", "{board}_user_storage_read_only.overlay"),
        r"storage partition is read-write and cannot be read-only",
    ),
    (
        "boot_requests_disabled_mcuboot",
        ("mcuboot_EXTRA_DTC_OVERLAY_FILE", "boot_requests_disabled.overlay"),
        r"bl_mpc_mcuboot requires boot requests with the retention backend",
    ),
    (
        "boot_requests_disabled_app",
        ("EXTRA_DTC_OVERLAY_FILE", "boot_requests_disabled.overlay"),
        # CMake wraps the message.
        r"requires\s+boot\s+requests\s+with\s+the\s+retention\s+backend\s+in\s+image\s+"
        r"bl_mpc_mcuboot",
    ),
    (
        "flash_backend_mcuboot",
        ("mcuboot_EXTRA_DTC_OVERLAY_FILE", "{board}_flash_backend.overlay"),
        r"bl_mpc_mcuboot requires boot requests with the retention backend",
    ),
    (
        "flash_backend_app",
        ("EXTRA_DTC_OVERLAY_FILE", "{board}_flash_backend.overlay"),
        r"requires\s+boot\s+requests\s+with\s+the\s+retention\s+backend\s+in\s+image\s+"
        r"bl_mpc_mcuboot",
    ),
    (
        "boot_request_backup",
        ("mcuboot_EXTRA_DTC_OVERLAY_FILE", "boot_request_backup.overlay"),
        r"does not support nrf,bootloader-request-backup with the retention backend",
    ),
    (
        "boot_request_no_checksum",
        ("mcuboot_EXTRA_DTC_OVERLAY_FILE", "boot_request_no_checksum.overlay"),
        r"requires a prefix and a checksum in the nrf,bootloader-request node",
    ),
    (
        "boot_request_no_prefix",
        ("mcuboot_EXTRA_DTC_OVERLAY_FILE", "boot_request_no_prefix.overlay"),
        r"requires a prefix and a checksum in the nrf,bootloader-request node",
    ),
]

# (id, sysbuild Kconfig option without the SB_CONFIG_ prefix)
UNSUPPORTED_MODES = [
    ("firmware_loader", "MCUBOOT_MODE_FIRMWARE_UPDATER"),
    ("second_stage_mcuboot", "SECURE_BOOT_APPCORE"),
    ("single_slot_ram_load", "MCUBOOT_MODE_SINGLE_APP_RAM_LOAD"),
]


def west_build(board, build_dir, cmake_args, west_args=()):
    cmd = [
        "west",
        "build",
        "--sysbuild",
        "-p",
        "always",
        *west_args,
        "-b",
        board,
        "-d",
        str(build_dir),
        str(TEST_DIR),
        "--",
        *cmake_args,
    ]
    result = subprocess.run(cmd, capture_output=True, text=True)
    return result.returncode, result.stdout + result.stderr


@pytest.mark.parametrize("name, overlay, expected", CASES, ids=[c[0] for c in CASES])
def test_build_fails(name, overlay, expected, board, tmp_path):
    variable, file_name = overlay
    overlay_file = HERE / file_name.format(board=board.replace("/", "_"))
    if not overlay_file.is_file():
        pytest.skip(f"{overlay_file.name} does not exist")

    build_dir = tmp_path / name
    returncode, output = west_build(board, build_dir, [f"-D{variable}={overlay_file}"])
    shutil.rmtree(build_dir, ignore_errors=True)

    assert returncode != 0, "build succeeded but must fail"
    assert re.search(expected, output), f"expected '{expected}' not found in:\n{output[-3000:]}"


@pytest.mark.parametrize("name, option", UNSUPPORTED_MODES, ids=[c[0] for c in UNSUPPORTED_MODES])
def test_unsupported_mode_disables_option(name, option, board, tmp_path):
    build_dir = tmp_path / name
    # The images are not checked, because some modes need partitions that this test does not have.
    _, output = west_build(board, build_dir, [f"-DSB_CONFIG_{option}=y"], ["--cmake-only"])
    sysbuild_config = build_dir / "zephyr" / ".config"
    config = sysbuild_config.read_text() if sysbuild_config.is_file() else None
    shutil.rmtree(build_dir, ignore_errors=True)

    assert config is not None, f"sysbuild configuration not created:\n{output[-3000:]}"
    assert not re.search(r"^SB_CONFIG_BL_MPC_MCUBOOT=y$", config, re.MULTILINE), (
        f"SB_CONFIG_BL_MPC_MCUBOOT is enabled with SB_CONFIG_{option}"
    )
    # Kconfig wraps the warning.
    warning = rf"BL_MPC_MCUBOOT \(defined at.*?got\s+the\s+value\s+'n'.*?\(!{option}\)"
    assert re.search(warning, output, re.DOTALL), (
        f"warning about {option} not found in:\n{output[-3000:]}"
    )
