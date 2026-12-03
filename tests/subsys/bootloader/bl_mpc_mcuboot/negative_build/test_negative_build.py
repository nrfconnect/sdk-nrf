#!/usr/bin/env python3
#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#
"""Configurations that bl_mpc_mcuboot must reject or warn about at build time.

Twister cannot expect a failing build, so every case runs the sysbuild
configuration of this test and checks that it fails or warns with the expected message.
Cases whose overlay has addresses of one board are skipped on other boards.
The MCUboot modes that SB_CONFIG_NCS_MCUBOOT_BL_MPC does not support are checked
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

# Alignment is not checked here: a misaligned slot is already rejected by the Zephyr erase block
# size check, and other partitions only need aligned regions after merging, which MCUboot checks
# at run time (bl_mpc.mcuboot.unaligned).
# (id, (CMake variable, overlay file in this directory), regular expression that the output must
# match). {board} in the file name is the board target with "_" instead of "/".
CASES = [
    (
        "user_not_in_flash",
        ("mcuboot_EXTRA_DTC_OVERLAY_FILE", "{board}_user_not_in_flash.overlay"),
        r"is not in the internal flash",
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
        "boot_requests_disabled",
        ("mcuboot_EXTRA_DTC_OVERLAY_FILE", "boot_requests_disabled.overlay"),
        r"requires\s+boot\s+requests\s+with\s+the\s+retention\s+backend\s+in\s+image\s+mcuboot",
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

# Configurations rejected with SB_CONFIG_NCS_MCUBOOT_BL_MPC_BOOT_REQUEST_FLASH. Without an
# overlay, the boot request node of the default layout is in retained RAM. An overlay changes the
# layout of the flash_request file suffix and is applied to MCUboot and to the application,
# because both need the same boot request partitions.
# (id, overlay file in this directory, regular expression that the output must match)
FLASH_CASES = [
    (
        "flash_request_shares_page",
        "{board}_flash_request_shares_page.overlay",
        r"The 4 KB page of the boot request partitions must not contain other partitions",
    ),
    (
        "flash_request_listed",
        "{board}_flash_request_listed.overlay",
        r"The boot request partitions must not be listed in nordic,mpc-partitions",
    ),
]

# Configurations in which an image does not use the selected backend, which sysbuild rejects.
# Only CMake runs, so MCUboot does not fail first. CMake wraps the error.
# (id, CMake arguments, regular expression that the output must match)
BACKEND_MISMATCH_CASES = [
    (
        "flash_backend_mcuboot",
        ["-Dmcuboot_EXTRA_DTC_OVERLAY_FILE={here}/{board}_flash_backend.overlay"],
        r"requires\s+boot\s+requests\s+with\s+the\s+retention\s+backend\s+in\s+image\s+mcuboot",
    ),
    (
        "boot_requests_disabled_app",
        ["-DEXTRA_DTC_OVERLAY_FILE={here}/boot_requests_disabled.overlay"],
        r"requires\s+boot\s+requests\s+with\s+the\s+retention\s+backend\s+in\s+image\s+"
        r"bl_mpc_mcuboot",
    ),
    (
        "flash_backend_app",
        ["-DEXTRA_DTC_OVERLAY_FILE={here}/{board}_flash_backend.overlay"],
        r"requires\s+boot\s+requests\s+with\s+the\s+retention\s+backend\s+in\s+image\s+"
        r"bl_mpc_mcuboot",
    ),
    (
        "flash_retention_node",
        ["-DSB_CONFIG_NCS_MCUBOOT_BL_MPC_BOOT_REQUEST_FLASH=y"],
        r"requires\s+boot\s+requests\s+with\s+the\s+flash\s+backend\s+in\s+image\s+mcuboot",
    ),
]

# (id, sysbuild Kconfig option without the SB_CONFIG_ prefix)
UNSUPPORTED_MODES = [
    ("firmware_loader", "MCUBOOT_MODE_FIRMWARE_UPDATER"),
    ("second_stage_mcuboot", "SECURE_BOOT_APPCORE"),
    ("single_slot_ram_load", "MCUBOOT_MODE_SINGLE_APP_RAM_LOAD"),
]


# The failing checks are in MCUboot, so the application is not built. Its sources expect the
# boot request layout of the test.
MCUBOOT_ONLY = ("-t", "mcuboot")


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
    returncode, output = west_build(
        board, build_dir, [f"-D{variable}={overlay_file}"], MCUBOOT_ONLY
    )
    shutil.rmtree(build_dir, ignore_errors=True)

    assert returncode != 0, "build succeeded but must fail"
    assert re.search(expected, output), f"expected '{expected}' not found in:\n{output[-3000:]}"


@pytest.mark.parametrize("name, file_name, expected", FLASH_CASES, ids=[c[0] for c in FLASH_CASES])
def test_flash_backend_build_fails(name, file_name, expected, board, tmp_path):
    overlay_file = HERE / file_name.format(board=board.replace("/", "_"))
    if not overlay_file.is_file():
        pytest.skip(f"{overlay_file.name} does not exist")
    cmake_args = [
        "-DSB_CONFIG_NCS_MCUBOOT_BL_MPC_BOOT_REQUEST_FLASH=y",
        "-DFILE_SUFFIX=flash_request",
        f"-DEXTRA_DTC_OVERLAY_FILE={overlay_file}",
        f"-Dmcuboot_EXTRA_DTC_OVERLAY_FILE={overlay_file}",
    ]

    build_dir = tmp_path / name
    returncode, output = west_build(board, build_dir, cmake_args, MCUBOOT_ONLY)
    shutil.rmtree(build_dir, ignore_errors=True)

    assert returncode != 0, "build succeeded but must fail"
    assert re.search(expected, output), f"expected '{expected}' not found in:\n{output[-3000:]}"


@pytest.mark.parametrize(
    "name, cmake_args, expected",
    BACKEND_MISMATCH_CASES,
    ids=[c[0] for c in BACKEND_MISMATCH_CASES],
)
def test_backend_mismatch_fails(name, cmake_args, expected, board, tmp_path):
    cmake_args = [arg.format(here=HERE, board=board.replace("/", "_")) for arg in cmake_args]
    overlays = [Path(arg.partition("=")[2]) for arg in cmake_args if arg.endswith(".overlay")]
    missing = [overlay.name for overlay in overlays if not overlay.is_file()]
    if missing:
        pytest.skip(f"{', '.join(missing)} does not exist")

    build_dir = tmp_path / name
    returncode, output = west_build(board, build_dir, cmake_args, ["--cmake-only"])
    shutil.rmtree(build_dir, ignore_errors=True)

    assert returncode != 0, "CMake succeeded but must fail"
    assert re.search(expected, output), f"expected '{expected}' not found in:\n{output[-3000:]}"


@pytest.mark.parametrize("name, option", UNSUPPORTED_MODES, ids=[c[0] for c in UNSUPPORTED_MODES])
def test_unsupported_mode_disables_option(name, option, board, tmp_path):
    check_option_disabled(board, tmp_path / name, [f"-DSB_CONFIG_{option}=y"], option)


def test_non_secure_board_disables_option(board, tmp_path):
    if board.endswith("/ns"):
        pytest.skip("the board target is already non-secure")
    check_option_disabled(f"{board}/ns", tmp_path / "non_secure", [], "BOARD_IS_NON_SECURE")


def check_option_disabled(board, build_dir, cmake_args, option):
    # The images are not checked, because some modes need partitions that this test does not have.
    _, output = west_build(board, build_dir, cmake_args, ["--cmake-only"])
    sysbuild_config = build_dir / "zephyr" / ".config"
    config = sysbuild_config.read_text() if sysbuild_config.is_file() else None
    shutil.rmtree(build_dir, ignore_errors=True)

    assert config is not None, f"sysbuild configuration not created:\n{output[-3000:]}"
    assert not re.search(r"^SB_CONFIG_NCS_MCUBOOT_BL_MPC=y$", config, re.MULTILINE), (
        f"SB_CONFIG_NCS_MCUBOOT_BL_MPC is enabled with SB_CONFIG_{option} on {board}"
    )
    # Kconfig wraps the warning.
    warning = rf"NCS_MCUBOOT_BL_MPC \(defined at.*?got\s+the\s+value\s+'n'.*?\(!{option}\)"
    assert re.search(warning, output, re.DOTALL), (
        f"warning about {option} not found in:\n{output[-3000:]}"
    )
