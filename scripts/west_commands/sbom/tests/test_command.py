#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

import json
import re
from pathlib import Path

import pytest
import yaml
from sbom_reports import SPDX_TAG, json_inventory, read_tag_value, sha1, tag_inventory
from spdx_tools.spdx.validation.document_validator import validate_full_spdx_document


def test_file_selection(case):
    files = case.path / 'files with spaces'
    nested = files / 'nested'
    nested.mkdir(parents=True)
    for name in ('keep.c', 'listed.c', 'remove.c', 'nested/no.c', 'nested/input.h'):
        (files / name).write_text(f'// {SPDX_TAG}: MIT OR Apache-2.0\n')
    listing = nested / 'inputs.txt'
    listing.write_text('# relative to this list\n\n../listed.c\n')
    extra = case.path / 'extra'
    (extra / 'sub').mkdir(parents=True)
    (extra / 'sub' / 'binary').write_bytes(b'\0input')
    report = case.reports / 'files.spdx'
    case.sbom(
        '--input-files',
        'files with spaces/**/*.c',
        '!files with spaces/**/no.c',
        '!files with spaces/remove.c',
        '!files with spaces/listed.c',
        '--input-files',
        files / 'keep.c',
        nested / 'input.h',
        '--input-dir',
        extra,
        '--input-list-file',
        listing,
        '--license-detectors',
        'spdx-tag',
        '--output-spdx',
        report,
    )
    doc = read_tag_value(report)
    expected = [files / 'keep.c', files / 'listed.c', nested / 'input.h', extra / 'sub' / 'binary']
    assert {f.name for f in doc.files} == {
        './' + p.relative_to(case.workspace).as_posix() for p in expected
    }
    assert len(doc.files) == len(expected)
    for f in doc.files:
        path = case.workspace / f.name
        assert f.checksums[0].value == sha1(path)
        expected_license = 'NOASSERTION' if path.name == 'binary' else 'MIT OR Apache-2.0'
        assert str(f.license_concluded) == expected_license


@pytest.mark.parametrize(
    ('option', 'value', 'diagnostic'),
    [
        ('--input-files', 'absent.c', 'Invalid input'),
        ('--input-files', '*.absent', 'No input files'),
        ('--input-dir', 'missing', 'Invalid input'),
        ('--input-dir', 'empty', 'No input files'),
        ('--input-list-file', 'missing.txt', 'Cannot read from file'),
        ('--license-detectors', 'unregistered', 'Detector not found'),
    ],
)
def test_invalid_input(case, option, value, diagnostic):
    (case.path / 'empty').mkdir()
    case.sbom(option, value, error=diagnostic)


def test_detector_order_and_external_evidence(case):
    source = case.path / 'source.c'
    source.write_text(f'// {SPDX_TAG}: MIT\n')
    binary = case.path / 'binary.bin'
    binary.write_bytes(b'\x00\xff')
    (case.path / 'LICENSE.rules').write_text(f'{SPDX_TAG}: Apache-2.0\nNCS-SBOM-Apply-To-File: *\n')
    for optional, expected in [('external-file', 'MIT'), ('', 'Apache-2.0 AND MIT')]:
        report = case.reports / ('optional.spdx' if optional else 'combined.spdx')
        case.sbom(
            '--input-files',
            source,
            binary,
            '--license-detectors',
            'spdx-tag,external-file',
            '--optional-license-detectors',
            optional,
            '--output-spdx',
            report,
        )
        files = {Path(f.name).name: f for f in read_tag_value(report).files}
        assert str(files['source.c'].license_concluded) == expected
        assert list(map(str, files['source.c'].license_info_in_file)) == ['MIT']
        assert str(files['binary.bin'].license_concluded) == 'Apache-2.0'
        assert list(map(str, files['binary.bin'].license_info_in_file)) == ['NOASSERTION']


def test_full_text(case, manifest):
    (mcuboot,) = manifest.get_projects(['mcuboot'], only_cloned=True)
    # This header has a full Apache notice without an SPDX tag.
    source = Path(mcuboot.abspath) / 'boot/zephyr/main.c'
    report = case.reports / 'full.spdx'
    case.sbom('--input-files', source, '--license-detectors', 'full-text', '--output-spdx', report)
    (file,) = read_tag_value(report).files
    assert 'Apache-2.0' in list(map(str, file.license_info_in_file))


@pytest.fixture
def modified_git_file(case, request):
    repo = case.path / 'local-project'
    repo.mkdir()
    source = repo / 'tracked.c'
    source.write_text(f'// {SPDX_TAG}: BSD-2-Clause\n')
    case.run('git', 'init', '-q', cwd=repo)
    case.run('git', 'add', 'tracked.c', cwd=repo)
    case.run(
        'git',
        '-c',
        'user.name=SBOM Test',
        '-c',
        'user.email=test@example.com',
        '-c',
        'commit.gpgsign=false',
        'commit',
        '-qm',
        'fixture',
        cwd=repo,
    )
    revision = case.run('git', 'rev-parse', 'HEAD', cwd=repo).strip()
    url = 'https://github.com/example/local-project'
    case.run('git', 'remote', 'add', 'origin', url, cwd=repo)
    source.write_text(f'// {SPDX_TAG}: MIT\n')
    if request.param == 'staged':
        case.run('git', 'add', 'tracked.c', cwd=repo)
    report = case.reports / 'local.spdx'
    case.sbom(
        '--input-files', source, '--license-detectors', 'spdx-tag,git-info', '--output-spdx', report
    )
    doc = read_tag_value(report)
    (package,) = doc.packages
    assert package.version == revision
    assert package.download_location == f'git+{url}@{revision}'
    (file,) = doc.files
    assert file.name == './tracked.c'
    return file


@pytest.mark.parametrize('modified_git_file', ['staged'], indirect=True)
def test_git_origin_and_staged_change(modified_git_file):
    assert 'modified locally' in (modified_git_file.comment or '')


@pytest.mark.xfail(
    strict=True,
    raises=pytest.RaisesExc(AssertionError, match='git-info omitted the modification comment'),
    reason='git-info strips the leading column of unstaged porcelain status',
)
@pytest.mark.parametrize('modified_git_file', ['unstaged'], indirect=True)
def test_unstaged_change(modified_git_file):
    assert modified_git_file.comment is not None, 'git-info omitted the modification comment'
    assert 'modified locally' in modified_git_file.comment


def test_scancode_and_cache(case):
    source = case.path / 'example.c'
    source.write_text(f'/* Copyright (c) 2024 Example Corporation\n * {SPDX_TAG}: MIT\n */\n')
    cache = case.reports / 'cache.json'
    html = case.reports / 'scancode.html'
    case.sbom(
        '--input-files',
        source,
        '--license-detectors',
        'scancode-toolkit',
        '--output-cache-database',
        cache,
        '--output-html',
        html,
    )
    rendered = html.read_text(encoding='utf-8')
    assert 'example.c' in rendered and 'MIT' in rendered
    db = json.loads(cache.read_bytes())
    assert db['schema_version'] == 2
    key = str(source.relative_to(case.workspace))
    entry = db['files'][key]
    assert entry['sha1'] == sha1(source)
    assert entry['license'] == entry['license_in_file'] == ['MIT']
    assert any('Example Corporation' in notice for notice in entry['copyright'])

    report = case.reports / 'cached.spdx'
    args = ('--input-files', source, '--input-cache-database', cache, '--output-spdx', report)
    case.sbom(*args, '--license-detectors', 'cache-database')
    (file,) = read_tag_value(report).files
    assert str(file.license_concluded) == 'MIT'
    assert list(map(str, file.license_info_in_file)) == ['MIT']
    assert 'Example Corporation' in file.copyright_text

    # An external conclusion must merge with independently detected in-file evidence.
    entry['license'] = ['BSD-3-CLAUSE']
    entry['license_in_file'] = []
    cache.write_text(json.dumps(db))
    case.sbom(*args, '--license-detectors', 'spdx-tag,cache-database')
    (file,) = read_tag_value(report).files
    assert str(file.license_concluded) == 'BSD-3-Clause AND MIT'
    assert list(map(str, file.license_info_in_file)) == ['MIT']
    assert 'Example Corporation' in file.copyright_text

    db.pop('schema_version')
    db['files'][key] = {'sha1': entry['sha1'], 'license': ['MIT']}
    cache.write_text(json.dumps(db))
    case.sbom(*args, '--license-detectors', 'cache-database')
    (file,) = read_tag_value(report).files
    assert str(file.license_concluded) == 'MIT'
    assert list(map(str, file.license_info_in_file)) == ['NOASSERTION']
    source.write_text('different bytes')
    case.sbom(*args, '--license-detectors', 'cache-database')
    (file,) = read_tag_value(report).files
    assert str(file.license_concluded) == 'NOASSERTION'
    db['schema_version'] = 99
    cache.write_text(json.dumps(db))
    case.sbom(*args, '--license-detectors', 'cache-database', error='Unsupported cache database')


def test_package_metadata_and_formats(case, manifest):
    (module,) = manifest.get_projects(['mbedtls'], only_cloned=True)
    source = Path(module.abspath) / 'include/mbedtls/version.h'
    tag = case.reports / 'module.spdx'
    jsonld = case.reports / 'module.jsonld'
    args = ('--input-files', source, '--license-detectors', 'spdx-tag,git-info')
    case.sbom(*args, '--output-spdx', tag)
    document = read_tag_value(tag)
    assert not validate_full_spdx_document(document)
    (package,) = document.packages
    assert package.version == module.revision
    assert package.supplier.name == 'nrfconnect'
    assert package.download_location == f'git+{module.url}@{module.revision}'
    metadata = yaml.safe_load((Path(module.abspath) / 'zephyr/module.yml').read_bytes())
    upstream = set(metadata['security']['external-references'])
    assert upstream
    refs = {r.locator for r in package.external_references}
    assert refs == upstream | {f'pkg:github/nrfconnect/sdk-mbedtls@{module.revision}'}

    case.sbom(*args, '--spdx-version', '3.0', '--output-spdx', jsonld)
    assert any(n.get('specVersion') == '3.0.1' for n in json.loads(jsonld.read_bytes())['@graph'])
    case.run('spdx3-validate', '--spdx-version', 'auto', '--json', jsonld)
    assert tag_inventory(document) == json_inventory(jsonld)
    case.sbom(
        *args,
        '--package-download-format',
        'github-archive',
        '--package-supplier',
        'Test Supplier',
        '--output-spdx',
        tag,
    )
    (package,) = read_tag_value(tag).packages
    assert package.supplier.name == 'Test Supplier'
    archive_ref = module.revision
    if not re.fullmatch(r'[0-9a-fA-F]{40}', archive_ref):
        archive_ref = f'refs/tags/{module.revision}'
    assert package.download_location == f'{module.url}/archive/{archive_ref}.zip'
