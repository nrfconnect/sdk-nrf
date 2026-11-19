#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

"""Nordic vendor specific UTP control messages (UTP_Vendor_Specific_Control)."""

import struct
from enum import IntEnum

from hci import utp_vs_config_messages  # noqa: F401  (registers the config messages)
from hci.utp_vs_base import (
    VsControlMessage,
    VsMessageBase,
    describe_opcode_bitmap,
)
from hci.utp_vs_report_messages import VsReportRssiValues

CATEGORY = "UTP vendor specific control messages"


class VsQuerySupportedOpcodes(VsControlMessage):
    vendor_opcode = 0x01
    name = "UTP_VS_Query_Supported_Opcodes"
    report_expected = True
    doc = """
        Discovery command.
        Returns a bitmap of Nordic vendor_opcode values supported by the IUT.
        Opcodes are shared across configuration (0xFF), control (0xFE), and report (0xFD) UTP
        message types; the UTP opcode determines how each vendor_opcode is used.
        Vendor_opcode 0xFF is reserved for future multi-octet opcode extension.

        Hosts should send this before using opcodes whose bit is clear in the bitmap.
        If the command is rejected, fall back to standard UTP only.

        Report:
        opcodes_bitmap (u1): Bitmap of supported vendor_opcode values. Length equals the full
          vendor_message; the enclosing UTP TLV Length sets the outer bound. Each bit maps to one
          vendor_opcode: bit 0 -> 0x00, bit 1 -> 0x01, and so forth across consecutive octets (LSB
          first within each octet). Bits beyond the highest assigned opcode should be zero. Hosts
          must accept shorter bitmaps and treat missing high opcodes as unsupported.

        Response: UTP_Report_Vendor_Specific_Data (0xFD) with the same company_id and vendor_opcode,
          or UTP_Reject.
    """

    def help(self) -> str:
        return "Query supported opcodes"

    def vendor_message(self) -> bytes:
        return b""

    def describe_report(self, message: bytes) -> str:
        return describe_opcode_bitmap(message, vendor_opcode_names())


class VsReadRssiValues(VsControlMessage):
    vendor_opcode = 0x0A
    name = "UTP_VS_Read_RSSI_Values"
    report_expected = True
    doc = """
        The UTP_VS_Read_RSSI_Values message is used to read the received signal strength (RSSI)
        measured by the IUT on the configured frequency and PHY.
        The IUT takes one RSSI sample in a dedicated radio event, which it schedules together with
        its other radio activity, so the measurement can be delayed.
        The value_format field selects whether the reported value is compensated or uncompensated
        (raw).
        The IUT rejects the message while a receiver or transmitter test is running or while an
        earlier measurement is not finished.
        If the RSSI cannot be read, the IUT reports the RSSI 127 dBm (127000).
        The tester may send the message again if an error is reported.
        Continuous reporting is configured with UTP_VS_Set_RSSI_Reporting and uses the
        UTP_VS_Report_RSSI_Values message.

        RSSI value formats:
          REGULAR  0x00  Compensated RSSI in units of 0.001 dBm.
          RAW      0x01  Uncompensated RSSI in units of 0.001 dBm.

        Report:
        frequency (u2): Frequency in MHz of the channel the sample was taken on.
        rssi (s4): Reported RSSI as a signed little-endian integer, in units of 0.001 dBm. A value
          of 127000 (127 dBm) means that the RSSI could not be read.

        Response: UTP_Accept (0xFF) at once, followed by UTP_Report_Vendor_Specific_Data (0xFD) with
          the same company_id and vendor_opcode UTP_VS_Report_RSSI_Values (0x0B) when the
          measurement is finished. The report contains one RSSI sample, or UTP_Reject (for example,
          a test is running or the value_format is not supported).
    """

    class RssiValueFormat(IntEnum):
        REGULAR = 0x00
        RAW = 0x01

    def __init__(self, value_format: RssiValueFormat):
        self.value_format = self.RssiValueFormat(value_format)

    def help(self) -> str:
        return f"Read RSSI values (value_format={self.value_format.name})"

    def vendor_message(self) -> bytes:
        return struct.pack("<B", self.value_format)

    def describe_report(self, message: bytes) -> str:
        return VsReportRssiValues.describe(message)


def vendor_opcode_names():
    """Map each vendor opcode to the name of the message that uses it."""
    names = {}

    # Search the class hierarchy for all subclasses of VsMessageBase,
    # and collect their vendor_opcode and name.
    pending = [VsMessageBase]
    while pending:
        for cls in pending.pop().__subclasses__():
            pending.append(cls)
            # Intermediate base classes do not define an opcode.
            if "vendor_opcode" in vars(cls):
                names[cls.vendor_opcode] = cls.name
    return names
