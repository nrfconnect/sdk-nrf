#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

"""UTP configuration messages: they set up the test parameters."""

import struct
from enum import IntEnum

from hci.utp_base import UtpMessage

CATEGORY = "UTP configuration messages"


class SetRfChannel(UtpMessage):
    opcode = 0x01
    name = "UTP_Set_RF_Channel"
    doc = """
        Extracted from the Bluetooth Core Specification v7.0 (Vol 6, Part F, Section 5.3.1):

        Used to set the RF channel.

        RF_Channel (1 octet): N = 0x00 to 0x4E. Frequency used to transmit and receive
        RFPHY test packets: (N + 2402) MHz. Available range: 2402 MHz to 2480 MHz.
    """

    def __init__(self, rf_channel: int):
        self.rf_channel = rf_channel

    def help(self) -> str:
        return f"Set RF channel to {self.rf_channel} ({2402 + self.rf_channel} MHz)"

    def value(self) -> bytes:
        return struct.pack("<B", self.rf_channel)


class SetPacketPayload(UtpMessage):
    opcode = 0x02
    name = "UTP_Set_Packet_Payload"
    doc = """
        Extracted from the Bluetooth Core Specification v7.0 (Vol 6, Part F, Section 5.3.2):

        Used to set the packet payload.

        Packet_Payload (1 octet):
          0x00  PRBS9 sequence '11111111100000111101...' (in transmission order)
          0x01  Repeated '11110000' (in transmission order) sequence
          0x02  Repeated '10101010' (in transmission order) sequence
          0x03  PRBS15 sequence
          0x04  Repeated '11111111' (in transmission order) sequence
          0x05  Repeated '00000000' (in transmission order) sequence
          0x06  Repeated '00001111' (in transmission order) sequence
          0x07  Repeated '01010101' (in transmission order) sequence
    """

    class Payload(IntEnum):
        PRBS9 = 0x00
        REPEATED_11110000 = 0x01
        REPEATED_10101010 = 0x02
        PRBS15 = 0x03
        REPEATED_11111111 = 0x04
        REPEATED_00000000 = 0x05
        REPEATED_00001111 = 0x06
        REPEATED_01010101 = 0x07

    def __init__(self, packet_payload: Payload):
        self.packet_payload = self.Payload(packet_payload)

    def help(self) -> str:
        return f"Set packet payload pattern to {self.packet_payload.name}"

    def value(self) -> bytes:
        return struct.pack("<B", self.packet_payload)


class SetPayloadLength(UtpMessage):
    opcode = 0x03
    name = "UTP_Set_Payload_Length"
    doc = """
        Extracted from the Bluetooth Core Specification v7.0 (Vol 6, Part F, Section 5.3.3):

        Used to set the payload length for the GFSK PHYs.

        Payload_Length (2 octets): Length, in octets, of the payload data in each RFPHY
        test packet. Range: 0x0000 to 0x00FF.
    """

    def __init__(self, payload_length: int):
        self.payload_length = payload_length

    def help(self) -> str:
        return f"Set payload length to {self.payload_length} octets"

    def value(self) -> bytes:
        return struct.pack("<H", self.payload_length)


class SetPhy(UtpMessage):
    opcode = 0x04
    name = "UTP_Set_PHY"
    doc = """
        Extracted from the Bluetooth Core Specification v7.0 (Vol 6, Part F, Section 5.3.4):

        Used to set the PHY for test packets. If OTA mode is being used, the PHY used by
        the ACL shall not be affected by this message.

        PHY (1 octet):
          0x01  LE 1M PHY
          0x02  LE 2M PHY
          0x03  LE Coded PHY with S=8 data coding
          0x04  LE Coded PHY with S=2 data coding
          0x05  LE HDT PHY
    """

    class Phy(IntEnum):
        LE_1M = 0x01
        LE_2M = 0x02
        LE_CODED_S8 = 0x03
        LE_CODED_S2 = 0x04

    def __init__(self, phy: Phy):
        self.phy = self.Phy(phy)

    def help(self) -> str:
        return f"Set PHY to {self.phy.name}"

    def value(self) -> bytes:
        return struct.pack("<B", self.phy)


class SetPacketCount(UtpMessage):
    opcode = 0x0B
    name = "UTP_Set_Packet_Count"
    doc = """
        Extracted from the Bluetooth Core Specification v7.0 (Vol 6, Part F, Section 5.3.10):

        Used to set the number of packets sent in transmitter tests by the IUT or sent in
        receiver tests by the Lower Tester.

        Packet_Count (4 octets):
          0x00000000  Packets transmitted continuously until explicitly stopped by sending
                      the UTP_Stop_Test message
          0xXXXXXXXX  Number of test packets to be transmitted during the test
    """

    def __init__(self, packet_count: int):
        self.packet_count = packet_count

    def help(self) -> str:
        count = self.packet_count or "0 (unlimited)"
        return f"Set number of packets to {count}"

    def value(self) -> bytes:
        return struct.pack("<I", self.packet_count)


class SetCteLength(UtpMessage):
    opcode = 0x06
    name = "UTP_Set_CTE_Length"
    doc = """
        Extracted from the Bluetooth Core Specification v7.0 (Vol 6, Part F, Section 5.3.6):

        Used to set the CTE length.

        CTE_Length (1 octet):
          0x00          Do not transmit a Constant Tone Extension, or do not expect a
                        Constant Tone Extension in a receiver test
          0x02 to 0x14  Length of the Constant Tone Extension in 8 us units
    """

    def __init__(self, cte_length: int):
        """cte_length: 0 (no CTE) or 2 to 20, in units of 8 us."""
        self.cte_length = cte_length

    def help(self) -> str:
        if not self.cte_length:
            return "Disable the CTE"
        return f"Set CTE length to {self.cte_length} ({self.cte_length * 8} us)"

    def value(self) -> bytes:
        return struct.pack("<B", self.cte_length)


class SetCteType(UtpMessage):
    opcode = 0x07
    name = "UTP_Set_CTE_Type"
    doc = """
        Extracted from the Bluetooth Core Specification v7.0 (Vol 6, Part F, Section 5.3.7):

        Used to set the CTE type of the transmitter or the CTE type expected by the receiver.

        CTE_Type (1 octet):
          0x00  AoA Constant Tone Extension
          0x01  AoD Constant Tone Extension with 1 us slots
          0x02  AoD Constant Tone Extension with 2 us slots
    """

    class CteType(IntEnum):
        AOA = 0x00
        AOD_1US = 0x01
        AOD_2US = 0x02

    def __init__(self, cte_type: CteType):
        self.cte_type = self.CteType(cte_type)

    def help(self) -> str:
        return f"Set CTE type to {self.cte_type.name}"

    def value(self) -> bytes:
        return struct.pack("<B", self.cte_type)


class SetTxPowerLevel(UtpMessage):
    opcode = 0x0C
    name = "UTP_Set_Tx_Power_Level"
    doc = """
        Extracted from the Bluetooth Core Specification v7.0 (Vol 6, Part F, Section 5.3.11):

        Used to set the IUT's transmit power.

        Tx_Power_Level (1 octet):
          0x80 (min) to 0x14 (max)  Power level to use (signed integer, range -127 to +20,
                                    unit dBm). If this level is not supported, use the
                                    nearest supported level
          0x7E                      Use the minimum transmit power level the IUT supports
          0x7F                      Use the maximum transmit power level the IUT supports
    """

    class Level(IntEnum):
        MINIMUM = 0x7E
        MAXIMUM = 0x7F

    def __init__(self, tx_power_level: Level):
        """tx_power_level: -127 to 20 dBm, or MINIMUM / MAXIMUM of what the IUT supports."""
        self.tx_power_level = tx_power_level

    def help(self) -> str:
        if self.tx_power_level in self.Level:
            level = self.Level(self.tx_power_level).name.lower()
            return f"Set TX power to the {level} the IUT supports"
        return f"Set TX power to {self.tx_power_level} dBm"

    def value(self) -> bytes:
        return struct.pack("<b", self.tx_power_level)


class SetOtaExclusionPeriod(UtpMessage):
    opcode = 0x0D
    name = "UTP_Set_OTA_Exclusion_Period"
    doc = """
        Extracted from the Bluetooth Core Specification v7.0 (Vol 6, Part F, Section 5.3.12):

        Used to configure the time from each ACL anchor point until test packets may be
        sent via the OTA transport.

        OTA_Exclusion_Period (1 octet): 0x03 to 0xFF. Time after the start of each connection
        event before the first test packet may be transmitted. Unit: 625 us.
    """

    def __init__(self, ota_exclusion_period: int):
        """ota_exclusion_period: at least 3."""
        self.ota_exclusion_period = ota_exclusion_period

    def help(self) -> str:
        return f"Set OTA exclusion period to {self.ota_exclusion_period}"

    def value(self) -> bytes:
        return struct.pack("<B", self.ota_exclusion_period)
