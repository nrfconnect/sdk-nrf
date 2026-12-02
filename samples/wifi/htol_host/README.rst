.. _wifi_htol_host_sample:

Wi-Fi: HTOL host-only
#####################

Overview
********

This sample is the **host-only** variant of :ref:`wifi_htol_sample`. It runs the
same HTOL flow (WICR setup, RPU bring-up, LMAC/UMAC VPR start, command/status
mailboxes, periodic logging) but **does not** merge LMAC/UMAC ROM patches at
build time (``CONFIG_WIFI_NRF71_PATCH`` is disabled).

Use it when patches are programmed **once** (factory/lab), then you iterate on
the application image only.

Compare with ``samples/wifi/htol``:

.. list-table::
   :header-rows: 1

   * - Sample
     - Build output
     - Patches
   * - **htol**
     - ``zephyr.wifi.hex`` (app + LMAC + UMAC)
     - Merged at build
   * - **htol_host** (this sample)
     - ``zephyr.hex`` (application only)
     - Pre-programmed in flash

Prerequisites
*************

* nRF7120 DK
* **LMAC/UMAC** images already in flash at the addresses in
  ``nrfxlib`` ``manifest.json`` / devicetree patch nodes (same revision as your
  lab firmware)
* Optional: UICR programmed once (``west flash --domain uicr`` from either sample)

One-time patch programming
**************************

Use Intel HEX from nrfxlib (same revision as ``west.yml``):

``<nrfxlib>/nrf71_wifi/hex/0.1.0/secure/lmac.hex`` and ``umac.hex``

(or build **htol** with ``CONFIG_WIFI_NRF71_PATCH=y`` to regenerate them).

Example with **nrfutil** 8.x (serial from ``nrfutil device list``):

.. code-block:: console

   SNR=1052882107
   PATCH_HEX=/path/to/lmac.hex
   UMAC_HEX=/path/to/umac.hex

   nrfutil device program --family nrf71 --core application \
     --serial-number "$SNR" --firmware "$PATCH_HEX" \
     --options chip_erase_mode=ERASE_RANGES_TOUCHED_BY_FIRMWARE,verify=VERIFY_READ

   nrfutil device program --family nrf71 --core application \
     --serial-number "$SNR" --firmware "$UMAC_HEX" \
     --options chip_erase_mode=ERASE_NONE,verify=VERIFY_READ

Patch load addresses must match :file:`src/htol_wicr_data.h` (``LMACROMPATCHADDR`` /
``UMACROMPATCHADDR``) and the **htol** nrfutil hex set you program once.

Build and flash host image
**************************

.. code-block:: console

   cd <ncs>/nrf/samples/wifi/htol_host
   west build -p -b nrf7120dk/nrf7120/cpuapp --sysbuild
   west flash --domain htol_host

Flash **``build/htol_host/zephyr/zephyr.hex``**, not ``zephyr.wifi.hex`` (no
``lmac.hex`` / ``umac.hex`` are produced in this build).

.. code-block:: console

   nrfutil device program --family nrf71 --core application \
     --serial-number "$SNR" \
     --firmware build/htol_host/zephyr/zephyr.hex \
     --options chip_erase_mode=ERASE_NONE,verify=VERIFY_READ

Configuration, mailbox maps, and status fields are the same as **htol**; see
:ref:`wifi_htol_sample` and :file:`src/htol_test_mem.h`.

Application flow
****************

1. :c:func:`htol_wicr_program` — full default WICR image in
   :file:`htol_wicr_data.h` (firmware, IPC mailboxes, VTF).
2. :c:func:`htol_wicr_log` (WICR address/data dump)
3. :c:func:`htol_wifi_subsys_bringup` (antenna switch, RPU, LMAC/UMAC VPR)
4. :c:func:`htol_test_cmd_start`
5. :c:func:`htol_test_status_log` on an interval

Troubleshooting
***************

* **No HTOL activity:** patches missing or wrong revision; re-run one-time LMAC/UMAC
  program; confirm host writes at ``HTOL_*_MEM_BASE`` (debugger or log).
* **Erased patches after host flash:** use ``chip_erase_mode=ERASE_NONE`` when
  programming ``zephyr.hex`` only.