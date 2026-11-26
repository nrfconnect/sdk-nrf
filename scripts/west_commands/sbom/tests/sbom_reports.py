#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

import hashlib
import json
from dataclasses import dataclass
from functools import cache
from pathlib import Path
from unittest.mock import patch

from license_expression import get_spdx_licensing
from spdx_tools.spdx.parser.parse_anything import parse_file

# Build fixture tags at runtime so they don't declare licenses on the test files.
SPDX_TAG = 'SPDX-License-Identifier'


def sha1(path):
    return hashlib.sha1(path.read_bytes(), usedforsecurity=False).hexdigest()


def read_tag_value(path):
    # spdx-tools 0.8 reloads the license catalogue for every LicenseInfoInFile.
    # Reuse that catalogue for one document. The parser still parses every expression.
    with patch(
        'spdx_tools.spdx.parser.tagvalue.parser.get_spdx_licensing', cache(get_spdx_licensing)
    ):
        return parse_file(str(path))


@dataclass
class Inventory:
    versions: dict
    files: dict
    dependencies: set
    applications: set

    def reaches(self, source, destination):
        pending = [source]
        visited = set()
        while pending:
            node = pending.pop()
            if node == destination:
                return True
            if node not in visited:
                visited.add(node)
                pending.extend(b for a, b in self.dependencies if a == node)
        return False


def inventory(packages, files, contains, dependencies):
    # File names are relative to their package: many repositories have a ./LICENSE.
    owned = {}
    seen = set()
    # Tag-value parsers infer CONTAINS from file sections as well as explicit relationships.
    for owner, member in set(contains):
        name, checksum = files[member]
        key = packages[owner][0], name
        assert key not in owned, f'Duplicate file in package: {key}'
        owned[key] = checksum
        seen.add(member)
    assert seen == set(files), 'Every reported file must have an owning package'
    versions = {name: version for name, version, _ in packages.values()}
    assert len(versions) == len(packages), 'Package names must identify the owners in this report'
    return Inventory(
        versions,
        owned,
        {(packages[a][0], packages[b][0]) for a, b in dependencies},
        {name for name, _, application in packages.values() if application},
    )


def tag_inventory(document):
    packages = {
        p.spdx_id: (
            p.name,
            p.version,
            getattr(p.primary_package_purpose, 'name', '') == 'APPLICATION',
        )
        for p in document.packages
    }
    files = {
        f.spdx_id: (f.name, next(c.value for c in f.checksums if c.algorithm.name == 'SHA1'))
        for f in document.files
    }

    def edges(kind):
        return [
            (r.spdx_element_id, r.related_spdx_element_id)
            for r in document.relationships
            if r.relationship_type.name == kind
        ]

    return inventory(packages, files, edges('CONTAINS'), edges('DEPENDS_ON'))


def json_inventory(path: Path):
    graph = json.loads(path.read_bytes())['@graph']
    packages = {
        p['spdxId']: (
            p['name'],
            p.get('software_packageVersion'),
            p.get('software_primaryPurpose') == 'application',
        )
        for p in graph
        if p['type'] == 'software_Package'
    }
    files = {
        f['spdxId']: (
            f['name'],
            next(c['hashValue'] for c in f['verifiedUsing'] if c['algorithm'] == 'sha1'),
        )
        for f in graph
        if f['type'] == 'software_File'
    }

    def edges(kind):
        return [
            (r['from'], target)
            for r in graph
            if r['type'] == 'Relationship' and r['relationshipType'] == kind
            for target in r['to']
        ]

    return inventory(packages, files, edges('contains'), edges('dependsOn'))
