.. _nrf92-modem-trace-uart-hs:

nRF92 high-speed modem trace UART snippet (nrf92-modem-trace-uart-hs)
#####################################################################

.. contents::
   :local:
   :depth: 2

Overview
********

This snippet enables modem tracing with the UART trace backend and sends the modem traces over the **UART120** peripheral at 16 Mbd.
Use it instead of the ``nrf92-modem-trace-uart`` snippet when the modem produces trace data faster than a 1 Mbd UART can transfer it, which can cause the modem to drop traces.

The library default is to use the lowest preempt priority for the trace thread, which can result in dropped traces.
This snippet sets the modem trace thread to preempt priority **0**, the same as the default main thread priority.
Note that this can result in changed behavior of your application.

Requirements
************

UART120 is not connected to the board controller of the development kit, so you cannot capture the traces over the USB virtual COM port.
Instead, you need a logic analyzer or a USB-UART adapter that supports 16 Mbd, connected to the TX pin **P5.02**.

On the nRF9251 DK, **P5.02** is connected to the external flash by default.
To use **P5.02**, disable the external memory in the Board Configurator app of nRF Connect for Desktop.

The trace tool in nRF Connect for Desktop, the Cellular Monitor app, expect traces at 1 Mbd, so it cannot be used.
Use nRF Util to capture or decode the traces instead.

Supported boards
****************

* ``nrf9251dk/nrf9251/cpuapp``

Usage
*****

Apply the snippet to the application image when building, for example:

.. west-command::

   west build -b nrf9251dk/nrf9251/cpuapp -- -D<image_name>_SNIPPET="nrf92-modem-trace-uart-hs"

To capture the traces with a USB-UART adapter, set the baud rate of the serial port in nRF Util, for example:

.. code-block:: console

   nrfutil trace lte --input-serialport "port=/dev/ttyUSB0,baud_rate=16000000" --output-pcapng trace.pcapng

To decode traces that were captured with another tool, export the UART bytes to a binary file and use it as input:

.. code-block:: console

   nrfutil trace lte --input-file trace.bin --output-pcapng trace.pcapng
