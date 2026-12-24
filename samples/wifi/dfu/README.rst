.. _wifi_dfu_sample:

.. ncs-sample::
   :title: Wi-Fi: DFU

   The Wi-Fi DFU sample demonstrates how to update the application and the nRF70 Series firmware patch over Wi-Fi®, using MCUboot and the MCUmgr SMP server over UDP.

Requirements
************

The sample supports the following development kits:

.. table-from-tests-yaml::

Overview
********

The sample connects to a Wi-Fi access point using the stored Wi-Fi credentials and runs an MCUmgr SMP server over UDP.
You can use the SMP server to upload new images, mark them for test, and reset the device.

The sample supports the following firmware patch storage options:

* Internal memory (default) - The nRF70 Series firmware patch is linked into the application image and is updated together with the application.
  MCUboot manages one image.
* External memory - The firmware patch is stored in the external flash memory (:kconfig:option:`SB_CONFIG_WIFI_PATCHES_EXT_FLASH_STORE`) and is built as a separate MCUboot image (:kconfig:option:`SB_CONFIG_WIFI_PATCHES_DFU`).
  MCUboot manages two images, the application (image ``0``) and the firmware patch (image ``1``), and you can update them independently.
  See :ref:`ug_nrf70_fw_patch_update` for details.

Image confirmation
==================

After an update, MCUboot boots the new images in test mode.
The sample confirms these images only after the device gets an IPv4 address over Wi-Fi, which shows that the application and the firmware patch work together.
If this does not happen within the time set in the :kconfig:option:`CONFIG_WIFI_DFU_SAMPLE_CONFIRM_TIMEOUT` Kconfig option, the sample reboots without confirming the images and MCUboot restores the previous ones.

If the firmware patch in external memory is corrupted, the nRF Wi-Fi driver fails the integrity check and Wi-Fi does not start.
The sample then reaches the timeout and the device reverts to the previous firmware patch.

Memory layout
=============

The sample uses the following partitions on the nRF5340 SoC and the MX25R64 external flash:

.. list-table::
   :header-rows: 1

   * - Partition
     - Location
     - Offset
     - Size
   * - ``boot_partition`` (MCUboot)
     - Internal flash
     - ``0x0``
     - 64 KB
   * - ``slot0_partition`` (application primary slot)
     - Internal flash
     - ``0x10000``
     - 904 KB
   * - ``slot1_partition`` (application secondary slot)
     - External flash
     - ``0x0``
     - 904 KB
   * - ``slot2_partition`` (firmware patch primary slot)
     - External flash
     - ``0xe2000``
     - 132 KB
   * - ``slot3_partition`` (firmware patch secondary slot)
     - External flash
     - ``0x103000``
     - 132 KB

MCUboot uses the swap using move algorithm on the nRF5340 SoC, so the primary and secondary slots of an image have the same size.
The ``slot2_partition`` and ``slot3_partition`` partitions are used only when the firmware patch is stored in external memory.
The ``nrf70_wifi_fw_partition`` partition starts right after the MCUboot image header of ``slot2_partition``.

For the ``nrf5340/cpuapp/ns`` board targets, the ``slot0_partition`` partition holds TF-M (128 KB) followed by the non-secure application.
The Wi-Fi credentials and the TF-M storage are placed after ``slot0_partition`` in internal flash.
The MCUboot slots are identical for the secure and the non-secure builds, because MCUboot is always built for the ``nrf5340/cpuapp`` board target.

See the :file:`dts` folder of the sample for the devicetree definitions.

Configuration
*************

|config|

Configuration options
=====================

The following sample-specific Kconfig options are used in this sample (located in :file:`samples/wifi/dfu/Kconfig`):

.. options-from-kconfig::
   :show-type:

Additional configuration
========================

To store the firmware patch in external memory and update it as a separate image, use the ``patch_ext`` file suffix.
It selects the :file:`sysbuild_patch_ext.conf` file and the ``*_patch_ext.overlay`` devicetree overlays.

The version of the firmware patch image is set by the :kconfig:option:`SB_CONFIG_WIFI_PATCHES_DFU_VERSION` Kconfig option in the :file:`sysbuild_patch_ext.conf` file.
The version of the application image is set in the :file:`VERSION` file.

.. include:: /includes/wifi_credentials_shell.txt

Building and running
********************

.. |sample path| replace:: :file:`samples/wifi/dfu`

.. include:: /includes/build_and_run.txt

See the Requirements section for the board targets and shields supported by this sample.
For information about providing the ``SHIELD`` CMake option, see :ref:`cmake_options`.

.. include:: /includes/wifi_refer_sample_yaml_file.txt

To build the sample with the firmware patch in external memory for the nRF7002 DK, run the following command:

.. code-block:: console

   west build -p -b nrf7002dk/nrf5340/cpuapp -- -DFILE_SUFFIX=patch_ext

To build it for the nRF5340 DK with the nRF7002 EK, run the following command:

.. code-block:: console

   west build -p -b nrf5340dk/nrf5340/cpuapp -- -DSHIELD=nrf7002ek -DFILE_SUFFIX=patch_ext

The build creates the following DFU files:

* :file:`build/dfu/zephyr/zephyr.signed.bin` - The application image.
* :file:`build/nrf70.signed.bin` - The firmware patch image, only when built with the ``patch_ext`` file suffix.
* :file:`build/dfu_application.zip` - A package with all images, for use with nRF Util or the nRF Connect Device Manager mobile application.

When you run ``west flash``, the firmware patch image is programmed to the external flash together with MCUboot and the application.

Testing
*******

|test_sample|

The following steps use the :ref:`MCUmgr command-line tool <zephyr:mcumgr_tools_libraries>` to update the firmware patch.
The device and the computer must be on the same network.

#. Build the sample with the ``patch_ext`` file suffix and program it to the development kit.
#. |connect_terminal|
#. Add the Wi-Fi credentials using the ``wifi cred add`` command and reset the device.
   The sample shows output similar to the following:

   .. code-block:: console

      <inf> wifi_dfu: Application: image 0, version 1.0.0+0
      <inf> wifi_dfu: nRF70 firmware patch: image 1, version 1.0.0+0
      <inf> wifi_dfu: Waiting for Wi-Fi connectivity
      ...
      <inf> wifi_dfu: MCUmgr SMP server listening on UDP port 1337

   Note the IP address assigned to the device by DHCP, shown in the ``net_dhcpv4`` log message.

#. Rebuild the sample with a higher firmware patch version, for example:

   .. code-block:: console

      west build -p -b nrf7002dk/nrf5340/cpuapp -- -DFILE_SUFFIX=patch_ext -DSB_CONFIG_WIFI_PATCHES_DFU_VERSION=\"1.0.1+0\"

#. Upload the firmware patch image to image ``1``, using the IP address of the device:

   .. code-block:: console

      mcumgr --conntype udp --connstring=[192.168.1.10]:1337 image upload -n 1 build/nrf70.signed.bin

#. List the images and note the hash of the uploaded image in slot ``1`` of image ``1``:

   .. code-block:: console

      mcumgr --conntype udp --connstring=[192.168.1.10]:1337 image list

#. Mark the image for test and reset the device:

   .. code-block:: console

      mcumgr --conntype udp --connstring=[192.168.1.10]:1337 image test <hash>
      mcumgr --conntype udp --connstring=[192.168.1.10]:1337 reset

#. Observe that MCUboot swaps the firmware patch image and the sample confirms it after getting an IP address:

   .. code-block:: console

      <inf> wifi_dfu: nRF70 firmware patch: image 1, version 1.0.1+0
      <inf> wifi_dfu: nRF70 firmware patch: running in test mode
      <inf> wifi_dfu: Waiting for Wi-Fi connectivity
      ...
      <inf> wifi_dfu: nRF70 firmware patch: image confirmed

To update the application, upload the :file:`build/dfu/zephyr/zephyr.signed.bin` file to image ``0`` in the same way.

Dependencies
************

This sample uses the following |NCS| libraries and components:

* :ref:`ug_nrf70_fw_patch_update`
* :ref:`lib_dfu_extra`

This sample uses the following Zephyr libraries:

* :ref:`zephyr:mcu_mgr`
* :ref:`Wi-Fi credentials <zephyr:lib_wifi_credentials>`
* :ref:`zephyr:conn_mgr_overview`

It also uses the following `sdk-mcuboot`_ library:

* :ref:`MCUboot <mcuboot:mcuboot_ncs>`
