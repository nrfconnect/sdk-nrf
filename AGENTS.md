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

For anything that's not explicitly stated in this file or in Zephyr's AGENTS.md file try to keep
the style and conventions already used in this repository.
