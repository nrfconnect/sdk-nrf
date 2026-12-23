# Copyright (c) 2020 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: Apache-2.0

import os
from pathlib import Path
from itertools import chain
from typing import Callable

import yaml
from docutils import io, statemachine, nodes
from docutils.parsers.rst import directives
from sphinx.util.docutils import SphinxDirective
from sphinx.util import logging

logger = logging.getLogger(__name__)

__version__ = '0.0.2'


class TableFromRows(SphinxDirective):
    has_content = True
    required_arguments = 1
    optional_arguments = 0
    final_argument_whitespace = True
    option_spec = {
        'header': directives.unchanged,
        'rows': directives.unchanged,
    }

    def _load_section(self, lines: list[str], section: str) -> list[str]:
        found_section = False
        section_lines = []
        for line in lines:
            line = line.strip()
            if line == '.. ' + section:
                found_section = True
                continue
            elif line.startswith('.. ') and found_section:
                break
            if found_section and line != '':
                section_lines.append(line)
        if len(section_lines) == 0:
            raise self.severe(f'Problems building table; "{section}" section not found.')
        return section_lines

    def _column_sizes(self, row):
        cols = row.split('|')
        if len(cols) < 2 or cols[0] != '' or cols[-1] != '':
            raise self.severe(f'Row does not look like a table: "{row}"')
        return [len(el.strip()) for el in cols[1:-1]]

    @staticmethod
    def _adjust_column_sizes(sizes, line):
        columns = []
        for size, column in zip(sizes, line.split('|')[1:-1], strict=False):
            column = column.strip()
            columns.append(column + ' ' * (size - len(column)))
        return '|' + '|'.join(columns) + '|'

    def _build_table(self, sizes, header_lines, rows) -> list[str]:
        row_sep = '+' + '+'.join(['-' * size for size in sizes]) + '+'
        table = [row_sep]
        # XXX for header_lines to be len==1?
        for line in header_lines:
            table.append(self._adjust_column_sizes(sizes, line))
        table.append('+' + '+'.join(['=' * size for size in sizes]) + '+')
        for row_set in rows:
            for line in row_set:
                table.append(self._adjust_column_sizes(sizes, line))
            table.append(row_sep)
        return table

    def _find_column_sizes(self, header_lines, rows):
        sizes = self._column_sizes(header_lines[0])
        for row in header_lines[1:]:
            row_sizes = self._column_sizes(row)
            if len(sizes) != len(row_sizes):
                raise self.severe(f'Incompatible number of columns: "{row}"')
            sizes = [max(sizes[i], row_sizes[i]) for i, _ in enumerate(sizes)]
        for row_set in rows:
            for row in row_set:
                row_sizes = self._column_sizes(row)
                if len(sizes) != len(row_sizes):
                    raise self.severe(f'Incompatible number of columns: "{row}"')
                sizes = [max(sizes[i], row_sizes[i]) for i, _ in enumerate(sizes)]
        return sizes

    def _load_header_and_rows(
        self,
        source_path: str,
        header_section: str,
        boards: list[str],
        transform_rows_func: Callable[[list[str]], None] | None = None,
        shields: dict[str, set[str]] | None = None,
    ) -> list[str]:
        try:
            self.state.document.settings.record_dependencies.add(source_path)
            include_file = io.FileInput(source_path=source_path)
        except OSError as error:
            raise self.severe(
                f'Problems with "{self.name}" directive path:\n{io.error_string(error)}.'
            )
        lines = include_file.readlines()
        header_lines = self._load_section(lines, header_section)
        rows = [self._load_section(lines, section) for section in boards]
        if shields and any(shields.values()):
            header_lines[0] += ' Shields |'
            for i, board in enumerate(boards):
                if shields[board]:
                    rows[i][0] += f'``{"`` ``".join(sorted(shields[board]))}``'
                rows[i][0] += ' |'

        if transform_rows_func:
            transform_rows_func(rows)
        column_sizes = self._find_column_sizes(header_lines, rows)
        return self._build_table(column_sizes, header_lines, rows)

    def run(self):
        _, path = self.env.relfn2path(self.arguments[0])

        header = self.options.get('header', None)
        if header is not None:
            header = header.strip()
        else:
            raise self.severe(
                f'Problem with "header" option of "{self.name}" directive:\nEmpty content.'
            )
        rows = self.options.get('rows', None)
        if rows is not None:
            rows = [r.strip() for r in rows.split(',') if r.strip() != '']
        else:
            raise self.severe(f'No "rows" content provided for "{self.name}" ')

        # join all rows for uniqueness, using the order given in
        # the :rows: option.
        all_rows = {}
        all_rows.update(dict.fromkeys(rows))
        raw = '\n'.join(self._load_header_and_rows(path, header, all_rows.keys()))
        lines = statemachine.string2lines(raw)
        self.state_machine.insert_input(lines, path)
        return []


class TableFromTestsYaml(TableFromRows):
    _excepted_file_names = ["tests.yaml"]

    option_spec = {}
    required_arguments = 0

    @staticmethod
    def _merge_rows(rows):
        """Merge rows where all columns except the build target are equal."""

        seen = {}
        to_delete = []
        for row in rows:
            columns = row[0].split('|')[1:-1]
            common_info = '|'.join(columns[:3]) + '|' + '|'.join(columns[4:])
            build_target = columns[3]
            if common_info in seen:
                extended_row = f'| | | | {build_target} |' + ' |' * len(columns[4:])
                seen[common_info].append(extended_row)
                to_delete.append(row)
            else:
                seen[common_info] = row

        for row in to_delete:
            rows.remove(row)

    @staticmethod
    def _normalize_boards(boards: list[str]) -> list[str]:
        return [board.replace("/", "_") for board in boards]

    @staticmethod
    def _get_platform_names(sample_data: dict[str, list[str]] | str) -> list[str]:
        allowed = sample_data.get("platform_allow", [])

        if isinstance(allowed, str):
            # there maybe single platform, stored as string
            # not a list of str, transform
            return [allowed]

        return allowed

    @staticmethod
    def _find_shields(
        shields: dict[str, set[str]], sample_data: dict, platforms: list[str]
    ) -> None:
        """Associate all allowed platforms for a sample with any shield used."""

        extra_args_raw = sample_data.get('extra_args')
        if not extra_args_raw:
            return

        if isinstance(extra_args_raw, str):
            extra_args = extra_args_raw.split()
        else:
            extra_args = extra_args_raw

        for arg in extra_args:
            if "SHIELD=" not in arg:
                continue

            shield = arg.split("SHIELD=")[1]

            # Same namespaces as twister's extra_args handling.
            match arg.split(":"):
                case ["arch", _, _] | [_]:
                    targets = platforms
                case ["platform", name, _]:
                    name = TableFromTestsYaml._normalize_boards([name])[0]
                    targets = [p for p in platforms if name in p]
                case _:
                    logger.warning("Unknown namespace in SHIELD extra argument: %s", arg)
                    continue

            for target in targets:
                shields[target].add(shield)

    def _process_tests_yaml(self, path: str | Path, shields: dict[str, set[str]]) -> None:
        """Add the boards and shields of a single tests.yaml to ``shields``."""

        with open(path) as tests_yaml:
            data = yaml.safe_load(tests_yaml)

        sections = [data.get('common', {}), *data['tests'].values()]
        for section in sections:
            if 'platform_allow' not in section:
                continue

            platforms = TableFromTestsYaml._normalize_boards(
                TableFromTestsYaml._get_platform_names(section)
            )
            for board in platforms:
                shields.setdefault(board, set())

            self._find_shields(shields, section, platforms)

    def _rows_from_tests_yaml(self, path: str) -> dict[str, set[str]]:
        """Search for a tests.yaml file and return a union of all relevant boards.

        Boards are retrieved from the platform_allow sections in the file.
        If the file is not found and the document folder is named "doc", the
        parent folder is searched. Should a tests.yaml still not be found, all
        subfolders are searched and every found tests.yaml is used.

        Shields are retrieved from the extra_args sections in the file for every
        argument prefixed with "SHIELD=".

        nrf51 and qemu boards are ignored."""

        # Path from rst-file in build folder to source build directory.
        rel_path = os.path.relpath(path, self.env.srcdir)

        # In cases where ``path`` for some reason is not pointing to the
        # build folder, remove all instances of '../' from the path.
        rel_path = rel_path.lstrip('..' + os.path.sep)

        # Path to the origin of the rst-file outside the build folder
        dir_path = Path(self.config.table_from_rows_base_dir) / rel_path

        tests_yamls = list(
            chain(*(dir_path.glob(f'**/{name}') for name in self._excepted_file_names))
        )
        if rel_path.endswith("doc"):
            tests_yamls += [
                dir_path.parent / name
                for name in self._excepted_file_names
                if (dir_path.parent / name).exists()
            ]

        if not tests_yamls:
            raise self.severe(f'"{path}" not found')

        shields: dict[str, set[str]] = {}
        for tests_yaml_path in tests_yamls:
            self._process_tests_yaml(tests_yaml_path, shields)

        boards = sorted(
            (b for b in shields if not b.startswith(('qemu', 'nrf51'))),
            reverse=True,
        )

        if not boards:
            raise self.severe(f'{path} has no relevant platform_allow')

        return {board: shields[board] for board in boards}

    def run(self) -> list[nodes.Node]:
        reference_file = self.config.table_from_tests_yaml_board_reference
        _, path = self.env.relfn2path(reference_file)

        source = self.state_machine.input_lines.source(
            self.lineno - self.state_machine.input_offset - 1
        )
        source_dir = os.path.dirname(os.path.abspath(source))
        board_shields = self._rows_from_tests_yaml(source_dir)

        raw = '\n'.join(
            self._load_header_and_rows(
                path,
                'heading',
                list(board_shields),
                transform_rows_func=self._merge_rows,
                shields=board_shields,
            )
        )
        lines = statemachine.string2lines(raw)
        self.state_machine.insert_input(lines, path)
        return []


def setup(app):
    app.add_config_value('table_from_rows_base_dir', None, 'env')
    app.add_config_value('table_from_tests_yaml_board_reference', None, 'env')

    directives.register_directive('table-from-rows', TableFromRows)
    directives.register_directive('table-from-tests-yaml', TableFromTestsYaml)

    return {
        'version': __version__,
        'parallel_read_safe': True,
        'parallel_write_safe': True,
    }
