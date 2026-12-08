# Copyright (c) 2026 Nordic Semiconductor ASA
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

import importlib.util
import subprocess
import tempfile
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

    def test_find_commit_in_log_uses_patch_id(self):
        with tempfile.TemporaryDirectory() as tmpdir:
            repo_dir = Path(tmpdir)

            def git(*args: str) -> str:
                return subprocess.check_output(['git', *args], cwd=repo_dir).decode().strip()

            def commit(files: dict[str, str], msg: str) -> str:
                for name, content in files.items():
                    (repo_dir / name).write_text(content)
                git('add', *files)
                git('commit', '-q', '-m', msg)
                return git('rev-parse', 'HEAD')

            def entry(sha: str, subject: str, *paths: str, **extra) -> dict:
                return {
                    'sha': sha,
                    'subject': subject,
                    'files': [{'file': path, 'lines': 2} for path in paths],
                    **extra,
                }

            git('init', '-q')
            git('config', 'user.email', 'test@example.com')
            git('config', 'user.name', 'Test User')
            git('config', 'commit.gpgsign', 'false')

            dts_base = (
                'adc: adc@1000 {\n\tclocks = <&adc_clk>;\n\tstatus = "disabled";\n};\n\n'
                'uart: uart@2000 {\n\tclocks = <&uart_clk>;\n\tstatus = "disabled";\n};\n'
            )
            base_sha = commit(
                {'west.yml': 'rev: 0000\n', 'driver.c': 'l1\nl2\nl3\nl4\n', 'board.dtsi': dts_base},
                'initial',
            )

            # Upstream commits: manifest bump, driver fix, and DTS power-domain property on adc.
            up_manifest = entry(
                commit({'west.yml': 'rev: 1111\n'}, 'manifest: update hal_nordic'),
                'manifest: update hal_nordic',
                'west.yml',
            )
            up_driver = entry(
                commit({'driver.c': 'l1\nl2\nl3\nL4\n'}, 'drivers: update l4'),
                'drivers: update l4',
                'driver.c',
            )
            up_dts_adc = entry(
                commit(
                    {
                        'board.dtsi': dts_base.replace(
                            '\tclocks = <&adc_clk>;\n',
                            '\tclocks = <&adc_clk>;\n\tpower-domains = <&core_domain>;\n',
                        )
                    },
                    'dts: put adc on core power domain',
                ),
                'dts: put adc on core power domain',
                'board.dtsi',
            )

            # Downstream: different manifest bump (same subject & line count), edited-subject
            # cherry-pick of driver fix, and same boilerplate property added to a different node.
            git('checkout', '-q', '-b', 'downstream', base_sha)
            down_manifest = entry(
                commit({'west.yml': 'rev: 2222\n'}, 'manifest: update hal_nordic'),
                'manifest: update hal_nordic',
                'west.yml',
            )
            down_driver_edited = entry(
                commit({'driver.c': 'l1\nl2\nl3\nL4\n'}, '[nrf fromlist] drivers: edited subject'),
                'drivers: edited subject',
                'driver.c',
            )
            down_dts_uart = entry(
                commit(
                    {
                        'board.dtsi': dts_base.replace(
                            '\tclocks = <&uart_clk>;\n',
                            '\tclocks = <&uart_clk>;\n\tpower-domains = <&core_domain>;\n',
                        )
                    },
                    'dts: put uart on core power domain',
                ),
                'dts: put uart on core power domain',
                'board.dtsi',
            )

            # Second downstream branch: adjacent noup edit before same-subject driver cherry-pick.
            git('checkout', '-q', '-b', 'downstream-adjacent', base_sha)
            commit({'driver.c': 'l1\nl2\nL3\nl4\n'}, '[nrf noup] tweak l3')
            down_driver_adjacent = entry(
                commit({'driver.c': 'l1\nl2\nL3\nL4\n'}, '[nrf fromlist] drivers: update l4'),
                'drivers: update l4',
                'driver.c',
            )

            repo = object.__new__(ncs_cherry_pick.Repo)
            repo.cwd = str(repo_dir)
            repo._patch_id_cache = {}
            cmd = ncs_cherry_pick.NcsCherryPick()
            cmd.repo = repo

            downstream_log = [down_manifest, down_driver_edited, down_dts_uart]
            with mock.patch.object(
                repo, '_compute_patch_ids_', wraps=repo._compute_patch_ids_
            ) as compute_mock:
                # Matches edited-subject driver fix via prefetched -U3; rejects different manifest
                # diff (after 1 -U0 check) and unrelated same-line DTS addition (no -U0 check).
                self.assertEqual(
                    cmd._filter_already_present_fromtrees_(
                        [up_manifest, up_driver, up_dts_adc], downstream_log
                    ),
                    [up_manifest, up_dts_adc],
                )
                self.assertEqual(compute_mock.call_count, 2)

                # Repeated lookup reuses both -U3 and -U0 cache entries.
                self.assertEqual(
                    cmd._filter_already_present_fromtrees_(
                        [up_manifest, up_driver, up_dts_adc], downstream_log
                    ),
                    [up_manifest, up_dts_adc],
                )
                self.assertEqual(compute_mock.call_count, 2)

            # Adjacent noup edit matches via -U0 when the subject matches.
            self.assertEqual(
                ncs_cherry_pick.find_commit_in_log(up_driver, [down_driver_adjacent], repo),
                down_driver_adjacent,
            )

            # Conflict-adapted fromtree matches via 'from', unless it dropped an upstream file.
            adapted = entry(
                down_manifest['sha'],
                'manifest: update hal_nordic',
                'west.yml',
                **{'from': up_manifest['sha']},
            )
            self.assertEqual(
                ncs_cherry_pick.find_commit_in_log(up_manifest, [adapted], repo),
                adapted,
            )
            up_with_release_notes = entry(
                up_manifest['sha'],
                'manifest: update hal_nordic',
                'west.yml',
                'doc/releases/release-notes-draft.rst',
            )
            self.assertIsNone(
                ncs_cherry_pick.find_commit_in_log(up_with_release_notes, [adapted], repo)
            )

    def test_partial_downstream_fromtree_reverted_before_repick(self):
        cmd = ncs_cherry_pick.NcsCherryPick()
        repo = ncs_cherry_pick.FakeRepo()
        # Upstream 0004 touches 'a' and 'b'. Downstream has an active partial copy (only 'a')
        # plus an older already-reverted partial copy.
        partial_active = {
            'sha': '0190000000000000000000000000000000000000',
            'subject': 'modify a more and add to b',
            'sauce': 'nrf fromtree',
            'from': '0004000000000000000000000000000000000000',
            'files': [{'file': 'a', 'lines': 10}],
            'order': 0,
        }
        revert_of_old = {
            'sha': '0189000000000000000000000000000000000000',
            'subject': 'Revert "[nrf fromtree] modify a more and add to b"',
            'reverts': '0188000000000000000000000000000000000000',
            'files': [{'file': 'a', 'lines': 10}],
            'order': 1,
        }
        partial_reverted = {
            'sha': '0188000000000000000000000000000000000000',
            'subject': 'modify a more and add to b',
            'sauce': 'nrf fromtree',
            'from': '0004000000000000000000000000000000000000',
            'files': [{'file': 'a', 'lines': 10}],
            'order': 2,
        }
        repo.get_blamed_upstream_shas = lambda commit, paths: [
            '0004000000000000000000000000000000000000'
        ]
        cmd.repo = repo
        cmd.upstream_log = repo.get_upstream_log()
        cmd.downstream_log = [partial_active, revert_of_old, partial_reverted]
        cmd.upstream_file_index = cmd._build_file_index_(cmd.upstream_log)
        cmd.downstream_file_index = cmd._build_file_index_(cmd.downstream_log)
        cmd.fromtree_log = []
        cmd.revert_log = []

        pr_commit = repo.get_upstream_pr_log(1)[1]
        cmd._resolve_cherry_pick_conflict_(pr_commit, ['b'])

        self.assertEqual(
            [commit['sha'] for commit in cmd.fromtree_log],
            ['0004000000000000000000000000000000000000'],
        )
        self.assertEqual([commit['sha'] for commit in cmd.revert_log], [partial_active['sha']])


if __name__ == '__main__':
    unittest.main()
