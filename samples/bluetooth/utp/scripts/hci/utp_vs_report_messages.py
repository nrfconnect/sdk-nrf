#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

"""Nordic vendor specific UTP report messages (UTP_Report_Vendor_Specific_Data)."""

import struct

from hci import utp_base
from hci.utp_vs_base import NORDIC_COMPANY_ID, Fields, VsReportMessage

CATEGORY = "UTP vendor specific report messages"


class VsReportRssiValues(VsReportMessage):
    vendor_opcode = 0x0B
    name = "UTP_VS_Report_RSSI_Values"
    doc = """
        The UTP_VS_Report_RSSI_Values message reports one or more RSSI samples. The IUT sends it as
        the response to UTP_VS_Read_RSSI_Values, or without a request while continuous RSSI
        reporting is enabled with UTP_VS_Set_RSSI_Reporting.

        Report:
        samples (repeated until the end of the message):
          frequency (u2): Frequency in MHz of the channel the sample was taken on.
          rssi (s4): RSSI as a signed little-endian integer, in units of 0.001 dBm. A value of
            127000 (127 dBm) means that the RSSI could not be read.
    """

    # The message holds a list of samples, each with a frequency and an RSSI.
    SAMPLE_FIELDS: Fields = (("frequency", "u2", False), ("rssi", "s4", False))
    fields: Fields = (("samples", SAMPLE_FIELDS, True),)


def print_unsolicited_report(opcode: int, value: bytes) -> bool:
    """Print a report message that the IUT sent without a request."""
    if len(value) < 3:
        return False
    company_id, vendor_opcode = struct.unpack_from("<HB", value)
    if company_id != NORDIC_COMPANY_ID:
        return False
    for cls in VsReportMessage.__subclasses__():
        if cls.vendor_opcode == vendor_opcode:
            print(f"\nReport: {cls.name}: {cls.describe(value[3:])}")
            return True
    return False


utp_base.report_handlers.append(print_unsolicited_report)
