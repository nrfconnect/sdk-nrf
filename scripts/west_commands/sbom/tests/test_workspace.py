#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

import os
import subprocess
from pathlib import Path

from sbom_reports import read_tag_value, sha1, tag_inventory


def tracked_file(project):
    root = Path(project.abspath)
    # Prefer a small top-level file. Git modes exclude symlinks and submodule entries.
    entries = subprocess.check_output(['git', 'ls-files', '--stage', '-z'], cwd=root)
    candidates = []
    for entry in entries.split(b'\0'):
        if entry.startswith((b'100644 ', b'100755 ')):
            candidates.append(os.fsdecode(entry.split(b'\t', 1)[1]))
    for name in sorted(candidates, key=lambda s: (s.count('/'), len(s), s)):
        path = root / name
        if path.is_file():
            return path
    raise AssertionError(f'No tracked regular file found in {project.name}')


def test_active_workspace_projects(case, manifest):
    projects = [p for p in manifest.projects if manifest.is_active(p) and p.is_cloned()]
    assert {'nrfxlib', 'zephyr'} <= {p.name for p in projects}
    selected = [(p, tracked_file(p)) for p in projects]
    listing = case.path / 'workspace-inputs.txt'
    listing.write_text(''.join(f'{path}\n' for _, path in selected), encoding='utf-8')
    output = case.reports / 'workspace.spdx'
    case.sbom(
        '--input-list-file', listing, '--license-detectors', 'git-info', '--output-spdx', output
    )
    document = read_tag_value(output)
    view = tag_inventory(document)
    assert len(view.files) == len(selected)
    by_location = {str(p.download_location): p.name for p in document.packages}
    for project, path in selected:
        relative = './' + path.relative_to(project.abspath).as_posix()
        if project.url:
            location = f'git+{project.url}@{project.revision}'
            assert location in by_location, f'{project.name}: {location}'
            owner = by_location[location]
        else:
            # The manifest repository can report its release version instead of HEAD.
            remotes = subprocess.check_output(
                ['git', 'remote'], cwd=project.abspath, text=True
            ).splitlines()
            if remotes:
                remote = 'origin' if 'origin' in remotes else remotes[0]
                url = subprocess.check_output(
                    ['git', 'remote', 'get-url', remote], cwd=project.abspath, text=True
                ).strip()
                (owner,) = [
                    name
                    for location, name in by_location.items()
                    if location.startswith(f'git+{url}@')
                ]
            else:
                owner = project.name
        assert view.files[owner, relative] == sha1(path), (project.name, relative)
