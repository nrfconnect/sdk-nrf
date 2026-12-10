# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

"""Pytest configuration, hooks, and fixtures for MCUboot test suite."""

import os
import sys
from pathlib import Path

zephyr_base = os.getenv("ZEPHYR_BASE")
if zephyr_base:
    sys.path.insert(
        0, os.path.join(zephyr_base, "scripts", "pylib", "pytest-twister-harness", "src")
    )
else:
    raise OSError("ZEPHYR_BASE environment variable is not set")

scripts_dir = Path(zephyr_base).parent / "nrf" / "scripts"
if str(scripts_dir) not in sys.path:
    sys.path.insert(0, str(scripts_dir))

pytest_plugins = [
    "twister_harness.plugin",
    "twister_harness_ext.plugin",
]
