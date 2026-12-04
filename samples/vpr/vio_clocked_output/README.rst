.. _vpr_vio_clocked_output:

VPR VIO clocked output
######################

.. contents::
   :local:
   :depth: 2

The sample emulates a UART transmitter by driving a single GPIO pin from a :term:`VPR Core` (either :term:`Fast Lightweight Processor (FLPR, pronounced “Flipper”)` or :term:`Peripheral Processor (PPR, pronounced “Pepper”)`).
It uses counter-paced buffered VIO output.
This sample is not intended to be a full UART implementation.
It is a showcase of how to implement similar protocols.

Application overview
********************

The sample combines two of the VPR CSR features:

* VTIM counter 0 runs as the bit-clock (baud-rate) generator.
  It counts down to zero.
  When it hits zero, it generates an event and reloads the bit period.

* Every bit will be set in the buffered output register.
  On the event from the timer, the bit will be output on the pin.

The loop that sends the bits needs 6 clock ticks, so baud rates of up to 1/6th of the VPR clock can be achieved.

The application drives the VIO bit selected with :kconfig:option:`CONFIG_APP_VIO_PIN`.

* On the nRF9xx, the pin is assigned to the VPR through the UICR, generated from the ``vpr_launcher`` devicetree overlay.
* On the nRF54L series, the FLPR routes the pin to the VPR at runtime, using :kconfig:option:`CONFIG_APP_TX_GPIO_PORT` and :kconfig:option:`CONFIG_APP_TX_GPIO_PIN`.

Requirements
************

The sample supports the following development kits and cores:

.. table-from-sample-yaml::

Pin mapping
===========

The TX pin depends on the target.
The defaults, set in the board ``.conf`` files and/or routed in the matching ``vpr_launcher`` overlay, are:

.. list-table::
   :header-rows: 1

   * - Target
     - VIO index
     - GPIO pin
   * - nRF9251 DK, ``cpuflpr``
     - 8
     - P2.05 (TXD1)
   * - nRF9251 DK, ``cpuppr``
     - 0
     - P1.06 (TXD0)
   * - nRF54L15 DK, ``cpuflpr``
     - 9
     - P2.09 (LED0)

Configuration
*************

To use a different pin:

* On the nRF9xx, update :kconfig:option:`CONFIG_APP_VIO_PIN` and (:file:`sysbuild/vpr_launcher/nrf9251_flpr.overlay` or :file:`_ppr.overlay`).
* On the nRF54L series, update :kconfig:option:`CONFIG_APP_VIO_PIN`, :kconfig:option:`CONFIG_APP_TX_GPIO_PORT` and :kconfig:option:`CONFIG_APP_TX_GPIO_PIN`.

Building and running
********************

.. |sample path| replace:: :file:`samples/vpr/vio_clocked_output`

Build for a VPR core.
Sysbuild automatically adds the VPR launcher image for the application core:

.. code-block:: console

   west build -b nrf9251dk/nrf9251/cpuflpr
   west flash

Testing
*******

.. tabs::

   .. group-tab:: nRF92 DK

      1. Connect the device to the computer to access:

         * UART 0 for testing with :term:`Peripheral Processor (PPR, pronounced “Pepper”)`
         * UART 1 for testing with :term:`Fast Lightweight Processor (FLPR, pronounced “Flipper”)`

	 |serial_port_number_list|
      #. |connect_terminal|
      #. Observe the "Hello World!" messages on the terminal.

   .. group-tab:: nRF54L DKs

      1. Connect a USB to TTL adapter, logic analyzer or oscilloscope to pin p2.09.
      #. Power on the device.
      #. Observe the "Hello World!" messages.

Sample output
=============

The sample shows the following output:

.. code-block:: console

   VIO clocked-output: emulated UART TX OK
   Hello world!
   Hello world!
   ...
