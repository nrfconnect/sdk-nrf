.. _ncs_release_notes_343:

|NCS| v3.4.3 Release Notes
##########################

.. contents::
   :local:
   :depth: 2

|NCS| delivers reference software and supporting libraries for developing low-power wireless applications with Nordic Semiconductor products in the nRF52, nRF53, nRF54, nRF70, and nRF91 Series.
The SDK includes open source projects (TF-M, MCUboot, OpenThread, Matter, and the Zephyr RTOS), which are continuously integrated and redistributed with the SDK.

Release notes might refer to "experimental" support for features, which indicates that the feature is incomplete in functionality or verification, and can be expected to change in future releases.
To learn more, see :ref:`software_maturity`.

Highlights
**********

This patch release adds the following changes on top of the :ref:`nRF Connect SDK v3.4.2 <ncs_release_notes_342>`:

* Various security and bug fixes for the long-term support (LTS) v3.4 release branch.

* The |NCS| v3.4.3 is based on Zephyr 4.4.2, Mbed TLS 4.1.2, and TF-M 2.3.1.

  This patch release is part of the v3.4 release branch, which has long-term support (LTS) for five years from the v3.4.0 release.
  During this period, patch releases will provide updates for security vulnerabilities and critical bug fixes.
  These patch releases will not contain breaking changes unless security fixes require them.

* The v3.4 release branch is the last |NCS| release branch that includes support for nRF52 Series devices.
  The nRF52 Series devices are considered feature complete, and support for them will be removed from samples and applications in the main branch.

Release tag
***********

The release tag for the |NCS| manifest repository (|ncs_repo|) is **v3.4.3**.
Check the :file:`west.yml` file for the corresponding tags in the project repositories.

To use this release, check out the tag in the manifest repository and run ``west update``.
See :ref:`command-line installation <command_line_installation>` and :ref:`updating the repositories <updating_repos>` for more information.

For information on the included repositories and revisions, see `Repositories and revisions for v3.4.3`_.

Integration test results
************************

The integration test results for this tag can be found in the following external artifactory:

* `Twister test report for nRF Connect SDK v3.4.3`_
* `Hardware test report for nRF Connect SDK v3.4.3`_

Software Bill of Materials (SBOM) files
***************************************

The SBOM files for this tag list the components, licenses, and copyright information of the |NCS| v3.4.3 in the SPDX format.
They can be found in the following external artifactory:

* `SBOM files for nRF Connect SDK v3.4.3`_

To verify the downloaded archive against the public key, complete the following steps:

#. Download the SBOM public key:

   .. code-block:: console

      curl -O https://raw.githubusercontent.com/nrfconnect/sdk-nrf/refs/tags/v3.4.3/scripts/west_commands/sbom/sbom-key.pub

#. Unzip the SBOM archive:

   .. code-block:: console

      unzip sbom-v3.4.3.zip

#. Verify the SBOM:

   .. code-block:: console

      west ncs-sbom --verify-spdx ./ncs-sbom-v3.4.3.spdx --verify-key ./sbom-key.pub

To generate an SBOM for your own application, use the :ref:`west_sbom` script.

IDE and tool support
********************

`nRF Connect extension for Visual Studio Code <nRF Connect for Visual Studio Code_>`_ is the recommended IDE for |NCS| v3.4.3.
See the :ref:`installation` section for more information about supported operating systems and toolchain.

Supported modem firmware
************************

See the following documentation for an overview of which modem firmware versions have been tested with this version of the |NCS|:

* `Modem firmware compatibility matrix for the nRF9151 SoC`_
* `Modem firmware compatibility matrix for the nRF9160 SoC`_

Use the latest version of the `Programmer app`_ of `nRF Connect for Desktop`_ to update the modem firmware.
See `Programming nRF91 Series DK firmware`_ for instructions.

Modem-related libraries and versions
====================================

.. list-table:: Modem-related libraries and versions
   :widths: 15 10
   :header-rows: 1

   * - Library name
     - Version information
   * - Modem library
     - `Changelog <Modem library changelog for v3.4.3_>`_
   * - LwM2M carrier library
     - `Changelog <LwM2M carrier library changelog for v3.4.3_>`_

Known issues
************

Known issues are only tracked for the latest official release.
See `known issues for nRF Connect SDK v3.4.3`_ for the list of issues valid for the latest release.

.. _ncs_release_notes_343_changelog:

Changelog
*********

The following sections provide detailed lists of changes by component.

Board support
=============

* Updated the devicetree flash partition layout on the ``nrf54lm20dongle/nrf54lm20b/cpuapp`` board target.
  The firmware loader partition (``slot1_partition``) size increased to 164 KB at the cost of shrinking the application partition (``slot0_partition``) to 1784 KB, which now starts at ``0x2f000`` instead of ``0x23000``.

Bootloaders and DFU
===================

* Added the :ref:`ug_fw_update_test_confirm` documentation page that describes the upload-test-confirm DFU scheme.
* Fixed an issue where the signing script failed when an updatable MCUboot image was encrypted with AES-256, because the ``--rom-fixed`` and ``--load-addr`` flags were used together in the :file:`imgtool.py` call.

Security
========

Mbed TLS
--------

* Updated Mbed TLS to v4.1.2 (from v4.1.1) and TF-PSA-Crypto to v1.1.2 (from v1.1.1).
  For more information, see the upstream `Mbed TLS 4.1.2 release notes`_ and `TF-PSA-Crypto 1.1.2 release notes`_.

Trusted Firmware-M (TF-M)
-------------------------

* Removed the "TF-M: Platform security architecture test" documentation page from the sample documentation section.
  The test is still available as a standalone test in the :file:`tests/tfm/tfm_psa_test` directory.

Samples
=======

This section provides detailed lists of changes by :ref:`sample <samples>`.

Bluetooth Fast Pair samples
---------------------------

* :ref:`fast_pair_locator_tag` sample:

  * Updated the testing steps and screenshots in the sample documentation to reflect the new FHN provisioning flow in the `Find Hub app`_.

Trusted Firmware-M (TF-M) samples
---------------------------------

* :ref:`tfm_secure_peripheral_partition` sample:

  * Added support for the ``nrf7120dk/nrf7120/cpuapp/ns`` board target to the Twister configuration.

Libraries
=========

This section provides detailed lists of changes by :ref:`library <libraries>`.

DFU libraries
-------------

* :ref:`lib_dfu_target` library:

  * Updated the library to clear the last page of the flash area when scheduling an update, in case the page contains leftover data from a previous operation.

Scripts
=======

This section provides detailed lists of changes by :ref:`script <scripts>`.

* :ref:`west_sbom` script:

  * Added:

    * The ``--package-download-format`` option to control the SPDX PackageDownloadLocation format.
    * The ``--input-dir`` option to the :ref:`west ncs-sbom <west_sbom>` command.
      It recursively adds all files in the given directory to the report, equivalent to ``--input-files DIR/**/*``.
    * The ``--spdx-version`` option to generate SPDX 3.0 (JSON-LD) reports.
      The default remains SPDX 2.3.
    * Package dependency relationships collected from Ninja build inputs and GNU linker maps, including those from nested GN and CMake builds, in both SPDX output formats.
    * The ``--sign-key`` option to sign the SPDX report with a cosign or PEM private key file.
      The command writes a Sigstore bundle next to each generated report, appending ``.sigstore.json`` to the report file name, which `Sigstore cosign`_ can also verify.
      Signing is private.
      No signature, report digest, or signing identity is sent to the public Sigstore services.
    * The ``--public-key-out`` option to export the public key of the signing key.
    * The ``--verify-spdx`` and ``--verify-key`` options to verify signed SPDX reports.
    * The ``reuse`` detector for extracting licenses and copyright notices using the `REUSE tool`_, enabled by default.
      The reports now include copyright text for files that also have an SPDX license tag.
      The detector also reads the licenses from :file:`.license` files and :file:`REUSE.toml`.

  * Updated:

    * The SPDX output format from ``SPDX-2.2`` to ``SPDX-2.3``.
    * The ScanCode Toolkit detector to support macOS on ARM64 and Linux aarch64.

Integrations
============

This section provides detailed lists of changes by :ref:`integration <integrations>`.

Memfault integration
--------------------

* Updated Memfault to version 1.47.0.
  See the `Memfault firmware SDK changelog`_ for details.

MCUboot
=======

The MCUboot fork in |NCS| (``sdk-mcuboot``) contains all commits from the upstream MCUboot repository up to and including ``8d14eebfe0b7402ebdf77ce1b99ba1a3793670e9``, with some |NCS| specific additions.

The code for integrating MCUboot into |NCS| is located in the :file:`ncs/nrf/modules/mcuboot` folder.

The following list summarizes both the main changes inherited from upstream MCUboot and the main changes applied to the |NCS| specific additions:

* Fixed:

  * An issue where MCUboot attempted to set up an encryption key during a swap when the image was invalid or could not be encrypted, such as an nRF Secure Immutable Bootloader (NSIB) S0/S1 image.
  * An issue with image dependency parsing on the nRF5340 SoC.
  * An issue with image decompression compatibility between projects that use the devicetree partition setup and earlier projects that use the Partition Manager setup.

Zephyr
======

The Zephyr fork in |NCS| (``sdk-zephyr``) contains all commits from the upstream Zephyr repository up to and including ``dccb09599635bdff17633fa7e9dab014b91dce90`` (Zephyr v4.4.2), with some |NCS| specific additions.

For the list of upstream Zephyr commits (not including cherry-picked commits) incorporated into |NCS| since v3.4.0, run the following command from the :file:`ncs/zephyr` repository (after running ``west update``):

.. code-block:: none

   git log --oneline dccb095996 ^684c9e8f32

For the list of |NCS| specific commits added since v3.4.0, including commits cherry-picked from upstream, run:

.. code-block:: none

   git log --oneline --cherry-pick --right-only ncs-v3.4.0...manifest-rev ^dccb095996

Additions specific to |NCS|
---------------------------

* Fixed an issue where the GRTC settings for nrfx were not applied according to Kconfig.
  When one of the :kconfig:option:`CONFIG_NRF_GRTC_TIMER_AUTO_KEEP_ALIVE`, :kconfig:option:`CONFIG_NRF_GRTC_START_SYSCOUNTER`, :kconfig:option:`CONFIG_NRF_GRTC_TIMER_STOP_AT_UNINIT`, or :kconfig:option:`CONFIG_NRF_GRTC_TIMER_CLEAR_AT_UNINIT` Kconfig options was disabled, the default nrfx configuration was used instead.
  As a result, the corresponding behavior could still be enabled.
  For example, the GRTC counter could be cleared when the GRTC driver was uninitialized.

Documentation
=============

* Updated:

  * The :ref:`software_maturity_security_features_psa` section on the :ref:`software_maturity` page by changing the support level of the :ref:`nrf_oberon <crypto_drivers_oberon>` driver on the nRF54LS05A SoC from experimental to supported.
  * The :ref:`ug_crypto_supported_features` page by moving the ``CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_*`` and ``CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_*`` configuration options from the :ref:`ug_crypto_supported_features_key_types` section to the :ref:`ug_crypto_supported_features_key_size` section under the new :ref:`ug_crypto_supported_features_ml_dsa_key_sizes` and :ref:`ug_crypto_supported_features_ml_kem_key_sizes` subsections.
  * The :ref:`ug_nrf54h20_gs` page by requiring the latest version of the ``nrfutil trace`` command instead of version 4.4.0.
  * The :ref:`ug_nrf54h20_logging` page by removing the ``--stdout`` option from the ``nrfutil trace stm`` command example, because the latest version of the ``nrfutil trace`` command no longer supports it, and by describing how to save the output to a file.
