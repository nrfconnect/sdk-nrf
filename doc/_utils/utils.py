#
# Copyright (c) 2023 Nordic Semiconductor
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

import re
import subprocess
from os import PathLike
from pathlib import Path

from sphinx.application import Sphinx
from sphinx.cmd.build import get_parser
from versions import Versions
from west.manifest import Manifest

_NRF_BASE = Path(__file__).parents[2]
"""NCS Repository root"""

MANIFEST = Manifest.from_file(_NRF_BASE / "west.yml")
"""Manifest instance"""

_DOCS_BASEURL = "https://nrfconnectdocs.nordicsemi.com/ncs/{version}/{docset}/"
"""Public URL of a docset, as served by docs.nordicsemi.com."""

_NRF_REPO_URL = "https://github.com/nrfconnect/sdk-nrf"
"""Public URL of the sdk-nrf repository."""

_PREVIEW_TAG_RE = re.compile(r"^v\d+\.\d+\.\d+-preview\d+$")
"""sdk-nrf preview release tag, for example v3.5.0-preview5."""

ALL_DOCSETS = {
    "nrf": ("nRF Connect SDK", "index", "manifest"),
    "nrfxlib": ("nrfxlib", "README", "nrfxlib"),
    "zephyr": ("Zephyr Project", "index", "zephyr"),
    "mcuboot": ("MCUboot", "wrapper", "mcuboot"),
    "tfm": ("Trusted Firmware-M", "wrapper", "trusted-firmware-m"),
    "kconfig": ("Kconfig Reference", "index", None),
    "api": ("API Reference", "index", None),
}
"""All supported docsets (name: title, home page, manifest project name)."""

OPTIONAL_DOCSETS = {
    "internal": ("Internal Documentation", "index", "doc-internal"),
}
"""Optional docsets (name: title, home page, manifest project name)."""


# append optional docsets if they exist
for docset, props in OPTIONAL_DOCSETS.items():
    for p in MANIFEST.projects:
        if p.name != props[2] or not (Path(p.topdir) / Path(p.path)).exists():
            continue

        ALL_DOCSETS[docset] = props


def get_projdir(docset: str) -> Path:
    """Obtain the project directory for the given docset.

    Args:
        docset: Target docset.

    Returns:
        Project path for the given docset.
    """

    name = ALL_DOCSETS[docset][2]
    if not name:
        raise ValueError("Given docset has no associated project")

    p = next((p for p in MANIFEST.projects if p.name == name), None)
    assert p, f"Project {name} not in manifest"

    return Path(p.topdir) / Path(p.path)


def get_builddir() -> PathLike:
    """Obtain Sphinx base build directory for a given docset.

    Returns:
        Base build path.
    """
    parser = get_parser()
    args = parser.parse_args()
    return (Path(args.outputdir) / ".." / "..").resolve()


def get_outputdir(docset: str) -> PathLike:
    """Obtain Sphinx output directory for a given docset.

    Args:
        docset: Target docset.

    Returns:
        Build path of the given docset.
    """

    return get_builddir() / "html" / docset


def get_srcdir(docset: str) -> PathLike:
    """Obtain sources directory for a given docset.

    Args:
        docset: Target docset.

    Returns:
        Sources directory of the given docset.
    """

    return get_builddir() / docset / "src"


def get_baseurl(docset: str) -> str:
    """
    Returns the base url for given docset.

    Args:
        docset: Target docset.

    Returns:
        Public base URL of the given docset.
    """

    latest = Versions.from_topdir().latest()
    version = "latest" if not latest or Versions.is_placeholder(latest) else latest

    return _DOCS_BASEURL.format(version=version, docset=docset)


def _get_head_tags() -> list[str] | None:
    """Obtain the ``v*`` tags of the sdk-nrf commit the documentation is built from.

    Returns:
        List of tags, or None if git or the repository is not available.
    """

    try:
        return subprocess.check_output(
            ["git", "-C", str(_NRF_BASE), "tag", "--points-at", "HEAD", "--list", "v*"],
            stderr=subprocess.DEVNULL,
            text=True,
        ).split()
    except (OSError, subprocess.CalledProcessError):
        return None


def get_latest_stable_release() -> str:
    """Obtain the latest stable nRF Connect SDK release, as used by ``|release_stable|``.

    Returns:
        The latest patchlevel version listed in versions.json, without the ``v`` prefix.
        Tags are ignored, so previews and release candidates are never returned.
    """

    latest = Versions.from_topdir().latest_stable()
    assert latest, "No stable release version in versions.json"

    return latest


def get_latest_release() -> str:
    """Obtain the latest nRF Connect SDK release, as used by the ``|release|`` substitutions.

    Returns:
        The preview tag at HEAD, otherwise the latest stable release, without the ``v`` prefix.
    """

    preview = next((t for t in _get_head_tags() or [] if _PREVIEW_TAG_RE.match(t)), None)
    if preview:
        return preview.removeprefix("v")

    return get_latest_stable_release()


def get_ncs_build_ref() -> str:
    """Obtain the sdk-nrf reference the documentation is built from.

    Returns:
        The tag at HEAD, otherwise the ``main`` or release branch, as
        reStructuredText.
    """

    version = Versions.from_topdir().latest()
    assert version, "No version in versions.json"
    tags = _get_head_tags()

    if tags:
        return f"v{version}" if f"v{version}" in tags else tags[0]
    if Versions.is_placeholder(version):
        branch = "``main`` branch"
    elif tags is None:
        return f"v{version}"
    elif Versions.is_patchlevel(version):
        branch = "``v{}.{}-branch``".format(*version.split(".")[:2])
    else:
        # for example "3.4-branch", which already names the branch
        branch = f"``v{version.removesuffix('-branch')}-branch``"

    return f"{branch} of `sdk-nrf <{_NRF_REPO_URL}>`__"


def get_intersphinx_mapping(docset: str) -> tuple[str, str] | None:
    """Obtain intersphinx configuration for a given docset.

    Args:
        docset: Target docset.

    Notes:
        Relative links are used for URL prefix.

    Returns:
        Intersphinx configuration if available.
    """

    outputdir = get_outputdir(docset)
    inventory = outputdir / "objects.inv"
    if not inventory.exists():
        return

    return (str(Path("..") / docset), str(inventory))


def add_google_analytics(app: Sphinx, options: dict) -> None:
    """Add Google Analytics to a docset.

    Args:
        app: Sphinx instance.
        options: HTML theme options
    """

    # The Cookie Information consent script must load before Google Tag Manager
    # so that it can register the default consent state for Google Consent Mode
    # v2 (data-gcm-version) before any tags fire.
    app.add_js_file(
        "https://policy.app.cookieinformation.com/uc.js",
        id="CookieConsent",
        type="text/javascript",
        **{"data-culture": "EN", "data-gcm-version": "2.0"},
    )
    app.add_js_file("js/gtm-insert.js")

    options["add_gtm"] = True
    options["gtm_id"] = "GTM-WF4CVFX"

def add_kapa_search(app: Sphinx) -> None:
    """Add Kapa.ai search widget to a docset.

    The widget is only added when the "kapa" tag is set, i.e. when
    sphinx-build is invoked with ``-t kapa``. This is meant to be enabled at
    CI level for "latest" builds only.

    Args:
        app: Sphinx instance.
    """

    if not app.tags.has("kapa"):
        return

    app.add_css_file("css/kapa-widget.css")
    app.add_js_file("js/kapa-widget.js")


def add_announcement_banner(options: dict) -> None:
    """Add an announcement banner to the top of the page.
    Args:
        options: html theme options.
    """

    msg = ""

    options["set_default_announcement"] = False
    options["default_announcement_message"] = msg
