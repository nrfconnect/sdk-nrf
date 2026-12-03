#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#
"""Options of the bl_mpc_mcuboot negative build tests."""

import pytest


def pytest_addoption(parser):
    parser.addoption("--board", required=True, help="Board target to build for")


@pytest.fixture(scope="session")
def board(request):
    return request.config.getoption("--board")
