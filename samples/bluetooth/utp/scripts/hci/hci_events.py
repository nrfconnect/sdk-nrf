#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

"""HCI event classes."""

import struct
from typing import NamedTuple

# HCI events
EVT_COMMAND_COMPLETE = 0x0E
EVT_COMMAND_STATUS = 0x0F
EVT_LE_META = 0x3E

# HCI LE subevents
SUBEVT_LE_UTP_RECEIVE = 0x36
SUBEVT_LE_CS_SUBEVENT_RESULT = 0x31
SUBEVT_LE_CS_SUBEVENT_RESULT_CONTINUE = 0x32
SUBEVT_LE_CS_TEST_END_COMPLETE = 0x33


def parse_tlvs(data: bytes) -> list[tuple[int, bytes]]:
    """Split UTP data into a list of (opcode, value)."""
    tlvs = []
    i = 0
    # Length of the type and length fields.
    tl_length = 3
    while i < len(data):
        if i + tl_length > len(data):
            raise RuntimeError("Malformed UTP data: incomplete TLV header")
        opcode, v_length = struct.unpack_from("<BH", data, i)
        i += tl_length
        if i + v_length > len(data):
            raise RuntimeError(f"Malformed UTP data: incomplete value of TLV 0x{opcode:02x}")
        tlvs.append((opcode, data[i : i + v_length]))
        i += v_length
    return tlvs


class HciEvent:
    """Base class of the HCI events. Unknown events are instances of this class."""

    def __init__(self, code: int, params: bytes):
        self.code = code
        self.params = params

    @staticmethod
    def parse(code: int, params: bytes) -> "HciEvent":
        """Create the event class instance that matches the event code (and LE subevent)."""
        if code == EVT_COMMAND_COMPLETE:
            return CommandCompleteEvent(code, params)
        if code == EVT_COMMAND_STATUS:
            return CommandStatusEvent(code, params)
        if code == EVT_LE_META:
            if params and params[0] == SUBEVT_LE_UTP_RECEIVE:
                return LeUtpReceiveEvent(code, params)
            if params and params[0] in (
                SUBEVT_LE_CS_SUBEVENT_RESULT,
                SUBEVT_LE_CS_SUBEVENT_RESULT_CONTINUE,
            ):
                return LeCsSubeventResultEvent(code, params)
            return LeMetaEvent(code, params)
        return HciEvent(code, params)


class CommandStatusEvent(HciEvent):
    def __init__(self, code: int, params: bytes):
        super().__init__(code, params)
        self.status, self.num_commands, self.opcode = struct.unpack_from("<BBH", params)


class CommandCompleteEvent(HciEvent):
    def __init__(self, code: int, params: bytes):
        super().__init__(code, params)
        self.num_commands, self.opcode, self.status = struct.unpack_from("<BHB", params)
        self.return_params = params[3:]


class LeMetaEvent(HciEvent):
    """LE meta event without a dedicated class."""

    def __init__(self, code: int, params: bytes):
        super().__init__(code, params)
        if not params:
            raise RuntimeError("Malformed LE meta event: no subevent code")
        self.subevent = params[0]


class LeUtpReceiveEvent(LeMetaEvent):
    def __init__(self, code: int, params: bytes):
        super().__init__(code, params)
        if len(params) < 2:
            raise RuntimeError("Malformed LE UTP Receive event: incomplete UTP header")
        utp_data_length = params[1]
        if len(params) < 2 + utp_data_length:
            raise RuntimeError("Malformed LE UTP Receive event: incomplete UTP data")
        self.tlvs = parse_tlvs(params[2 : 2 + utp_data_length])


class CsStep(NamedTuple):
    """A CS step reported in a LE CS Subevent Result event."""

    mode: int
    channel: int
    data: bytes


class LeCsSubeventResultEvent(LeMetaEvent):
    """LE CS Subevent Result and LE CS Subevent Result Continue events.

    Both carry the done statuses and the reported CS steps. Only the first has the procedure
    counter, the frequency compensation and the reference power level, which are None in the
    Continue event.
    """

    # The parameters after the subevent code, up to the steps
    _RESULT_HEADER = struct.Struct("<HBHHhbBBBBB")
    _CONTINUE_HEADER = struct.Struct("<HBBBBBB")

    DONE_STATUS = {0x0: "complete", 0x1: "partial", 0xF: "aborted"}

    # Frequency_Compensation value when it is not available, or the role is not initiator
    # (0xC000 as a signed 16-bit value)
    FREQUENCY_COMPENSATION_NOT_AVAILABLE = -0x4000

    def __init__(self, code: int, params: bytes):
        super().__init__(code, params)
        self.is_continue = self.subevent == SUBEVT_LE_CS_SUBEVENT_RESULT_CONTINUE
        header = self._CONTINUE_HEADER if self.is_continue else self._RESULT_HEADER
        if len(params) < 1 + header.size:
            raise RuntimeError("Malformed LE CS Subevent Result event: incomplete header")
        fields = header.unpack_from(params, 1)
        if self.is_continue:
            self.conn_handle, self.config_id = fields[:2]
            self.start_acl_conn_event_counter = None
            self.procedure_counter = None
            self.frequency_compensation = None
            self.reference_power_level = None
            rest = fields[2:]
        else:
            (
                self.conn_handle,
                self.config_id,
                self.start_acl_conn_event_counter,
                self.procedure_counter,
                self.frequency_compensation,
                self.reference_power_level,
            ) = fields[:6]
            rest = fields[6:]
        (
            self.procedure_done_status,
            self.subevent_done_status,
            self.abort_reason,
            self.num_antenna_paths,
            self.num_steps_reported,
        ) = rest
        self.steps = self._parse_steps(params[1 + header.size :])

    def _parse_steps(self, data: bytes) -> list[CsStep]:
        """Return the reported steps."""
        steps = []
        i = 0
        for _ in range(self.num_steps_reported):
            if i + 3 > len(data) or i + 3 + data[i + 2] > len(data):
                raise RuntimeError("Malformed LE CS Subevent Result event: incomplete step")
            mode, channel, length = data[i : i + 3]
            steps.append(CsStep(mode, channel, data[i + 3 : i + 3 + length]))
            i += 3 + length
        return steps

    def __str__(self) -> str:
        """Return the text printed for a subevent result of a CS test (the results arrive
        without a request)."""
        done = self.done_status_name
        name = "LE_CS_Subevent_Result_Continue" if self.is_continue else "LE_CS_Subevent_Result"
        text = (
            f"\nReport: {name}: procedure {done(self.procedure_done_status)}, "
            f"subevent {done(self.subevent_done_status)}, abort reason 0x{self.abort_reason:02x}, "
            f"{self.num_antenna_paths} antenna path(s), {self.num_steps_reported} step(s)"
        )
        if not self.is_continue:
            if self.frequency_compensation == self.FREQUENCY_COMPENSATION_NOT_AVAILABLE:
                compensation = "not available"
            else:
                # In units of 0.01 ppm
                compensation = f"{self.frequency_compensation / 100:.2f} ppm"
            text += (
                f"\n  procedure counter {self.procedure_counter}, "
                f"frequency compensation {compensation}, "
                f"reference power {self.reference_power_level} dBm"
            )
        for i, step in enumerate(self.steps):
            text += (
                f"\n  step {i}: mode {step.mode}, channel {step.channel}, data 0x{step.data.hex()}"
            )
        return text

    @classmethod
    def done_status_name(cls, status: int) -> str:
        return cls.DONE_STATUS.get(status, f"0x{status:x}")
