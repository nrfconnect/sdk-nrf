#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

"""Nordic vendor specific UTP messages."""

import struct
from abc import abstractmethod

import serial

from hci.utp_base import (
    UTP_ACCEPT,
    UTP_REPORT_VENDOR_SPECIFIC_DATA,
    Tlvs,
    UtpMessage,
    awaiting_report,
)

NORDIC_COMPANY_ID = 0x0059


class VsMessageBase:
    """Attributes shared by all Nordic vendor specific messages, sent or received."""

    company_id = NORDIC_COMPANY_ID
    vendor_opcode: int
    name: str
    # Detailed description from the message definition, shown by the shell's help command.
    doc = ""


class VsMessage(VsMessageBase, UtpMessage):
    """Base class of all Nordic vendor specific UTP messages sent by the host."""

    @abstractmethod
    def vendor_message(self) -> bytes:
        """The packed opcode specific parameters."""

    def value(self) -> bytes:
        return struct.pack("<HB", self.company_id, self.vendor_opcode) + self.vendor_message()


class VsConfigMessage(VsMessage):
    """Configuration message. The IUT answers with UTP_Accept or UTP_Reject."""

    opcode = 0xFF
    name = "UTP_Set_Vendor_Specific_Data"


class VsControlMessage(VsMessage):
    """Control message. The IUT answers with UTP_Accept, or with a report if report_expected."""

    opcode = 0xFE
    name = "UTP_Vendor_Specific_Control"
    report_expected = False

    def run(self, port: serial.Serial) -> Tlvs:
        if not self.report_expected:
            return super().run(port)
        # The report may follow UTP_Accept in a later event.
        with awaiting_report(UTP_REPORT_VENDOR_SPECIFIC_DATA):
            print(f"Sending {self.name} (0x{self.opcode:02x}): {self.help()}")
            response = self._send_tlv(port)
            result = self._handle_response(response)
            if response[0][0] != UTP_ACCEPT:
                return result
            report = response[1:] or self._read_tlvs(port)
            return self._handle_response(report)

    def _handle_response(self, response: Tlvs) -> Tlvs:
        opcode, value = response[0]
        if opcode != UTP_REPORT_VENDOR_SPECIFIC_DATA:
            return super()._handle_response(response)
        if len(value) < 3:
            raise RuntimeError("Received malformed report.")
        company_id, vendor_opcode = struct.unpack_from("<HB", value)
        if company_id != NORDIC_COMPANY_ID:
            raise RuntimeError(
                f"Report of company 0x{company_id:04x}, vendor opcode 0x{vendor_opcode:02x}"
            )
        print(self.describe_report(value[3:]))
        return response

    def describe_report(self, message: bytes) -> str:
        """Human readable interpretation of the opcode specific part of a report."""
        return f"Report for vendor opcode 0x{self.vendor_opcode:02x}: {message.hex(' ')}"


FIELD_FORMATS = {
    "u1": "<B",
    "s1": "<b",
    "u2": "<H",
    "s2": "<h",
    "u4": "<I",
    "s4": "<i",
    "u8": "<Q",
    "s8": "<q",
}

# A field list is a tuple of (id, type, repeat) tuples. The type is a key of FIELD_FORMATS or a
# nested field list. A repeated field runs until the end of the data.
Fields = tuple[tuple[str, "str | Fields", bool], ...]


def _decode_fields(fields: Fields, data: bytes) -> tuple[str, int]:
    """Decode data with the given fields. Return the text and the number of consumed octets."""
    position = 0
    parts = []
    for field_id, field_type, repeat in fields:
        values = []
        while not repeat or position < len(data):
            if isinstance(field_type, str):
                fmt = FIELD_FORMATS[field_type]
                (value,) = struct.unpack_from(fmt, data, position)
                position += struct.calcsize(fmt)
            else:
                text, used = _decode_fields(field_type, data[position:])
                value = f"({text})"
                position += used
            values.append(value)
            if not repeat:
                break
        parts.append(f"{field_id}={values if repeat else values[0]}".replace("'", ""))
    return ", ".join(parts), position


def describe_fields(fields: Fields, data: bytes) -> str:
    """Human readable decoding of a report: the little-endian fields of the message."""
    try:
        return _decode_fields(fields, data)[0]
    except struct.error:
        return f"Malformed report: {data.hex(' ')}"


def describe_opcode_bitmap(bitmap: bytes, names: dict[int, str]) -> str:
    """Human readable list of the vendor opcodes whose bit is set (LSB first in each octet)."""
    supported = [
        f"0x{8 * i + bit:02x} {names.get(8 * i + bit, 'unknown')}"
        for i, octet in enumerate(bitmap)
        for bit in range(8)
        if octet >> bit & 1
    ]
    return "Supported vendor opcodes: " + (", ".join(supported) or "none")


class VsReportMessage(VsMessageBase):
    """Base class of all Nordic vendor specific report messages sent by the IUT."""

    fields: Fields = ()

    @classmethod
    def describe(cls, message: bytes) -> str:
        """Human readable interpretation of the opcode specific part of a report."""
        return describe_fields(cls.fields, message)
