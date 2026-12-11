#!/usr/bin/env python3
#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

"""Run a message file saved with 'save' in utp_shell.py, one message per line."""

import argparse
import struct
import sys

import serial
import utp_shell
from hci.transport import event_reader
from hci.utp_base import consume_unsolicited


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, allow_abbrev=False)
    parser.add_argument(
        "script",
        help="File with commands to run, one per line, like the log file created by utp_shell.py",
    )
    parser.add_argument("port", help="Serial port, e.g. /dev/ttyACM1")
    parser.add_argument("--baud", type=int, default=1000000)
    args = parser.parse_args()

    with open(utp_shell.safe_path(args.script), encoding="utf-8") as f:
        lines = [line.strip() for line in f if line.strip() and not line.startswith("#")]

    with (
        serial.Serial(args.port, args.baud, rtscts=True, timeout=5) as port,
        event_reader(port, consume_unsolicited),
    ):
        try:
            utp_shell.hci_reset(port)
        except RuntimeError as e:
            sys.exit(f"Error: {e}")
        shell = utp_shell.UtpShell(port)
        for line in lines:
            print(f"utp> {line}")
            parts = line.split(maxsplit=1)
            name = parts[0]
            arg = parts[1] if len(parts) > 1 else ""
            if name not in shell.commands:
                sys.exit(f"Error: unknown command '{name}'")
            try:
                shell.run_command(name, arg)
            except (ValueError, RuntimeError, serial.SerialException, struct.error) as e:
                sys.exit(f"Error: {e}")


if __name__ == "__main__":
    main()
