.. _wifi_station_sample:

.. ncs-sample::
   :title: Wi-Fi: Station

   The Station sample demonstrates how to connect the Wi-Fi® station to a specified access point using Dynamic Host Configuration Protocol (DHCP).

Requirements
************

The sample supports the following development kits:

.. table-from-tests-yaml::

Overview
********

The sample can perform Wi-Fi operations such as connect and disconnect in the 2.4GHz and 5GHz bands depending on the capabilities of an access point.

Using this sample, the development kit can connect to the specified access point in :abbr:`STA (Station)` mode.

Power management
****************

On the ``nrf7120dk/nrf7120/cpuapp`` board target, the sample also enables the :ref:`lib_nrf71_idle_power` library and suspends the console while waiting for a connection state change to reduce the nRF71 Series application core's System ON idle current.
The console and logging stay enabled, as the suspended UART does not add to the idle current.

The sample uses the :ref:`lib_wifi_ready` library to check Wi-Fi readiness.
To use the :ref:`lib_wifi_ready` library, enable the :kconfig:option:`CONFIG_WIFI_READY_LIB` Kconfig option.

System OFF
==========

When you enable the :option:`CONFIG_STA_SAMPLE_SYSTEM_OFF` Kconfig option, the sample can put the SoC in System OFF on a button press.
This allows measuring the DTIM, System ON idle, and System OFF current with the same firmware.

Before entering System OFF, the sample brings the Wi-Fi interface down, which also powers down the nRF70 Series device or the nRF71 Series Wi-Fi core.
The ``sw0`` button (**Button 1** on the nRF7002 DK, **Button 0** on the nRF7120 DK) wakes the SoC up, after which the sample boots and connects to the access point again.

The System OFF button is the ``sysoff-btn`` devicetree alias if the board defines one, otherwise the ``sw1`` button.
On the nRF7120 DK, the sample uses **P3.00** instead of **Button 1** (**P4.01**).
Port 4 has no GPIOTE PORT event, so a low-power SENSE interrupt on it never fires in System ON.
An edge interrupt keeps a GPIOTE channel active, which raises the idle current.

Wi-Fi recovery
==============

The nRF70 and nRF71 Series devices include a watchdog-type mechanism to recover from unexpected Wi-Fi related scenarios.
When recovery is triggered, the driver resets the Wi-Fi interface (down and up), which restarts the Wi-Fi device.
During recovery, the application's network connection is lost, and the application must reestablish it once recovery is complete.

nRF70 Series specific features
==============================

nRF70 Series devices are companion ICs that connect to a host SoC over the Quad Serial Peripheral Interface (QSPI).
The following feature is specific to the QSPI host interface and is available only on nRF70 Series devices.

Quad Serial Peripheral Interface (QSPI) encryption
--------------------------------------------------

This sample demonstrates QSPI encryption API usage.
You can set the key using the :kconfig:option:`CONFIG_NRF70_QSPI_ENCRYPTION_KEY` Kconfig option.

If encryption of the QSPI traffic is required for the production devices, matching keys must be programmed in both the nRF7002 OTP and non-volatile storage associated with the host.
The key from non-volatile storage must be set as the encryption key using the APIs.

User interface
**************

The sample adds LED support to map with connection and disconnection events.

LED 1:
   Starts blinking when the sample is connected to the access point.

   Stops blinking when the sample is disconnected from the access point.

When the :option:`CONFIG_STA_SAMPLE_SYSTEM_OFF` Kconfig option is enabled, the sample also uses the following buttons:

**Button 1** on the nRF7002 DK, **Button 0** on the nRF7120 DK:
   Wakes the SoC up from System OFF.

**Button 2** on the nRF7002 DK, pin P3.00 on the nRF7120 DK:
   Puts the SoC in System OFF.
   On the nRF7120 DK, short **P3.00** to GND, or wire it to the **Button 1** signal.

Configuration
*************

|config|

Configuration options
=====================

The following sample-specific Kconfig options are used in this sample (located in :ncs-file:`/samples/wifi/sta/Kconfig`):

.. options-from-kconfig::
   :show-type:

You must configure the following Wi-Fi credentials in the :ncs-file:`/samples/wifi/sta/prj.conf` file:

.. include:: /includes/wifi_credentials_static.txt

.. note::
   You can also use ``menuconfig`` to configure ``Wi-Fi credentials``.

See :ref:`zephyr:menuconfig` in the Zephyr documentation for instructions on how to run ``menuconfig``.

IP addressing
*************
The sample uses DHCP to obtain an IP address for the Wi-Fi interface.
It starts with a default static IP address to handle networks without DHCP servers, or if the DHCP server is not available.
Successful DHCP handshake will override the default static IP configuration.

You can change the following default static configuration in the :ncs-file:`/samples/wifi/sta/prj.conf` file:

.. code-block:: console

  CONFIG_NET_CONFIG_MY_IPV4_ADDR="192.168.1.98"
  CONFIG_NET_CONFIG_MY_IPV4_NETMASK="255.255.255.0"
  CONFIG_NET_CONFIG_MY_IPV4_GW="192.168.1.1"

.. _wifi_station_sample_building_and_running:

Building and running
********************

.. |sample path| replace:: :file:`samples/wifi/sta`

.. include:: /includes/build_and_run_ns.txt

See the Requirements section for the board targets and shields supported by this sample.
For information about providing the ``SHIELD`` CMake option, see :ref:`cmake_options`.

.. include:: /includes/wifi_refer_sample_yaml_file.txt

Testing
*******

|test_sample|

#. |connect_kit|
#. |connect_terminal|

   The sample shows the following output:

   .. code-block:: console

    [00:00:02.016,235] <inf> sta: Connection requested
    [00:00:02.316,314] <inf> sta: ==================
    [00:00:02.316,314] <inf> sta: State: SCANNING
    [00:00:02.616,424] <inf> sta: ==================
    [00:00:02.616,424] <inf> sta: State: SCANNING
    [00:00:02.916,534] <inf> sta: ==================
    [00:00:02.916,534] <inf> sta: State: SCANNING
    [00:00:03.216,613] <inf> sta: ==================
    [00:00:03.216,613] <inf> sta: State: SCANNING
    [00:00:03.516,723] <inf> sta: ==================
    [00:00:03.516,723] <inf> sta: State: SCANNING
    [00:00:03.816,802] <inf> sta: ==================
    [00:00:03.816,802] <inf> sta: State: SCANNING
    [00:00:04.116,882] <inf> sta: ==================
    [00:00:04.116,882] <inf> sta: State: SCANNING
    [00:00:04.416,961] <inf> sta: ==================
    [00:00:04.416,961] <inf> sta: State: SCANNING
    [00:00:04.717,071] <inf> sta: ==================
    [00:00:04.717,071] <inf> sta: State: SCANNING
    [00:00:05.017,150] <inf> sta: ==================
    [00:00:05.017,150] <inf> sta: State: SCANNING
    [00:00:05.317,230] <inf> sta: ==================
    [00:00:05.317,230] <inf> sta: State: SCANNING
    [00:00:05.617,309] <inf> sta: ==================
    [00:00:05.617,309] <inf> sta: State: SCANNING
    [00:00:05.917,419] <inf> sta: ==================
    [00:00:05.917,419] <inf> sta: State: SCANNING
    [00:00:06.217,529] <inf> sta: ==================
    [00:00:06.217,529] <inf> sta: State: SCANNING
    [00:00:06.517,639] <inf> sta: ==================
    [00:00:06.517,639] <inf> sta: State: SCANNING
    [00:00:06.817,749] <inf> sta: ==================
    [00:00:06.817,749] <inf> sta: State: SCANNING
    [00:00:07.117,858] <inf> sta: ==================
    [00:00:07.117,858] <inf> sta: State: SCANNING
    [00:00:07.336,730] <inf> wpa_supp: wlan0: SME: Trying to authenticate with aa:bb:cc:dd:ee:ff (SSID='<MySSID>' freq=5785 MHz)
    [00:00:07.353,027] <inf> nrf_wifi: nrf_wifi_wpa_supp_authenticate:Authentication request sent successfully

    [00:00:07.417,938] <inf> sta: ==================
    [00:00:07.417,938] <inf> sta: State: AUTHENTICATING
    [00:00:07.606,628] <inf> wpa_supp: wlan0: Trying to associate with aa:bb:cc:dd:ee:ff (SSID='<MySSID>' freq=5785 MHz)
    [00:00:07.609,680] <inf> nrf_wifi: nrf_wifi_wpa_supp_associate: Association request sent successfully

    [00:00:07.621,978] <inf> wpa_supp: wpa_drv_zep_get_ssid: SSID size: 5

    [00:00:07.622,070] <inf> wpa_supp: wlan0: Associated with aa:bb:cc:dd:ee:ff
    [00:00:07.622,192] <inf> wpa_supp: wlan0: CTRL-EVENT-CONNECTED - Connection to aa:bb:cc:dd:ee:ff completed [id=0 id_str=]
    [00:00:07.622,192] <inf> sta: Connected
    [00:00:07.623,779] <inf> wpa_supp: wlan0: CTRL-EVENT-SUBNET-STATUS-UPDATE status=0
    [00:00:07.648,406] <inf> net_dhcpv4: Received: 192.168.119.6
    [00:00:07.648,468] <inf> net_config: IPv4 address: 192.168.119.6
    [00:00:07.648,498] <inf> net_config: Lease time: 3599 seconds
    [00:00:07.648,498] <inf> net_config: Subnet: 255.255.255.0
    [00:00:07.648,529] <inf> net_config: Router: 192.168.119.147
    [00:00:07.648,559] <inf> sta: DHCP IP address: 192.168.119.6
    [00:00:07.720,153] <inf> sta: ==================
    [00:00:07.720,153] <inf> sta: State: COMPLETED
    [00:00:07.720,153] <inf> sta: Interface Mode: STATION
    [00:00:07.720,184] <inf> sta: Link Mode: WIFI 6 (802.11ax/HE)
    [00:00:07.720,184] <inf> sta: SSID: <MySSID>
    [00:00:07.720,214] <inf> sta: BSSID: aa:bb:cc:dd:ee:ff
    [00:00:07.720,214] <inf> sta: Band: 5GHz
    [00:00:07.720,214] <inf> sta: Channel: 157
    [00:00:07.720,245] <inf> sta: Security: OPEN
    [00:00:07.720,245] <inf> sta: MFP: UNKNOWN
    [00:00:07.720,245] <inf> sta: RSSI: -57
    [00:00:07.720,245] <inf> sta: Static IP address:


Wi-Fi recovery testing
======================

To test the Wi-Fi recovery functionality, follow the instructions for your Nordic Wi-Fi Series device.

nRF70 Series
------------

To test Wi-Fi recovery, you must build the sample with the :kconfig:option:`CONFIG_SHELL` and :kconfig:option:`CONFIG_NRF70_UTIL` Kconfig options.

#. Trigger Wi-Fi recovery using the following command:

   .. code-block:: console

      nrf70 util rpu_recovery_test

   If recovery is triggered, you should see an output similar to the following:

   .. code-block:: console

      RPU recovery triggered

nRF71 Series
------------

To test Wi-Fi recovery, you must build the sample with the :kconfig:option:`CONFIG_SHELL` and :c:macro:`CONFIG_NRF71_WIFI_UTIL_SHELL` Kconfig options.

#. Trigger Wi-Fi recovery using the following command:

   .. code-block:: console

      nrf71 util rpu_recovery_test

   If recovery is triggered, you should see an output similar to the following:

   .. code-block:: console

      RPU recovery triggered

.. _wifi_sta_performance_testing_memory_footprint:

Performance testing and memory footprint analysis
=================================================

The sample can be used to test the performance of the Wi-Fi connection.
The performance tuning is done to achieve a trade-off between memory usage and performance.

You can use the :ncs-file:`/samples/wifi/sta/overlay-zperf.conf` file to run the performance test.
The default build, without the overlay, is used for memory footprint testing and analysis.
The overlay must be enabled to run the performance test corresponding to the memory footprints.

Power management testing
========================

You can use this sample to measure the current consumption of the host SoC and the Wi-Fi device while the sample is connected to an access point.
The measurement setup and the expected current consumption depend on the Nordic Wi-Fi device you use.

nRF70 Series
------------

You can use this sample to measure the current consumption of both the nRF5340 SoC and the nRF7002 device independently by using two separate Power Profiler Kit II (PPK2) devices.
The nRF5340 SoC is connected to the first PPK2 and the nRF7002 DK is connected to the second PPK2.

See `Measuring current`_ for more information about how to set up and measure the current consumption of both the nRF5340 SoC and the nRF7002 device.

The average current consumption in an idle case can be around ~1-2 mA in the nRF5340 SoC and ~15 µA in the nRF7002 device.

See :ref:`app_power_opt` for more information on power management testing and usage of the PPK2.

nRF71 Series
------------

On the ``nrf7120dk/nrf7120/cpuapp`` and ``nrf7120dk/nrf7120/cpuapp/ns`` board targets, the sample is configured for current measurements.
The :ncs-file:`boards/nrf7120dk_nrf7120_cpuapp.conf` file enables the :ref:`lib_nrf71_idle_power` library and disables the console, serial, logging, and boot banner.
This avoids the UART and log output adding to the idle current.
The sample keeps the default :kconfig:option:`CONFIG_NRF71_IDLE_POWER_RAM_RETAIN_FULL` RAM retention tier, because the other tiers can cause issues in Wi-Fi builds.

To measure the current consumption, complete the following steps:

#. Build and program the sample for the ``nrf7120dk/nrf7120/cpuapp`` board target.
   Set the static Wi-Fi credentials in the :ncs-file:`prj.conf` file, as described in the `Configuration`_ section, because the console is disabled.
#. Connect a Power Profiler Kit II (PPK2) to the current measurement pins of the nRF7120 DK.
   See `Measuring current`_ and the nRF7120 DK documentation for the measurement setup.
#. Reset the development kit and wait until it connects to the access point.
#. Measure the average current while the sample is connected and idle.

To debug unexpected idle current, see the diagnostics in the :ref:`lib_nrf71_idle_power` library documentation.
These diagnostics provide a snapshot of the power-state registers that you can correlate with the PPK2 trace.
These diagnostics need a console, so use them in a separate build that does not disable it.

Dependencies
************

This sample uses the following |NCS| libraries:

* :ref:`nrf_security`
* :ref:`lib_wifi_ready`
* :ref:`Wi-Fi credentials <zephyr:lib_wifi_credentials>`
