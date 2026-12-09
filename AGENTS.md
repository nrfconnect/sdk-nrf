# Conventions for agents

This is the repository of nRF Connect SDK which uses Zephyr as a base. Zephyr lives in a separate
repository (`sdk-zephyr`) that has its own `AGENTS.md`, which is not loaded automatically from here.

Always read the Zephyr `AGENTS.md` and follow it alongside this file:

1. Try `../zephyr/AGENTS.md`.
2. If that file does not exist, locate the Zephyr project with west: `west list -f "{abspath}" zephyr`.
   Then read `AGENTS.md` at the top of the printed path.
3. If west cannot find it (the command fails, or the path or file is missing), stop and ask the user
   to run `west update`. Do not guess at Zephyr conventions without that file.

While Zephyr's conventions are used as a base for this repository, there are some differences.
In case of conflicting instructions the rules from this file take priority.

## Instructions specific to nRF Connect SDK repository

CODEOWNERS file should be used for determining maintainers responsible for given area, the
MAINTAINERS.yml file from Zephyr shall not be read and only maintainers from CODEOWNERS file can
ever be mentioned in pull requests or review comments.

As the repository is managed mostly by Nordic employees no RFC issues are required for changes.

Backports in sdk-nrf repository for v*-branch need to be bug fixes, breaking changes are not
allowed, however creating an issue for a backport is not needed. If the changes are backwards
compatible, they should contain a `backwards-compatible` label. The PR author is always responsible
for assessing whether a change is compatible and therefore LLMs should never add the label on
their own.

For changes that require a changelog entry, `changelog` label should be added, otherwise
`no-changelog` label should be used instead.

Changes that affect only documentation should contain `doc only` label.

To run the compliance checks install the requirements from Zephyr's root directory, located at
`<zephyr_root>/scripts/requirements-compliance.txt`. Then follow the `.github/workflows/compliance.yml`
workflow, from the nrf repository root, perform two passes:
`../zephyr/scripts/ci/check_compliance.py -c <base>..HEAD` with the -e excludes and the environment
variables of the workflow's compliance step, then `./scripts/ci/check_compliance.py -c <base>..HEAD`.

The device tree linting check requires npm packages (`npm --prefix ../zephyr/scripts/ci ci --ignore-scripts`),
without them the check is skipped and `check_compliance.py` still exits with 0. A check skipped
because a tool is missing is not a pass.

To keep the quarantine status up to date, after fixing any tests, check `scripts/quarantine*.yaml`
for entries that can be removed.

Any of the checks or builds might fail if any of the projects are out of sync. In such case ask the
user to run `west update`. Developer may choose to checkout a module at a different hash. In such
cases limit your attempts at fixes to the files relevant to the current work.

For anything that's not explicitly stated in this file or in Zephyr's AGENTS.md file try to keep
the style and conventions already used in this repository.
