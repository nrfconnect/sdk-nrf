#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

import sys
from pathlib import Path

import pytest
import yaml
from sbom_reports import read_tag_value, sha1


@pytest.fixture
def extractor(monkeypatch):
    monkeypatch.syspath_prepend(str(Path(__file__).resolve().parents[1]))
    import input_build

    return input_build


@pytest.mark.parametrize(
    'record',
    [
        pytest.param('LOAD libextra.a', id='gnu'),
        pytest.param('  1000 1000 20 4 libextra.a(member.o):(.text)', id='lld'),
    ],
)
def test_map_only_archive(extractor, tmp_path, monkeypatch, record):
    archive = tmp_path / 'libextra.a'
    archive.touch()
    map_file = tmp_path / 'app.map'
    map_file.write_text(record + '\n')
    reader = extractor.InputBuild(None, tmp_path)
    monkeypatch.setattr(extractor.args, 'allowed_in_map_file_only', set(), raising=False)
    with pytest.raises(extractor.SbomException, match='is not detected in a build system'):
        reader.validate_with_map_files([], [map_file])
    monkeypatch.setattr(extractor.args, 'allowed_in_map_file_only', {archive.name})
    inputs = []
    reader.validate_with_map_files(inputs, [map_file])
    assert [path for item in inputs for path in item.sources.values()] == [archive]


@pytest.mark.parametrize(
    ('members', 'leaf'), [('known.o\n', False), ('known.o\nprebuilt.o\n', True)]
)
def test_archive_members(extractor, tmp_path, monkeypatch, members, leaf):
    from ninja_build_extractor import BuildArchive, BuildObject

    archive = BuildArchive()
    archive.path = tmp_path / 'lib.a'
    obj = BuildObject()
    obj.path = tmp_path / 'known.o'
    archive.objects['known.o'] = obj
    root = BuildArchive()
    root.archives['lib.a'] = archive
    monkeypatch.setattr(extractor.args, 'ar', 'ar', raising=False)

    def list_members(*command):
        assert command == ('ar', '-t', str(archive.path))
        return members

    monkeypatch.setattr(extractor, 'command_execute', list_members)
    extractor.InputBuild(None, tmp_path).validate_with_ar([root])
    assert archive.is_leaf is leaf


def test_nested_build_commands(extractor, tmp_path, monkeypatch):
    commands = (
        'cmd.exe /C "cd /d nested && gn.exe gen "gn output""\n'
        'cd nested && cmake --build cmake-out --target library\n'
    )
    monkeypatch.setattr(extractor.args, 'ninja', 'ninja', raising=False)
    monkeypatch.setattr(extractor, 'command_execute', lambda *args, **kwargs: commands)
    detector = extractor.ExternalToolDetector()
    detector.detect('app.elf', tmp_path)
    assert detector.gn_build_directories == {str(tmp_path / 'nested/gn output')}
    assert {Path(p): targets for p, targets in detector.cmake_build_directories.items()} == {
        tmp_path / 'nested/cmake-out': {'library'}
    }


def test_link_relationship_direction(extractor, tmp_path):
    from dependency_graph import Artifact

    map_file = tmp_path / 'link.map'
    map_file.write_text(
        'Archive member included to satisfy reference by file (symbol)\n\n'
        'libprovider.a(member.o)\n   caller.o (needed_function)\n'
        '\nLOAD unrelated.a\n'
    )
    assert extractor.read_link_references(map_file, tmp_path) == {
        (Artifact(tmp_path / 'caller.o'), Artifact(tmp_path / 'libprovider.a', 'member.o'))
    }


def write_hex_domain(build, name, *, with_archiver):
    zephyr = build / name / 'zephyr'
    zephyr.mkdir(parents=True)
    # This fallback only queries tool versions. It never inspects an ELF or archive.
    cache = f'CMAKE_MAKE_PROGRAM:FILEPATH={sys.executable}\n'
    if with_archiver:
        cache += f'CMAKE_AR:FILEPATH={sys.executable}\n'
    (zephyr.parent / 'CMakeCache.txt').write_text(cache)
    (zephyr / 'runners.yaml').write_text('config:\n  hex_file: image.hex\n')
    image = zephyr / 'image.hex'
    image.write_bytes(name.encode())
    return image


def test_hex_only_domains(case):
    build = case.path / 'build'
    domains = []
    for name in ('radio', 'app', 'empty'):
        domains.append({'name': name, 'build_dir': name})
        if name == 'empty':
            (build / name).mkdir()
        else:
            write_hex_domain(build, name, with_archiver=True)
    (build / 'domains.yaml').write_text(yaml.safe_dump({'default': 'app', 'domains': domains}))
    output = case.sbom(
        '-d', build, '--license-detectors', 'spdx-tag', '--output-spdx', case.reports
    )
    assert 'Skipping "empty"' in output
    assert {p.name for p in case.reports.iterdir()} == {'sbom_radio.spdx', 'sbom_app.spdx'}
    for name in ('radio', 'app'):
        (file,) = read_tag_value(case.reports / f'sbom_{name}.spdx').files
        assert file.checksums[0].value == sha1(build / name / 'zephyr/image.hex')
        assert (build / f'sbom_report_{name}.html').is_file()
    case.sbom('-d', build, 'custom.elf:custom.map', error='No sysbuild domains contain map')


@pytest.mark.xfail(
    strict=True,
    raises=pytest.RaisesExc(AssertionError, match=r'FATAL ERROR: Cannot parse "CMakeCache\.txt"\.'),
    reason='standalone HEX-only domains require CMAKE_AR even though they contain no archive',
)
def test_standalone_hex_without_archiver(case):
    # The real Matter factory data image has this CMake cache and runner layout.
    image = write_hex_domain(case.path, 'factory_data', with_archiver=False)
    report = case.reports / 'factory.spdx'
    case.sbom(
        '-d',
        case.path / 'factory_data',
        '--license-detectors',
        'spdx-tag',
        '--output-spdx',
        report,
    )
    (file,) = read_tag_value(report).files
    assert file.checksums[0].value == sha1(image)
