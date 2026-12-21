.. _ug_bootloader_nrf54l_memory_protection:

nRF54L Series bootloader RRAM protection
#########################################

.. contents::
   :local:
   :depth: 2

On the nRF54L Series, the immutable bootloader and, when present, MCUboot execute from RRAM.
The RRAM controller (RRAMC) can enforce access rules per region.
This keeps bootloader memory intact and, after the boot chain hands off to the application, prevents its use in code-reuse attacks.

This page describes how those protection mechanisms fit together in |NCS|, in the order they affect the running system: from chip reset through the bootloaders to the application.
For build commands, flashing, and signature provisioning on nRF54L devices, see also :ref:`ug_nrf54l_dfu_config` and :ref:`ug_bootloader_adding_sysbuild`.

.. _ug_bootloader_nrf54l_memory_protection_hw_background:

Hardware background
*******************

The nRF54L15 Product Specification documents how RRAMC maps boot configuration to locked regions and how the UICR BOOTCONF register supplies part of that configuration at reset.
See `nRF54L15 RRAMC regions protection`_ and `nRF54L15 UICR BOOTCONF register`_ for the authoritative hardware description.
Other nRF54L Series SoCs use the same overall mechanism with different maximum region sizes; the build-generated :file:`bootconf.hex` file accounts for the selected SoC.
The region size limits are roughly 31 kB per region on the nRF54L15, nRF54L10, and nRF54L05 SoCs, and larger on the nRF54LV10A and nRF54LM20 SoCs.
See the Kconfig help text for exact per-option limits.

There are two protection families on RRAM: the RRAMC boot-configuration/RWX-disable path (described in boot order) and the older FPROTECT locking (see :ref:`ug_bootloader_nrf54l_memory_protection_fprotect`).
You cannot combine them per stage.

.. _ug_bootloader_nrf54l_memory_protection_reset:

.. rst-class:: numbered-step

At reset (before bootloader software runs)
==========================================

When you use |NSIB| or MCUboot as the immutable first-stage bootloader, the build can produce a small Intel HEX file named :file:`bootconf.hex` (as described in :ref:`ug_bootloader_nrf54l_memory_protection_hw_background`).
This image programs the UICR BOOTCONF value so that RRAMC applies an immutable boot region as soon as the device leaves reset, before any of your bootloader code executes.
You typically flash :file:`bootconf.hex` together with the rest of the programmed images (for example using ``west flash``), so the protection configuration is deployed with the project.

Sysbuild exposes this behavior through the following Kconfig options:
* :kconfig:option:`SB_CONFIG_SECURE_BOOT_BOOTCONF_LOCK_WRITES` for |NSIB|
* :kconfig:option:`SB_CONFIG_MCUBOOT_BOOTCONF_LOCK_WRITES` for MCUboot

If you enable either option and the immutable bootloader partition is larger than the maximum BOOTCONF region size of the selected SoC, the build fails.

On the nRF54L05, nRF54L10, and nRF54L15 SoCs, both options are disabled by default because the default bootloader partitions are larger than the maximum region size of approximately 31 kB.
To enable BOOTCONF protection on these SoCs, first reduce the immutable bootloader partition to fit within the limit stated in the Kconfig help text, then enable the option for your immutable bootloader.

.. note::
   When BOOTCONF protection is active, it blocks all writes to the immutable bootloader region.
   To restore write access, you must perform full chip erase, which erases all RRAM and UICR contents.

If the immutable bootloader cannot fit within the BOOTCONF region size, use FPROTECT with combined regions instead, as described in :ref:`ug_bootloader_nrf54l_memory_protection_fprotect`.

.. _ug_bootloader_nrf54l_memory_protection_nsib:

.. rst-class:: numbered-step

During |NSIB| execution
=======================

If your boot chain includes |NSIB|, it executes inside the immutable region configured at reset and verifies the next image before chaining to MCUboot or to the application.

Write protection for the next stage (MCUboot) can be enabled from NSIB using the :kconfig:option:`CONFIG_SB_DISABLE_NEXT_W` Kconfig option.
When enabled, NSIB programs an RRAMC region so later software stages including MCUboot itself cannot write to the upgradable bootloader partition (within the size limits in the Kconfig help text).

This option is only available when :kconfig:option:`CONFIG_FPROTECT` is disabled for the NSIB image, because both features compete for overlapping protection resources.

.. _ug_bootloader_nrf54l_memory_protection_nsib_handoff:

.. rst-class:: numbered-step

At |NSIB| hand-off
==================

Before jumping to MCUboot or directly to the application, NSIB can remove its own memory from the attack surface of later stages.
Before MCUboot boots the next image, it can prevent later stages from reading, writing, or executing the MCUboot partition
To enable this behavior, use the :kconfig:option:`CONFIG_SB_DISABLE_SELF_RWX` Kconfig option.
This option configures RRAMC so the NSIB image region is no longer readable, writable, or executable after hand-off, which mitigates attacks that attempt to execute or read back first-stage code once the application is running.

You cannot combine the :kconfig:option:`CONFIG_SB_DISABLE_SELF_RWX` Kconfig option with :kconfig:option:`CONFIG_FPROTECT_ALLOW_COMBINED_REGIONS` on the NSIB image, because the combined FPROTECT path is intended for different sizing and locking trade-offs on RRAM.

.. _ug_bootloader_nrf54l_memory_protection_mcuboot:

.. rst-class:: numbered-step

During MCUboot execution
========================

If MCUboot is part of the chain, it manages slots, verifies signatures, and then starts the application or another loadable image.

On nRF54L Series devices, enable :kconfig:option:`CONFIG_NCS_MCUBOOT_DISABLE_SELF_RWX` to prevent later stages from reading, writing, or executing the MCUboot partition.
The RRAMC region used depends on the protection configuration:

* If :kconfig:option:`SB_CONFIG_MCUBOOT_BOOTCONF_LOCK_WRITES` is enabled, :file:`bootconf.hex` write-protects MCUboot at reset.
  Before hand-off, MCUboot also disables read and execute access to its partition.
  To do so, it uses RRAMC region 2 on the nRF54LS05 SoC and region 3 on other supported nRF54L Series SoCs.
  In this configuration, :kconfig:option:`CONFIG_FPROTECT` can remain enabled.
* If :kconfig:option:`SB_CONFIG_MCUBOOT_BOOTCONF_LOCK_WRITES` is disabled, MCUboot uses RRAMC region 4.
  In this configuration, :kconfig:option:`CONFIG_FPROTECT` must be disabled because the two features use the same protection resources.

When MCUboot configures an unused RRAMC region, the protected size is derived from the MCUboot partition by default.
For second-stage MCUboot, the initial area selected by :kconfig:option:`CONFIG_NCS_MCUBOOT_DISABLE_SELF_RWX_SKIP_SIZE` is excluded.

When Partition Manager is disabled, you can set :kconfig:option:`CONFIG_NCS_MCUBOOT_DISABLE_SELF_RWX_SIZE` to a nonzero value to select a different protected size.
The value must be aligned to 1024 bytes and must not exceed the maximum RRAMC region size for the selected SoC.
It must also cover all MCUboot code that later stages must not access.
A value of zero uses the partition-derived size.
If BOOTCONF or NSIB has already configured the RRAMC region size, MCUboot preserves that size and this option does not override it.

In firmware loader mode with BOOTCONF protection enabled, :kconfig:option:`CONFIG_NCS_MCUBOOT_FIRMWARE_LOADER_PROTECTION` write-protects the firmware loader partition.
It uses FPROTECT and RRAMC region 4, and applies the protection before MCUboot starts the firmware loader or application.
MCUboot does not apply this protection when it starts a validated installer image that has the protected installer-image Type-Length-Value (TLV) entry.
This allows the installer to replace the firmware loader.

If MCUboot is used without NSIB and fits within a single RRAMC region, the layout can instead rely on FPROTECT alone for overwrite protection, as described in :ref:`ug_nrf54l_dfu_config`.

.. _ug_bootloader_nrf54l_memory_protection_mpc:

MPC protection of the application slots
---------------------------------------

To also protect the application slots with the :term:`Memory Privilege Controller (MPC)`, enable the :kconfig:option:`SB_CONFIG_NCS_MCUBOOT_BL_MPC` sysbuild Kconfig option.
It enables :kconfig:option:`CONFIG_NCS_MCUBOOT_BL_MPC` in MCUboot.
Before hand-off, MCUboot builds a list of MPC00 override regions from the devicetree partitions and the FICR, UICR, and SICR.
It then locks all software-configurable overrides until the next reset.
The regions have the following permissions:

* The whole booted slot of each image is read-execute, or read-only in the RAM-load modes.
* The other slot of each image is read-write.
* The ``storage_partition`` partition is read-write.
* The FICR, UICR, and SICR are read-only and share one region.
  Only the ones that have a devicetree node (labels ``ficr``, ``uicr``, ``sicr``) are covered.
  If they are not contiguous, for example the FICR and the SICR without the UICR, none is covered.
  This is because covering them would need a second override.

Because the booted slot is read-only, the application cannot write the image trailer to confirm the image.
Boot requests are therefore mandatory.
The :kconfig:option:`SB_CONFIG_NCS_MCUBOOT_BL_MPC` option enables the :kconfig:option:`CONFIG_NRF_MCUBOOT_BOOT_REQUEST` Kconfig option in MCUboot and in every updateable image, with the backend that you select (see :ref:`ug_bootloader_nrf54l_memory_protection_boot_requests`).

When the application confirms the image, for example with ``boot_write_img_confirmed()``, it stores a boot request instead of writing the slot.
On the next boot, MCUboot writes the image trailer before it locks the MPC.
This also applies to the Direct-XIP mode with revert.

Contiguous regions with the same permissions are merged into one region.
MCUboot adds the gap between two read-write regions to them if no enabled partition of the internal flash overlaps the gap.
The two regions then become one region, and fewer MPC overrides are used.
A gap that overlaps any partition is never added.
This applies to every partition, for example the MCUboot partition or a partition that MCUboot does not protect.
The partition then keeps its own access.
Each region after merging must start and end at a multiple of 4 KB, which is the MPC granularity.
A partition other than a slot can therefore start or end inside a 4 KB page only if it is merged there with a region of the same permissions, for example the next read-write partition.
If a region after merging is not aligned, MCUboot does not boot the image.

The number of regions after merging must not exceed the number of general-purpose MPC00 overrides of the SoC.
The number of overrides is five on the nRF54L05, nRF54L10, and nRF54L15, and seven on the nRF54LM20A, nRF54LM20B, nRF54LV10A, and nRF54LC10A.
If the number of regions exceeds the number of overrides, MCUboot does not boot the image.
In the Direct-XIP and RAM-load modes, MCUboot checks the number for every combination of booted slots, not only for the slots that it boots.
A layout that fits only when booting from slot 0 therefore fails on the first boot, and not after an update selects slot 1.
If MCUboot cannot build or lock the region list for any other reason, it also does not boot the image.

Memory that is not covered keeps the MPC default access (Secure read, write, and execute).
This applies to the MCUboot partition, the scratch partition of the swap using scratch mode, and the retained RAM with the boot requests.
It also applies to gaps that are not between two read-write regions.
The same is true for partitions other than the slots, ``storage_partition``, and the partitions that you list (see :ref:`ug_bootloader_nrf54l_memory_protection_user_partitions`).

The build fails in the following cases:

* A slot is not aligned to 4 KB.
  Any slot can be the booted one, which has other permissions than its neighbors.
* A slot that MCUboot can boot from is not in the internal flash.
* The ``storage_partition`` partition overlaps a slot, the MCUboot partition, or the FICR, UICR, and SICR range.
* Boot requests are not enabled in MCUboot, for example because the ``nrf,bootloader-request`` node is missing.
* The boot request node or partitions do not meet the requirements of the selected backend (see :ref:`ug_bootloader_nrf54l_memory_protection_boot_requests`).
* MCUboot has more than two images, because boot requests store entries for two images.
* MCUboot has the :kconfig:option:`CONFIG_BOOT_GO_HOOKS` option enabled, because the hook can boot an image without MCUboot knowing the booted slot.

The build fails if MCUboot or an updateable image that uses the MCUboot bootutil library does not use boot requests with the selected backend, for example because its ``nrf,bootloader-request`` node does not match the backend.
Fix the devicetree before you use the image.
Otherwise, MCUboot does not find the boot requests of the application, or confirming an image writes to the locked slot and causes a fault.

MCUboot calls the ``bl_mpc_mcuboot_protect()`` function directly before hand-off, with the booted slot of each image.
The function is declared in the :ncs-file:`include/bootloader/bl_mpc_mcuboot.h </include/bootloader/bl_mpc_mcuboot.h>` header file.
The :kconfig:option:`SB_CONFIG_NCS_MCUBOOT_BL_MPC` option is available on the nRF54L05, nRF54L10, nRF54L15, nRF54LM20A, nRF54LM20B, nRF54LV10A, and nRF54LC10A SoCs.
It is not available in the following cases:

* MCUboot is in the firmware loader mode or in the single-slot RAM-load mode.
* MCUboot is a second-stage MCUboot (:kconfig:option:`SB_CONFIG_SECURE_BOOT_APPCORE`).
* The board target is non-secure (``/ns``), because TF-M configures the MPC itself.

.. note::
   After the first boot with this option, MCUboot locks MPC00 again on every reset before a debug probe can program the slots.
   The default ``west flash`` runner then fails with a memory access error at the start of the primary slot.
   To reprogram the device, run ``nrfutil device recover`` first, then flash it with the default runner.
   The recovery erases the whole device, including the UICR.

.. _ug_bootloader_nrf54l_memory_protection_boot_requests:

Boot request backends
~~~~~~~~~~~~~~~~~~~~~

Select where MCUboot and the application store boot requests with the following sysbuild Kconfig options:

* :kconfig:option:`SB_CONFIG_NCS_MCUBOOT_BL_MPC_BOOT_REQUEST_RETENTION` (default) - Boot requests are stored in retained RAM.
  The option enables :kconfig:option:`CONFIG_RETAINED_MEM`, :kconfig:option:`CONFIG_RETENTION`, :kconfig:option:`CONFIG_CRC`, and :kconfig:option:`CONFIG_NRF_MCUBOOT_BOOT_REQUEST_IMPL_RETENTION` in MCUboot and in every updateable image.
* :kconfig:option:`SB_CONFIG_NCS_MCUBOOT_BL_MPC_BOOT_REQUEST_FLASH` - Boot requests are stored in a partition of the internal flash.
  The option enables :kconfig:option:`CONFIG_FLASH`, :kconfig:option:`CONFIG_CRC`, and :kconfig:option:`CONFIG_NRF_MCUBOOT_BOOT_REQUEST_IMPL_FLASH` in MCUboot and in every updateable image.

MCUboot and the application must use the same area.

Retained RAM
^^^^^^^^^^^^

.. note::
   A pending boot request, for example a confirmation or a slot preference, is held in RAM.
   It survives a soft reset, but is lost on power loss, and on a pin, watchdog, or brownout reset.
   Reboot soon after you confirm an image or select a slot.
   Otherwise, a confirmed test image can be reverted.

The devicetrees of MCUboot and of the application must both have the same ``zephyr,retention`` node in a ``zephyr,retained-ram`` area.
Select the node with the ``nrf,bootloader-request`` property of ``/chosen``.
You must add this area to both devicetrees yourself.
The ``nrf,bootloader-request-backup`` property is not supported with this backend.
For example, on the nRF54L15 DK, use the last 16 bytes of the SRAM and shrink ``cpuapp_sram_app`` by the same size:

.. code-block:: devicetree

   / {
           chosen {
                   nrf,bootloader-request = &boot_request;
           };

           cpuapp_sram@2003fff0 {
                   compatible = "zephyr,memory-region", "mmio-sram";
                   reg = <0x2003fff0 0x10>;
                   zephyr,memory-region = "BootRequestMem";
                   status = "okay";

                   retainedmem {
                           compatible = "zephyr,retained-ram";
                           status = "okay";
                           #address-cells = <1>;
                           #size-cells = <1>;

                           boot_request: boot_request@0 {
                                   compatible = "zephyr,retention";
                                   status = "okay";
                                   reg = <0x0 0x10>;
                                   prefix = [0b 01];
                                   checksum = <4>;
                           };
                   };
           };
   };

   &cpuapp_sram_app {
           reg = <0x60 (DT_SIZE_K(256) - 0x70)>;
   };

For every supported SoC, see the :file:`*_cpuapp_boot_request.dtsi` files in the :ncs-file:`samples/dfu/smp_svr/dts </samples/dfu/smp_svr/dts>` directory.
For a RAM-load memory map, see the :ncs-file:`samples/dfu/smp_svr/dts/nrf54lm20_cpuapp_ram_load_boot_request.dtsi </samples/dfu/smp_svr/dts/nrf54lm20_cpuapp_ram_load_boot_request.dtsi>` file.

The following requirements apply to the area:

* The node must have both the ``prefix`` and the ``checksum`` properties.
  MCUboot uses them to detect an invalid area, for example the SRAM after power-on, and clears it before it reads any request.
* The area must be outside ``zephyr,sram`` of both images, so that the heap cannot overwrite it.
  With a RAM-load memory map, it must also be outside the executable RAM and the SRAM of MCUboot, for example in the free SRAM after ``boot_info0``.

Internal flash partition
^^^^^^^^^^^^^^^^^^^^^^^^

A pending boot request survives power loss and every reset.
The devicetrees of MCUboot and of the application must both have the same partition for the boot requests.
Select it with the ``nrf,bootloader-request`` property of ``/chosen``.
To keep the slot preference across resets, also add a backup partition of the same size and select it with the ``nrf,bootloader-request-backup`` property.
Keep the partitions small, for example 16 bytes, because the backend copies a whole partition to the stack.

The application writes boot requests after MCUboot has locked the MPC, so MCUboot makes the whole 4 KB page that holds the partitions read-write.
Place the page next to the ``storage_partition`` partition, so that it is merged with it and does not use another MPC override.
For example, on the nRF54L15 DK, shrink the ``storage_partition`` partition by 4 KB and use the freed page:

.. code-block:: devicetree

   &storage_partition {
           reg = <0x174000 DT_SIZE_K(32)>;
   };

   &cpuapp_rram {
           partitions {
                   boot_request: partition@17c000 {
                           compatible = "zephyr,mapped-partition";
                           reg = <0x17c000 16>;
                   };

                   boot_request_backup: partition@17c010 {
                           compatible = "zephyr,mapped-partition";
                           reg = <0x17c010 16>;
                   };
           };
   };

   / {
           chosen {
                   nrf,bootloader-request = &boot_request;
                   nrf,bootloader-request-backup = &boot_request_backup;
           };
   };

The build fails in the following cases:

* A boot request partition is not in the internal flash, or not in the partitions node of the slots.
* The 4 KB page of the boot request partitions holds another partition.
* A boot request partition is listed in a ``nordic,mpc-partitions`` node.
* The ``nrf,bootloader-request`` node of MCUboot is not a partition, for example a ``zephyr,retention`` node.

.. _ug_bootloader_nrf54l_memory_protection_user_partitions:

Protecting your own partitions
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

By default, only the slots, the ``storage_partition`` partition, and the FICR, UICR, and SICR are protected.
A partition that you add to the devicetree keeps full access (read, write, and execute), unless you list it for MCUboot.
A disabled partition is never covered, including a disabled slot or ``storage_partition`` partition.

To protect a partition, list it in a node with the ``nordic,mpc-partitions`` compatible, as in the following example:

.. code-block:: devicetree

   / {
           mpc-partitions {
                   compatible = "nordic,mpc-partitions";
                   rw-partitions = <&my_data>;
                   ro-partitions = <&my_config>;
           };
   };

The ``rw-partitions`` partitions are read-write and not executable.
The ``ro-partitions`` partitions are read-only and not executable.
Both properties are optional.
The ``storage_partition`` partition is always read-write, so you do not need to list it.
You can list it in ``rw-partitions``, but not in ``ro-partitions``.
MCUboot reads every enabled node with the ``nordic,mpc-partitions`` compatible, so you can split the lists into several nodes.

The build fails in the following cases:

* A listed partition is disabled.
* A listed partition is not in the internal flash, or not in the partitions node of the slots.
* A listed partition overlaps a slot, the MCUboot partition, or the FICR, UICR, and SICR range.
* A partition is listed more than once, in one node or in several nodes.

The listed partitions are merged with the other regions as described above.
In particular, memory that belongs to no partition between two read-write regions becomes read-write.
Memory between a read-only partition and another region is not changed.
A listed partition does not need to be aligned to 4 KB, if the partitions that share its first and last 4 KB page have the same permissions.
For example, two read-write partitions of 2 KB each can share one page.
If the number of regions after merging exceeds the number of MPC00 overrides of the SoC, ``bl_mpc_mcuboot_protect()`` returns ``-ENOSPC``.
If a region after merging is not aligned to 4 KB, it returns ``-EINVAL``.
In both cases, MCUboot does not boot the image.

MCUboot builds the regions from its own devicetree, which can differ from the devicetree of your application.
A partition that exists only in the application stays unprotected.
MCUboot therefore needs the same partitions and the same ``nordic,mpc-partitions`` nodes as the application.
To keep them equal, define them in one :file:`.dtsi` file and include it in the overlays of both images.
In an application that uses sysbuild, put the MCUboot overlay in the :file:`sysbuild/mcuboot/boards` directory of the application.
Alternatively, pass it with the ``mcuboot_EXTRA_DTC_OVERLAY_FILE`` variable.
If your MCUboot overlay replaces the default one, it must also select the MCUboot partition with the ``zephyr,code-partition`` property of ``/chosen``.

Single-slot mode
~~~~~~~~~~~~~~~~

The single-slot mode (:kconfig:option:`CONFIG_SINGLE_APPLICATION_SLOT`) is supported for one image.
The build fails with more than one image, or if ``slot0_partition`` does not exist or is not aligned to 4 KB.
In this mode, the booted slot is always ``slot0_partition``.
If the devicetree has ``slot1_partition``, it is not covered and keeps full access (read, write, and execute).
You can list it in ``rw-partitions``.
The whole ``slot0_partition`` partition is one read-execute region.
The other regions are the same as in the other modes.

Confirming the image, for example with ``boot_write_img_confirmed()``, writes a boot request instead of writing the slot, as in the other modes, so it does not cause a fault.
You can update slot 0 only through MCUboot, for example with serial recovery or USB DFU, before MCUboot locks the regions.

.. _ug_bootloader_nrf54l_memory_protection_application:
.. rst-class:: numbered-step

In the running application
==========================

After the boot chain completes, the application runs with the RRAMC configuration left by the last bootloader stage.

In a typical secure configuration that uses these features, the application cannot:

* Modify immutable bootloader memory
* Execute instructions from those addresses
* Read bootloader contents where self-RWX disabling is enabled

That is the intended mitigation for code-reuse and tampering attacks that target bootloader memory once application code is executing.

Operational changes to bootloader images still require a full image update flow through the supported DFU path (for example, upgrading MCUboot when a second stage is present), not a direct write to RRAM from the application.

.. _ug_bootloader_nrf54l_memory_protection_fprotect:

FPROTECT and combined regions (when they are still appropriate)
****************************************************************

The :ref:`fprotect_readme` library reflects an older nRF-family pattern based on BPROT-like hardware locking.
On the nRF54L15 SoC, it remains relevant when MCUboot alone must be protected as an immutable first stage and its image size exceeds one RRAMC region (above roughly 31 kB).
In that situation, enable the :kconfig:option:`CONFIG_FPROTECT_ALLOW_COMBINED_REGIONS` Kconfig option on the MCUboot image so that two RRAMC regions are merged for a larger locked span (up to the combined limit described in :ref:`ug_nrf54l_dfu_config`).

Choosing combined FPROTECT for large MCUboot images means you cannot also use the RRAMC "disable self RWX" options on NSIB or MCUboot, since those require FPROTECT to be disabled.
Choose one consistent strategy per stage: either the RRAMC boot-configuration and RWX-disable path (preferred when it fits your image sizes), or FPROTECT with optional combined regions when image size or dependencies require it.

Summary
*******

.. list-table::
   :header-rows: 1
   :widths: 22 28 50

   * - When it applies
     - |NCS| / Kconfig option
     - Role
   * - UICR programmed at flash time
     - :kconfig:option:`SB_CONFIG_SECURE_BOOT_BOOTCONF_LOCK_WRITES`, :kconfig:option:`SB_CONFIG_MCUBOOT_BOOTCONF_LOCK_WRITES`, and :file:`bootconf.hex`
     - Immutable boot region from reset; true write-once locking of the NSIB or MCUboot span in RRAMC.
   * - During NSIB, before chaining
     - :kconfig:option:`CONFIG_SB_DISABLE_NEXT_W`
     - Write-disables the next bootloader partition (typically MCUboot), within region size limits.
   * - End of NSIB
     - :kconfig:option:`CONFIG_SB_DISABLE_SELF_RWX`
     - Removes read, write, and execute access to NSIB program memory for later stages.
   * - End of MCUboot
     - :kconfig:option:`CONFIG_NCS_MCUBOOT_DISABLE_SELF_RWX`
     - Removes read, write, and execute access to MCUboot program memory for later stages.
   * - End of MCUboot
     - :kconfig:option:`SB_CONFIG_NCS_MCUBOOT_BL_MPC`
     - Locks MPC00 regions so that the booted slot is not writable and the other slot and storage are not executable.
   * - Firmware loader hand-off
     - :kconfig:option:`SB_CONFIG_MCUBOOT_BOOTCONF_LOCK_WRITES`
     - Write-protects the firmware loader partition except when booting an authenticated installer.
   * - Large standalone MCUboot on nRF54L15
     - :kconfig:option:`CONFIG_FPROTECT_ALLOW_COMBINED_REGIONS`
     - Extends hardware locking across two RRAMC regions when RWX-disable cannot cover the image alone.
