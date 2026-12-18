#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

import io
import subprocess

import pytest
import resolve_releases


def test_stable_tags(tmp_path):
    git = ['git', '-C', str(tmp_path), '-c', 'user.name=test', '-c', 'user.email=test@example.com']
    subprocess.run([*git, 'init', '--quiet'], check=True)
    subprocess.run([*git, 'commit', '--no-gpg-sign', '--allow-empty', '-m', 'release'], check=True)
    commit = subprocess.check_output([*git, 'rev-parse', 'HEAD'], text=True).strip()
    subprocess.run([*git, 'tag', '--no-sign', '-a', 'v3.4.0', '-m', 'stable'], check=True)
    for tag in ['v3.4.1', 'v3.5.0-rc1', 'v3.5.0-preview1', 'v3.4', 'latest']:
        subprocess.run([*git, 'tag', '--no-sign', tag], check=True)

    assert resolve_releases.stable_tags(str(tmp_path)) == {'v3.4.0': commit, 'v3.4.1': commit}


@pytest.mark.parametrize(
    ('nrf_project', 'expected_revision'),
    [
        ('- {name: nrf, revision: v3.4.0, import: true}', 'v3.4.0'),
        ('- {name: nrf, import: true}', 'v3.5.0'),
        ('', ''),
    ],
    ids=['project-revision', 'manifest-default', 'missing-nrf'],
)
def test_manifest_uses_nrf_project(monkeypatch, nrf_project, expected_revision):
    manifest = f'''
manifest:
  remotes:
    - name: ncs
      url-base: https://github.com/nrfconnect
  defaults:
    remote: ncs
    revision: v3.5.0
  projects:
    - name: matter
      repo-path: sdk-connectedhomeip
      revision: ncs-matter-v1.0.1
    {nrf_project}
'''.encode()
    commit = 'a' * 40

    def fetch(request, timeout):
        assert request.full_url == (
            f'https://raw.githubusercontent.com/nrfconnect/ncs-matter/{commit}/west.yml'
        )
        assert not request.has_header('Authorization')
        return io.BytesIO(manifest)

    monkeypatch.setattr(resolve_releases, 'urlopen', fetch)
    assert resolve_releases.ncs_revision(commit) == expected_revision


def test_authenticated_manifest(monkeypatch):
    commit = 'b' * 40

    def fetch(request, timeout):
        assert request.full_url == (
            f'https://api.github.com/repos/nrfconnect/ncs-matter/contents/west.yml?ref={commit}'
        )
        assert request.get_header('Accept') == 'application/vnd.github.raw+json'
        assert request.get_header('Authorization') == 'Bearer test-token'
        return io.BytesIO(b'manifest: {projects: []}')

    monkeypatch.setattr(resolve_releases, 'urlopen', fetch)
    assert resolve_releases.ncs_revision(commit, 'test-token') == ''


def test_newest_pair_orders_sdk_then_add_on():
    sdk_commit = 'a' * 40
    sdk = {'v3.9.0': 'b' * 40, 'v3.10.0': sdk_commit, 'v3.11.0': 'c' * 40}
    pins = {
        'v2.0.0': 'v3.9.0',
        'v1.9.0': 'refs/tags/v3.10.0',
        'v1.10.0': sdk_commit,
        'v2.1.0': 'v3.11.0-rc1',
    }
    assert resolve_releases.newest_pair(sdk, pins) == ('v3.10.0', 'v1.10.0')
    pins['v1.10.1'] = 'refs/tags/v3.11.0'
    assert resolve_releases.newest_pair(sdk, pins) == ('v3.11.0', 'v1.10.1')


def test_no_stable_pair():
    with pytest.raises(ValueError, match='No stable Matter'):
        resolve_releases.newest_pair({'v3.4.0': 'a' * 40}, {'v1.0.0': 'main'})
