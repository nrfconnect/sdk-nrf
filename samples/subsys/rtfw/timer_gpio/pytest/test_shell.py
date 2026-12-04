# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

import logging
import re
from time import sleep

from twister_harness import Shell

logger = logging.getLogger(__name__)


def _call_rtfw_start(shell: Shell):
    lines = shell.exec_command('rtfw start')
    assert 'RTFW timer start requested (0)' in lines, 'rtfw start: expected response not found'


def _call_rtfw_stop(shell: Shell):
    lines = shell.exec_command('rtfw stop')
    assert 'RTFW timer stop requested (0)' in lines, 'rtfw stop: expected response not found'


def _call_rtfw_status(shell: Shell, running: bool, period_exp: int):
    lines = shell.exec_command('rtfw status')
    logger.debug(f"lines = {lines}")

    # check applied
    applied_regex = r"applied {3}: (running|stopped), (\d+) us \(\d+ ticks\)"

    running_str = re.search(applied_regex, lines[1]).group(1)
    assert running_str is not None, "Unable to determine if applied is running or stopped"
    if running:
        assert running_str == "running", f"State {running_str} is unexpected"
    else:
        assert running_str == "stopped", f"State {running_str} is unexpected"

    period_str = re.search(applied_regex, lines[1]).group(2)
    assert period_str is not None, "Period value NOT found"
    period = int(period_str)
    assert period == period_exp, f"Period of {period} is incorrect"

    # check requested
    requested_regex = r"requested : (running|stopped), (\d+) us \(\d+ ticks\)"

    running_str = re.search(requested_regex, lines[2]).group(1)
    assert running_str is not None, "Unable to determine if requested is running or stopped"
    if running:
        assert running_str == "running", f"State {running_str} is unexpected"
    else:
        assert running_str == "stopped", f"State {running_str} is unexpected"

    period_str = re.search(requested_regex, lines[2]).group(2)
    assert period_str is not None, "Period value NOT found"
    period = int(period_str)
    assert period == period_exp, f"Period of {period} is incorrect"

    # check ticks
    ticks_regex = r"pending=(?:no|yes) ticks=(\d+) dropped=(\d+) max_depth=\d+ faults=[x\d]+"

    ticks_str = re.search(ticks_regex, lines[3]).group(1)
    assert ticks_str is not None, "Ticks value NOT found"
    ticks = int(ticks_str)

    dropped_str = re.search(ticks_regex, lines[3]).group(2)
    assert dropped_str is not None, "Dropped value NOT found"
    assert dropped_str == "0", f"Dropped is {dropped_str} while expected is 0"

    return ticks


def _call_rtfw_period(shell: Shell, period: int):
    lines = shell.exec_command(f'rtfw period {period}')
    assert f'RTFW timer period requested: {period} us' in lines, (
        'rtfw period: expected response not found'
    )


def test_00_print_rtfw_commands(shell: Shell):
    # send rtfw help (not implemented)
    # expected: available subcommands are listed
    lines = shell.exec_command('rtfw help')
    assert 'Subcommands:' in lines, 'expected response not found'


def test_start_works(shell: Shell):
    # repeat 3x:
    #   status -> start -> stop -> status
    #   expected: status returns increasing ticks
    period = 500000
    _call_rtfw_period(shell, period)

    for _ in range(0, 3):
        ticks_start = _call_rtfw_status(shell, False, period)
        _call_rtfw_start(shell)
        _call_rtfw_status(shell, True, period)
        sleep(1)
        _call_rtfw_stop(shell)
        ticks_stop = _call_rtfw_status(shell, False, period)
        assert ticks_stop > ticks_start, f"{ticks_stop} > {ticks_start} not meet"


def test_repeated_stop(shell: Shell):
    # status -> stop -> stop -> status
    # expected: ticks is the same
    period = 500000
    _call_rtfw_period(shell, period)

    ticks_start = _call_rtfw_status(shell, False, period)
    _call_rtfw_stop(shell)
    sleep(1)
    _call_rtfw_stop(shell)
    sleep(1)
    ticks_stop = _call_rtfw_status(shell, False, period)
    assert ticks_stop == ticks_start, f"{ticks_stop} == {ticks_start} not meet"


def test_repeated_start(shell: Shell):
    period = 500000
    _call_rtfw_period(shell, period)

    # status -> start -> status
    # expected: ticks has increased
    ticks_start = _call_rtfw_status(shell, False, period)
    _call_rtfw_start(shell)
    sleep(1)
    ticks_temp1 = _call_rtfw_status(shell, True, period)
    assert ticks_temp1 > ticks_start, f"{ticks_temp1} > {ticks_start} not meet"

    # (repeated) start -> status
    # expected: ticks has increased
    _call_rtfw_start(shell)
    sleep(1)
    ticks_temp2 = _call_rtfw_status(shell, True, period)
    assert ticks_temp2 > ticks_temp1, f"{ticks_temp2} > {ticks_temp1} not meet"

    # stop -> status
    # expected: ticks has increased
    sleep(1)
    _call_rtfw_stop(shell)
    ticks_stop = _call_rtfw_status(shell, False, period)
    assert ticks_stop > ticks_temp2, f"{ticks_stop} > {ticks_temp2} not meet"

    # status
    # expected: ticks is the same
    sleep(1)
    ticks_temp3 = _call_rtfw_status(shell, False, period)
    assert ticks_temp3 == ticks_stop, f"{ticks_temp3} == {ticks_stop} not meet"


def test_period_updated(shell: Shell):
    period = 500000
    _call_rtfw_period(shell, period)

    # stop -> status -> set period to 0.1 sec
    # start -> wait 1 sec -> stop
    # status
    # expected: ticks updated by ~10
    _call_rtfw_stop(shell)
    ticks_start = _call_rtfw_status(shell, False, period)
    period = 100000
    _call_rtfw_period(shell, period)

    _call_rtfw_start(shell)
    sleep(1)
    _call_rtfw_stop(shell)

    ticks_stop = _call_rtfw_status(shell, False, period)
    tolerance = 1
    lower_limit = ticks_start + 10 - tolerance
    upper_limit = ticks_start + 10 + tolerance
    assert ticks_stop >= lower_limit, f"{ticks_stop} >= {lower_limit} not meet"
    assert ticks_stop <= upper_limit, f"{ticks_stop} <= {upper_limit} not meet"
