.. _bluetooth_utp_ota:

Bluetooth: UTP OTA
##################

.. contents::
   :local:
   :depth: 2

The UTP OTA sample enables the Unified Test Protocol (UTP) with Over The Air (OTA) transport in the SoftDevice Controller and starts a connectable advertiser.

Requirements
************

The sample supports the following development kits:

.. table-from-sample-yaml::

Overview
********

At startup, the sample sends the ``SDC_HCI_OPCODE_CMD_LE_ENABLE_UTP_OTA`` HCI command and starts connectable advertising.
The sample supports pairing (:kconfig:option:`CONFIG_BT_SMP`) without bonding, because UTP OTA requires an encrypted link.
Advertising is restarted automatically when the connection is lost.
The sample is meant to be used with a Bluetooth RFPHY tester with OTA support.

For more information about UTP, see :ref:`softdevice_controller_rfphy_test`.

Configuration
*************

|config|

To enable UTP OTA support in the controller, use the :kconfig:option:`CONFIG_BT_CTLR_SDC_UTP_OTA` Kconfig option.

Building and running
********************

.. |sample path| replace:: :file:`samples/bluetooth/utp_ota`

.. include:: /includes/build_and_run.txt

Dependencies
************

* :ref:`nrfxlib:softdevice_controller`
* :ref:`zephyr:bluetooth_api`
* :ref:`zephyr:kernel_api`
