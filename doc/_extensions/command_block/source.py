"""
Copyright (c) 2026 Nordic Semiconductor ASA

SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

The interface between the command block engine and the tools whose commands it shows.
"""

from __future__ import annotations

from collections.abc import Callable
from dataclasses import dataclass
from typing import Any

from docutils import nodes
from sphinx.environment import BuildEnvironment


@dataclass(frozen=True)
class DocsLink:
    """The documentation of a command, as an absolute URL or as the target of a std:ref."""

    url: str | None = None
    ref: str | None = None


class ToolSource:
    """The part of a command block that depends on the tool.

    A source finds the commands of its tool in the text of a block, validates them if it can,
    and returns the links to their documentation.
    """

    #: The name of the tool, also used as the type of the warnings of its blocks
    name = ""
    #: The accessible name of the documentation button
    docs_label = "Open the command documentation."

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
        """Check the commands in the text and return the links to their documentation.

        ``platform`` is the operating system whose values are filled in, or None.
        ``attributes`` are the ones that the directive of the tool sets on the block.
        ``location`` returns the location of a line of the text, for warnings.
        ``prefix`` starts every warning.
        """
        raise NotImplementedError


_SOURCES: dict[str, ToolSource] = {}


def register(source: ToolSource) -> None:
    _SOURCES[source.name] = source


def get(name: str) -> ToolSource:
    return _SOURCES[name]
