#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

"""Base classes and common definitions of the UTP messages (Bluetooth Core, Vol 6, Part F).

Each message is a class that stores its opcode and takes the message
parameters in its constructor. run() sends the message over a serial port and prints
the result.
"""

import struct
from abc import abstractmethod
from collections.abc import Callable, Iterator
from contextlib import contextmanager
from enum import IntEnum

import serial

from hci import transport
from hci.command import Command
from hci.hci_events import HciEvent, LeUtpReceiveEvent

OPCODE_LE_UTP_SEND = 0x20A0

# The (opcode, value) TLVs of an IUT response
Tlvs = list[tuple[int, bytes]]


class UtpResponse(IntEnum):
    """Opcodes of the messages the IUT sends."""

    ACCEPT = 0x12
    REJECT = 0x13
    RESET_ACCEPT = 0x14
    TEST_ENDED = 0x15
    REPORT_SUPPORTED_FEATURES = 0x16
    REPORT_IQ_SAMPLES = 0x17
    REPORT_RECEIVER_QUALITY_COUNTERS = 0x18
    REPORT_VENDOR_SPECIFIC_DATA = 0xFD


UTP_ACCEPT = UtpResponse.ACCEPT
UTP_REJECT = UtpResponse.REJECT
UTP_RESET_ACCEPT = UtpResponse.RESET_ACCEPT
UTP_TEST_ENDED = UtpResponse.TEST_ENDED
UTP_REPORT_SUPPORTED_FEATURES = UtpResponse.REPORT_SUPPORTED_FEATURES
UTP_REPORT_RECEIVER_QUALITY_COUNTERS = UtpResponse.REPORT_RECEIVER_QUALITY_COUNTERS
UTP_REPORT_VENDOR_SPECIFIC_DATA = UtpResponse.REPORT_VENDOR_SPECIFIC_DATA


# Handlers of unsolicited reports (for example continuous RSSI reports). Each takes the
# (opcode, value) TLV and returns True if it consumed it.
report_handlers: list[Callable[[int, bytes], bool]] = []

# The report opcode a command currently waits for, so that the reader thread leaves that report
# to the command. None if no report is awaited.
_awaited_report: UtpResponse | None = None


@contextmanager
def awaiting_report(report: UtpResponse) -> Iterator[None]:
    """Keep the event reader from handling the expected report as unsolicited while a command
    awaits it. Other reports are still handled as unsolicited."""
    global _awaited_report
    _awaited_report = report
    try:
        yield
    finally:
        _awaited_report = None


def consume_unsolicited_utp(event: HciEvent) -> bool:
    """Handle the UTP messages the IUT sends without a request. Return True if nothing is left.

    The IUT may send UTP_Test_Ended at any time during a transmitter test, and continuous
    reports while reporting is enabled. They are printed and removed from the event, so that
    a response that follows them in the same event is still queued for the command.
    Called by consume_unsolicited() of utp_shell.py, which is the on_event callback of
    transport.event_reader().
    """
    if not isinstance(event, LeUtpReceiveEvent):
        return False
    remaining = []
    for opcode, value in event.tlvs:
        if opcode == UTP_TEST_ENDED and len(value) == 4:
            print(f"\nReport: UTP_Test_Ended: {struct.unpack('<I', value)[0]} packets transmitted")
        elif (
            opcode == UTP_REPORT_VENDOR_SPECIFIC_DATA
            and opcode != _awaited_report
            and any(handler(opcode, value) for handler in report_handlers)
        ):
            continue
        else:
            remaining.append((opcode, value))
    event.tlvs = remaining
    return not remaining


class UtpMessage(Command):
    """Base class of all UTP messages."""

    @abstractmethod
    def value(self) -> bytes:
        """The packed parameters (the Value field of the TLV)."""

    @property
    def _tlv(self) -> bytes:
        """The TLV: Type (1 octet), Length (2 octets, LE), Value."""
        value = self.value()
        return struct.pack("<BH", self.opcode, len(value)) + value

    def _handle_response(self, response: Tlvs):
        """Check the IUT's response, a list of (opcode, value) tuples.

        By default the message must be answered with UTP_Accept. Messages that
        get another response (for example a report) override this. Raises
        RuntimeError for a UTP_Reject or any unexpected response.
        """
        opcode, value = response[0]
        if opcode == UTP_ACCEPT:
            print(f"Response: {UtpResponse(opcode).name}")
            return response
        if opcode == UTP_REJECT and len(value) >= 2:
            raise RuntimeError(f"{self.name} rejected: error code 0x{value[1]:02x}")
        raise RuntimeError(f"{self.name}: expected UTP_Accept (0x12), got 0x{opcode:02x}")

    def _send_tlv(self, port: serial.Serial) -> Tlvs:
        """Send the message as HCI_LE_UTP_Send and return the (opcode, value) TLVs of the IUT's
        response event."""
        tlv = self._tlv
        status, _ = transport.hci_command(port, OPCODE_LE_UTP_SEND, bytes([len(tlv)]) + tlv)
        if status != 0:
            raise RuntimeError(f"HCI_LE_UTP_Send failed: status 0x{status:02x}")
        return self._read_tlvs(port)

    @staticmethod
    def _read_tlvs(port: serial.Serial) -> Tlvs:
        """Return the TLVs of the next UTP event from the IUT."""
        while True:
            event = transport.read_event(port)
            if isinstance(event, LeUtpReceiveEvent):
                return event.tlvs

    def run(self, port: serial.Serial) -> Tlvs:
        """Send the message over the serial port and print the response."""
        print(f"Sending {self.name} (0x{self.opcode:02x}): {self.help()}")
        return self._handle_response(self._send_tlv(port))
