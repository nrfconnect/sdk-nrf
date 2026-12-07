"""
Copyright (c) 2026 Nordic Semiconductor ASA

SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

The source of ``west-command`` blocks: links to the documentation of west commands.

The commands aren't validated. Each command maps to the target of a ``:ref:`` role in
``refs.yml``, which an option of the command can refine.
"""

from __future__ import annotations

import functools
import re
import shlex
from collections.abc import Callable
from pathlib import Path
from typing import Any

import yaml
from command_block.commands import iter_commands
from command_block.source import DocsLink, ToolSource
from docutils import nodes
from sphinx.environment import BuildEnvironment

REFS_FILE = Path(__file__).resolve().parent / "refs.yml"

# Options of west itself, before the command, which take a value
GLOBAL_OPTIONS_WITH_VALUE = {"-z", "--zephyr-base"}

# Placeholders that contain whitespace, such as <build dir>, which must stay a single token
SPACED_PLACEHOLDER_RE = re.compile(r"<[^<>\s][^<>]*\s[^<>]*[^<>\s]>")


class CommandRef:
    """The documentation target of a west command and the targets of its options."""

    def __init__(self, ref: str, options: dict[str, str] | None = None):
        self.ref = ref
        self.options = options or {}

    def target(self, arguments: list[str]) -> str:
        """The target of the first option in the list that the arguments use, or the ref."""
        if "--" in arguments:
            west_arguments = arguments[: arguments.index("--")]
            passes_cmake_arguments = True
        else:
            west_arguments = arguments
            passes_cmake_arguments = False
        used = {argument.partition("=")[0] for argument in west_arguments}
        for option, target in self.options.items():
            if option in used or (option == "--" and passes_cmake_arguments):
                return target
        return self.ref


def load_refs(path: str = str(REFS_FILE)) -> dict[str, CommandRef]:
    """Return the documentation target of each west command from the YAML file."""
    return _load_refs(path, Path(path).stat().st_mtime_ns)


@functools.cache
def _load_refs(path: str, _mtime_ns: int) -> dict[str, CommandRef]:
    data = yaml.safe_load(Path(path).read_text(encoding="utf-8")) or {}
    refs = {}
    for command, entry in data.items():
        if isinstance(entry, str):
            refs[str(command)] = CommandRef(entry)
        else:
            refs[str(command)] = CommandRef(str(entry["ref"]), dict(entry.get("options") or {}))
    return refs


def tokenize(command: str) -> list[str]:
    """Split a command like a POSIX shell, or at whitespace if it isn't valid shell syntax."""
    command = SPACED_PLACEHOLDER_RE.sub(lambda m: re.sub(r"\s+", "_", m.group(0)), command)
    try:
        return shlex.split(command)
    except ValueError:
        return command.split()


def command_target(refs: dict[str, CommandRef], tokens: list[str]) -> str | None:
    """Return the documentation target of a tokenized west command, or None if it has none."""
    index = 1
    while index < len(tokens) and tokens[index].startswith("-"):
        index += 2 if tokens[index] in GLOBAL_OPTIONS_WITH_VALUE else 1
    if index >= len(tokens) or tokens[index] not in refs:
        return None
    return refs[tokens[index]].target(tokens[index + 1 :])


class WestSource(ToolSource):
    name = "west"
    docs_label = "Open the west command documentation."

    def check(
        self,
        env: BuildEnvironment,
        text: str,
        *,
        platform: str | None,
        attributes: dict[str, Any],
        location: Callable[[int], nodes.Element],
        prefix: str = "",
    ) -> list[DocsLink]:
        if not env.config.west_command_links:
            return []
        env.note_dependency(env.config.west_command_refs)
        refs = load_refs(env.config.west_command_refs)
        links: list[DocsLink] = []
        for _index, command in iter_commands(text.split("\n"), "west"):
            target = command_target(refs, tokenize(command))
            if target and DocsLink(ref=target) not in links:
                links.append(DocsLink(ref=target))
        return links
