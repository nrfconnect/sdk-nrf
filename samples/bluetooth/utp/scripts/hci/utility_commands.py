#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

"""Commands that do not send a message to the IUT."""

import time

import serial

from hci.command import Command

CATEGORY = "Utility commands"


class Delay(Command):
    name = "Delay"
    doc = """
        Wait for the given number of seconds. Events from the IUT are still received and
        printed meanwhile, which is useful in recorded test procedures.
    """

    def __init__(self, seconds: float):
        if seconds < 0:
            raise ValueError("seconds must not be negative")
        self.seconds = seconds

    def help(self) -> str:
        return f"Wait for {self.seconds} s"

    def run(self, port: serial.Serial):
        time.sleep(self.seconds)
