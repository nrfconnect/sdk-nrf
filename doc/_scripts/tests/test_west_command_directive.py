"""
Copyright (c) 2026 Nordic Semiconductor ASA

SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
"""

import io
import re
import sys
from pathlib import Path

import pytest

pytest.importorskip("sphinx")

from sphinx.application import Sphinx  # noqa: E402
from sphinx.util.console import nocolor  # noqa: E402

EXTENSIONS_DIR = Path(__file__).resolve().parents[2] / "_extensions"
sys.path.insert(0, str(EXTENSIONS_DIR))

from west_command import source  # noqa: E402

ZEPHYR_BUILD_PAGE = ".. _west-building:\n\nBuilding\n========\n\n.. _west-flashing:\n\nFlashing\n"
ZEPHYR_BUILD_PAGE += "========\n\n.. _west-multi-domain-flashing:\n\nMulti-domain\n------------\n"


def run_sphinx(src, out, conf, index, files=None, builder="html", freshenv=True):
    src.mkdir(parents=True, exist_ok=True)
    (src / "conf.py").write_text(conf, encoding="utf-8")
    (src / "index.rst").write_text(index, encoding="utf-8")
    for name, content in (files or {}).items():
        (src / name).parent.mkdir(parents=True, exist_ok=True)
        (src / name).write_text(content, encoding="utf-8")

    nocolor()
    warnings = io.StringIO()
    app = Sphinx(
        str(src),
        str(src),
        str(out),
        str(out.parent / f"{out.name}-doctrees"),
        builder,
        status=None,
        warning=warnings,
        freshenv=freshenv,
    )
    app.build()
    # Several Sphinx applications in one process report the node classes they register again
    own = [line for line in warnings.getvalue().splitlines() if "already registered" not in line]
    return "\n".join(own)


@pytest.fixture
def zephyr_inventory(tmp_path):
    """The inventory of a Zephyr documentation set built next to the one under test."""
    out = tmp_path / "html" / "zephyr"
    warnings = run_sphinx(
        tmp_path / "zephyr-src",
        out,
        "",
        "Zephyr\n======\n\n.. toctree::\n\n   develop/west\n",
        files={"develop/west.rst": ZEPHYR_BUILD_PAGE},
    )
    assert warnings == ""
    return out / "objects.inv"


def build(tmp_path, index, files=None, inventory=None, builder="html", freshenv=True, **config):
    mapping = {"zephyr": ("../zephyr", str(inventory))} if inventory else {}
    conf = (
        f"import sys\n"
        f"sys.path.insert(0, {str(EXTENSIONS_DIR)!r})\n"
        f"extensions = ['sphinx.ext.intersphinx', 'west_command']\n"
        f"intersphinx_mapping = {mapping!r}\n"
        f"release = '3.4.0'\n" + "".join(f"{key} = {value!r}\n" for key, value in config.items())
    )
    out = tmp_path / "html" / "nrf"
    warnings = run_sphinx(tmp_path / "nrf-src", out, conf, index, files, builder, freshenv)
    return out, warnings


def page(out, name, builder="html"):
    suffix = "html" if builder == "html" else "txt"
    return (out / f"{name}.{suffix}").read_text(encoding="utf-8")


def docs_button(html):
    match = re.search(r'<a class="command-block-docs-button[^"]*" href="([^"]*)"[^>]*>', html)
    return match and match.group(1)


def block(command, options=""):
    return f".. west-command::\n{options}\n   {command}\n"


@pytest.mark.parametrize(
    "command, target",
    [
        ("west build -b nrf54l15dk/nrf54l15/cpuapp -p", "zephyr:west-building"),
        ("west build --sysbuild -b <board>", "zephyr:west-multi-domain-builds"),
        ("west flash --domain=app", "zephyr:west-multi-domain-flashing"),
        ("west -v -z ../zephyr flash --erase", "zephyr:west-flashing"),
        ("west update", "zephyr:west-update"),
        ("west ncs-sbom -d build", "west_sbom"),
        ("west unknown-command", None),
        ("west -v", None),
    ],
)
def test_bundled_refs(command, target):
    assert source.command_target(source.load_refs(), source.tokenize(command)) == target


def test_options_after_the_cmake_separator_are_ignored():
    refs = {"build": source.CommandRef("build", {"-t": "targets", "--": "cmake"})}
    assert source.command_target(refs, source.tokenize("west build -- -t x")) == "cmake"
    assert source.command_target(refs, source.tokenize("west build -t x -- -DA=1")) == "targets"
    assert source.command_target(refs, source.tokenize("west build -b <my board>")) == "build"


def test_bundled_refs_are_well_formed():
    refs = source.load_refs()
    assert refs
    for command, ref in refs.items():
        assert ref.ref, command
        assert all(isinstance(target, str) and target for target in ref.options.values())


def test_zephyr_targets_resolve_through_intersphinx(tmp_path, zephyr_inventory):
    out, warnings = build(
        tmp_path,
        "Title\n=====\n\n" + block("west build -b <board>") + "\n.. toctree::\n\n   sub/page\n",
        files={"sub/page.rst": "Page\n====\n\n" + block("$ west flash --domain app")},
        inventory=zephyr_inventory,
    )
    assert warnings == ""
    assert docs_button(page(out, "index")) == "../zephyr/develop/west.html#west-building"
    assert (
        docs_button(page(out, "sub/page"))
        == "../../zephyr/develop/west.html#west-multi-domain-flashing"
    )
    assert 'aria-label="Open the west command documentation."' in page(out, "index")


def test_local_targets_resolve(tmp_path):
    refs = tmp_path / "refs.yml"
    refs.write_text("build: building\n", encoding="utf-8")
    out, warnings = build(
        tmp_path,
        "Title\n=====\n\n" + block("west build") + "\n.. toctree::\n\n   other\n",
        files={"other.rst": ".. _building:\n\nBuilding\n========\n"},
        west_command_refs=str(refs),
    )
    assert warnings == ""
    assert docs_button(page(out, "index")) == "other.html#building"


def test_pages_are_read_again_when_the_refs_file_changes(tmp_path):
    refs = tmp_path / "refs.yml"
    refs.write_text("build: building\n", encoding="utf-8")
    index = "Title\n=====\n\n" + block("west build") + "\n.. toctree::\n\n   other\n"
    other = ".. _building:\n\nBuilding\n========\n\n.. _flashing:\n\nFlashing\n========\n"
    files = {"other.rst": other}
    build(tmp_path, index, files, west_command_refs=str(refs))

    refs.write_text("build: flashing\n", encoding="utf-8")
    out, warnings = build(tmp_path, index, files, freshenv=False, west_command_refs=str(refs))
    assert warnings == ""
    assert docs_button(page(out, "index")) == "other.html#flashing"


def test_missing_target_warns_and_has_no_button(tmp_path):
    out, warnings = build(tmp_path, "Title\n=====\n\n" + block("west update"))
    assert "index.rst:6:" in warnings
    assert "undefined label: 'zephyr:west-update'" in warnings
    assert docs_button(page(out, "index")) is None


def test_blocks_without_known_commands_have_no_button(tmp_path):
    out, warnings = build(tmp_path, "Title\n=====\n\n" + block("cd build\n   west mystery"))
    assert warnings == ""
    assert docs_button(page(out, "index")) is None


def test_links_can_be_disabled(tmp_path, zephyr_inventory):
    out, warnings = build(
        tmp_path,
        "Title\n=====\n\n" + block("west build"),
        inventory=zephyr_inventory,
        west_command_links=False,
    )
    assert warnings == ""
    assert docs_button(page(out, "index")) is None


def test_values_and_os_values(tmp_path, zephyr_inventory):
    out, warnings = build(
        tmp_path,
        "Title\n=====\n\n"
        + block(
            "west build -b <board_target> -d <build_dir>",
            "   :values: board_target=nrf54l15dk/nrf54l15/cpuapp\n"
            "   :values-windows: build_dir=build\\app\n"
            "   :values-linux: build_dir=build/app\n",
        ),
        inventory=zephyr_inventory,
    )
    assert warnings == ""
    html = page(out, "index")
    assert '<div class="command-block west-command">' in html
    assert "nrf54l15dk/nrf54l15/cpuapp" in html
    assert re.findall(r'<div class="command-block-os-variant" data-os="([^"]*)">', html) == [
        "windows",
        "linux",
    ]
    assert docs_button(html) == "../zephyr/develop/west.html#west-building"


def test_substitutions_are_expanded(tmp_path, zephyr_inventory):
    out, warnings = build(
        tmp_path,
        "Title\n=====\n\n"
        + block("west init -m https://github.com/nrfconnect/sdk-nrf --mr |release|"),
        inventory=zephyr_inventory,
    )
    assert "undefined label: 'zephyr:west-init'" in warnings
    assert "--mr 3.4.0" in page(out, "index")
