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

from command_block import directive  # noqa: E402

# A tool whose commands are "fake <target>". A target with :// is a URL, any other is a std:ref.
FAKE_TOOL = """
from command_block import source
from command_block.directive import CommandBlock


class FakeSource(source.ToolSource):
    name = "fake"
    docs_label = "Open the fake command documentation."

    def check(self, env, text, *, platform, attributes, location, prefix=""):
        links = []
        for line in text.split("\\n"):
            words = line.split()
            if len(words) > 1 and words[0] == "fake":
                target = words[1]
                if "://" in target:
                    links.append(source.DocsLink(url=target))
                else:
                    links.append(source.DocsLink(ref=target))
        return links


class FakeCommand(CommandBlock):
    tool = FakeSource.name


def setup(app):
    app.setup_extension("command_block")
    source.register(FakeSource())
    app.add_directive("fake-command", FakeCommand)
    return {"parallel_read_safe": True, "parallel_write_safe": True}
"""


def build(tmp_path, index, files=None, builder="html"):
    src = tmp_path / "src"
    src.mkdir()
    (src / "fake_tool.py").write_text(FAKE_TOOL, encoding="utf-8")
    (src / "conf.py").write_text(
        f"import sys\n"
        f"sys.path.insert(0, {str(EXTENSIONS_DIR)!r})\n"
        f"sys.path.insert(0, {str(src)!r})\n"
        f"extensions = ['fake_tool']\n"
        f"release = '3.4.0'\n"
        f"rst_epilog = '.. |tool_ver| replace:: 1.2.3\\n'\n",
        encoding="utf-8",
    )
    (src / "index.rst").write_text(index, encoding="utf-8")
    for name, content in (files or {}).items():
        (src / name).write_text(content, encoding="utf-8")

    nocolor()
    warnings = io.StringIO()
    app = Sphinx(
        str(src),
        str(src),
        str(tmp_path / "out"),
        str(tmp_path / "doctrees"),
        builder,
        status=None,
        warning=warnings,
        freshenv=True,
    )
    app.build()
    suffix = "html" if builder == "html" else "txt"
    output = (tmp_path / "out" / f"index.{suffix}").read_text(encoding="utf-8")
    # Several Sphinx applications in one process report the node classes they register again
    own = [line for line in warnings.getvalue().splitlines() if "already registered" not in line]
    return output, "\n".join(own)


def docs_button(html):
    match = re.search(r'<a class="command-block-docs-button[^"]*" href="([^"]*)"[^>]*>', html)
    return match and match.group(1)


OTHER_PAGE = ".. _target-label:\n\nOther\n=====\n\nText.\n"
TOCTREE = "\n.. toctree::\n\n   other\n"


def test_url_link_renders_button_with_tool_label(tmp_path):
    html, warnings = build(
        tmp_path, "Title\n=====\n\n.. fake-command::\n\n   fake https://docs.example.com/a\n"
    )
    assert warnings == ""
    assert '<div class="command-block fake-command">' in html
    assert docs_button(html) == "https://docs.example.com/a"
    assert 'aria-label="Open the fake command documentation."' in html
    assert "command_block.css" in html
    assert "command_block.js" in html


def test_ref_link_resolves_to_other_page(tmp_path):
    html, warnings = build(
        tmp_path,
        "Title\n=====\n\n.. fake-command::\n\n   fake Target-Label\n" + TOCTREE,
        files={"other.rst": OTHER_PAGE},
    )
    assert warnings == ""
    assert docs_button(html) == "other.html#target-label"
    # The reference has no text of its own, so nothing but the button shows up
    assert "Target-Label" not in html.replace("fake Target-Label", "")


def test_ref_link_resolves_on_the_same_page(tmp_path):
    html, warnings = build(
        tmp_path,
        "Title\n=====\n\n.. _here:\n\nSection\n-------\n\n.. fake-command::\n\n   fake here\n",
    )
    assert warnings == ""
    assert docs_button(html) == "#here"


def test_unresolved_ref_warns_at_block_and_has_no_button(tmp_path):
    html, warnings = build(tmp_path, "Title\n=====\n\n.. fake-command::\n\n   fake nowhere\n")
    assert "index.rst:6:" in warnings
    assert "undefined label: 'nowhere'" in warnings
    assert docs_button(html) is None
    assert "fake nowhere" in html


def test_first_link_wins(tmp_path):
    html, _ = build(
        tmp_path,
        "Title\n=====\n\n.. fake-command::\n\n   fake https://a.example.com\n   fake target-label\n"
        + TOCTREE,
        files={"other.rst": OTHER_PAGE},
    )
    assert html.count('class="command-block-docs-button') == 1
    assert docs_button(html) == "https://a.example.com"


def test_other_builders_drop_the_reference(tmp_path):
    text, warnings = build(
        tmp_path,
        "Title\n=====\n\n.. fake-command::\n\n   fake target-label\n" + TOCTREE,
        files={"other.rst": OTHER_PAGE},
        builder="text",
    )
    assert warnings == ""
    assert "fake target-label" in text


def test_substitutions_and_values(tmp_path):
    html, warnings = build(
        tmp_path,
        "Title\n=====\n\n.. fake-command::\n   :values: file=app-|release|.hex\n\n"
        "   fake https://a.example.com --version |tool_ver| --file <file>\n",
    )
    assert warnings == ""
    assert "--version 1.2.3" in html
    assert 'data-values="{&quot;file&quot;: &quot;app-3.4.0.hex&quot;}"' in html
    assert '<span class="ge ge-Placeholder">&lt;file&gt;</span>' in html


def test_warnings_name_the_directive_and_the_tool(tmp_path):
    _, warnings = build(
        tmp_path,
        "Title\n=====\n\n.. fake-command::\n   :values: nope=1\n\n"
        "   fake https://a.example.com |nope|\n",
    )
    assert "Unknown substitution '|nope|' in fake-command block [fake.substitution]" in warnings
    assert "Value for '<nope>', which isn't a placeholder in the fake-command block" in warnings


def test_os_values_render_a_variant_per_system(tmp_path):
    html, warnings = build(
        tmp_path,
        "Title\n=====\n\n.. fake-command::\n"
        "   :values-windows: file=app.hex\n"
        "   :values-linux: file=app.elf\n\n"
        "   fake https://a.example.com --file <file>\n",
    )
    assert warnings == ""
    assert re.findall(r'<div class="command-block-os-variant" data-os="([^"]*)">', html) == [
        "windows",
        "linux",
    ]
    assert '<span class="command-block-os-value">app.hex</span>' in html
    assert docs_button(html) == "https://a.example.com"


def test_mark_ranges_closes_the_token_around_the_value():
    highlighted = '<div><pre><span></span><span class="go">a --x b&amp;c</span>\n</pre></div>'
    assert directive._mark_ranges(highlighted, [(2, 5)]) == (
        '<div><pre><span></span><span class="go">a </span>'
        '<span class="command-block-os-value">--x</span><span class="go"> b&amp;c</span>\n'
        "</pre></div>"
    )
