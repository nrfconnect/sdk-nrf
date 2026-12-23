#
# Copyright (c) 2025 Nordic Semiconductor
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

# MCUboot documentation build configuration file

import os
import sys
from pathlib import Path

# Paths ------------------------------------------------------------------------

NRF_BASE = Path(__file__).absolute().parents[2]

sys.path.insert(0, str(NRF_BASE / "doc" / "_utils"))
import utils

MCUBOOT_BASE = utils.get_projdir("mcuboot")
ZEPHYR_BASE = utils.get_projdir("zephyr")

# General configuration --------------------------------------------------------

project = "MCUboot"
copyright = "2019-2024, Nordic Semiconductor"
version = release = os.environ.get("DOCSET_VERSION")

sys.path.insert(0, str(ZEPHYR_BASE / "doc" / "_extensions"))
sys.path.insert(0, str(NRF_BASE / "doc" / "_extensions"))

extensions = [
    "zephyr.kconfig",
    "sphinx.ext.intersphinx",
    "recommonmark",
    "sphinx_markdown_tables",
    "sphinxcontrib.jquery",
    "zephyr.external_content",
    "sphinx_sitemap",
]
source_suffix = [".rst", ".md"]
master_doc = "wrapper"

linkcheck_ignore = [r"(\.\.(\\|/))+(kconfig|zephyr)"]

rst_epilog = """
.. include:: /links.txt
.. include:: /shortcuts.txt
"""

# Options for HTML output ------------------------------------------------------

html_theme = "sphinx_ncs_theme"
html_static_path = [str(NRF_BASE / "doc" / "_static")]
html_last_updated_fmt = "%b %d, %Y"
html_show_sourcelink = True
html_show_sphinx = False
html_title = "MCUBoot (nRF Connect SDK)"
html_baseurl = utils.get_baseurl("mcuboot")

html_theme_options = {
    "docset": "mcuboot",
    "docsets": utils.ALL_DOCSETS,
    "subtitle": "nRF Connect SDK",
    "collapse_navigation": False,
    "logo_url": "https://docs.nordicsemi.com",
    "install_kapa": tags.has("kapa"),  # noqa: F821  # pylint: disable=undefined-variable
}

# Options for intersphinx ------------------------------------------------------

intersphinx_mapping = dict()

kconfig_mapping = utils.get_intersphinx_mapping("kconfig")
if kconfig_mapping:
    intersphinx_mapping["kconfig"] = kconfig_mapping

# Options for external_content -------------------------------------------------

external_content_contents = [
    (NRF_BASE / "doc" / "mcuboot", "*.rst"),
    (NRF_BASE / "doc" / "mcuboot", "*.txt"),
    (MCUBOOT_BASE / "docs", "release-notes.md"),
    (MCUBOOT_BASE / "docs", "design.md"),
    (MCUBOOT_BASE / "docs", "encrypted_images.md"),
    (MCUBOOT_BASE / "docs", "imgtool.md"),
    (MCUBOOT_BASE / "docs", "ecdsa.md"),
    (MCUBOOT_BASE / "docs", "PORTING.md"),
    (MCUBOOT_BASE / "docs", "readme-zephyr.md"),
    (MCUBOOT_BASE / "docs", "testplan-mynewt.md"),
    (MCUBOOT_BASE / "docs", "testplan-zephyr.md"),
    (MCUBOOT_BASE / "docs", "release.md"),
    (MCUBOOT_BASE / "docs", "SECURITY.md"),
    (MCUBOOT_BASE / "docs", "signed_images.md"),
    (MCUBOOT_BASE / "docs", "SubmittingPatches.md"),
    (MCUBOOT_BASE / "docs", "compression_format.md"),
    (MCUBOOT_BASE / "docs", "images/decomp.png"),
]

# Options for sphinx_sitemap ---------------------------------------------------

sitemap_url_scheme = "{link}"


def setup(app):
    utils.add_google_analytics(app, html_theme_options)
    utils.add_announcement_banner(html_theme_options)
