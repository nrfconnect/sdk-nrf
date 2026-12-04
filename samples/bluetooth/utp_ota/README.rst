.. _bluetooth_utp_ota:

Bluetooth: UTP OTA
##################

.. contents::
   :local:
   :depth: 2

The UTP OTA sample enables the Unified Test Protocol (UTP) over the air in the SoftDevice Controller and starts a connectable advertiser.

Requirements
************

The sample supports the following development kits:

.. table-from-sample-yaml::

Overview
********

At startup, the sample sends the ``SDC_HCI_OPCODE_CMD_LE_ENABLE_UTP_OTA`` HCI command and starts connectable advertising.
The sample supports pairing (:kconfig:option:`CONFIG_BT_SMP`) without bonding, because UTP OTA requires an encrypted link.
Advertising is restarted automatically when the connection is lost.

Configuration options
=====================

* :kconfig:option:`CONFIG_BT_CTLR_SDC_UTP_OTA` - Enables UTP over-the-air support in the controller.

Building and running
********************

|sample_path|

|build_and_run|
