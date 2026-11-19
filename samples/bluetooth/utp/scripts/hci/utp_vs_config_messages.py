#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

"""Nordic vendor specific UTP configuration messages (UTP_Set_Vendor_Specific_Data)."""

import struct
from enum import IntEnum

from hci.utp_vs_base import VsConfigMessage

CATEGORY = "UTP vendor specific configuration messages"


class VsSetPacketPayload(VsConfigMessage):
    vendor_opcode = 0x02
    name = "UTP_VS_Set_Packet_Payload"
    doc = """
        The UTP_VS_Set_Packet_Payload message is used to set the packet payload to a vendor specific
        pattern.
        This message is compatible with UTP_Set_Packet_Payload and can be used as a drop-in
        replacement: values 0x00-0x07 are identical to the ones defined for UTP_Set_Packet_Payload
        (`Bluetooth Core Specification`_, Vol 6, Part F, Section 5.3.2).
        The vendor specific payload types are allocated at the upper end of the value range (0xFF
        downwards).
        This configuration overrides any configuration set through the ``UTP_Set_Packet_Payload``
        message, and the other way around.

        Vendor specific packet payload types:
          PRBS9                 0x00  PRBS9 bit pattern.
          PATTERN_0X0F          0x01  11110000 bit pattern (LSB is the leftmost bit).
          PATTERN_0XAA          0x02  10101010 bit pattern (LSB is the leftmost bit).
          PRBS15                0x03  PRBS15 bit pattern.
          PATTERN_0XFF          0x04  11111111 bit pattern.
          PATTERN_0X00          0x05  00000000 bit pattern.
          PATTERN_0XF0          0x06  00001111 bit pattern (LSB is the leftmost bit).
          PATTERN_0X55          0x07  01010101 bit pattern (LSB is the leftmost bit).
          IEEE154_PAYLOAD_1234  0xFE  IEEE 802.15.4 test pattern.
          CONTWAVE              0xFF  Unmodulated carrier / Continuous wave. No actual packets are
                                      being transmitted.

        Response: UTP_Accept, or UTP_Reject.
        Default: The default of the UTP_Set_Packet_Payload is used (Repeated '10101010').
    """

    class VsPacketPayloadType(IntEnum):
        PRBS9 = 0x00
        PATTERN_0X0F = 0x01
        PATTERN_0XAA = 0x02
        PRBS15 = 0x03
        PATTERN_0XFF = 0x04
        PATTERN_0X00 = 0x05
        PATTERN_0XF0 = 0x06
        PATTERN_0X55 = 0x07
        IEEE154_PAYLOAD_1234 = 0xFE
        CONTWAVE = 0xFF

    def __init__(self, payload: VsPacketPayloadType):
        self.payload = self.VsPacketPayloadType(payload)

    def help(self) -> str:
        return f"Set packet payload (payload={self.payload.name})"

    def vendor_message(self) -> bytes:
        return struct.pack("<B", self.payload)


class VsSetFrequencyHoppingRange(VsConfigMessage):
    vendor_opcode = 0x03
    name = "UTP_VS_Set_Frequency_Hopping_Range"
    doc = """
        The UTP_VS_Set_Frequency_Hopping_Range message is used to define the end frequency (in MHz)
        used for frequency hopping during transmitter and receiver tests.
        The start frequency is the frequency configured for the test (with UTP_Set_RF_Channel or
        UTP_VS_Set_Frequency).
        The test hops from the start frequency towards the end frequency in steps of
        UTP_VS_Set_Frequency_Hopping_Distance and wraps around to the start frequency once the end
        frequency is exceeded.
        The time spent on each frequency is configured with UTP_VS_Set_Frequency_Hopping_Interval.
        The start frequency is not guaranteed to be the first frequency the test transmits or
        receives on.
        The end frequency must be supported according to the datasheet of the chip.
        The chip needs to support all intermediate frequencies.
        The end frequency must be greater than the start frequency.
        If the end frequency is set to 0, frequency hopping is disabled.

        end_frequency: End frequency in MHz or 0 to disable frequency hopping.

        Response: UTP_Accept, or UTP_Reject (for example, end frequency out of range or invalid
          payload length).
        Default: The end frequency is 0 (frequency hopping is disabled).
    """

    def __init__(self, end_frequency: int):
        self.end_frequency = end_frequency

    def help(self) -> str:
        return f"Set frequency hopping range (end_frequency={self.end_frequency})"

    def vendor_message(self) -> bytes:
        return struct.pack("<H", self.end_frequency)


class VsSetFrequencyHoppingInterval(VsConfigMessage):
    vendor_opcode = 0x04
    name = "UTP_VS_Set_Frequency_Hopping_Interval"
    doc = """
        The UTP_VS_Set_Frequency_Hopping_Interval message is used to define the maximum time in
        milliseconds spent on a given frequency before hopping to the next frequency in the range
        configured with UTP_VS_Set_Frequency_Hopping_Range.
        If the interval is set to 0, the device hops to the next frequency after every packet.
        Receiver tests and constant carrier transmitter tests have no packet timing to hop on, so
        they require a nonzero interval: UTP_Start_Test of such a test with frequency hopping and an
        interval of 0 is rejected.
        When using OTA transport, a test is interrupted by the ACL connection events used for the
        OTA transport.
        The time available for a test after an ACL connection event is from the end of the OTA
        exclusion period to 0.625 ms before the next ACL connection event.
        For receiver tests and continuous transmitter tests (constant carrier or back-to-back), as
        many hopping intervals as possible are fitted in this time.
        For the best result, the hopping interval should not be longer than this time, that is the
        ACL connection interval minus the exclusion period minus 0.625 ms.
        This can also be achieved by updating the ACL connection interval.
        With a longer hopping interval, the time spent on each frequency is not guaranteed to match
        the hopping interval.
        This setting has no effect while frequency hopping is disabled.

        interval_ms: Maximum time on a frequency in milliseconds. 0 means hop after every packet.

        Response: UTP_Accept, or UTP_Reject.
        Default: The default interval is 0 (hop after every packet).
    """

    def __init__(self, interval_ms: int):
        self.interval_ms = interval_ms

    def help(self) -> str:
        return f"Set frequency hopping interval (interval_ms={self.interval_ms})"

    def vendor_message(self) -> bytes:
        return struct.pack("<B", self.interval_ms)


class VsSetTxPowerLevel(VsConfigMessage):
    vendor_opcode = 0x05
    name = "UTP_VS_Set_TX_Power_Level"
    doc = """
        The UTP_VS_Set_TX_Power_Level message is used to set the transmit power of the IUT with a
        granularity of 0.01 dBm.
        This message is compatible with UTP_Set_TX_Power_Level, which is defined in the `Bluetooth
        Core Specification`_, Vol 6, Part F, Section 5.3.11.
        The only difference is the resolution: the TX power is given in units of 0.01 dBm instead of
        1 dBm, and the values selecting the minimum and maximum TX power of the IUT are widened to
        16 bits.
        The valid range in dBm and the validation are identical to UTP_Set_TX_Power_Level.
        This configuration overrides any configuration set through the ``UTP_Set_TX_Power_Level``
        message, and the other way around.

        tx_power_level: TX power in units of 0.01 dBm, range –12700 (–127 dBm) to 2000 (+20 dBm).
          The actual TX power range of the IUT is device specific and is documented in the
          datasheet. If the requested TX power level is outside the range supported by the IUT, the
          nearest boundary value (minimum or maximum TX power of the IUT) is used. The special value
          0x7FFE selects the minimum TX power of the IUT and 0x7FFF selects the maximum TX power of
          the IUT.

        Response: UTP_Accept, or UTP_Reject (for example, TX power outside the valid range).
        Default: The default of the UTP_Set_TX_Power_Level is used (maximum TX power of the IUT).
    """

    def __init__(self, tx_power_level: int):
        self.tx_power_level = tx_power_level

    def help(self) -> str:
        return f"Set TX power level (tx_power_level={self.tx_power_level})"

    def vendor_message(self) -> bytes:
        return struct.pack("<h", self.tx_power_level)


class VsSetFrequencyHoppingDistance(VsConfigMessage):
    vendor_opcode = 0x06
    name = "UTP_VS_Set_Frequency_Hopping_Distance"
    doc = """
        The UTP_VS_Set_Frequency_Hopping_Distance message is used to define the distance in MHz
        between consecutive frequencies when hopping through the range configured with
        UTP_VS_Set_Frequency_Hopping_Range.
        A distance of 0 is invalid and is rejected.
        This setting has no effect while frequency hopping is disabled.

        distance_mhz: Distance in MHz between consecutive frequencies when hopping. Must be
          non-zero.

        Response: UTP_Accept, or UTP_Reject.
        Default: The default distance is 1 MHz.
    """

    def __init__(self, distance_mhz: int):
        self.distance_mhz = distance_mhz

    def help(self) -> str:
        return f"Set frequency hopping distance (distance_mhz={self.distance_mhz})"

    def vendor_message(self) -> bytes:
        return struct.pack("<B", self.distance_mhz)


class VsSetFrequencyHoppingMode(VsConfigMessage):
    vendor_opcode = 0x07
    name = "UTP_VS_Set_Frequency_Hopping_Mode"
    doc = """
        The UTP_VS_Set_Frequency_Hopping_Mode message is used to select the order in which the
        frequencies in the range configured with UTP_VS_Set_Frequency_Hopping_Range are visited.
        - Sequential - The test hops from the start frequency towards the end frequency in steps of
          UTP_VS_Set_Frequency_Hopping_Distance and wraps around to the start frequency once the end
          frequency is exceeded.
        - Random_PRBS9 - The next frequency is picked pseudo-randomly from the frequencies in the
          hopping range.
          The selection is driven by a PRBS9 sequence, so the resulting order is deterministic and
          identical on every run.
          One byte of the PRBS9 sequence is used per hop.
          Therefore, only the first 256 frequencies of the hopping range (start frequency plus up to
          255 times UTP_VS_Set_Frequency_Hopping_Distance) can be selected.
        This setting has no effect while frequency hopping is disabled.

        Vendor specific frequency hopping modes:
          SEQUENTIAL    0x00  Sequential order, in steps of the configured hopping distance.
                              Default.
          RANDOM_PRBS9  0x01  Pseudo-random order.

        Response: UTP_Accept, or UTP_Reject (for example, unsupported mode or invalid payload
          length).
        Default: The default mode is sequential.
    """

    class VsFrequencyHoppingMode(IntEnum):
        SEQUENTIAL = 0x00
        RANDOM_PRBS9 = 0x01

    def __init__(self, mode: VsFrequencyHoppingMode):
        self.mode = self.VsFrequencyHoppingMode(mode)

    def help(self) -> str:
        return f"Set frequency hopping mode (mode={self.mode.name})"

    def vendor_message(self) -> bytes:
        return struct.pack("<B", self.mode)


class VsSetFrequency(VsConfigMessage):
    vendor_opcode = 0x08
    name = "UTP_VS_Set_Frequency"
    doc = """
        The UTP_VS_Set_Frequency message is used to set the frequency (in MHz) used for transmitter
        and receiver tests directly, instead of with an RF channel index in UTP_Set_RF_Channel.
        This makes frequencies available that cannot be reached with UTP_Set_RF_Channel, such as
        frequencies outside of the 2402-2480 MHz range.
        UTP_Set_RF_Channel and UTP_VS_Set_Frequency set the same test parameter, so the message
        received last decides the frequency.

        The available frequencies on a platform are described in its datasheet.

        frequency: Frequency in MHz.

        Response: UTP_Accept, or UTP_Reject (for example, frequency out of range or invalid payload
          length).
        Default: The frequency is 2402 MHz (UTP channel 0).
    """

    def __init__(self, frequency: int):
        self.frequency = frequency

    def help(self) -> str:
        return f"Set frequency (frequency={self.frequency})"

    def vendor_message(self) -> bytes:
        return struct.pack("<H", self.frequency)


class VsSetRssiReporting(VsConfigMessage):
    vendor_opcode = 0x09
    name = "UTP_VS_Set_RSSI_Reporting"
    doc = """
        The UTP_VS_Set_RSSI_Reporting message is used to configure whether the IUT continuously
        reports the received signal strength (RSSI) while a receiver test is running.
        When reporting is enabled, the IUT sends the RSSI values to the tester in a
        UTP_Report_Vendor_Specific_Data (0xFD).
        The value is encoded as described for that message.
        Each report carries one or more RSSI samples, one for each received packet, in the order the
        packets were received.
        Each sample consists of the frequency in MHz of the channel the packet was received on and
        the RSSI value, so the RSSI can be reported per frequency, for example during a receiver
        sweep with frequency hopping (see UTP_VS_Set_Frequency_Hopping_Range).
        The IUT may combine the samples of several packets in one report to reduce the number of
        messages.
        The mode applies from the next receiver test.
        A receiver test that is already running is not affected.
        The IUT sends a report once it has enough samples to fill it.
        When the test is stopped with UTP_Stop_Test, the IUT sends the remaining samples in a last
        report, which may hold fewer samples than a full report, before the response to
        UTP_Stop_Test.
        If the UTP transmit buffer has no room for it, the remaining samples are dropped.
        Samples are not guaranteed to be delivered: the IUT drops samples if it receives packets
        faster than it can report them or if the UTP transmit buffer is full.
        The reporting is only supported when the UTP messages are sent over HCI.
        Over OTA, the IUT rejects the message with UTP_Reject (Command Disallowed).

        RSSI reporting modes:
          NONE     0x00  RSSI reporting is disabled.
          REGULAR  0x01  Report the compensated RSSI in units of 0.001 dBm.
          RAW      0x02  Report the uncompensated RSSI in units of 0.001 dBm.

        Response: UTP_Accept, or UTP_Reject (for example, an unsupported reporting mode, or Command
          Disallowed over OTA).
        Default: RSSI reporting is disabled (none).
    """

    class RssiReportingMode(IntEnum):
        NONE = 0x00
        REGULAR = 0x01
        RAW = 0x02

    def __init__(self, mode: RssiReportingMode):
        self.mode = self.RssiReportingMode(mode)

    def help(self) -> str:
        return f"Set RSSI reporting (mode={self.mode.name})"

    def vendor_message(self) -> bytes:
        return struct.pack("<B", self.mode)


class VsSetTxMode(VsConfigMessage):
    vendor_opcode = 0x0C
    name = "UTP_VS_Set_TX_Mode"
    doc = """
        The UTP_VS_Set_TX_Mode message is used to select how the IUT schedules the packets of a
        transmitter test, which determines the duty cycle of the transmission.
        - Regular - The IUT sends one packet per packet interval, as defined for the UTP transmitter
          test.
        - Back-to-back - The IUT sends the packets back-to-back.
          The transmission of the next packet is started immediately after the previous transmission
          ended, resulting in the highest possible duty cycle.
        The mode applies to all transmitter tests started after the message was accepted.
        It has no effect on receiver tests or with the unmodulated carrier payload type.

        For the OTA transport, the duty cycle is reduced by the time needed for the ACL connection.

        Vendor specific transmit modes:
          REGULAR       0x00  One packet per packet interval. Default.
          BACK_TO_BACK  0x01  Back-to-back packets, minimal gap between the end of one packet and
                              the start of the next.

        Response: UTP_Accept, or UTP_Reject (for example, unsupported mode or invalid payload
          length).
        Default: The default mode is regular.
    """

    class VsTxMode(IntEnum):
        REGULAR = 0x00
        BACK_TO_BACK = 0x01

    def __init__(self, mode: VsTxMode):
        self.mode = self.VsTxMode(mode)

    def help(self) -> str:
        return f"Set TX mode (mode={self.mode.name})"

    def vendor_message(self) -> bytes:
        return struct.pack("<B", self.mode)


class VsSetRejectMode(VsConfigMessage):
    vendor_opcode = 0x0D
    name = "UTP_VS_Set_Reject_Mode"
    doc = """
        The UTP_VS_Set_Reject_Mode message is used to select the format of the UTP_Reject (0x13)
        messages sent by the IUT.
        The UTP_Reject message defined in the `Bluetooth Core Specification`_, Vol 6, Part F,
        Section 5.5.2 only carries the opcode of the rejected message and the error code.
        When the tester sends a vendor specific message, the opcode is 0xFF or 0xFE for every
        vendor_opcode, so the tester cannot tell which vendor specific message was rejected.
        When the vendor specific reject mode is enabled, the IUT sends the UTP_VS_Reject message
        instead of the UTP_Reject message.
        It uses the same opcode (0x13) and adds the company_id and the vendor_opcode of the rejected
        message after the fields of the UTP_Reject message.
        The IUT uses it for all rejected messages, both the ones defined by the `Bluetooth Core
        Specification`_ and the vendor specific ones.
        When the IUT rejects a message defined by the `Bluetooth Core Specification`_, the
        company_id field is 0x0000 and the vendor_opcode field is 0x00.
        The mode applies to the responses to all messages received after the message was accepted.
        If this message is rejected, the reject is sent in the mode that was in effect before.

        Vendor specific reject modes:
          DISABLED  0x00  Send UTP_Reject as defined by the Bluetooth Core Specification. Default.
          ENABLED   0x01  Send UTP_VS_Reject, which identifies the rejected vendor specific message.

        The UTP_VS_Reject message sent by the IUT when the vendor specific reject mode is enabled.
        The TLV Type is the UTP_Reject opcode (0x13) and the Length is 5. The first two fields are
        the same as in UTP_Reject, so a tester that only reads them can parse the message as
        UTP_Reject.
        tester_opcode (u1): Opcode of the tester's rejected message, as in UTP_Reject.
        error_code (u1): Error code, as in UTP_Reject.
        company_id (u2): company_id of the rejected message, also if the company_id is not
          supported. 0x0000 if the rejected message is not a vendor specific message, or if its
          value is shorter than the 2 octets of a company_id.
        vendor_opcode (u1): vendor_opcode of the rejected message, also if the vendor_opcode is not
          supported. 0x00 if the rejected message is not a Nordic vendor specific message: a message
          defined by the Bluetooth Core Specification, a vendor specific message with another
          company_id, or a Nordic vendor specific message whose value ends after the company_id, so
          that it has no vendor_opcode.

        Response: UTP_Accept, or UTP_Reject (for example, unsupported mode or invalid payload
          length).
        Default: The vendor specific reject mode is disabled.
    """

    class VsRejectMode(IntEnum):
        DISABLED = 0x00
        ENABLED = 0x01

    def __init__(self, mode: VsRejectMode):
        self.mode = self.VsRejectMode(mode)

    def help(self) -> str:
        return f"Set reject mode (mode={self.mode.name})"

    def vendor_message(self) -> bytes:
        return struct.pack("<B", self.mode)


class VsSetPhy(VsConfigMessage):
    vendor_opcode = 0x0E
    name = "UTP_VS_Set_PHY"
    doc = """
        The UTP_VS_Set_PHY message is used to set the PHY of the IUT to a vendor specific PHY.
        This message is compatible with UTP_Set_PHY and can be used as a drop-in replacement: the
        lower values are identical to the ones defined for UTP_Set_PHY (`Bluetooth Core
        Specification`_, Vol 6, Part F, Section 5.3.1).
        The vendor specific PHYs are allocated at the upper end of the value range (0xFF downwards).
        This configuration overrides any configuration set through the ``UTP_Set_PHY`` message, and
        the other way around.

        Vendor specific PHY types:
          LE_1M          0x01  LE 1M PHY.
          LE_2M          0x02  LE 2M PHY.
          LE_CODED_S8    0x03  LE Coded PHY with S=8 data coding.
          LE_CODED_S2    0x04  LE Coded PHY with S=2 data coding.
          IEEE_802_15_4  0xFC  250 kbit/s IEEE 802.15.4 PHY.
          NRF_250K       0xFD  250 kbit/s Nordic proprietary PHY (deprecated).
          NRF_2M         0xFE  2 Mbit/s Nordic proprietary PHY.
          NRF_1M         0xFF  1 Mbit/s Nordic proprietary PHY.

        Response: UTP_Accept, or UTP_Reject (for example, unsupported PHY).
        Default: The default of the UTP_Set_PHY is used.
    """

    class VsPhyType(IntEnum):
        LE_1M = 0x01
        LE_2M = 0x02
        LE_CODED_S8 = 0x03
        LE_CODED_S2 = 0x04
        IEEE_802_15_4 = 0xFC
        NRF_250K = 0xFD
        NRF_2M = 0xFE
        NRF_1M = 0xFF

    def __init__(self, phy: VsPhyType):
        self.phy = self.VsPhyType(phy)

    def help(self) -> str:
        return f"Set PHY (phy={self.phy.name})"

    def vendor_message(self) -> bytes:
        return struct.pack("<B", self.phy)
