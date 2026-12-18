# Test `west ncs-sbom`

Use an NCS toolchain terminal with `python` and `west` from the same environment.
On Windows, keep the workspace and toolchain on the same drive.

## Run locally

From the workspace root after `west update`, install the dependencies and run pytest.

```sh
python -m pip install -r nrf/scripts/west_commands/sbom/tests/requirements.txt
python -m pytest -ra nrf/scripts/west_commands/sbom/tests
```

The full suite needs the Matter add-on. In a base SDK workspace, append
`-m "not matter"`. Use `-m "not sdk_build"` for a quick run without firmware builds.
To keep builds, logs and reports, append `--sbom-work-dir=r`. Choose a directory
inside the west workspace.

## Reproduce CI

The [workflow](../../../../.github/workflows/west-sbom.yml) selects the newest
stable NCS release pinned by a stable Matter add-on. Each OS uses one workspace.
The base samples use the SDK manifest through a temporary west configuration.
The Matter sample uses the add-on manifest, which imports the SDK.

1. From your development `nrf` checkout, run
   `python scripts/west_commands/sbom/tests/resolve_releases.py`.
   No token is required. To authenticate Matter manifest requests, set
   `GITHUB_TOKEN` as CI does. The optional `--github-token` argument overrides it.
2. Open a terminal with the toolchain for the printed `NCS_RELEASE`. In an empty
   directory outside any existing west workspace, substitute the printed Matter tag.

   ```sh
   west init -m https://github.com/nrfconnect/ncs-matter --mr "<MATTER_RELEASE>" .
   west update
   ```

3. Apply the committed command and tests from your development checkout.

   ```sh
   git -C nrf fetch --depth=1 "/path/to/development/nrf" HEAD
   git -C nrf restore --source=FETCH_HEAD --worktree -- scripts/west_commands/sbom scripts/requirements-west-ncs-sbom.txt
   ```

4. In Bash, check that the runtime requirements alone are enough for ScanCode.
   The report should contain `LicenseConcluded: MIT`.

   ```sh
   python -m pip install -r nrf/scripts/requirements-west-ncs-sbom.txt
   printf '/* SPDX-License-Identifier: %s */\n' MIT > example.c
   west ncs-sbom --input-files example.c --license-detectors scancode-toolkit --output-spdx user-install.spdx
   ```

5. Run the two commands under [Run locally](#run-locally).
