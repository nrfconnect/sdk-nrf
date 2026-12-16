.. _bluetooth_utp:

.. ncs-sample::
   :title: Bluetooth: UTP

   This sample builds a Bluetooth® LE HCI controller that is accessed over UART and that supports the Unified Test Protocol (UTP), the Nordic UTP extensions, and Direct Test Mode (DTM) over HCI.

Requirements
************

The sample supports the following development kits:

.. table-from-tests-yaml::

Additionally, the sample requires one of the following testing devices:

* Dedicated test equipment that supports HCI over UART and the Unified Test Protocol.
  This can be, for example, a Bluetooth RFPHY tester.
  See :ref:`bluetooth_utp_testing`.
* A computer that sends HCI commands over the serial port of the development kit.

Overview
********

The sample is based on the Zephyr :zephyr:code-sample:`bluetooth_hci_uart_async` sample.
It runs the Bluetooth LE controller on the device and exposes it to the host as an HCI H4 transport over UART.
The controller supports the following test features:

* UTP
* Nordic UTP extensions
* DTM over HCI

You can use the sample to test the following features of the radio:

* Transmission power and receiver sensitivity
* Frequency offset and drift
* Modulation characteristics
* Packet error rate
* Intermodulation performance

Implementation
==============

The sample reuses the sources of the Zephyr :zephyr:code-sample:`bluetooth_hci_uart_async` sample.
The controller is configured in the :ncs-file:`/samples/bluetooth/utp/prj.conf` file and the UART used for HCI is selected in a devicetree overlay.

Unlike the :ref:`direct_test_mode` sample, no conversion between the 2-wire UART protocol and HCI is needed, because the host speaks HCI directly.

UART configuration
==================

The UART that carries the HCI traffic is set as the ``zephyr,bt-c2h-uart`` chosen node and is configured to run at 1000000 baud with hardware flow control.
The sample removes the console, shell, MCUmgr, and Bluetooth monitor assignments from the chosen nodes, so that they do not interfere with the HCI UART.

Each supported board has its own overlay in the :file:`boards` directory.
The following table lists the UART instances used on each board:

.. list-table::
   :header-rows: 1

   * - Board target
     - HCI UART
   * - ``nrf5340dk/nrf5340/cpunet``
     - ``uart0``
   * - ``nrf54h20dk/nrf54h20/cpurad``
     - ``uart135``
   * - ``nrf54l15dk/nrf54l05/cpuapp``, ``nrf54l15dk/nrf54l10/cpuapp``, ``nrf54l15dk/nrf54l15/cpuapp``
     - ``uart20``
   * - ``nrf54lc10dk/nrf54lc10a/cpuapp``
     - ``uart30``
   * - ``nrf54lm20dk/nrf54lm20b/cpuapp``
     - ``uart20``
   * - ``nrf54ls05dk/nrf54ls05a/cpuapp``, ``nrf54ls05dk/nrf54ls05b/cpuapp``
     - ``uart20``
   * - ``nrf54lv10dk/nrf54lv10a/cpuapp``
     - ``uart20``
   * - ``nrf7120dk/nrf7120/cpuapp``
     - ``uart20``

.. note::
   On the nRF5340 DK, the sample runs on the network core.
   Sysbuild builds and programs the :ref:`nrf5340_empty_app_core` sample on the application core, which starts the network core and forwards the UART pins to it.

Configuration
*************
|config|

Configuration options
=====================

The sample configuration is in the :ncs-file:`/samples/bluetooth/utp/prj.conf` file.
To enable and configure UTP, the sample enables the following Kconfig options:

* :kconfig:option:`CONFIG_BT_CTLR_SDC_UTP_HCI` - Enables UTP over HCI support in the controller.
* :kconfig:option:`CONFIG_BT_CTLR_SDC_UTP_VS_NORDIC` - Enables the Nordic vendor-specific UTP additions.

.. _bluetooth_utp_cs_config:

Channel Sounding configuration
------------------------------

The :ncs-file:`/samples/bluetooth/utp/overlay-cs.conf` Kconfig fragment adds support for the Channel Sounding (CS) test commands to the controller.
It enables the following Kconfig options:

* :kconfig:option:`CONFIG_BT_CTLR_CHANNEL_SOUNDING` - Enables Channel Sounding in the controller.
* :kconfig:option:`CONFIG_BT_CTLR_CHANNEL_SOUNDING_TEST` - Enables the ``LE CS Test`` and ``LE CS Test End`` HCI commands.
  This option depends on :kconfig:option:`CONFIG_BT_CTLR_CHANNEL_SOUNDING` and is enabled by default when CS is enabled.
  The fragment sets it explicitly so that it does not depend on the default.

The fragment is not part of the default configuration.
To add it to the build, set the ``EXTRA_CONF_FILE`` CMake variable to the fragment when building the sample:

.. code-block:: console

   west build -b nrf54l15dk/nrf54l15/cpuapp samples/bluetooth/utp -- -DEXTRA_CONF_FILE=overlay-cs.conf

See :ref:`configuring_kconfig` for other ways to add a configuration fragment, for example, in the |nRFVSC|.

You can use the fragment only on board targets whose radio supports CS:
These are the following boards:

* ``nrf54l15dk/nrf54l05/cpuapp``, ``nrf54l15dk/nrf54l10/cpuapp``, ``nrf54l15dk/nrf54l15/cpuapp``
* ``nrf54lc10dk/nrf54lc10a/cpuapp``
* ``nrf54lm20dk/nrf54lm20a/cpuapp``
* ``nrf54lm20dk/nrf54lm20b/cpuapp``
* ``nrf54lv10dk/nrf54lv10a/cpuapp``
* ``nrf7120dk/nrf7120/cpuapp``

On other boards, such as ``nrf5340dk/nrf5340/cpunet``, :kconfig:option:`CONFIG_BT_CTLR_CHANNEL_SOUNDING` cannot be enabled and the fragment has no effect.
The remaining CS options of the controller keep their default values (for example, both the initiator and reflector roles are supported).

Debugging
*********

The HCI UART is the only UART used by the sample.
The console, shell and Bluetooth monitor are not available on it, and the default configuration does not enable logging.
If you want to view debug messages, enable logging with an alternative backend, such as RTT.
See :ref:`testing_rtt_connect` and :ref:`debugging` for details.

Building and running
********************

.. |sample path| replace:: :file:`samples/bluetooth/utp`

.. include:: /includes/build_and_run.txt

.. _bluetooth_utp_testing:

Testing
=======

After programming the sample to your development kit, connect the host to the serial port of the HCI UART.
Use eight data bits, no parity, one stop bit, a baud rate of 1000000 and hardware flow control enabled.
Then send HCI commands to the controller, using one of the following methods:

* Use a certified tester or an RFPHY tester that supports HCI over UART.
  The setup and test procedures depend on the tester used.
  See the tester documentation for details.
* Use a host application that implements the HCI H:4 transport and sends the UTP commands.
* Use the Python shell distributed with the sample.
  See :ref:`bluetooth_utp_scripts`.

A typical test sequence consists of the following steps:

1. Reset the controller using the ``HCI Reset`` command.
#. Enable the ``LE meta`` event using the ``Set Event Mask`` command.
#. Enable the ``LE UTP Receive`` event using the ``LE Set Event Mask`` command.
#. Configure the test, for example the PHY, the packet length, the packet pattern and the frequency, using the ``LE UTP Send`` command.
#. Observe the ``LE UTP Receive`` event to check if the parameters were accepted.
#. Start the test, for example a transmitter or receiver test, using the ``LE UTP Send`` command.
#. Observe the ``LE UTP Receive`` event to check if the test was started.
#. End the test and read the result, for example the number of received packets.

.. _bluetooth_utp_scripts:

Testing with the Python scripts
-------------------------------

The :ncs-file:`/samples/bluetooth/utp/scripts` directory contains Python scripts that can connect to a device running the sample over UART and send and receive UTP messages using HCI.
The scripts require Python 3 and the ``pyserial`` package (``pip install pyserial``).
The :file:`utp_shell.py` script uses ``nrfutil device list`` to list the connected devices when no serial port is provided.

Both the :file:`utp_shell.py` and :file:`run_script.py` scripts open the serial port at a baud rate of 1000000 with hardware flow control enabled, and send an ``HCI Reset`` command before executing any other command.
If communication to the device fails, try a lower baud rate.
Change the baud rate in the board overlay in the devicetree configuration, and use the ``--baud`` option to set the same baud rate in the scripts.

Interactive shell
~~~~~~~~~~~~~~~~~

The :ncs-file:`/samples/bluetooth/utp/scripts/utp_shell.py` script starts an interactive shell for the controller.
To use the script, complete the following steps:

1. Go to the :ncs-file:`/samples/bluetooth/utp` directory.
#. Start the shell, optionally specifying the serial port of the HCI UART and a file to log the executed commands:

   .. code-block:: console

      python3 scripts/utp_shell.py /dev/ttyACM1 --log my_test.txt

   If you do not specify a port, the script lists the connected devices and prompts you to select one.
#. Type ``?`` to list the available commands, grouped by category, or ``help <command>`` to see the usage and the allowed values of a command.
   Press Tab to complete command names, parameter names, and parameter values.
#. Run the commands of your test.
   Parameters can be given by position or by name, and numbers in decimal or as ``0x`` hexadecimal values.
   For example:

   .. code-block:: console

      utp> vs_set_tx_mode BACK_TO_BACK
      utp> set_payload_length 10
      utp> vs_set_frequency 2440
      utp> start_test TRANSMITTER
      utp> stop_test

#. Type ``exit`` or press Ctrl+D to leave the shell.

When the ``--log`` option is used, every successfully executed test command is written to the given file, one command per line.
The file can be replayed using the :ncs-file:`/samples/bluetooth/utp/scripts/run_script.py` script.
The log file must be located in the current directory or one of its subdirectories.

Running a script
~~~~~~~~~~~~~~~~

The :ncs-file:`/samples/bluetooth/utp/scripts/run_script.py` script runs a file with one command per line, using the same syntax as the interactive shell.
Empty lines and lines starting with ``#`` are ignored.
The file can be a log created with ``utp_shell.py --log`` or a file written manually.

.. code-block:: console

   python3 scripts/run_script.py my_test.txt /dev/ttyACM1

The script resets the controller, prints and executes each command, and stops with an error message at the first unknown or failing command.
The script executes the commands sequentially, without any delay between them.
To wait between commands, add a ``delay <seconds>`` line between the commands in the input file.
Events from the controller are still printed while the script waits.
For example, the following minimal file runs a receiver test with the default configuration for 2.5 seconds:

.. code-block:: none

   start_test RECEIVER
   delay 2.5
   stop_test

.. _bluetooth_utp_cs_testing:

Testing Channel Sounding
------------------------

When the sample is built with the :ncs-file:`/samples/bluetooth/utp/overlay-cs.conf` fragment (see :ref:`bluetooth_utp_cs_config`), the controller accepts the ``LE CS Test`` and ``LE CS Test End`` HCI commands.
These are HCI commands rather than UTP messages, and they can be used without a connection.
Use these commands from a certified tester or the Python scripts described in :ref:`bluetooth_utp_scripts`.

The scripts provide the following commands in the ``Channel Sounding test commands`` category:

* ``cs_test`` - Sends ``LE CS Test`` and starts a single CS procedure with the given parameters, using the device as either an initiator or a reflector.
  All parameters except the role have default values.
  Type ``help cs_test`` to see the default values.
* ``cs_test_end`` - Sends ``LE CS Test End`` and stops the running test.

The ``LE CS Test`` command returns immediately.
The ``LE CS Subevent Result`` and ``LE CS Subevent Result Continue`` events with the results of the test are printed as soon as they arrive.
The test completes when all results are reported.
If you want to stop it earlier, use ``cs_test_end``.
A new test cannot be started until the previous one has completed or been stopped.

For example, to run a test with a reflector on one device and an initiator on another, start a shell for each of the kits and run the following commands:

.. code-block:: console

   utp> cs_test reflector max_num_subevents=2
   utp> cs_test initiator max_num_subevents=2

Start the reflector first, as the initiator does not wait for the reflector device to be ready before starting its transmission.
Both devices must use the same test parameters, such as the PHY, RTT type, channels, and ``drbg_nonce``.
To run the test on a single channel, use the ``channels`` parameter.
The parameter is a comma-separated list of channels or ranges of channels in decimal, for example ``channels=10,27`` or ``channels=10-20,27``.

.. note::
   The commands fail with an error status if the controller was built without the :ncs-file:`/samples/bluetooth/utp/overlay-cs.conf` fragment.

Dependencies
************

This sample uses the following Zephyr libraries:

* :ref:`zephyr:bluetooth_api`
* :ref:`zephyr:uart_api`
