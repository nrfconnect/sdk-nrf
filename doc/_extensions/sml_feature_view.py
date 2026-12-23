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
converted. The tables are read from the rst source text, before it is parsed,
and each ``tabs`` block is replaced with an internal ``sml-feature-view``
directive. The directive renders the data as plain HTML and embeds it as JSON,
which the script of the page uses to build the interactive views. The JSON is
also published next to the page.

A tab set that does not follow the format is shown as tabs, with a build
warning. The format is documented in a comment before the first table of the
software maturity page.
"""

import json
import re
from dataclasses import dataclass, field
from pathlib import Path

from docutils import nodes
from docutils.statemachine import StringList
from sphinx.application import Sphinx
from sphinx.util import logging
from sphinx.util.docutils import SphinxDirective
from sphinx.util.parsing import nested_parse_to_nodes

__version__ = "0.2.0"

logger = logging.getLogger(__name__)

RESOURCES_DIR = Path(__file__).parent / "static"
DATA_KEY = "sml_feature_view_tables"
FORMAT_HINT = "see the table format comment in software_maturity.rst"

STATUSES = (
    ("supported", "Supported"),
    ("experimental", "Experimental"),
    ("deprecated", "Deprecated"),
)
NOT_SUPPORTED = {"", "-", "--", "\u2013", "\u2014", "not supported"}

TABS = re.compile(r"^(?P<indent> *)\.\. tabs::\s*$")
TAB = re.compile(r"^(?P<indent> *)\.\. (?:group-)?tab::\s*(?P<label>.+?)\s*$")
LIST_TABLE = re.compile(r"^(?P<indent> *)\.\. list-table::\s*(?P<title>.*?)\s*$")
OPTION = re.compile(r"^\s*:(?P<name>[\w-]+):\s*(?P<value>.*?)\s*$")
ROW = re.compile(r"^(?P<indent> *)\* -(?: (?P<text>.*))?$")
CELL = re.compile(r"^(?P<indent> *)-(?: (?P<text>.*))?$")
SUP = re.compile(r"(?:\\ )?:sup:`(?P<numbers>[^`]*)`")
NOTE_LINE = re.compile(r"^\| \[(?P<number>\d+)\]:\s*(?P<text>.*)$")

# Unicode superscripts stay separate from device names in plain text
# ("nRF54L15 ¹"), while <sup>1</sup> is extracted as "nRF54L151".
SUPERSCRIPTS = "⁰¹²³⁴⁵⁶⁷⁸⁹"


class FormatError(Exception):
    """A tabs block that does not follow the documented table format."""

    def __init__(self, message: str, line: int):
        super().__init__(message)
        self.line = line


# Reading the rst source


@dataclass
class _Cell:
    """The rst text of a cell, without its ``:sup:`` note numbers."""

    text: str
    notes: list[str]
    line: int


@dataclass
class _SourceTable:
    """A tabs block, as read from the rst source."""

    caption: str | None = None
    series: list[tuple[str, list[str]]] = field(default_factory=list)
    # The text of a tab other than its table, as (series, [(line, line number)])
    intros: list[tuple[str, list[tuple[str, int]]]] = field(default_factory=list)
    detail_labels: list[str] = field(default_factory=list)
    # One row per feature and series: (series, name cell, detail cells, device cells)
    rows: list[tuple[str, _Cell, list[_Cell], dict[str, _Cell]]] = field(default_factory=list)
    notes: dict[str, tuple[str, int]] = field(default_factory=dict)
    line: int = 0


def _indent(line: str) -> int:
    return len(line) - len(line.lstrip(" "))


def _block_end(lines: list[str], start: int, indent: int) -> int:
    """Return the index after the block of lines indented more than ``indent``."""
    end = start
    for i in range(start, len(lines)):
        if lines[i].strip() and _indent(lines[i]) <= indent:
            break
        end = i + 1
    while end > start and not lines[end - 1].strip():
        end -= 1
    return end


def _is_comment(line: str) -> bool:
    stripped = line.strip()
    return stripped.startswith("..") and "::" not in stripped and not stripped.startswith(".. _")


def _cell(parts: list[str], line: int) -> _Cell:
    text = " ".join(" ".join(parts).split())
    notes = [n for match in SUP.finditer(text) for n in re.findall(r"\d+", match["numbers"])]
    return _Cell(SUP.sub("", text).strip(), notes, line)


def _status(text: str) -> str | None:
    lower = text.lower()
    if lower in NOT_SUPPORTED:
        return None
    for status, _ in STATUSES:
        if lower == status:
            return status
    raise ValueError(text)


def _is_status(text: str) -> bool:
    try:
        _status(text)
    except ValueError:
        return False
    return True


def _read_rows(lines: list[str], start: int, end: int) -> list[list[_Cell]]:
    """Read the rows of a list-table body."""
    rows: list[list[_Cell]] = []
    parts: list[str] | None = None
    row_indent = None
    for i in range(start, end):
        line = lines[i]
        if not line.strip():
            continue
        row = ROW.match(line)
        cell = CELL.match(line)
        if row and (row_indent is None or _indent(line) == row_indent):
            row_indent = _indent(line)
            rows.append([])
            parts = [row["text"] or ""]
            rows[-1].append(_cell(parts, i + 1))
        elif cell and row_indent is not None and _indent(line) == row_indent + 2:
            parts = [cell["text"] or ""]
            rows[-1].append(_cell(parts, i + 1))
        elif parts is not None and row_indent is not None and _indent(line) > row_indent + 2:
            parts.append(line.strip())
            rows[-1][-1] = _cell(parts, rows[-1][-1].line)
        elif _is_comment(line):
            continue
        else:
            raise FormatError(f"unexpected line in a list-table: {line.strip()!r}", i + 1)
    return rows


def _read_tab(lines, start, end, label, table: _SourceTable) -> None:
    """Read the list-table and the other text of one tab."""
    found = None
    intro: list[str] = []
    i = start
    while i < end:
        line = lines[i]
        match = LIST_TABLE.match(line)
        if match:
            if found is not None:
                raise FormatError(f"tab {label!r} has more than one list-table", i + 1)
            found = i
            i = _block_end(lines, i + 1, _indent(line))
            continue
        if _is_comment(line):
            i = _block_end(lines, i + 1, _indent(line))
            continue
        if line.strip().startswith(".. ") and "::" in line:
            raise FormatError(f"tab {label!r} contains a {line.strip()!r} block", i + 1)
        intro.append((line, i + 1))
        i += 1
    if found is None:
        raise FormatError(f"tab {label!r} has no list-table", start + 1)

    table_indent = _indent(lines[found])
    title = LIST_TABLE.match(lines[found])["title"]
    if title and table.caption is None:
        table.caption = title
    table_end = _block_end(lines, found + 1, table_indent)
    body = found + 1
    options = {}
    while body < table_end and (not lines[body].strip() or OPTION.match(lines[body])):
        option = OPTION.match(lines[body])
        if option:
            options[option["name"]] = option["value"]
        body += 1
    if options.get("header-rows") != "1":
        raise FormatError(f"list-table in tab {label!r} needs :header-rows: 1", found + 1)

    rows = _read_rows(lines, body, table_end)
    if len(rows) < 2:
        raise FormatError(f"list-table in tab {label!r} has no feature rows", found + 1)
    header, rows = rows[0], rows[1:]
    columns = [cell.text for cell in header[1:]]
    if not columns or not all(columns):
        raise FormatError(f"list-table in tab {label!r} has empty column headers", header[0].line)
    for row in rows:
        if len(row) != len(columns) + 1:
            raise FormatError(
                f"row {row[0].text!r} in tab {label!r} has {len(row)} cells, "
                f"but the header has {len(columns) + 1}",
                row[0].line,
            )

    # Columns without any status value, such as sample names, are details
    # of the feature. All other columns are devices.
    details = [j for j in range(len(columns)) if not any(_is_status(r[j + 1].text) for r in rows)]
    devices = [c for j, c in enumerate(columns) if j not in details]
    if not devices:
        raise FormatError(f"list-table in tab {label!r} has no status values", found + 1)
    labels = [columns[j] for j in details]
    if table.series and labels != table.detail_labels:
        raise FormatError(f"tab {label!r} has different detail columns", found + 1)
    table.detail_labels = labels

    unknown = {
        row[j + 1].text: row[j + 1].line
        for row in rows
        for j in range(len(columns))
        if j not in details and not _is_status(row[j + 1].text)
    }
    if unknown:
        values = ", ".join(repr(u) for u in sorted(unknown))
        raise FormatError(f"unknown status values {values}", min(unknown.values()))

    table.series.append((label, devices))
    for row in rows:
        cells = {c: row[j + 1] for j, c in enumerate(columns) if j not in details}
        table.rows.append((label, row[0], [row[j + 1] for j in details], cells))
    text = [line for line, _ in intro if line.strip()]
    if text:
        indent = min(_indent(line) for line in text)
        table.intros.append((label, [(line[indent:], n) for line, n in intro]))


def _read_tabs(lines: list[str], start: int) -> tuple[_SourceTable, int]:
    """Read the tabs block at ``start``.

    Return the table and the end of the note block that follows the tabs block.
    """
    indent = _indent(lines[start])
    end = _block_end(lines, start + 1, indent)
    table = _SourceTable(line=start + 1)

    tabs = [i for i in range(start + 1, end) if TAB.match(lines[i])]
    if not tabs:
        raise FormatError("tabs block has no tabs", start + 1)
    tab_indent = _indent(lines[tabs[0]])
    tabs = [i for i in tabs if _indent(lines[i]) == tab_indent]
    for i, tab in enumerate(tabs):
        tab_end = tabs[i + 1] if i + 1 < len(tabs) else end
        label = TAB.match(lines[tab])["label"]
        _read_tab(lines, tab + 1, tab_end, label, table)

    # The note block follows the tabs block, or the container of the tabs
    # block, such as a toggle.
    notes_start = end
    while notes_start < len(lines) and not lines[notes_start].strip():
        notes_start += 1
    notes_end = notes_start
    while notes_end < len(lines) and lines[notes_end].strip().startswith("| "):
        match = NOTE_LINE.match(lines[notes_end].strip())
        if not match:
            raise FormatError("note lines must have the form '| [1]: Note text'", notes_end + 1)
        table.notes[match["number"]] = (match["text"], notes_end + 1)
        notes_end += 1
    return table, notes_end


def _convert(app: Sphinx, source: list[str], location) -> None:
    """Replace the tabs blocks of a source with ``sml-feature-view`` directives.

    The replaced lines are left empty, so the line numbers of the rest of the
    source do not change. ``location`` returns the location of a line for
    warnings.
    """
    lines = source[0].split("\n")
    tables = app.env.temp_data.setdefault(DATA_KEY, {})
    i = 0
    while i < len(lines):
        match = TABS.match(lines[i])
        if not match:
            i += 1
            continue
        # Count all tab sets, so that the IDs of a section do not change when
        # another section is shown as tabs.
        key = str(app.env.temp_data.get(DATA_KEY + "_count", 0))
        app.env.temp_data[DATA_KEY + "_count"] = int(key) + 1
        try:
            table, notes_end = _read_tabs(lines, i)
        except FormatError as error:
            logger.warning(
                "software maturity table is shown as tabs: %s; %s",
                error,
                FORMAT_HINT,
                location=location(error.line),
                type="sml_feature_view",
            )
            i += 1
            continue
        tables[key] = table
        for j in range(i, notes_end):
            lines[j] = ""
        lines[i] = f"{match['indent']}.. sml-feature-view:: {key}"
        i = notes_end
    source[0] = "\n".join(lines)


def read_source(app: Sphinx, docname: str, source: list[str]) -> None:
    if docname in app.config.sml_feature_view_docs:
        _convert(app, source, lambda line: (docname, line))


def read_include(app: Sphinx, path: Path, docname: str, source: list[str]) -> None:
    if docname in app.config.sml_feature_view_docs:
        _convert(app, source, lambda line: f"{path}:{line}")


# Rendering


class _Feature:
    def __init__(self, name: str):
        self.name = name
        self.notes: list[str] = []
        self.cells: dict[str, tuple[str | None, list[str]]] = {}
        self.details: list[tuple[str, list[nodes.Node]]] = []
        self.detail_text: list[str] = []

    def status(self, device: str) -> str | None:
        return self.cells.get(device, (None, []))[0]

    def cell_notes(self, device: str) -> list[str]:
        return self.cells.get(device, (None, []))[1]

    def is_supported_anywhere(self) -> bool:
        return any(status for status, _ in self.cells.values())


class sml_table(nodes.General, nodes.Element):  # noqa: N801
    """A software maturity table, parsed by the ``sml-feature-view`` directive.

    The children are the parsed rst of the table: the caption, the labels of
    the detail columns, the notes, the feature rows, and the text of the tabs.
    ``render_tables`` replaces the node with the feature view, after the
    substitutions of the document are resolved.
    """


class sml_data(nodes.General, nodes.Element):  # noqa: N801
    """The data of a feature view, written as JSON in HTML."""


def _superscript(number: int) -> str:
    return "".join(SUPERSCRIPTS[int(d)] for d in str(number))


def _plain(node: nodes.Node) -> str:
    return " ".join(node.astext().split())


class _Renderer:
    def __init__(self, node: sml_table):
        table: _SourceTable = node["table"]
        caption, labels, notes, rows, intros = node.children
        self.location = node
        self.index = node["index"]
        self.level = node["level"]
        self.caption = _plain(caption) or "Features"
        self.series = table.series
        self.undefined_notes: set[str] = set()
        self.notes = {note["number"]: note.children for note in notes.children}
        self.features = self.read_features(table, [_plain(c) for c in labels.children], rows)
        # Tabs with the same text share an entry, without a series if all
        # tabs share it.
        self.intros = [
            (
                None if len(intro["series"]) == len(self.series) else ", ".join(intro["series"]),
                intro.children,
            )
            for intro in intros.children
        ]
        self.data = {
            "id": f"sml-{self.index}",
            "caption": self.caption,
            "series": [],
            "features": [],
            "notes": {},
        }

    @staticmethod
    def read_features(table: _SourceTable, labels: list[str], rows) -> list[_Feature]:
        features: dict[tuple[str, ...], _Feature] = {}
        for (_, name, details, cells), row in zip(table.rows, rows.children, strict=True):
            name_node, *detail_nodes = row.children
            # Rows can share a name and differ in their details, for example
            # one front-end module with two implementations.
            key = (name.text, *(d.text for d in details))
            feature = features.get(key)
            if feature is None:
                feature = features[key] = _Feature(_plain(name_node))
                feature.details = [
                    (label, d.children) for label, d in zip(labels, detail_nodes, strict=True)
                ]
                feature.detail_text = [_plain(d) for d in detail_nodes]
            feature.notes.extend(n for n in name.notes if n not in feature.notes)
            for device, cell in cells.items():
                feature.cells[device] = (_status(cell.text), cell.notes)

        names = [feature.name for feature in features.values()]
        for feature in features.values():
            details = ", ".join(d for d in feature.detail_text if d)
            if names.count(feature.name) > 1 and details:
                feature.name = f"{feature.name} ({details})"
        return list(features.values())

    def device_id(self, device: str) -> str:
        return nodes.make_id(f"sml-{self.index}-{device}")

    def heading_id(self, text: str) -> str:
        return nodes.make_id(f"sml-{self.index}-{text}")

    def note_id(self, number: str) -> str:
        return f"sml-{self.index}-note-{number}"

    def note(self, number: str) -> list[nodes.Node]:
        if number not in self.notes:
            if number not in self.undefined_notes:
                self.undefined_notes.add(number)
                logger.warning(
                    "software maturity note [%s] is not defined; %s",
                    number,
                    FORMAT_HINT,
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

        panel = nodes.container(
            ids=[nodes.make_id(f"sml-{self.index}-{feature.name}-{name}")],
            classes=["sml-series"],
        )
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
        heading = self.heading(feature.name, self.level, ["sml-feature-title"])
        data = {
            "name": feature.name,
            "id": heading["ids"][0],
            "notes": feature.notes,
            "details": [],
            "status": {},
            "device_notes": {},
            "panels": {},
            "series_list": None,
            "unsupported": None,
        }
        for device in feature.cells:
            if feature.status(device):
                data["status"][device] = feature.status(device)
            if feature.cell_notes(device):
                data["device_notes"][device] = feature.cell_notes(device)
        self.data["features"].append(data)

        result = [heading]
        for j, (label, content) in enumerate(feature.details):
            if content:
                para = self.labelled(label, ["sml-detail"])
                para["ids"].append(f"{heading['ids'][0]}-detail-{j}")
                para.extend(child.deepcopy() for child in content)
                result.append(para)
                data["details"].append({"label": label, "id": para["ids"][0]})
        result.extend(self.note_paragraph(n) for n in feature.notes)

        if not feature.is_supported_anywhere():
            numbers = []
            for _, devices in self.series:
                for device in devices:
                    numbers.extend(n for n in feature.cell_notes(device) if n not in numbers)
            if numbers:
                result.extend(self.note_paragraph(n) for n in numbers)
                data["notes"] = data["notes"] + [n for n in numbers if n not in data["notes"]]
            else:
                result.append(
                    nodes.paragraph(
                        text="Not supported on any device.", classes=["sml-unsupported"]
                    )
                )
            return result

        panels = nodes.container(ids=[f"{heading['ids'][0]}-series"], classes=["sml-series-list"])
        data["series_list"] = panels["ids"][0]
        unsupported = []
        for k, (name, devices) in enumerate(self.series):
            panel = self.series_panel(feature, name, devices)
            if panel is None:
                unsupported.append(name)
            else:
                panels += panel
                data["panels"][str(k)] = panel["ids"][0]
        if unsupported:
            para = self.labelled("Not supported", ["sml-unsupported"])
            para["ids"].append(f"{panels['ids'][0]}-none")
            para += nodes.Text(", ".join(unsupported))
            panels += para
            data["unsupported"] = para["ids"][0]
        result.append(panels)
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

    def note_store(self) -> nodes.container:
        """The notes of the section, which the table view shows below the table."""
        store = nodes.container(classes=["sml-note-store"])
        for number in self.notes:
            para = nodes.paragraph(ids=[self.note_id(number)])
            para.extend(self.note(number))
            store += para
            self.data["notes"][number] = {"id": self.note_id(number), "text": None}
        return store

    def render(self) -> nodes.container:
        view = nodes.container(ids=[self.data["id"]], classes=["sml-feature-view"])
        if self.intros:
            view += self.intro_block()
        features = nodes.container(classes=["sml-list"])
        for feature in self.features:
            features.extend(self.feature_block(feature))
        view += features

        title = self.heading(f"{self.caption} by device", self.level, ["sml-devices-title"])
        view += title
        self.data["devices_title"] = title["ids"][0]
        for name, devices in self.series:
            heading = self.heading(name, self.level + 1, ["sml-devices-series"])
            view += heading
            grid = nodes.container(ids=[heading["ids"][0] + "-grid"], classes=["sml-device-grid"])
            for device in devices:
                grid += self.device_card(device)
            view += grid
            self.data["series"].append(
                {
                    "name": name,
                    "heading": heading["ids"][0],
                    "grid": grid["ids"][0],
                    "devices": [{"name": d, "id": self.device_id(d)} for d in devices],
                }
            )
        view += self.note_store()
        view += sml_data(data=self.data)
        return view


class SmlFeatureView(SphinxDirective):
    """Parse a table that ``_convert`` replaced with this directive."""

    required_arguments = 1

    def inline(self, text: str, line: int, **attributes) -> nodes.inline:
        content, messages = self.parse_inline(text, lineno=line)
        return nodes.inline("", "", *content, *messages, **attributes)

    def run(self) -> list[nodes.Node]:
        key = self.arguments[0]
        table = self.env.temp_data.get(DATA_KEY, {}).get(key)
        if table is None:
            return []
        node = sml_table(table=table, index=int(key), level=self.state.memo.section_level + 1)
        self.set_source_info(node)
        node += self.inline(table.caption or "", table.line)
        node += nodes.container("", *(self.inline(t, table.line) for t in table.detail_labels))
        node += nodes.container(
            "",
            *(
                self.inline(text, line, number=number)
                for number, (text, line) in table.notes.items()
            ),
        )
        node += nodes.container(
            "",
            *(
                nodes.container(
                    "",
                    self.inline(name.text, name.line),
                    *(self.inline(d.text, d.line) for d in details),
                )
                for _, name, details, _ in table.rows
            ),
        )

        source = self.get_source_info()[0]
        intros: dict[str, nodes.container] = {}
        for label, lines in table.intros:
            text = "\n".join(line for line, _ in lines).strip()
            if text not in intros:
                content = StringList(
                    [line for line, _ in lines], items=[(source, n - 1) for _, n in lines]
                )
                intros[text] = nodes.container(
                    "", *nested_parse_to_nodes(self.state, content), series=[]
                )
            intros[text]["series"].append(label)
        node += nodes.container("", *intros.values())
        return [node]


def render_tables(app: Sphinx, doctree: nodes.document) -> None:
    for node in list(doctree.findall(sml_table)):
        node.replace_self(_Renderer(node).render())


def add_note_texts(app: Sphinx, doctree: nodes.document, docname: str) -> None:
    """Add the text of the notes to the data, after the references are resolved."""
    by_id = {node_id: node for node in doctree.findall(nodes.Element) for node_id in node["ids"]}
    for data in doctree.findall(sml_data):
        for note in data["data"]["notes"].values():
            if note["id"] in by_id:
                note["text"] = by_id[note["id"]].astext().strip()


def visit_sml_data_html(self, node: sml_data) -> None:
    data = json.dumps(node["data"], ensure_ascii=False).replace("</", "<\\/")
    self.body.append(f'<script type="application/json" class="sml-data">{data}</script>')
    raise nodes.SkipNode


def skip_node(self, node: nodes.Node) -> None:
    raise nodes.SkipNode


def add_resources(app: Sphinx) -> None:
    if RESOURCES_DIR.as_posix() not in app.config.html_static_path:
        app.config.html_static_path.append(RESOURCES_DIR.as_posix())


def install_resources(app: Sphinx, pagename, templatename, context, doctree) -> None:  # noqa: ARG001
    if app.builder.format != "html" or not doctree:
        return
    sections = [node["data"] for node in doctree.findall(sml_data)]
    if not sections:
        return
    app.add_css_file("sml_feature_view.css")
    app.add_js_file("sml_feature_view.js")

    path = Path(app.outdir) / f"{pagename}.json"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(
        json.dumps({"page": pagename, "sections": sections}, ensure_ascii=False, indent=1),
        encoding="utf-8",
    )
    href = Path(pagename).name + ".json"
    context["metatags"] = context.get("metatags", "") + (
        f'\n<link rel="alternate" type="application/json" href="{href}">'
    )


def setup(app: Sphinx):
    app.add_config_value("sml_feature_view_docs", [], "env")
    app.add_directive("sml-feature-view", SmlFeatureView)
    app.add_node(
        sml_data,
        html=(visit_sml_data_html, None),
        latex=(skip_node, None),
        text=(skip_node, None),
        man=(skip_node, None),
        texinfo=(skip_node, None),
    )

    app.connect("builder-inited", add_resources)
    app.connect("source-read", read_source)
    app.connect("include-read", read_include)
    app.connect("doctree-read", render_tables)
    app.connect("doctree-resolved", add_note_texts)
    app.connect("html-page-context", install_resources)

    return {
        "version": __version__,
        "parallel_read_safe": True,
        "parallel_write_safe": True,
    }
