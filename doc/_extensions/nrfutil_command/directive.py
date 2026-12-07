"""
Copyright (c) 2026 Nordic Semiconductor ASA

SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

The ``nrfutil-command`` directive.

It is a command block (see :mod:`command_block.directive`) for nrfutil commands, which in addition:

* validates every ``nrfutil`` command in the block against a snapshot of the ``--json-args``
  output of the pinned nrfutil versions, unless the ``:no-validate:`` option is set,
* accepts placeholders such as ``<serial_number>`` as any value,
* links the documentation button to the nRF Util documentation of the first documented command.

Both forms of each command are validated: with placeholders and with the example values, for
each operating system that has values.

The validation and the documentation button need ``nrfutil_command_check``, which the
``NRFUTIL_COMMAND_CHECK`` CMake option sets. The snapshot is generated when the build starts if it
doesn't hold the pinned versions. This needs nrfutil on the PATH. Without it, the build warns.

Validation problems are reported as Sphinx warnings at the file and line of the command.
Commands inside ``Windows``, ``Linux`` and ``macOS`` tabs are validated only if the snapshot comes
from that operating system, because the ``--json-args`` output differs between operating systems.
The ``:os:`` option sets the operating systems of a block instead, for example ``:os: windows``.
"""

from __future__ import annotations

from typing import Any

from command_block import source
from command_block.directive import CommandBlock
from docutils.parsers.rst import directives
from sphinx.application import Sphinx

from nrfutil_command import specs
from nrfutil_command.source import NrfutilSource, prepare_snapshot


class NrfutilCommand(CommandBlock):
    """A command block for nrfutil commands, validated during the documentation build."""

    tool = NrfutilSource.name
    option_spec = {
        **CommandBlock.option_spec,
        "no-validate": directives.flag,
        "os": lambda value: directives.choice(value, tuple(specs.OS_OPTIONS)),
    }

    def tool_attributes(self) -> dict[str, Any]:
        return {"validate": "no-validate" not in self.options, "platforms": self._platforms()}

    def _platforms(self) -> list[str] | None:
        """The operating systems of the block, from the :os: option or the enclosing tab."""
        if "os" in self.options:
            return sorted(specs.OS_OPTIONS[self.options["os"]])
        # sphinx-tabs keeps the open tab sets in tabs_stack. The last title of each set is the tab
        # being parsed, because a title is added before the content of its tab is parsed.
        temp_data = self.env.temp_data
        for tabs_id in reversed(temp_data.get("tabs_stack", [])):
            titles = temp_data.get(f"tabs_{tabs_id}", {}).get("tab_titles", [])
            if titles and titles[-1][1].astext() in specs.TAB_PLATFORMS:
                return [specs.TAB_PLATFORMS[titles[-1][1].astext()]]
        return None


def setup(app: Sphinx) -> dict[str, Any]:
    app.setup_extension("command_block")
    app.add_config_value("nrfutil_command_check", False, "env", types=bool)
    app.add_config_value("nrfutil_command_specs", "", "env")
    app.add_config_value("nrfutil_command_urls", str(specs.COMMAND_URLS_FILE), "env")
    app.add_config_value("nrfutil_command_links", True, "env")
    app.add_config_value("nrfutil_command_regenerate", True, "env", types=bool)
    app.add_config_value("nrfutil_command_nrfutil", "nrfutil", "")

    source.register(NrfutilSource())
    app.add_directive("nrfutil-command", NrfutilCommand)
    app.connect("builder-inited", prepare_snapshot)

    return {
        "version": "0.1",
        "parallel_read_safe": True,
        "parallel_write_safe": True,
    }
