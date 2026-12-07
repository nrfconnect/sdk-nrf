"""
Copyright (c) 2026 Nordic Semiconductor ASA

SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

The source of ``nrfutil-command`` blocks: validation against the snapshot of the pinned nrfutil
versions, and links to the nRF Util documentation.
"""

from __future__ import annotations

import functools
import shutil
from collections.abc import Callable
from pathlib import Path
from typing import Any

from command_block.source import DocsLink, ToolSource
from docutils import nodes
from sphinx.application import Sphinx
from sphinx.environment import BuildEnvironment
from sphinx.util import logging

from nrfutil_command import specs
from nrfutil_command.generate import SnapshotError, generate
from nrfutil_command.walker import ValidationError, iter_commands, validate_command

logger = logging.getLogger(__name__)

# The snapshot directory selected for the build and its stamp, set when the build starts
ENV_ATTRIBUTE = "nrfutil_command_snapshot"


class NrfutilSource(ToolSource):
    name = "nrfutil"
    docs_label = "Open the nRF Util command documentation."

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
        """Validate the commands in text and return the links to their documentation.

        Commands are validated only if the snapshot comes from one of the operating systems of the
        block, because the ``--json-args`` output differs between operating systems.
        """
        snapshot = _snapshot(*getattr(env, ENV_ATTRIBUTE, ("", 0)))
        if snapshot is None:
            return []
        platforms = [platform] if platform else attributes["platforms"]
        report = attributes["validate"] and (platforms is None or snapshot.platform in platforms)
        base_url, urls = specs.load_command_urls(env.config.nrfutil_command_urls)
        links: list[DocsLink] = []

        for index, command in iter_commands(text.split("\n")):
            try:
                context = validate_command(command, snapshot.core, snapshot.program)
            except ValidationError as e:
                if report:
                    logger.warning(
                        "%s%s\nnRF Util command: %s",
                        prefix,
                        e,
                        command,
                        location=location(index),
                        type="nrfutil",
                        subtype="command",
                    )
                if e.context is None:
                    continue
                context = e.context

            if env.config.nrfutil_command_links:
                url = specs.command_url(base_url, urls, context.subcommand_path())
                if url and DocsLink(url=url) not in links:
                    links.append(DocsLink(url=url))
        return links


@functools.cache
def _snapshot(directory: str, _stamp: int) -> specs.Snapshot | None:
    """Load the snapshot. The stamp makes a regenerated snapshot load again in the same process."""
    if not directory:
        return None
    try:
        return specs.Snapshot.load(Path(directory))
    except ValidationError:
        return None


def _stamp(directory: Path) -> int:
    try:
        return (directory / specs.MANIFEST_FILE).stat().st_mtime_ns
    except OSError:
        return 0


def _no_snapshot(message: str) -> None:
    logger.warning(
        "nrfutil commands are not validated: %s", message, type="nrfutil", subtype="snapshot"
    )


def prepare_snapshot(app: Sphinx) -> None:
    """Generate the snapshot if it doesn't hold the pinned versions, and select it for the build.

    Without nrfutil_command_regenerate, the configured snapshot is used as it is.
    """
    setattr(app.env, ENV_ATTRIBUTE, ("", 0))
    if not app.config.nrfutil_command_check:
        return
    if not app.config.nrfutil_command_specs:
        _no_snapshot("nrfutil_command_specs is not set")
        return
    directory = Path(app.config.nrfutil_command_specs)

    if app.config.nrfutil_command_regenerate:
        platform = specs.host_platform()
        core_version = specs.load_core_version()
        pins = specs.load_pinned_versions()
        current = _snapshot(str(directory), _stamp(directory))

        if current is None or not current.matches(core_version, pins, platform):
            nrfutil = app.config.nrfutil_command_nrfutil
            if shutil.which(nrfutil) is None:
                _no_snapshot(
                    f"'{nrfutil}' was not found on the PATH, so the nrfutil command snapshot "
                    "can't be generated. Install nRF Util to enable the check"
                )
                return
            logger.info("Generating the nrfutil command snapshot in %s", directory)
            try:
                generate(directory, core_version, pins, platform, nrfutil)
            except SnapshotError as e:
                _no_snapshot(f"Failed to generate the nrfutil command snapshot: {e}")
                return

    stamp = _stamp(directory)
    if _snapshot(str(directory), stamp) is None:
        _no_snapshot(f"No nrfutil command snapshot in '{directory}'")
        return
    setattr(app.env, ENV_ATTRIBUTE, (str(directory), stamp))
