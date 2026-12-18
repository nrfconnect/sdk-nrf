#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

import os
import shutil
import subprocess
import tempfile
from pathlib import Path

import pytest
from west.manifest import Manifest
from west.util import west_topdir

NRF = Path(__file__).resolve().parents[4]


def pytest_addoption(parser):
    parser.addoption(
        '--sbom-work-dir',
        type=Path,
        help='Parent for retained test runs, inside the active west workspace.',
    )


def pytest_configure(config):
    config.addinivalue_line('markers', 'sdk_build: compile and analyze an SDK sample')
    config.addinivalue_line('markers', 'matter: requires the official ncs-matter west manifest')


@pytest.fixture(scope='session')
def workspace():
    return Path(west_topdir(start=NRF)).resolve()


@pytest.fixture(scope='session')
def manifest(workspace):
    return Manifest.from_topdir(str(workspace))


@pytest.fixture(scope='session')
def work_root(workspace, pytestconfig):
    # os.path.relpath in ncs-sbom requires inputs and workspace on the same Windows drive.
    parent = pytestconfig.getoption('--sbom-work-dir')
    if parent is None:
        with tempfile.TemporaryDirectory(prefix='sbt-', dir=workspace) as folder:
            yield Path(folder)
    else:
        parent = parent.resolve()
        if not parent.is_relative_to(workspace):
            pytest.fail('--sbom-work-dir must be inside the active west workspace')
        parent.mkdir(parents=True, exist_ok=True)
        yield Path(tempfile.mkdtemp(prefix='sbt-', dir=parent))


class Case:
    def __init__(self, directory, workspace, zephyr):
        self.path = directory
        self.workspace = workspace
        self.reports = directory / 'reports'
        self.logs = directory / 'logs'
        self.reports.mkdir()
        self.logs.mkdir()
        self.env = {**os.environ, 'ZEPHYR_BASE': str(zephyr), 'PYTHONUTF8': '1'}
        self.env.pop('COSIGN_PASSWORD', None)
        self.commands = 0

    def run(self, *args, error=None, env=None, cwd=None):
        command = [os.fspath(arg) for arg in args]
        executable = shutil.which(command[0], path=self.env.get('PATH'))
        assert executable, f'{command[0]} is missing from PATH'
        command[0] = executable
        self.commands += 1
        logfile = self.logs / f'{self.commands:02d}-{Path(executable).stem}.log'
        with logfile.open('wb') as log:
            log.write((repr(command) + '\n').encode())
            log.flush()
            result = subprocess.run(
                command,
                cwd=cwd or self.path,
                env=self.env | (env or {}),
                stdin=subprocess.DEVNULL,
                stdout=log,
                stderr=subprocess.STDOUT,
            )
        output = logfile.read_text(encoding='utf-8', errors='replace')
        if error is None:
            assert result.returncode == 0, f'{logfile}\n{output[-8000:]}'
        else:
            assert result.returncode != 0, f'Command unexpectedly succeeded: {logfile}'
            # Match the diagnostic, excluding the logged command line.
            assert error in output.partition('\n')[2], output[-8000:]
        return output.partition('\n')[2]

    def sbom(self, *args, **kwargs):
        return self.run('west', 'ncs-sbom', '-n', '4', *args, **kwargs)


@pytest.fixture
def case(work_root, workspace, manifest):
    (zephyr,) = manifest.get_projects(['zephyr'], only_cloned=True)
    return Case(Path(tempfile.mkdtemp(dir=work_root)), workspace, zephyr.abspath)
