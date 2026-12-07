"""
Copyright (c) 2026 Nordic Semiconductor ASA

SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

Sphinx extension that provides the ``west-command`` directive.

It is a command block (see :mod:`command_block.directive`) for west commands. Its documentation
button opens the documentation of the first west command in the block that has a target in
``refs.yml``. Zephyr targets resolve through intersphinx to the Zephyr documentation that is built
with this documentation. A target that doesn't resolve is reported like an undefined label.

The commands aren't validated.

Example of use:

.. west-command::
   :values: board_target=nrf54l15dk/nrf54l15/cpuapp

   west build -b <board_target> -p

Configuration:

``west_command_links``
   Whether blocks link to the documentation of their commands. The default is ``True``.
``west_command_refs``
   The YAML file that maps west commands to documentation targets. The default is the
   ``refs.yml`` file of the extension.
"""

from typing import Any

from command_block.directive import CommandBlock
from command_block.source import register
from sphinx.application import Sphinx

from west_command.source import REFS_FILE, WestSource

__version__ = "0.1.0"


class WestCommand(CommandBlock):
    """A command block for west commands."""

    tool = WestSource.name


def setup(app: Sphinx) -> dict[str, Any]:
    app.setup_extension("command_block")
    app.add_config_value("west_command_links", True, "env", types=bool)
    app.add_config_value("west_command_refs", str(REFS_FILE), "env")

    register(WestSource())
    app.add_directive("west-command", WestCommand)

    return {
        "version": __version__,
        "parallel_read_safe": True,
        "parallel_write_safe": True,
    }
