.. _ug_nrf70_fw_patch_update:

Firmware patch update
#####################

.. contents::
   :local:
   :depth: 2

When the nRF70 Series firmware patch is stored in external memory, it is not part of the application image, so an application update does not update the patch.
This guide explains how to build the firmware patch as a separate MCUboot image, so that you can update it using Device Firmware Update (DFU), independently of the application.

To learn how to store the firmware patch in external memory, see the :ref:`ug_nrf70_developing_fw_patch_ext_flash` page.
The :ref:`wifi_dfu_sample` sample shows a complete configuration.

Overview
********

To update the firmware patch, set the :kconfig:option:`SB_CONFIG_WIFI_PATCHES_DFU` sysbuild Kconfig option to ``y``.
The build system then does the following:

* Registers the firmware patch as the first MCUboot extra image, as described on the :ref:`lib_dfu_extra` page.
  The default values of the :kconfig:option:`SB_CONFIG_MCUBOOT_EXTRA_IMAGES` and :kconfig:option:`SB_CONFIG_MCUBOOT_UPDATEABLE_IMAGES` Kconfig options are increased by one.
* Signs the firmware patch with the MCUboot signing key, using the version set in the :kconfig:option:`SB_CONFIG_WIFI_PATCHES_DFU_VERSION` Kconfig option.
  The output files are :file:`nrf70.signed.bin` and :file:`nrf70.signed.hex`.
* Adds the :file:`nrf70.signed.bin` file to the DFU packages, :file:`dfu_application.zip` and, when enabled, :file:`dfu_multi_image.bin`.
* Programs the :file:`nrf70.signed.hex` file with the application when you run ``west flash``.
* Sets the :kconfig:option:`CONFIG_MCUBOOT_WIFI_PATCHES_IMAGE_NUMBER` Kconfig option in the application and MCUboot to the MCUboot image number of the firmware patch.

The firmware patch gets the image number that follows the application, network core, QSPI XIP, and MCUboot images.
For example, on the nRF5340 SoC without a network core update slot, the application is image ``0`` and the firmware patch is image ``1``.
See :ref:`sysbuild_assigned_images_ids` for details.

Requirements
************

To use this feature, the following requirements must be met:

* The firmware patch is stored in external memory using the :kconfig:option:`SB_CONFIG_WIFI_PATCHES_EXT_FLASH_STORE` Kconfig option.
  The :kconfig:option:`SB_CONFIG_WIFI_PATCHES_EXT_FLASH_XIP` Kconfig option is not supported, because in that case the firmware patch is linked into the application image.
* MCUboot is enabled and uses a mode with a secondary slot.
  The single application slot mode is not supported.
* The external memory has room for the primary and secondary slots of the firmware patch image.

Partition layout
****************

MCUboot image *N* uses the ``slot<2N>_partition`` partition as the primary slot and ``slot<2N+1>_partition`` as the secondary slot.
For the firmware patch image, define both partitions in the external memory, in the devicetree of both the application and MCUboot.

The nRF Wi-Fi driver reads the firmware patch from the start of the ``nrf70_wifi_fw_partition`` partition.
A signed MCUboot image starts with an image header of :kconfig:option:`CONFIG_ROM_START_OFFSET` bytes (``0x200`` by default).
In builds with TF-M, the header size is set by the :kconfig:option:`CONFIG_TFM_MCUBOOT_HEADER_SIZE` Kconfig option instead, and the firmware patch image uses the same value.
Define ``nrf70_wifi_fw_partition`` inside the primary slot, right after the image header, using the ``fixed-subpartitions`` compatible for the primary slot.
The build fails if ``nrf70_wifi_fw_partition`` does not start right after the image header, or if it does not fit in the primary slot.

The following example, from the :ref:`wifi_dfu_sample` sample, places the firmware patch image after the application secondary slot on the MX25R64 external flash:

.. code-block:: devicetree

   &mx25r64 {
           partitions {
                   slot2_partition: partition@e2000 {
                           compatible = "fixed-subpartitions";
                           reg = <0xe2000 DT_SIZE_K(132)>;
                           ranges = <0x0 0xe2000 DT_SIZE_K(132)>;
                           label = "image-2";
                           #address-cells = <1>;
                           #size-cells = <1>;

                           nrf70_wifi_fw_partition: nrf70_fw_partition: partition@200 {
                                   reg = <0x200 DT_SIZE_K(128)>;
                                   label = "nrf70-fw";
                           };
                   };

                   slot3_partition: partition@103000 {
                           reg = <0x103000 DT_SIZE_K(132)>;
                           label = "image-3";
                   };
           };
   };

When sizing the slots, consider the following:

* The primary slot holds the image header, the firmware patch (up to 128 KB), and the MCUboot image trailer.
* With the swap using move mode (:kconfig:option:`SB_CONFIG_MCUBOOT_MODE_SWAP_USING_MOVE`), used on the nRF5340 SoC, make both slots the same size.
  With the swap using offset mode (:kconfig:option:`SB_CONFIG_MCUBOOT_MODE_SWAP_USING_OFFSET`), make the secondary slot one sector larger than the primary slot.
* The flash page layout of the external flash driver must match its erase sector size in both the application and MCUboot.
  For the MX25R64 flash, set the :kconfig:option:`CONFIG_SPI_NOR_FLASH_LAYOUT_PAGE_SIZE` or :kconfig:option:`CONFIG_NORDIC_QSPI_NOR_FLASH_LAYOUT_PAGE_SIZE` Kconfig option to ``4096``.

Performing the update
*********************

You can use any of the DFU methods described on the :ref:`ug_fw_update` page.
Upload the :file:`nrf70.signed.bin` file to the firmware patch image number, or upload the :file:`dfu_application.zip` package to update the application and the firmware patch together.

MCUboot swaps the firmware patch independently of the application.
When a new firmware patch boots in test mode, the application must confirm it using the :c:func:`boot_write_img_confirmed_multi` function with the :kconfig:option:`CONFIG_MCUBOOT_WIFI_PATCHES_IMAGE_NUMBER` value, after it verifies that Wi-Fi works.
If the application resets without confirming the image, MCUboot restores the previous firmware patch.

Keep the :kconfig:option:`CONFIG_NRF_WIFI_FW_PATCH_INTEGRITY_CHECK` Kconfig option enabled.
With it, the driver verifies the SHA-256 hash of the firmware patch before loading it, and Wi-Fi initialization fails with an error if the patch in external memory is corrupted.

Devices with a Partition Manager layout
***************************************

The |NCS| v3.4.0 and earlier releases supported the firmware patch update through Partition Manager.
See the :ref:`migration_3.5` page for the removed Kconfig options.
MCUboot on devices in the field cannot be updated, so the application built with this feature must match the bootloader on those devices:

* Keep the same number of MCUboot images and the same image number for the firmware patch.
* Keep the addresses and sizes of all MCUboot slots, including the ``mcuboot_primary_<N>`` and ``mcuboot_secondary_<N>`` partitions of the firmware patch.
* Keep the MCUboot mode, signing key, and image header size.

Use the :file:`scripts/pm_to_dts.py` script to convert the :file:`partitions.yml` file of the previous build to devicetree, as described on the :ref:`migration_partitions` page.
The script places the ``nrf70_wifi_fw_partition`` label on the primary slot of the firmware patch image.
Move the label to a subpartition right after the image header, as shown in the `Partition layout`_ section.
