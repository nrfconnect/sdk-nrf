.. _west_sbom:

Software Bill of Materials
##########################

.. contents::
   :local:
   :depth: 2

The Software Bill of Materials (SBOM) is a :ref:`west <zephyr:west>` extension command that can be invoked by ``west ncs-sbom``.
It provides a list of used licenses for an application build or specific files.

.. note::
    Generating a list of licenses from an application build is :ref:`experimental <software_maturity>`.
    The accuracy of detection is constantly verified.
    Both implementation and usage may change in the future.

Overview
********

The process of using the ``ncs-sbom`` command involves the following steps:

#. Create a list of input files based on provided command-line arguments,
   for example, all source files used for building a specific application.
   For details, see :ref:`west_sbom_specifying_input`.

#. Detect the license applied to each file,
   for example, read `SPDX identifier`_ from ``SPDX-License-Identifier`` tag.
   For details, see :ref:`west_sbom_detectors`.

#. Create an output report containing all the files and license information related to them.
   Depending on the selected output format, the command can also group files into packages and include package metadata in the report, for example, write a report file in HTML format.
   For details, see :ref:`west_sbom_specifying_output`.

When the input is a build directory, the command starts from the linked target, walks the Ninja dependency graph to collect build inputs, validates the result against the :file:`.map` file, and checks archive contents with the GNU ar tool.

Requirements
************

The ``ncs-sbom`` command requires installation of additional Python packages.

Use the following command to install the requirements.

.. tabs::

   .. group-tab:: Windows

      Enter the following command in a command-line window in the :file:`ncs` folder:

        .. parsed-literal::
           :class: highlight

           pip3 install -r nrf/scripts/requirements-west-ncs-sbom.txt

   .. group-tab:: Linux

      Enter the following command in a terminal window in the :file:`ncs` folder:

        .. parsed-literal::
           :class: highlight

           pip3 install --user -r nrf/scripts/requirements-west-ncs-sbom.txt

   .. group-tab:: macOS

      Enter the following command in a terminal window in the :file:`ncs` folder:

        .. parsed-literal::
           :class: highlight

           pip3 install -r nrf/scripts/requirements-west-ncs-sbom.txt

.. note::
   The ``scancode-toolkit`` detector relies on the `Scancode-Toolkit`_, which is not part of the standard |NCS| toolchain bundle.
   The :file:`requirements-west-ncs-sbom.txt` file installs ``scancode-toolkit-mini``, a Python build of the ScanCode Toolkit that uses the same license detection engine and license database on all supported platforms, including macOS on ARM64.

   The ``mini`` build ships the same Python code as the full ScanCode Toolkit, but without the pre-built native plugins.
   Those plugins add archive extraction through ``extractcode`` and file type identification through ``libmagic``.
   License and copyright detection is unaffected, so both builds report the same results for the same files.
   The ``ncs-sbom`` command scans files that are already unpacked and never extracts archives, so it does not use the omitted plugins.

   The ScanCode Toolkit also requires the libmagic library.
   The requirements file installs this library as well, so no additional installation steps are needed.

   For more details, see `Scancode-Toolkit Installation`_.

.. note::
   The ``reuse`` detector uses the ``reuse`` package to extract licenses and copyright notices.

.. note::
   The requirements file also installs ``spdx-python-model`` for SPDX 3.0 reports (``--spdx-version 3.0``) and ``cyclonedx-python-lib`` for CycloneDX 1.7 JSON reports (``--output-cyclonedx``).

Signing
=======

Signing and verifying SPDX reports use the ``cryptography`` Python package, and signing with a cosign key file also uses the ``pynacl`` package.
Both packages are included in the |NCS| toolchain.
You do not need cosign.
The command loads these packages only when you sign or verify a report, so it generates unsigned reports without them.

Using the command
*****************

The following examples demonstrate the basic usage of the ``ncs-sbom`` command.
The input options and output options can be combined as needed.

* To see the help, run the following command:

  .. code-block:: bash

     west ncs-sbom -h

* To analyze a build directory and generate the default HTML report in the build directory run:

  .. parsed-literal::
     :class: highlight

      west ncs-sbom -d *build-directory*

* To analyze a build directory and generate an SPDX report run:

  .. parsed-literal::
     :class: highlight

     west ncs-sbom -d *build-directory* --output-spdx *file-name.spdx*

* To analyze a build directory and generate an SPDX 3.0 report run:

  .. parsed-literal::
     :class: highlight

     west ncs-sbom -d *build-directory* --output-spdx *file-name.jsonld* --spdx-version 3.0

* To analyze a build directory and generate a CycloneDX report, run the following command:

  .. code-block:: bash

     west ncs-sbom -d build --output-cyclonedx sbom.cdx.json

* To generate CycloneDX, SPDX, and HTML reports from the same scan of selected files, run the following command:

  .. code-block:: bash

     west ncs-sbom --input-files src/main.c --output-cyclonedx sbom.cdx.json --output-spdx sbom.spdx --output-html sbom.html

* To analyze selected files and generate an HTML report run:

  .. parsed-literal::
     :class: highlight

     west ncs-sbom --input-files *file1* *file2* --output-html *file-name.html*

* To analyze selected files and generate an SPDX report run:

  .. parsed-literal::
     :class: highlight

     west ncs-sbom --input-files *file1* *file2* --output-spdx *file-name.spdx*

.. _west_sbom_specifying_input:

Specifying input
================

You can specify all input options several times to provide more input for the report generation, for example, generate a report for two applications.
You can also mix them, for example, to generate a report for the application and some directory.

* To get an application SBOM from a build directory, use the following option:

  .. code-block:: bash

     -d build_directory

  You have to first build the ``build_directory`` with the ``west build`` command using Ninja as the underlying build tool (default).
  The build must be successful.
  Any change in the application configuration may affect the results, so always rebuild it after reconfiguration and before calling the ``west ncs-sbom``.

  You can skip this option if you are in the application directory and you have a default :file:`build` directory there - the same way as in ``west build`` command.

  The :ref:`west_sbom_extracting_from_build` section describes in detail how to extract a list of files from a build directory.

  You can use the ``-d`` option multiple times.
  For example, to include both the ``mcuboot`` child image and the main application, use the following command:

  .. parsed-literal::
     :class: highlight

     west ncs-sbom -d *build* -d *build/mcuboot*

  .. note::
      If the build directory is a sysbuild root (contains :file:`domains.yaml`) the command runs one analysis for each domain.
      It generates one output file for each requested output format and each domain.
      For example, with the default settings it generates one HTML report for each domain.
      If both HTML and SPDX outputs are requested, it generates two files for each domain.
      To adjust the output file names, append ``_<domain>`` before the extension (for example, :file:`sbom_report_with_mcuboot.html`).
      If ``--output-spdx`` is a directory, the SPDX reports are named :file:`sbom_<domain>.spdx` (SPDX 2.3) or :file:`sbom_<domain>.jsonld` (SPDX 3.0).
      If ``--output-cyclonedx`` is a directory, the CycloneDX reports are named :file:`sbom_<domain>.cdx.json`.
      To control where ``{domain}`` appears in the filename, include ``{domain}`` in ``--output-html``, ``--output-spdx``, or ``--output-cyclonedx`` (for example, ``--output-cyclonedx sbom_{domain}.cdx.json``).
      In PS, escape the curly braces with backticks.

  .. note::
      All files that are not dependencies of the :file:`zephyr/zephyr.elf` target are not taken as an input.
      If you modify the :file:`.elf` file after the linking, the modifications are not applied.

      The ``-d`` option is experimental.

  .. note::
      The build directory input expects the standard west/CMake/Ninja files including :file:`build.ninja`, :file:`CMakeCache.txt` and the target :file:`.map` file.
      The same flow can also be used for |NCS| Bare Metal applications if the build directory provides these files.

  .. note::
      Toolchain package detection uses metadata written by the build system.
      The built-in runtime license mappings cover the Zephyr SDK layouts bundled with |NCS| including ``arm-zephyr-eabi`` and ``riscv64-zephyr-elf``.

* Provide a list of input files directly on the command line:

  .. parsed-literal::
     :class: highlight

     --input-files *file1* *file2* ...

  Each argument of this option can contain globs as defined by `Python's Path.glob`_ with two additions:

  * Support for absolute paths.
  * Exclamation mark ``!`` to exclude files.

  For example, if you want to include all :file:`.c` files from the current directory and all subdirectories recursively:

  .. code-block:: bash

     --input-files '**/*.c'

  Make sure to have correct quotes around globs, to not have the glob resolved by your shell, and go untouched to the command.

  You can prefix a pattern with the exclamation mark ``!`` to exclude some files.
  Patterns are evaluated from left to right, so ``!`` excludes files from patterns before it, but not after.
  For example, if you want to include all :file:`.c` files from the current directory and all subdirectories recursively except all :file:`main.c` files, run:

  .. code-block:: bash

     --input-files '**/*.c' '!**/main.c'

* Provide an input directory whose files are all analyzed recursively:

  .. parsed-literal::
     :class: highlight

     --input-dir *directory*

  This is equivalent to ``--input-files`` with the ``directory/**/*`` glob.
  All files inside the directory and its subdirectories are added.
  You can use this option more than once.

  For example, to analyze all files under an absolute path:

  .. code-block:: bash

     --input-dir /nordicsemi/somedir

* Read a list of input files from a file:

  .. parsed-literal::
     :class: highlight

     --input-list-file *list_file*

  It does the same as ``--input-files``, but it reads files and patterns from a file (one file or pattern per line).
  Files and patterns contained in the list file are relative to the list file location (not the current directory).
  Comments starting with a ``#`` character are allowed.


.. _west_sbom_specifying_output:

Specifying output
=================

You can specify the format of the report output using the ``output`` argument.

* To generate a report in HTML format:

  .. parsed-literal::
     :class: highlight

     --output-html *file-name.html*

  The :ref:`west_sbom_HTML_report_overview` section provides more details about the report.

  If you use the ``-d`` option, you do not need to specify any output argument.
  The :file:`sbom_report.html` file is generated in your build directory
  (the first one if you specify more than one build directory).

* To generate an SPDX report (for CRA/EO 14028/FDA compliance):

  .. parsed-literal::
     :class: highlight

     --output-spdx *file-name.spdx*

  By default, the report uses the SPDX 2.3 tag-value format.
  The SPDX report groups files into packages and includes:

  * Package supplier information (auto-detected from git URLs or specified via ``--package-supplier``)
  * Component name, version, and ``PackageDownloadLocation`` (``git+<url>@<sha>`` for git-resolved packages; use ``--package-download-format github-archive`` to emit a GitHub archive zip URL instead)
  * ``PackageHomePage`` for browsable project links
  * Package URLs (PURLs) for unique package identification
  * Upstream ``ExternalRef`` entries taken from each Zephyr module's :file:`zephyr/module.yml`
    (see :ref:`upstream_external_references`)
  * A Common Platform Enumeration (CPE) identifier for the application package when specified using ``--package-cpe``
  * Dependency relationships showing supply chain connections
  * File checksums, license information, and copyright notices
  * ``PrimaryPackagePurpose`` (``APPLICATION``, ``SOURCE``, or ``OTHER``) auto-detected for each package
  * ``BuiltDate`` on the application package, taken from the newest build-artifact timestamp

  To generate an SPDX 3.0 report instead, add the ``--spdx-version 3.0`` option:

  .. parsed-literal::
     :class: highlight

     --output-spdx *file-name.jsonld* --spdx-version 3.0

  The SPDX 3.0 report contains the same information in the SPDX 3.0.1 JSON-LD format, using the elements and relationships defined by SPDX 3.0.

  SPDX 2.3 and SPDX 3.0 are the supported machine-readable standardized output formats.

  These formats meet requirements from:

  * Cyber Resilience Act (CRA)
  * U.S. Executive Order 14028
  * FDA cybersecurity guidelines

* To generate a CycloneDX 1.7 JSON report:

  .. code-block:: bash

     --output-cyclonedx sbom.cdx.json

  The report describes packages as components with their versions, suppliers, package URLs, CPEs, and repository links when available.
  Each package contains its files as nested components with package-relative paths, SHA-1 hashes, and any detected copyright notices.
  File ``licenses`` contain the concluded licenses, while ``evidence.licenses`` records licenses found in the file itself.

  The report uses the properties ``ncs:builtDate``, ``ncs:modified``, ``ncs:upstream:purl``, and ``ncs:upstream:cpe`` for the application build date, local modifications, and upstream module identifiers.
  When you generate both SPDX and CycloneDX reports, ``--sign-key`` signs only the SPDX report.

* To generate a cache database:

  .. parsed-literal::
     :class: highlight

     --output-cache-database *cache-database.json*

  For details, see ``cache-database`` detector.

.. _west_sbom_signing:

Signing SPDX reports
====================

To sign an SPDX report during generation, provide a private key file::

   west ncs-sbom -d build --output-spdx output.spdx --sign-key cosign.key

The ``--sign-key`` option requires ``--output-spdx`` or ``--public-key-out``.
The tool creates :file:`output.spdx.sigstore.json` alongside :file:`output.spdx`.
For sysbuild, each domain's SPDX report receives its own bundle with ``.sigstore.json`` appended to the report filename.
All domains in one command use the same signing key and passphrase.

The bundle is a Sigstore bundle in the format that `Sigstore cosign`_ writes for key-based signing, so recipients can verify it either with this command or with cosign.

Signing is private.
The tool contacts no certificate authority, transparency log, or timestamp authority.
No signature, SBOM digest, or signing identity is sent to Sigstore public services.
Signing works offline.

The supported key types are ECDSA P-256, P-384, and P-521, and RSA with 2048, 3072, or 4096 bits.
Each key type is signed with the same hash that cosign uses.
The hash is SHA-256 for P-256 and RSA keys, SHA-384 for P-384 keys, and SHA-512 for P-521 keys.
Ed25519 keys are not supported.

Key files and passphrases
-------------------------

The ``--sign-key`` option accepts the following key files:

* A cosign key file, as created by the ``cosign generate-key-pair`` command.
* A PEM private key in the PKCS #8 or traditional OpenSSL format, encrypted or not.

To create an encrypted key without cosign, you can use OpenSSL, for example::

   openssl genpkey -algorithm EC -pkeyopt ec_paramgen_curve:P-256 -aes-256-cbc -out sbom-signing.key

For an encrypted key, the SBOM tool first checks whether ``COSIGN_PASSWORD`` is set in its environment.
If it is set, that value is used, including an explicitly empty value.
Otherwise, the tool prompts for the passphrase without echoing it.
The passphrase is not saved to disk or added to command-line arguments.
In non-interactive environments, such as CI, supply ``COSIGN_PASSWORD`` through your environment secrets.

The tool loads the key before it generates any report, so a wrong passphrase stops the command before it writes any file.

.. _west_sbom_exporting_public_key:

Exporting the public key
------------------------

To export the public key of a signing key for recipients, use::

   west ncs-sbom --sign-key sbom-signing.key --public-key-out sbom-signing.pub

Without ``--output-spdx``, the command exits after writing the public key.
To avoid overwriting other files, the command replaces an existing file only if it already contains a PEM public key.

.. _west_sbom_verification:

Verification
------------

Recipients need the SPDX report, its bundle, and a public key obtained from a trusted source.
To verify one or more reports, each stored next to its ``.sigstore.json`` bundle, use the following command::

   west ncs-sbom --verify-spdx output.spdx --verify-key sbom-signing.pub

The ``--verify-key`` option accepts a PEM public key file.
The command reports the result for each report and fails if any report does not verify.

Recipients without the |NCS| can verify the same bundle with the following cosign command::

   cosign verify-blob --key sbom-signing.pub --bundle output.spdx.sigstore.json --insecure-ignore-tlog output.spdx

The ``--insecure-ignore-tlog`` option skips the transparency-log requirement, because signing deliberately does not use a log.
The command still checks the signature and the file contents against the supplied public key.
Changing the SPDX file, including changing its line endings, invalidates the signature.
Verification works offline and does not require the private key or its passphrase.

.. _west_sbom_detectors:

Detectors
=========

The ``ncs-sbom`` command includes the following detectors:

* ``spdx-tag`` - Search for the ``SPDX-License-Identifier`` in the source code or the binary file.

  For guidelines, see `SPDX identifier`_. Enabled by default.

* ``reuse`` - License and copyright detection by the `REUSE tool`_.
  Enabled and optional by default.

  This detector reads the ``SPDX-License-Identifier`` and ``SPDX-FileCopyrightText`` tags, and the other copyright notices.
  It does not identify a license from the text of the license, which is what ``full-text`` and ``scancode-toolkit`` do.
  It is fast enough to run on every file.
  It is executed right after ``spdx-tag``, so it provides the licenses and copyright notices before the slower detectors are executed.

  The licenses and the copyright notices are taken from the following locations:

    * The file itself, unless it has an associated :file:`.license` file.
    * The :file:`.license` file associated with the file, for example :file:`lib.a.license`.
    * The :file:`REUSE.toml` files in the directory of the file and in its parent directories, if the file itself has no such information.

  The licenses from the file and from its :file:`.license` file are reported as the license information in the file.
  The licenses from :file:`REUSE.toml` are reported only as the concluded licenses, because :file:`REUSE.toml` is not a part of the file.
  The notices are reported in the normalized form of the REUSE tool, for example ``Copyright (c) 2016 - 2026, Foo`` is reported as ``Copyright (C) 2016-2026 Foo``.

  .. note::
     The REUSE tool recognizes the word ``Copyright`` with this exact capitalization, the ``©`` symbol, and the ``SPDX-FileCopyrightText`` tag.
     Files that use a different form, for example ``COPYRIGHT (c) 2020 Foo`` or a stand-alone ``(c) 2020 Foo``, are reported with no copyright text unless the ``scancode-toolkit`` detector processes them.

* ``full-text`` - Compare the contents of the source file with a small database of reference texts.

  The database is part of the ``ncs-sbom`` command. Enabled by default.

* ``scancode-toolkit`` - License and copyright detection by the `Scancode-Toolkit`_.
  Enabled and optional by default.

  If the ``scancode`` command is not on your ``PATH``, you can use the ``--scancode`` option to provide it, for example:

  .. code-block:: bash

     --scancode ~/scancode-toolkit/scancode

  This detector is optional because it is significantly slower than the others.
  Due to its limitations, it is run on single files one by one using a single process.

* ``external-file`` - Search for license information in an external file. Enabled by default.

  The external file has the following properties:

    * It is located in the same directory as the file under detection or in one of its parent directories .
    * Its name contains ``LICENSE``, ``LICENCE`` or ``COPYING`` (case insensitive).
    * It has an ``SPDX-License-Identifier`` tag.
    * It has one or several ``NCS-SBOM-Apply-To-File`` tags containing file paths or globs (as defined by the `Python's Path.glob`_).
      They are relative to the external file.

  If any of the ``NCS-SBOM-Apply-To-File`` tags matches the file under detection, the license from the SPDX tag is used, for example:

  .. code-block:: text

     /* The following lines will apply Nordic 5-Clause license to all ".a" files
      * and ".lib" files in the "lib" directory and all its subdirectories.
      *
      * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
      * NCS-SBOM-Apply-To-File: lib/**/*.a
      * NCS-SBOM-Apply-To-File: lib/**/*.lib
      */

  This mechanism is also used for precompiled libraries including libraries in `sdk-nrfxlib`_.

* ``cache-database`` - Use license information detected and cached earlier in the cache database file.
  Disabled by default.

  Provide the cache database file using the following argument:

  .. parsed-literal::
     :class: highlight

     --input-cache-database *cache-database.json*

  Each version 2 database entry has a path relative to the west workspace directory, a hash,
  concluded license evidence, license information detected in the file, and copyright notices.
  If the file under detection has the same path and hash, the cached information is merged with
  results from earlier detectors.

  Version 1 databases containing only the merged license list remain supported.

  .. note::
     To generate the database based on, for example the ``scancode-toolkit`` detector, run the following command:

     .. parsed-literal::
        :class: highlight

        west ncs-sbom --input-files *files ...* --license-detectors scancode-toolkit --output-cache-database *cache-database.json*

* ``git-info`` - Detect the source repository URL and revision for files and group files into packages.
  Enabled by default.

  The HTML, SPDX, and CycloneDX outputs use this information to group files into packages.
  If ``--package-supplier`` is not provided the supplier is auto-detected from the repository URL.

If you prefer a non-default set of detectors, you can provide a list of comma-separated detectors with the ``--license-detectors`` option, for example:

  .. code-block:: bash

     --license-detectors spdx-tag,scancode-toolkit

Some of the detectors are optional, which means that they are not executed for a file that
already has licenses detected by some other previously executed detector.
The optional ``reuse`` detector adds licenses only to the files that have no license detected yet, and copyright notices only to the files that have no copyright notices detected yet.
Detectors are executed from left to right using a list provided by the ``--license-detectors``.

  .. code-block:: bash

     --optional-license-detectors scancode-toolkit,reuse

Some detectors may run in parallel on all available CPU cores, which speeds up the detection time.
Use the ``-n`` option to limit the number of parallel threads or processes.

Compliance Options
==================

The following options enhance SBOM compliance with CRA, EO 14028, and FDA requirements:

* ``--package-supplier`` - Set the supplier/vendor name for packages:

  .. code-block:: bash

     --package-supplier "Nordic Semiconductor ASA"

  If not specified, the supplier is auto-detected from git repository owner/organization names.

* ``--package-cpe`` - Set the Common Platform Enumeration (CPE) identifier of the application:

  .. code-block:: bash

     --package-cpe "cpe:2.3:a:nordicsemi:nrf_connect_sdk:2.0.0:*:*:*:*:*:*:*"

  CPE identifiers follow the CPE 2.3 specification and help identify software packages in vulnerability databases.
  A CPE names one product so this option applies to the application package only.

  The identifiers of the components you build on come from their Zephyr modules instead as described in :ref:`upstream_external_references`.

These options ensure that generated SBOMs include all required fields for regulatory compliance.

.. _upstream_external_references:

Upstream external references
============================

Most |NCS| components are redistributed rather than taken from the project that develops them.
Some are Nordic forks under ``nrfconnect`` some are hosted under ``zephyrproject-rtos`` and a few come straight from their original project.
A package is reported under the name and revision that was actually built, for example ``nrfconnect/sdk-mbedtls`` or ``zephyrproject-rtos/cmsis``.
Vulnerability databases carry entries for the originating project.

Zephyr modules declare the upstream project they are derived from in :file:`zephyr/module.yml`:

.. code-block:: yaml

   security:
     external-references:
       - cpe:2.3:a:arm:mbed_tls:3.6.3:*:*:*:*:*:*:*
       - pkg:github/Mbed-TLS/mbedtls@v3.6.3

When a repository declares that block the entries are emitted as additional ``ExternalRef`` records on its package next to the fork's own package URL::

   PackageName: nrfconnect/sdk-mbedtls
   PackageVersion: v3.6.3-ncs1
   ExternalRef: PACKAGE-MANAGER purl pkg:github/nrfconnect/sdk-mbedtls@<commit>
   ExternalRef: SECURITY cpe23Type cpe:2.3:a:arm:mbed_tls:3.6.3:*:*:*:*:*:*:*
   ExternalRef: PACKAGE-MANAGER purl pkg:github/Mbed-TLS/mbedtls@v3.6.3

The fork keeps describing what was built and the upstream references say which product the code came from.
Only the module at the root of a repository is read and a reference that is neither a CPE 2.3 name nor a package URL is skipped with a warning.

An upstream reference describes the product a fork is derived from.
Where a fix has been backported the upstream version does not change so a scanner can still report an issue that is already fixed.

Package dependency relationships
================================

For a build directory as input, the SPDX and CycloneDX reports record the relationships between packages using the inputs observed in that build.
For example, ``A DEPENDS_ON B`` means that package A uses package B.
By following ``application -> A -> B``, you can identify A as a consumer of B.
SPDX 3.0 reports express the same graph with ``dependsOn`` relationships.
CycloneDX reports use ``dependsOn`` entries in the ``dependencies`` array to reference packages by their ``bom-ref`` values.

The report connects the application to its observed build inputs rather than to every package it lists.
The analysis treats each sysbuild domain independently and writes a separate output file for each domain.

The report includes only the dependency relationships between identified packages.

.. _west_sbom_HTML_report_overview:

HTML report overview
********************

The HTML report has following structure:

* Summary of the report, containing the following:

   * Notes at the beginning.

     General information on the report.
   * List of inputs.

     The file sources.
   * List of licenses.

     All licenses detected in the input files.
   * List of added license texts.

     If a license is not in the `SPDX License List`_ and it is in the internal database,
     the license text is added to the report.

  You can click links in the summary to get more details about specific items.

* List of files without any license information or with license information that cannot be detected automatically.

  You have to investigate them manually to get the license information.

* Details about each detected license:

   * License identifier.
   * Information if it is a standard SPDX license.
   * License name if available.
   * Link to license text or more details if available.
   * All files from the input covered by this license.

* Details about each detected package:

   * Package name and version if available.
   * URL if available.
   * Licenses detected in files from the package.

* License texts added to this report.

.. _west_sbom_extracting_from_build:

Extracting a list of files from a build directory
*************************************************

The ``ncs-sbom`` command extracts a list of files from a build directory.
It queries ninja for the targets and dependencies.

The entry point is the :file:`zephyr/zephyr.elf` target file.
The script asks ninja for all input targets of the :file:`zephyr/zephyr.elf` target.
It also asks for all input targets of the previously extracted input targets,
until it reaches all leaves in the dependency tree.
The result is a list of all the leaves.

To change the target or specify multiple targets, you can add them after the build directory in the ``-d`` option, for example:

.. parsed-literal::
   :class: highlight

   -d build_directory *target1.elf* *target2.elf*

There are two additional methods for improving the correctness of the above algorithm:

* Each library is examined using the GNU ar tool.

  If the list of files returned by the GNU ar tool is covered by the list returned from the ninja, the list is assumed to be valid.
  Otherwise, the library is assumed to be a leaf, so it is shown in the report and its inputs are not analyzed further.

* The ``ncs-sbom`` command parses the :file:`.map` file created during the :file:`zephyr/zephyr.elf` linking.

  It provides a list of all object files and libraries linked to the :file:`zephyr/zephyr.elf` file.
  The script ends with a fatal error if any file in the :file:`.map` file is not visible by ninja.

  Exceptions are the runtime and standard libraries.
  You can specify the list of exceptions with the ``--allowed-in-map-file-only`` option.
  By default, it contains common names for the runtime and standard libraries including :file:`libgcc.a`, :file:`libc*.a`, :file:`libstdc++*.a`, :file:`libm*.a`, :file:`crti.o`, :file:`crt0.o`, :file:`crtn.o`, :file:`crtbegin.o`, and :file:`crtend.o`.

  If the :file:`.map` file and the associated :file:`.elf` file have different names,
  you can provide the :file:`.map` file after the ``:`` sign following the target,
  for example:

  .. parsed-literal::
     :class: highlight

     -d build_directory *target.elf*:*file.map*

Integration with the GN meta-build system
=========================================

The :file:`ncs-sbom` script reads a list of all commands needed to build provided targets.
If there is a ``gn gen`` command, the script enters the command's build directory and tries to extract files from it using the same method as described earlier.
The results are integrated with the main build directory results.

This also applies to applications that use GN-based external projects such as Matter applications.
