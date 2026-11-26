#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

"""Print the newest stable NCS and Matter releases that share an SDK revision."""

import argparse
import os
import re
import subprocess
from urllib.request import Request, urlopen

from west.manifest import ImportFlag, Manifest


def stable_tags(repository):
    """Map each vX.Y.Z tag to its commit, including annotated tags."""
    output = subprocess.check_output(
        ['git', 'ls-remote', '--tags', repository, 'refs/tags/v*'], text=True
    )
    refs = {}
    for line in output.splitlines():
        object_id, ref = line.split()
        refs[ref.removeprefix('refs/tags/')] = object_id
    return {
        tag: refs.get(tag + '^{}', object_id)
        for tag, object_id in refs.items()
        if re.fullmatch(r'v[0-9]+\.[0-9]+\.[0-9]+', tag)
    }


def ncs_revision(matter_commit, token=None):
    if token:
        request = Request(
            f'https://api.github.com/repos/nrfconnect/ncs-matter/contents/west.yml?ref={matter_commit}',
            headers={'Accept': 'application/vnd.github.raw+json'},
        )
        request.add_unredirected_header('Authorization', f'Bearer {token}')
    else:
        request = Request(
            f'https://raw.githubusercontent.com/nrfconnect/ncs-matter/{matter_commit}/west.yml'
        )
    with urlopen(request, timeout=30) as response:
        # The add-on itself pins nrf.
        manifest = Manifest.from_data(
            response.read().decode('utf-8'), import_flags=ImportFlag.IGNORE
        )
    return next((project.revision for project in manifest.projects if project.name == 'nrf'), '')


def version(tag):
    return tuple(int(part) for part in tag[1:].split('.'))


def newest_pair(ncs_tags, matter_pins):
    ncs_by_revision = {}
    for tag in sorted(ncs_tags, key=version):
        ncs_by_revision[tag] = tag
        ncs_by_revision[ncs_tags[tag]] = tag

    pairs = []
    for matter_tag, revision in matter_pins.items():
        ncs_tag = ncs_by_revision.get(revision.removeprefix('refs/tags/'))
        if ncs_tag:
            pairs.append((ncs_tag, matter_tag))
    if not pairs:
        raise ValueError('No stable Matter add-on manifest pins a stable NCS release.')
    return max(pairs, key=lambda pair: (version(pair[0]), version(pair[1])))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__, allow_abbrev=False)
    parser.add_argument(
        '--github-token', default=os.getenv('GITHUB_TOKEN'), help='Defaults to GITHUB_TOKEN.'
    )
    args = parser.parse_args()
    ncs_tags = stable_tags('https://github.com/nrfconnect/sdk-nrf.git')
    matter_tags = stable_tags('https://github.com/nrfconnect/ncs-matter.git')
    pins = {tag: ncs_revision(commit, args.github_token) for tag, commit in matter_tags.items()}
    ncs, matter = newest_pair(ncs_tags, pins)
    print(f'NCS_RELEASE={ncs}')
    print(f'MATTER_RELEASE={matter}')
