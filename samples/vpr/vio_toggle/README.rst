.. _vpr_vio_toggle_sample:

VPR VIO toggle
##############

.. contents::
   :local:
   :depth: 2

This sample runs on a VPR coprocessor and drives a single GPIO pin directly through the VPR VIO (VPR I/O) interface (not through GPIO).
Each VIO write is a single-cycle CSR write, so the pin can be toggled with cycle-accurate, deterministic timing.
The sample generates a continuous block wave whose HIGH and LOW widths are exact core-cycle counts.

Requirements
************

The sample supports the following development kits:

.. table-from-sample-yaml::

Overview
********

VIO (VPR I/O) is a basic GPIO controller for the :term:`VPR Core`, with support for up to 16 GPIO pins.
The pins can be accessed in a single clock cycle, which makes it possible to implement cycle-accurate I/O operations.
The pins are routed to the VPR core by configuring them in a devicetree overlay for the application running on the application core.
When building for a VPR target, sysbuild automatically builds a ``vpr_launcher`` application for the application core.

Configuration
*************

|config|

The mapping of the GPIO pins to VIO pins depends on the device and cannot be changed.
You can find which VIO pin of which VPR core corresponds to which GPIO pin in the GPIO port mapping of the device.
To configure a specific GPIO pin, you need to assign it to the VPR core in the :file:`sysbuild/vpr_launcher/boards/<board>.overlay` file.
To allow for fast pin toggling, you can set the drive strength to ``high`` or ``extra high``, depending on the port.
You need to set the corresponding VIO pin in :kconfig:option:`CONFIG_APP_VIO_PIN`.


Building and running
********************

.. |sample path| replace:: :file:`samples/vpr/vio_toggle`

This sample is built for the VPR core and uses sysbuild:

.. code-block:: console

   west build -b nrf9251dk/nrf9251/cpuflpr
   west flash

Testing
*******

After programming, observe the selected pin on a logic analyzer or oscilloscope.
The pin emits a continuous block wave, driven entirely by the VPR through VIO.
The VPR console prints the board target and VIO index at startup.
