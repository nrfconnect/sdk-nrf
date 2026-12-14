#
# Copyright (c) 2025 Nordic Semiconductor
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

# Kconfig documentation build configuration file

import os
import sys
from pathlib import Path

# Paths ------------------------------------------------------------------------

NRF_BASE = Path(__file__).absolute().parents[2]

sys.path.insert(0, str(NRF_BASE / "doc" / "_utils"))
import utils

ZEPHYR_BASE = utils.get_projdir("zephyr")

# General configuration --------------------------------------------------------

project = "Kconfig reference"
copyright = "2019-2024, Nordic Semiconductor"
author = "Nordic Semiconductor"
# NOTE: use blank space as version to preserve space
version = "&nbsp;"

sys.path.insert(0, str(ZEPHYR_BASE / "doc" / "_extensions"))
sys.path.insert(0, str(NRF_BASE / "doc" / "_extensions"))

extensions = ["zephyr.kconfig", "zephyr.external_content", "kconfigdiff", "sphinx_sitemap"]

# Options for HTML output ------------------------------------------------------

html_theme = "sphinx_ncs_theme"
html_static_path = [str(NRF_BASE / "doc" / "_static")]
html_title = project
html_last_updated_fmt = "%b %d, %Y"
html_show_sourcelink = True
html_show_sphinx = False
html_baseurl = utils.get_baseurl("kconfig")

html_theme_options = {
    "docset": "kconfig",
    "docsets": utils.ALL_DOCSETS,
    "prev_next_buttons_location": None,
    "logo_url": "https://docs.nordicsemi.com",
    "install_kapa": tags.has("kapa"),  # noqa: F821  # pylint: disable=undefined-variable
}

# Options for external_content -------------------------------------------------

external_content_contents = [
    (NRF_BASE / "doc" / "kconfig", "*.rst"),
]

# Options for zephyr.kconfig -----------------------------------------------------

kconfig_generate_db = True
kconfig_ext_paths = [ZEPHYR_BASE, NRF_BASE]

# Options for kconfigdiff

kconfigdiff_should_build = False
kconfigdiff_is_release = False
kconfigdiff_versions = None

# Options for sphinx_sitemap ---------------------------------------------------

sitemap_url_scheme = "{link}"

# Adding NCS_ specific entries. Can be removed when the NCSDK-14227 improvement
# task has been completed.
os.environ["NCS_MEMFAULT_FIRMWARE_SDK_KCONFIG"] = str(
    NRF_BASE / "modules" / "memfault-firmware-sdk" / "Kconfig"
)
os.environ["ZEPHYR_NRF_KCONFIG"] = str(NRF_BASE / "Kconfig.nrf")
os.environ["SYSBUILD_NRF_KCONFIG"] = str(NRF_BASE / "sysbuild" / "Kconfig.sysbuild")


def setup(app):
    app.add_css_file("css/kconfig.css")

    utils.add_google_analytics(app, html_theme_options)
    utils.add_announcement_banner(html_theme_options)
