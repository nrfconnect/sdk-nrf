.. _bluetooth_decision_based_adv_filtering:

.. ncs-sample::
   :title: Bluetooth: Decision-Based Advertising Filtering

   The Decision-Based Advertising Filtering (DBAF) sample demonstrates how a Bluetooth® LE scanner filters extended advertisements on the primary channel before receiving the secondary payload.
   It consists of an Advertiser application and a Scanner application that share a demonstration key and filter on the Nordic Semiconductor company ID (``0x0059``) in decision data.

Requirements
************

The sample supports the following development kits:

.. table-from-tests-yaml::

To run this sample, you need two development kits, one programmed with the :file:`advertiser` application and the other programmed with the :file:`scanner` application.
A serial terminal connection to each development kit is required to observe the logs.

Overview
********

With Decision-Based Advertising Filtering, an advertiser begins each advertising event with a decision PDU (``ADV_DECISION_IND``) on the primary channel instead of a standard extended advertising header.
A scanner that enables decision filtering evaluates its decision instructions against the decision PDU in the controller and receives the secondary PDU (``AUX_ADV_IND``) only if a group of tests passes.
Non-matching decision PDUs and all standard advertisements are discarded by the controller without waking the host.

The sample demonstrates the following behaviors:

* Resolvable Tag and privacy synchronization - The advertiser enables Bluetooth LE privacy with a 30-second Resolvable Private Address (RPA) timeout (:kconfig:option:`CONFIG_BT_RPA_TIMEOUT`).
  Each time the RPA rotates, the host automatically generates a new Resolvable Tag from the shared key so the tag and address change together.
  The scanner continues accepting the advertiser across address rotations without interruption.
* Decision data filtering - In Bluetooth LE, the non-tag portion of an ``ADV_DECISION_IND`` payload is application-defined Decision Data (up to 8 octets, or up to 2 octets when combined with a 6-octet Resolvable Tag).
  This sample places the 2-octet Nordic Semiconductor company ID (``0x0059``) in its decision data to demonstrate exact-match filtering.
* AND/OR decision instructions - The scanner cycles through the following three instruction sets:

  * ``resolvable tag only`` - One group testing the Resolvable Tag against the shared key.
  * ``Nordic Semiconductor company ID`` - One group requiring both the Resolvable Tag and the 2-octet Nordic Semiconductor company ID (``0x0059``) (logical AND within a group).
  * ``Nordic Semiconductor company ID OR nearby`` - Two groups, one requiring the Resolvable Tag and Nordic Semiconductor company ID ``0x0059``, and a second requiring the Resolvable Tag and RSSI at or above the :option:`CONFIG_SAMPLE_DBAF_NEARBY_RSSI_MIN` Kconfig option (logical OR across groups).

* Scan mode comparison - The scanner prints each received advertisement (address and RSSI) as it arrives.
  You can cycle between three scan modes:

  * DBAF only (``BT_LE_SCAN_OPT_DECISIONS_ONLY``)
  * DBAF + normal (``BT_LE_SCAN_OPT_DECISIONS``)
  * DBAF off (``BT_LE_SCAN_OPT_NONE``)

  Switching between these modes changes between receiving only decision advertisements, receiving both decision and regular advertisements, and receiving only regular advertisements.

User interface
**************

The buttons and LEDs work as follows:

Advertiser
==========

.. tabs::

   .. group-tab:: nRF53 DKs

      * **Button 1** (``DK_BTN1``) - Toggles whether the Nordic Semiconductor company ID (``0x0059``) is included in the decision data alongside the Resolvable Tag.
      * **LED 1** (``DK_LED1``) - Lit when the Nordic Semiconductor company ID is included in the decision data, off when only the Resolvable Tag is sent.

   .. group-tab:: nRF54 DKs

      * **Button 0** (``DK_BTN1``) - Toggles whether the Nordic Semiconductor company ID (``0x0059``) is included in the decision data alongside the Resolvable Tag.
      * **LED 0** (``DK_LED1``) - Lit when the Nordic Semiconductor company ID is included in the decision data, off when only the Resolvable Tag is sent.

Scanner
=======

.. tabs::

   .. group-tab:: nRF53 DKs

      * **Button 1** (``DK_BTN1``) - Cycles through the three DBAF instruction sets (``resolvable tag only``, ``Nordic Semiconductor company ID``, and ``Nordic Semiconductor company ID OR nearby``).
      * **Button 2** (``DK_BTN2``) - Cycles through the three scan modes (``DBAF only``, ``DBAF + normal``, and ``DBAF off``).
      * **LED 1** (``DK_LED1``) - Lit when DBAF filtering is enabled (``DBAF only`` or ``DBAF + normal``).
      * **LED 2** (``DK_LED2``) - Lit when normal (non-decision) advertisements are also received (``DBAF + normal`` or ``DBAF off``).
      * **LED 3** (``DK_LED3``) - Lit when DBAF is enabled and the active instruction set is ``Nordic Semiconductor company ID``.
      * **LED 4** (``DK_LED4``) - Lit when DBAF is enabled and the active instruction set is ``Nordic Semiconductor company ID OR nearby``.

   .. group-tab:: nRF54 DKs

      * **Button 0** (``DK_BTN1``) - Cycles through the three DBAF instruction sets (``resolvable tag only``, ``Nordic Semiconductor company ID``, and ``Nordic Semiconductor company ID OR nearby``).
      * **Button 1** (``DK_BTN2``) - Cycles through the three scan modes (``DBAF only``, ``DBAF + normal``, and ``DBAF off``).
      * **LED 0** (``DK_LED1``) - Lit when DBAF filtering is enabled (``DBAF only`` or ``DBAF + normal``).
      * **LED 1** (``DK_LED2``) - Lit when normal (non-decision) advertisements are also received (``DBAF + normal`` or ``DBAF off``).
      * **LED 2** (``DK_LED3``) - Lit when DBAF is enabled and the active instruction set is ``Nordic Semiconductor company ID``.
      * **LED 3** (``DK_LED4``) - Lit when DBAF is enabled and the active instruction set is ``Nordic Semiconductor company ID OR nearby``.

Configuration
*************

|config|

.. important::
   The :option:`CONFIG_SAMPLE_DBAF_KEY` Kconfig option is a fixed demonstration key compiled into both images so the sample works out of the box.
   It is not a key provisioning mechanism and must not be used in production products.

Configuration options
=====================

The following sample-specific options are defined in the :ncs-file:`advertiser/Kconfig </samples/bluetooth/decision_based_adv_filtering/advertiser/Kconfig>` and :ncs-file:`scanner/Kconfig </samples/bluetooth/decision_based_adv_filtering/scanner/Kconfig>` files (:option:`CONFIG_SAMPLE_DBAF_KEY` is shared by both images and must match on both devices):

.. option:: CONFIG_SAMPLE_DBAF_KEY

   ``(string)`` Shared 128-bit DBAF Resolvable Tag demonstration key (32 hex chars).
   Default is ``"00112233445566778899aabbccddeeff"``.
   This key is compiled into both images for demonstration only and must not be used in production.

.. option:: CONFIG_SAMPLE_DBAF_NEARBY_RSSI_MIN

   ``(int)`` Minimum RSSI (dBm) for the scanner's nearby DBAF instruction group.
   Default is ``-55`` (valid range ``-127`` to ``20``).

Additional configuration
========================

Check and configure the following library and subsystem Kconfig options:

* :kconfig:option:`CONFIG_BT_BROADCASTER` - Enables the Bluetooth LE Broadcaster role (Advertiser).
* :kconfig:option:`CONFIG_BT_OBSERVER` - Enables the Bluetooth LE Observer role (Scanner).
* :kconfig:option:`CONFIG_BT_EXT_ADV` - Enables Extended Advertising and Scanning support.
* :kconfig:option:`CONFIG_BT_DECISION_BASED_ADV_FILTERING` - Enables DBAF support.
* :kconfig:option:`CONFIG_BT_PRIVACY` - Enables Bluetooth LE privacy and RPA rotation (Advertiser).
* :kconfig:option:`CONFIG_BT_RPA_TIMEOUT` - Sets the RPA rotation interval in seconds (Advertiser, set to 30 seconds).
* :kconfig:option:`CONFIG_DK_LIBRARY` - Enables DK buttons and LEDs support.

Building and running
********************

.. |sample path| replace:: :file:`samples/bluetooth/decision_based_adv_filtering`

.. include:: /includes/build_and_run.txt

Build and program :ncs-file:`/samples/bluetooth/decision_based_adv_filtering/advertiser` on one development kit and :ncs-file:`/samples/bluetooth/decision_based_adv_filtering/scanner` on the second development kit.

Testing
=======

|test_sample|

.. tabs::

   .. group-tab:: nRF53 DKs

      1. Program one development kit with the :ncs-file:`/samples/bluetooth/decision_based_adv_filtering/advertiser` image and a second development kit with the :ncs-file:`/samples/bluetooth/decision_based_adv_filtering/scanner` image.
      #. |connect_terminal_specific|
      #. Reset both development kits.
      #. Observe that the scanner starts in ``DBAF only`` mode (``resolvable tag only``) and prints ``Adv received`` lines for the DBAF advertiser with its address and RSSI.
         Other nearby Bluetooth LE devices are not reported.
      #. Wait 30 seconds and observe that the scanner continues logging advertisements under a new Resolvable Private Address without interruption.
      #. Press **Button 1** on the scanner to switch to ``Nordic Semiconductor company ID``.
         Observe that ``Adv received`` messages stop appearing because the advertiser only has the Resolvable Tag.
      #. Press **Button 1** on the advertiser to include the Nordic Semiconductor company ID (``0x0059``) in its decision data (**LED 1** turns on).
         Observe that the scanner resumes printing ``Adv received`` messages.
      #. Press **Button 1** on the advertiser again to omit the company ID (**LED 1** turns off), then press **Button 1** on the scanner to select ``Nordic Semiconductor company ID OR nearby``.
         Move the two development kits closer together and farther apart to verify that advertisements are reported when the RSSI is at or above :option:`CONFIG_SAMPLE_DBAF_NEARBY_RSSI_MIN` even without the company ID, and are also reported at longer range when **Button 1** on the advertiser re-enables the Nordic Semiconductor company ID.
      #. Press **Button 2** on the scanner to switch to ``DBAF + normal`` (**LED 1** and **LED 2** both lit).
         Observe that advertisements from both the matching DBAF advertiser and nearby regular Bluetooth LE advertisers are printed.
      #. Press **Button 2** again to switch to ``DBAF off`` (**LED 2** lit, **LED 1** off).
         Observe that only regular Bluetooth LE advertisers are printed and decision PDUs are ignored.
         Press **Button 2** once more to return to ``DBAF only`` and observe that only matching DBAF advertisements are printed again.

   .. group-tab:: nRF54 DKs

      1. Program one development kit with the :ncs-file:`/samples/bluetooth/decision_based_adv_filtering/advertiser` image and a second development kit with the :ncs-file:`/samples/bluetooth/decision_based_adv_filtering/scanner` image.
      #. |connect_terminal_specific|
      #. Reset both development kits.
      #. Observe that the scanner starts in ``DBAF only`` mode (``resolvable tag only``) and prints ``Adv received`` lines for the DBAF advertiser with its address and RSSI.
         Other nearby Bluetooth LE devices are not reported.
      #. Wait 30 seconds and observe that the scanner continues logging advertisements under a new Resolvable Private Address without interruption.
      #. Press **Button 0** on the scanner to switch to ``Nordic Semiconductor company ID``.
         Observe that ``Adv received`` messages stop appearing because the advertiser only has the Resolvable Tag.
      #. Press **Button 0** on the advertiser to include the Nordic Semiconductor company ID (``0x0059``) in its decision data (**LED 0** turns on).
         Observe that the scanner resumes printing ``Adv received`` messages.
      #. Press **Button 0** on the advertiser again to omit the company ID (**LED 0** turns off), then press **Button 0** on the scanner to select ``Nordic Semiconductor company ID OR nearby``.
         Move the two development kits closer together and farther apart to verify that advertisements are reported when the RSSI is at or above :option:`CONFIG_SAMPLE_DBAF_NEARBY_RSSI_MIN` even without the company ID, and are also reported at longer range when **Button 0** on the advertiser re-enables the Nordic Semiconductor company ID.
      #. Press **Button 1** on the scanner to switch to ``DBAF + normal`` (**LED 0** and **LED 1** both lit).
         Observe that advertisements from both the matching DBAF advertiser and nearby regular Bluetooth LE advertisers are printed.
      #. Press **Button 1** again to switch to ``DBAF off`` (**LED 1** lit, **LED 0** off).
         Observe that only regular Bluetooth LE advertisers are printed and decision PDUs are ignored.
         Press **Button 1** once more to return to ``DBAF only`` and observe that only matching DBAF advertisements are printed again.

Sample output
=============

The following output is displayed in the console:

.. tabs::

   .. group-tab:: Advertiser

      .. code-block:: console

         [00:00:00.250,000] <inf> dbaf_advertiser: Starting Bluetooth Decision-Based Advertising Filtering advertiser sample
         ...
         [00:00:00.280,000] <inf> dbaf_advertiser: Bluetooth initialized
         [00:00:00.290,000] <inf> dbaf_advertiser: Decision data: Resolvable Tag only
         [00:00:00.300,000] <inf> dbaf_advertiser: Advertising started with RPA: R:4A:12:9C:80:3E:51
         [00:00:00.300,000] <inf> dbaf_advertiser: Button 0: toggle Nordic Semiconductor company ID (0x0059) in decision data
         [00:00:42.100,000] <inf> dbaf_advertiser: Decision data: Resolvable Tag + Nordic Semiconductor company ID (0x0059)

   .. group-tab:: Scanner

      .. code-block:: console

         [00:00:00.250,000] <inf> dbaf_scanner: Starting Bluetooth Decision-Based Advertising Filtering scanner sample
         ...
         [00:00:00.280,000] <inf> dbaf_scanner: Bluetooth initialized
         [00:00:00.285,000] <inf> dbaf_scanner: Decision instructions set to: resolvable tag only
         [00:00:00.290,000] <inf> dbaf_scanner: Scanning started (DBAF only, filter: resolvable tag only)
         [00:00:00.290,000] <inf> dbaf_scanner: Button 0: cycle DBAF filter (resolvable tag only / Nordic Semiconductor company ID / Nordic Semiconductor company ID OR nearby)
         [00:00:00.290,000] <inf> dbaf_scanner: Button 1: cycle scan mode (DBAF only / DBAF + normal / DBAF off)
         [00:00:00.450,000] <inf> dbaf_scanner: Adv received: R:4A:12:9C:80:3E:51, RSSI -42 dBm
         [00:00:00.950,000] <inf> dbaf_scanner: Adv received: R:4A:12:9C:80:3E:51, RSSI -42 dBm
         [00:00:30.520,000] <inf> dbaf_scanner: Adv received: R:6F:88:14:D2:71:A3, RSSI -43 dBm
         [00:00:35.010,000] <inf> dbaf_scanner: Decision instructions set to: Nordic Semiconductor company ID
         [00:00:42.360,000] <inf> dbaf_scanner: Adv received: R:6F:88:14:D2:71:A3, RSSI -42 dBm
         [00:00:50.100,000] <inf> dbaf_scanner: Scanning started (DBAF + normal, filter: Nordic Semiconductor company ID)
         [00:00:50.140,000] <inf> dbaf_scanner: Adv received: R:58:91:C2:10:AB:04, RSSI -68 dBm
         [00:00:50.210,000] <inf> dbaf_scanner: Adv received: R:6F:88:14:D2:71:A3, RSSI -42 dBm
         [00:00:55.000,000] <inf> dbaf_scanner: Scanning started (DBAF off)
         [00:00:55.060,000] <inf> dbaf_scanner: Adv received: R:58:91:C2:10:AB:04, RSSI -67 dBm

Dependencies
************

This sample uses the following |NCS| library:

* :ref:`dk_buttons_and_leds_readme`

It uses the following `sdk-nrfxlib`_ library:

* :ref:`nrfxlib:softdevice_controller`

It uses the following Zephyr libraries:

* :ref:`zephyr:bluetooth_api`:

  * :ncs-file:`zephyr:/include/zephyr/bluetooth/addr.h`
  * :ncs-file:`zephyr:/include/zephyr/bluetooth/bluetooth.h`
  * :ncs-file:`zephyr:/include/zephyr/bluetooth/decision.h`
  * :ncs-file:`zephyr:/include/zephyr/bluetooth/gap.h`

* :ref:`zephyr:kernel_api`:

  * :ncs-file:`zephyr:/include/zephyr/kernel.h`

* :ref:`zephyr:logging_api`:

  * :ncs-file:`zephyr:/include/zephyr/logging/log.h`
