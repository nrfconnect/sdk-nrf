"""
Copyright (c) 2026 Nordic Semiconductor ASA

SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

Sphinx extension with the engine of command blocks, such as ``nrfutil-command``.

It isn't listed in ``conf.py``. The extension of each tool loads it, registers the source of the
tool with :func:`command_block.source.register` and adds a subclass of
:class:`command_block.directive.CommandBlock` that names that source.
"""

from typing import Any

from sphinx.application import Sphinx

from command_block import directive

__version__ = "0.1.0"


def setup(app: Sphinx) -> dict[str, Any]:
    directive.setup(app)
    return {
        "version": __version__,
        "parallel_read_safe": True,
        "parallel_write_safe": True,
    }
