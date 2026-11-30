.. _wifi_htol_sample:

Wi-Fi: HTOL (High-Temperature Operating Life)
##############################################

Overview
********

This sample runs an **HTOL (High-Temperature Operating Life)** style Wi-Fi RF test on
nRF71 Series SoCs. The application brings up the Wi-Fi subsystem (WICR, antenna switch,
RPU power, LMAC/UMAC VPRs, ROM patches) **without** the Zephyr nRF71 Wi-Fi driver, WPA
supplicant, or networking stack.

After bring-up it writes a **64-byte command block** in host–firmware shared memory,
kicks the test, then periodically reads **``htol_status_mem``** and logs the firmware
statistics defined below.

Use this sample when you need a minimal host image that:

* Loads merged LMAC/UMAC ROM patches (``CONFIG_WIFI_NRF71_PATCH``)
* Starts the Wi-Fi processors from the application
* Drives an HTOL-style TX/RX test through a fixed mailbox protocol

Quick start
***********

From your NCS workspace (toolchain and ``.venv`` active):

.. code-block:: console

   cd <ncs>/nrf/samples/wifi/htol
   west build -p -b nrf7120dk/nrf7120/cpuapp --sysbuild
   west flash --domain htol

Open a serial terminal on the DK console UART (115200 8N1 is typical for Zephyr on this
board). After a short bring-up delay the firmware test is kicked; every five seconds you
should see a line like:

.. code-block:: none

   [00:00:05.123,456] <inf> htol: htol_status: test=1 (in progress) tx_pkts=... crc_ok=... crc_fail=...

Default test parameters come from :file:`prj.conf` (channel 1, 2.4 GHz, 10 s TX / 10 s RX,
20 dBm). See `Customizing the test`_ to change them.

Supported platforms
*******************

The sample is validated for **build-only** CI on:

* ``nrf7120dk/nrf7120/cpuapp`` (secure application core)
* ``nrf7120dk/nrf7120/cpuapp/ns`` (non-secure + TF-M)
* ``nrf7120dk/nrf7120e/cpuapp`` and ``/cpuapp/ns`` (nRF7120E)

SoC fragments under :file:`socs/` enable ``CONFIG_WIFI_NRF71_PATCH=y``. Board-specific
:file:`boards/*.conf` and :file:`socs/*.{conf,overlay}` are applied automatically when you
pass the matching ``west build -b`` target.

Sample layout
*************

.. list-table::
   :header-rows: 1
   :widths: 22 58

   * - Path
     - Role
   * - :file:`src/main.c`
     - Bring-up, optional start delay, kick, periodic status logging
   * - :file:`src/wifi_subsys_bringup.c`
     - WICR, antenna switch, RPU clocks/RAM, LMAC/UMAC VPR start
   * - :file:`src/htol_test_cmd.c`
     - Writes the 64-byte command block and kick
   * - :file:`src/htol_test_status.c`
     - Snapshots and logs ``htol_status_mem``
   * - :file:`src/htol_test_mem.h`
     - Shared-memory bases and ``struct htol_status_mem`` (update if firmware map changes)
   * - :file:`Kconfig`
     - All ``CONFIG_HTOL_*`` test and poll options
   * - :file:`prj.conf`
     - Sample defaults (overrides Kconfig defaults for channel and test timing)
   * - :file:`socs/*.conf`
     - Enables Wi-Fi ROM patch merge for nRF7120 / nRF7120E SoCs

Firmware interaction
********************

Shared-memory bases (must match HTOL/LMAC firmware; edit :file:`src/htol_test_mem.h` when the
map changes):

.. list-table::
   :header-rows: 1

   * - Symbol
     - Address
     - Direction
   * - ``HTOL_CMD_MEM_BASE`` (``htol_cmd_mem``)
     - ``0x2800c688``
     - Host writes command, then kick
   * - ``HTOL_STATUS_MEM_BASE`` (``htol_status_mem``)
     - ``0x2800c668``
     - Host reads status (firmware updates)

The host clears the command block, writes each field with a barrier, and writes **kick
last** so the firmware does not observe a partial command.

Command block layout (64 bytes at ``HTOL_CMD_MEM_BASE``, host write):

.. list-table::
   :header-rows: 1

   * - Offset
     - Address
     - Field
     - Size
     - Access
   * - ``0x00``
     - ``<CMD_BASE>`` + ``0x00``
     - Channel
     - 4 bytes
     - W
   * - ``0x04``
     - ``<CMD_BASE>`` + ``0x04``
     - Operating band (0 = 2.4 GHz, 1 = 5 GHz, 2 = 6 GHz)
     - 4 bytes
     - W
   * - ``0x08``
     - ``<CMD_BASE>`` + ``0x08``
     - TX period (ms before switching to RX)
     - 8 bytes
     - W
   * - ``0x10``
     - ``<CMD_BASE>`` + ``0x10``
     - RX time (ms before switching to TX)
     - 8 bytes
     - W
   * - ``0x18``
     - ``<CMD_BASE>`` + ``0x18``
     - TX gain (dBm)
     - 4 bytes
     - W
   * - ``0x1C``
     - ``<CMD_BASE>`` + ``0x1C``
     - Reserved
     - 32 bytes
     - –
   * - ``0x3C``
     - ``<CMD_BASE>`` + ``0x3C``
     - Kick (write last to start test)
     - 4 bytes
     - W

``<CMD_BASE>`` is ``HTOL_CMD_MEM_BASE`` (``0x2800c688``).

Status block layout (32 bytes at ``HTOL_STATUS_MEM_BASE``, firmware write, host read):

.. list-table::
   :header-rows: 1

   * - Offset
     - Address
     - Field
     - Size
     - Access
     - Description
   * - ``0x00``
     - ``<STATUS_BASE>`` + ``0x00``
     - Test status
     - 4 bytes
     - R
     - ``0`` = not started, ``1`` = in progress
   * - ``0x04``
     - ``<STATUS_BASE>`` + ``0x04``
     - TX packet count
     - 4 bytes
     - R
     - Increments continuously while the system is transmitting
   * - ``0x08``
     - ``<STATUS_BASE>`` + ``0x08``
     - CRC success count
     - 4 bytes
     - R
     - Packets received with a valid CRC
   * - ``0x0C``
     - ``<STATUS_BASE>`` + ``0x0C``
     - CRC fail count
     - 4 bytes
     - R
     - Packets received with a CRC error
   * - ``0x10``
     - ``<STATUS_BASE>`` + ``0x10``
     - Reserved
     - 16 bytes
     - –
     - Reserved for future use

``<STATUS_BASE>`` is ``HTOL_STATUS_MEM_BASE`` (``0x2800c668``).

ROM patches are merged at build time when ``CONFIG_WIFI_NRF71_PATCH=y`` (see
:file:`socs/*.conf`). Flash the **merged** Wi-Fi image (``zephyr.wifi.hex``), not plain
``zephyr.hex`` alone.

Requirements
************

* nRF7120 DK (nRF7120 or nRF7120E, secure or non-secure application core)
* HTOL-capable LMAC/UMAC firmware whose command/status mailboxes match :file:`htol_test_mem.h`
* USB serial to the application core console (for logs)
* J-Link (on-DK or external) for programming

.. note::
   If your patch set uses different mailbox addresses, update :file:`src/htol_test_mem.h` and
   rebuild. Wrong bases usually show ``test=0`` forever or garbage counters.

Building and running
********************

Standard build (pristine recommended after Kconfig or SoC changes):

.. code-block:: console

   cd <ncs>/nrf/samples/wifi/htol
   west build -p -b nrf7120dk/nrf7120/cpuapp --sysbuild

Other board targets (same sample directory):

.. code-block:: console

   west build -p -b nrf7120dk/nrf7120/cpuapp/ns --sysbuild
   west build -p -b nrf7120dk/nrf7120e/cpuapp --sysbuild

Flash **only** the application image that includes patches (sysbuild domain ``htol``):

.. code-block:: console

   west flash --domain htol

On first bring-up or if UICR must be programmed, sysbuild may also build a ``uicr`` image;
follow your board documentation if a full sysbuild flash is required.

Build artifacts (default build directory ``build/``):

.. list-table::
   :header-rows: 1

   * - File
     - Use
   * - ``build/htol/zephyr/zephyr.wifi.hex``
     - **Flash this**: application + merged LMAC/UMAC patches
   * - ``build/htol/zephyr/zephyr.hex``
     - Application without patch merge (insufficient for this sample)
   * - ``build/uicr/zephyr/zephyr.hex``
     - UICR (sysbuild), when applicable

Tips:

* Prefer ``west flash --domain htol`` over a routine ``west flash --recover``; recover performs
  a full erase and is slower. Use recover only when you need it for a bricked or unknown state.
* Rebuild with ``-p`` (or ``west build -p``) after changing :file:`prj.conf`, :file:`Kconfig`
  defaults, or memory map headers.
* Custom build directory: ``west build -d mybuild -b ...``; flash with
  ``west flash -d mybuild --domain htol``.

CI / Twister (build-only):

.. code-block:: console

   west twister -T nrf/samples/wifi/htol -p nrf7120dk/nrf7120/cpuapp

Configuration reference
***********************

All HTOL options live in the **nRF71 HTOL test sample** menu (:file:`Kconfig`). Values are
encoded into the command mailbox by :c:func:`htol_test_cmd_start`.

Kconfig defaults (when not overridden in :file:`prj.conf`):

.. list-table::
   :header-rows: 1
   :widths: 28 12 40

   * - Option
     - Kconfig default
     - Description
   * - ``CONFIG_HTOL_TEST_CHANNEL``
     - 6
     - Primary channel (command offset ``0x00``)
   * - ``CONFIG_HTOL_TEST_OPERATING_BAND``
     - 0
     - ``0`` = 2.4 GHz, ``1`` = 5 GHz, ``2`` = 6 GHz (offset ``0x04``)
   * - ``CONFIG_HTOL_TEST_TX_PERIOD_MS``
     - 10000
     - TX phase length in ms (offset ``0x08``, 64-bit)
   * - ``CONFIG_HTOL_TEST_RX_TIME_MS``
     - 10000
     - RX phase length in ms (offset ``0x10``, 64-bit)
   * - ``CONFIG_HTOL_TEST_TX_GAIN_DBM``
     - 20
     - Transmit gain in dBm (offset ``0x18``)
   * - ``CONFIG_HTOL_TEST_KICK_VALUE``
     - 1
     - Kick field at offset ``0x3C`` (written last)
   * - ``CONFIG_HTOL_TEST_START_DELAY_MS``
     - 500
     - Delay after LMAC/UMAC start before writing the command block
   * - ``CONFIG_HTOL_STATUS_POLL_INTERVAL_S``
     - 5
     - Seconds between status reads and log lines

Effective values in this repository's :file:`prj.conf` (what you get from a normal
``west build`` in this folder):

.. list-table::
   :header-rows: 1
   :widths: 28 12 40

   * - Option
     - Value in :file:`prj.conf`
     - Meaning
   * - ``CONFIG_HTOL_TEST_CHANNEL``
     - 1
     - 2.4 GHz channel 1
   * - ``CONFIG_HTOL_TEST_OPERATING_BAND``
     - 0
     - 2.4 GHz band
   * - ``CONFIG_HTOL_TEST_TX_PERIOD_MS``
     - 10000
     - 10 s TX phase
   * - ``CONFIG_HTOL_TEST_RX_TIME_MS``
     - 10000
     - 10 s RX phase
   * - ``CONFIG_HTOL_TEST_TX_GAIN_DBM``
     - 20
     - 20 dBm TX gain

Kick (``1``), start delay (``500`` ms), and status poll interval (``5`` s) are not overridden
in :file:`prj.conf`; Kconfig defaults apply.

Customizing the test
********************

You can change test parameters in three common ways (rebuild and reflash afterward).

**1. Edit :file:`prj.conf`** (recommended for fixed lab profiles)

Add or change lines under the HTOL comment block, for example:

.. code-block:: none

   CONFIG_HTOL_TEST_CHANNEL=6
   CONFIG_HTOL_TEST_OPERATING_BAND=0
   CONFIG_HTOL_TEST_TX_PERIOD_MS=600000
   CONFIG_HTOL_TEST_RX_TIME_MS=600000
   CONFIG_HTOL_TEST_TX_GAIN_DBM=18
   CONFIG_HTOL_STATUS_POLL_INTERVAL_S=1
   CONFIG_HTOL_TEST_START_DELAY_MS=2000

**2. ``menuconfig``** (interactive)

.. code-block:: console

   west build -b nrf7120dk/nrf7120/cpuapp --sysbuild
   west build -t menuconfig

Open **nRF71 HTOL test sample**, adjust options, save, and rebuild.

**3. One-shot CMake defines** (no file edit)

.. code-block:: console

   west build -p -b nrf7120dk/nrf7120/cpuapp --sysbuild \
     -- -DCONFIG_HTOL_TEST_CHANNEL=11 -DCONFIG_HTOL_TEST_TX_GAIN_DBM=15

Parameter notes
===============

**Channel and band**

* Set ``CONFIG_HTOL_TEST_OPERATING_BAND`` to match the band you intend to test.
* ``CONFIG_HTOL_TEST_CHANNEL`` must be a valid channel number for that band in your
  regulatory setup. The sample does not perform regulatory checks.

**TX and RX periods**

* Values are **milliseconds** (64-bit in the mailbox).
* The firmware alternates TX and RX according to these periods. Use large values for
  burn-in style tests, for example ``600000`` (10 minutes) for each phase.
* Very large values keep the radio predominantly in one mode for the duration of your test.

**TX gain**

* ``CONFIG_HTOL_TEST_TX_GAIN_DBM`` is written as a signed 32-bit quantity in the command
  block. Use values supported by your firmware and lab limits.

**Start delay**

* If status stays ``test=0 (not started)`` after kick, increase
  ``CONFIG_HTOL_TEST_START_DELAY_MS`` so LMAC/UMAC are ready before the mailbox write.

**Status poll interval**

* Lower ``CONFIG_HTOL_STATUS_POLL_INTERVAL_S`` for quicker feedback during bring-up (for
  example ``1``). Higher values reduce log traffic on long HTOL runs.

**Kick value**

* Default ``CONFIG_HTOL_TEST_KICK_VALUE=1``. Change only if your firmware documentation
  specifies a different kick pattern.

Logging
=======

The sample uses module ``htol``. To see bring-up debug messages from
:c:func:`htol_wifi_subsys_bringup` and command programming:

.. code-block:: none

   CONFIG_LOG_DEFAULT_LEVEL=4

in :file:`prj.conf` (debug). Errors use ``LOG_ERR`` regardless.

Testing and verifying behavior
******************************

Application sequence
====================

1. :c:func:`htol_wifi_subsys_bringup`: WICR (or TF-M on NS builds), antenna switch, RPU
   power, LMAC/UMAC VPR start
2. Sleep :kconfig:option:`CONFIG_HTOL_TEST_START_DELAY_MS`
3. :c:func:`htol_test_cmd_start`: program ``HTOL_CMD_MEM_BASE``, kick last
4. Loop: sleep :kconfig:option:`CONFIG_HTOL_STATUS_POLL_INTERVAL_S`, then
   :c:func:`htol_test_status_log`

What to look for on the serial log
==================================

.. list-table::
   :header-rows: 1
   :widths: 18 52

   * - Observation
     - Typical meaning
   * - ``Bring-up failed``
     - WICR or processor start failed; fix TF-M/WICR or board target before HTOL
   * - ``HTOL test start failed``
     - Host-side command setup failed (unusual if build succeeded)
   * - ``test=1 (in progress)``
     - Firmware accepted the test
   * - ``test=0 (not started)``
     - Kick not seen, wrong mailbox map, or firmware not running HTOL
   * - ``tx_pkts`` increasing over time
     - TX path active during TX phases
   * - ``crc_ok`` / ``crc_fail``
     - RX statistics from firmware; depends on RF setup (loopback, second DUT, or conducted path)

Suggested checklists
====================

Short functional test (defaults in :file:`prj.conf`):

#. Build and flash ``zephyr.wifi.hex`` via ``west flash --domain htol``.
#. Connect serial; confirm no bring-up error.
#. Within roughly start delay + one poll interval, see ``test=1 (in progress)``.
#. Over several poll intervals, confirm ``tx_pkts`` changes during TX-heavy timing.

Long HTOL profile:

#. Set ``CONFIG_HTOL_TEST_TX_PERIOD_MS`` and ``CONFIG_HTOL_TEST_RX_TIME_MS`` to your desired
   dwell (for example both ``600000``).
#. Set channel, band, and gain for your chamber setup.
#. Increase ``CONFIG_HTOL_STATUS_POLL_INTERVAL_S`` if you only need periodic snapshots.
#. Run for your required duration; archive serial logs or automate capture externally.

Manual inspection (optional)

* Dump shared memory with a debugger at ``0x2800c668`` (status) and ``0x2800c688`` (command) to confirm the host wrote the expected little-endian fields.

Troubleshooting
***************

.. list-table::
   :header-rows: 1
   :widths: 22 58

   * - Symptom
     - Things to check
   * - Flash / SWD errors
     - Power and USB; try ``west flash --domain htol`` without ``--recover``; reset DK
   * - Runs but no Wi-Fi activity
     - Use ``zephyr.wifi.hex`` with ``CONFIG_WIFI_NRF71_PATCH=y`` (:file:`socs/*.conf`), not plain ``zephyr.hex``
   * - ``test=0`` forever
     - Mailbox bases in :file:`htol_test_mem.h`; increase start delay; firmware version
   * - Counters zero or frozen
     - Channel, band, gain; ``CONFIG_SOC_SERIES_NRF71_ANTSW_DEFAULT_WIFI`` in :file:`prj.conf`; RF environment
   * - NS build WICR issues
     - WICR may be owned by TF-M; use ``cpuapp/ns`` only with matching secure firmware

What this sample does not include
*********************************

* ``CONFIG_WIFI_NRF71``: no Zephyr Wi-Fi driver
* ``CONFIG_NETWORKING`` / WPA supplicant
* ``CONFIG_SOC_NRF71_WIFI_BOOT``: LMAC/UMAC start is owned by the application, not early SoC init
* Automatic pass/fail reporting: you judge results from status counters and your test plan