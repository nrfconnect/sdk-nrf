#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

"""Channel Sounding (CS) test HCI commands
(Bluetooth Core, Vol 4, Part E, Sections 7.8.142 and 7.8.143).

These are plain HCI commands, not UTP messages. The controller must be built with
CONFIG_BT_CTLR_CHANNEL_SOUNDING=y and CONFIG_BT_CTLR_CHANNEL_SOUNDING_TEST=y, which the
overlay-cs.conf file of the sample enables.
"""

import struct
from enum import IntEnum

import serial

from hci import transport
from hci.command import ChannelList, Command
from hci.hci_events import SUBEVT_LE_CS_TEST_END_COMPLETE

CATEGORY = "Channel Sounding test commands"

OPCODE_LE_CS_TEST = 0x2095
OPCODE_LE_CS_TEST_END = 0x2096

NO_CHANNELS = ChannelList()
SNR_CONTROL_NOT_APPLIED = 0xFF

# Bits of Override_Config
OVERRIDE_CHANNEL_ARRAY = 1 << 0
OVERRIDE_MAIN_MODE_STEPS = 1 << 2

# Used when no channel array is given: all channels allowed by CS enabled in the channel map
# (channels 0, 1, 23, 24, 25, 77 and 78 are not used by CS), channel selection algorithm #3b
# and #3c shape 0 and jump 3.
DEFAULT_CHANNEL_MAP = bytes([252, 255, 127, 252, 255, 255, 255, 255, 255, 31])
DEFAULT_CHANNEL_SELECTION = bytes([0, 0, 3])


class Role(IntEnum):
    INITIATOR = 0
    REFLECTOR = 1


class MainModeType(IntEnum):
    MODE_1 = 1
    MODE_2 = 2
    MODE_3 = 3


class SubModeType(IntEnum):
    MODE_1 = 1
    MODE_2 = 2
    MODE_3 = 3
    UNUSED = 0xFF


class RttType(IntEnum):
    AA_ONLY = 0
    SOUNDING_32_BIT = 1
    SOUNDING_96_BIT = 2
    RANDOM_32_BIT = 3
    RANDOM_64_BIT = 4
    RANDOM_96_BIT = 5
    RANDOM_128_BIT = 6


class SyncPhy(IntEnum):
    LE_1M = 1
    LE_2M = 2
    LE_2M_2BT = 3


class ToneAntennaConfig(IntEnum):
    """Tone_Antenna_Config_Selection: the antenna configuration index, named A_B for the
    number of antennas of the initiator and the reflector."""

    ANTENNAS_1_1 = 0
    ANTENNAS_2_1 = 1
    ANTENNAS_3_1 = 2
    ANTENNAS_4_1 = 3
    ANTENNAS_1_2 = 4
    ANTENNAS_1_3 = 5
    ANTENNAS_1_4 = 6
    ANTENNAS_2_2 = 7


class TIpTime(IntEnum):
    """T_IP1_Time and T_IP2_Time in microseconds."""

    US_10 = 10
    US_20 = 20
    US_30 = 30
    US_40 = 40
    US_50 = 50
    US_60 = 60
    US_80 = 80
    US_145 = 145


class TFcsTime(IntEnum):
    """T_FCS_Time in microseconds."""

    US_15 = 15
    US_20 = 20
    US_30 = 30
    US_40 = 40
    US_50 = 50
    US_60 = 60
    US_80 = 80
    US_100 = 100
    US_120 = 120
    US_150 = 150


class TPmTime(IntEnum):
    """T_PM_Time in microseconds."""

    US_10 = 10
    US_20 = 20
    US_40 = 40


class TSwTime(IntEnum):
    """T_SW_Time in microseconds."""

    US_0 = 0
    US_1 = 1
    US_2 = 2
    US_4 = 4
    US_10 = 10


class CsTest(Command):
    opcode = OPCODE_LE_CS_TEST
    name = "LE CS Test"
    doc = """
        Start a CS test (Core Vol 4, Part E, 7.8.142): the IUT is the initiator or the reflector
        and runs a single CS procedure with the given parameters, without a connection.
        The first mode-0 channel is the first channel of the test. A reflector listens on it until
        it receives the first transmission of the initiator.

        The command returns immediately. The CS subevent results are printed as they arrive.
        The test completes when all results were reported, or stops with cs_test_end.
        A new test cannot be started while a test is running (Command Disallowed, 0x0C).

        Times are in microseconds: t_ip1 and t_ip2 are 10, 20, 30, 40, 50, 60, 80 or 145,
        t_fcs is 15, 20, 30, 40, 50, 60, 80, 100, 120 or 150, t_pm is 10, 20 or 40 and
        t_sw is 0, 1, 2, 4 or 10. The defaults of t_ip1, t_ip2, t_fcs and t_pm are the
        longest times, which any controller supports. t_sw is 0 by default, which is valid
        only without antenna switching, as with the default tone_antenna_config_selection
        (ANTENNAS_1_1). subevent_len is in microseconds and subevent_interval in units of 0.625 ms.
        max_num_subevents 0 means no limit. A non-zero subevent_interval is needed to run
        more than one subevent.

        channels: the channels of the test, in decimal, comma separated channels or ranges,
        e.g. 10,27 or 10-20,27. Without it, all channels allowed by CS are used.
        main_mode_steps: the number of main mode steps before a submode step, with sub_mode_type.
        0 means the controller chooses.
    """

    def __init__(
        self,
        role: Role,
        main_mode_type: MainModeType = MainModeType.MODE_2,
        sub_mode_type: SubModeType = SubModeType.UNUSED,
        main_mode_repetition: int = 0,
        mode_0_steps: int = 3,
        rtt_type: RttType = RttType.AA_ONLY,
        cs_sync_phy: SyncPhy = SyncPhy.LE_1M,
        cs_sync_antenna_selection: int = 1,
        subevent_len: int = 10000,
        subevent_interval: int = 250,
        max_num_subevents: int = 1,
        transmit_power_level: int = 0,
        t_ip1_time: TIpTime = TIpTime.US_145,
        t_ip2_time: TIpTime = TIpTime.US_145,
        t_fcs_time: TFcsTime = TFcsTime.US_150,
        t_pm_time: TPmTime = TPmTime.US_40,
        t_sw_time: TSwTime = TSwTime.US_0,
        tone_antenna_config_selection: ToneAntennaConfig = ToneAntennaConfig.ANTENNAS_1_1,
        cs_enhancements: int = 0,
        drbg_nonce: int = 0,
        channel_map_repetition: int = 3,
        channels: ChannelList = NO_CHANNELS,
        main_mode_steps: int = 0,
    ):
        self.role = Role(role)
        self.main_mode_type = MainModeType(main_mode_type)
        self.sub_mode_type = SubModeType(sub_mode_type)
        self.main_mode_repetition = main_mode_repetition
        self.mode_0_steps = mode_0_steps
        self.rtt_type = RttType(rtt_type)
        self.cs_sync_phy = SyncPhy(cs_sync_phy)
        self.cs_sync_antenna_selection = cs_sync_antenna_selection
        self.subevent_len = subevent_len
        self.subevent_interval = subevent_interval
        self.max_num_subevents = max_num_subevents
        self.transmit_power_level = transmit_power_level
        self.t_ip1_time = TIpTime(t_ip1_time)
        self.t_ip2_time = TIpTime(t_ip2_time)
        self.t_fcs_time = TFcsTime(t_fcs_time)
        self.t_pm_time = TPmTime(t_pm_time)
        self.t_sw_time = TSwTime(t_sw_time)
        self.tone_antenna_config_selection = ToneAntennaConfig(tone_antenna_config_selection)
        self.cs_enhancements = cs_enhancements
        self.drbg_nonce = drbg_nonce
        self.channel_map_repetition = channel_map_repetition
        self.channels = channels
        self.main_mode_steps = main_mode_steps
        if not 0 <= subevent_len < (1 << 24):
            raise ValueError("subevent_len does not fit in 3 octets")
        if len(channels) > 78:
            raise ValueError("too many channels")

    def help(self) -> str:
        channels = f", channels {list(self.channels)}" if self.channels else ""
        return (
            f"{self.role.name.lower()}, main mode {self.main_mode_type.name}, "
            f"{self.cs_sync_phy.name}, {self.rtt_type.name}, "
            f"{self.max_num_subevents} subevent(s){channels}"
        )

    def override(self) -> tuple[int, bytes]:
        """Return (Override_Config, Override_Parameters_Data)."""
        config = 0
        data = b""
        if self.channels:
            config |= OVERRIDE_CHANNEL_ARRAY
            data += bytes([len(self.channels)]) + self.channels
        else:
            data += DEFAULT_CHANNEL_MAP + DEFAULT_CHANNEL_SELECTION
        if self.main_mode_steps:
            config |= OVERRIDE_MAIN_MODE_STEPS
            data += bytes([self.main_mode_steps])
        return config, data

    def params(self) -> bytes:
        override_config, override_data = self.override()
        return (
            struct.pack(
                "<8B3sHBb",
                self.main_mode_type,
                self.sub_mode_type,
                self.main_mode_repetition,
                self.mode_0_steps,
                self.role,
                self.rtt_type,
                self.cs_sync_phy,
                self.cs_sync_antenna_selection,
                self.subevent_len.to_bytes(3, "little"),
                self.subevent_interval,
                self.max_num_subevents,
                self.transmit_power_level,
            )
            + struct.pack(
                "<9BHBHB",
                self.t_ip1_time,
                self.t_ip2_time,
                self.t_fcs_time,
                self.t_pm_time,
                self.t_sw_time,
                self.tone_antenna_config_selection,
                self.cs_enhancements,
                SNR_CONTROL_NOT_APPLIED,
                SNR_CONTROL_NOT_APPLIED,
                self.drbg_nonce,
                self.channel_map_repetition,
                override_config,
                len(override_data),
            )
            + override_data
        )

    def run(self, port: serial.Serial) -> int:
        print(f"Sending {self.name} (0x{self.opcode:04x}): {self.help()}")
        status, _ = transport.hci_command(port, self.opcode, self.params())
        if status != 0:
            raise RuntimeError(f"{self.name} failed: status 0x{status:02x}")
        print("Response: Command Complete, status 0x00. Results are printed as they arrive.")
        return status


class CsTestEnd(Command):
    opcode = OPCODE_LE_CS_TEST_END
    name = "LE CS Test End"
    doc = """
        Stop the CS test that is running (Core Vol 4, Part E, 7.8.143). The pending subevent
        results are printed, then the LE CS Test End Complete event arrives. The command fails
        with Command Disallowed (0x0C) if no test is running, for example because the test has
        already completed.
    """

    def help(self) -> str:
        return "Stop the CS test"

    def run(self, port: serial.Serial) -> int:
        print(f"Sending {self.name} (0x{self.opcode:04x})")
        status, params = transport.hci_command(
            port, self.opcode, completion_subevent=SUBEVT_LE_CS_TEST_END_COMPLETE
        )
        if status != 0:
            raise RuntimeError(f"{self.name} failed: status 0x{status:02x}")
        # params: subevent code, status
        end_status = params[1] if params and len(params) > 1 else 0
        if end_status != 0:
            raise RuntimeError(f"LE CS Test End Complete status 0x{end_status:02x}")
        print("Response: LE CS Test End Complete, status 0x00")
        return end_status
