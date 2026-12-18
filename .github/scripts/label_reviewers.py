#!/usr/bin/env python3
#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

"""Request pull request reviews based on the label that was just added.

Reads a YAML map of label -> list of reviewers (users or "org/team" teams) and
asks GitHub, through the gh CLI, to request a review from them.

Inputs are taken from the environment: PR_NUMBER, PR_AUTHOR, LABEL and
GITHUB_REPOSITORY. gh also needs GH_TOKEN.
"""

import os
import subprocess

import yaml

MAP_FILE = ".github/label-reviewers.yml"


def split_reviewers(entries: list[str], author: str) -> tuple[list[str], list[str]]:
    """Split map entries into (users, team slugs), leaving out the PR author."""
    users = []
    teams = []
    for entry in entries:
        if "/" in entry:
            slug = entry.split("/", 1)[1]
            if slug not in teams:
                teams.append(slug)
        elif entry.lower() != author.lower() and entry not in users:
            users.append(entry)
    return users, teams


def main() -> None:
    label = os.environ["LABEL"]
    author = os.environ["PR_AUTHOR"]
    pr_number = os.environ["PR_NUMBER"]
    repo = os.environ["GITHUB_REPOSITORY"]

    try:
        with open(MAP_FILE) as f:
            reviewers_by_label = yaml.safe_load(f) or {}
    except FileNotFoundError:
        print(f"Warning: {MAP_FILE} not found, nothing to do")
        return

    users, teams = split_reviewers(reviewers_by_label.get(label) or [], author)
    if not users and not teams:
        print(f"No reviewers to request for label '{label}'")
        return

    cmd = ["gh", "api", "--method", "POST", f"repos/{repo}/pulls/{pr_number}/requested_reviewers"]
    for user in users:
        cmd += ["-f", f"reviewers[]={user}"]
    for team in teams:
        cmd += ["-f", f"team_reviewers[]={team}"]

    print(f"Label '{label}': requesting users {users}, teams {teams}")

    result = subprocess.run(cmd, capture_output=True, text=True)
    if result.returncode != 0:
        # A stale user or team in the map should not fail the pull request.
        print(f"Warning: review request failed: {result.stderr.strip()}")


if __name__ == "__main__":
    main()
