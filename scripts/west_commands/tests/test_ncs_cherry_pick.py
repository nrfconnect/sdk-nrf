# Copyright (c) 2026 Nordic Semiconductor ASA
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

import importlib.util
import subprocess
import unittest
from argparse import Namespace
from pathlib import Path
from unittest import mock

from west.commands import CommandError


def _load_ncs_cherry_pick():
    path = Path(__file__).parents[1] / 'ncs_cherry_pick.py'
    spec = importlib.util.spec_from_file_location('ncs_cherry_pick', path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


ncs_cherry_pick = _load_ncs_cherry_pick()


def find_west_workspace() -> str | None:
    root = Path(__file__).parents[4]
    config = root / '.west' / 'config'
    if config.exists():
        return str(root)
    else:
        return None


# Each test: [[argv], [cherry pick summary lines], [manual pick lines]]
fake_repo_tests = [
    [
        # Cherry pick only 0002 which conflicts with a single downstream commit, but does
        # not depend on any missing upstream commit since 0000 is already cherry picked.
        [
            'west',
            'ncs-cherry-pick',
            '--fake-repo',
            '-p',
            'testbranch',
            '--commit',
            '0002000000000000000000000000000000000000',
        ],
        [
            'revert 0101000000000000 # modify a more downstream',
            'pick 0002000000000000 # modify a',
        ],
        [
            'pick 01010000000000000000 # [nrf noup] modify a more downstream',
        ],
    ],
    [
        # Commits 0200 and 0201 from PR1 depend on 0002 and 0004. 0001 touches the same
        # files as 0004 so it will be cherry picked even though it actually is not needed.
        [
            'west',
            'ncs-cherry-pick',
            '--fake-repo',
            '-p',
            'testbranch',
            '--pr-number',
            '1',
        ],
        [
            'revert 0101000000000000 # modify a more downstream',
            'pick 0001000000000000 # modify b',
            'pick 0002000000000000 # modify a',
            'pick 0004000000000000 # modify a more and add to b',
            'pick 0200000000000000 # modify a and b more',
            'pick 0201000000000000 # modify a and b more more',
        ],
        [
            'pick 01010000000000000000 # [nrf noup] modify a more downstream',
        ],
    ],
    [
        # 0300 from PR2 depends on 0003, so it will be included along with the commits
        # from above test.
        [
            'west',
            'ncs-cherry-pick',
            '--fake-repo',
            '-p',
            'testbranch',
            '--pr-number',
            '1',
            '--pr-number',
            '2',
        ],
        [
            'revert 0101000000000000 # modify a more downstream',
            'pick 0001000000000000 # modify b',
            'pick 0002000000000000 # modify a',
            'pick 0003000000000000 # create c',
            'pick 0004000000000000 # modify a more and add to b',
            'pick 0300000000000000 # modify c',
            'pick 0200000000000000 # modify a and b more',
            'pick 0201000000000000 # modify a and b more more',
        ],
        [
            'pick 01010000000000000000 # [nrf noup] modify a more downstream',
        ],
    ],
    [
        # 0300 from PR2 depends only on 0003, and 0003 does not conflict with 0101 so
        # it will not be reverted.
        [
            'west',
            'ncs-cherry-pick',
            '--fake-repo',
            '-p',
            'testbranch',
            '--pr-number',
            '2',
        ],
        [
            'pick 0003000000000000 # create c',
            'pick 0300000000000000 # modify c',
        ],
        [],
    ],
    [
        # Two commit args in reverse order.
        [
            'west',
            'ncs-cherry-pick',
            '--fake-repo',
            '-p',
            'testbranch',
            '--commit',
            '0003000000000000000000000000000000000000',
            '--commit',
            '0002000000000000000000000000000000000000',
        ],
        [
            'revert 0101000000000000 # modify a more downstream',
            'pick 0002000000000000 # modify a',
            'pick 0003000000000000 # create c',
        ],
        [
            'pick 01010000000000000000 # [nrf noup] modify a more downstream',
        ],
    ],
    [
        # Rebase branch. Expect 0404 to be cherry picked back at the end, and have
        # 0403 to be promoted to fromtree, by cherry picking 0003.
        [
            'west',
            'ncs-cherry-pick',
            '--fake-repo',
            'testbranch',
        ],
        [
            'revert 0101000000000000 # modify a more downstream',
            'pick 0002000000000000 # modify a',
            'pick 0003000000000000 # create c',
            'pick 0300000000000000 # modify c',
            'pick 0404000000000000 # modify a more downstream',
        ],
        [
            'pick 01010000000000000000 # [nrf noup] modify a more downstream',
        ],
    ],
    [
        # Cherry pick PR which conflicts with file only touched only by downstream
        [
            'west',
            'ncs-cherry-pick',
            '--fake-repo',
            '-p',
            'testbranch',
            '--pr-number',
            '3',
        ],
        [
            'revert 0104000000000000 # file e touched only by downstream',
            'pick 0600000000000000 # conflict with file e',
        ],
        [
            'pick 01040000000000000000 # [nrf noup] file e touched only by downstream',
        ],
    ],
    [
        # Space-separated abbreviated --commits arguments without an explicit branch.
        [
            'west',
            'ncs-cherry-pick',
            '--fake-repo',
            '-p',
            '--commits',
            '00030000',
            '00020000',
        ],
        [
            'revert 0101000000000000 # modify a more downstream',
            'pick 0002000000000000 # modify a',
            'pick 0003000000000000 # create c',
        ],
        [
            'pick 01010000000000000000 # [nrf noup] modify a more downstream',
        ],
    ],
    [
        # Space-separated --pr-numbers arguments with -b/--branch.
        [
            'west',
            'ncs-cherry-pick',
            '--fake-repo',
            '-p',
            '--pr-numbers',
            '1',
            '2',
            '-b',
            'testbranch',
        ],
        [
            'revert 0101000000000000 # modify a more downstream',
            'pick 0001000000000000 # modify b',
            'pick 0002000000000000 # modify a',
            'pick 0003000000000000 # create c',
            'pick 0004000000000000 # modify a more and add to b',
            'pick 0300000000000000 # modify c',
            'pick 0200000000000000 # modify a and b more',
            'pick 0201000000000000 # modify a and b more more',
        ],
        [
            'pick 01010000000000000000 # [nrf noup] modify a more downstream',
        ],
    ],
    [
        # Abbreviated and comma-separated --commit arguments.
        [
            'west',
            'ncs-cherry-pick',
            '--fake-repo',
            '-p',
            'testbranch',
            '--commit',
            '00030000,00020000',
        ],
        [
            'revert 0101000000000000 # modify a more downstream',
            'pick 0002000000000000 # modify a',
            'pick 0003000000000000 # create c',
        ],
        [
            'pick 01010000000000000000 # [nrf noup] modify a more downstream',
        ],
    ],
]


class TestNcsCherryPick(unittest.TestCase):
    @unittest.skipUnless(find_west_workspace() is not None, 'Not in west workspace')
    def test_fake_repo(self):
        cwd = find_west_workspace()

        for test in fake_repo_tests:
            cmd = test[0]
            result = subprocess.run(cmd, capture_output=True, cwd=cwd)
            self.assertEqual(result.returncode, 0)
            lines = result.stdout.decode().splitlines()
            applied = self._get_applied_(lines)
            dropped = self._get_dropped_(lines)
            self.assertListEqual(applied, test[1])
            self.assertListEqual(dropped, test[2])

    def _get_applied_(self, lines) -> list[str]:
        keep = False
        applied = []

        for line in lines:
            if keep:
                if line == '':
                    return applied

                applied.append(line)
                continue

            if line == 'Cherry pick summary':
                keep = True

        return applied

    def _get_dropped_(self, lines) -> list[str]:
        keep = False
        dropped = []

        for line in lines:
            if keep:
                dropped.append(line)
                continue

            if line == 'The following commits must be cherry picked manually':
                keep = True

        return dropped

    def test_blamed_conflict_skips_unrelated_file_commits(self):
        cmd = ncs_cherry_pick.NcsCherryPick()
        repo = ncs_cherry_pick.FakeRepo()
        # Blame only 0004 on file b, skipping the older unrelated commit 0001 on file b.
        repo.get_blamed_upstream_shas = lambda commit, paths: [
            '0004000000000000000000000000000000000000'
        ]
        cmd.repo = repo
        cmd.upstream_log = repo.get_upstream_log()
        cmd.downstream_log = repo.get_downstream_log()
        cmd.upstream_file_index = cmd._build_file_index_(cmd.upstream_log)
        cmd.downstream_file_index = cmd._build_file_index_(cmd.downstream_log)
        cmd.fromtree_log = []
        cmd.revert_log = []

        pr_commit = repo.get_upstream_pr_log(1)[1]
        cmd._resolve_cherry_pick_conflict_(pr_commit, ['b'])

        self.assertEqual(
            [c['sha'] for c in cmd.fromtree_log],
            ['0004000000000000000000000000000000000000'],
        )

    def test_revert_conflict_handles_untagged_commit_and_deduplicates_fromtree(self):
        cmd = ncs_cherry_pick.NcsCherryPick()
        repo = ncs_cherry_pick.FakeRepo()
        cmd.repo = repo
        cmd.upstream_log = repo.get_upstream_log()
        untagged_revert = {
            'sha': '0199000000000000000000000000000000000000',
            'subject': 'Revert "[nrf fromtree] modify a"',
            'files': [{'file': 'a', 'lines': 15}],
            'order': 10,
            'date': 99999,
        }
        downstream_fromtree = {
            'sha': '0198000000000000000000000000000000000000',
            'subject': 'modify a',
            'sauce': 'nrf fromtree',
            'from': '0002000000000000000000000000000000000000',
            'files': [{'file': 'a', 'lines': 10}],
            'order': 11,
            'date': 99990,
        }
        cmd.downstream_log = [untagged_revert, downstream_fromtree]
        cmd.downstream_file_index = cmd._build_file_index_(cmd.downstream_log)
        upstream_commit = repo.get_log_from_upstream_shas(
            ['0002000000000000000000000000000000000000']
        )[0]
        cmd.fromtree_log = [upstream_commit]
        cmd.revert_log = []

        # Resolving against an upstream commit must ignore cross-log order and not raise KeyError.
        cmd._resolve_revert_conflict_(upstream_commit, ['a'], is_revert=False)
        self.assertEqual([c['sha'] for c in cmd.revert_log], [untagged_revert['sha']])

        # Reverting the downstream fromtree must not duplicate 0002 in fromtree_log.
        cmd._resolve_revert_conflict_(upstream_commit, ['a'], is_revert=False)
        self.assertEqual([c['sha'] for c in cmd.fromtree_log], [upstream_commit['sha']])

        # Resolving a downstream revert conflict only considers commits closer to HEAD.
        cmd.revert_log = []
        cmd._resolve_revert_conflict_(downstream_fromtree, ['a'], is_revert=True)
        self.assertEqual([c['sha'] for c in cmd.revert_log], [untagged_revert['sha']])
        with self.assertRaises(AssertionError):
            cmd._resolve_revert_conflict_(untagged_revert, ['a'], is_revert=True)

    def test_branch_suitability_checks(self):
        cmd = ncs_cherry_pick.NcsCherryPick()
        project = Namespace(name='zephyr', abspath='/workspace/zephyr')

        # Detached HEAD is rejected when branch is omitted.
        cmd.args = Namespace(
            branch=None, branch_opt=None, downstream_branch='main', fake_repo=False
        )
        with (
            mock.patch.object(ncs_cherry_pick, 'get_current_branch', return_value=None),
            self.assertRaises(CommandError),
        ):
            cmd._resolve_branch_arg_(project)

        # Protected base branch is rejected.
        with (
            mock.patch.object(ncs_cherry_pick, 'get_current_branch', return_value='main'),
            self.assertRaises(CommandError),
        ):
            cmd._resolve_branch_arg_(project)

        # Topic branch is accepted when branch is omitted.
        with mock.patch.object(ncs_cherry_pick, 'get_current_branch', return_value='my-topic'):
            self.assertEqual(cmd._resolve_branch_arg_(project), 'my-topic')

        # Unmanaged commits on branch fail validation without --pristine.
        unmanaged_log = [
            {
                'sha': '0999000000000000000000000000000000000000',
                'subject': 'local untagged work',
            }
        ]
        with self.assertRaises(CommandError):
            cmd._validate_branch_log_('my-topic', unmanaged_log)


if __name__ == '__main__':
    unittest.main()
