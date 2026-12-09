#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

import logging
import re
import socket
import subprocess
import time
from contextlib import closing

import psutil
import pytest
from twister_harness import DeviceAdapter

logger = logging.getLogger(__name__)

DEVICEID = {
    'nrf52840dk/nrf52840': "0x10000060",
    'nrf5340dk/nrf5340/cpuapp': "0x00FF0204",
    'nrf54h20dk/nrf54h20/cpuapp': "0x0FFFE050",  # INFO.CONFIGID
    'nrf54h20dk@0.9.0/nrf54h20/cpuapp': "0x0FFFE050",  # INFO.CONFIGID
    'nrf54l15dk/nrf54l05/cpuapp': "0x00FFC304",
    'nrf54l15dk/nrf54l10/cpuapp': "0x00FFC304",
    'nrf54l15dk/nrf54l15/cpuapp': "0x00FFC304",
    'nrf54lc10dk/nrf54lc10a/cpuapp': "0x00FFC304",
    'nrf54lc10dk@0.8.0/nrf54lc10a/cpuapp': "0x00FFC304",
    'nrf54lm20dk/nrf54lm20a/cpuapp': "0x00FFC304",
    'nrf54lm20dk/nrf54lm20b/cpuapp': "0x00FFC304",
    'nrf54ls05dk/nrf54ls05a/cpuapp': "0x00FFC304",
    'nrf54ls05dk/nrf54ls05b/cpuapp': "0x00FFC304",
    'nrf54ls05dk@0.2.0/nrf54ls05a/cpuapp': "0x00FFC304",
    'nrf54ls05dk@0.2.0/nrf54ls05b/cpuapp': "0x00FFC304",
    'nrf54lv10dk/nrf54lv10a/cpuapp': "0x00FFC304",
    'nrf54lv10dk@0.7.0/nrf54lv10a/cpuapp': "0x00FFC304",
    'nrf7120dk/nrf7120/cpuapp': "0x00FFC304",
}


# Kill parent process and all child processes (if started)
def _kill(proc):
    try:
        for child in psutil.Process(proc.pid).children(recursive=True):
            child.kill()
        proc.kill()
        logger.debug("Process was successfully killed.")
    except Exception as e:
        logger.exception(f"Could not kill process - {e}")


# get free port
# bind to port 0 and get free port from system
def find_free_port():
    with closing(socket.socket(socket.AF_INET, socket.SOCK_STREAM)) as s:
        s.bind(("", 0))
        s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        return s.getsockname()[1]


def print_output(stdouts, stderrs):
    if stdouts:
        for out in stdouts.split("\n"):
            logger.info(f"{out}")
    if stderrs:
        for err in stderrs.split("\n"):
            logger.error(f"{err}")


def run_communicate_check(cmd: str, input: str, regex: str, regex_found=True):
    logger.info(f"Executing:\n{cmd}")
    proc = subprocess.Popen(
        cmd.split(),
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        encoding='UTF-8',
        errors='replace',
        text=True,
    )

    time.sleep(2)
    logger.info("Try to communicate with the process.")

    try:
        outs, errs = proc.communicate(input=input, timeout=5.0)
    except subprocess.TimeoutExpired:
        logger.error("TimeoutExpired")
        _kill(proc)
    finally:
        outs, errs = proc.communicate()
        print_output(outs, errs)

    expected_str = re.search(regex, outs)
    if regex_found:
        assert expected_str is not None, f"Failed to match {regex} in {outs}"
    else:
        assert expected_str is None, f"Fail: '{regex}' should not be found in '{outs}'"


def test_001_debug_access_enabled(dut: DeviceAdapter):
    """
    Compile and flash test application on MCU.
    Repeat three times:
    - Do pinreset.
    - Wait for log on serial console.
    - Check that debug interface is open (AppProtect is disabled).
    """
    PLATFORM = dut.device_config.platform
    SEGGER_ID = dut.device_config.id
    LOG_TIMEOUT = 10.0

    # Wait a bit for the core to boot
    time.sleep(4)

    for _ in range(3):
        dut.clear_buffer()

        ### Pinreset
        cmd = f"nrfutil device reset --reset-kind RESET_PIN --serial-number {SEGGER_ID}"
        expected = r".*"
        run_communicate_check(
            cmd=cmd,
            input=None,
            regex=expected,
        )

        ### Check that code is executed
        dut.readlines_until(
            regex=r'.*west_flash: 3: Hello from',
            timeout=LOG_TIMEOUT,
        )

        ### Check that debug access port is open
        cmd = f"nrfutil device read --address {DEVICEID[PLATFORM]} --serial-number {SEGGER_ID}"
        expected = rf"{DEVICEID[PLATFORM]}: [A-F0-9]+"
        run_communicate_check(
            cmd=cmd,
            input=None,
            regex=expected,
        )

        ### Check nrfutil device protection-get
        cmd = f"nrfutil device protection-get --serial-number {SEGGER_ID}"
        expected = r"access status: Debug access is enabled \(status value: None\)"
        run_communicate_check(
            cmd=cmd,
            input=None,
            regex=expected,
        )


@pytest.fixture
def setup_test(dut: DeviceAdapter):
    SEGGER_ID = dut.device_config.id

    try:
        yield dut

    finally:
        logger.info("TEAR DOWN - restore the device")
        ### Execute nrfutil device recover
        cmd = f"nrfutil device recover --serial-number {SEGGER_ID}"
        expected = r".*"
        run_communicate_check(
            cmd=cmd,
            input=None,
            regex=expected,
        )

        ### Check nrfutil device protection-get
        cmd = f"nrfutil device protection-get --serial-number {SEGGER_ID}"
        expected = r"access status: Debug access is enabled \(status value: None\)"
        run_communicate_check(
            cmd=cmd,
            input=None,
            regex=expected,
        )


def test_002_nrfutil_device_protection_set_all(setup_test):
    """
    Compile and flash test application on MCU.
    - Enable app protect with nrfutil device.
    - Do pinreset.
    - Wait for log on serial console.
    - Check that debug interface is closed (AppProtect is enabled).
    - Recover the device in tear down.
    """
    dut = setup_test
    PLATFORM = dut.device_config.platform
    SEGGER_ID = dut.device_config.id
    BUILD_DIR = str(dut.device_config.build_dir)
    LOG_TIMEOUT = 10.0

    if "nrf54h20" in PLATFORM:
        pytest.skip("Setting AP protection on device nRF54H20 is not implemented")

    # Wait a bit for the core to boot
    time.sleep(4)

    dut.clear_buffer()

    ### Enable App Protect
    cmd = f"nrfutil device protection-set --serial-number {SEGGER_ID} All"
    expected = r".*"
    run_communicate_check(
        cmd=cmd,
        input=None,
        regex=expected,
    )

    time.sleep(2)

    ### Check nrfutil device protection-get
    cmd = f"nrfutil device protection-get --serial-number {SEGGER_ID}"
    expected = r"access status: Debug access is currently disabled \(status value: All\)"
    run_communicate_check(
        cmd=cmd,
        input=None,
        regex=expected,
    )

    ### Pinreset
    cmd = f"nrfutil device reset --reset-kind RESET_PIN --serial-number {SEGGER_ID}"
    expected = r".*"
    run_communicate_check(
        cmd=cmd,
        input=None,
        regex=expected,
    )

    ### Check that code is executed
    dut.readlines_until(
        regex=r'.*west_flash: 3: Hello from',
        timeout=LOG_TIMEOUT,
    )

    ### Check nrfutil device protection-get
    cmd = f"nrfutil device protection-get --serial-number {SEGGER_ID}"
    expected = r"access status: Debug access is currently disabled \(status value: All\)"
    run_communicate_check(
        cmd=cmd,
        input=None,
        regex=expected,
    )

    gdb_port = find_free_port()

    ### Check that debug access port is closed
    cmd = (
        f"west attach -d {BUILD_DIR} --no-rebuild --"
        f" --dev-id {SEGGER_ID} --gdb-port {gdb_port} --domain app_protect"
    )
    unexpected = r"LOG_INF\(.* counter, CONFIG_BOARD_TARGET\);"
    run_communicate_check(
        cmd=cmd,
        input="b main.c:17\nc\n"
        # J-Link removes hardware breakpoints only when the target resumes.
        # Breakpoints left armed survive reflashing and fault the next test.
        # Give the GDB server time to exit on its own after disconnect. If
        # west terminates it while the target runs, the probe can hang.
        "delete\ncontinue &\ndisconnect\nshell sleep 1\nq\n",
        regex=unexpected,
        regex_found=False,
    )


def test_002_nrfutil_device_recover(dut: DeviceAdapter):
    """
    Compile and flash test application on MCU.
    Wait for serial console log.
    Execute nrfutil device recover.
    Check that debug interface is opened (AppProtect is disabled).
    """
    PLATFORM = dut.device_config.platform
    SEGGER_ID = dut.device_config.id
    LOG_TIMEOUT = 10.0

    ### Check that code is executed
    dut.readlines_until(
        regex=r'.*west_flash: 3: Hello from',
        timeout=LOG_TIMEOUT,
    )

    ### Execute nrfutil device recover
    cmd = f"nrfutil device recover --serial-number {SEGGER_ID}"
    expected = r".*"
    run_communicate_check(
        cmd=cmd,
        input=None,
        regex=expected,
    )

    ### Check that debug access port is open
    cmd = f"nrfutil device read --address {DEVICEID[PLATFORM]} --serial-number {SEGGER_ID}"
    expected = rf"{DEVICEID[PLATFORM]}: [A-F0-9]+"
    run_communicate_check(
        cmd=cmd,
        input=None,
        regex=expected,
    )
