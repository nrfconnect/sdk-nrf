.. _migration_3.5:

Migration notes for |NCS| v3.5.0 (Working draft)
################################################

.. contents::
   :local:
   :depth: 3

This document describes the changes required or recommended when migrating your application from |NCS| v3.4.0 to |NCS| v3.5.0.

.. HOWTO
   Add changes in the following format:
   Component (for example, application, sample or libraries)
   *********************************************************
   .. toggle::
      * Change1 and description
      * Change2 and description

.. _migration_3.5_required:

Required changes
****************

The following changes are mandatory to make your application work in the same way as in previous releases.

Build and configuration system
==============================

This section describes the changes related to the build and configuration system.

.. toggle::

   * Device Firmware Update (DFU) support for the nRF70 Series firmware patch has been removed, together with the following Kconfig options:

     * ``SB_CONFIG_DFU_MULTI_IMAGE_PACKAGE_WIFI_FW_PATCH``
     * ``SB_CONFIG_DFU_ZIP_WIFI_FW_PATCH``
     * ``CONFIG_NRF_WIFI_FW_PATCH_DFU``

     If your application enabled any of these options, remove them.
     The nRF70 Series firmware patch is no longer allocated a separate MCUboot update slot.
     If you set the :kconfig:option:`SB_CONFIG_MCUBOOT_UPDATEABLE_IMAGES` Kconfig option or a static partition layout explicitly for a firmware-patch build, reduce the number of updatable images by one and remove the now-unused update-slot partitions.
     Storing the nRF70 Series firmware patch in external flash using the :kconfig:option:`SB_CONFIG_WIFI_PATCHES_EXT_FLASH_XIP` or :kconfig:option:`SB_CONFIG_WIFI_PATCHES_EXT_FLASH_STORE` Kconfig option is not affected.

   .. _migration_3.5_hal_global_defines:

   * The HAL preprocessor symbols listed in :ref:`migration_3.4_hal_global_defines` are no longer defined globally.
     In the application code, replace references to the deprecated symbols with the corresponding Kconfig symbols or devicetree properties shown in the table.

     .. list-table:: HAL preprocessor symbols replacements
        :widths: 35 45 20
        :header-rows: 1

        * - Deprecated symbol
          - Replacement symbol
          - Notes
        * - ``NRF51``
          - :kconfig:option:`CONFIG_SOC_SERIES_NRF51`
          - Board-selected
        * - ``NRF51422_XXAA``
          - :kconfig:option:`CONFIG_SOC_NRF51822_QFAA`
          - Board-selected
        * - ``NRF51422_XXAB``
          - :kconfig:option:`CONFIG_SOC_NRF51822_QFAB`
          - Board-selected
        * - ``NRF51422_XXAC``
          - :kconfig:option:`CONFIG_SOC_NRF51822_QFAC`
          - Board-selected
        * - ``NRF52805_XXAA``
          - :kconfig:option:`CONFIG_SOC_NRF52805`
          - Board-selected
        * - ``NRF52810_XXAA``
          - :kconfig:option:`CONFIG_SOC_NRF52810`
          - Board-selected
        * - ``NRF52811_XXAA``
          - :kconfig:option:`CONFIG_SOC_NRF52811`
          - Board-selected
        * - ``NRF52820_XXAA``
          - :kconfig:option:`CONFIG_SOC_NRF52820`
          - Board-selected
        * - ``NRF52832_XXAA``
          - :kconfig:option:`CONFIG_SOC_NRF52832`
          - Board-selected
        * - ``NRF52833_XXAA``
          - :kconfig:option:`CONFIG_SOC_COMPATIBLE_NRF52833`
          - Board-selected
        * - ``NRF52840_XXAA``
          - :kconfig:option:`CONFIG_SOC_NRF52840`
          - Board-selected
        * - ``NRF5340_XXAA_APPLICATION``
          - :kconfig:option:`CONFIG_SOC_COMPATIBLE_NRF5340_CPUAPP`
          - Board-selected
        * - ``NRF5340_XXAA_NETWORK``
          - :kconfig:option:`CONFIG_SOC_COMPATIBLE_NRF5340_CPUNET`
          - Board-selected
        * - ``NRF54H20_XXAA``
          - :kconfig:option:`CONFIG_SOC_NRF54H20_CPUAPP`, :kconfig:option:`CONFIG_SOC_NRF54H20_CPURAD`, :kconfig:option:`CONFIG_SOC_NRF54H20_CPUPPR`, or :kconfig:option:`CONFIG_SOC_NRF54H20_CPUFLPR`
          - Board-selected
        * - ``NRF54L05_XXAA``
          - :kconfig:option:`CONFIG_SOC_NRF54L05_CPUAPP` or :kconfig:option:`CONFIG_SOC_NRF54L05_CPUFLPR`
          - Board-selected
        * - ``DEVELOP_IN_NRF54L15``
          - :kconfig:option:`CONFIG_SOC_NRF54L05_DEVELOP_IN_NRF54L15` or :kconfig:option:`CONFIG_SOC_NRF54L10_DEVELOP_IN_NRF54L15`
          - Board-selected
        * - ``NRF54L10_XXAA``
          - :kconfig:option:`CONFIG_SOC_NRF54L10_CPUAPP` or :kconfig:option:`CONFIG_SOC_NRF54L10_CPUFLPR`
          - Board-selected
        * - ``NRF54L15_XXAA``
          - :kconfig:option:`CONFIG_SOC_NRF54L15_CPUAPP`, :kconfig:option:`CONFIG_SOC_NRF54L15_CPUFLPR`, or :kconfig:option:`CONFIG_SOC_COMPATIBLE_NRF54L15`
          - Board-selected
        * - ``NRF54LC10A_XXAA``
          - :kconfig:option:`CONFIG_SOC_NRF54LC10A_CPUAPP` or :kconfig:option:`CONFIG_SOC_NRF54LC10A_CPUFLPR`
          - Board-selected
        * - ``DEVELOP_IN_NRF54LM20B``
          - :kconfig:option:`CONFIG_SOC_NRF54LM20A_DEVELOP_IN_NRF54LM20B`
          - Board-selected
        * - ``NRF54LM20A_XXAA``
          - :kconfig:option:`CONFIG_SOC_NRF54LM20A_CPUAPP`, :kconfig:option:`CONFIG_SOC_NRF54LM20A_CPUFLPR`, or :kconfig:option:`CONFIG_SOC_COMPATIBLE_NRF54LM20A`
          - Board-selected
        * - ``NRF7120_ENGA_XXAA``
          - :kconfig:option:`CONFIG_SOC_NRF7120_ENGA_CPUAPP`, :kconfig:option:`CONFIG_SOC_NRF7120_ENGA_CPUFLPR`, or :kconfig:option:`CONFIG_SOC_COMPATIBLE_NRF7120_ENGA`
          - Board-selected
        * - ``NRF54LM20B_XXAA``
          - :kconfig:option:`CONFIG_SOC_NRF54LM20B_CPUAPP` or :kconfig:option:`CONFIG_SOC_NRF54LM20B_CPUFLPR`
          - Board-selected
        * - ``NRF54LS05A_XXAA``
          - :kconfig:option:`CONFIG_SOC_NRF54LS05A_CPUAPP`
          - Board-selected
        * - ``DEVELOP_IN_NRF54LS05B``
          - :kconfig:option:`CONFIG_SOC_NRF54LS05A_DEVELOP_IN_NRF54LS05B`
          - Board-selected
        * - ``NRF54LS05B_XXAA``
          - :kconfig:option:`CONFIG_SOC_NRF54LS05B_CPUAPP`
          - Board-selected
        * - ``NRF54LV10A_XXAA``
          - :kconfig:option:`CONFIG_SOC_NRF54LV10A_CPUAPP` or :kconfig:option:`CONFIG_SOC_NRF54LV10A_CPUFLPR`
          - Board-selected
        * - ``NRF9120_XXAA``
          - :kconfig:option:`CONFIG_SOC_NRF9120`
          - Board-selected
        * - ``NRF9160_XXAA``
          - :kconfig:option:`CONFIG_SOC_NRF9160`
          - Board-selected
        * - ``NRF9220_XXAA``
          - :kconfig:option:`CONFIG_SOC_NRF9251_CPUAPP`, :kconfig:option:`CONFIG_SOC_NRF9251_CPUPPR`, or :kconfig:option:`CONFIG_SOC_NRF9251_CPUFLPR`
          - Board-selected
        * - ``NRF_APPLICATION``
          - Matching ``CONFIG_SOC_*_CPUAPP`` symbol for your board target (for example, :kconfig:option:`CONFIG_SOC_NRF54LC10A_CPUAPP` or :kconfig:option:`CONFIG_SOC_NRF9251_CPUAPP`)
          - Board-selected
        * - ``NRF_FLPR``
          - Matching ``CONFIG_SOC_*_CPUFLPR`` symbol for your board target (for example, :kconfig:option:`CONFIG_SOC_NRF54LC10A_CPUFLPR` or :kconfig:option:`CONFIG_SOC_NRF9251_CPUFLPR`)
          - Board-selected
        * - ``NRF_RADIOCORE``
          - :kconfig:option:`CONFIG_SOC_NRF54H20_CPURAD`
          - Board-selected
        * - ``NRF_PPR``
          - :kconfig:option:`CONFIG_SOC_NRF54H20_CPUPPR` or :kconfig:option:`CONFIG_SOC_NRF9251_CPUPPR`
          - Board-selected
        * - ``NRF_TRUSTZONE_NONSECURE``
          - :kconfig:option:`CONFIG_ARM_NONSECURE_FIRMWARE`
          - Board-selected for non-secure firmware images
        * - ``ENABLE_APPROTECT``
          - :kconfig:option:`CONFIG_NRF_APPROTECT_LOCK`
          - Kconfig
        * - ``ENABLE_APPROTECT_USER_HANDLING``
          - :kconfig:option:`CONFIG_NRF_APPROTECT_USER_HANDLING`
          - Kconfig
        * - ``ENABLE_AUTHENTICATED_APPROTECT``
          - :kconfig:option:`CONFIG_NRF_APPROTECT_USER_HANDLING`
          - Set together with ``ENABLE_APPROTECT_USER_HANDLING``
        * - ``ENABLE_SECURE_APPROTECT``
          - :kconfig:option:`CONFIG_NRF_SECURE_APPROTECT_LOCK`
          - Kconfig
        * - ``ENABLE_SECUREAPPROTECT``
          - :kconfig:option:`CONFIG_NRF_SECURE_APPROTECT_LOCK`
          - Alias of ``ENABLE_SECURE_APPROTECT``
        * - ``ENABLE_SECURE_APPROTECT_USER_HANDLING``
          - :kconfig:option:`CONFIG_NRF_SECURE_APPROTECT_USER_HANDLING`
          - Kconfig
        * - ``ENABLE_AUTHENTICATED_SECUREAPPROTECT``
          - :kconfig:option:`CONFIG_NRF_SECURE_APPROTECT_USER_HANDLING`
          - Set together with ``ENABLE_SECURE_APPROTECT_USER_HANDLING``
        * - ``ENABLE_TRACE``
          - :kconfig:option:`CONFIG_NRF_TRACE_PORT`
          - Kconfig
        * - ``ENABLE_SWO``
          - :kconfig:option:`CONFIG_LOG_BACKEND_SWO`
          - Kconfig
        * - ``NRF_SKIP_FICR_NS_COPY_TO_RAM``
          - :kconfig:option:`CONFIG_SOC_NRF5340_CPUAPP` or :kconfig:option:`CONFIG_SOC_SERIES_NRF91`
          - Implicit for these targets, use Kconfig checks instead of the define
        * - ``NRF_SKIP_CLOCK_CONFIGURATION``
          - :kconfig:option:`CONFIG_NRF_SKIP_CLOCK_CONFIG`
          - Kconfig
        * - ``NRF_DISABLE_FICR_TRIMCNF``
          - :kconfig:option:`CONFIG_SOC_NRF54LX_DISABLE_FICR_TRIMCNF`
          - Kconfig
        * - ``NRF_SKIP_TAMPC_SETUP``
          - :kconfig:option:`CONFIG_SOC_NRF54LX_SKIP_TAMPC_SETUP`
          - Kconfig
        * - ``NRF_SKIP_GLITCHDETECTOR_DISABLE``
          - :kconfig:option:`CONFIG_SOC_NRF54LX_SKIP_GLITCHDETECTOR_DISABLE`
          - Kconfig
        * - ``NRF54L_CONFIGURATION_56_ENABLE``
          - :kconfig:option:`CONFIG_SOC_NRF54L_ANOMALY_56_WORKAROUND`
          - Kconfig, enabled by default on nRF54L Series SoCs
        * - ``NRF91_ERRATA_36_ENABLE_WORKAROUND``
          - ``CONFIG_NRF91_ANOMALY_36_WORKAROUND``
          - TF-M build configuration
        * - ``NRF_CONFIG_NFCT_PINS_AS_GPIOS``
          - ``nfct-pins-as-gpios`` property on the ``uicr`` or ``nfct`` devicetree node
          - Devicetree
        * - ``NRF_CONFIG_GPIO_AS_PINRESET``
          - ``gpio-as-nreset`` property on the ``uicr`` devicetree node
          - Devicetree
        * - ``NRF_CONFIG_SWD_PINS_AS_GPIOS``
          - ``swd-pins-as-gpios`` property on the ``tampc`` devicetree node
          - Devicetree
        * - ``NRF_CONFIG_CPU_FREQ_MHZ``
          - Devicetree ``clock-frequency`` on the ``hfpll`` or ``cpuapp`` node, or :kconfig:option:`CONFIG_TFM_CPU_FREQ_MHZ` in TF-M builds
          - Derived from devicetree or TF-M Kconfig

     Alternatively, include :file:`mdk_config.h` in the source files that still need the HAL preprocessor symbols.
     The header provides mapping between the Kconfig symbols or devicetree properties and corresponding HAL preprocessor symbols.

   * Partition Manager, which was deprecated in the |NCS| v3.3.0, has been removed.
     All boards and applications must now use DTS partitioning.
     For details about porting from |NCS| 3.3, see the :ref:`migration_partitions` page.

   * For the nRF54L Series devices, sysbuild now sets the :kconfig:option:`CONFIG_CRACEN_IKG_SEED_KMU_SLOT` Kconfig option in all images.
     Sysbuild takes the value from the :kconfig:option:`SB_CONFIG_CRACEN_IKG_SEED_KMU_SLOT` sysbuild Kconfig option, which is ``183`` by default.
     If you set :kconfig:option:`CONFIG_CRACEN_IKG_SEED_KMU_SLOT` in an image configuration, sysbuild overwrites it.
     Set :kconfig:option:`SB_CONFIG_CRACEN_IKG_SEED_KMU_SLOT` in the sysbuild configuration instead.
     Otherwise, the images use a different IKG seed and derive different keys.

Samples and applications
========================

This section describes the changes related to samples and applications.

.. _bt_fast_pair_migration_3.5:

Bluetooth Fast Pair samples
---------------------------

.. toggle::

   * The :ref:`fast_pair_locator_tag` and :ref:`fast_pair_input_device` samples no longer support the nRF52 and nRF53 Series devices.
     The following board targets have been removed from both samples:

     * ``nrf52dk/nrf52832``
     * ``nrf52840dk/nrf52840``
     * ``nrf5340dk/nrf5340/cpuapp``
     * ``nrf5340dk/nrf5340/cpuapp/ns``

     Additionally, the following board targets have been removed from the :ref:`fast_pair_locator_tag` sample:

     * ``nrf52833dk/nrf52833``
     * ``thingy53/nrf5340/cpuapp``
     * ``thingy53/nrf5340/cpuapp/ns``

     If your application is based on one of these samples and targets an nRF52 or nRF53 Series device, continue using the |NCS| v3.4.0 release or migrate your design to a supported nRF54L Series device.

.. _nrf_audio_migration_3.5:

nRF Audio
---------

.. toggle::

   * The Kconfig options defined in the :file:`applications/nrf_audio/src/bluetooth` directory now all use the ``NRF_AUDIO_BT_`` prefix.
     If you set any of these options in your own :file:`prj.conf` files, overlays, build scripts, or Kconfig files, update them as follows.
     Assigning an old name in a :file:`prj.conf` file, a configuration overlay, a board :file:`.conf` file, or a ``-DCONFIG_<name>=<value>`` build argument causes an undefined-symbol warning, which the build system treats as an error, and the configuration step aborts.
     References to an old name in Kconfig expressions (for example ``depends on``, ``default``, or ``if``) and in C code are not reported, because an undefined symbol evaluates to ``n`` or is undeclared.
     In those places, the old name silently has no effect.

     .. list-table::
        :header-rows: 1

        * - Old option name pattern
          - New option name pattern
        * - ``CONFIG_NRF_AUDIO_TRANSPORT_BIS``, ``CONFIG_NRF_AUDIO_TRANSPORT_CIS``, ``CONFIG_NRF_AUDIO_TRANSPORT_MODE``
          - ``CONFIG_NRF_AUDIO_BT_TRANSPORT_BIS``, ``CONFIG_NRF_AUDIO_BT_TRANSPORT_CIS``, ``CONFIG_NRF_AUDIO_BT_TRANSPORT_MODE``
        * - ``CONFIG_NRF_AUDIO_BLE_*``
          - ``CONFIG_NRF_AUDIO_BT_*``
        * - ``CONFIG_NRF_AUDIO_BROADCAST_*``, ``CONFIG_NRF_AUDIO_BAP_*``, ``CONFIG_NRF_AUDIO_USE_BROADCAST_*``
          - ``CONFIG_NRF_AUDIO_BT_BROADCAST_*``, ``CONFIG_NRF_AUDIO_BT_BAP_*``, ``CONFIG_NRF_AUDIO_BT_USE_BROADCAST_*``
        * - ``CONFIG_NRF_AUDIO_AURACAST``, ``CONFIG_NRF_AUDIO_BITRATE_BROADCAST_SRC``, ``CONFIG_NRF_AUDIO_SCAN_DELEGATOR``
          - ``CONFIG_NRF_AUDIO_BT_AURACAST``, ``CONFIG_NRF_AUDIO_BT_BITRATE_BROADCAST_SRC``, ``CONFIG_NRF_AUDIO_BT_SCAN_DELEGATOR``
        * - ``CONFIG_NRF_AUDIO_SET_IDENTITY_RESOLVING_KEY*``
          - ``CONFIG_NRF_AUDIO_BT_SET_IDENTITY_RESOLVING_KEY*``
        * - ``CONFIG_NRF_AUDIO_PRES_DLY_*``, ``CONFIG_NRF_AUDIO_PRES_DELAY_SRCH_*``, ``CONFIG_NRF_AUDIO_PREFERRED_*_PRES_DLY_US``
          - ``CONFIG_NRF_AUDIO_BT_PRES_DLY_*``, ``CONFIG_NRF_AUDIO_BT_PRES_DELAY_SRCH_*``, ``CONFIG_NRF_AUDIO_BT_PREFERRED_*_PRES_DLY_US``
        * - ``CONFIG_NRF_AUDIO_PAC_REC_PRINT``, ``CONFIG_NRF_AUDIO_CODEC_CAP_COUNT_MAX``
          - ``CONFIG_NRF_AUDIO_BT_PAC_REC_PRINT``, ``CONFIG_NRF_AUDIO_BT_CODEC_CAP_COUNT_MAX``
        * - ``CONFIG_NRF_AUDIO_VOL_*``
          - ``CONFIG_NRF_AUDIO_BT_VOL_*``
        * - ``CONFIG_NRF_AUDIO_CONTENT_CTRL_MEDIA``
          - ``CONFIG_NRF_AUDIO_BT_CONTENT_CTRL_MEDIA``
        * - ``CONFIG_NRF_AUDIO_EXT_ADV_*``, ``CONFIG_NRF_AUDIO_DEVICE_MANUFACTURER_ID``
          - ``CONFIG_NRF_AUDIO_BT_EXT_ADV_*``, ``CONFIG_NRF_AUDIO_BT_DEVICE_MANUFACTURER_ID``
        * - ``CONFIG_NRF_AUDIO_MGMT_ADV_STACK_SIZE``, ``CONFIG_NRF_AUDIO_MGMT_ADV_WQ_PRIO``
          - ``CONFIG_NRF_AUDIO_BT_MGMT_ADV_STACK_SIZE``, ``CONFIG_NRF_AUDIO_BT_MGMT_ADV_WQ_PRIO``
        * - ``CONFIG_NRF_AUDIO_GATEWAY_SCAN_MODE``, ``CONFIG_NRF_AUDIO_SCAN_MODE_*``
          - ``CONFIG_NRF_AUDIO_BT_GATEWAY_SCAN_MODE``, ``CONFIG_NRF_AUDIO_BT_SCAN_MODE_*``
        * - ``CONFIG_NRF_AUDIO_MGMT_CONNECT_BY*``
          - ``CONFIG_NRF_AUDIO_BT_MGMT_CONNECT_BY*``
        * - ``CONFIG_NRF_AUDIO_CONNECT_TO_BT_ADDR_LE_STR``
          - ``CONFIG_NRF_AUDIO_BT_CONNECT_TO_ADDR_LE_STR``
        * - ``CONFIG_NRF_AUDIO_BT_TESTING_BLE_ADDRESS_RANDOM``
          - ``CONFIG_NRF_AUDIO_BT_TESTING_ADDRESS_RANDOM``
        * - ``CONFIG_NRF_AUDIO_BT_BLE_LOG_*``
          - ``CONFIG_NRF_AUDIO_BT_LOG_*``
        * - ``CONFIG_NRF_AUDIO_<MODULE>_LOG_*`` for ``MGMT``, ``MGMT_ADV``, ``MGMT_SCAN``, ``CONTENT_CTRL``, ``CONTENT_CTRL_MEDIA``, ``RENDERING_AND_CAPTURE``, ``VOL``, ``BROADCAST_SOURCE``, ``BROADCAST_SINK``, ``UNICAST_SERVER``, ``UNICAST_CLIENT``, and ``SERVER_STORE``
          - ``CONFIG_NRF_AUDIO_BT_<MODULE>_LOG_*``

.. _matter_migration_3.5:

Matter
------

.. toggle::

   * All Matter samples, shared sample code, devicetree partition files, and Matter-specific snippets have been moved from ``sdk-nrf`` to the separate `Matter add-on <ncs-matter add-on repository_>`_ repository (``ncs-matter``).
     The Matter bridge and Thingy:53 weather station reference applications are also relocated into the add-on under :file:`ncs-matter/samples/`.

     If your project is based on a Matter sample or application from ``sdk-nrf`` v3.4.0 or earlier, you must migrate to the add-on structure to continue receiving sample updates.
     See :ref:`migration_sdk_nrf_to_ncs_matter` for the full migration guide, including path mapping tables, Kconfig symbol renames, devicetree include updates, snippet name changes, and workspace setup instructions.

.. _thread_migration_3.5:

Thread
------

.. toggle::

   * The |NCS| updates the OpenThread stack to `OpenThread v2026.10.0`_.

   * nRF52 Series is no longer supported for Thread.
     You cannot enable OpenThread on nRF52 SoCs in this release.
     Prebuilt OpenThread libraries for nRF52840 are removed from :ref:`nrfxlib:nrfxlib`.
     All :ref:`openthread_samples` also drop the nRF52 board targets, including ``nrf52840dk/nrf52840``, ``nrf52840dongle/nrf52840``, ``nrf52833dk/nrf52833``, and ``nrf21540dk/nrf52840``.

     If your product or application uses Thread on nRF52840 or another nRF52 device, stay on |NCS| v3.4.0 or migrate the design to a supported platform, such as the nRF5340 or the nRF54L Series.
     Remove any nRF52-specific board overlays, :file:`sample.yaml` scenarios, or memory tables from out-of-tree projects, and retarget builds to a supported board (for example, ``nrf5340dk/nrf5340/cpuapp`` or ``nrf54l15dk/nrf54l15/cpuapp``).

   * The Thread Direct wake roles require building OpenThread from source.
     The build system rejects the legacy :kconfig:option:`CONFIG_OPENTHREAD_WAKEUP_COORDINATOR` and :kconfig:option:`CONFIG_OPENTHREAD_WAKEUP_END_DEVICE` options at configure time.
     Replace them using the new ``Thread Direct wake role`` Kconfig options as follows:

     * :kconfig:option:`CONFIG_OPENTHREAD_WAKEUP_INITIATOR` instead of :kconfig:option:`CONFIG_OPENTHREAD_WAKEUP_COORDINATOR`
     * :kconfig:option:`CONFIG_OPENTHREAD_WAKE_LISTENER` instead of :kconfig:option:`CONFIG_OPENTHREAD_WAKEUP_END_DEVICE`

     Remove ``CONFIG_OPENTHREAD_WAKEUP_COORDINATOR`` and ``CONFIG_OPENTHREAD_WAKEUP_END_DEVICE`` from ``prj.conf`` and Kconfig fragments before upgrading.

   * OpenThread v2026.10.0 removes upstream ``OPENTHREAD_CONFIG_DUA_ENABLE`` support for the Domain Unicast Address (DUA) feature.
     Do not set :kconfig:option:`CONFIG_OPENTHREAD_DUA`, because the |NCS| defaults it to ``n``.
     If your configuration still forces DUA on, delete that symbol and rebuild.

  * The :c:enum:`OT_NETIF_THREAD` enum value has been extended and cannot be used in this form anymore.
    Replace it using the one of the following new values:

    * :c:enum:`OT_NETIF_THREAD_INTERNAL` - The internal Thread interface (within OpenThread).
    * :c:enum:`OT_NETIF_THREAD_HOST` - The host Thread interface - allow use of platform UDP.
    * :c:enum:`OT_NETIF_BACKBONE` - The Backbone interface.

Libraries
=========

This section describes the changes related to libraries.

.. toggle::

   * :ref:`lib_location` library:

     * The library now always uses the chosen ``zephyr,wifi`` node to find the used Wi-Fi device.
       If your application uses the deprecated ``ncs,location-wifi`` node, you need to change it to use the ``zephyr,wifi`` node instead:

       .. code-block:: dts

          chosen {
                  zephyr,wifi = &mywifi;
          };

   * :ref:`nrf_modem_lib_readme` library:

     * The ``CONFIG_NRF_MODEM_LIB_TRACE_BACKEND_FLASH_PARTITION_SIZE`` Kconfig option has been removed, because the flash trace backend did not use it.
       The size of the ``modem_trace`` devicetree partition defines the space used for the modem traces.
       Remove the option from your project configuration and set the size of the ``modem_trace`` partition instead.

   * :ref:`trusted_storage_readme` library:

     * The library has been deprecated and will be removed in a future release.
       Use the :ref:`Secure Storage subsystem <secure_storage>` instead (:kconfig:option:`CONFIG_SECURE_STORAGE`).
       If you have an existing installation that uses the Trusted Storage library with entries stored in non-volatile memory, you can switch to using Secure Storage without losing any data by enabling the :kconfig:option:`CONFIG_SECURE_STORAGE_TRUSTED_STORAGE_COMPATIBILITY` Kconfig option.

   * Bluetooth Mesh Distance Measurement vendor models:

     * The experimental Distance Measurement Server and Distance Measurement Client vendor models have been removed.
       Remove the ``CONFIG_BT_MESH_DM_SRV``, ``CONFIG_BT_MESH_DM_CLI``, ``CONFIG_BT_MESH_SHELL_DM_CLI``, and ``CONFIG_BT_MESH_DM_SRV_*`` Kconfig options from your project configuration, and remove the corresponding model instances from your composition data.

   * Bluetooth Mesh key importer:

     * The key importer functionality has been removed, together with the ``CONFIG_BT_MESH_KEY_IMPORTER`` and ``CONFIG_BT_MESH_KEY_IMPORTER_PRIO`` Kconfig options.
       Remove these options from your project configuration.
     * If you have provisioned devices in the field that still run an image built with the TinyCrypt-based security toolbox, an image built with the |NCS| v3.5.0 or later can no longer read their persistently stored keys.
       To keep such devices provisioned, update them in two steps:

       1. Update the device to an intermediate image built with the |NCS| v3.4.x that has the ``CONFIG_BT_MESH_KEY_IMPORTER`` Kconfig option enabled, and let the device boot once so that the keys are imported into the PSA crypto library.
       #. Update the device to an image built with the |NCS| v3.5.0 or later.

       Alternatively, unprovision the devices before the update and reprovision them afterwards.
       For details, see the Security toolbox section in :ref:`ug_bt_mesh_configuring` page.

   * :ref:`lib_mqtt_helper` library:

     * The :kconfig:option:`CONFIG_MQTT_HELPER_PROVISION_CERTIFICATES` Kconfig option is now part of a choice and cannot be disabled on its own.
       If your application disables it to install the TLS credentials itself, enable the :kconfig:option:`CONFIG_MQTT_HELPER_CREDENTIALS_NONE` Kconfig option instead.

   * :ref:`zephyr:mcu_mgr` OS management group:

     * The ``CONFIG_MCUMGR_GRP_OS_REBOOT_BT`` Kconfig option has been removed.
       If you set this option in your project configuration or override its default value in the application :file:`Kconfig` file, remove it.
       If your application uses an MCUmgr callback for the ``MGMT_EVT_OP_OS_MGMT_RESET`` event, explicitly enable :kconfig:option:`CONFIG_MCUMGR_MGMT_NOTIFICATION_HOOKS` and :kconfig:option:`CONFIG_MCUMGR_GRP_OS_RESET_HOOK` in the application configuration file.
       The removed option previously selected both options on the nRF54L Series devices.

Drivers
=======

This section describes the changes related to drivers.

.. toggle::

   * Wi-Fi drivers for the nRF70 and nRF71 Series:

     * Updated the default values of the following Kconfig options to reduce the default RAM footprint of the Wi-Fi drivers:

       * :kconfig:option:`CONFIG_NRF70_RX_NUM_BUFS` (or :kconfig:option:`CONFIG_NRF71_RX_NUM_BUFS`) from ``48`` to ``16``.
       * :kconfig:option:`CONFIG_NRF70_MAX_TX_AGGREGATION` (or :kconfig:option:`CONFIG_NRF71_MAX_TX_AGGREGATION`) from ``12`` to ``4``.
       * :kconfig:option:`CONFIG_NRF_WIFI_DATA_HEAP_SIZE` from ``130000`` to ``65536``.

     * If your application relies on the previous default values, set these Kconfig options to their earlier values.

   * Fast port control for the nRF54L series:

     * The slew rate of the GPIO pins on **P2** in the E0 and E1 drive modes is now configured in the devicetree.
       If not explicitly set, the slew rate defaults to the highest value (``3``), compared with ``0`` previously.
       It is set using the optional ``hs-bias`` property of the GPIO P2 devicetree node, which has the nodelabel ``gpio2``, of nRF54L series SoCs:

       .. code-block:: devicetree

          &gpio2 {
                  hs-bias = <2>;
          };

   * :ref:`CRACEN <crypto_drivers_cracen>` driver:

     * RSA keys with data after the key, or with ``prime1``, ``prime2``, ``exponent1``, ``exponent2``, or ``coefficient`` values that are not non-empty, non-negative integers, are now rejected.
       This also applies to persistent RSA keys stored with an earlier release, as the key is checked each time it is used.
       Operations with a key that has data after it fail, and a key pair with malformed values can no longer be used to sign or decrypt.
       If your device stores such keys, destroy them and import them again in the format described in the PSA Certified Crypto API specification.

Clock control nrf deprecation
-----------------------------

.. toggle::

   The :ref:`clock_control_api` driver has been updated for the following clocks on nRF52, nRF53, nRF91, and nRF54L Series devices:

   * HFCLK
   * LFCLK
   * XO
   * XO24M
   * HFCLK192M
   * HFCLKAUDIO

   To restore the legacy driver implementation, set :kconfig:option:`CONFIG_CLOCK_CONTROL_NRF` to ``y``.

   To migrate your code from |NCS| v3.4.0 to |NCS| v3.5.0, complete the following steps:

   1. Enable each application-controlled clock in the application-specific or board-specific devicetree overlay file.

      This enables the corresponding clock driver.
      For example:

      .. code-block:: dts

          /* if nRF54L XO is to be controlled */
          &xo {
              status = "okay";
          };

          /* if nRF52, nRF53 HFCLK is to be controlled */
          &hfclk {
              status = "okay";
          };

          /* if nRF52, nRF53, nRF91 or nRF54L LFCLK is to be controlled */
          &lfclk {
              status = "okay";
          };

          /* if HFCLK192M is to be controlled */
          &hfclk192m {
              status = "okay";
          };

          /* if XO24M is to be controlled */
          &xo24m {
              status = "okay";
          };

          /* if HFCLKAUDIO is to be controlled */
          &hfclkaudio {
              status = "okay";
          };

   #. Rename the following Kconfig options:

      * Replace :kconfig:option:`CONFIG_NRFX_CLOCK_USE_LFRC_CALIBRATION` with :kconfig:option:`CONFIG_NRFX_CLOCK_LFCLK_USE_LFRC_CALIBRATION`.
      * Replace :kconfig:option:`CONFIG_NRFX_CLOCK_LF_CAL_ENABLED` with :kconfig:option:`CONFIG_CLOCK_CONTROL_NRF_K32SRC_RC_CALIBRATION`.

   #. Move the following Kconfig options to the ``nordic,nrf-clock-lfclk`` devicetree node:

      * Replace :kconfig:option:`CONFIG_CLOCK_CONTROL_NRF_K32SRC_FREQUENCY` with the ``k32src-frequency`` property.
      * Replace :kconfig:option:`CONFIG_CLOCK_CONTROL_NRF_SOURCE` choice with the ``k32src`` enum property.
      * Replace :kconfig:option:`CLOCK_CONTROL_NRF_K32SRC_RC` and :kconfig:option:`NRFX_CLOCK_LF_SRC_RC` with ``k32src = "rc"``.
      * Replace :kconfig:option:`CLOCK_CONTROL_NRF_K32SRC_XTAL` and :kconfig:option:`NRFX_CLOCK_LF_SRC_XTAL` with ``k32src = "xtal"``.
      * Replace :kconfig:option:`CLOCK_CONTROL_NRF_K32SRC_SYNTH` and :kconfig:option:`NRFX_CLOCK_LF_SRC_SYNTH` with ``k32src = "synth"``.
      * Replace :kconfig:option:`CLOCK_CONTROL_NRF_K32SRC_EXT_LOW_SWING` and :kconfig:option:`NRFX_CLOCK_LF_SRC_LOW_SWING` with ``k32src = "ext_low_swing"``.
      * Replace :kconfig:option:`CLOCK_CONTROL_NRF_K32SRC_EXT_FULL_SWING` and :kconfig:option:`NRFX_CLOCK_LF_SRC_FULL_SWING` with ``k32src = "ext_full_swing"``.
      * Replace :kconfig:option:`CONFIG_CLOCK_CONTROL_NRF_ACCURACY_PPM` choice with the ``k32src-accuracy-ppm`` enum property.
      * Replace :kconfig:option:`CLOCK_CONTROL_NRF_K32SRC_500PPM` with ``k32src-accuracy-ppm = <500>``.
      * Replace :kconfig:option:`CLOCK_CONTROL_NRF_K32SRC_250PPM` with ``k32src-accuracy-ppm = <250>``.
      * Replace :kconfig:option:`CLOCK_CONTROL_NRF_K32SRC_150PPM` with ``k32src-accuracy-ppm = <150>``.
      * Replace :kconfig:option:`CLOCK_CONTROL_NRF_K32SRC_100PPM` with ``k32src-accuracy-ppm = <100>``.
      * Replace :kconfig:option:`CLOCK_CONTROL_NRF_K32SRC_75PPM` with ``k32src-accuracy-ppm = <75>``.
      * Replace :kconfig:option:`CLOCK_CONTROL_NRF_K32SRC_50PPM` with ``k32src-accuracy-ppm = <50>``.
      * Replace :kconfig:option:`CLOCK_CONTROL_NRF_K32SRC_30PPM` with ``k32src-accuracy-ppm = <30>``.
      * Replace :kconfig:option:`CLOCK_CONTROL_NRF_K32SRC_20PPM` with ``k32src-accuracy-ppm = <20>``.
      * Replace :kconfig:option:`CONFIG_NRFX_CLOCK_LFXO_TWO_STAGE_ENABLED` with ``k32src = "xtal"``, ``k32src = "ext_low_swing"`` or ``k32src = "ext_full_swing"``.

   #. Update your application to use the new clock control API.

      Use the following mapping when you update the API calls:

      * ``mgr`` is the on-off manager created for ``nordic,nrf-clock`` and obtained using ``z_nrf_clock_control_get_onoff``.
      * ``dev`` is the device compatible with ``nordic,nrf-clock``.
      * ``sys`` is the subsystem for ``nordic,nrf-clock``.
         The new clocks implementation does not use it.
      * ``new_dev`` is the device that corresponds to the previously used ``sys`` value.
        It must be compatible with one of the following nodes:

        * ``nordic,nrf-clock-lfclk``
        * ``nordic,nrf-clock-hfclk``
        * ``nordic,nrf-clock-xo``
        * ``nordic,nrf-clock-hfclk192m``
        * ``nordic,nrf-clock-xo24m``
        * ``nordic,nrf-clock-hfclkaudio``

      The following example shows the deprecated API usage and the corresponding new API usage:

      .. code-block:: c

         // Old API usage (deprecated)
         z_nrf_clock_calibration_init(&mgrs);    //1
         onoff_release(mgr)                      //2
         onoff_request(mgr, &cli);               //3
         onoff_cancel_or_release(mgr, &cli);     //4
         clock_control_on(dev,sys)               //5
         clock_control_off(dev,sys)              //6
         clock_control_async_on(dev,sys)         //7
         clock_control_get_status(dev,sys)       //8
         z_nrf_clock_control_get_onoff(sys)      //9

         // New API usage
         z_nrf_clock_calibration_init();                             //1
         nrf_clock_control_release(new_dev, NULL);                   //2
         nrf_clock_control_request(new_dev, NULL, &cli);             //3
         nrf_clock_control_cancel_or_release(new_dev, NULL, &cli);   //4
         clock_control_on(new_dev, NULL)                             //5
         clock_control_off(new_dev, NULL)                            //6
         clock_control_async_on(new_dev, NULL)                       //7
         clock_control_get_status(new_dev, NULL)                     //8
         // Remove all uses of z_nrf_clock_control_get_onoff         //9

.. _migration_3.5_recommended:

Recommended changes
*******************

The following changes are recommended for your application to work optimally after the migration.

Build and configuration system
==============================

|no_changes_yet_note|

Samples and applications
========================

This section describes the changes related to samples and applications.

|no_changes_yet_note|

.. _thread_migration_3.5_recommended:

Thread
------

.. toggle::

   * If you use Thread 1.4 border router or infrastructure features, review the new ``OpenThread stack nrf features`` Kconfig options after the upgrade.
     The options added for OpenThread v2026.10.0 include the following:

     * :kconfig:option:`CONFIG_OPENTHREAD_TREL` and :kconfig:option:`CONFIG_OPENTHREAD_TREL_MANAGE_DNSSD` - Thread Radio Encapsulation Link (Thread-over-Infrastructure).
     * :kconfig:option:`CONFIG_OPENTHREAD_BORDER_ROUTING_DHCP6_PD_CLIENT` - DHCPv6 Prefix Delegation client on the border router.
     * :kconfig:option:`CONFIG_OPENTHREAD_BORDER_AGENT_MESHCOP_SERVICE`, :kconfig:option:`CONFIG_OPENTHREAD_BORDER_AGENT_TRACKER`, and related border agent mDNS options.
     * :kconfig:option:`CONFIG_OPENTHREAD_BORDER_ROUTING_MULTI_AIL_DETECTION` - Multiple Active Infrastructure Link detection.

     To enable these symbols, you must build OpenThread from source, unless your prebuilt feature set already matches the library configuration file.
     For more information, see :ref:`ug_thread_prebuilt_libs` and :ref:`thread_ug_customizing_prebuilt`.

   * The Nordic OpenThread platform implements the HKDF helpers that newer stack features require when the :kconfig:option:`CONFIG_OPENTHREAD_CRYPTO_PSA` Kconfig option is enabled.
     No migration step is needed unless you use a custom crypto backend.
     In that case, verify that HKDF extract and expand are available for TREL and the related features.

   * If you rely on :ref:`Thread certification by inheritance <ug_thread_cert_options>`, rebuild with the v3.5.0 prebuilt libraries.
     You can also use a from-source configuration that is aligned with your qualification baseline.
     Recheck the :ref:`Thread build report <ug_thread_build_report>` after you change feature sets or switch between prebuilt and source builds.

Libraries
=========

This section describes the changes related to libraries.

Location library
----------------

.. toggle::

   * The :kconfig:option:`CONFIG_LOCATION_METHOD_WIFI_SCANNING_PARAMS_OVERRIDE` Kconfig option is deprecated.
     Replace the following Kconfig options:

     * :kconfig:option:`CONFIG_LOCATION_METHOD_WIFI_SCANNING_DWELL_TIME_ACTIVE` with :kconfig:option:`CONFIG_LOCATION_REQUEST_DEFAULT_WIFI_DWELL_TIME_ACTIVE`.
     * :kconfig:option:`CONFIG_LOCATION_METHOD_WIFI_SCANNING_DWELL_TIME_PASSIVE` with :kconfig:option:`CONFIG_LOCATION_REQUEST_DEFAULT_WIFI_DWELL_TIME_PASSIVE`.

     To set the scan parameters at runtime, use the :c:struct:`location_wifi_config` structure.

Detecting Unwanted Location Trackers (DULT) library
---------------------------------------------------

.. toggle::

   .. migration_3.5_dult_start

   * The top-level :file:`dult.h` header is deprecated and now only includes :file:`dult/dult.h`, emitting a warning.
     Update your includes to use ``#include <dult/dult.h>``.
     As part of this move, rename the ``dult_firmware_version`` structure to :c:struct:`dult_version`.
     The compatibility alias for the old name exists only in the deprecated :file:`dult.h`, so code that keeps including it needs no change.
     Setting the ``firmware_version`` field of the :c:struct:`dult_user` structure with a designated initializer needs no change either.

   * The DULT API variant v1 (:kconfig:option:`CONFIG_DULT_API_VARIANT_V1`) is deprecated, but remains the default.
     For new designs, enable the :kconfig:option:`CONFIG_DULT_API_VARIANT_V2` Kconfig option to switch to the DULT API variant v2.
     Variant v2 lets multiple accessory-locating networks register with DULT and share it during the pre-association window, while only one of them can hold the DULT association at a time.
     In variant v2, the :c:func:`dult_reset` function is no longer terminal.
     It releases the association but keeps the user registered.
     Use the :c:func:`dult_user_unregister` function for the terminal teardown.
     See the :ref:`DULT API variant <ug_dult_api_variant>` section of the DULT integration guide for details.

   .. migration_3.5_dult_end
