#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

import shutil
from pathlib import Path

import pytest
import yaml
from sbom_reports import json_inventory, read_tag_value, sha1, tag_inventory

BOARD = 'nrf54l15dk/nrf54l15/cpuapp'
APP_CPE = 'cpe:2.3:a:example:sbom_sample:1.0:*:*:*:*:*:*:*'
SAMPLES = [
    pytest.param('nrf', 'samples/mpsl/timeslot', BOARD, [], id='timeslot'),
    pytest.param(
        'nrf',
        'samples/bluetooth/peripheral_lbs',
        BOARD,
        ['-DSB_CONFIG_BOOTLOADER_MCUBOOT=y'],
        id='mcuboot',
    ),
    pytest.param('nrf', 'samples/tfm/tfm_hello_world', BOARD + '/ns', [], id='tfm'),
    pytest.param(
        'ncs-matter', 'samples/template', BOARD, [], id='matter', marks=pytest.mark.matter
    ),
]


def checked_source(view, project, prefix, suffix):
    package = project.url.removeprefix('https://github.com/').removesuffix('.git')
    candidates = [
        name
        for owner, name in view.files
        if owner == package and name.startswith(prefix) and name.endswith(suffix)
    ]
    assert candidates, f'No {prefix}*{suffix} input in {package}'
    name = min(candidates)
    assert view.files[package, name] == sha1(Path(project.abspath) / name)
    assert view.versions[package] == project.revision
    return package, name


def built_domains(build):
    domains = yaml.safe_load((build / 'domains.yaml').read_bytes())['domains']
    result = set()
    for domain in domains:
        zephyr = build / domain['build_dir'] / 'zephyr'
        if (zephyr / 'zephyr.map').is_file():
            result.add(domain['name'])
        elif (zephyr / 'runners.yaml').is_file():
            runner = yaml.safe_load((zephyr / 'runners.yaml').read_bytes())
            image = runner['config'].get('hex_file')
            if image and (zephyr / image).is_file():
                result.add(domain['name'])
    return result


@pytest.mark.sdk_build
@pytest.mark.parametrize(('repository', 'sample', 'board', 'cmake_args'), SAMPLES)
def test_sample(case, manifest, repository, sample, board, cmake_args):
    root = Path(__file__).resolve().parents[4]
    if repository == 'ncs-matter':
        assert manifest.repo_path == 'ncs-matter', (
            'Initialize the workspace from the matching ncs-matter release and run west update'
        )
        root = Path(manifest.repo_abspath)
    elif manifest.repo_path == 'ncs-matter':
        # Use the base SDK's modules and Kconfig for its samples in a shared workspace.
        config = case.path / 'west.config'
        shutil.copyfile(case.env.get('WEST_CONFIG_LOCAL', case.workspace / '.west/config'), config)
        case.env['WEST_CONFIG_LOCAL'] = str(config)
        case.run(
            'west', 'config', '--local', 'manifest.path', str(root.relative_to(case.workspace))
        )
    application = root / sample
    build = case.path / 'b'
    case.run(
        'west',
        'build',
        '--sysbuild',
        '-b',
        board,
        '-d',
        build,
        application,
        *(['--', *cmake_args] if cmake_args else []),
    )
    common = ('--license-detectors', 'spdx-tag,external-file,git-info', '--package-cpe', APP_CPE)
    case.sbom(
        '-d',
        build,
        *common,
        '--output-html',
        case.reports / '{domain}.html',
        '--output-spdx',
        case.reports / '{domain}.spdx',
    )
    targets = ['zephyr/zephyr.elf:zephyr/zephyr.map'] if application.name == 'timeslot' else []
    case.sbom(
        '-d', build, *targets, *common, '--spdx-version', '3.0', '--output-spdx', case.reports
    )
    check_sample_reports(build, case.reports, application, manifest)


def check_sample_reports(build, output, application, manifest):
    app = application.name
    reports = {p.stem: p for p in output.glob('*.spdx')}
    assert set(reports) == built_domains(build)
    assert set(reports) == {p.stem.removeprefix('sbom_') for p in output.glob('*.jsonld')}
    views = {}
    for domain, path in reports.items():
        doc = read_tag_value(path)
        view = tag_inventory(doc)
        assert view == json_inventory(output / f'sbom_{domain}.jsonld')
        assert view.applications == {domain}
        (application_package,) = [p for p in doc.packages if p.name == domain]
        assert application_package.built_date is not None
        assert [
            p.name
            for p in doc.packages
            if any(ref.locator == APP_CPE for ref in p.external_references)
        ] == [domain]
        assert (output / f'{domain}.html').stat().st_size > 0
        views[domain] = view
    view = views[app]
    assert view.files
    if app == 'timeslot':
        nrfxlib, zephyr = manifest.get_projects(['nrfxlib', 'zephyr'])
        owner, name = checked_source(view, nrfxlib, './mpsl/lib/', '/libmpsl.a')
        assert view.reaches(app, owner)
        checked_source(view, zephyr, './kernel/', '.c')
        main = './samples/mpsl/timeslot/src/main.c'
        assert any(
            path == main and digest == sha1(application / 'src/main.c')
            for (_, path), digest in view.files.items()
        )
        (archive,) = [f for f in read_tag_value(reports[app]).files if f.name == name]
        assert str(archive.license_concluded) == 'LicenseRef-Nordic-5-Clause'
        assert list(map(str, archive.license_info_in_file)) == ['NOASSERTION']
    elif app == 'peripheral_lbs':
        boot = views['mcuboot']
        boot_path = './boot/zephyr/main.c'
        main = './samples/bluetooth/peripheral_lbs/src/main.c'
        for own, other, name in [(view, boot, main), (boot, view, boot_path)]:
            assert any(path == name for _, path in own.files)
            assert all(path != name for _, path in other.files)
    elif app == 'tfm_hello_world':
        (tfm,) = manifest.get_projects(['trusted-firmware-m'])
        assert (build / app / 'tfm/build.ninja').is_file()
        owner, _ = checked_source(view, tfm, './secure_fw/', '.c')
        assert view.reaches(app, owner)
    else:
        (matter,) = manifest.get_projects(['matter'])
        assert any((p.parent / 'build.ninja').is_file() for p in build.rglob('args.gn'))
        # The messaging layer is compiled by GN. Cluster sources also occur in outer CMake.
        owner, _ = checked_source(view, matter, './src/messaging/', '.cpp')
        assert view.reaches(app, owner)
        image = build / 'matter_factory_data/zephyr/factory_data.hex'
        relative = './' + image.relative_to(manifest.topdir).as_posix()
        assert views['matter_factory_data'].files == {
            ('matter_factory_data', relative): sha1(image)
        }
