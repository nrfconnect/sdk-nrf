.. _ncs_release_notes_changelog:

Changelog for |NCS| v3.4.99
###########################

.. contents::
   :local:
   :depth: 2

The most relevant changes that are present on the main branch of the |NCS|, as compared to the latest official release, are tracked in this file.

.. note::
   This file is a work in progress and might not cover all relevant changes.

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

* Updated:

  * The required `SEGGER J-Link`_ version to v9.82.
  * Documentation build requirements to replace ``m2r2`` with ``myst-parser``.
    See the :ref:`Requirements reference <requirements>` page for the updated tool list.

Board support
=============

* Added support for the :zephyr:board:`nrf93m1dk`, including a Zephyr cellular modem driver for the nRF93M1 Cat-1 bis LTE module.
  The board uses the nRF93M1 module with the nRF54L15 as the host MCU.

* Updated the devicetree flash partition layout on the ``nrf54lm20dongle/nrf54lm20b/cpuapp`` board target.
  The firmware loader partition (``slot1_partition``) size increased to 164 KB at the cost of shrinking the application partition (``slot0_partition``) to 1784 KB, which now starts at ``0x2f000`` instead of ``0x23000``.

Build and configuration system
==============================

* Removed Partition Manager, which was deprecated in the |NCS| v3.3.0.
  All boards and applications must now use DTS partitioning.
  For details about porting from |NCS| 3.3, see the :ref:`migration_partitions` page.

Bootloaders and DFU
===================

* Added:

  * The hidden :kconfig:option:`CONFIG_NCS_MCUBOOT_ENCRYPTION_HMAC_SHA256` Kconfig option to select HMAC-SHA256 with X25519 for compatibility with existing projects that use it.
    The option is hidden and requires the addition of a Kconfig override in your project.
    This is intentional as HMAC-SHA512 is recommended over HMAC-SHA256.
  * The :ref:`ug_bootloader_nrf54l_memory_protection` documentation page explaining the memory protection features of the bootloader on the nRF54L Series.
  * Support for the application core of the nRF54LS05A SoC to MCUboot and secure boot sysbuild, including the secure boot locking and immutable region handling features aligned with the nRF54LS05B SoC.
  * The :ref:`mcuboot_on_nrf54l_series` documentation page that summarizes MCUboot feature support across the nRF54L SoC series.
  * The ``IMAGE_TLV_INSTALLER_IMAGE`` (``0xA0``) TLV to identify firmware loader installer images.
  * The :ref:`ug_fw_update_test_confirm` documentation page that describes the upload-test-confirm DFU scheme.
  * The :kconfig:option:`SB_CONFIG_SECURE_BOOT_SIGNATURE_ED25519_DIGEST` sysbuild Kconfig option for the nRF54L Series devices, which makes |NSIB| verify Ed25519 signatures over the SHA-512 digest of the image to support digest-only signers, such as KMS services.
    The signature format is fixed once |NSIB| is provisioned.
    The default Ed25519 configuration is unchanged.
  * The :kconfig:option:`SB_CONFIG_NCS_MCUBOOT_BL_MPC` sysbuild Kconfig option to lock MPC protection of the MCUboot slots, the storage partition, and the FICR, UICR, and SICR before MCUboot boots the application on the nRF54L Series.
    The option requires boot requests in retained RAM or in an internal flash partition.
    See :ref:`ug_bootloader_nrf54l_memory_protection_mpc` for details.

* Updated:

  * MCUboot to feed the watchdog more aggressively during the following time-consuming operations, to prevent a watchdog timeout:

    * Full slot erase procedures.
    * Swap-move algorithm in the move sectors up loop and in the sectors swap loop.
    * Image hash calculation procedure in the hash calculation loop.

  * The default crypto backend for ECDSA-P256 on the nRF54L Series from TinyCrypt to nRF Security.
  * MCUboot to clear the retention boot request area at boot if its prefix or checksum is invalid, for example after power-on.

* Fixed:

  * An issue where MCUboot and the application could not clear the boot request area of the flash backend on the nRF54L Series, because the RRAM driver erases only whole 4 KB pages.
  * MCUboot build failure with image encryption when the ECDSA P-256 signature was enabled on devices based on SoCs with the CryptoCell 310 peripheral, such as the nRF52840 SoC and the nRF9160 SiP.
    These configurations now use PSA Crypto instead of the CC310 backend, which supports only signature verification.
  * MCUboot serial recovery issue on the nRF5340 SoC where the direct upload of the network core image failed when MCUboot was configured for single-slot mode (``CONFIG_SINGLE_APPLICATION_SLOT``).
  * An issue with signing MCUboot direct-XIP variant images where sysbuild used the Zephyr signing path instead of the |NCS| signing script for the secondary slot image.
    The signed variant images could miss |NCS|-specific image metadata, such as the security counter or the ROM-fixed flag.
    As a result, MCUboot could reject the secondary slot image unexpectedly.
  * Potential out-of-bounds access in application's SMP by validating image and slot indexes before use, returning safe fallback values for invalid inputs.
  * MCUboot low and medium FIH profiles failing to compile because of incorrectly used FIH types.
  * Signing of :ref:`DFU extra images <lib_dfu_extra>` when the default image is built with TF-M.
    The extra images were signed with the :kconfig:option:`CONFIG_ROM_START_OFFSET` value of the default image as the header size.
    This value is ``0`` for a non-secure board target, and imgtool refused to sign the images.
    They now use the same MCUboot header size as the default image.
  * Sysbuild-assigned MCUboot image IDs of :ref:`DFU extra images <lib_dfu_extra>` when the :kconfig:option:`SB_CONFIG_SECURE_BOOT_APPCORE` Kconfig option is enabled.
    The extra images were assigned IDs after the MCUboot update image pair of the first-stage bootloader.
    MCUboot expects this pair at the last image index, and the build failed.
    The extra images now get their IDs before that pair.
    See :ref:`sysbuild_assigned_images_ids` for the assignment order.

* Removed:

  * Support for Device Firmware Update (DFU) of the nRF70 Series firmware patch, together with the ``SB_CONFIG_DFU_MULTI_IMAGE_PACKAGE_WIFI_FW_PATCH``, ``SB_CONFIG_DFU_ZIP_WIFI_FW_PATCH``, and ``CONFIG_NRF_WIFI_FW_PATCH_DFU`` Kconfig options.
    See the :ref:`migration_3.5` page for details.
  * The ``CONFIG_MCUMGR_GRP_OS_REBOOT_BT`` Kconfig option and the MCUmgr OS management reset hook that disabled Bluetooth and MPSL before a reboot on the nRF54L Series devices.
    The option is no longer needed, because the :c:func:`sys_reboot` function masks zero latency interrupts before it stops the system timer.
    See the :ref:`migration_3.5` page for how to keep application reset callbacks enabled.

Developing with nRF91 Series
============================

|no_changes_yet_note|

Developing with nRF93M1
=======================

* Added the :ref:`ug_nrf93m1` documentation.

Developing with nRF70 Series
============================

|no_changes_yet_note|

Developing with nRF71 Series
============================

* Added the :ref:`ug_nrf71` documentation.

Developing with nRF54L Series
=============================

* Added the :kconfig:option:`CONFIG_SB_CRACEN_KMU_INVALIDATE_PROTECTED_RAM_SLOTS` sysbuild Kconfig option to populate the Key Management Unit (KMU) slots for invalidation of the CRACEN-protected RAM using nrfutil.
  This option requires ``nrfutil device`` version 2.15.4 or later to work.
  When enabled, the :kconfig:option:`CONFIG_CRACEN_PROVISION_PROT_RAM_INV_SLOTS_ON_INIT` and :kconfig:option:`CONFIG_CRACEN_PROVISION_PROT_RAM_INV_SLOTS_WITH_IMPORT` Kconfig options become unavailable, as they implement the same feature through alternative provisioning paths.

Developing with nRF54H Series
=============================

* Updated:

  * The :ref:`ug_nrf54h20_ironside_se_snapshot` page with the following information:

    * Support for the snapshot services only on nRF54H20B devices.
    * Instructions for configuring snapshot in one-time programmable (OTP) memory.
    * The list of predefined snapshot regions.

  * The nRF54H20 IronSide SE binaries to v23.8.3+36.
    For the list of changes, see the :ref:`abi_compatibility_ise_changelog`.

* Fixed an issue where the output of a PSA Crypto call through IronSide SE could be partly overwritten with stale data from the D-cache.
  This happened when an output buffer shared a D-cache line with a variable that the application wrote during the call.
  Output buffers that do not start and end on a D-cache line boundary are now copied through the bounce buffer heap (:kconfig:option:`CONFIG_PSA_SSF_CRYPTO_CLIENT_OUT_HEAP_SIZE`).
  An output buffer that does not fit in the heap is used in place as before and a warning is logged.
  Align such output buffers to :kconfig:option:`CONFIG_DCACHE_LINE_SIZE` and make their size a multiple of it.

Developing with nRF53 Series
============================

* Added a workaround for anomaly 166 on the nRF5340 devices and the :kconfig:option:`CONFIG_SOC_NRF53_ANOMALY_166_WORKAROUND` Kconfig option, which allows enabling the workaround.
  You can use the option also in builds with TF-M.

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

* Added support for TX/RX bypass for the SKY66409-11 FEM on the nRF54L Series devices.

* Removed:

  * Support for the nRF2220 Front-End Module (FEM).
  * Support for the nRF52 Series devices.

Developing with custom boards
=============================

|no_changes_yet_note|

Security
========

* Added:

  * The :kconfig:option:`CONFIG_TFM_LOG_NS_MEMORY_LAYOUT` Kconfig option, which allows printing the configuration of the Secure Attribution Unit (SAU) and the Memory Protection Controller (MPC) during the initialization of TF-M on the nRF54L Series devices.
    See also :ref:`ug_tfm_logging` for more information.
  * Support for the SHAKE-128 and SHAKE-256 eXtendable Output Functions (XOF) in the CRACEN driver.
  * Support for signature generation and verification with the ML-DSA-44, ML-DSA-65, and ML-DSA-87 algorithms when using the CRACEN driver.
  * Support for key encapsulation and decapsulation with ML-KEM-512, ML-KEM-768, and ML-KEM-1024 when using the CRACEN driver.
  * Support for the SHAKE128/256 hash algorithm in the CRACEN driver on the nRF54L Series devices.
  * Support for the AES-CCM* no tag cipher mode in the CRACEN driver.
    The :ref:`Supported cryptographic operations in the nRF Connect SDK <ug_crypto_supported_features_cipher_modes>` page has been updated accordingly.
  * Support for storing AES-CCM* keys in the KMU, including keys with the ``PSA_ALG_CCM_STAR_ANY_TAG`` wildcard policy.
  * Support for the Zigbee AES-MMO hash algorithm in the CRACEN driver on the nRF54L Series devices.
    Enable it with the :kconfig:option:`CONFIG_PSA_WANT_ALG_AES_MMO_ZIGBEE` Kconfig option.

* Updated:

  * Oberon PSA Crypto from v2.0.0 to v2.1.0.
    The new version has minor updates in internal APIs, restructures the directory hierarchy, and improves native support for built-in keys.
  * nrf_cc3xx_platform and nrf_cc3xx_mbedcrypto libraries to version v0.9.23.
    Improved PSA driver error reporting and fixed an issue that caused incorrect authentication tag generation in GCM when multiple calls to :c:func:`psa_aead_update_ad` were made.
  * The :ref:`CRACEN <crypto_drivers_cracen>` driver:

    * SPAKE2+ now includes the length of an empty context in the transcript, as specified in RFC 9383.
    * RSA keys with data after the key, or with malformed CRT values, are now rejected at import and when used.
    * ML-KEM encapsulation keys are now checked at import.
    * Signing and verifying with ECDSA and HashML-DSA now return ``PSA_ERROR_INVALID_ARGUMENT`` for a hash that is shorter than the output of the algorithm's hash.
    * RSA decryption now returns ``PSA_ERROR_INVALID_PADDING`` for an invalid padding.

* Fixed:

  * The following issues in the :ref:`CRACEN <crypto_drivers_cracen>` driver:

    * PBKDF2-AES-CMAC-PRF-128 failed for passwords that were not 16 bytes long.
    * SP 800-108 counter mode with HMAC failed for ``PSA_KEY_TYPE_DERIVE`` secrets and for secrets passed as bytes.
    * RSA-PSS verification with ``PSA_ALG_RSA_PSS_ANY_SALT`` rejected signatures with a salt size other than the hash length.
    * WPA3-SAE failed with the ``PSA_PAKE_ROLE_NONE`` role.
    * A failed key import into the KMU left the KMU slots in use.
    * Unwrapping an ECC key gave the wrong key size.
    * Verifying an Ed448 signature with an Ed448 key pair failed.

  * Issues with incorrect support status of the CRACEN driver on the :ref:`ug_crypto_supported_features` page:

    * RSA key pair derivation and SRP and SPAKE2+ key pair generation are now correctly listed as not supported.
    * 192-bit AES keys are now correctly listed as not supported on the nRF54LC10A SoC.
    * The limitations of SRP password hashing and RSA key unwrapping are now documented.

  * The :kconfig:option:`CONFIG_MBEDTLS_X509_REMOVE_INFO` Kconfig option, which had no effect.
    It now defaults to ``n``.
  * The following Kconfig options, which were not passed to the PSA Crypto core:

    * :kconfig:option:`CONFIG_PSA_WANT_ALG_XCHACHA20_POLY1305`
    * :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XCHACHA20`
    * :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128_256`
    * :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_192`
    * :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_256`
    * :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256_192`
    * :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_LMS_PUBLIC_KEY`
    * :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_HSS_PUBLIC_KEY`
    * :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_PUBLIC_KEY`
    * :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_MT_PUBLIC_KEY`

* Removed:

  * The following Kconfig options, which had no effect:

    * ``CONFIG_MBEDTLS_SSL_EXPORT_KEYS``
    * ``CONFIG_MBEDTLS_X509_CHECK_KEY_USAGE``
    * ``CONFIG_MBEDTLS_X509_CHECK_EXTENDED_KEY_USAGE``
    * ``CONFIG_MBEDTLS_SSL_DTLS_BADMAC_LIMIT``
    * ``CONFIG_PSA_WANT_ALG_CHACHA20``
    * ``CONFIG_PSA_WANT_ECC_SECT_R1_233``, ``CONFIG_PSA_WANT_ECC_SECT_R1_283``, ``CONFIG_PSA_WANT_ECC_SECT_R1_409``, and ``CONFIG_PSA_WANT_ECC_SECT_R1_571``
    * ``CONFIG_PSA_WANT_KEY_TYPE_PEPPER``

  * The ``CONFIG_PSA_WANT_ALG_ECDSA_ANY`` Kconfig option.
    Use the :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDSA` Kconfig option instead, which also enables ``PSA_ALG_ECDSA_ANY``.

Security libraries
------------------

|no_changes_yet_note|

* :ref:`trusted_storage_readme` library:

  * Added the deprecation note in the library documentation.
    The library is replaced by the :ref:`Secure Storage subsystem <secure_storage>` (:kconfig:option:`CONFIG_SECURE_STORAGE`).

Mbed TLS
--------

* Updated Mbed TLS to v4.1.2 (from v4.1.0) and TF-PSA-Crypto to v1.1.2 (from v1.1.0).
  For more information, see the following pages in the upstream repositories:

  * `Mbed TLS 4.1.1 release notes`_
  * `Mbed TLS 4.1.2 release notes`_
  * `TF-PSA-Crypto 1.1.1 release notes`_
  * `TF-PSA-Crypto 1.1.2 release notes`_

Trusted Firmware-M (TF-M)
-------------------------

* Updated TF-M to v2.3.1 (from v2.3.0).
  For more information, see the upstream `TF-M 2.3.1 release notes`_.
* Removed the "TF-M: Platform security architecture test" documentation page from the sample documentation section.
  The test is still available as a standalone test in the :file:`tests/tfm/tfm_psa_test` directory.

Protocols
=========

This section provides detailed lists of changes by :ref:`protocol <protocols>`.
See `Samples`_ for lists of changes for the protocol-related samples.

Bluetooth® LE
-------------

* Added:

  * The :kconfig:option:`CONFIG_BT_HCI_SUPPORT_DEPRECATED_COMMANDS` Kconfig option to support deprecated HCI commands.
    The option is disabled by default, and enabling it might cause deprecation warnings or errors during compilation.
  * Support for Channel Classification in the SoftDevice Controller through the :kconfig:option:`CONFIG_BT_CTLR_CHANNEL_CLASSIFICATION` Kconfig option.
  * Support for Decision Based Advertising Filtering in the SoftDevice Controller through the :kconfig:option:`CONFIG_BT_CTLR_DECISION_BASED_ADV_FILTERING` Kconfig option.
  * Support for a vendor-specific minimum connection event length mode.
  * The :kconfig:option:`CONFIG_BT_CTLR_SDC_MIN_CONN_EVENT_LENGTH_MODE_DEFAULT` Kconfig option to set the minimum connection event length mode on boot.
  * Support for the channel index in advertising reports for legacy advertising PDUs in the SoftDevice Controller through the :kconfig:option:`CONFIG_BT_CTLR_SDC_CHAN_IDX_IN_ADV_REPORT` Kconfig option.
    The host exposes the channel index in the :c:member:`bt_le_scan_recv_info.chan_idx` field when the :kconfig:option:`CONFIG_BT_HCI_ADV_REPORT_CHAN_IDX` Kconfig option is enabled.
  * Support for Unified Test Protocol (UTP) over HCI in the SoftDevice Controller through the :kconfig:option:`CONFIG_BT_CTLR_SDC_UTP_HCI` Kconfig option.
    The size of the UTP over HCI buffers is set by the :kconfig:option:`CONFIG_BT_CTLR_SDC_UTP_HCI_BUFFER_SIZE` Kconfig option.
  * Support for UTP over the air (OTA) in the SoftDevice Controller through the :kconfig:option:`CONFIG_BT_CTLR_SDC_UTP_OTA` Kconfig option.
    The size of the UTP OTA buffers is set by the :kconfig:option:`CONFIG_BT_CTLR_SDC_UTP_OTA_BUFFER_SIZE` Kconfig option.
  * Support for the Nordic vendor-specific UTP additions in the SoftDevice Controller through the :kconfig:option:`CONFIG_BT_CTLR_SDC_UTP_VS_NORDIC` Kconfig option.
  * Experimental support for extensions to LE Power Control in the SoftDevice Controller through the :kconfig:option:`CONFIG_BT_CTLR_SDC_LE_POWER_CONTROL_EXT` Kconfig option.
    The :c:func:`bt_conn_set_conn_power_control_request_params`, :c:func:`bt_conn_set_tx_power_bounds` and :c:func:`bt_nrf_power_control_rsp_report_enable` host APIs are enabled through the :kconfig:option:`CONFIG_BT_NRF_LE_POWER_CONTROL_EXT` Kconfig option.

* Updated the LE Flushable ACL Data feature, enabled with the :kconfig:option:`CONFIG_BT_CTLR_LE_FLUSHABLE_ACL_DATA` Kconfig option, to :ref:`supported <software_maturity>` from experimental.

* Fixed an issue where including the :file:`include/bluetooth/hci_vs_sdc.h` header in C++ source files caused a build error.

Bluetooth Mesh
--------------

* Added:

  * The :ref:`dfu_conf` guide on how to configure DFU for Bluetooth Mesh samples.
  * Experimental support for Bluetooth Mesh on the nRF54LC10A SoC.
  * Optional node reset by a long button press, enabled using the :kconfig:option:`CONFIG_BT_MESH_DK_PROV_RESET_BUTTON` Kconfig option and intended for manual debugging and testing.

* Removed:

  * The experimental Distance Measurement Server and Distance Measurement Client vendor models, together with the ``CONFIG_BT_MESH_DM_SRV``, ``CONFIG_BT_MESH_DM_CLI``, and ``CONFIG_BT_MESH_SHELL_DM_CLI`` Kconfig options and the related Bluetooth Mesh shell commands.
  * The key importer functionality, together with the ``CONFIG_BT_MESH_KEY_IMPORTER`` and ``CONFIG_BT_MESH_KEY_IMPORTER_PRIO`` Kconfig options.

DECT NR+
--------

* Added:

  * Experimental DECT NR+ RPC (:kconfig:option:`CONFIG_DECT_NR_RPC`): nRF91 keeps the modem and L2 while an external MCU gets a familiar ``dect0`` ``net_if`` over :ref:`nrf_rpc`, leaving more room on the host for your application.
    DECT NR+ L2 and L2 shell integration mirrors IPv6 and link state and supports Connection Manager connect and disconnect and optional remote ``dect`` shell on the client side.
    See :ref:`dect_rpc` for roles and Kconfig options.

  * DECT NR+ L2 Ethernet sink mode for IPv6 bridging over an Ethernet uplink:

    * Delegated ``/96`` prefix and ULA on DECT NR+
    * ND proxy on behalf of associated PT devices
    * Optional DHCPv6 client
    * Upstream routing through the default router link-local address

  * The :kconfig:option:`CONFIG_NET_L2_DECT_IPV6_IFACE_UNICAST_INSTALL` Kconfig option to the DECT NR+ L2, enabled by default, that installs derived ULA and delegated GUA addresses (and their on-link ULA prefixes) on the DECT NR+ interface.
    Disabling it derives the same addresses without installing them (or their on-link ULA prefixes) on the DECT NR+ interface, keeping only the link-local address on the interface.
    This is an enabler for the tethering GW use case.
    A new :c:func:`dect_net_l2_ipv6_off_iface_unicast_get` function lets upper layers read the addresses that are kept off the interface address list.

  * The :kconfig:option:`CONFIG_DECT_MDM_RX_PRIVATE_POOL` Kconfig option to the nRF91 Series DECT modem driver to allocate DECT RX ``net_pkt``/``net_buf`` from a DECT-only pool isolated from the global RX pools, so that RX bursts on another interface (for example, the tethering GW's Ethernet host leg) cannot starve DECT NR+ RX.
    Pool size is tunable through the ``CONFIG_DECT_MDM_RX_PRIVATE_{PKT,BUF}_COUNT`` and ``_BUF_SIZE`` Kconfig options, and pool usage can be printed with the new ``dect_mdm rx_pool`` shell command.

  * The DECT ICMPv6 ping shell library (:kconfig:option:`CONFIG_DECT_ICMP_PING_LIB`), extracted from the :ref:`dect_shell_application` sample's ``ping`` command, that registers the same top-level ``ping`` shell for IPv6 ICMP echo on DECT NR+ interfaces.
    A hidden :kconfig:option:`CONFIG_DECT_NET_LIBS` gate is set automatically when a DECT network library is selected.
    It enables the shared ``subsys/net/lib/dect/`` build, while each library (including ping) still requires its own Kconfig symbol.

* Updated:

  * The shared DECT shell print callback type.
    ``dect_net_l2_shell_print_fns`` was renamed to :c:struct:`dect_net_lib_shell_print_fns` and moved into the :file:`dect_net_lib_shell.h` file for :kconfig:option:`CONFIG_DECT_L2_SHELL_LIB` and :kconfig:option:`CONFIG_DECT_ICMP_PING_LIB`.
  * By improving half-closed association recovery in the nRF91 DECT driver and L2 stack (DLC discard timer, ``RD_NOT_FOUND``, L2 table full).
    The :c:func:`dect_net_l2_child_association_created` function now returns ``int``; check for ``-ENOSPC`` and release the MAC association.
    The :c:struct:`dect_settings` structure is extended with ``DECT_SETTINGS_WRITE_SCOPE_DLC`` write scope and ``rach_conf_resp_win_length`` field.

* Fixed the DLC TX transaction ID wrap on retry and made the cluster RACH response window length configurable through ``dect sett``.

Enhanced ShockBurst (ESB)
-------------------------

|no_changes_yet_note|

Gazell
------

|no_changes_yet_note|

Matter
------

* Moved all Matter samples, shared sample infrastructure, devicetree partition files, and Matter-specific snippets from ``sdk-nrf`` to the separate `Matter add-on <ncs-matter add-on repository_>`_ repository (``ncs-matter``).
  The Matter bridge and Thingy:53 weather station reference applications are also relocated into the add-on.
  See :ref:`migration_sdk_nrf_to_ncs_matter` for the migration guide.

Matter fork
+++++++++++

|no_changes_yet_note|

nRF IEEE 802.15.4 radio driver
------------------------------

|no_changes_yet_note|

Thread
------

* Updated the OpenThread stack to `OpenThread v2026.10.0`_.

* Added support for the alternate short address in the OpenThread radio platform for nRF5 devices (``otPlatRadioSetAlternateShortAddress()``).
  The radio continues to accept frames sent to the previous short address during the child-to-router role transition.
  When the :kconfig:option:`CONFIG_NRF_802154_CALLBACKS_DISPATCHER` Kconfig option is enabled, the radio platform retains the alternate short address in the client configuration and restores when OpenThread reacquires the radio.

* Removed:

  * Support for nRF52 Series devices from Thread in the |NCS|.
    OpenThread cannot be enabled on nRF52 SoCs.
  * The prebuilt OpenThread libraries for the nRF52840 device from :ref:`nrfxlib:nrfxlib`.

Wi-Fi®
------

* Updated:

  * The Connection Manager Wi-Fi connectivity layer to defer the connect request to its dedicated work queue (``wifi_conn_wq``) instead of running it synchronously in the context of the caller of :c:func:`conn_mgr_if_connect()`.
    This allows the stacks of the application, shell, and Connection Manager monitor threads to be reduced, as they no longer need to accommodate the Wi-Fi connect call chain.
  * The default value of the :kconfig:option:`CONFIG_NET_MGMT_EVENT_QUEUE_TIMEOUT` Kconfig option to ``50`` milliseconds when :kconfig:option:`CONFIG_NET_L2_WIFI_SHELL` is enabled to prevent Wi-Fi scan events from being dropped when using slow shell backends.

* Fixed:

  * An issue where the Connection Manager Wi-Fi connectivity layer did not reconnect after the Wi-Fi interface went down and up again, for example, after an RPU recovery.
    The connect request failed because ``wpa_supplicant`` had not yet re-added the interface.
    The connect request is now deferred until ``wpa_supplicant`` manages the interface.
  * A deadlock at boot when an IPv4 or IPv6 address was added before ``wpa_supplicant`` was ready, for example, a static address set with the :kconfig:option:`CONFIG_NET_CONFIG_MY_IPV4_ADDR` Kconfig option.
    The Connection Manager Wi-Fi connectivity layer no longer waits for ``wpa_supplicant`` during its initialization.

Applications
============

This section provides detailed lists of changes by :ref:`application <applications>`.

Connectivity bridge
-------------------

* Fixed an issue on the Thingy:91 X where the CMSIS-DAP interface could not connect to the nRF91 Series SiP.
  The connection failed because the SiP was held in reset while the debug port was enabled.
* Removed support for the Thingy:91.

High-Performance Framework (HPF)
--------------------------------

* Added:

  * Support for the nRF54LC10A SoC.
  * The :kconfig:option:`SB_CONFIG_HPF_MSPI_IPC_NO_COPY` sysbuild Kconfig option that sets the same IPC data passing mode for both the application image and the HPF MSPI image.
  * Validation of the length of the received IPC message in the HPF MSPI application.

IPC radio firmware
------------------

|no_changes_yet_note|

Matter bridge
-------------

* Moved the Matter bridge application to the `Matter add-on <ncs-matter add-on repository_>`_ repository.
  See :ref:`migration_sdk_nrf_to_ncs_matter` for the migration guide.

nRF Audio (formerly nRF5340 Audio)
----------------------------------

* Added:

  * A generalized audio time module that provides a unified interface for retrieving the current time in microseconds across a SoC.
    The module uses the GRTC timer on nRF54L Series devices and the audio sync timer on other devices.
  * Experimental support for the nRF54LM20 SoC in the nRF Audio applications.
    The support is limited to the :ref:`unicast client app <nrf_audio_unicast_client_app>` application with USB as audio source, which can be built for the ``nrf54lm20dk/nrf54lm20a/cpuapp`` board target.
    The support is experimental and not yet fully tested, so it is not recommended for production use.
  * The :term:`Set Identity Resolving Key (SIRK)` glossary entry and the firmware architecture source diagrams in documentation.

* Removed:

  * :file:`prj_release.conf` files from all nRF Audio applications and from the buildprog tool.
    You must now explicitly specify which configurations to include in a release build.
    See :ref:`nrf_audio_app_configuration_select_build` for more information.
  * The :kconfig:option:`CONFIG_BT_BAP_UNICAST_CONFIGURABLE` Kconfig option from the unicast client and server applications.
    This option was not useful because the unicast server range settings overwrite the bitrate configuration.

* Updated:

  * The :file:`audio_datapath.c` to use the new audio rate control API.
  * The local application kconfigs to prefix ``NRF_AUDIO_*``, to signify that they belong to the nRF Audio application.
  * The nRF Audio application documentation to align with the current application structure and user feedback.
    The updates clarify the following topics:

    * Building and programming (device roles, required overlay files, SIRK configuration with links to the Bluetooth CSIP and CSIS specifications)
    * Transport and audio source configuration
    * Headset location (including UICR versus runtime overrides)
    * User interface behavior across supported development kits

  * Button and LED names to match development kit silkscreen labels.

nRF Desktop
-----------

* Deprecated the :ref:`nrf_desktop` application and the :ref:`nrf_desktop_config_channel_script`.
  Development of the HID reference design continues in the `HID Add-on`_.
  The in-tree application and HID configurator remain available in the |NCS| v3.4.x long-term support (LTS) release branch until its removal.

* Added:

  * Support for the ``nrf54lc10dk/nrf54lc10a/cpuapp`` and ``nrf54ls05dk/nrf54ls05a/cpuapp`` board targets.
  * The ``release_fast_pair`` build type for the ``nrf54ls05dk/nrf54ls05a/cpuapp`` and ``nrf54ls05dk/nrf54ls05b/cpuapp`` board targets.
    The configuration acts as a HID mouse with Fast Pair support.
    It uses MCUboot in direct-xip mode with software-based image signature verification.
  * LLPM dongle application configurations for the nRF54LM20 DK (``nrf54lm20dk/nrf54lm20a/cpuapp`` and ``nrf54lm20dk/nrf54lm20b/cpuapp`` board targets).
  * The :kconfig:option:`CONFIG_NCS_MCUBOOT_DISCARDS_HEADER_IN_SECONDARY_MCUBOOT` Kconfig option that allows you to drop the MCUboot image header in secondary MCUboot image update, when the update is installed to a designated slot by MCUboot.
    If the option is off for compatibility, MCUboot cannot update itself with MCUboot that was built with the option enabled.
    The same condition applies to NSIB that cannot boot MCUboot built with the option enabled, as it has been hardcoded to skip the header.
    For NSIB to work with MCUboot built with the option enabled, you need to build NSIB with :kconfig:option:`CONFIG_SB_IMAGE_BOOT_OFFSET` set to ``0``, which would turn off the header skipping.
    An NSIB + MCUboot setup discards the header.
    You can build this setup using the sysbuild Kconfig option :kconfig:option:`SB_CONFIG_SECURE_BOOT_MCUBOOT_DISCARDS_MCUBOOT_IMAGE_HEADER`.

    .. note::
       The header is still added for DFU as MCUboot requires it for processing the image.
       It is the minimum allowed header, which slightly reduces the DFU size of the MCUboot image, for example by 2016 bytes for nRF54L devices, and increases the partition size available for an MCUboot executable.

* Removed:

  * Partition Manager support from the :ref:`nrf_desktop` application.
  * The deprecated Kconfig options ``CONFIG_DESKTOP_HID_REPORT_EXPIRATION`` and ``CONFIG_DESKTOP_HID_EVENT_QUEUE_SIZE``.
  * Support for the nRF52 Series devices from the :ref:`nrf_desktop` application.

Thingy:53: Matter weather station
---------------------------------

* Moved the Thingy:53 Matter Weather Station application to the `Matter add-on <ncs-matter add-on repository_>`_ repository.
  See :ref:`migration_sdk_nrf_to_ncs_matter` for migration instructions.

Installer (MCUboot Firmware Loader installer)
-----------------------------------------------

|no_changes_yet_note|

Samples
=======

This section provides detailed lists of changes by :ref:`sample <samples>`.

Bluetooth samples
-----------------

* Added:

  * The :ref:`ble_channel_classification` sample that demonstrates peripheral-initiated channel classification reports and the central applying them as the channel map.
  * The :ref:`bluetooth_decision_based_adv_filtering` sample that demonstrates Decision-Based Advertising Filtering (DBAF) with an advertiser and scanner using Resolvable Tags, decision data, and decision instruction groups.
  * The :ref:`ble_le_adv_report_chan_idx` sample that demonstrates the channel index in advertising reports for legacy advertising PDUs.
  * The :ref:`bluetooth_utp` sample that demonstrates the use of Unified Test Protocol (UTP) using HCI over UART.
  * The :ref:`bluetooth_utp_ota` sample that supports UTP OTA (Over The Air) testing.

* Removed:

  * Support for the nRF52 Series devices from the following Bluetooth LE samples used in automated Bluetooth LE sample system tests:

    * :ref:`ble_channel_classification`
    * :ref:`bluetooth_conn_time_synchronization` and :ref:`bluetooth_isochronous_time_synchronization`
    * :ref:`direct_test_mode`
    * :ref:`ble_event_trigger`
    * :ref:`bluetooth_iso_combined_bis_cis`
    * :ref:`bt_peripheral_with_multiple_identities`
    * :ref:`bluetooth_radio_coex_1wire_sample`
    * :ref:`ble_radio_notification_conn_cb`
    * :ref:`bt_scanning_while_connecting`
    * :ref:`ble_shorter_conn_intervals`
    * :ref:`ble_subrating`
    * :ref:`ble_le_adv_report_chan_idx`
    * :ref:`bluetooth_direction_finding_central`, :ref:`direction_finding_connectionless_rx`, :ref:`direction_finding_connectionless_tx`, and :ref:`direction_finding_peripheral`
    * :ref:`ble_llpm`
    * :ref:`bluetooth_path_loss_monitoring`
    * :ref:`bluetooth_automated_power_control`
    * :ref:`timeslot_sample`
    * :ref:`radio_test`

  * The nRF52 Series board targets from the :ref:`samples_test_app` Twister configuration.
  * The Bluetooth: HCI low power UART sample.

* :ref:`central_nfc_pairing` and :ref:`peripheral_nfc_pairing` samples:

  * Removed support for the nRF52 Series devices.

* :ref:`bluetooth_conn_time_synchronization` and :ref:`bluetooth_isochronous_time_synchronization` samples:

  * Fixed an issue on nRF52 and nRF53 Series devices where timed LED toggling did not work due to incorrect GPPI group setup after the nrfx 4.0 API migration.

* :ref:`bluetooth_central_hids`, :ref:`peripheral_hids_keyboard`, and :ref:`peripheral_hids_mouse` samples:

  * Added support for the ``nrf54lc10dk/nrf54lc10a/cpuapp``, ``nrf54ls05dk/nrf54ls05a/cpuapp``, and ``nrf54ls05dk/nrf54ls05b/cpuapp`` board targets.

  * Removed support for the nRF52 Series devices.

* :ref:`peripheral_hids_mouse` sample:

  * Added a "release" HID SCI configuration that lowers the minimum connection interval from 875 µs to 750 µs.

* :ref:`bluetooth_central_hids` sample:

  * Updated:

    * The minimum supported connection interval from 875 µs to 750 µs in the HID SCI configuration.
    * The single peripheral HID SCI configuration to enable the Frame Space Update feature.

* :ref:`channel_sounding_ras_initiator` and :ref:`channel_sounding_ras_reflector` samples:

  * Removed support for the ``nrf54h20dk/nrf54h20/cpuapp`` board target.

* :ref:`bluetooth_central_dfu_smp` sample:

  * Updated the sample to use the :ref:`lib_dfu_target` library with the new Bluetooth LE transport to update a remote device over SMP.

* :ref:`peripheral_lbs`, :ref:`peripheral_status`, and :ref:`peripheral_uart` samples:

  * Removed support for the ``thingy53/nrf5340/cpuapp`` and ``thingy53/nrf5340/cpuapp/ns`` board targets.

Bluetooth Mesh samples
----------------------

* Added:

  * Link-Time Optimization (LTO) through the :kconfig:option:`CONFIG_LTO` Kconfig option to reduce flash usage in the following samples:

    * :ref:`bluetooth_ble_peripheral_lbs_coex`
    * :ref:`bt_mesh_chat`
    * :ref:`bluetooth_mesh_light`
    * :ref:`bluetooth_mesh_light_lc`
    * :ref:`bluetooth_mesh_light_dim`
    * :ref:`bluetooth_mesh_light_switch`
    * :ref:`bluetooth_mesh_sensor_client`
    * :ref:`bluetooth_mesh_sensor_server`
    * :ref:`bluetooth_mesh_silvair_enocean`
    * :ref:`ble_mesh_dfu_target`
    * :ref:`ble_mesh_dfu_distributor`

  * Support for the ``nrf54lc10dk/nrf54lc10a/cpuapp`` board target in the following samples:

    * :ref:`bluetooth_ble_peripheral_lbs_coex`
    * :ref:`bt_mesh_chat`
    * :ref:`bluetooth_mesh_light`
    * :ref:`bluetooth_mesh_light_lc`
    * :ref:`bluetooth_mesh_light_dim`
    * :ref:`bluetooth_mesh_light_switch`
    * :ref:`bluetooth_mesh_sensor_client`
    * :ref:`bluetooth_mesh_sensor_server`
    * :ref:`bluetooth_mesh_silvair_enocean`
    * :ref:`ble_mesh_dfu_target`
    * :ref:`ble_mesh_dfu_distributor`

* Removed support for the ``thingy53/nrf5340/cpuapp`` board target from the following samples:

  * :ref:`bluetooth_mesh_light`
  * :ref:`bluetooth_mesh_light_lc`
  * :ref:`bluetooth_mesh_light_dim`
  * :ref:`bluetooth_mesh_light_switch`
  * :ref:`bluetooth_mesh_sensor_server`

* :ref:`bluetooth_mesh_light_lc` sample:

  * Added on/off LED control over GPIO for the nRF54LC10 DK, which has no PWM peripheral. LED dimming is not supported on this board.

* :ref:`bluetooth_mesh_light_switch` sample:

  * Added support for the ``nrf54l15tag/nrf54l15/cpuapp`` board target in the LPN configuration.

* :ref:`bluetooth_mesh_sensor_server` sample:

  * Fixed an issue where the Time Since Presence Detected property (0x0069) was exposed on an element of an Occupancy Sensor NLC Profile instance, which the profile does not allow.
    The property is moved from element 2 to element 5, which is not a part of any NLC Profile instance.

Bluetooth Fast Pair samples
---------------------------

* Added experimental support for the ``nrf54ls05dk/nrf54ls05a/cpuapp`` board target in all Bluetooth Fast Pair samples.

* Removed support for the nRF52 and nRF53 Series devices from the :ref:`fast_pair_locator_tag` and :ref:`fast_pair_input_device` samples.
  The following board targets have been removed from both samples:

  * ``nrf52dk/nrf52832``
  * ``nrf52840dk/nrf52840``
  * ``nrf5340dk/nrf5340/cpuapp``
  * ``nrf5340dk/nrf5340/cpuapp/ns``

  Additionally, the following board targets have been removed from the :ref:`fast_pair_locator_tag` sample:

  * ``nrf52833dk/nrf52833``
  * ``thingy53/nrf5340/cpuapp``
  * ``thingy53/nrf5340/cpuapp/ns``

* :ref:`fast_pair_locator_tag` sample:

  * Added experimental support for the ``nrf54lc10dk/nrf54lc10a/cpuapp`` board target.

  * Updated:

    * References to the deleted ``CONFIG_CRACEN_LIB_KMU`` Kconfig option to use the :kconfig:option:`CONFIG_CRACEN_KMU` replacement.
    * The TX power calibration for the ``nrf54l15tag/nrf54l15/cpuapp`` board target.
      The :kconfig:option:`CONFIG_BT_ADV_PROV_TX_POWER_CORRECTION_VAL` and :kconfig:option:`CONFIG_BT_FAST_PAIR_FHN_TX_POWER_CORRECTION_VAL` Kconfig options were changed from ``-13`` dBm to ``-11`` dBm to meet the Fast Pair distance certification requirements.
    * The TX power calibration for the ``nrf54lm20dk/nrf54lm20a/cpuapp`` and ``nrf54lm20dk/nrf54lm20b/cpuapp`` board targets.
      The :kconfig:option:`CONFIG_BT_ADV_PROV_TX_POWER_CORRECTION_VAL` and :kconfig:option:`CONFIG_BT_FAST_PAIR_FHN_TX_POWER_CORRECTION_VAL` Kconfig options were changed from ``-15`` dBm to ``-2`` dBm to meet the Fast Pair distance certification requirements.
    * The TX power calibration for the ``nrf54ls05dk/nrf54ls05a/cpuapp`` and ``nrf54ls05dk/nrf54ls05b/cpuapp`` board targets.
      The :kconfig:option:`CONFIG_BT_ADV_PROV_TX_POWER_CORRECTION_VAL` and :kconfig:option:`CONFIG_BT_FAST_PAIR_FHN_TX_POWER_CORRECTION_VAL` Kconfig options were changed from ``-13`` dBm to ``0`` dBm to meet the Fast Pair distance certification requirements.
    * The location of the :kconfig:option:`CONFIG_BT_ADV_PROV_TX_POWER_CORRECTION_VAL` and :kconfig:option:`CONFIG_BT_FAST_PAIR_FHN_TX_POWER_CORRECTION_VAL` Kconfig options.
      The options were moved from the sample-wide configuration files to the board configuration files in the :file:`configuration/boards` directory, as the TX power correction is hardware-specific.
      Every supported board target now declares its own calibration.
    * The sample configuration to use the DULT API variant v2 (:kconfig:option:`CONFIG_DULT_API_VARIANT_V2`).
    * The testing steps and screenshots in the sample documentation to reflect the new FHN provisioning flow in the `Find Hub app`_.

* :ref:`fast_pair_input_device` sample:

  * Added support for the ``nrf54lc10dk/nrf54lc10a/cpuapp`` and ``nrf54lc10dk/nrf54lc10a/cpuapp/ns`` board targets.

Cellular samples
----------------

* Updated Kconfig configuration fragment and devicetree overlay naming by removing the ``overlay-`` prefix for the following samples:

  * :ref:`gnss_sample`
  * :ref:`http_application_update_sample`
  * :ref:`location_sample`
  * :ref:`modem_shell_application`

* Removed support for nRF9160 DK, nRF9161 DK, and Thingy:91 in the following cellular samples:

  * :ref:`at_client_sample`
  * :ref:`at_monitor_sample`
  * :ref:`battery`
  * :ref:`fmfu_smp_svr_sample`
  * :ref:`gnss_sample`
  * :ref:`http_application_update_sample`
  * :ref:`http_modem_delta_update_sample`
  * :ref:`http_modem_full_update_sample`
  * :ref:`location_sample`
  * :ref:`lwm2m_carrier`
  * :ref:`modem_callbacks_sample`
  * :ref:`modem_shell_application`
  * :ref:`modem_trace_backend_sample`
  * :ref:`modem_trace_flash`
  * :ref:`nidd_sample`
  * :ref:`nrf_cloud_coap_cell_location`
  * :ref:`nrf_cloud_coap_device_message`
  * :ref:`nrf_cloud_coap_fota_sample`
  * :ref:`nrf_cloud_mqtt_cell_location`
  * :ref:`nrf_cloud_mqtt_device_message`
  * :ref:`nrf_cloud_mqtt_fota`
  * :ref:`nrf_provisioning_sample`
  * :ref:`pdn_sample`
  * :ref:`sms_sample`
  * :ref:`ciphersuites`
  * :ref:`udp`
  * :ref:`uicc_lwm2m_sample`
  * :ref:`lwm2m_client`

* :ref:`modem_shell_application` sample:

  * Added:

    * Wi-Fi scan parameter options to the ``location get`` command.
    * The ``--ntn_fdd``, ``--ntn_fdd_gnss``, ``--ntn_tdd``, and ``--ntn_tdd_gnss`` options to the ``link sysmode`` command.

  * Updated:

    * The ``link sysmode`` command to store the system mode in settings using a new key.
      A system mode stored by a previous version of the sample is not used, and must be set again.
    * The printing of IronSide SE events to use the :ref:`lib_ironside_se_event_dispatcher` library.

  * Removed:

    * Support for Bluetooth shell.
    * The ``--ntn`` option from the ``link sysmode`` command.
      Use the ``--ntn_fdd`` option instead.
    * Support for the ``--normal_no_rel14`` option from the ``link funmode`` command and the ``--enable_no_rel14`` option from the ``link nmodeauto`` command.
      The ``AT%REL14FEAT`` AT command used for the feature is only supported by the nRF9160 SiP.

  * Fixed security vulnerabilities CVE-2023-38403 and CVE-2023-7250 in iperf3, where a malicious iperf3 peer could cause a heap buffer overflow or make the iperf3 server hang indefinitely.
    The fixes also apply to the :ref:`dect_shell_application` and :ref:`dect_rpc_sample` samples, which use the same iperf3 implementation.
    The iperf3 functionality is intended for testing and debugging purposes only.
    You must start the iperf3 server manually from the shell.
    Do not use iperf3 in production applications.

* :ref:`nrf_cloud_coap_fota_sample` sample:

  * Updated the sample to use the new nRF Cloud CoAP FOTA API.

* :ref:`pdn_sample` sample:

  * Added printing of the APN and IP addresses of the PDN connections.
  * Updated the sample to wait for IPv6 to come up before printing the IPv6 parameters of a PDN connection.
  * Fixed:

    * An issue where the secondary DNS server addresses were printed as the primary ones, and the dynamic information of an IPv6-only PDN connection was not printed.
    * An issue where the sample failed if the default APN was longer than 31 characters.
    * An issue where the ESM error string printed when the PDN activation failed did not match the ESM error.

Cryptography samples
--------------------

* Added:

  * Support for the nRF54LC10A SoC (with and without TF-M) in the crypto samples.
  * The :ref:`crypto_ml_dsa` sample.
  * The :ref:`crypto_ml_kem` sample.

* Removed support for the nRF9160 DK and the nRF9161 DK (with and without TF-M) in the crypto samples.

Debug samples
-------------

* :ref:`memfault_sample`:

  * Updated the sample to use buttons instead of switches as the nRF9151 DK only has buttons.
  * Removed support for the nRF9160 DK, the nRF9161 DK, and the Thingy:91.

DFU samples
-----------

* Added:

  * The :ref:`encrypted_bootloader` sample that demonstrates how to secure device firmware update (DFU) with image encryption enabled for both the application and MCUboot.
  * Support for the ``nrf54ls05dk/nrf54ls05a/cpuapp`` and ``nrf54ls05dk/nrf54ls05b/cpuapp`` board targets to the following samples:

    * :ref:`single_slot_sample`
    * :ref:`nrf_smp_svr_sample`
    * :ref:`mcuboot_minimal_configuration`
    * :ref:`mcuboot_with_decompression`
    * :ref:`mcuboot_with_encryption`, with ECIES-P-256 image encryption using :kconfig:option:`CONFIG_BOOT_ECDSA_NRF_OBERON` or :kconfig:option:`CONFIG_BOOT_ECDSA_PSA`.

* :ref:`single_slot_sample` sample:

  * Added:

    * Support for buttonless entry into firmware loader mode over Bluetooth LE by using the SMP MCUmgr reset command with boot-mode selection.
      To build with this feature, append ``FILE_SUFFIX=ble_enter`` to the build command.
    * Support for entering the firmware loader mode over Bluetooth LE using the SMP MCUmgr reset command with boot-mode selection, available through the ``ble_enter`` build variant.
      This is a buttonless DFU entry mechanism.
    * Support for the ``nrf52840dk/nrf52840`` board target.

  * Updated by moving the :ref:`mcuboot_minimal_configuration` to the :file:`samples/dfu` directory.

  * Removed the Firmware loader entrance sample from the :file:`samples/mcuboot` directory.
    Its functionality has been consolidated into the :ref:`single_slot_sample` sample, which now covers all supported MCUmgr transports for the MCUboot firmware updater mode.

DECT NR+ samples
----------------

* Added:

  * The :ref:`dect_tether_ipv6_sample` sample for an nRF91x1 PT device that bridges a DECT NR+ uplink to a wired Ethernet host, acting as an IPv6 gateway (GW) using the new :ref:`lib_dect_tethering` library.
    Ethernet connectivity uses a W5500 SPI shield (Arceli interrupt-driven or Seeed poll-mode) on the nRF9151 DK.
  * The :ref:`dect_rpc_sample` sample that builds RPC client and server images from one tree using the :ref:`dect_rpc` library.
    It showcases a split design.
    Run your application on an nRF54L15 device while the nRF9151 device keeps the DECT NR+ modem and L2 stack.
    On the host MCU, you use ``dect0`` ``net_if`` - IPv6, Connection Manager connect and disconnect, and optional ``dect`` shell and ping, without integrating the modem on that chip.

* Removed support for the nRF9161 DK and the nRF9131 EK from the following DECT NR+ samples:

  * :ref:`dect_phy_shell_application`
  * :ref:`nrf_modem_dect_phy_hello`

* :ref:`dect_shell_application` sample:

  * Added:

    * Configurable auto-connect with L4-driven trigger.
    * Optional mDNS/DNS-SD advertise (``_dect-nr._udp``) and ``dect discover`` shell command to browse and resolve DECT NR+ peers on the network.
    * Ethernet border router sink variant using a W5500 shield (``arceli_eth_w5500`` or ``seeed_w5500``), with configuration and devicetree overlays for modem shared memory, static or random MAC, and optional DHCPv6.
    * Shared mDNS configuration overlay (:file:`mdns-common.conf`) and Ethernet mDNS overlay (:file:`eth_mdns.conf`) for DNS-SD on both ``dect0`` and ``eth0``.
    * The :file:`dect_rx_pool.conf` configuration file that enables :kconfig:option:`CONFIG_DECT_MDM_RX_PRIVATE_POOL` with sink/FT-tuned pool sizes, so that DECT NR+ uplink RX bursts no longer starve the shared global RX pools, and rebalances the global TX/RX pool sizes to match observed usage.
    * The :file:`dlc_resilient.conf` configuration file for a loss-resilient DLC profile when using the Ethernet sink mode.

  * Updated ``ping`` to use the Zephyr ``net_icmp`` API (IPv6) and moved it into the location defined by the :kconfig:option:`CONFIG_DECT_ICMP_PING_LIB` Kconfig option.
    The sample selects the library, wires :c:struct:`dect_net_lib_shell_print_fns`, and aborts handling.

  * Fixed the routing logs.
    They are now available through the shell backend only.

Enhanced ShockBurst samples
---------------------------

* Added support for the ``nrf54lc10dk/nrf54lc10a/cpuapp``, ``nrf54lc10dk/nrf54lc10a/cpuapp/ns``, and ``nrf54ls05dk/nrf54ls05a/cpuapp`` board targets in all samples.

Gazell samples
--------------

|no_changes_yet_note|

|ISE| samples
-------------

|no_changes_yet_note|

Keys samples
------------

* Removed support for the nRF9160 DK and the nRF9161 DK in the following samples:

  * :ref:`hw_unique_key_usage`
  * :ref:`identity_key_generate`
  * :ref:`identity_key_usage`

Matter samples
--------------

* Updated:

  * By moving all Matter samples from :file:`nrf/samples/matter/` to the `Matter add-on <ncs-matter add-on repository_>`_ repository under :file:`ncs-matter/samples/`.
    Sample paths no longer use the ``samples/matter/`` prefix (for example, :file:`ncs-matter/samples/template` replaces :file:`nrf/samples/matter/template`).
    See :ref:`migration_sdk_nrf_to_ncs_matter` for the full list of path changes, Kconfig renames, and build instructions.

  * By renaming Matter-specific Zephyr snippets in the add-on:

    * ``matter-debug`` → ``debug``
    * ``matter-diagnostic-logs`` → ``diagnostic-logs``

  * Matter sample CMake integration to use :file:`ncs-matter/cmake/sample.cmake` and the ``ZEPHYR_NCS_MATTER_MODULE_DIR`` variable instead of :file:`nrf/samples/matter/common/cmake/` helpers and ``ZEPHYR_NRF_MODULE_DIR``.

  * By moving the shared Matter sample code from :file:`nrf/samples/matter/common/` to :file:`ncs-matter/subsys/`.

  * By moving the Matter partition devicetree include files from :file:`nrf/dts/samples/matter/` to :file:`ncs-matter/dts/`.
    Board overlays must use ``#include <nrf52840_partitions.dtsi>`` instead of ``#include <samples/matter/nrf52840_partitions.dtsi>``.

Networking samples
------------------

* Updated:

  * The TF-M configuration in nRF7002 DK networking samples by removing :kconfig:option:`CONFIG_TFM_PROFILE_TYPE_SMALL` (as it is not supported by the |NCS|).
    Instead, use the configurable profile (:kconfig:option:`CONFIG_TFM_PROFILE_TYPE_NOT_SET`), select the SFN backend (:kconfig:option:`CONFIG_TFM_SFN`) to save RAM and select memory-mapped iovecs (:kconfig:option:`CONFIG_TFM_PSA_FRAMEWORK_HAS_MM_IOVEC`) to reduce copying of client vectors during TLS handshakes.
  * The following samples to explicitly select the Protected Storage backend of the :ref:`TLS Credentials Subsystem <zephyr:sockets_tls_credentials_subsys>` (:kconfig:option:`CONFIG_TLS_CREDENTIALS_BACKEND_PROTECTED_STORAGE`) in their Wi-Fi configuration, so that TLS credentials persist across reboots:

    * :ref:`aws_iot`
    * :ref:`azure_iot_hub`
    * :ref:`net_coap_client_sample`
    * :ref:`download_sample`
    * :ref:`http_server`
    * :ref:`https_client`
    * :ref:`mqtt_sample`

    The backend was previously selected by a Kconfig default in each sample.
    On boards that do not use TF-M, the :ref:`Secure Storage subsystem <secure_storage>` (:kconfig:option:`CONFIG_SECURE_STORAGE`) is now explicitly enabled in the board configuration files, as it is required by this backend.

* Removed:

  * Support for the ``nrf5340dk/nrf5340/cpuapp/ns`` board target from the following samples:

    * :ref:`mqtt_sample`
    * :ref:`udp_sample`
    * :ref:`net_coap_client_sample`
    * :ref:`https_client`
    * :ref:`http_server`
    * :ref:`download_sample`

  * Support for the ``nrf54l15dk/nrf54l15/cpuapp`` board target from the following samples:

    * :ref:`mqtt_sample`
    * :ref:`net_coap_client_sample`
    * :ref:`http_server`
    * :ref:`download_sample`
    * :ref:`aws_iot`

  * The ``nrf54l15dk/nrf54l15/cpuapp`` with nRF7002 EB shield from the following samples, keeping only the nRF7002-EB II shield for the ``nrf54l15dk/nrf54l15/cpuapp`` board target:

    * :ref:`https_client`
    * :ref:`udp_sample`

  * Support for the nRF9160 DK, the nRF9161 DK, and the Thingy:91 from the following samples:

    * :ref:`aws_iot`
    * :ref:`azure_iot_hub_sample`
    * :ref:`net_coap_client_sample`
    * :ref:`download_sample`
    * :ref:`http_server`
    * :ref:`https_client`
    * :ref:`mqtt_sample`
    * :ref:`udp_sample`

* :ref:`aws_iot` sample:

  * Added:

    * Support for FOTA on the ``nrf7120dk/nrf7120/cpuapp/ns`` board target.
    * Steps for testing a FOTA update in the :ref:`aws_iot_sample_testing_fota` section of the sample documentation.
    * Documentation explaining that the sample logs direct messages received through the AWS IoT Core ``SendDirectMessage`` API.
    * Support for TLS 1.3 in Wi-Fi builds (:file:`wifi.conf`), with TLS 1.2 kept as a fallback.
      The TLS version used depends on the security policy configured for the AWS IoT Core endpoint.

  * Updated the Wi-Fi configuration to generate the private key on the device with the experimental :kconfig:option:`CONFIG_MQTT_HELPER_CREDENTIALS_KEYGEN` Kconfig option.
    In Wi-Fi builds, the sample no longer reads the credentials from the :file:`certs/` folder.
    You install the certificates with the TLS credentials shell.
    To keep the previous behavior, enable the :kconfig:option:`CONFIG_MQTT_HELPER_PROVISION_CERTIFICATES` Kconfig option instead.

  * Fixed:

    * An issue where the sample could try to connect to AWS IoT before DNS was available and stop with a fatal error.
      The sample now connects once the Connection Manager reports both IP connectivity and DNS as ready.
    * An issue where the sample could try to connect to AWS IoT before DNS was available and stop with a fatal error.
      The sample now connects once the Connection Manager reports both IP connectivity and DNS as ready.
    * An issue where a FOTA download in Wi-Fi builds failed after a stall, because the reconnect found no free network connection.
      The :file:`wifi.conf` file now sets the :kconfig:option:`CONFIG_NET_MAX_CONN` Kconfig option to ``8``.
    * An issue where a FOTA job with a presigned Amazon S3 URL failed in Wi-Fi builds, because the URL was longer than the downloader allowed.
      The board configuration files for the nRF7002 DK and nRF7120 DK now set the :kconfig:option:`CONFIG_DOWNLOADER_MAX_FILENAME_SIZE` Kconfig option to ``2048``.
    * An issue where the sample rebooted when it failed to connect to AWS IoT, for example, when the broker host name could not be resolved.
      The sample now tries again when the network becomes ready with another IP family or after the interval set by the :option:`CONFIG_AWS_IOT_SAMPLE_CONNECTION_RETRY_TIMEOUT_SECONDS` Kconfig option.

* :ref:`download_sample` sample:

  * Added:

    * Support for mutual TLS (client X.509 certificate authentication), using the new :option:`CONFIG_SAMPLE_PROVISION_CLIENT_CERT` Kconfig option.
    * A :file:`wifi-dtls.conf` extra-conf file with example client certificate and CA trust chain for testing against the Eclipse Californium CoAP interop server.
    * A retry mechanism with exponential backoff, improving robustness when only one IP family becomes ready at a time.

  * Updated:

    * By enabling CoAP by default so that the sample always builds with support for both HTTP and CoAP.
      The transport is selected automatically at runtime.
    * By enabling the :option:`CONFIG_SAMPLE_COMPUTE_HASH` and :option:`CONFIG_SAMPLE_COMPARE_HASH` options by default.
    * The default test file URLs to use the dual-stack Amazon S3 endpoint, so that the sample can also download over IPv6.

  * Fixed:

    * The HTTP file link, which was previously broken.
    * An issue where network interface teardown was attempted with uninitialized ``net_if``.
    * An issue where the sample could try to download over an IP family for which the device had no address.
      The sample now waits for the Connection Manager to report the network as ready and relies on the :ref:`lib_downloader` library to select the address family.

* :ref:`udp_sample` sample:

  * Fixed an issue where the sample did not work when configured with an IPv6 server address.
    The sample now extracts the IP family from the :kconfig:option:`CONFIG_UDP_SAMPLE_SERVER_ADDRESS_STATIC` Kconfig option and waits for the corresponding network management connected event before transmitting.

* :ref:`net_coap_client_sample` sample:

  * Added:

    * Support for mutual DTLS (client X.509 certificate authentication), using the new :option:`CONFIG_COAP_SAMPLE_DTLS` Kconfig option.
    * A :file:`wifi-dtls.conf` extra-conf file with example client certificate and CA trust chain for testing against the Eclipse Californium CoAP interop server.

  * Updated:

    * The sample to reboot only on fatal errors and reconnect to the server on recoverable errors.
    * The sample to wait for the network to be ready, resolve the server for the address families that the Connection Manager reports as ready, and try all resolved addresses, moving to the next one when a request times out.

  * Fixed:

    * An issue with the sample's IPv6 support, where the device crashes when trying to communicate over IPv6.
    * An issue where the DTLS handshake failed on the ``nrf7120dk/nrf7120/cpuapp/ns`` board target due to an under-dimensioned TF-M crypto IOVEC buffer.

* :ref:`azure_iot_hub` sample:

  * Added:

    * Support for FOTA on the ``nrf7120dk/nrf7120/cpuapp/ns`` board target.
    * Support for TLS 1.3 in Wi-Fi builds (:file:`wifi.conf`).
      TLS 1.2 is kept as a fallback.
    * Support for ECDSA cipher suites and the P-384 curve in Wi-Fi builds.

  * Updated:

    * The MCUboot boot partition size from 54 KB to 64 KB on the ``nrf54lm20dk/nrf54lm20a/cpuapp/ns`` and ``nrf54lm20dk/nrf54lm20b/cpuapp/ns`` board targets.
    * The sample documentation with the security tag requirements for the FOTA download over HTTPS.
    * The FOTA testing steps in the sample documentation with the version option to change and the steps to build the update image.
    * The FOTA download security tag (:kconfig:option:`CONFIG_AZURE_FOTA_SEC_TAG`) in Wi-Fi builds from ``11`` to ``10``, the same value as :kconfig:option:`CONFIG_MQTT_HELPER_SEC_TAG`.
    * The sample to wait for the Connection Manager to report the network as ready, and to retry the connection to Azure IoT Hub, including DPS, when it fails.
    * The Wi-Fi configuration to generate the private key on the device with the experimental :kconfig:option:`CONFIG_MQTT_HELPER_CREDENTIALS_KEYGEN` Kconfig option.
      In Wi-Fi builds, the sample no longer reads the credentials from the :file:`certs/` folder.
      You install the certificates with the TLS credentials shell.
      To keep the previous behavior, enable the :kconfig:option:`CONFIG_MQTT_HELPER_PROVISION_CERTIFICATES` Kconfig option instead.
    * The settings storage backend to ZMS on the ``nrf54lm20dk/nrf54lm20a/cpuapp/ns``, ``nrf54lm20dk/nrf54lm20b/cpuapp/ns``, ``nrf7120dk/nrf7120/cpuapp/ns`` and ``nrf7120dk/nrf7120e/cpuapp/ns`` board targets, and to NVS on the ``nrf7002dk/nrf5340/cpuapp/ns`` board target.
      The :file:`dps.conf` file no longer selects NVS for all board targets.
    * Wi-Fi builds to use only IPv4, because Azure IoT Hub, DPS and Azure Blob Storage do not have IPv6 addresses.
    * The :kconfig:option:`CONFIG_DOWNLOADER_MAX_FILENAME_SIZE` Kconfig option in Wi-Fi builds from ``255`` to ``1024``, so that the FOTA image path can include a shared access signature (SAS).
    * The FOTA testing steps in the sample documentation to refer to the :ref:`lib_azure_fota` library documentation for the ``firmware`` object.
    * The sample to also trust the DigiCert Global Root G3 certificate.
      Provision it under the security tag set by the :kconfig:option:`CONFIG_MQTT_HELPER_SECONDARY_SEC_TAG` Kconfig option (``11``).
      The IoT hub device endpoint uses a certificate chain to this root CA certificate when the device supports ECDSA.

  * Fixed:

    * An issue where the FOTA download failed on Wi-Fi builds because the Mbed TLS heap was too small for the MQTT and download TLS connections at the same time.
    * An issue where the sample did not retry the connection to Azure IoT Hub when the :c:func:`azure_iot_hub_connect` function returned a positive error code.
    * An issue where the FOTA download from Azure Blob Storage failed on Wi-Fi builds because the PSA crypto configuration did not support RSA 4096-bit keys.
    * An issue where the sample crashed on the ``nrf54lm20dk/nrf54lm20a/cpuapp/ns`` board target with the nRF7002-EB II shield because of a stack overflow in the socket service thread.
    * An issue where the sample kept trying to send telemetry messages after losing the connection and did not reconnect to Azure IoT Hub when the network became ready again.

* :ref:`https_client` sample:

  * Fixed an issue where the sample could try to connect over IPv4 or IPv6 even when the device had no local address for that family.
    The sample now resolves the server only for the address families that the Connection Manager reports as ready.

* :ref:`http_server` sample:

  * Updated the number of available network connection slots for Wi-Fi builds.
    The sample's base setup already consumed 6 of the 10 slots configured through :kconfig:option:`CONFIG_NET_MAX_CONN`, leaving only 4 for incoming client connections.
    The value was increased from 10 to 16 for more headroom.

  * Fixed:

    * The pregenerated server and client TLS certificates.
      They had only a Common Name (CN) and no Subject Alternative Name (SAN).
      This caused hostname verification to fail with strict TLS clients (for example, Python's ``ssl``/``requests``, used by ``httpie``) even though the certificate chain itself was valid.
      The certificates were regenerated with a SAN entry for ``httpserver.local``.
    * The sample's TLS credential provisioning.
      It silently kept stale credentials in persistent storage if they already existed, so replacing the certificate files and reflashing had no effect on the device.
      Credentials are now re-added if they already exist.
    * IPv6 address and multicast group limits.
      When the access point advertised both SLAAC and stateful DHCPv6, the default :kconfig:option:`CONFIG_NET_IF_UNICAST_IPV6_ADDR_COUNT` and :kconfig:option:`CONFIG_NET_IF_MCAST_IPV6_ADDR_COUNT` values were too low to hold all resulting addresses, causing ``Failed to configure DHCPv6 address`` and ``Cannot join solicit node address ... (-12)`` errors.
      Both Kconfig option values were increased.
    * The HTTP response to GET requests.
      An extra blank line after the ``Content-Type`` header terminated the header section early, putting the ``Content-Length`` header in the response body.

* :ref:`mqtt_sample` sample:

  * Updated the TLS configuration to enable the ``TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256`` ciphersuite.
    Wi-Fi builds use it instead of ``TLS_ECDHE_RSA_WITH_AES_128_CBC_SHA256``.
    The default broker ``mqtt.nordicsemi.academy`` uses an ECDSA certificate and does not accept the ECDHE-RSA ciphersuites.

  * Fixed an issue where the sample could try to connect to the MQTT broker before DNS was available.
    The sample now connects once the Connection Manager reports both IP connectivity and DNS as ready.

* :ref:`nrf_coap_server_sample` sample:

  * Added a dedicated sample documentation page, and updated the :file:`wifi_zephyr.rst` page to link to it instead of the Zephyr sample documentation.
  * Updated the test scenarios in the :file:`sample.yaml` file to cover the nRF7002 DK, IPv6, and secure CoAP (DTLS) builds.

* :ref:`nrf_mqtt_sn_publisher_sample` sample:

  * Added a dedicated sample documentation page, and updated the :file:`wifi_zephyr.rst` page to link to it instead of the Zephyr sample documentation.
  * Updated the test scenario in the :file:`sample.yaml` file to cover the nRF7002 DK build.

NFC samples
-----------

* :ref:`nfc_tnep_poller` sample:

  * Fixed handling of the TNEP Service URI in ``tnep_svc_selected()``.
    The function now copies the URI using the length from the tag and limits the copy to the size of the local buffer.
    It adds a terminating character before logging the URI.

* Removed support for the nRF52 Series devices in the NFC samples.

nRF5340 samples
---------------

|no_changes_yet_note|

nRF93M1 DK samples
------------------

* Added:

  * The :ref:`nrf93m1dk_modem_bypass` sample that forwards the nRF93M1 modem UART to the USB CDC-ACM VCOM port for direct AT command access from a host PC.
  * The :ref:`nrf93m1dk_ppp_shell` sample that establishes a PPP connection between the nRF54L15 host core and the nRF93M1 modem over CMUX, with shell-driven network management and zperf support.

Peripheral samples
------------------

* Added:

  * The :ref:`ppi_seq_spi_sample` sample that demonstrates use of :ref:`ppi_seq_i2c_spi`.
  * The :ref:`vpr_offloading_sample` sample that demonstrates how to use the VPR core (PPR or FLPR) to offload the application core.
  * The :ref:`lfxo_idac_calibration_sample` sample that finds the initial IDAC code for the Pierce mode of the LFXO on the nRF7120 SoC.

* :ref:`802154_phy_test` sample:

  * Added support for the ``nrf7120dk/nrf7120/cpuapp`` board target.
  * Removed support for the nRF52 Series devices.

* :ref:`802154_sniffer` sample:

  * Removed support for the nRF52 Series devices.

* :ref:`lpuart_sample` sample:

  * Added support for the nRF9151 DK.
  * Removed support for the nRF9160 DK and the nRF9161 DK.

* :ref:`radio_test` sample:

  * Added:

    * USB CDC ACM shell support for the ``nrf54lm20dk/nrf54lm20a/cpuapp``, ``nrf54lm20dk/nrf54lm20b/cpuapp``, and ``nrf54lm20dongle/nrf54lm20b/cpuapp`` board targets.
    * SEGGER RTT shell support for the ``nrf54l15tag/nrf54l15/cpuapp`` board target.
    * Transport-specific configuration fragments in the :file:`conf/usb.conf` and :file:`conf/rtt.conf` files, used together with the ``cdc-acm-console`` and ``rtt-console`` Zephyr snippets and the ``EXTRA_CONF_FILE`` CMake option.

  * Updated:

    * The sample documentation with build instructions for the USB and RTT shell variants, including ``west rtt`` usage for the nRF54L15 TAG.
    * The nRF5340 DK USB build to use the ``EXTRA_CONF_FILE=conf/usb.conf`` configuration fragment.

PMIC samples
------------

* Added the :ref:`npm10xx_fuel_gauge` sample.

Protocol serialization samples
------------------------------

|no_changes_yet_note|

SDFW samples
------------

|no_changes_yet_note|

Sensor samples
--------------

* Added support for the Thingy:91 X in the :ref:`bme68x` sample.

* Removed support for the Thingy:91 and the nRF9160 DK in the :ref:`bme68x` sample.

SUIT samples
------------

|no_changes_yet_note|

Trusted Firmware-M (TF-M) samples
---------------------------------

* Added support for the nRF54LC10A SoC in the TF-M samples.
* Removed support for the nRF9160 DK and the nRF9161 DK in the TF-M samples.

* :ref:`tfm_psa_template` sample:

  * Added support for nRF54L Series devices.

* :ref:`tfm_secure_peripheral_partition` sample:

  * Added support for the ``nrf7120dk/nrf7120/cpuapp/ns`` board target to the Twister configuration.

* :ref:`provisioning_image` sample:

  * Added support for nRF54L Series devices.

Thread samples
--------------

* Added:

  * Experimental support for the nRF54LC10A SoC to all Thread samples.
  * Support for the ``nrf7120dk/nrf7120/cpuapp`` board target in the :ref:`ot_cli_sample` sample.

* Removed support for nRF52 Series devices from all Thread samples.
  The following board targets are no longer supported:

  * ``nrf52840dk/nrf52840``
  * ``nrf52840dongle/nrf52840``
  * ``nrf52833dk/nrf52833``
  * ``nrf21540dk/nrf52840``

Wi-Fi samples
-------------

* Added:

  * The :ref:`wifi_coexistence_shell_sample` sample that demonstrates Wi-Fi and Bluetooth LE coexistence on the nRF7120 DK.
    The sample provides shell commands to measure Wi-Fi UDP upload throughput, Bluetooth LE throughput, or both simultaneously.
  * Support for the ``nrf7120dk/nrf7120/cpuapp`` board target in the following Zephyr samples:

    * :zephyr:code-sample:`mqtt-sn-publisher`
    * :zephyr:code-sample:`coap-server`

* :ref:`wifi_shutdown_sample` sample:

  * Added the ``nrf71-idle-power``, ``nrf71-idle-power-quiet``, and ``nrf71-idle-power-diag`` snippets, which use the new :ref:`lib_nrf71_idle_power` library to measure the host idle current of the nRF71 Series device in One-shot mode.

* :ref:`wifi_station_sample`, :ref:`wifi_scan_sample`, and :ref:`wifi_shell_sample` samples:

  * Added the :ref:`lib_nrf71_idle_power` library to the ``nrf7120dk/nrf7120/cpuapp`` board configuration, reducing the System ON idle current.
    The Station and Scan samples also suspend the console while idle between connection or scan events.

* :ref:`wifi_station_sample` sample:

  * Added the :option:`CONFIG_STA_SAMPLE_ULTRA_LOW_POWER` Kconfig option for the nRF71 Series, which ignores the broadcast TIM once DHCP is bound on each connection.

* :ref:`wifi_p2p_sample` sample:

  * Added:

    * Support for a TCP echo server in Group Owner mode and a matching TCP echo client in Client mode to exercise the data path over the P2P link.
    * Support for an autonomous persistent Group Owner mode to verify that the stored persistent group is reused across group-add cycles.

* :ref:`wifi_nrf_cloud` sample:

  * Added:

    * Support for FOTA and device monitoring through `Memfault`_, using the CoAP transport.
    * Support for dual-slot MCUboot (with FOTA support) on all supported board targets.
    * Memfault shell, log upload, trace events (:option:`CONFIG_SAMPLE_MEMFAULT_TRACE_EVENTS`), custom heartbeat metrics, and Wi-Fi statistics as Custom Data Recordings (:option:`CONFIG_SAMPLE_MEMFAULT_WIFI_STATS_CDR`), demonstrating more `Memfault`_ device monitoring features.
    * Button-triggered Memfault actions (:option:`CONFIG_SAMPLE_MEMFAULT_BUTTONS`) to capture a heartbeat and post chunks, check for FOTA updates, and report a trace event on demand.

  * Updated:

    * Transport selection.
      The sample no longer defaults to MQTT.
      You must now explicitly select either the MQTT or the CoAP transport, using the new :file:`mqtt.conf` or the existing :file:`coap.conf` configuration file, respectively.
    * By re-enabling the :kconfig:option:`CONFIG_NET_IPV6` Kconfig option in the :file:`coap.conf` file.
      The option was previously disabled as a workaround for the slow IPv6-to-IPv4 fallback issue that has been fixed in :ref:`lib_nrf_cloud`.
    * The MCUboot boot partition size from 48 KB to 64 KB on the ``nrf54lm20dk/nrf54lm20a/cpuapp/ns`` and ``nrf54lm20dk/nrf54lm20b/cpuapp/ns`` board targets.
    * The settings storage on the ``nrf54lm20dk/nrf54lm20a/cpuapp/ns`` and ``nrf54lm20dk/nrf54lm20b/cpuapp/ns`` board targets from :ref:`NVS <zephyr:nvs_api>` (:kconfig:option:`CONFIG_NVS`) to :ref:`ZMS <zephyr:zms_api>` (:kconfig:option:`CONFIG_ZMS`).
    * Temperature reporting to use the on-die temperature sensor instead of simulated values.
      The ``nrf7002dk/nrf5340/cpuapp/ns`` board target still reports simulated values, as no temperature sensor is available to the nRF5340 application core.
    * The sample documentation with restructured provisioning and onboarding instructions, and a description of the device monitoring data reported to `Memfault`_.
    * The sample to retry the connection to nRF Cloud early when the Connection Manager reports a network readiness change.
    * The sample to connect to nRF Cloud only when the Connection Manager reports both IP connectivity and DNS as ready.

  * Fixed:

    * An issue where the sample entered a reboot loop after Wi-Fi credentials were installed, caused by a workqueue stack that was too small for the Wi-Fi connect call.
    * An issue where enabling :kconfig:option:`CONFIG_NRF_CLOUD_PROVISION_CERTIFICATES` could permanently wedge the Wi-Fi connection when the device boots with stored Wi-Fi credentials.

  * Removed:

    * Networking shell support from nRF7002 DK and nRF54LM20 DK.
    * The temperature alert and the ``CONFIG_TEMP_ALERT_LIMIT`` Kconfig option, which only printed a log message.

* Removed:

  * Support from the following Zephyr samples:

    * :zephyr:code-sample:`dns-resolve`
    * :zephyr:code-sample:`ipv4-autoconf`
    * :zephyr:code-sample:`mdns-responder`
    * :zephyr:code-sample:`mqtt-publisher`
    * :zephyr:code-sample:`async-sockets-echo`
    * :zephyr:code-sample:`sockets-echo-client`
    * :zephyr:code-sample:`sockets-echo-server`
    * :zephyr:code-sample:`sockets-http-get`
    * :zephyr:code-sample:`sntp-client`
    * :zephyr:code-sample:`syslog-net`
    * :zephyr:code-sample:`telnet-console`

  * Support for the ``nrf5340dk/nrf5340/cpuapp`` board target with the nRF7002 EK shield from the following Zephyr samples:

    * :zephyr:code-sample:`mqtt-sn-publisher`
    * :zephyr:code-sample:`coap-server`

  * Support for the nRF9160 DK and the nRF9161DK with the nRF7002 EK shield from the following samples:

    * :ref:`wifi_radio_test`
    * :ref:`wifi_scan_sample`
    * :ref:`wifi_shell_sample`
    * :ref:`wifi_shutdown_sample`

Other samples
-------------

* Added:

  * The :ref:`power_consumption_sample` sample for evaluating System ON Idle power consumption with configurable application RAM retention on the nRF7120 SoC.
  * The :ref:`vtf_monitoring_sample` sample that demonstrates how to capture voltage, temperature, and frequency data using the :ref:`vtf_monitoring` subsystem.
  * The :ref:`pulse_meas` sample that checks the pulse width of an externally provided signal.
  * The :ref:`rtfw_timer_gpio_sample` and :ref:`rtfw_hid_sample` samples demonstrating the RTFW control, fast-path, and event-delivery mechanisms.
  * The :ref:`saadct_sample` sample that demonstrates timer-triggered SAADC sampling using the :ref:`saadct` driver.
  * Support for the nRF9151 DK to the following samples:

    * :ref:`app_event_manager_sample`
    * :ref:`app_event_manager_profiling_tracer_sample`

* Removed support for the nRF9160 DK and the nRF9161 DK from the following samples:

  * :ref:`app_event_manager_sample`
  * :ref:`app_event_manager_profiling_tracer_sample`
  * :ref:`hw_id_sample`

Drivers
=======

This section provides detailed lists of changes by :ref:`driver <drivers>`.

* Added:

  * The :ref:`ppi_seq` driver for triggering periodic hardware tasks using PPI.
  * The :ref:`ppi_seq_i2c_spi` driver, which uses :ref:`ppi_seq` to perform batches of periodic I2C/SPI transfers without waking up the CPU.
  * The :ref:`vtf_monitoring` for battery voltage, temperature, and frequency monitoring.
  * The :ref:`nrf71_sr_coex` driver, which coordinates Wi-Fi and short-range coexistence on an nRF71 Series device.
  * The :ref:`saadct` driver, which uses an external TIMER and GPPI to trigger SAADC sampling at a configured rate.
  * The :ref:`can_scan` device driver, which integrates the :ref:`sCAN` soft peripheral, exposing it through the :ref:`can` device driver API.

SPI drivers
-----------

* SPIM:

  * Added RTIO-based device driver for SPIM.
    This device driver is selected if :kconfig:option:`CONFIG_SPI_RTIO` is enabled.

Wi-Fi drivers
-------------

* Added:

  * The :ref:`nRF71 Series Wi-Fi driver <nrf71_wifi_fw_if>` page documenting its firmware interface.
  * Support for receiving buffered broadcast and multicast frames in low-power RX on the nRF71 Series, without switching to normal RX.
    It is controlled by the :kconfig:option:`CONFIG_NRF71_WIFI_LP_RX_BCAST` Kconfig option, which is enabled by default when :kconfig:option:`CONFIG_NRF71_WIFI_LP_RX_SUPPORT` is enabled.
  * The ``nrf71_wifi_bcast_tim_ignore()`` and ``nrf71_wifi_bcast_tim_is_ignored()`` functions in :file:`include/drivers/wifi/nrf71/nrf71_wifi.h`, and the ``nrf71 util bcast_tim`` shell command, to ignore the broadcast TIM in power save for the current connection on the nRF71 Series.

* Updated:

  * The :ref:`wifi_drivers` page by restructuring it into separate nRF70 Series and nRF71 Series sections.
  * The default values of the following Kconfig options to reduce the default RAM footprint of the Wi-Fi drivers for the nRF70 and nRF71 Series:
    * :kconfig:option:`CONFIG_NRF70_RX_NUM_BUFS` (or :kconfig:option:`CONFIG_NRF71_RX_NUM_BUFS`) from ``48`` to ``16``.
    * :kconfig:option:`CONFIG_NRF70_MAX_TX_AGGREGATION` (or :kconfig:option:`CONFIG_NRF71_MAX_TX_AGGREGATION`) from ``12`` to ``4``.
    * :kconfig:option:`CONFIG_NRF_WIFI_DATA_HEAP_SIZE` from ``130000`` to ``65536``.

  See the :ref:`migration_3.5` page for more information.

* Fixed spurious ``set_key`` errors on the nRF71 Series when Wi-Fi keys are deleted after the RPU context has already been torn down.
  Late key deletion is now treated as success when the RPU context was already removed.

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

* :ref:`hids_readme` library:

  * Added support for runtime customization of connection parameters for a given HID SCI mode through the newly added :c:func:`bt_hids_sci_mode_conn_rate_param_get` API.

* :ref:`bt_fast_pair_readme` library:

  * Added integration of the Find Hub Network (FHN) extension with the DULT API variant v2.
    With this integration, the FHN extension can coexist during the pre-association window with other accessory-locating networks that are registered as DULT users.
    The FHN extension now ties the DULT association to its provisioning state.
    It also reports the DULT ownership state, which is the association state, through the new :c:member:`bt_fast_pair_fhn_info_cb.dult_ownership_state_changed` callback.

  * Fixed the validation of the Data Length parameter in the requests that the FHN extension receives on the Beacon Actions characteristic.
    Requests that declare a Data Length above the maximum supported value are now rejected with the Invalid Value error.

  * Removed the nRF52 and nRF53 Series support.

* :ref:`dtm_twowire_to_hci_readme` library:

  * Added:

    * The :kconfig:option:`CONFIG_DTM_TWOWIRE_TO_HCI_SDC_VS_COMMANDS` Kconfig option to support vendor-specific DTM 2-wire commands.
      The option is enabled by default if :kconfig:option:`CONFIG_BT_HCI_VS` is enabled.
    * A vendor-specific DTM 2-wire command for constant carrier transmission.

* :ref:`ble_rpc` library:

  * Removed the serialization of the ``bt_passkey_set()`` function, following the removal of the deprecated ``CONFIG_BT_FIXED_PASSKEY`` Kconfig option and the ``bt_passkey_set()`` function in Zephyr.
    Setting a fixed passkey is not supported over Bluetooth LE RPC.

* :ref:`cs_de_readme` library:

  * Added a section on how :ref:`missing tones <cs_de_missing_tones>` affect the IFFT distance estimate.
  * Updated the documentation of the :c:func:`cs_de_ifft` function with the required buffer contents and the output layout.
  * Fixed the documentation of the :c:func:`cs_de_combined_iq_calculate` function.
    Even indexes of the combined IQ values hold the real component and odd indexes hold the imaginary component.

Common Application Framework
----------------------------

* :ref:`caf_ble_state`:

  * Added:

    * The :c:struct:`ble_peer_sci_conn_rate_event` to report connection rate changes or failed connection rate change requests when shorter connection intervals are enabled.
    * The :c:struct:`ble_peer_frame_space_updated_event` to report frame space changes or failed frame space update requests.
    * The :c:struct:`ble_peer_phy_updated_event` to report PHY changes.

Debug libraries
---------------

|no_changes_yet_note|

DFU libraries
-------------

* Added the :ref:`lib_fw_loader_settings` library to pass the firmware loader Bluetooth advertising name from the main application to the firmware loader image using Settings storage.

* :ref:`lib_dfu_target` library:

  * Added an experimental Bluetooth LE transport for the SMP backend.
  * Updated the library to clear the last page of the flash area when scheduling an update, in case the page contains leftover data from a previous operation.
  * Removed the deprecated ``CONFIG_DFU_TARGET_MCUBOOT_SAVE_PROGRESS`` Kconfig symbol.

Gazell libraries
----------------

|no_changes_yet_note|

Modem libraries
---------------

* :ref:`lib_at_host` library:

  * Updated the library to use the UART device chosen as ``zephyr,console`` in the devicetree when the ``ncs,at-host-uart`` chosen node is not set.
    If neither is set, ``uart0`` is used as before.

* :ref:`nrf_modem_lib_readme`:

  * Updated:

    * The diagnostic counters of memory allocation failures to depend on the :kconfig:option:`CONFIG_NRF_MODEM_LIB_MEM_DIAG` Kconfig option.
    * The :c:func:`getaddrinfo` function to only query address families that are enabled, like the native resolver.
      It returns ``DNS_EAI_ADDRFAMILY`` for an address family that is not enabled, and queries only the enabled address family for ``AF_UNSPEC`` when only one is enabled.

  * Fixed:

    * An issue where the :ref:`flash trace backend <modem_trace_flash_backend>` could use corrupted state after a reset, which caused flash write errors and memory corruption.
      The backend now validates the state it keeps over warm resets and reinitializes the trace storage if the state is not valid.
    * An issue where the flash trace backend skipped or re-read trace data written to flash after all previously stored trace data had been read.

  * Removed the ``CONFIG_NRF_MODEM_LIB_TRACE_BACKEND_FLASH_PARTITION_SIZE`` Kconfig option, because the flash trace backend did not use it.
    The size of the ``modem_trace`` devicetree partition defines the space used for the modem traces.

* :ref:`lib_location` library:

  * Added runtime configuration of the following Wi-Fi scan parameters to the :c:struct:`location_wifi_config` structure:

    * Scan type
    * Bands
    * Active and passive dwell times
    * Maximum number of access points
    * Channels

    The default values are set with the new ``CONFIG_LOCATION_REQUEST_DEFAULT_WIFI_*`` Kconfig options.

  * Updated:

    * The library to always use the chosen ``zephyr,wifi`` node instead of ``ncs,location-wifi`` to find the used Wi-Fi device.
    * Cloud location failures to be logged as warnings instead of errors, as they can happen in normal circumstances, for example, when nRF Cloud cannot resolve a location from the reported Wi-Fi access points.
    * Cloud location errors over MQTT to be reported as errors instead of timeouts.
      The nRF Cloud error code is now logged with both MQTT and CoAP transports.

  * Deprecated the :kconfig:option:`CONFIG_LOCATION_METHOD_WIFI_SCANNING_PARAMS_OVERRIDE` Kconfig option.

* :ref:`modem_key_mgmt` library:

  * Added:

    * The :c:func:`modem_key_mgmt_certexpiry` function that would retrieve the expiry date of a credential from the modem.
    * :ref:`TLS Credentials Subsystem <zephyr:sockets_tls_credentials_subsys>` support for TLS credential expiry retrieval when using the modem as TLS credentials storage.

* :ref:`sms_readme` library:

  * Fixed an issue where the :c:func:`sms_register_listener` function returned a positive value instead of a negative error code when the modem responded with an AT error during SMS client registration.
    The function now returns ``-EFAULT`` in this case.

* :ref:`nrf_modem_lib_readme` library:

  * Fixed RTT channel allocation after warm boot.

* :ref:`lte_lc_readme` library:

  * Added:

    * The :kconfig:option:`CONFIG_LTE_LC_UICC_STATE_MODULE` Kconfig option to enable UICC (SIM card) state notifications, reported in the :c:enumerator:`LTE_LC_EVT_UICC_STATE` event.
    * Support for the ``%MDMEV: SEARCH STATUS 3`` and ``%MDMEV: SEARCH STATUS 4`` notifications, reported in the :c:enumerator:`LTE_LC_MODEM_EVT_PERIODIC_SEARCH_START` and :c:enumerator:`LTE_LC_MODEM_EVT_PERIODIC_SEARCH_DONE` modem events.
    * The :kconfig:option:`CONFIG_LTE_LC_BAND_LOCK_MODULE` Kconfig option and the :c:func:`lte_lc_band_lock_set` and :c:func:`lte_lc_band_lock_remove` functions to set and remove the permanent and runtime band locks.
      The runtime band lock is stored by the library and set again when the modem is initialized or has been powered off.
    * The :kconfig:option:`CONFIG_LTE_LC_DATA_PROFILE_MODULE` Kconfig option to enable the :c:func:`lte_lc_data_profile_set` and :c:func:`lte_lc_data_profile_get` functions, which set and get the data profile using the ``AT%XDATAPRFL`` command.
      You can use the :kconfig:option:`CONFIG_LTE_DATA_PROFILE_INIT` Kconfig choice to set a data profile when the modem is initialized.
    * The following members to the :c:struct:`lte_lc_pdn_dynamic_info` structure, retrieved with the :c:func:`lte_lc_pdn_dynamic_info_get` function:

      * :c:member:`lte_lc_pdn_dynamic_info.apn` - The APN of the active PDN connection as reported by the ``AT+CGCONTRDP`` command.
      * :c:member:`lte_lc_pdn_dynamic_info.ipv4_addr` and :c:member:`lte_lc_pdn_dynamic_info.ipv6_addr` - The IPv4 and IPv6 addresses of the PDN connection as reported by the ``AT+CGPADDR`` command.

    * The following Kconfig options to configure modem features using the ``AT%FEACONF`` command when the modem is initialized:

      * :kconfig:option:`CONFIG_LTE_LIMITED_SERVICE_OPTIMIZATION` - Stops paging reception in cells that do not permit service, to reduce power consumption under limited service conditions.
        Disabled by default.
      * :kconfig:option:`CONFIG_LTE_UICC_DEACTIVATION_NO_CELLS` - Deactivates the UICC when no cells are available.
        Enabled by default.

    * The :c:func:`lte_lc_system_mode_mask_set` and :c:func:`lte_lc_system_mode_mask_get` functions to set and get the system mode as a bitmask of ``LTE_LC_SYSTEM_MODE_BIT_*`` values.
    * Support for the NTN NB-IoT TDD system mode, and for NTN NB-IoT FDD or TDD together with GNSS on nRF92 Series devices.
      You can set these system modes using the :c:func:`lte_lc_system_mode_mask_set` function or the :kconfig:option:`CONFIG_LTE_NETWORK_MODE_NTN_NBIOT_GNSS`, :kconfig:option:`CONFIG_LTE_NETWORK_MODE_NTN_NBIOT_TDD`, and :kconfig:option:`CONFIG_LTE_NETWORK_MODE_NTN_NBIOT_TDD_GNSS` Kconfig options.

  * Updated:

    * The :kconfig:option:`CONFIG_LTE_LOCK_BANDS` Kconfig option to select the :kconfig:option:`CONFIG_LTE_LC_BAND_LOCK_MODULE` Kconfig option.
      The bands set using the :kconfig:option:`CONFIG_LTE_LOCK_BAND_MASK` and :kconfig:option:`CONFIG_LTE_LOCK_BAND_LIST` Kconfig options are now used as the initial runtime band lock.
      You can change the runtime band lock using the :c:func:`lte_lc_band_lock_set` function.
    * The :c:func:`lte_lc_pdn_dynamic_info_get` function to succeed and return the APN when the network did not provide DNS server addresses.
      Previously, the function returned ``-EBADMSG`` in this case.
      To find out whether the network provided a DNS server address, check the DNS address members for the unspecified address instead of checking the return value.
      As before, if a DNS server address of an IP family is missing, the MTU of that family is not returned.
    * The maximum length of the APN accepted by the :c:func:`lte_lc_pdn_ctx_configure` function and returned by the :c:func:`lte_lc_pdn_default_ctx_apn_get` function from 63 to 64 characters, the maximum length that the modem accepts, defined by the :c:macro:`LTE_LC_PDN_APN_LEN_MAX` macro.

  * Removed support for the nRF9160 SiP and modem firmware v1.3.x.
  * Fixed an issue where the :c:func:`lte_lc_pdn_dynamic_info_get` function did not return the DNS server addresses and MTU of an IPv6-only PDN connection.

Multiprotocol Service Layer libraries
-------------------------------------

|no_changes_yet_note|

Libraries for networking
------------------------

* Added:

  * The :ref:`lib_tls_credentials_keygen_kmu` library (:kconfig:option:`CONFIG_TLS_CREDENTIALS_KEYGEN_KMU`, :ref:`experimental <software_maturity>`) that stores TLS private keys generated on the device in the CRACEN KMU.
    It is enabled by default on devices with a CRACEN KMU when TLS credentials key generation (:kconfig:option:`CONFIG_TLS_CREDENTIALS_KEYGEN`) is enabled.
  * The :ref:`lib_dect_tethering` library (:kconfig:option:`CONFIG_DECT_TETHER_IPV6_LIB`, :ref:`experimental <software_maturity>`) that turns a DECT NR+ uplink into an IPv6 gateway (GW) for a tethered host on Ethernet, without relying on host-side SLAAC.
    It performs the following operations:

    * Sends ICMPv6 Router Advertisements (default router, RDNSS, Managed flag, PIO with ``A=0``/``L=0``) so that the host uses DHCPv6 for addressing.
    * Provides a built-in minimal DHCPv6 server (UDP 547) that offers ULA and delegated GUA ``/128`` addresses derived from the DECT NR+ interface.
    * Optionally forwards IPv6 mDNS (UDP 5353) between the Ethernet and DECT NR+ interfaces through an ``AF_PACKET`` tap.

  * The :ref:`dect_rpc` library (:kconfig:option:`CONFIG_DECT_NR_RPC`, :ref:`experimental <software_maturity>`) that offloads the DECT NR+ modem and L2 stack to the nRF91 device while an external MCU keeps a standard Zephyr ``net_if`` over :ref:`nrf_rpc` (UART by default).
    It provides the following:

    * A client role that mirrors server ``dect0`` IPv6 addresses, link state, and MTU, and tunnels send and receive over RPC.
      With :kconfig:option:`CONFIG_DECT_NR_RPC_CONN_MGR`, Connection Manager on the tunneled ``net_if`` proxies connect/disconnect to the server.
      The DECT association policy remains on the nRF91 device, with L4 events from the mirrored interface state.
    * A server role on :kconfig:option:`CONFIG_NET_L2_DECT` (:kconfig:option:`CONFIG_DECT_NR_RPC_SERVER`) that injects client traffic into the DECT NR+ path, forwards IPv6 RX and link state to an active client, and drives Connection Manager connect and disconnect on server ``dect0`` when :kconfig:option:`CONFIG_NET_L2_DECT_CONN_MGR` is enabled.
    * Optional remote ``dect`` L2 shell over RPC (:kconfig:option:`CONFIG_DECT_NR_RPC_SHELL`, :kconfig:option:`CONFIG_DECT_L2_SHELL_RPC`).

    See the :ref:`dect_rpc_sample` sample for a two-board nRF54L15 + nRF9151 reference design.

  * The DECT ICMPv6 ping shell library (:kconfig:option:`CONFIG_DECT_ICMP_PING_LIB`), which provides ICMPv6 ping functionality for use from shell commands.
    The functionality was extracted from the ``ping`` command of the :ref:`dect_shell_application` application into a reusable library.
    It supports hostname resolution, configurable echo request parameters (such as count, interval, and payload size), round-trip time (RTT) statistics, and cancelling an ongoing ping using a :c:struct:`k_poll_signal`.
    Shell output is handled through the shared :c:struct:`dect_net_lib_shell_print_fns` API (:file:`dect_net_lib_shell.h`).

* :ref:`lib_nrf_cloud_pgps` library:

  * Added support for storing predictions in MRAM.
  * Updated to use a new parser for assistance data.
  * Removed the dependency on the :kconfig:option:`CONFIG_MODEM_INFO` and :kconfig:option:`CONFIG_MODEM_INFO_ADD_NETWORK` Kconfig options.

* :ref:`lib_nrf_cloud_agnss` library:

  * Updated to use a new parser for assistance data.
  * Removed the dependency on the :kconfig:option:`CONFIG_MODEM_INFO` and :kconfig:option:`CONFIG_MODEM_INFO_ADD_NETWORK` Kconfig options.
    Applications that supply the network information themselves, for example through the ``net_info`` field of the :c:struct:`nrf_cloud_coap_agnss_request` structure, no longer need to enable the :ref:`modem_info_readme` library.

* :ref:`lib_nrf_cloud` library:

  * Added:

    * Application-provided JWT generation, enabled with the :kconfig:option:`CONFIG_NRF_CLOUD_JWT_SOURCE_APP` Kconfig option.
      This allows applications communicating with an nRF91 modem over an external link to keep JWT signing in the modem.
    * On-device key and CSR generation, enabled with the :kconfig:option:`CONFIG_NRF_CLOUD_CREDENTIALS_KEYGEN` Kconfig option.
      The device private key is generated in PSA as a persistent, non-exportable key and referenced for TLS by its key ID, so it never leaves the device.
      See :ref:`lib_nrf_cloud_credentials_keygen` for more information.
    * The :kconfig:option:`CONFIG_NRF_CLOUD_COAP_SEND_TIMEOUT_SEC` Kconfig option to set a send timeout on the nRF Cloud CoAP socket.
      Previously, when ``SO_KEEPOPEN`` was in use, a send could block indefinitely when the modem send buffer was full, for example, after losing LTE coverage.
      The default timeout is 20 seconds.
    * The ``dist`` field to the :c:struct:`nrf_cloud_location_config` structure.
      It sets the maximum distance between the Wi-Fi and cellular locations in a CoAP location request.
      If the distance is exceeded, nRF Cloud returns the cellular location.
    * Support for TLS 1.3 over the native networking stack, enabled by default with the :kconfig:option:`CONFIG_NRF_CLOUD_TLS_1_3` Kconfig option.
      TLS 1.2 stays enabled as a fallback.

  * Updated:

    * The logging of location requests that nRF Cloud cannot resolve (error code ``40410``).
      Instead of several errors, the library now logs a single warning, as this can happen in normal circumstances, for example, with unknown Wi-Fi access points.
    * The :c:enumerator:`NRF_CLOUD_LOCATION_WIFI_AP_CNT_MIN` to ``1`` to reflect the improvements on the service side.

  * Fixed:

    * An issue where the library would always attempt an IPv6 connection to nRF Cloud, even if the device had no IPv6 address.
      This led to delays of seconds or tens of seconds, as well as unnecessary traffic and warnings.
      The library now checks for its own IPv6 (or IPv4) address before attempting a connection over that address family.
    * An issue where the :c:func:`nrf_cloud_pending_fota_job_process` function always requested a reboot after a modem delta FOTA update.
      A reboot is no longer requested if the reported DFU result shows that the modem is running, with either the updated or the previous firmware.

* :ref:`lib_mqtt_helper` library:

  * Added:

    * The experimental :kconfig:option:`CONFIG_MQTT_HELPER_CREDENTIALS_KEYGEN` Kconfig option to use a private key that is generated on the device.
      The key is generated with the TLS credentials key generation of Zephyr (:kconfig:option:`CONFIG_TLS_CREDENTIALS_KEYGEN`).
      The option and the :kconfig:option:`CONFIG_MQTT_HELPER_PROVISION_CERTIFICATES` Kconfig option exclude each other.
      The :kconfig:option:`CONFIG_MQTT_HELPER_PROVISION_CERTIFICATES` Kconfig option remains the default.
    * The :kconfig:option:`CONFIG_MQTT_HELPER_CREDENTIALS_NONE` Kconfig option for applications that install the TLS credentials themselves.
      It replaces disabling the :kconfig:option:`CONFIG_MQTT_HELPER_PROVISION_CERTIFICATES` Kconfig option.
      See the :ref:`lib_aws_iot` and :ref:`lib_azure_iot_hub` libraries for how to generate the key and obtain the device certificate.

  * Fixed:

    * An issue where the library could stop after one resolved broker address.
      The library now iterates all resolved IPv4/IPv6 addresses.
      In dual-stack builds, the library resolves the broker only for the address families that the Connection Manager reports as ready.
    * An issue where the library did not read a received message from the socket when the message was larger than the value of the :kconfig:option:`CONFIG_MQTT_HELPER_PAYLOAD_BUFFER_LEN` Kconfig option.
      The next read from the MQTT connection failed.
      The library now drops the payload of such a message, keeps the connection and reports the :c:enumerator:`MQTT_HELPER_ERROR_MSG_SIZE` error.
    * An issue where the library logged errors and could call the ``on_disconnect`` callback twice when the network interface went down during an open MQTT connection.

* :ref:`lib_downloader` library:

  * Updated the library to skip the host lookup for an address family that is not ready.

* :ref:`lib_rest_client` library:

  * Updated:

    * The library to resolve the host only for the address families that the Connection Manager reports as ready.
    * The library to try the next resolved address of the host if the connection fails.

* :ref:`lib_nrf_provisioning` library:

  * Added a configurable heap allocator for the library's dynamic allocations, selected with the :kconfig:option:`CONFIG_NRF_PROVISIONING_HEAP_KERNEL` (default) and :kconfig:option:`CONFIG_NRF_PROVISIONING_HEAP_SYSTEM` Kconfig options.
  * Updated:

    * The CoAP client to resolve the host only for the address families that the Connection Manager reports as ready, in dual-stack builds.
    * The CoAP client to try the next resolved address of the host if the connection fails.
    * The library to send the :c:enumerator:`NRF_PROVISIONING_EVENT_FATAL_ERROR` event when the modem fails to generate the attestation token for an unclaimed device.
      Previously, the :c:enumerator:`NRF_PROVISIONING_EVENT_FAILED_DEVICE_NOT_CLAIMED` event was sent without a token.

* :ref:`lib_azure_fota` library:

  * Updated the library documentation with a description of each field of the ``firmware`` object, including ``jobId`` and a path with a shared access signature (SAS) for Azure Blob Storage.

* :ref:`lib_aws_fota` library:

  * Added:

    * The :c:enum:`aws_fota_error_cause` enumeration and the ``cause`` field in the :c:struct:`aws_fota_event` structure.
      The field is set when the :c:enumerator:`AWS_FOTA_EVT_ERROR` event is sent, and reports why the FOTA job failed.

  * Updated:

    * The job execution update that marks a job as ``FAILED`` to report the failure in the AWS IoT Jobs ``statusDetails`` field, as ``{"reason":"<cause>","progress":"<percentage>"}``, instead of sending ``null``.
      This makes it possible to diagnose a failed update from the AWS IoT Jobs console without a serial log from the device.
    * The handling of a job message that is larger than the :kconfig:option:`CONFIG_AWS_FOTA_PAYLOAD_SIZE` Kconfig option.
      If the library can identify the job in the beginning of the message, it now sets the job execution to ``FAILED`` with the ``PAYLOAD_TOO_LARGE`` reason in the status details.
      AWS IoT Jobs then does not send the job again.
    * By increasing the default value of the :kconfig:option:`CONFIG_AWS_FOTA_PAYLOAD_SIZE` Kconfig option from 1350 to 4096 bytes, so that a job message with a presigned URL fits in the buffer.

  * Fixed an issue where a job message that was larger than the :kconfig:option:`CONFIG_AWS_FOTA_PAYLOAD_SIZE` Kconfig option closed the MQTT connection, which made the :ref:`aws_iot` reboot in a loop.
    The library now drops the message, keeps the connection and reports the :c:enumerator:`AWS_FOTA_ERROR_CAUSE_PAYLOAD_TOO_LARGE` error cause to the application.

  * Removed the variable-length arrays that were used to log the received job document and topic when the :kconfig:option:`CONFIG_AWS_FOTA_LOG_LEVEL_DBG` Kconfig option is enabled.
    The job document is now logged as a hexdump of at most 256 bytes, which does not use the stack.

* :ref:`lib_aws_iot` library:

  * Added documentation describing how the library receives direct messages sent with the AWS IoT Core ``SendDirectMessage`` API.

  * Updated:

    * The :c:enumerator:`AWS_IOT_EVT_FOTA_ERROR` event to report the cause of the FOTA failure in the ``data.err`` field, as a value of the :c:enum:`aws_fota_error_cause` enumeration.
      Previously, the event carried no payload.
    * The library to enable the TLS Server Name Indication (SNI) extension (:kconfig:option:`CONFIG_MBEDTLS_SSL_SERVER_NAME_INDICATION`) by default when Mbed TLS is used.
      AWS IoT Core rejects TLS connections without SNI, so the TLS handshake failed for applications that did not enable the option.

* :ref:`lib_azure_iot_hub` library:

  * Updated:

    * The API documentation of the :c:func:`azure_iot_hub_connect` and :c:func:`azure_iot_hub_dps_start` functions to describe the positive error code that they return when the host name cannot be resolved.
    * The documentation of the :c:func:`aws_iot_connect` function to list the positive error code that it returns when the broker host name cannot be resolved.
    * The library to enable the TLS Server Name Indication (SNI) extension (:kconfig:option:`CONFIG_MBEDTLS_SSL_SERVER_NAME_INDICATION`) by default when Mbed TLS is used.
      Azure IoT Hub rejects TLS connections without SNI, so applications that did not enable the option failed to connect.

  * Fixed:

    * An issue where a non-shadow topic containing a Device Shadow operation name, such as ``update/delta``, was reported as a shadow topic.
    * An issue where named shadow topics and other AWS reserved topics were reported as classic shadow topics.
      This happened when the topic ended with a classic shadow operation.
    * An issue where the device did not load the stored DPS assignment after a reboot when the NVS settings backend was used.
      The device then ran the DPS registration again.

* :ref:`lib_modem_antenna`:

  * Updated the library to be enabled by default on the Thingy:91 X.

  * Removed support for the nRF9160 DK, the nRF9161 DK, and the Thingy:91.

* :ref:`lib_fota_download` library:

  * Added the :c:func:`fota_download_start_params` function and the :c:struct:`fota_download_params` structure to select the MCUboot image pair that a download updates.
    Use them when MCUboot has more than one updateable image pair (:kconfig:option:`CONFIG_UPDATEABLE_IMAGE_NUMBER` greater than ``1``).
    The other start functions keep using image pair ``0``.

Libraries for NFC
-----------------

* Fixed an issue where calling the NFC platform callback in the :file:`platform_internal_thread` file with zero-length data and ``copy_data`` enabled could corrupt the ring buffer and cause incorrect header parsing in the consumer thread.
* Removed support for the nRF52 Series devices in the NFC subsystem and library.

* :ref:`nfc_ndef_parser_readme`:

  * Fixed an issue where parsing a malformed long-format NDEF record could produce an incorrect payload length.
    The parser now validates type, ID, and payload lengths against the remaining input buffer.

nRF RPC libraries
-----------------

* :ref:`nrf_rpc_ipc_readme` library:

  * Added:

    * Support for deferred processing of received IPC Service packets in a dedicated thread.
      This is required for the IPC Service backends that invoke the receive callback from an interrupt context, like ICBMSG, because the nRF RPC core expects to be called from a thread context.
      The :kconfig:option:`CONFIG_NRF_RPC_IPC_SERVICE_RX_THREAD` Kconfig option is used to enable this feature.
    * Support for zero-copy IPC Service TX buffers, selected with the :kconfig:option:`CONFIG_NRF_RPC_IPC_SERVICE_TX_ZERO_COPY` Kconfig option.
      This is used to avoid using heap and copying packet data into IPC-owned buffers before transmission.
      You can use this feature with IPC service backends that support zero-copy transmission, like ICBMSG.

Other libraries
---------------

* Added:

  * The :ref:`lib_nrf71_idle_power` library to reduce the System ON idle current of an nRF71 Series application core by applying a configurable RAM retention level at boot and enabling the device power management options needed for peripherals to suspend while idle.
    The library also provides the :c:func:`nrf71_idle_power_suspend_console` and :c:func:`nrf71_idle_power_resume_console` functions, which suspend and resume the console or UART device during an application's idle period, for use by any sample that requires the lowest possible idle current.
  * The :ref:`lib_ironside_se_event_dispatcher` library to dispatch the events reported by IronSide SE, such as access errors and CELL domain resets, to multiple handlers in the application.
  * The :ref:`vtf_monitoring` subsystem for battery voltage, temperature, and frequency monitoring used by the nRF Wi-Fi subsystem.
  * The :ref:`lib_rtfw` proof-of-concept library for executing bounded, latency-sensitive operations in an application-core zero-latency interrupt.

* :ref:`lib_ram_pwrdn` library:

  * Added support for the nRF54LC10A SoC.

* :ref:`lib_hw_id` library:

  * Added UUID support for the nRF54L Series and the nRF5340 SoC.

* :ref:`event_manager_proxy` library:

  * Added support for the IPC service RX buffer holding.
    If the IPC service backend supports it, the library now holds the received IPC buffer instead of allocating a heap buffer and copying the event into it.
    This avoids the overhead of memory allocation and copying, and enables the IPC flow control, because the sending core stops sending new events when the receiving core does not release the held buffers on time.

* :ref:`lib_date_time` library:

  * Updated:

    * The library to resolve the NTP servers only for the address families that the Connection Manager reports as ready.
    * The library to query the next resolved address of an NTP server if the query fails.

  * Fixed an issue where periodic time updates stopped permanently if the time was obtained, for example, from an ``%XTIME`` notification shortly before a scheduled update.

* :ref:`dult_readme` library:

  * Added:

    * The DULT API variant v2 (:kconfig:option:`CONFIG_DULT_API_VARIANT_V2`), which supports registering more than one accessory-locating network at the same time.
      The :kconfig:option:`CONFIG_DULT_USER_MAX` Kconfig option sets the maximum number of registered networks.
      See the :ref:`ug_dult` guide for details.
      The following API elements are exclusive to this variant:

      * The :c:func:`dult_user_unregister` function for performing the final teardown of a registered user.
        In contrast, the :c:func:`dult_reset` function only releases the association and keeps the user registered.
      * The :c:func:`dult_multi_user_cb_register` function for notifying the registered users about the DULT association arbitration outcome.
      * The :c:func:`dult_multi_user_conn_claim` function for routing the Accessory Non-owner Service operations that arrive before the DULT association to the DULT user that owns the Bluetooth connection.

    * The :c:func:`dult_user_is_associated` and :c:func:`dult_is_any_associated` functions for checking the DULT association state.
    * The :c:func:`dult_bt_adv_data_fill` function and the :c:struct:`dult_bt_adv_data` structure for serializing the DULT location-enabled advertising payload.
    * The :c:struct:`dult_bt_anos_cb` callback structure and the :c:func:`dult_bt_anos_cb_register` function that let a network layered on top of DULT override the default separated-state access gate for the Accessory Information operations.
    * The :kconfig:option:`CONFIG_DULT_BT_ANOS_HIDDEN_MODE` Kconfig option for hiding the accessory non-owner service (ANOS) when no DULT user is registered.
      See the :ref:`ug_dult_anos_hidden_mode` section of the :ref:`ug_dult` guide for details.
    * Support for the optional ``Get_Network_Version`` operation through the new ``network_version`` field of the :c:struct:`dult_user` structure.
    * The :kconfig:option:`CONFIG_DULT_ACCESSORY_TYPE_SMALL` and :kconfig:option:`CONFIG_DULT_ACCESSORY_TYPE_LARGE` Kconfig options for declaring the accessory size.
      The declared size controls whether the mandatory accessory capabilities are enforced during the DULT user registration.
    * A runtime override of the motion detector test timing through the :c:func:`dult_test_motion_detector_separated_ut_period_set` function.
      This override is available when you enable the :kconfig:option:`CONFIG_DULT_MOTION_DETECTOR_TEST_MODE` Kconfig option.

  * Updated:

    * The DULT public headers by moving them to a dedicated :file:`include/dult/` directory.
      Include :file:`dult/dult.h` instead of the deprecated :file:`dult.h`.
    * The ``struct dult_firmware_version`` structure by renaming it to :c:struct:`dult_version`.
      The deprecated :file:`dult.h` header still provides the ``dult_firmware_version`` alias to maintain backward compatibility.

  * Deprecated the DULT API variant v1 (:kconfig:option:`CONFIG_DULT_API_VARIANT_V1`), which remains the default for backward compatibility.

Shell libraries
---------------

* Fixed a potential lockup in the NUS shell transport after a Bluetooth disconnect.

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

* :ref:`nrf_profiler_script` script:

  * Added the ``-o <float>`` / ``--offset`` argument to the :file:`merge_data.py` script.
    The argument accepts a floating-point peripheral synchronization event offset in microseconds and is applied before clock drift compensation.
    This allows tuning merged results for the repeatable, constant delays.

Integrations
============

This section provides detailed lists of changes by :ref:`integration <integrations>`.

Google Fast Pair integration
----------------------------

* Updated the :ref:`Google Fast Pair integration <ug_bt_fast_pair_integration>` guide to describe how the FHN extension claims and releases the DULT association in each DULT API variant.
  The guide also describes how to handle the new :c:member:`bt_fast_pair_fhn_info_cb.dult_ownership_state_changed` callback when your product registers multiple accessory-locating networks.

* Removed the nRF53 Series-specific information from the :ref:`Google Fast Pair integration <ug_bt_fast_pair_integration>` guide, following the removal of the nRF52 and nRF53 Series support from the Fast Pair samples.

Memfault integration
--------------------

* Added support for setting the Memfault project key at runtime using the :kconfig:option:`CONFIG_MEMFAULT_PROJECT_KEY_SETTINGS` Kconfig option.

* Updated Memfault to version 1.49.0.
  See the `Memfault firmware SDK changelog`_ for details.

* Removed:

  * The ``CONFIG_MEMFAULT_NCS_PROVISION_CERTIFICATES`` Kconfig option from nRF91x targets.
    Certificate provisioning for nRF91x targets is now handled automatically by the `Memfault firmware SDK`_.
    The option remains available for nRF7002 targets, which do not have automatic certificate provisioning.
  * Support for the nRF9160 DK, the nRF9161 DK, and the Thingy:91 in the :ref:`snippet-memfault-coredump` snippet.

* Deprecated the ``CONFIG_MEMFAULT_NCS_PROJECT_KEY`` Kconfig option in favor of the Memfault SDK-native ``CONFIG_MEMFAULT_PROJECT_KEY`` option.

AVSystem integration
--------------------

|no_changes_yet_note|

nRF Cloud integration
---------------------

* Added:

  * A ``memfaultModemKey`` control key in the Device Shadow, enabling the Memfault modem FOTA project key to be provisioned at runtime through Device Shadow updates.
    This is applied using the :c:func:`memfault_zephyr_fota_modem_project_key_set` function and requires the :kconfig:option:`CONFIG_MEMFAULT_FOTA_MODEM_UPDATE` Kconfig option to be enabled.
  * The :c:func:`nrf_cloud_coap_pdn_context_id_set` function to select an LTE PDP context for future nRF Cloud CoAP connections.
    The context ID is mapped to a PDN ID with an AT command on every connection for DNS lookups and socket binding.
  * The :c:member:`nrf_cloud_fota_poll_ctx.pdn_context_id` member to select the LTE PDP context used by the FOTA polling helpers of the :ref:`lib_nrf_cloud` library to download firmware images.
  * The :kconfig:option:`CONFIG_NRF_CLOUD_FOTA_POLL_JOB_CHECK_PROGRESS_THRESHOLD` Kconfig option to the :ref:`lib_nrf_cloud` FOTA polling helpers, allowing the progress-based FOTA job re-check to be configured or disabled.

* Updated the :c:func:`nrf_cloud_modem_info_json_encode` function to no longer query the modem when no information is to be set, that is, when all sections are :c:enumerator:`NRF_CLOUD_INFO_NO_CHANGE` or :c:enumerator:`NRF_CLOUD_INFO_CLEAR`.

* Fixed:

  * A memory leak in the :ref:`lib_nrf_cloud` FOTA polling helpers where the temporary job info returned by each FOTA job check was not released on all code paths.
  * A memory leak when decoding nRF Cloud device shadow delta and transform responses.

CoreMark integration
--------------------

|no_changes_yet_note|

DULT integration
----------------

* Updated the :ref:`ug_dult` guide to describe both DULT API variants, the multi-user coexistence workflow, and the serialization of the location-enabled advertising payload.
  The guide also describes the Accessory Non-owner Service access policy, including access before the accessory is associated with an accessory-locating network.

MCUboot
=======

The MCUboot fork in |NCS| (``sdk-mcuboot``) contains all commits from the upstream MCUboot repository up to and including ``8d14eebfe0b7402ebdf77ce1b99ba1a3793670e9``, with some |NCS| specific additions.

The code for integrating MCUboot into |NCS| is located in the :file:`ncs/nrf/modules/mcuboot` folder.

The following list summarizes both the main changes inherited from upstream MCUboot and the main changes applied to the |NCS| specific additions:

* Added:

  * Support for the nRF54LC10A and nRF54LS05A SoCs.
  * ECIES-P-256 encrypted image support when using :kconfig:option:`CONFIG_BOOT_ECDSA_NRF_OBERON`, with the ocrypto software backend used instead of TinyCrypt.
  * ECIES-P-256 encrypted image support for the :kconfig:option:`CONFIG_BOOT_ECDSA_PSA` path by auto-selecting the required PSA algorithms.
  * Support for multiple image verification keys compiled into MCUboot.
    The :kconfig:option:`CONFIG_BOOT_SIGNATURE_KEY_FILE` Kconfig option accepts a comma-separated list of PEM files.
    Only public key material is embedded in the bootloader image.
    This enables a production or development signing custody model in which, for example, an updatable development bootloader can boot images signed with either key while a production bootloader embeds only the production verification key.
    MCUboot ``imgtool`` adds the ``keyinfo`` subcommand and ``--name-suffix`` for ``getpub`` and ``getpubhash``, which support the multiple keys embedded in the bootloader image.

* Updated:

  * The :kconfig:option:`CONFIG_BOOT_ECDSA_NRF_OBERON` Kconfig option to be the default ECDSA P-256 implementation for the nRF54LS05A and nRF54LS05B SoCs.
  * The ``--header-size`` imgtool parameter to accept ``auto`` as a value and automatically calculate the smallest possible header.
  * The sysbuild signing scripts for nRF5340 network core to automatically use the smallest needed MCUboot image header instead of the :kconfig:option:`CONFIG_ROM_START_OFFSET` Kconfig value, which has to account for proper VTOR alignment.
    The size of network core firmware image signed for MCUboot is reduced by 480 bytes.
  * The default :kconfig:option:`CONFIG_PSA_CORE_LITE` configuration to use the same size optimization as NSIB when the signature algorithm is Ed25519 and image encryption is disabled.
    This affects the default configuration of the nRF54L Series SoCs, except for the nRF54LS05 SoCs.

* Fixed:

  * An issue where key revocation might fail in multi-image configurations with KMU enabled.
  * An issue where MCUboot did not clear a serial recovery boot request after entering serial recovery when the :kconfig:option:`CONFIG_NRF_BOOT_SERIAL_BOOT_REQ` Kconfig option is enabled, causing the device to re-enter serial recovery on every reset instead of booting the application.
  * A bus fault in the custom type-length-value (TLV) validation hook when MCUboot runs in single-slot mode on the nRF54H20 SoC.
  * An issue where MCUboot did not validate image header size, image size, and protected TLV size against the boundaries of the flash partition that holds the installed image.
  * An issue where MCUboot serial recovery with progressive erase (:kconfig:option:`CONFIG_BOOT_ERASE_PROGRESSIVELY`) could erase the last image sector of a large upload when the image extended into the slot trailer area in external flash (for example, on the nRF54H20 SoC).

* Restored the :kconfig:option:`CONFIG_BOOT_ECDSA_NRF_OBERON` Kconfig option (for the Crypto implementation support), which was marked as deprecated in the previous release.

Zephyr
======

.. NOTE TO MAINTAINERS: All the Zephyr commits in the below git commands must be handled specially after each upmerge and each nRF Connect SDK release.

The Zephyr fork in |NCS| (``sdk-zephyr``) contains all commits from the upstream Zephyr repository up to and including ``7d46db352251f85a6bc7b5961fb8a86e2f3125e4``, with some |NCS| specific additions.

For the list of upstream Zephyr commits (not including cherry-picked commits) incorporated into |NCS| since the most recent release, run the following command from the :file:`ncs/zephyr` repository (after running ``west update``):

.. code-block:: none

   git log --oneline 7d46db3522 ^684c9e8f32

For the list of |NCS| specific commits, including commits cherry-picked from upstream, run:

.. code-block:: none

   git log --oneline manifest-rev ^7d46db3522

The current |NCS| main branch is based on revision ``7d46db3522`` of Zephyr.

.. note::
   For possible breaking changes and changes between the latest Zephyr release and the current Zephyr version, refer to the :ref:`Zephyr release notes <zephyr_release_notes>`.

Additions specific to |NCS|
---------------------------

* Updated the :file:`VERSION` file to follow the common version format structure.
  The common version file format structure is extended with a ``VERSION_METADATA`` field for |NCS|.

zcbor
=====

|no_changes_yet_note|

Documentation
=============

* Added:

  * The :ref:`kconfig:kconfig_diff` page, displaying differences between available Kconfig options across releases.
    To generate the new documentation page, set the ``KCONFIGDIFF`` CMake option to ``ON``.
  * The API Reference documentation set to serve as an entry point to doxygen-generated API documentation for various components.
  * An :guilabel:`Open in VS Code` button for each sample page.
    It lets you quickly open the sample and install the required version of the |NCS| toolchain.
  * The :ref:`lib_nrf_cloud_preconnect_provisioning` page, describing how to provision and onboard devices using nRF Cloud Utils.

* Updated:

  * The :ref:`install_ncs` page by adding a button for installing the |nRFVSC| with the latest stable release of the |NCS|.
    This has also simplified the structure of the page.
  * The :ref:`ug_wifi` documentation to make it agnostic to Nordic Semiconductor Wi-Fi devices by moving nRF70 Series specific pages, including Wi-Fi stack configuration and performance, Debugging, and Wi-Fi certification, under :ref:`ug_nrf70`.
  * The :ref:`thingy53_app_guide` page by removing the section about samples and applications that enable FOTA for Thingy:53 by default.
  * The :ref:`dfu_over_ble` page by removing the section about out-of-the-box point-to-point DFU over Bluetooth Low Energy on Thingy:53.
  * The :ref:`ug_bt_mesh_configuring` page by removing Thingy:53 as an example of a board with the Bluetooth LE Controller on a separate image.
  * The :ref:`ug_bt_mesh_configuring` page by adding the :ref:`ug_bt_mesh_configuring_lto` section.
  * The :ref:`ug_nrf54h20_ironside_se_snapshot` page by adding a note about the snapshot services limitations.
  * The :ref:`abi_compatibility` page by adding a section about |ISE| known issues.
  * The :ref:`ug_nrf70_features` page by moving the :ref:`ug_nrf70_features_hostap` section to the :ref:`ug_wifi_overview` page.
  * The :ref:`software_maturity_security_features_psa` section on the :ref:`software_maturity` page by changing the support level of the :ref:`nrf_oberon <crypto_drivers_oberon>` driver on the nRF54LS05A SoC from experimental to supported.
  * The :ref:`lib_mqtt_helper` library page with information about message delivery and resending unacknowledged QoS 1 messages.
  * The :ref:`lib_aws_iot` library page with information about message delivery and resending unacknowledged QoS 1 messages.
  * The :ref:`lib_azure_iot_hub` library page with information about message delivery and resending unacknowledged QoS 1 messages.
  * The :ref:`ug_nrf54h20_mcuboot_requests` page by adding figures that illustrate the initialization, read, clear, and write procedures of the bootloader requests module.
  * The :ref:`ug_nrf54h20_partitioning_merged` page by adding figures that illustrate the partition layouts, the bootchains, the radio core slot selection, and the image version dependencies.
  * The :ref:`ug_nrf54h20_mcuboot_manifest` page by adding figures that illustrate the manifest partitions and the manifest TLV structure, and by spelling out the term TLV.
  * The :ref:`ug_crypto_supported_features` page by moving the ``CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_*`` and ``CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_*`` configuration options from the :ref:`ug_crypto_supported_features_key_types` section to the :ref:`ug_crypto_supported_features_key_size` section under the new :ref:`ug_crypto_supported_features_ml_dsa_key_sizes` and :ref:`ug_crypto_supported_features_ml_kem_key_sizes` subsections.
  * The :ref:`ug_nrf54h20_gs` page by requiring the latest version of the ``nrfutil trace`` command instead of version 4.4.0.
  * The :ref:`ug_nrf54h20_logging` page by removing the ``--stdout`` option from the ``nrfutil trace stm`` command example, because the latest version of the ``nrfutil trace`` command no longer supports it, and by describing how to save the output to a file.
  * The :ref:`wifi_station_sample` sample page by renaming the RPU recovery sections to Wi-Fi recovery and by adding a section about power management testing on the nRF71 Series.
