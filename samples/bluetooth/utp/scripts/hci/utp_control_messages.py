#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

"""UTP control messages: they start and stop the test, query features and reset the IUT."""

import struct
from enum import IntEnum

from hci.utp_base import (
    UTP_REPORT_RECEIVER_QUALITY_COUNTERS,
    UTP_REPORT_SUPPORTED_FEATURES,
    UTP_RESET_ACCEPT,
    Tlvs,
    UtpMessage,
)

CATEGORY = "UTP control messages"


class StartTest(UtpMessage):
    opcode = 0x10
    name = "UTP_Start_Test"
    doc = """
        Extracted from the Bluetooth Core Specification v7.0 (Vol 6, Part F, Section 5.4.3):

        Used by the Upper Tester to start a transmitter or receiver test.
        If the set of test parameters specified by the default parameters and any previous
        configuration messages is not valid for testing (e.g., two parameters have
        inconsistent values), then the IUT shall reject the UTP_Start_Test message using a
        UTP_Reject message that contains the opcode and error code of the configuration
        message containing the parameter that caused the error; more than one UTP_Reject
        message may be sent in the case of inconsistent parameters.

        Test_Type (1 octet):
          0x00  Transmitter test. No transmission of RFPHY test packets shall occur until
                the IUT has sent a UTP_Accept message
          0x01  Receiver test. No transmission of RFPHY test packets shall occur until the
                Upper Tester has received a UTP_Accept message

        Reset_Counters (1 octet):
          0x00  Do not reset counters
          0x01  Reset counters
    """

    class TestType(IntEnum):
        TRANSMITTER = 0x00
        RECEIVER = 0x01

    def __init__(self, test_type: TestType, reset_counters: bool = True):
        self.test_type = self.TestType(test_type)
        self.reset_counters = reset_counters

    def help(self) -> str:
        return f"Start {self.test_type.name.lower()} test (reset counters: {self.reset_counters})"

    def value(self) -> bytes:
        return struct.pack("<BB", self.test_type, int(self.reset_counters))


class StopTest(UtpMessage):
    opcode = 0x11
    name = "UTP_Stop_Test"
    doc = """
        Extracted from the Bluetooth Core Specification v7.0 (Vol 6, Part F, Section 5.4.4):

        Used to stop a test.
        Transmitter test: The Send_Report parameter shall be set to 0x00 (do not send the
        report). The IUT shall respond with an acknowledgment when it completes transmitting
        the RFPHY test packets. The IUT may send a UTP_Test_Ended message in advance of
        responding to the UTP_Stop_Test message.
        Receiver test: If the Send_Report parameter is set to 0x00 (do not send the report),
        then the IUT shall respond with an acknowledgment. If it is set to 0x01 (send the
        report), then the IUT shall respond with the appropriate measurement-dependent report.

        Send_Report (1 octet):
          0x00  Do not send the report
          0x01  Send the report (applicable to receiver test only)
    """

    def __init__(self, send_report: bool = False):
        self.send_report = send_report

    def help(self) -> str:
        return f"Stop the running test (send report: {self.send_report})"

    def value(self) -> bytes:
        return struct.pack("<B", int(self.send_report))

    def _handle_response(self, response: Tlvs) -> Tlvs:
        """A receiver test with send_report gets UTP_Report_Receiver_Quality_Counters."""
        opcode, value = response[0]
        if opcode == UTP_REPORT_RECEIVER_QUALITY_COUNTERS:
            # Config byte, then one uint32 per set bit in ascending order (Vol 6, Part F, 5.6.3).
            if not value:
                raise RuntimeError(f"{self.name}: malformed UTP_Report_Receiver_Quality_Counters")
            config = value[0]
            bits = [bit for bit in range(7) if config & (1 << bit)]
            if len(value) != 1 + 4 * len(bits):
                raise RuntimeError(f"{self.name}: malformed UTP_Report_Receiver_Quality_Counters")
            counters = {
                bit: struct.unpack_from("<I", value, 1 + 4 * i)[0] for i, bit in enumerate(bits)
            }
            names = {0: "valid_crc_packets"}
            text = ", ".join(
                f"{names.get(bit, f'counter_bit{bit}')}={val}" for bit, val in counters.items()
            )
            print(f"Report: UTP_Report_Receiver_Quality_Counters: config=0x{config:02x}, {text}")
            return response
        return super()._handle_response(response)


class QuerySupportedFeatures(UtpMessage):
    opcode = 0x0E
    name = "UTP_Query_Supported_Features"
    doc = """
        Extracted from the Bluetooth Core Specification v7.0 (Vol 6, Part F, Section 5.4.1):

        Used to obtain the features supported by the IUT (see UTP_Report_Supported_Features).
    """

    def help(self) -> str:
        return "Query the features supported by the IUT"

    def value(self) -> bytes:
        return b""

    def _handle_response(self, response: Tlvs) -> Tlvs:
        """The IUT answers with UTP_Report_Supported_Features instead of UTP_Accept."""
        opcode, value = response[0]
        if opcode == UTP_REPORT_SUPPORTED_FEATURES:
            print(f"Supported features: {value.hex(' ') or '-'}")
            return response
        return super()._handle_response(response)


class Reset(UtpMessage):
    opcode = 0x0F
    name = "UTP_Reset"
    doc = """
        Extracted from the Bluetooth Core Specification v7.0 (Vol 6, Part F, Section 5.4.2):

        Used to reset the default UTP mode values in the IUT.

        Reset_Seq_Number (1 octet): Sequential reset number used to identify each individual
        reset message. For every consecutive UTP_Reset sent, Reset_Seq_Number shall be
        incremented by 1 (modulo 256).
    """

    def __init__(self, reset_seq_number: int = 0):
        self.reset_seq_number = reset_seq_number

    def help(self) -> str:
        return f"Reset the IUT's UTP configuration (sequence number {self.reset_seq_number})"

    def value(self) -> bytes:
        return struct.pack("<B", self.reset_seq_number)

    def _handle_response(self, response: Tlvs) -> Tlvs:
        """The IUT answers with UTP_Reset_Accept, which echoes the sequence number."""
        opcode, value = response[0]
        if opcode == UTP_RESET_ACCEPT:
            if value != bytes([self.reset_seq_number]):
                raise RuntimeError(f"{self.name}: wrong sequence number in UTP_Reset_Accept")
            print(f"Response: UTP_Reset_Accept, sequence number {self.reset_seq_number}")
            return response
        return super()._handle_response(response)
