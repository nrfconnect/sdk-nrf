#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

"""H4 transport: send HCI commands and read events on a serial port."""

import queue
import struct
import threading
import time
from collections.abc import Callable, Iterator
from contextlib import contextmanager

import serial

from hci.hci_events import (
    CommandCompleteEvent,
    CommandStatusEvent,
    HciEvent,
    LeMetaEvent,
)

# H4 packet indicators
H4_CMD = 0x01
H4_EVT = 0x04

# HCI commands
OPCODE_RESET = 0x0C03
OPCODE_SET_EVENT_MASK = 0x0C01
OPCODE_LE_SET_EVENT_MASK = 0x2001


class EventReader(threading.Thread):
    """Reads all events from the port in a background thread.

    While a reader is running for a port, it is the only one that reads from the port;
    read_event() gets the events from a queue. This avoids two readers racing for the same
    bytes. on_event is called in the reader thread for each event. It returns True if it
    consumed the event (for example an unsolicited message), which is then not queued.
    """

    POLL_INTERVAL = 0.1

    def __init__(self, port: serial.Serial, on_event: Callable[[HciEvent], bool]):
        super().__init__(daemon=True)
        self.port = port
        self.on_event = on_event
        self.timeout = port.timeout or 5
        self.events: queue.Queue[HciEvent] = queue.Queue()
        self.error: Exception | None = None
        self._stop_requested = threading.Event()

    def start(self) -> None:
        # Short read timeout so that the thread notices a stop request quickly.
        self.port.timeout = self.POLL_INTERVAL
        super().start()

    def stop(self) -> None:
        self._stop_requested.set()
        self.join()
        self.port.timeout = self.timeout

    def _read_rest(self, n: int) -> bytes:
        """Read n bytes of a packet that has already started, with the full timeout."""
        data = b""
        deadline = time.monotonic() + self.timeout
        while len(data) < n:
            if time.monotonic() > deadline:
                raise RuntimeError("Timeout waiting for data from the device")
            data += self.port.read(n - len(data))
        return data

    def run(self) -> None:
        try:
            while not self._stop_requested.is_set():
                if self.port.read(1) != bytes([H4_EVT]):
                    continue
                code, length = self._read_rest(2)
                event = HciEvent.parse(code, self._read_rest(length))
                if not self.on_event(event):
                    self.events.put(event)
        except Exception as e:  # reported to the thread that calls read_event()
            self.error = e

    def get(self) -> HciEvent:
        try:
            return self.events.get(timeout=self.timeout)
        except queue.Empty:
            raise self.error or RuntimeError("Timeout waiting for data from the device") from None


_readers: dict[serial.Serial, EventReader] = {}


@contextmanager
def event_reader(port: serial.Serial, on_event: Callable[[HciEvent], bool]) -> Iterator[None]:
    """Read the events of the port in a background thread inside the with block.

    read_event() and everything built on it only work inside this block.
    """
    reader = EventReader(port, on_event)
    _readers[port] = reader
    reader.start()
    try:
        yield
    finally:
        del _readers[port]
        reader.stop()


def read_event(port: serial.Serial) -> HciEvent:
    """Return the next event the reader thread received (see event_reader())."""
    return _readers[port].get()


def send_command(port: serial.Serial, opcode: int, params: bytes = b"") -> None:
    packet = bytes([H4_CMD]) + struct.pack("<HB", opcode, len(params)) + params
    port.write(packet)


def hci_command(
    port: serial.Serial, opcode: int, params: bytes = b"", completion_subevent: int | None = None
) -> tuple[int, bytes | None]:
    """Send an HCI command and wait for its Command Complete or Command Status.

    If completion_subevent is given and the command succeeded, also wait for that LE meta
    subevent. Return (status, parameters of the subevent or None).
    """
    send_command(port, opcode, params)
    while True:
        event = read_event(port)
        if isinstance(event, (CommandCompleteEvent, CommandStatusEvent)) and event.opcode == opcode:
            break
    if event.status != 0 or completion_subevent is None:
        return event.status, None
    while True:
        event = read_event(port)
        if isinstance(event, LeMetaEvent) and event.subevent == completion_subevent:
            return 0, event.params


def hci_reset(port: serial.Serial) -> None:
    steps = (
        ("HCI Reset", OPCODE_RESET, b""),
        # LE Meta events (which carry LE UTP Receive) are disabled by default. Enable them,
        # and all LE subevents.
        ("Set Event Mask", OPCODE_SET_EVENT_MASK, b"\xff" * 8),
        ("LE Set Event Mask", OPCODE_LE_SET_EVENT_MASK, b"\xff" * 8),
    )
    for name, opcode, params in steps:
        print(f"{name}...", end=" ", flush=True)
        status, _ = hci_command(port, opcode, params)
        if status != 0:
            raise RuntimeError(f"{name} failed: status 0x{status:02x}")
        print("ok")
