"""
Copyright (c) 2026 Nordic Semiconductor ASA

SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

Find the commands of a program in the text of a command block.
"""

from __future__ import annotations

from collections.abc import Iterable, Iterator

PROMPTS = ("$ ", "> ")


def command_from_line(text: str, program: str) -> str | None:
    """Return the command of the program on the line, without any $ or > prompt, or None."""
    for prompt in PROMPTS:
        if text.startswith(prompt):
            text = text[len(prompt) :].lstrip()
            break
    if text.startswith(f"{program} "):
        return text.strip()
    return None


def iter_commands(lines: Iterable[str], program: str) -> Iterator[tuple[int, str]]:
    """Yield the index of the first line and the text of each command of the program.

    Lines that end with a backslash are joined with the next line.
    """
    pending = ""
    pending_index = 0
    for index, line in enumerate(lines):
        text = line.strip()
        if pending:
            text = f"{pending} {text}"
        elif not text:
            continue
        else:
            pending_index = index

        if text.endswith("\\") and not text.endswith("\\\\"):
            pending = text[:-1].rstrip()
            continue
        pending = ""

        command = command_from_line(text, program)
        if command is not None:
            yield pending_index, command

    if pending:
        command = command_from_line(pending, program)
        if command is not None:
            yield pending_index, command
