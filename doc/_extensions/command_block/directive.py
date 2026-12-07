"""
Copyright (c) 2026 Nordic Semiconductor ASA

SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

The command block engine, which the directives for the commands of each tool build on.

A command block renders like ``code-block`` with ``console`` as the default language, and in
addition:

* expands substitutions such as ``|release|`` in the block,
* shows placeholders such as ``<serial_number>`` in italics,
* adds a button that opens the documentation of the first documented command in the block,
* with the ``:values:`` option, adds a switch that fills the placeholders with example values,
  which readers can edit before they copy the command, for example ``:values: version=|release|``.
  The switch starts on, unless the ``:example-toggle-off:`` option is set because the text
  explains the placeholders before the reader fills them,
* with the ``:values-windows:``, ``:values-linux:`` and ``:values-macos:`` options, renders a
  labelled copy of the block for each operating system with its values filled in, and adds
  operating system buttons that show the copy for that system.

The source of the tool (see :mod:`command_block.source`) finds the commands of its tool in each
form of the block: with placeholders and with the example values, for each operating system that
has values. It validates the commands if it can, and returns the links to their documentation.

A link is an absolute URL or the target of a std:ref, such as ``zephyr:west-building``. Sphinx
resolves a target like a ``:ref:`` role, including through intersphinx. A target that doesn't
resolve is reported like an undefined label, and the block then has no documentation button.
"""

from __future__ import annotations

import html
import json
import re
import shlex
from collections.abc import Callable
from pathlib import Path
from typing import Any

from docutils import nodes
from docutils.parsers.rst import directives
from sphinx import addnodes
from sphinx.application import Sphinx
from sphinx.directives.code import CodeBlock
from sphinx.transforms import SphinxTransform
from sphinx.transforms.post_transforms import SphinxPostTransform
from sphinx.util import logging

from command_block import lexers, source
from command_block.source import DocsLink, ToolSource

logger = logging.getLogger(__name__)

BLOCK_CLASS = "command-block"
DOCS_BUTTON_CLASS = "command-block-docs-button"
DOCS_TOOLTIP = "Open command docs"
DOCS_ICON = (
    '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke-width="2" '
    'stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">'
    '<path d="M3 19a9 9 0 0 1 9 0a9 9 0 0 1 9 0"/><path d="M3 6a9 9 0 0 1 9 0a9 9 0 0 1 9 0"/>'
    '<path d="M3 6v13"/><path d="M12 6v13"/><path d="M21 6v13"/></svg>'
)
CONTROLS_CLASS = "command-block-controls"
FOOTER_CLASS = "command-block-footer"
STATIC_DIR = Path(__file__).parent / "static"
OS_VALUE_OPTIONS = {"values-windows": "windows", "values-linux": "linux", "values-macos": "macos"}
OS_LABELS = {"windows": "Windows", "linux": "Linux", "macos": "macOS"}
OS_VARIANT_CLASS = "command-block-os-variant"
OS_LABEL_CLASS = "command-block-os-label"
OS_VALUE_CLASS = "command-block-os-value"

SUBSTITUTION_RE = re.compile(r"\|([^|\s][^|]*)\|")
# Sphinx resolves these substitutions from the configuration, not from substitution definitions
SPHINX_CONFIG_SUBSTITUTIONS = ("release", "version", "today")


def _values(argument: str | None) -> dict[str, str]:
    """Parse name=value pairs separated by spaces. Quote a pair that contains spaces."""
    values = {}
    for pair in shlex.split(argument or ""):
        name, equals, value = pair.partition("=")
        if not equals or not name:
            raise ValueError(f"expected name=value, got '{pair}'")
        values[name] = value
    return values


def _fill(text: str, values: dict[str, str]) -> str:
    """Replace the placeholders that have a value."""
    return lexers.PLACEHOLDER_RE.sub(lambda m: values.get(m.group(1), m.group(0)), text)


def _fill_with_ranges(text: str, values: dict[str, str]) -> tuple[str, list[tuple[int, int]]]:
    """Replace the placeholders that have a value, and return where the values are."""
    parts: list[str] = []
    ranges: list[tuple[int, int]] = []
    length = 0
    position = 0
    for match in lexers.PLACEHOLDER_RE.finditer(text):
        before = text[position : match.start()]
        parts.append(before)
        length += len(before)
        value = values.get(match.group(1))
        if value is None:
            value = match.group(0)
        else:
            ranges.append((length, length + len(value)))
        parts.append(value)
        length += len(value)
        position = match.end()
    parts.append(text[position:])
    return "".join(parts), ranges


def _mark_ranges(highlighted: str, ranges: list[tuple[int, int]]) -> str:
    """Wrap the text at the ranges of the first <pre> in highlighted HTML in OS_VALUE_CLASS spans.

    Pygments puts a value in the token of the text around it, so the token span is closed around
    the value. This gives the values the look of the placeholders they replace, without italics.
    """
    match = re.search(r"(<pre[^>]*>)(.*?)(</pre>)", highlighted, re.DOTALL)
    if not match or not ranges:
        return highlighted
    out: list[str] = []
    offset = 0
    open_tag = None
    for tag, escaped in re.findall(r"(<[^>]+>)|([^<]+)", match.group(2)):
        if tag:
            open_tag = None if tag.startswith("</") else tag
            out.append(tag)
            continue
        text = html.unescape(escaped)
        start, end = offset, offset + len(text)
        offset = end
        cuts = sorted(
            {start, end, *(p for r in ranges for p in r if start < p < end)},
        )
        for cut_start, cut_end in zip(cuts, cuts[1:], strict=False):
            piece = html.escape(text[cut_start - start : cut_end - start], quote=False)
            if any(r_start <= cut_start and cut_end <= r_end for r_start, r_end in ranges):
                if open_tag:
                    out.append(f'</span><span class="{OS_VALUE_CLASS}">{piece}</span>{open_tag}')
                else:
                    out.append(f'<span class="{OS_VALUE_CLASS}">{piece}</span>')
            else:
                out.append(piece)
    return (
        highlighted[: match.start()]
        + match.group(1)
        + "".join(out)
        + match.group(3)
        + highlighted[match.end() :]
    )


class command_block(nodes.container):
    """The literal block of a command block directive and the controls that go with it.

    The directive sets the attributes that the transform needs, and the transform sets the
    attributes that the HTML translator renders. Other builders render it as a container.
    """


class command_block_os_variant(nodes.container):
    """The block with the values of one or more operating systems filled in, under a label.

    All variants are in the HTML, so that text extraction and readers without JavaScript get the
    values of every operating system. command_block.js shows the variant of the selected system.
    """


class command_block_docs_ref(nodes.Element):
    """The reference to the documentation of a block, until CommandBlockDocsRef reads its URL."""


class CommandBlock(CodeBlock):
    """A code-block for the commands of the tool whose source is named by ``tool``."""

    tool = ""
    required_arguments = 0
    optional_arguments = 1
    option_spec = {
        **CodeBlock.option_spec,
        "values": _values,
        **{option: _values for option in OS_VALUE_OPTIONS},
        "example-toggle-off": directives.flag,
    }

    def run(self) -> list[nodes.Node]:
        if not self.arguments:
            self.arguments.append("console")
        if self.arguments[0] in lexers.LEXERS:
            self.arguments[0] = lexers.language(self.arguments[0])
        locations = [self.content.info(i) for i in range(len(self.content))]

        result = super().run()
        for block in list(result[0].findall(nodes.literal_block)):
            wrapper = command_block(
                tool=self.tool,
                directive=self.name,
                attributes=self.tool_attributes(),
                locations=[(path, offset + 1) for path, offset in locations],
                values=self.options.get("values", {}),
                os_values={
                    platform: self.options[option]
                    for option, platform in OS_VALUE_OPTIONS.items()
                    if option in self.options
                },
                example_toggle_off="example-toggle-off" in self.options,
            )
            if block.parent is None:
                result[0] = wrapper
            else:
                block.parent.replace(block, wrapper)
            wrapper += block
        return result

    def tool_attributes(self) -> dict[str, Any]:
        """The attributes that the source of the tool gets with the text of the block."""
        return {}


class _Location(nodes.Element):
    """A stand-in node that gives Sphinx warnings the file and line of a command."""


def _location(path: str, line: int) -> nodes.Element:
    location = _Location()
    location.source = path
    location.line = line
    return location


class CommandBlockTransform(SphinxTransform):
    """Expand substitutions, check commands and add documentation links to the blocks.

    This runs after parsing because the substitutions from rst_epilog are only defined then.
    """

    default_priority = 210

    def apply(self, **kwargs: Any) -> None:
        for wrapper in list(self.document.findall(command_block)):
            self._process(wrapper)

    def _warn(self, wrapper: command_block, subtype: str, message: str, *args: Any, location):
        logger.warning(message, *args, location=location, type=wrapper["tool"], subtype=subtype)

    def _substitute(self, wrapper: command_block, text: str, location: nodes.Element) -> str:
        def replace(match: re.Match) -> str:
            name = nodes.whitespace_normalize_name(match.group(1))
            definition = self.document.substitution_defs.get(name)
            if definition is None:
                # Like docutils, fall back to a case-insensitive match
                key = self.document.substitution_names.get(nodes.fully_normalize_name(name))
                definition = self.document.substitution_defs.get(key) if key else None
            if definition is None and name in SPHINX_CONFIG_SUBSTITUTIONS:
                return str(getattr(self.config, name, "") or match.group(0))
            if definition is None:
                self._warn(
                    wrapper,
                    "substitution",
                    "Unknown substitution '|%s|' in %s block",
                    name,
                    wrapper["directive"],
                    location=location,
                )
                return match.group(0)
            return definition.astext()

        return SUBSTITUTION_RE.sub(replace, text)

    def _process(self, wrapper: command_block) -> None:
        block = wrapper[0]
        tool = source.get(wrapper["tool"])
        locations = wrapper.attributes.pop("locations")
        attributes = wrapper.attributes.pop("attributes")
        default = locations[0] if locations else (block.source, block.line)

        def location(index: int) -> nodes.Element:
            return _location(*(locations[index] if index < len(locations) else default))

        text = "\n".join(
            self._substitute(wrapper, line, location(i))
            for i, line in enumerate(block.astext().split("\n"))
        )
        if text != block.astext():
            block.rawsource = text
            block.children = []
            block += nodes.Text(text)

        block_location = _location(*default)
        values = self._substitute_values(wrapper, wrapper["values"], block_location)
        os_values = {
            platform: self._substitute_values(wrapper, platform_values, block_location)
            for platform, platform_values in wrapper["os_values"].items()
        }
        wrapper["values"] = values
        wrapper["os_values"] = os_values
        wrapper["docs_label"] = tool.docs_label
        self._check_values(wrapper, text, values, os_values, block_location)
        if wrapper["example_toggle_off"] and not values:
            self._warn(
                wrapper,
                "values",
                "The :example-toggle-off: option has no effect without :values:",
                location=block_location,
            )

        links = self._check_variants(tool, text, values, os_values, attributes, location)
        if os_values:
            wrapper.children = self._os_variants(block, text, os_values)
        if links and links[0].url:
            wrapper["docs_url"] = links[0].url
        elif links and links[0].ref:
            wrapper += self._docs_ref(links[0].ref, *default)

    def _docs_ref(self, target: str, path: str, line: int) -> command_block_docs_ref:
        """A reference that Sphinx resolves like ``:ref:`target```, with no text of its own."""
        xref = addnodes.pending_xref(
            "",
            nodes.inline("", ""),
            refdomain="std",
            reftype="ref",
            reftarget=target.lower(),
            refexplicit=True,
            refwarn=True,
            refdoc=self.env.docname,
        )
        xref.source = path
        xref.line = line
        ref = command_block_docs_ref()
        ref += xref
        return ref

    @staticmethod
    def _os_variants(
        block: nodes.literal_block, text: str, os_values: dict[str, dict[str, str]]
    ) -> list[nodes.Node]:
        """One labelled copy of the block for each set of operating systems with the same
        command, with their values filled in.
        """
        texts: dict[str, list[str]] = {}
        ranges: dict[str, list[tuple[int, int]]] = {}
        for platform in OS_VALUE_OPTIONS.values():
            if platform in os_values:
                variant_text, value_ranges = _fill_with_ranges(text, os_values[platform])
                texts.setdefault(variant_text, []).append(platform)
                ranges.setdefault(variant_text, value_ranges)

        variants: list[nodes.Node] = []
        for variant_text, platforms in texts.items():
            label = ", ".join(OS_LABELS[platform] for platform in platforms)
            variant = command_block_os_variant(os=platforms, value_ranges=ranges[variant_text])
            variant += nodes.paragraph(label, label, classes=[OS_LABEL_CLASS])
            literal = block.deepcopy()
            literal.rawsource = variant_text
            literal.children = []
            literal += nodes.Text(variant_text)
            variant += literal
            variants.append(variant)
        return variants

    def _check_variants(
        self,
        tool: ToolSource,
        text: str,
        values: dict[str, str],
        os_values: dict[str, dict[str, str]],
        attributes: dict[str, Any],
        location: Callable[[int], nodes.Element],
    ) -> list[DocsLink]:
        """Check the block for each operating system that has values, with the placeholders
        and with the example values, and return the links to the command documentation.
        """
        variants = [(platform, _fill(text, os_values[platform])) for platform in os_values]
        links: list[DocsLink] = []
        for platform, variant in variants or [(None, text)]:

            def check(variant_text: str, prefix: str = "", platform=platform) -> list[DocsLink]:
                return tool.check(
                    self.env,
                    variant_text,
                    platform=platform,
                    attributes=attributes,
                    location=location,
                    prefix=prefix,
                )

            for link in check(variant):
                if link not in links:
                    links.append(link)
            if values:
                check(_fill(variant, values), "With the example values: ")
        return links

    def _substitute_values(
        self, wrapper: command_block, values: dict[str, str], location: nodes.Element
    ) -> dict[str, str]:
        return {name: self._substitute(wrapper, value, location) for name, value in values.items()}

    def _check_values(
        self,
        wrapper: command_block,
        text: str,
        values: dict[str, str],
        os_values: dict[str, dict[str, str]],
        location: nodes.Element,
    ) -> None:
        """Warn about values without a placeholder and about incomplete operating system values."""
        placeholders = set(lexers.PLACEHOLDER_RE.findall(text))
        os_names = {name for platform_values in os_values.values() for name in platform_values}

        def warn(message: str, *args: Any) -> None:
            self._warn(wrapper, "values", message, *args, location=location)

        for name in sorted((set(values) | os_names) - placeholders):
            warn(
                "Value for '<%s>', which isn't a placeholder in the %s block",
                name,
                wrapper["directive"],
            )
        for name in sorted(set(values) & os_names):
            warn("Placeholder '<%s>' has both an example value and operating system values", name)
        for platform, platform_values in os_values.items():
            for name in sorted(os_names - set(platform_values)):
                warn("Placeholder '<%s>' has no value in :values-%s:", name, platform)


class CommandBlockDocsRef(SphinxPostTransform):
    """Give each block the URL of its documentation reference, once Sphinx resolved it.

    This runs after the references are resolved. A reference that didn't resolve leaves the block
    without a documentation button.
    """

    default_priority = 20

    def run(self, **kwargs: Any) -> None:
        for ref in list(self.document.findall(command_block_docs_ref)):
            reference = next(ref.findall(nodes.reference), None)
            if reference is not None:
                if reference.get("refuri"):
                    ref.parent["docs_url"] = reference["refuri"]
                elif reference.get("refid"):
                    ref.parent["docs_url"] = f"#{reference['refid']}"
            ref.parent.remove(ref)


def _docs_button(url: str, label: str) -> str:
    """The button that opens the documentation of the first documented command in the block in a
    new tab, so that the reader keeps their place in the procedure.
    """
    return (
        f'<a class="{DOCS_BUTTON_CLASS} o-tooltip--left" href="{html.escape(url)}" '
        f'target="_blank" rel="noopener" aria-label="{html.escape(label)}" '
        f'data-tooltip="{html.escape(DOCS_TOOLTIP)}">{DOCS_ICON}</a>'
    )


def _controls(values: dict[str, str], example_toggle_off: bool) -> str:
    """The footer with the element that command_block.js turns into the example values switch
    and the operating system buttons.
    """
    return (
        f'<div class="{FOOTER_CLASS}"><div class="{CONTROLS_CLASS}" '
        f'data-values="{html.escape(json.dumps(values))}"'
        f'{" data-example-toggle-off" if example_toggle_off else ""}></div></div>'
    )


def visit_block_html(translator, node: command_block) -> None:
    translator.body.append(f'<div class="{BLOCK_CLASS} {html.escape(node["directive"])}">')


def depart_block_html(translator, node: command_block) -> None:
    if node.get("docs_url"):
        translator.body.append(_docs_button(node["docs_url"], node["docs_label"]))
    if node["values"] or node["os_values"]:
        translator.body.append(_controls(node["values"], node["example_toggle_off"]))
    translator.body.append("</div>\n")


def visit_os_variant_html(translator, node: command_block_os_variant) -> None:
    os = html.escape(" ".join(node["os"]))
    translator.body.append(f'<div class="{OS_VARIANT_CLASS}" data-os="{os}">')
    node.body_start = len(translator.body)


def depart_os_variant_html(translator, node: command_block_os_variant) -> None:
    rendered = "".join(translator.body[node.body_start :])
    translator.body[node.body_start :] = [_mark_ranges(rendered, node["value_ranges"])]
    translator.body.append("</div>\n")


def add_static_path(app: Sphinx, _config) -> None:
    app.config.html_static_path.append(STATIC_DIR.as_posix())


def setup(app: Sphinx) -> None:
    for name, lexer in lexers.LEXERS.items():
        app.add_lexer(lexers.language(name), lexer)
    app.add_node(command_block, html=(visit_block_html, depart_block_html))
    app.add_node(command_block_os_variant, html=(visit_os_variant_html, depart_os_variant_html))
    app.add_node(command_block_docs_ref)
    app.add_transform(CommandBlockTransform)
    app.add_post_transform(CommandBlockDocsRef)
    app.connect("config-inited", add_static_path)
    app.add_css_file("command_block.css")
    app.add_js_file("command_block.js", loading_method="defer")
