#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#
"""Options of the bl_mpc_mcuboot negative build tests."""

import pytest

DEFAULT_BOARD = "nrf54lm20dk/nrf54lm20b/cpuapp"


def pytest_addoption(parser):
    parser.addoption("--board", default=DEFAULT_BOARD,
                     help="Board target to build for (default: %(default)s)")


@pytest.fixture(scope="session")
def board(request):
    return request.config.getoption("--board")
