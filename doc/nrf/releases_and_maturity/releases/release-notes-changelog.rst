:orphan:

.. _ncs_release_notes_changelog:

Changelog for |NCS| v3.4.99
###########################

.. contents::
   :local:
   :depth: 2

This changelog reflects the most relevant changes from the latest official release.

.. HOWTO

   When adding a new PR, decide whether it needs an entry in the changelog.
   If it does, update this page.
   Add the sections you need, as only a handful of sections are kept when the changelog is cleaned.
   The "Protocols" section serves as a highlight section for all protocol-related changes, including those made to samples, libraries, and other components that implement or support protocol functionality.

Known issues
************

Known issues are only tracked for the latest official release.
See `known issues for nRF Connect SDK v3.4.0`_ for the list of issues valid for the latest release.

Changelog
*********

The following sections provide detailed lists of changes by component.

IDE, OS, and tool support
=========================

|no_changes_yet_note|

Board support
=============

|no_changes_yet_note|

Build and configuration system
==============================

|no_changes_yet_note|

Bootloaders and DFU
===================

* Added:

  * The :ref:`ug_fw_update_test_confirm` documentation page that describes the upload-test-confirm DFU scheme.

* Fixed:

  * MCUboot low and medium FIH profiles failing to compile because of incorrectly used FIH types.

Developing with nRF91 Series
============================

|no_changes_yet_note|

Developing with nRF70 Series
============================

|no_changes_yet_note|

Developing with nRF54L Series
=============================

|no_changes_yet_note|

Developing with nRF54H Series
=============================

|no_changes_yet_note|

Developing with nRF53 Series
============================

|no_changes_yet_note|

Developing with nRF52 Series
============================

|no_changes_yet_note|

Developing with Thingy:91 X
===========================

|no_changes_yet_note|

Developing with Thingy:91
=========================

|no_changes_yet_note|

Developing with Thingy:53
=========================

|no_changes_yet_note|

Developing with PMICs
=====================

|no_changes_yet_note|

Developing with Front-End Modules
=================================

|no_changes_yet_note|

Developing with custom boards
=============================

|no_changes_yet_note|

Security
========

|no_changes_yet_note|

Mbed TLS
--------

|no_changes_yet_note|

Trusted Firmware-M (TF-M)
-------------------------

* Removed the "TF-M: Platform security architecture test" documentation page from the sample documentation section.
  The test is still available as a standalone test in the :file:`tests/tfm/tfm_psa_test` directory.

Protocols
=========

This section provides detailed lists of changes by :ref:`protocol <protocols>`.
See `Samples`_ for lists of changes for the protocol-related samples.

Bluetooth® LE
-------------

|no_changes_yet_note|

Bluetooth Mesh
--------------

|no_changes_yet_note|

DECT NR+
--------

|no_changes_yet_note|

Enhanced ShockBurst (ESB)
-------------------------

|no_changes_yet_note|

Gazell
------

|no_changes_yet_note|

Matter
------

|no_changes_yet_note|

Matter fork
+++++++++++

|no_changes_yet_note|

nRF IEEE 802.15.4 radio driver
------------------------------

|no_changes_yet_note|

Thread
------

|no_changes_yet_note|

Wi-Fi®
------

|no_changes_yet_note|

Applications
============

This section provides detailed lists of changes by :ref:`application <applications>`.

Connectivity bridge
-------------------

|no_changes_yet_note|

High-Performance Framework (HPF)
--------------------------------

|no_changes_yet_note|

IPC radio firmware
------------------

|no_changes_yet_note|

Matter bridge
-------------

|no_changes_yet_note|

nRF Audio (formerly nRF5340 Audio)
----------------------------------

|no_changes_yet_note|

nRF Desktop
-----------

|no_changes_yet_note|

nRF Machine Learning (Edge Impulse)
-----------------------------------

|no_changes_yet_note|

Thingy:53: Matter weather station
---------------------------------

|no_changes_yet_note|

Installer (MCUboot Firmware Loader installer)
---------------------------------------------

|no_changes_yet_note|

Samples
=======

This section provides detailed lists of changes by :ref:`sample <samples>`.

Bluetooth samples
-----------------

|no_changes_yet_note|

Bluetooth Mesh samples
----------------------

|no_changes_yet_note|

Bluetooth Fast Pair samples
---------------------------

|no_changes_yet_note|

Cellular samples
----------------

|no_changes_yet_note|

Cryptography samples
--------------------

|no_changes_yet_note|

Debug samples
-------------

|no_changes_yet_note|

DFU samples
-----------

|no_changes_yet_note|

DECT NR+ samples
----------------

|no_changes_yet_note|

Edge Impulse samples
--------------------

|no_changes_yet_note|

Enhanced ShockBurst samples
---------------------------

|no_changes_yet_note|

Gazell samples
--------------

|no_changes_yet_note|

|ISE| samples
-------------

|no_changes_yet_note|

Keys samples
------------

|no_changes_yet_note|

Matter samples
--------------

|no_changes_yet_note|

Networking samples
------------------

|no_changes_yet_note|

NFC samples
-----------

|no_changes_yet_note|

nRF5340 samples
---------------

|no_changes_yet_note|

Peripheral samples
------------------

|no_changes_yet_note|

PMIC samples
------------

|no_changes_yet_note|

Protocol serialization samples
------------------------------

|no_changes_yet_note|

SDFW samples
------------

|no_changes_yet_note|

Sensor samples
--------------

|no_changes_yet_note|

SUIT samples
------------

|no_changes_yet_note|

Trusted Firmware-M (TF-M) samples
---------------------------------

* :ref:`tfm_secure_peripheral_partition` sample:

  * Added support for the ``nrf7120dk/nrf7120/cpuapp/ns`` board target to the Twister configuration.

Thread samples
--------------

|no_changes_yet_note|

Wi-Fi samples
-------------

|no_changes_yet_note|

Other samples
-------------

|no_changes_yet_note|

Drivers
=======

This section provides detailed lists of changes by :ref:`driver <drivers>`.

|no_changes_yet_note|

Wi-Fi drivers
-------------

|no_changes_yet_note|

Flash drivers
-------------

|no_changes_yet_note|

Libraries
=========

This section provides detailed lists of changes by :ref:`library <libraries>`.

Binary libraries
----------------

|no_changes_yet_note|

Bluetooth libraries and services
--------------------------------

|no_changes_yet_note|

Common Application Framework
----------------------------

|no_changes_yet_note|

Debug libraries
---------------

|no_changes_yet_note|

DFU libraries
-------------

* :ref:`lib_dfu_target` library:

  * Updated the library to clear the last page of the flash area when scheduling an update, in case the page contains leftover data from a previous operation.

Gazell libraries
----------------

|no_changes_yet_note|

Modem libraries
---------------

|no_changes_yet_note|

Multiprotocol Service Layer libraries
-------------------------------------

|no_changes_yet_note|

Libraries for networking
------------------------

|no_changes_yet_note|

Libraries for NFC
-----------------

|no_changes_yet_note|

nRF RPC libraries
-----------------

|no_changes_yet_note|

Other libraries
---------------

|no_changes_yet_note|

Shell libraries
---------------

|no_changes_yet_note|

sdk-nrfxlib
-----------

See the changelog for each library in the :doc:`nrfxlib documentation <nrfxlib:README>` for additional information.

Scripts
=======

This section provides detailed lists of changes by :ref:`script <scripts>`.

* :ref:`west_sbom` script:

* Added:

  * ``--package-download-format`` option to control the SPDX PackageDownloadLocation format.
  * ``--input-dir`` option to the :ref:`west ncs-sbom <west_sbom>` command.
    It recursively adds all files in the given directory to the report, equivalent to ``--input-files DIR/**/*``.
  * ``--spdx-version`` option to generate SPDX 3.0 (JSON-LD) reports.
    The default remains SPDX 2.3.
  * Package dependency relationships collected from Ninja build inputs and GNU linker maps, including those from nested GN and CMake builds, in both SPDX output formats.
  * ``--sign-key`` option to sign the SPDX report with a cosign or PEM private key file.
    The command writes a Sigstore bundle next to each generated report, appending ``.sigstore.json`` to the report file name, which `Sigstore cosign`_ can also verify.
    Signing is private.
    No signature, report digest, or signing identity is sent to the public Sigstore services.
  * ``--public-key-out`` option to export the public key of the signing key.
  * ``--verify-spdx`` and ``--verify-key`` options to verify signed SPDX reports.
  * The ``reuse`` detector for extracting licenses and copyright notices using the `REUSE tool`_, enabled by default.
    The reports now include copyright text for files that also have an SPDX license tag.
    The detector also reads the licenses from :file:`.license` files and :file:`REUSE.toml`.

* Updated:

  * The SPDX output format from ``SPDX-2.2`` to ``SPDX-2.3``.
  * The ScanCode Toolkit detector to support macOS on ARM64 and Linux aarch64.

Integrations
============

This section provides detailed lists of changes by :ref:`integration <integrations>`.

Google Fast Pair integration
----------------------------

|no_changes_yet_note|

Edge Impulse integration
------------------------

|no_changes_yet_note|

Memfault integration
--------------------

* Updated Memfault to version 1.47.0.
  See the `Memfault firmware SDK changelog`_ for details.

AVSystem integration
--------------------

|no_changes_yet_note|

nRF Cloud integration
---------------------

|no_changes_yet_note|

CoreMark integration
--------------------

|no_changes_yet_note|

DULT integration
----------------

|no_changes_yet_note|

MCUboot
=======

The MCUboot fork in |NCS| (``sdk-mcuboot``) contains all commits from the upstream MCUboot repository up to and including ``8d14eebfe0b7402ebdf77ce1b99ba1a3793670e9``, with some |NCS| specific additions.

The code for integrating MCUboot into |NCS| is located in the :file:`ncs/nrf/modules/mcuboot` folder.

The following list summarizes both the main changes inherited from upstream MCUboot and the main changes applied to the |NCS| specific additions:

|no_changes_yet_note|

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

zcbor
=====

|no_changes_yet_note|

Documentation
=============

* Updated:

  * The :ref:`software_maturity_security_features_psa` section on the :ref:`software_maturity` page by changing the support level of the :ref:`nrf_oberon <crypto_drivers_oberon>` driver on the nRF54LS05A SoC from experimental to supported.
  * The :ref:`ug_crypto_supported_features` page by moving the ``CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_*`` and ``CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_*`` configuration options from the :ref:`ug_crypto_supported_features_key_types` section to the :ref:`ug_crypto_supported_features_key_size` section under the new :ref:`ug_crypto_supported_features_ml_dsa_key_sizes` and :ref:`ug_crypto_supported_features_ml_kem_key_sizes` subsections.
  * The :ref:`ug_nrf54h20_gs` page by requiring the latest version of the ``nrfutil trace`` command instead of version 4.4.0.
  * The :ref:`ug_nrf54h20_logging` page by removing the ``--stdout`` option from the ``nrfutil trace stm`` command example, because the latest version of the ``nrfutil trace`` command no longer supports it, and by describing how to save the output to a file.
