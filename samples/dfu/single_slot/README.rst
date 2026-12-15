.. _single_slot_sample:
.. _firmware_loader_entrance:

.. ncs-sample::
   :title: Single-slot DFU with MCUboot

   The Single-slot DFU with MCUboot sample demonstrates how to maximize the available space for the application using MCUboot.
   You can do this by using the firmware loader mode (single-slot layout) in MCUboot.
   Both MCUboot and the firmware loader image are configured to achieve minimal size, leaving more space available for the application.

Requirements
************

The sample supports the following development kits:

.. table-from-sample-yaml::

Overview
********

This sample contains a simple main application that does not perform firmware updates directly.
Instead, the firmware loader image is used to perform DFU over Bluetooth® Low Energy or USB CDC ACM serial.
See :ref:`ug_bootloader_using_firmware_loader_mode` for more information.

The sample builds with one of the following firmware loader images:

* :ref:`fw_loader_ble_mcumgr`, which uses the Simple Management Protocol (SMP) over Bluetooth LE.
* :ref:`fw_loader_usb_mcumgr`, which uses SMP over USB CDC ACM serial.

To select the firmware loader image and the supported entrance methods, see :ref:`single_slot_build_variants`.

The sample supports buttonless DFU, which allows the application to enter firmware loader mode without holding a button during reset.
This is achieved using the :ref:`MCUmgr OS management reset command <zephyr:mcumgr_smp_group_0>` with the boot mode parameter set to ``1``.

Entering the firmware loader
============================

The sample demonstrates the following methods of entering firmware loader mode:

.. list-table:: Firmware loader entrance methods
   :header-rows: 1

   * - Method
     - Description
   * - GPIO
     - MCUboot reads the state of **Button 0** at boot time, as enabled by the :kconfig:option:`CONFIG_BOOT_FIRMWARE_LOADER_ENTRANCE_GPIO` Kconfig option.
   * - Buttonless over Bluetooth LE
     - The main application exposes an SMP server over Bluetooth LE.
       An SMP client can request entry into firmware loader mode using the MCUmgr OS management reset command with the boot mode parameter.
   * - Buttonless over USB
     - The main application exposes an SMP server over USB CDC ACM serial.
       An SMP client can request entry into firmware loader mode using the MCUmgr OS management reset command with the boot mode parameter.

The buttonless variants enable the :kconfig:option:`SB_CONFIG_MCUBOOT_MODE_FIRMWARE_UPDATER_BOOT_MODE_ENTRANCE` sysbuild option.
This enables MCUboot to read the requested boot mode from the retention subsystem.

.. note::
   Pressing **Button 0** without resetting the device does not enter firmware loader mode.
   The button must be held during reset for MCUboot to detect the entrance request.

Configuration
*************

|config|

.. _single_slot_build_variants:

Build variants
==============

The sample uses :ref:`file suffixes <app_build_file_suffixes>` to select the firmware loader image and the supported methods for entering firmware loader mode.
To select a build variant, set the :makevar:`FILE_SUFFIX` CMake option as described in :ref:`cmake_options`.
Without a file suffix, the sample builds with the :ref:`fw_loader_ble_mcumgr` firmware loader image and GPIO entrance.

The sample provides the following build variants:

.. list-table:: Single-slot DFU build variants
   :header-rows: 1
   :widths: auto

   * - File suffix
     - Firmware loader image
     - Firmware loader entrance
   * - None (default)
     - :ref:`fw_loader_ble_mcumgr`
     - GPIO
   * - ``ble_enter``
     - :ref:`fw_loader_ble_mcumgr`
     - GPIO or the MCUmgr OS management reset command over Bluetooth LE
   * - ``usb``
     - :ref:`fw_loader_usb_mcumgr`
     - GPIO
   * - ``usb_enter``
     - :ref:`fw_loader_usb_mcumgr`
     - GPIO or the MCUmgr OS management reset command over USB CDC ACM serial

Building and running
********************

.. |sample path| replace:: :file:`samples/dfu/single_slot`

.. include:: /includes/build_and_run.txt

To build a variant other than the default, add its file suffix to the build command (see :ref:`single_slot_build_variants`).
For example, when building on the command line, use the following command:

.. parsed-literal::
   :class: highlight

   west build -b *board_target* -- -DFILE_SUFFIX=ble_enter

Testing
=======

|test_sample|

1. |connect_terminal_specific|
#. Reset the development kit and observe the output in the terminal::

      Starting single_slot sample
      build time: <BUILD TIME>

#. Build a second version of the sample.
#. Enter firmware loader mode using one of the methods supported by the selected build variant (see :ref:`single_slot_build_variants`):

   * Press and hold **Button 0** while resetting the device.
   * Send the MCUmgr OS management reset command with the boot mode parameter set to ``1``.

     When built with ``FILE_SUFFIX=ble_enter``, use the `nRF Connect Device Manager`_ or `nRF Connect for Mobile`_ mobile app to send the reset command.
     When built with ``FILE_SUFFIX=usb_enter``, use an SMP client that supports USB CDC ACM serial communication.

#. Perform DFU using the selected firmware loader:

   a. Bluetooth LE firmware loader:

      Open the `nRF Connect Device Manager`_ or `nRF Connect for Mobile`_ mobile app to perform DFU over Bluetooth LE.

      * When built with ``FILE_SUFFIX=ble_enter``, the main application advertises as ``single_slot``.
      * In firmware loader mode, the device advertises with the unique name set by the mobile app.
        If no advertising name has been set, the device advertises as ``FW loader``.
      * The firmware loader accepts MCUmgr image upload requests.
      * Send the generated update package for the second version of the sample.
        See :ref:`ug_nrf54l_developing_ble_fota_steps_testing` for details on how to perform DFU using the mobile app.

      .. note::
         When built with ``FILE_SUFFIX=ble_enter``, the mobile app sets a unique advertising name for the firmware loader before resetting the device.
         The firmware loader generates a new random Bluetooth address each time the device enters firmware loader mode.
         The unique advertising name allows the mobile app to automatically identify and reconnect to the device despite the address change.
         For more information, see the :ref:`lib_fw_loader_settings` library.

   #. USB CDC ACM serial firmware loader:

      Use the `nrfutil mcu-manager serial`_ command to perform DFU over the serial port.

      * Send the generated update package for the second version of the sample.

#. Verify that the printed build time corresponds to the new version once the update is complete and the device reboots into the main application.

Dependencies
************

This sample uses the following |NCS| components:

* :ref:`MCUboot <mcuboot_index_ncs>`
* :ref:`fw_loader_ble_mcumgr` (as the firmware loader image built by sysbuild)
* :ref:`fw_loader_usb_mcumgr` (as the firmware loader image built by sysbuild)
