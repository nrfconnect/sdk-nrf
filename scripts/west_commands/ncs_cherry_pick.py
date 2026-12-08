# Copyright (c) 2026 Nordic Semiconductor ASA
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

import re
import subprocess
from argparse import ArgumentParser, Namespace, RawDescriptionHelpFormatter
from typing import Any

from west.commands import CommandError, WestCommand


def _commit_file_paths_(commit: dict) -> frozenset[str]:
    return frozenset(file_entry['file'] for file_entry in commit['files'])


def _build_file_path_index_(commit_log: list[dict]) -> dict[frozenset[str], list[dict]]:
    index: dict[frozenset[str], list[dict]] = {}
    for commit in commit_log:
        paths = _commit_file_paths_(commit)
        if paths:
            index.setdefault(paths, []).append(commit)
    return index


def _is_direct_match_(commit: dict, candidate: dict) -> bool:
    commit_sha = commit['sha']
    if candidate['sha'] == commit_sha:
        return True
    # Only treat a cherry-pick trailer as a match when all files from the upstream commit
    # are present; partial downstream cherry-picks that dropped files must not satisfy conflicts.
    return candidate.get('from') == commit_sha and _commit_file_paths_(
        commit
    ) <= _commit_file_paths_(candidate)


def _prefetch_patch_ids_(
    commits: list[dict],
    commit_log: list[dict],
    repo: Any,
    path_index: dict[frozenset[str], list[dict]],
) -> None:
    if repo is None or not commits:
        return

    known_shas: set[str] = set()
    from_paths_by_sha: dict[str, list[frozenset[str]]] = {}
    for log_commit in commit_log:
        known_shas.add(log_commit['sha'])
        if 'from' in log_commit:
            from_paths_by_sha.setdefault(log_commit['from'], []).append(
                _commit_file_paths_(log_commit)
            )

    to_fetch: dict[str, dict] = {}
    for commit in commits:
        commit_sha = commit['sha']
        commit_paths = _commit_file_paths_(commit)
        if commit_sha in known_shas or any(
            commit_paths <= paths for paths in from_paths_by_sha.get(commit_sha, ())
        ):
            continue
        candidates = path_index.get(commit_paths)
        if not candidates:
            continue
        to_fetch[commit_sha] = commit
        to_fetch.update({candidate['sha']: candidate for candidate in candidates})

    if to_fetch:
        repo.get_patch_ids(list(to_fetch.values()))


def _matches_by_subject_and_files_(commit: dict, candidate: dict) -> bool:
    if commit['subject'] != candidate['subject']:
        return False

    commit_files = {(file_entry['file'], file_entry['lines']) for file_entry in commit['files']}
    candidate_files = {
        (file_entry['file'], file_entry['lines']) for file_entry in candidate['files']
    }
    return commit_files == candidate_files


def _match_patch_id_(
    commit: dict, candidates: list[dict], repo: Any, unified: int
) -> tuple[bool, dict | None]:
    patch_ids = repo.get_patch_ids([commit, *candidates], unified=unified)
    commit_patch_id = patch_ids.get(commit['sha'])
    if commit_patch_id is None:
        return False, None

    match = next(
        (
            candidate
            for candidate in candidates
            if patch_ids.get(candidate['sha']) == commit_patch_id
        ),
        None,
    )
    return True, match


def _find_by_patch_id_(commit: dict, candidates: list[dict], repo: Any) -> tuple[bool, dict | None]:
    # Match with standard 3-line context first so identical patches match even when the subject
    # was edited, without colliding on unrelated boilerplate in other parts of the same file.
    used_patch_id, match = _match_patch_id_(commit, candidates, repo, unified=3)
    if not used_patch_id or match is not None:
        return used_patch_id, match

    # Fall back to 0-line context only when subjects match, handling adjacent downstream edits
    # without matching unrelated changes elsewhere in the file.
    same_subject = [
        candidate for candidate in candidates if candidate['subject'] == commit['subject']
    ]
    if same_subject:
        _, match = _match_patch_id_(commit, same_subject, repo, unified=0)
        return True, match

    return True, None


def find_commit_in_log(
    commit: dict,
    commit_log: list[dict],
    repo: Any = None,
    path_index: dict[frozenset[str], list[dict]] | None = None,
) -> dict | None:
    direct_match = next(
        (candidate for candidate in commit_log if _is_direct_match_(commit, candidate)),
        None,
    )
    if direct_match is not None:
        return direct_match

    commit_paths = _commit_file_paths_(commit)
    if not commit_paths:
        return None

    candidates = (
        path_index.get(commit_paths, [])
        if path_index is not None
        else [
            candidate for candidate in commit_log if _commit_file_paths_(candidate) == commit_paths
        ]
    )
    if not candidates:
        return None

    if repo is not None:
        used_patch_id, match = _find_by_patch_id_(commit, candidates, repo)
        if used_patch_id:
            return match

    return next(
        (
            candidate
            for candidate in candidates
            if _matches_by_subject_and_files_(commit, candidate)
        ),
        None,
    )


def get_current_branch(cwd: str) -> str | None:
    result = subprocess.run(
        ['git', 'symbolic-ref', '--short', '-q', 'HEAD'], capture_output=True, cwd=cwd
    )
    if result.returncode != 0:
        return None
    return result.stdout.decode().strip() or None


class Repo:
    def __init__(
        self,
        upstream_url: str,
        downstream_url: str,
        cwd: str,
        branch: str,
        upstream_branch: str,
        downstream_branch: str,
    ):
        self.upstream_url = upstream_url
        self.downstream_url = downstream_url
        self.cwd = cwd
        self.branch = branch

        self.upstream_head_sha = self._get_remote_head_sha_(self.upstream_url, upstream_branch)
        self.downstream_head_sha = self._get_remote_head_sha_(
            self.downstream_url, downstream_branch
        )
        self.merge_base_sha = self._get_merge_base_(
            self.upstream_head_sha, self.downstream_head_sha
        )

        self.upstream_log = self._parse_commit_range_(self.merge_base_sha, self.upstream_head_sha)
        self.upstream_log_sha_map = {commit['sha']: commit for commit in self.upstream_log}
        self.downstream_log = self._parse_commit_range_(
            self.merge_base_sha, self.downstream_head_sha, ancestry_path=True
        )
        self.branch_log = self._get_branch_log_()

        self.branch_len = 0
        self._patch_id_cache: dict[tuple[int, str], str | None] = {}

    def is_clean(self) -> bool:
        return not self._get_status_()

    def get_upstream_log(self) -> list[dict]:
        return self.upstream_log

    def get_downstream_log(self) -> list[dict]:
        return self.downstream_log

    def get_branch_log(self) -> list[dict]:
        return self.branch_log

    def _resolve_upstream_sha_(self, sha: str) -> dict:
        sha = sha.lower()
        commit = self.upstream_log_sha_map.get(sha)
        if commit is not None:
            return commit

        matches = [
            c for full_sha, c in self.upstream_log_sha_map.items() if full_sha.startswith(sha)
        ]
        if len(matches) == 1:
            return matches[0]
        if len(matches) > 1:
            raise CommandError(f'Commit prefix {sha} is ambiguous in upstream log.')

        raise CommandError(f'Commit {sha} could not be found in upstream since latest upmerge.')

    def get_log_from_upstream_shas(self, shas: list[str]) -> list[dict]:
        return [self._resolve_upstream_sha_(sha) for sha in shas]

    @staticmethod
    def _get_hunk_line_ranges_(diff: str) -> list[str]:
        hunk_expr = re.compile(r'^@@ -(\d+)(?:,(\d+))? \+', re.MULTILINE)
        line_ranges = []
        for start_s, count_s in hunk_expr.findall(diff):
            start = int(start_s)
            count = int(count_s) if count_s else 1
            if start == 0 and count == 0:
                continue
            end = start + max(count, 1) - 1
            line_ranges.append(f'-L{start},{end}')
        return line_ranges

    def _get_blamed_shas_for_path_(self, sha: str, path: str) -> set[str]:
        try:
            diff = self._run_cmd_(
                'git', 'diff', '--no-color', '--no-ext-diff', '-U3', f'{sha}^', sha, '--', path
            )
        except (RuntimeError, UnicodeDecodeError):
            return set()

        line_ranges = self._get_hunk_line_ranges_(diff)
        if not line_ranges:
            return set()

        try:
            out = self._run_cmd_(
                'git',
                'blame',
                '--porcelain',
                f'{self.merge_base_sha}..{sha}^',
                *line_ranges,
                '--',
                path,
            )
        except (RuntimeError, UnicodeDecodeError):
            return set()

        sha_expr = re.compile(r'^([0-9a-f]{40}) ')
        matches = (sha_expr.match(line) for line in out.splitlines())
        return {
            match.group(1)
            for match in matches
            if match and match.group(1) in self.upstream_log_sha_map
        }

    def get_blamed_upstream_shas(self, commit: dict, paths: list[str]) -> list[str]:
        sha = commit['sha']
        blamed: set[str] = set()
        for path in paths:
            blamed.update(self._get_blamed_shas_for_path_(sha, path))
        return list(blamed)

    def _compute_patch_ids_(self, shas: list[str], unified: int = 3) -> dict[str, str]:
        diff_result = subprocess.run(
            [
                'git',
                'diff-tree',
                '--stdin',
                '--patch',
                '--root',
                '--binary',
                '--no-color',
                '--no-ext-diff',
                f'--unified={unified}',
            ],
            input=('\n'.join(shas) + '\n').encode(),
            capture_output=True,
            cwd=self.cwd,
            check=False,
        )
        if diff_result.returncode != 0 or not diff_result.stdout:
            return {}

        patch_id_result = subprocess.run(
            ['git', 'patch-id', '--stable'],
            input=diff_result.stdout,
            capture_output=True,
            cwd=self.cwd,
            check=False,
        )
        if patch_id_result.returncode != 0:
            return {}

        parsed = (line.split() for line in patch_id_result.stdout.decode().splitlines())
        return {parts[1]: parts[0] for parts in parsed if len(parts) >= 2}

    def get_patch_ids(self, commits: list[dict], unified: int = 3) -> dict[str, str | None]:
        missing = list(
            dict.fromkeys(
                commit['sha']
                for commit in commits
                if (unified, commit['sha']) not in self._patch_id_cache
            )
        )
        if missing:
            for sha in missing:
                self._patch_id_cache[(unified, sha)] = None
            computed = self._compute_patch_ids_(missing, unified=unified)
            for sha, patch_id in computed.items():
                self._patch_id_cache[(unified, sha)] = patch_id

        return {commit['sha']: self._patch_id_cache[(unified, commit['sha'])] for commit in commits}

    def get_upstream_pr_log(self, pr_number: int) -> list[dict]:
        pr_head_sha = self._get_remote_head_sha_(self.upstream_url, f'pull/{pr_number}/head')
        pr_base_sha = self._get_merge_base_(self.upstream_head_sha, pr_head_sha)

        pr_log = self._parse_commit_range_(pr_base_sha, pr_head_sha)

        # Track which PR the commits came from. Used to amend the commit message when cherry
        # picked.
        for commit in pr_log:
            commit['pr-number'] = pr_number

        if pr_base_sha in self.upstream_log_sha_map:
            # PR merge base is after latest upmerge.
            return pr_log

        # PR merge base is from before latest upmerge. Validate PR has not been merged already.
        old_upstream_log = self._parse_commit_range_(pr_base_sha, self.merge_base_sha)
        old_path_index = _build_file_path_index_(old_upstream_log)
        _prefetch_patch_ids_(pr_log, old_upstream_log, self, old_path_index)
        for commit in pr_log:
            if find_commit_in_log(commit, old_upstream_log, self, old_path_index) is not None:
                raise CommandError(f'PR number {pr_number} was merged before latest upmerge')

        return pr_log

    def reset_branch(self):
        self._checkout_ref_(self.downstream_head_sha)

        if self.branch in self._get_branches_():
            self._remove_branch_(self.branch)

        self._create_branch_()
        self._checkout_branch_()
        self.branch_len = 0

    def move_branch(self, index: int):
        if index > self.branch_len - 1 or index < 0:
            raise IndexError()

        delta = -(index + 1 - self.branch_len)
        self._reset_to_ref_(f'HEAD~{delta}')
        self.branch_len = index + 1

    def revert_commit(self, commit: dict) -> tuple[bool, list[str]]:
        try:
            self._run_cmd_('git', 'revert', '-s', '--no-edit', commit['sha'])
        except Exception:
            unmerged_paths = self._get_unmerged_paths_()
            self._run_cmd_('git', 'revert', '--abort')
            return False, unmerged_paths

        self.branch_len += 1
        return True, []

    def cherry_pick(self, commit: dict) -> tuple[bool, list[str]]:
        try:
            self._run_cmd_('git', 'cherry-pick', commit['sha'])
        except Exception:
            unmerged_paths = self._get_unmerged_paths_()
            self._run_cmd_('git', 'cherry-pick', '--abort')
            return False, unmerged_paths

        if self._commit_is_fromtree_(commit):
            self._amend_fromtree_commit_msg_(commit)
        elif self._commit_is_fromlist_(commit):
            self._amend_fromlist_commit_msg_(commit)
        elif not self._commit_is_noup_(commit):
            raise Exception(f'Commit {commit} is not a fromtree, fromlist nor noup commit')

        self.branch_len += 1
        return True, []

    def _get_status_(self) -> list[str]:
        return self._run_cmd_('git', 'status', '--porcelain').splitlines()

    def _get_unmerged_paths_(self) -> list[str]:
        expr = re.compile('^(U\\D|\\DU) ')
        lines = self._get_status_()
        return [line[3:] for line in lines if expr.search(line) is not None]

    def _amend_commit_msg_(self, fmt: str):
        msg = self._run_cmd_('git', 'log', f'--format={fmt}', '-n', '1')
        self._run_cmd_('git', 'commit', '--amend', '-m', msg)

    def _amend_fromtree_commit_msg_(self, commit: dict):
        self._amend_commit_msg_(
            f'[nrf fromtree] %s %n%n%b%n(cherry picked from commit {commit["sha"]})'
        )

    def _amend_fromlist_commit_msg_(self, commit: dict):
        self._amend_commit_msg_(f'[nrf fromlist] %s %n%n%b%nUpstream PR #: {commit["pr-number"]}')

    def _commit_is_fromtree_(self, commit: dict) -> bool:
        return 'sauce' not in commit and 'pr-number' not in commit

    def _commit_is_fromlist_(self, commit: dict) -> bool:
        return 'sauce' not in commit and 'pr-number' in commit

    def _commit_is_noup_(self, commit: dict) -> bool:
        return 'sauce' in commit and commit['sauce'] == 'nrf noup'

    def _get_branch_log_(self) -> list[dict]:
        if self.branch not in self._get_branches_():
            return []

        branch_head_sha = self._run_cmd_('git', 'rev-parse', self.branch).strip()
        merge_base_sha = self._get_merge_base_(self.downstream_head_sha, branch_head_sha)
        return self._parse_commit_range_(merge_base_sha, branch_head_sha)

    def _create_branch_(self):
        self._run_cmd_('git', 'branch', self.branch)

    def _checkout_branch_(self):
        self._run_cmd_('git', 'checkout', self.branch)

    def _get_branches_(self) -> list[str]:
        return self._run_cmd_('git', 'branch', '--format=%(refname:short)').splitlines()

    def _remove_branch_(self, branch: str):
        self._run_cmd_('git', 'branch', '-D', branch)

    def _checkout_ref_(self, ref: str):
        self._run_cmd_('git', 'checkout', ref)

    def _reset_to_ref_(self, ref: str):
        self._run_cmd_('git', 'reset', '--hard', ref)

    def _run_cmd_(self, cmd: str, *args) -> str:
        args = [cmd] + list(args)

        result = subprocess.run(args, capture_output=True, cwd=self.cwd)

        if result.returncode != 0:
            stderr = result.stderr.decode().strip()
            msg = ' '.join(args)
            if stderr:
                msg = f'{msg}: {stderr}'
            raise RuntimeError(msg)

        return result.stdout.decode()

    def _get_head_sha_(self, ref: str) -> str:
        return self._run_cmd_('git', 'log', '--format=%H', '-n', '1', ref).strip()

    def _fetch_remote_ref_(self, remote: str, ref: str):
        self._run_cmd_('git', 'fetch', remote, ref)

    def _get_remote_head_sha_(self, remote: str, ref: str) -> str:
        self._fetch_remote_ref_(remote, ref)
        return self._get_head_sha_('FETCH_HEAD')

    def _get_merge_base_(self, ref_a: str, ref_b: str) -> str:
        return self._run_cmd_('git', 'merge-base', ref_a, ref_b).strip()

    def _parse_log_output_(self, output: str) -> list[dict]:
        revert_expr = re.compile(r'This reverts commit (\w{40})\.')
        sauce_tag_expr = re.compile(r'^\[(.+)\] (.+)$')
        pr_number_expr = re.compile(r'Upstream PR #: (\d+)')
        rename_expr = re.compile(r'\{(.*?) => (.*?)\}')
        bare_rename_expr = re.compile(r'^(.+?) => (.+)$')
        cherry_picked_expr = re.compile(r'^\(cherry picked from commit (\w{40})\)$', re.MULTILINE)

        if not output.strip():
            return []

        parts = output.split('\x00')[1:]
        commits = []

        for i in range(0, len(parts), 4):
            sha = parts[i]
            subject = parts[i + 1]
            date = int(parts[i + 2])
            body = parts[i + 3]
            body_and_files = body.strip().split('\n')

            revert_match = revert_expr.search(body)
            cherry_picked_match = cherry_picked_expr.search(body)

            files = []
            for line in body_and_files:
                if not line or '\t' not in line:
                    continue
                columns = line.split('\t')
                if len(columns) != 3:
                    continue
                try:
                    added = int(columns[0]) if columns[0] != '-' else 0
                    deleted = int(columns[1]) if columns[1] != '-' else 0
                except ValueError:
                    continue
                lines = added + deleted
                rename_match = rename_expr.search(columns[2])
                bare_rename_match = bare_rename_expr.match(columns[2])
                if rename_match:
                    old_path = (
                        columns[2][: rename_match.start()]
                        + rename_match.group(1)
                        + columns[2][rename_match.end() :]
                    ).replace('//', '/')
                    new_path = (
                        columns[2][: rename_match.start()]
                        + rename_match.group(2)
                        + columns[2][rename_match.end() :]
                    ).replace('//', '/')
                    files.append({'file': old_path, 'lines': lines})
                    files.append({'file': new_path, 'lines': lines})
                elif bare_rename_match:
                    files.append({'file': bare_rename_match.group(1), 'lines': lines})
                    files.append({'file': bare_rename_match.group(2), 'lines': lines})
                else:
                    files.append({'file': columns[2], 'lines': lines})

            commit = {
                'sha': sha,
                'subject': subject,
                'files': files,
                'date': date,
                'order': i >> 2,
            }

            if revert_match:
                commit['reverts'] = revert_match.group(1)

            if cherry_picked_match:
                commit['from'] = cherry_picked_match.group(1)

            tag_match = sauce_tag_expr.match(subject)
            if tag_match:
                commit['sauce'] = tag_match.group(1)
                commit['subject'] = tag_match.group(2)

            pr_match = pr_number_expr.search(body)
            if pr_match:
                commit['pr-number'] = int(pr_match.group(1))

            commits.append(commit)

        return commits

    def _parse_commit_range_(
        self, from_ref: str, to_ref: str, ancestry_path: bool = False
    ) -> list[dict]:
        args = ['log', '--format=%x00%H%x00%s%x00%ct%x00%b', '--numstat']
        if ancestry_path:
            args += ['--ancestry-path', '--no-merges']
        args.append(f'{from_ref}..{to_ref}')
        output = self._run_cmd_('git', *args)
        return self._parse_log_output_(output)


class FakeRepo:
    def __init__(self):
        # Fake SHAs are 40 hex digits. The leading four digits encode GGNN.
        # GG = log group, NN = index within that log. The following 36 digits are zero.
        #
        # Log groups:
        #   00 upstream
        #   01 downstream
        #   02 upstream_pr_1
        #   03 upstream_pr_2
        #   04 branch
        #   05 upstream_pr_0
        #   06 upstream_pr_3
        self.logs = {
            'upstream': [
                {
                    # Reverts 0005. Filtered with it. Immutable (must not be picked/reverted
                    # in FakeRepo).
                    'sha': '0006000000000000000000000000000000000000',
                    'subject': 'Revert "trial change on d"',
                    'reverts': '0005000000000000000000000000000000000000',
                    'files': [
                        {
                            'file': 'd',
                            'lines': 3,
                            'depends': [
                                '0005000000000000000000000000000000000000',
                            ],
                        },
                    ],
                    'immutable': True,
                },
                {
                    # Reverted by 0006. Filtered with it. Immutable (must not be picked/reverted
                    # in FakeRepo).
                    'sha': '0005000000000000000000000000000000000000',
                    'subject': 'trial change on d',
                    'files': [
                        {
                            'file': 'd',
                            'lines': 3,
                            'depends': [
                                '0000000000000000000000000000000000000000',
                            ],
                        },
                    ],
                    'immutable': True,
                },
                {
                    # Touches a+b. Depends on 0002. Drives downstream conflict + dep order with
                    # 0004.
                    'sha': '0004000000000000000000000000000000000000',
                    'subject': 'modify a more and add to b',
                    'files': [
                        {
                            'file': 'a',
                            'lines': 10,
                            'depends': [
                                '0002000000000000000000000000000000000000',
                            ],
                        },
                        {
                            'file': 'b',
                            'lines': 5,
                        },
                    ],
                },
                {
                    # Adds file c. Paired with PR2 / branch fromlist-fromtree chain.
                    'sha': '0003000000000000000000000000000000000000',
                    'subject': 'create c',
                    'files': [
                        {
                            'file': 'c',
                            'lines': 8,
                        },
                    ],
                },
                {
                    # Modifies a. Listed in downstream noup conflicts. Depends on merge base 0000.
                    'sha': '0002000000000000000000000000000000000000',
                    'subject': 'modify a',
                    'files': [
                        {
                            'file': 'a',
                            'lines': 15,
                            'depends': [
                                '0000000000000000000000000000000000000000',
                            ],
                        },
                    ],
                },
                {
                    # Modifies b. Depends on merge base only.
                    'sha': '0001000000000000000000000000000000000000',
                    'subject': 'modify b',
                    'files': [
                        {
                            'file': 'b',
                            'lines': 3,
                            'depends': [
                                '0000000000000000000000000000000000000000',
                            ],
                        },
                    ],
                },
                {
                    # Merge-base/root. Satisfies file deps and downstream from=0000.
                    'sha': '0000000000000000000000000000000000000000',
                    'subject': 'create a and b and d',
                    'files': [
                        {
                            'file': 'a',
                            'lines': 6,
                        },
                        {
                            'file': 'b',
                            'lines': 11,
                        },
                        {
                            'file': 'd',
                            'lines': 22,
                        },
                    ],
                },
            ],
            'downstream': [
                {
                    # Conflicts with PR3, file e touched only by downstream
                    'sha': '0104000000000000000000000000000000000000',
                    'subject': 'file e touched only by downstream',
                    'sauce': 'nrf noup',
                    'files': [
                        {
                            'file': 'e',
                            'lines': 5,
                            'conflicts': [
                                '0600000000000000000000000000000000000000',
                            ],
                        },
                    ],
                },
                {
                    # Pair with 0102. Filtered with it by _filter_reverted_commits_.
                    'sha': '0103000000000000000000000000000000000000',
                    'subject': 'Revert "[nrf noup] trial downstream change on d"',
                    'reverts': '0102000000000000000000000000000000000000',
                    'files': [
                        {
                            'file': 'd',
                            'lines': 2,
                            'depends': [
                                '0102000000000000000000000000000000000000',
                            ],
                        },
                    ],
                    'immutable': True,
                },
                {
                    # Noup on d. Reverted by 0103. Exercises immutable + revert pair on
                    # downstream.
                    'sha': '0102000000000000000000000000000000000000',
                    'subject': 'trial downstream change on d',
                    'sauce': 'nrf noup',
                    'files': [
                        {
                            'file': 'd',
                            'lines': 2,
                            'depends': [
                                '0000000000000000000000000000000000000000',
                            ],
                        },
                    ],
                    'immutable': True,
                },
                {
                    # Noup on a. Conflicts with cherry-picking upstream 0002/0004 (FakeRepo
                    # paths).
                    'sha': '0101000000000000000000000000000000000000',
                    'subject': 'modify a more downstream',
                    'sauce': 'nrf noup',
                    'files': [
                        {
                            'file': 'a',
                            'lines': 4,
                            'depends': [
                                '0000000000000000000000000000000000000000',
                            ],
                            'conflicts': [
                                '0004000000000000000000000000000000000000',
                                '0002000000000000000000000000000000000000',
                            ],
                        },
                    ],
                },
                {
                    # Baseline fromtree for 0000. Immutable. Supplies merge-base deps for
                    # noups.
                    'sha': '0100000000000000000000000000000000000000',
                    'sauce': 'nrf fromtree',
                    'from': '0000000000000000000000000000000000000000',
                    'subject': 'create a and b and d',
                    'files': [
                        {
                            'file': 'a',
                            'lines': 6,
                        },
                        {
                            'file': 'b',
                            'lines': 11,
                        },
                        {
                            'file': 'd',
                            'lines': 22,
                        },
                    ],
                    'immutable': True,
                },
            ],
            'upstream_pr_0': [
                {
                    # PR0. Contains 0003 cherry picked to branch as fromlist to simulate
                    # fromlist promotion to fromtree on rebase.
                    'sha': '0500000000000000000000000000000000000000',
                    'pr-number': 0,
                    'subject': 'create c',
                    'files': [
                        {
                            'file': 'c',
                            'lines': 8,
                        },
                    ],
                },
            ],
            'upstream_pr_1': [
                {
                    # Second commit on PR1. Depends on 0200 inside the PR.
                    'sha': '0201000000000000000000000000000000000000',
                    'pr-number': 1,
                    'subject': 'modify a and b more more',
                    'files': [
                        {
                            'file': 'a',
                            'lines': 2,
                            'depends': [
                                '0200000000000000000000000000000000000000',
                            ],
                        },
                        {
                            'file': 'b',
                            'lines': 11,
                            'depends': [
                                '0200000000000000000000000000000000000000',
                            ],
                        },
                    ],
                },
                {
                    # First PR1 commit. Depends on upstream 0004 (cross-log fromlist ordering).
                    'sha': '0200000000000000000000000000000000000000',
                    'pr-number': 1,
                    'subject': 'modify a and b more',
                    'files': [
                        {
                            'file': 'a',
                            'lines': 6,
                            'depends': [
                                '0004000000000000000000000000000000000000',
                            ],
                        },
                        {
                            'file': 'b',
                            'lines': 55,
                            'depends': [
                                '0004000000000000000000000000000000000000',
                            ],
                        },
                    ],
                },
            ],
            'upstream_pr_2': [
                {
                    # PR2. Depends on upstream 0003 (file c). Pairs with branch fromlist.
                    'sha': '0300000000000000000000000000000000000000',
                    'pr-number': 2,
                    'subject': 'modify c',
                    'files': [
                        {
                            'file': 'c',
                            'lines': 44,
                            'depends': [
                                '0003000000000000000000000000000000000000',
                            ],
                        },
                    ],
                },
            ],
            'upstream_pr_3': [
                {
                    # PR3. Conflicts with file e touched only by downstream.
                    'sha': '0600000000000000000000000000000000000000',
                    'pr-number': 3,
                    'subject': 'conflict with file e',
                    'files': [
                        {
                            'file': 'e',
                            'lines': 6,
                        },
                    ],
                },
            ],
            'branch': [
                {
                    # Noup reapplied last. Depends on 0002. Mirrors 0101-style noup on a.
                    'sha': '0404000000000000000000000000000000000000',
                    'sauce': 'nrf noup',
                    'subject': 'modify a more downstream',
                    'files': [
                        {
                            'file': 'a',
                            'lines': 4,
                            'depends': [
                                '0002000000000000000000000000000000000000',
                            ],
                        },
                    ],
                },
                {
                    # Fromlist for PR2. Matches upstream_pr_2 subject/lines for promotion tests.
                    'sha': '0403000000000000000000000000000000000000',
                    'subject': 'modify c',
                    'sauce': 'nrf fromlist',
                    'pr-number': 2,
                    'files': [
                        {
                            'file': 'c',
                            'lines': 44,
                        },
                    ],
                },
                {
                    # Fromlist cherry-pick of upstream 0003 (create c).
                    # Expected to be promoted to fromtree when rebased.
                    'sha': '0402000000000000000000000000000000000000',
                    'subject': 'create c',
                    'sauce': 'nrf fromlist',
                    'pr-number': 0,
                    'files': [
                        {
                            'file': 'c',
                            'lines': 8,
                        },
                    ],
                },
                {
                    # Fromlist cherry-pick of upstream 0002 (modify a).
                    'sha': '0401000000000000000000000000000000000000',
                    'subject': 'modify a',
                    'sauce': 'nrf fromtree',
                    'from': '0002000000000000000000000000000000000000',
                    'files': [
                        {
                            'file': 'a',
                            'lines': 15,
                        },
                    ],
                },
                {
                    # Reverts downstream noup 0101. Supplies reverts metadata on branch log.
                    'sha': '0400000000000000000000000000000000000000',
                    'subject': 'Revert modify a more downstream',
                    'reverts': '0101000000000000000000000000000000000000',
                    'files': [
                        {
                            'file': 'a',
                            'lines': 4,
                        },
                    ],
                },
            ],
        }

        for i, log in enumerate([kv[1] for kv in self.logs.items()]):
            for u, commit in enumerate(log):
                commit['order'] = u
                commit['date'] = (i * 10000) + ((len(log) - u - 1) * 60)

        self.upstream_log_sha_map = {commit['sha']: commit for commit in self.logs['upstream']}

        self.applied: list[tuple[str, dict]] = []
        self.branch_len = 0

    def is_clean(self) -> bool:
        return True

    def get_upstream_log(self) -> list[dict]:
        return self.logs['upstream']

    def get_downstream_log(self) -> list[dict]:
        return self.logs['downstream']

    def get_branch_log(self) -> list[dict]:
        return self.logs['branch']

    def get_log_from_upstream_shas(self, shas: list[str]) -> list[dict]:
        log = []
        for sha in shas:
            sha = sha.lower()
            if sha in self.upstream_log_sha_map:
                log.append(self.upstream_log_sha_map[sha])
                continue
            matches = [
                c for full_sha, c in self.upstream_log_sha_map.items() if full_sha.startswith(sha)
            ]
            if len(matches) == 1:
                log.append(matches[0])
            elif len(matches) > 1:
                raise CommandError(f'Commit prefix {sha} is ambiguous in upstream log.')
            else:
                raise CommandError(
                    f'Commit {sha} could not be found in upstream since latest upmerge.'
                )
        return log

    def get_blamed_upstream_shas(self, _commit: dict, _paths: list[str]) -> list[str]:
        return []

    @staticmethod
    def get_patch_ids(commits: list[dict], unified: int = 3) -> dict[str, str | None]:
        del unified
        return {commit['sha']: commit.get('patch_id') for commit in commits}

    def get_upstream_pr_log(self, pr_number: int) -> list[dict]:
        return self.logs[f'upstream_pr_{pr_number}']

    def reset_branch(self):
        self.applied = []
        self.branch_len = 0

    def move_branch(self, index: int):
        if index > self.branch_len - 1 or index < 0:
            raise IndexError()

        self.applied = self.applied[: index + 1]
        self.branch_len = len(self.applied)

    def get_applied(self) -> list[tuple[str, dict]]:
        return self.applied

    def _commit_is_fromtree_(self, commit: dict) -> bool:
        return 'sauce' not in commit and 'pr-number' not in commit

    def _commit_is_fromlist_(self, commit: dict) -> bool:
        return 'sauce' not in commit and 'pr-number' in commit

    def _commit_is_noup_(self, commit: dict) -> bool:
        return 'sauce' in commit and commit['sauce'] == 'nrf noup'

    def _reverted_commit_shas_(self) -> set[str]:
        return {c['sha'] for action, c in self.applied if action == 'revert'}

    def _upstream_dep_satisfied_(self, dep_sha: str) -> bool:
        if any(action == 'cherry-pick' and c['sha'] == dep_sha for action, c in self.applied):
            return True

        return any(c.get('from') == dep_sha for c in self.logs['downstream'])

    def _cherry_pick_upstream_dep_conflict_paths_(self, commit: dict) -> list[str]:
        paths: list[str] = []
        for f in commit.get('files', []):
            if 'depends' not in f:
                continue
            for dep_sha in f['depends']:
                if not self._upstream_dep_satisfied_(dep_sha):
                    paths.append(f['file'])
                    break
        return paths

    def _cherry_pick_downstream_conflict_paths_(self, commit: dict) -> list[str]:
        reverted = self._reverted_commit_shas_()
        paths: list[str] = []
        for d in self.logs['downstream']:
            if d['sha'] in reverted:
                continue
            for f in d['files']:
                if 'conflicts' not in f:
                    continue
                if commit['sha'] in f['conflicts']:
                    paths.append(f['file'])
        return paths

    def _reject_if_immutable_(self, commit: dict, operation: str) -> None:
        if commit.get('immutable') is True:
            raise CommandError(
                f'commit {commit["sha"][:12]}... is immutable and cannot be {operation}'
            )

    def revert_commit(self, commit: dict) -> tuple[bool, list[str]]:
        self._reject_if_immutable_(commit, 'reverted')
        self.applied.append(('revert', commit))
        self.branch_len = len(self.applied)
        return True, []

    def cherry_pick(self, commit: dict) -> tuple[bool, list[str]]:
        self._reject_if_immutable_(commit, 'cherry-picked')
        if not (
            self._commit_is_fromtree_(commit)
            or self._commit_is_fromlist_(commit)
            or self._commit_is_noup_(commit)
        ):
            raise Exception(f'{commit} is not a fromtree, fromlist nor noup commit')

        upstream_dep_paths = self._cherry_pick_upstream_dep_conflict_paths_(commit)
        if upstream_dep_paths:
            return False, upstream_dep_paths

        conflict_paths = self._cherry_pick_downstream_conflict_paths_(commit)
        if conflict_paths:
            return False, conflict_paths

        self.applied.append(('cherry-pick', commit))
        self.branch_len = len(self.applied)
        return True, []


class NcsCherryPick(WestCommand):
    def __init__(self) -> None:
        super().__init__(
            name='ncs-cherry-pick',
            help='NCS cherry-pick utility',
            description='Helps cherry pick commits from OSS projects to a local branch',
        )

        # Manually updated list of URLs pointing to upstreams of projects
        self.upstream_urls = {
            'zephyr': 'https://github.com/zephyrproject-rtos/zephyr',
            'mcuboot': 'https://github.com/zephyrproject-rtos/mcuboot',
        }

    def do_add_parser(self, parser_adder: Any) -> ArgumentParser:
        epilog = (
            'examples:\n'
            '  Cherry-pick an upstream pull request onto the current branch:\n'
            '    west ncs-cherry-pick --pr-numbers 123456\n\n'
            '  Cherry-pick multiple merged upstream commits onto the current branch:\n'
            '    west ncs-cherry-pick --commits <sha1> <sha2> <sha3>\n\n'
            '  Combine an upstream pull request with merged upstream commits:\n'
            '    west ncs-cherry-pick --pr-numbers 123456 --commits <sha1> <sha2>\n\n'
            '  Target a specific local branch (positional before options, or with -b/--branch):\n'
            '    west ncs-cherry-pick my-branch --pr-numbers 123456\n'
            '    west ncs-cherry-pick --commits <sha1> <sha2> -b my-branch\n\n'
            '  Rebase/update the current cherry-pick branch onto latest downstream main:\n'
            '    west ncs-cherry-pick\n\n'
            '  Discard commits on the current branch and cherry-pick from scratch:\n'
            '    west ncs-cherry-pick -p --pr-numbers 123456\n'
        )
        parser = parser_adder.add_parser(
            self.name,
            help=self.help,
            description=(
                'Cherry-pick commits and pull requests from an OSS upstream onto a local '
                'branch based on the downstream branch, automatically resolving missing '
                'upstream prerequisites and conflicting downstream commits.'
            ),
            epilog=epilog,
            formatter_class=RawDescriptionHelpFormatter,
        )

        parser.add_argument(
            'branch',
            nargs='?',
            default=None,
            help=(
                'Local branch to create or update (defaults to the current checked-out '
                'branch). Existing cherry-picked commits are preserved and rebased unless '
                '-p/--pristine is set.'
            ),
            type=str,
        )

        parser.add_argument(
            '-b',
            '--branch',
            dest='branch_opt',
            metavar='BRANCH',
            default=None,
            help='Local branch to create or update (alternative to the positional branch argument)',
            type=str,
        )

        parser.add_argument(
            '--upstream-branch',
            help='Upstream branch to cherry-pick from (default: main)',
            type=str,
            default='main',
        )

        parser.add_argument(
            '--downstream-branch',
            help='Downstream branch to cherry-pick onto (default: main)',
            type=str,
            default='main',
        )

        parser.add_argument(
            '--commits',
            '--commit',
            metavar='SHA',
            help=(
                'Merged upstream commit hash(es) (7-40 hex chars) to include as [nrf fromtree]. '
                'Accepts space-separated hashes, comma-separated hashes, or repeated flags.'
            ),
            type=str,
            nargs='+',
            action='extend',
            dest='commits',
        )

        parser.add_argument(
            '--pr-numbers',
            '--pr-number',
            metavar='PR',
            help=(
                'Upstream pull request number(s) to include as [nrf fromlist]. '
                'Accepts space-separated numbers or repeated flags.'
            ),
            type=int,
            nargs='+',
            action='extend',
            dest='pr_numbers',
        )

        parser.add_argument(
            '--project',
            help='OSS project name as defined in the west manifest (default: zephyr)',
            type=str,
            default='zephyr',
            choices=[k for k in self.upstream_urls],
        )

        parser.add_argument(
            '-p',
            '--pristine',
            help='Delete existing local branch and drop its commits before cherry-picking',
            action='store_true',
        )

        parser.add_argument(
            '--limit',
            help='Maximum number of commits allowed in the cherry-pick plan (default: 60)',
            default=60,
            type=int,
        )

        parser.add_argument(
            '--fake-repo',
            help='Use built-in fake repository for unit tests',
            action='store_true',
        )

        return parser

    def do_run(self, args: Namespace, _: list[str]) -> None:
        self.args = args

        if self.args.commits:
            self._validate_commits_arg_()

        if self.args.pr_numbers:
            self._validate_pr_numbers_arg_()

        self.fromlist_shas = []
        self.fromlist_pr_map = {}
        self.fromtree_shas = []
        self.noup_shas = []
        self.pr_numbers = []

        project = self.manifest.get_projects([args.project])[0]
        branch = self._resolve_branch_arg_(project)

        self.inf(f'Initializing {project.name} repository')
        if self.args.fake_repo:
            self.repo = FakeRepo()
        else:
            self.repo = Repo(
                self.upstream_urls[project.name],
                project.url,
                project.abspath,
                branch,
                args.upstream_branch,
                args.downstream_branch,
            )

        if not self.repo.is_clean():
            raise CommandError(f'The {project.name} git repo at {project.abspath} is not clean')

        self.upstream_log = self.repo.get_upstream_log()
        self.downstream_log = self.repo.get_downstream_log()

        # Fromlists get merged, dropped, or forgotten upstream after they where merged
        # downstream. We need to synchronize this with upstream.
        self._sync_downstream_fromlists_(self.downstream_log, self.upstream_log)

        self.upstream_file_index = self._build_file_index_(self.upstream_log)
        self.downstream_file_index = self._build_file_index_(self.downstream_log)

        if not self.args.pristine:
            # We will ensure every cherry picked commit currently present on the branch
            # will be present in the final cherry pick unless --pristine is used. This
            # allows for incrementally building up a cherry pick or rebasing a completed
            # cherry pick.
            self.branch_log = self.repo.get_branch_log()
            self._validate_branch_log_(branch, self.branch_log)
        else:
            self.branch_log = []

        # Find every PR to include, both from --pr-number args and any fromlist PRs
        # currently present on the branch.
        pr_numbers = [c['pr-number'] for c in self.branch_log if 'pr-number' in c]
        if self.args.pr_numbers:
            pr_numbers += self.args.pr_numbers
        pr_numbers = list(set(pr_numbers))

        # Get commit log from every PR.
        self.fromlist_log = []
        if pr_numbers:
            self.inf('')
            self.inf('Fetching upstream pull requests')
        for pr_number in pr_numbers:
            self.inf(str(pr_number))
            self.fromlist_log += self.repo.get_upstream_pr_log(pr_number)

        # Get every fromtree commit to include in the cherry pick, both from --commit
        # args and any fromtree commits currently present on the branch.
        fromtree_shas = [c['from'] for c in self.branch_log if c.get('sauce') == 'nrf fromtree']
        if self.args.commits:
            fromtree_shas += self.args.commits
        self.fromtree_log = self.repo.get_log_from_upstream_shas(fromtree_shas)

        # We will try to reapply the noups present on the branch on top of the cherry pick.
        # Reverted noups are will be automatically reapplied if they still conflict with
        # the cherry pick.
        self.noup_log = [c for c in self.branch_log if c.get('sauce') == 'nrf noup']

        # Commits which were cherry picked from PRs may now be merged upstream, find
        # and promote them to fromtrees.
        self.fromlist_log, self.fromtree_log = self._promote_fromlists_to_fromtrees_(
            self.fromlist_log, self.fromtree_log, self.upstream_log
        )

        # Deduplicate fromtrees in case a commit was provided via multiple sources.
        seen_shas = set()
        deduped_fromtree_log = []
        for c in self.fromtree_log:
            if c['sha'] not in seen_shas:
                seen_shas.add(c['sha'])
                deduped_fromtree_log.append(c)
        self.fromtree_log = deduped_fromtree_log

        # Ensure fromtrees are sorted as they can be provided in any order.
        self._sort_commit_log_(self.fromtree_log)

        # Filter out fromtree commits which are already present in downstream.
        self.fromtree_log = self._filter_already_present_fromtrees_(
            self.fromtree_log, self.downstream_log
        )

        if not self.fromtree_log and not self.fromlist_log:
            self.inf('Nothing to cherry pick')
            return

        self.inf('')
        self.inf('Performing cherry pick')

        self.repo.reset_branch()

        self.revert_log = []
        self._revert_partial_downstream_fromtrees_(self.fromtree_log)
        prev_plan = []
        progress = 0

        while True:
            plan = self._build_plan_()

            if len(plan) > self.args.limit:
                raise CommandError(f'Reached artificial --limit of {self.args.limit} commits.\n')

            if prev_plan:
                self.inf('Conflict')
                equal_count = self._compare_plans_(plan, prev_plan)
                if equal_count == 0:
                    self.inf('Reset branch')
                    self.repo.reset_branch()
                    progress = 0
                elif equal_count < progress:
                    self.inf(f'Move branch back by {progress - equal_count} commits')
                    self.repo.move_branch(equal_count - 1)
                    progress = equal_count

            prev_plan = plan

            commit = None
            applied = True
            unmerged_paths = []

            for action, commit in plan[progress:]:
                if action == 'revert':
                    self.inf(f'Reverting {self._describe_commit_(commit)}')
                    applied, unmerged_paths = self.repo.revert_commit(commit)
                else:
                    self.inf(f'Cherry picking {self._describe_commit_(commit)}')
                    applied, unmerged_paths = self.repo.cherry_pick(commit)

                if not applied:
                    if action == 'revert':
                        self._resolve_revert_conflict_(commit, unmerged_paths)
                    elif not unmerged_paths:
                        self._resolve_empty_cherry_pick_conflict_(commit)
                    else:
                        self._resolve_cherry_pick_conflict_(commit, unmerged_paths)
                    break

                progress += 1

            if applied:
                break

        # Try to reapply noup commits which where present on the branch before it was reset.
        for commit in reversed(self.noup_log):
            applied, _ = self.repo.cherry_pick(commit)
            if applied:
                self.inf(f'Reapplied {self._describe_commit_(commit)}')

                # Append the applied noup to the plan so it gets included in the summary.
                plan.append(('pick', commit))
            else:
                self.wrn(f'Failed to reapply {self._describe_commit_(commit)}')
                # Append the conflicting noup to the revert_log so it gets
                self.revert_log.append(commit)

        self.inf('')
        self.inf('Cherry pick summary')
        for action, commit in plan:
            self.inf(f'{action} {commit["sha"][:16]} # {commit["subject"]}')

        if self.revert_log:
            msg = 'The following commits must be cherry picked manually'
            self.inf('')
            if self.args.fake_repo:
                self.inf(msg)
            else:
                self.wrn(msg)

            for commit in reversed(
                [commit for commit in self.revert_log if commit.get('sauce') == 'nrf noup']
            ):
                self.inf(f'pick {commit["sha"][:20]} # [{commit["sauce"]}] {commit["subject"]}')

    def _build_plan_(self) -> list[tuple[str, dict]]:
        plan = [('revert', c) for c in self.revert_log]
        plan += [('pick', c) for c in reversed(self.fromtree_log)]
        plan += [('pick', c) for c in reversed(self.fromlist_log)]
        return plan

    def _compare_plans_(
        self, plan_a: list[tuple[str, dict]], plan_b: list[tuple[str, dict]]
    ) -> int:
        min_len = min(len(plan_a), len(plan_b))

        for i in range(min_len):
            sha_a = plan_a[i][1]['sha']
            sha_b = plan_b[i][1]['sha']
            if sha_a != sha_b:
                return i

        return min_len

    def _resolve_branch_arg_(self, project: Any) -> str:
        if self.args.branch and self.args.branch_opt:
            raise CommandError(
                'Specify the target branch either positionally or with -b/--branch, not both.'
            )

        branch = self.args.branch or self.args.branch_opt
        explicit = branch is not None

        if not explicit:
            if self.args.fake_repo:
                branch = 'testbranch'
            else:
                branch = get_current_branch(project.abspath)
                if not branch:
                    raise CommandError(
                        f'The {project.name} repository at {project.abspath} is on a detached '
                        'HEAD. Check out a topic branch or pass a branch name.'
                    )

        protected = {self.args.downstream_branch, 'main', 'master'}
        if branch in protected:
            raise CommandError(
                f"Refusing to use branch '{branch}' because it is a base branch. "
                'Check out a topic branch or pass a different branch name.'
            )

        return branch

    def _validate_branch_log_(self, branch: str, branch_log: list[dict]) -> None:
        managed_sauces = {'nrf fromtree', 'nrf fromlist', 'nrf noup'}
        unmanaged = [
            c for c in branch_log if c.get('sauce') not in managed_sauces and 'reverts' not in c
        ]
        if unmanaged:
            preview = ', '.join(f'{c["sha"][:12]} {c["subject"]}' for c in unmanaged[:3])
            suffix = f' (and {len(unmanaged) - 3} more)' if len(unmanaged) > 3 else ''
            raise CommandError(
                f"Branch '{branch}' contains commits not managed by ncs-cherry-pick: "
                f'{preview}{suffix}. Switch to a suitable branch or pass -p/--pristine to '
                'discard them.'
            )

    def _validate_commits_arg_(self):
        commit_expr = re.compile(r'^[0-9a-fA-F]{7,40}$')
        expanded = []

        for entry in self.args.commits:
            for sha in entry.split(','):
                sha = sha.strip()
                if commit_expr.fullmatch(sha) is None:
                    raise CommandError(
                        f"Invalid --commits value '{sha}' (expected 7-40 hex characters). "
                        'If this is a branch name, pass it before --commits or with -b/--branch.'
                    )
                expanded.append(sha.lower())

        self.args.commits = expanded

    def _validate_pr_numbers_arg_(self):
        for pr_number in self.args.pr_numbers:
            if pr_number < 0:
                raise CommandError(f'--pr-numbers {pr_number} is invalid')

    def _describe_commit_(self, commit: dict) -> str:
        if 'sauce' in commit:
            return f'{commit["sha"][:20]} [{commit["sauce"]}] {commit["subject"]}'
        else:
            return f'{commit["sha"][:20]} {commit["subject"]}'

    def _build_file_index_(self, commits: list[dict]) -> dict[str, list[dict]]:
        index: dict[str, list[dict]] = {}

        for commit in reversed(commits):
            for f in commit['files']:
                index.setdefault(f['file'], []).append(commit)

        return index

    def _promote_fromlists_to_fromtrees_(
        self, fromlist_log: list[dict], fromtree_log: list[dict], upstream_log: list[dict]
    ) -> tuple[list[dict], list[dict]]:
        remaining_fromlist_log = []
        path_index = _build_file_path_index_(upstream_log)
        _prefetch_patch_ids_(fromlist_log, upstream_log, self.repo, path_index)

        for commit in fromlist_log:
            similar_commit = find_commit_in_log(commit, upstream_log, self.repo, path_index)
            if similar_commit is None:
                remaining_fromlist_log.append(commit)
            else:
                fromtree_log.append(similar_commit)

        return remaining_fromlist_log, fromtree_log

    def _filter_already_present_fromtrees_(
        self, fromtree_log: list[dict], downstream_log: list[dict]
    ) -> list[dict]:
        path_index = _build_file_path_index_(downstream_log)
        _prefetch_patch_ids_(fromtree_log, downstream_log, self.repo, path_index)
        return [
            commit
            for commit in fromtree_log
            if find_commit_in_log(commit, downstream_log, self.repo, path_index) is None
        ]

    def _sync_downstream_fromlists_(self, downstream_log: list[dict], upstream_log: list[dict]):
        fromlists = [commit for commit in downstream_log if commit.get('sauce') == 'nrf fromlist']
        if not fromlists:
            return

        path_index = _build_file_path_index_(upstream_log)
        _prefetch_patch_ids_(fromlists, upstream_log, self.repo, path_index)

        for commit in fromlists:
            similar_commit = find_commit_in_log(commit, upstream_log, self.repo, path_index)
            if similar_commit is not None:
                # Fromlist has been merged and is now a fromtree. Update to fromtree.
                commit['sauce'] = 'nrf fromtree'
                commit['from'] = similar_commit['sha']
            else:
                # Fromlist has not been merged, at least not cleanly. Update to noup.
                commit['sauce'] = 'nrf noup'

            # PR number has no relevance for fromtree nor noups, remove it.
            commit.pop('pr-number')

    def _sort_commit_log_(self, commit_log: list[dict], reverse: bool = False):
        commit_log.sort(key=lambda c: c['order'], reverse=reverse)

    def _resolve_revert_conflict_(
        self, commit: dict, unmerged_paths: list[str], is_revert: bool = True
    ):
        # Get all downstream commits which touch the unmerged paths and are not
        # already being reverted
        revert_shas = [c['sha'] for c in self.revert_log]
        touching_shas = []
        touching_commits = []
        for p in unmerged_paths:
            cs = self.downstream_file_index.get(p, [])
            for c in cs:
                if c['sha'] in touching_shas or c['sha'] in revert_shas:
                    continue

                touching_shas.append(c['sha'])
                touching_commits.append(c)

        # Only filter by order when resolving a conflict from reverting a downstream commit,
        # since both commits come from downstream_log.
        if is_revert:
            touching_commits = [c for c in touching_commits if c['order'] < commit['order']]

        assert touching_commits, 'Failed to resolve revert conflict'

        # Revert the touching commit closest to HEAD, starting with noup commits
        self._sort_commit_log_(touching_commits)
        touching_noup_commits = [c for c in touching_commits if c.get('sauce') == 'nrf noup']
        revert_commit = touching_noup_commits[0] if touching_noup_commits else touching_commits[0]

        # Add the commit to the revert list and sort it
        self.revert_log.append(revert_commit)
        self._sort_commit_log_(self.revert_log)

        # If the reverted commit is a fromtree, cherry pick it back in the correct order
        if revert_commit.get('sauce') == 'nrf fromtree':
            reapply_commit = self.repo.get_log_from_upstream_shas([revert_commit['from']])[0]
            if not any(c['sha'] == reapply_commit['sha'] for c in self.fromtree_log):
                self.fromtree_log.append(reapply_commit)
                self._sort_commit_log_(self.fromtree_log)

    def _resolve_empty_cherry_pick_conflict_(self, commit: dict):
        # The commit being cherry picked has been uncleanly cherry picked to downstream
        # resulting in an empty cherry pick. Find the commit by looking at the files
        # touched by the commit being cherry picked and revert it.
        revert_shas = [c['sha'] for c in self.revert_log]
        touching_shas = []
        touching_commits = []
        for file in commit['files']:
            cs = self.downstream_file_index.get(file['file'], [])
            for c in cs:
                if c['sha'] in touching_shas or c['sha'] in revert_shas:
                    continue

                touching_shas.append(c['sha'])
                touching_commits.append(c)

        assert touching_commits, 'Failed to resolve empty cherry pick conflict'

        self._sort_commit_log_(touching_commits)
        self.revert_log.append(touching_commits[0])
        self._sort_commit_log_(self.revert_log)

    def _revert_partial_downstream_fromtrees_(self, upstream_commits: list[dict]) -> None:
        upstream_shas = {commit['sha'] for commit in upstream_commits}
        revert_shas = {commit['sha'] for commit in self.revert_log}
        reverted_in_downstream = {
            commit['reverts'] for commit in self.downstream_log if 'reverts' in commit
        }
        added = False

        # Revert any active partial downstream cherry-pick of an upstream commit before
        # re-picking the full upstream commit so git does not duplicate hunks.
        for downstream_commit in self.downstream_log:
            sha = downstream_commit['sha']
            if (
                downstream_commit.get('from') in upstream_shas
                and sha not in revert_shas
                and sha not in reverted_in_downstream
            ):
                self.revert_log.append(downstream_commit)
                revert_shas.add(sha)
                added = True

        if added:
            self._sort_commit_log_(self.revert_log)

    def _resolve_cherry_pick_conflict_(self, commit: dict, unmerged_paths: list[str]):
        fromtree_shas = {c['sha'] for c in self.fromtree_log}

        # Prefer commits that directly modified the conflicting hunk context lines,
        # avoiding unrelated earlier commits that happened to touch the same file.
        blamed_shas = self.repo.get_blamed_upstream_shas(commit, unmerged_paths)
        blamed_commits = []
        if blamed_shas:
            blamed_candidates = [
                candidate
                for candidate in self.repo.get_log_from_upstream_shas(blamed_shas)
                if candidate['sha'] not in fromtree_shas
                and ('pr-number' in commit or candidate['order'] > commit['order'])
            ]
            blamed_commits = self._filter_already_present_fromtrees_(
                blamed_candidates, self.downstream_log
            )

        if blamed_commits:
            self.fromtree_log.extend(blamed_commits)
            self._sort_commit_log_(self.fromtree_log)
            self._revert_partial_downstream_fromtrees_(blamed_commits)
            return

        # Fall back to file-level history when line-level blame finds no candidates
        # (for example, deletion-only conflicts or newly added files).
        touching_shas = []
        touching_commits = []
        for p in unmerged_paths:
            cs = self.upstream_file_index.get(p, [])
            for c in cs:
                if c['sha'] in touching_shas or c['sha'] in fromtree_shas:
                    continue

                touching_shas.append(c['sha'])
                touching_commits.append(c)

        # Only cherry pick touching commits which are older than the conflicting commit since it
        # can't depend on a commit merged after it. Note that commits from PRs always on top of
        # upstream so they are always newer than any touching commit.
        if 'pr-number' not in commit:
            touching_commits = [c for c in touching_commits if c['order'] > commit['order']]

        # Only cherry pick commits which are not already cherry picked downstream
        touching_commits = self._filter_already_present_fromtrees_(
            touching_commits, self.downstream_log
        )

        if not touching_commits:
            # No missing commits from upstream, we need to revert a conflicting
            # downstream commit
            self._resolve_revert_conflict_(commit, unmerged_paths, is_revert=False)
            return

        self._sort_commit_log_(touching_commits, reverse=True)
        selected = touching_commits[0]
        self.fromtree_log.append(selected)
        self._sort_commit_log_(self.fromtree_log)
        self._revert_partial_downstream_fromtrees_([selected])
