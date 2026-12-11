"""
Copyright (c) 2026 Nordic Semiconductor ASA

SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

Software maturity feature view
##############################

This extension renders the software maturity tables as a list of features.
For each feature, the devices are grouped by series, and each device links to
a summary of all features it supports.

The source of the tables does not change. The extension reads a ``tabs`` block
with one ``list-table`` per series, where the rows are features, the columns
are devices, and the cells contain ``Supported``, ``Experimental``,
``Deprecated``, or ``--``. Notes are ``:sup:`` numbers in the cells, explained
in a line block right after the ``tabs`` block::

    | [1]: Note text

Only the documents listed in the ``sml_feature_view_docs`` option are
converted. A tab set that does not follow this format is shown as tabs, with a
build warning. The format is documented in a comment before the first table of
the software maturity page.
"""

import re
from pathlib import Path

from docutils import nodes
from sphinx.application import Sphinx
from sphinx.util import logging
from sphinx_tabs.tabs import SphinxTabsPanel, SphinxTabsTab, SphinxTabsTablist

__version__ = "0.1.0"

logger = logging.getLogger(__name__)

RESOURCES_DIR = Path(__file__).parent / "static"

STATUSES = (
    ("supported", "Supported"),
    ("experimental", "Experimental"),
    ("deprecated", "Deprecated"),
)
NOT_SUPPORTED = {"", "-", "--", "\u2013", "\u2014", "not supported"}
NOTE_LINE = re.compile(r"^\s*\[(\d+)\]:\s*")

# Unicode superscripts stay separate from device names in plain text
# ("nRF54L15 ¹"), while <sup>1</sup> is extracted as "nRF54L151".
SUPERSCRIPTS = "⁰¹²³⁴⁵⁶⁷⁸⁹"


class _UnknownStatus(Exception):
    pass


class _Feature:
    def __init__(self, name: str):
        self.name = name
        self.notes: list[str] = []
        self.cells: dict[str, tuple[str | None, list[str]]] = {}
        self.details: list[tuple[str, list[nodes.Node]]] = []

    def status(self, device: str) -> str | None:
        return self.cells.get(device, (None, []))[0]

    def cell_notes(self, device: str) -> list[str]:
        return self.cells.get(device, (None, []))[1]

    def is_supported_anywhere(self) -> bool:
        return any(status for status, _ in self.cells.values())


SKIPPED_NODES = (nodes.superscript, nodes.system_message)


def _text(node: nodes.Node) -> str:
    """Return the text of a node, without its superscripts.

    A cell that only contains ``--`` also gets an informational system message
    about a possible transition, which is skipped as well.
    """
    parts = []
    for text in node.findall(nodes.Text):
        parent = text.parent
        while parent is not node and not isinstance(parent, SKIPPED_NODES):
            parent = parent.parent
        if not isinstance(parent, SKIPPED_NODES):
            parts.append(text.astext())
    return " ".join("".join(parts).split())


def _note_numbers(node: nodes.Node) -> list[str]:
    return [n for sup in node.findall(nodes.superscript) for n in re.findall(r"\d+", sup.astext())]


def _status(text: str) -> str | None:
    lower = text.lower()
    if lower in NOT_SUPPORTED:
        return None
    for status, _ in STATUSES:
        if lower == status:
            return status
    raise _UnknownStatus(text)


def _is_status(text: str) -> bool:
    try:
        _status(text)
    except _UnknownStatus:
        return False
    return True


def _inline_content(entry: nodes.Node) -> list[nodes.Node]:
    """Copy the content of a table cell, without its paragraph wrappers."""
    content = []
    for child in entry.children:
        if isinstance(child, nodes.system_message):
            continue
        if isinstance(child, nodes.paragraph):
            if content:
                content.append(nodes.Text(" "))
            content.extend(c.deepcopy() for c in child.children)
        else:
            content.append(child.deepcopy())
    return content


def _superscript(number: int) -> str:
    return "".join(SUPERSCRIPTS[int(d)] for d in str(number))


def _parse_tabs(tabs: nodes.container):
    """Read the series tables of a tab set.

    Return ``(caption, series, intros, features)``, or ``None`` if the tab set
    does not contain software maturity tables. ``intros`` is the content of the
    tabs other than the table, as ``(series, nodes)``. Tabs with the same
    content share an entry, with ``None`` as series if all tabs share it.
    """

    def skip(reason):
        logger.warning(
            "software maturity table is shown as tabs: %s; see the table format "
            "comment in software_maturity.rst",
            reason,
            location=tabs,
            type="sml_feature_view",
        )

    tablist = next((c for c in tabs.children if isinstance(c, SphinxTabsTablist)), None)
    panels = [c for c in tabs.children if isinstance(c, SphinxTabsPanel)]
    if tablist is None or not panels:
        return skip("no tab list or panels")
    labels = [tab.astext().strip() for tab in tablist.children if isinstance(tab, SphinxTabsTab)]
    if len(labels) != len(panels):
        return skip("number of tabs and panels differ")

    caption = None
    series = []
    intros = []
    features: dict[tuple[str, ...], _Feature] = {}
    unknown = []
    for label, panel in zip(labels, panels, strict=True):
        tables = list(panel.findall(nodes.table))
        if len(tables) != 1:
            return skip(f"tab {label!r} has {len(tables)} tables")
        table = tables[0]
        intro = [
            child.deepcopy()
            for child in panel.children
            if not isinstance(child, nodes.system_message) and not list(child.findall(nodes.table))
        ]
        if intro:
            intros.append((label, intro))
        title = next(iter(table.findall(nodes.title)), None)
        if caption is None and title is not None:
            caption = title.astext()
        heads = list(table.findall(nodes.thead))
        bodies = list(table.findall(nodes.tbody))
        if len(heads) != 1 or len(bodies) != 1:
            return skip(f"table in tab {label!r} has no header row")

        columns = [_text(entry) for entry in heads[0].children[-1].children[1:]]
        if not columns or not all(columns):
            return skip(f"table in tab {label!r} has empty column headers")
        rows = [row.children for row in bodies[0].children]
        if any(len(entries) != len(columns) + 1 for entries in rows):
            return skip(f"table in tab {label!r} has rows with spanning cells")

        # Columns without any status value, such as sample names, are details
        # of the feature. All other columns are devices.
        detail_columns = [
            j
            for j in range(len(columns))
            if not any(_is_status(_text(entries[j + 1])) for entries in rows)
        ]
        devices = [c for j, c in enumerate(columns) if j not in detail_columns]
        if not devices:
            return skip(f"table in tab {label!r} has no status values")
        series.append((label, devices))

        for entries in rows:
            # Rows can share a name and differ in their details, for example
            # one front-end module with two implementations.
            key = (_text(entries[0]), *(_text(entries[j + 1]) for j in detail_columns))
            feature = features.setdefault(key, _Feature(key[0]))
            for number in _note_numbers(entries[0]):
                if number not in feature.notes:
                    feature.notes.append(number)
            if not feature.details:
                feature.details = [
                    (columns[j], _inline_content(entries[j + 1])) for j in detail_columns
                ]
            device_entries = [e for j, e in enumerate(entries[1:]) if j not in detail_columns]
            for device, entry in zip(devices, device_entries, strict=True):
                text = _text(entry)
                try:
                    status = _status(text)
                except _UnknownStatus:
                    unknown.append(text)
                    continue
                feature.cells[device] = (status, _note_numbers(entry))

    if unknown:
        values = ", ".join(repr(u) for u in sorted(set(unknown)))
        return skip(f"unknown status values {values}")

    names = [key[0] for key in features]
    for key, feature in features.items():
        details = ", ".join(d for d in key[1:] if d)
        if names.count(key[0]) > 1 and details:
            feature.name = f"{key[0]} ({details})"
    groups: dict[str, tuple[list[str], list[nodes.Node]]] = {}
    for label, intro in intros:
        text = "".join(node.astext() for node in intro)
        groups.setdefault(text, ([], intro))[0].append(label)
    intros = [
        (None if len(shared) == len(series) else ", ".join(shared), intro)
        for shared, intro in groups.values()
    ]
    return caption, series, intros, list(features.values())


def _note_block(tabs: nodes.container):
    """Find the line block that follows a tab set.

    The block can follow the tab set or one of its containers, such as a
    ``toggle``, and can be indented, which makes it a block quote.
    """
    node = tabs
    while node.parent is not None and not isinstance(node, nodes.section):
        parent = node.parent
        index = parent.index(node)
        if index + 1 < len(parent.children):
            block = parent.children[index + 1]
            if (
                isinstance(block, nodes.block_quote)
                and len(block.children) == 1
                and isinstance(block.children[0], nodes.line_block)
            ):
                return block, block.children[0]
            if isinstance(block, nodes.line_block):
                return block, block
            return None, None
        node = parent
    return None, None


def _footnotes(tabs: nodes.container):
    """Read the ``| [n]: text`` lines that follow a tab set."""
    block, lines = _note_block(tabs)
    if lines is None:
        return None, {}

    notes = {}
    for line in lines.children:
        if not isinstance(line, nodes.line) or not line.children:
            return None, {}
        first = line.children[0]
        match = NOTE_LINE.match(first.astext()) if isinstance(first, nodes.Text) else None
        if not match:
            return None, {}
        content = [child.deepcopy() for child in line.children]
        content[0] = nodes.Text(first.astext()[match.end() :])
        notes[match.group(1)] = content
    return block, notes


class _Renderer:
    def __init__(self, index, level, caption, series, intros, features, notes, location):
        self.index = index
        self.level = level
        self.caption = caption or "Features"
        self.series = series
        self.intros = intros
        self.features = features
        self.notes = notes
        self.location = location
        self.undefined_notes: set[str] = set()

    def device_id(self, device: str) -> str:
        return nodes.make_id(f"sml-{self.index}-{device}")

    def note(self, number: str) -> list[nodes.Node]:
        if number not in self.notes:
            if number not in self.undefined_notes:
                self.undefined_notes.add(number)
                logger.warning(
                    "software maturity note [%s] is not defined; see the table format "
                    "comment in software_maturity.rst",
                    number,
                    location=self.location,
                    type="sml_feature_view",
                )
            return [nodes.Text(f"[{number}]")]
        return [child.deepcopy() for child in self.notes[number]]

    def note_text(self, number: str) -> str:
        return "".join(child.astext() for child in self.note(number)).strip()

    def heading(self, text: str, level: int, classes: list[str]) -> nodes.rubric:
        heading = nodes.rubric(text, text, classes=classes)
        heading["heading-level"] = min(level, 6)
        heading["ids"].append(self.heading_id(text))
        return heading

    def heading_id(self, text: str) -> str:
        return nodes.make_id(f"sml-{self.index}-{text}")

    @staticmethod
    def labelled(label: str, classes: list[str]) -> nodes.paragraph:
        para = nodes.paragraph(classes=classes)
        para += nodes.strong(text=label + ": ")
        return para

    def note_paragraph(self, number: str, mark: str | None = None) -> nodes.paragraph:
        para = nodes.paragraph(classes=["sml-note"])
        if mark:
            para += nodes.inline(text=mark, classes=["sml-mark"])
            para += nodes.Text(" ")
        para.extend(self.note(number))
        return para

    def device_tags(self, feature, devices, status, marks) -> nodes.bullet_list:
        tags = nodes.bullet_list(classes=["sml-chips"])
        for device in devices:
            tag = nodes.reference(
                "",
                "",
                refuri="#" + self.device_id(device),
                internal=True,
                classes=["sml-tag", "sml-device", "sml-" + status],
            )
            tag += nodes.Text(device)
            numbers = [n for n in feature.cell_notes(device) if n in marks]
            if numbers:
                tag += nodes.inline(
                    text="\u00a0" + "".join(marks[n] for n in numbers), classes=["sml-mark"]
                )
            item = nodes.list_item()
            para = nodes.paragraph()
            para += tag
            item += para
            tags += item
        return tags

    def series_panel(self, feature, name, devices) -> nodes.container | None:
        by_status = {
            status: [d for d in devices if feature.status(d) == status] for status, _ in STATUSES
        }
        if not any(by_status.values()):
            return None
        missing = [d for d in devices if feature.status(d) is None]

        marks = {}
        for status, _ in STATUSES:
            for device in by_status[status]:
                for number in feature.cell_notes(device):
                    if number not in marks:
                        marks[number] = _superscript(len(marks) + 1)

        panel = nodes.container(classes=["sml-series"])
        title = nodes.paragraph(classes=["sml-series-title"])
        title += nodes.strong(text=name)
        panel += title
        for status, label in STATUSES:
            if by_status[status]:
                row = nodes.container(classes=["sml-status-row", "sml-row-" + status])
                row += self.labelled(label, ["sml-status-label"])
                row += self.device_tags(feature, by_status[status], status, marks)
                panel += row
        if missing:
            para = self.labelled("Not supported", ["sml-unsupported"])
            para += nodes.Text(", ".join(missing))
            panel += para
        for number, mark in marks.items():
            panel += self.note_paragraph(number, mark)
        return panel

    def feature_block(self, feature) -> list[nodes.Node]:
        result = [self.heading(feature.name, self.level, ["sml-feature-title"])]
        for label, content in feature.details:
            if content:
                para = self.labelled(label, ["sml-detail"])
                para.extend(child.deepcopy() for child in content)
                result.append(para)
        result.extend(self.note_paragraph(n) for n in feature.notes)

        if not feature.is_supported_anywhere():
            numbers = []
            for _, devices in self.series:
                for device in devices:
                    numbers.extend(n for n in feature.cell_notes(device) if n not in numbers)
            if numbers:
                result.extend(self.note_paragraph(n) for n in numbers)
            else:
                result.append(
                    nodes.paragraph(
                        text="Not supported on any device.", classes=["sml-unsupported"]
                    )
                )
            return result

        panels = nodes.container(classes=["sml-series-list"])
        unsupported = []
        for name, devices in self.series:
            panel = self.series_panel(feature, name, devices)
            if panel is None:
                unsupported.append(name)
            else:
                panels += panel
        result.append(panels)
        if unsupported:
            para = self.labelled("Not supported", ["sml-unsupported"])
            para += nodes.Text(", ".join(unsupported))
            result.append(para)
        return result

    def device_card(self, device: str) -> nodes.container:
        card = nodes.container(ids=[self.device_id(device)], classes=["sml-device-card"])
        name = nodes.paragraph(classes=["sml-device-name"])
        name += nodes.strong(text=device)
        card += name

        def entry(feature):
            numbers = feature.notes + [
                n for n in feature.cell_notes(device) if n not in feature.notes
            ]
            notes = [self.note_text(n) for n in numbers]
            return [nodes.Text(f"{feature.name} ({'; '.join(notes)})" if notes else feature.name)]

        def link(feature):
            refuri = "#" + self.heading_id(feature.name)
            return [nodes.reference("", feature.name, refuri=refuri, internal=True)]

        def group(label, status, items):
            if not items:
                return
            card.append(
                nodes.paragraph(
                    "",
                    "",
                    nodes.strong(text=label + ":"),
                    classes=["sml-card-row", "sml-" + status],
                )
            )
            bullets = nodes.bullet_list(classes=["sml-card-list", "sml-" + status])
            for content in items:
                bullets += nodes.list_item("", nodes.paragraph("", "", *content))
            card.append(bullets)

        listed = [f for f in self.features if device in f.cells]
        for status, label in STATUSES:
            group(label, status, [entry(f) for f in listed if f.status(device) == status])
        group(
            "Not supported",
            "unsupported",
            [
                [nodes.Text(f.name)]
                for f in listed
                if f.status(device) is None and f.is_supported_anywhere()
            ],
        )
        group(
            "See notes",
            "other",
            [link(f) for f in listed if not f.is_supported_anywhere() and f.cell_notes(device)],
        )
        return card

    def intro_block(self) -> nodes.container:
        """Show the text of the tabs, labelled with their series."""
        block = nodes.container(classes=["sml-series-intro"])
        for label, intro in self.intros:
            if label and all(isinstance(node, nodes.paragraph) for node in intro):
                para = self.labelled(label, [])
                for i, node in enumerate(intro):
                    if i:
                        para += nodes.Text(" ")
                    para.extend(child.deepcopy() for child in node.children)
                block += para
                continue
            if label:
                block += self.labelled(label, [])
            block.extend(node.deepcopy() for node in intro)
        return block

    def render(self) -> nodes.container:
        view = nodes.container(classes=["sml-feature-view"])
        if self.intros:
            view += self.intro_block()
        for feature in self.features:
            view.extend(self.feature_block(feature))

        view += self.heading(f"{self.caption} by device", self.level, ["sml-devices-title"])
        for name, devices in self.series:
            view += self.heading(name, self.level + 1, ["sml-devices-series"])
            grid = nodes.container(classes=["sml-device-grid"])
            for device in devices:
                grid += self.device_card(device)
            view += grid
        return view


def convert_maturity_tables(app: Sphinx, doctree: nodes.document) -> None:
    if app.env.docname not in app.config.sml_feature_view_docs:
        return

    tab_sets = [
        node
        for node in doctree.findall(nodes.container)
        if "sphinx-tabs" in node["classes"] and not isinstance(node, SphinxTabsPanel)
    ]
    for index, tabs in enumerate(tab_sets):
        parsed = _parse_tabs(tabs)
        if parsed is None:
            continue
        caption, series, intros, features = parsed
        block, notes = _footnotes(tabs)

        depth, parent = 0, tabs.parent
        while parent is not None:
            depth += isinstance(parent, nodes.section)
            parent = parent.parent

        view = _Renderer(
            index, depth + 1, caption, series, intros, features, notes, tabs
        ).render()
        tabs.replace_self(view)
        if block is not None:
            block.parent.remove(block)


def add_resources(app: Sphinx) -> None:
    if RESOURCES_DIR.as_posix() not in app.config.html_static_path:
        app.config.html_static_path.append(RESOURCES_DIR.as_posix())


def install_resources(app: Sphinx, pagename, templatename, context, doctree) -> None:
    if app.builder.format != "html" or not doctree:
        return
    if any("sml-feature-view" in node["classes"] for node in doctree.findall(nodes.container)):
        app.add_css_file("sml_feature_view.css")
        app.add_js_file("sml_feature_view.js")


def setup(app: Sphinx):
    app.add_config_value("sml_feature_view_docs", [], "env")

    app.connect("builder-inited", add_resources)
    app.connect("doctree-read", convert_maturity_tables)
    app.connect("html-page-context", install_resources)

    return {
        "version": __version__,
        "parallel_read_safe": True,
        "parallel_write_safe": True,
    }
