.. _ug_bt_mesh_rpl_zms:

Persistent storage of the RPL in a dedicated ZMS partition
##########################################################

.. contents::
   :local:
   :depth: 2

.. note::
   This feature is :ref:`experimental <software_maturity>`.

The replay protection list (RPL) tracks the latest sequence number received from each source address, so that the node can reject replayed messages.
For the RPL to remain effective after a reboot, it must be stored in non-volatile memory.
See :ref:`ug_bt_mesh_configuring` for an overview of the other RPL persistence options (the Settings subsystem and :ref:`emds_readme`).

When you enable the :kconfig:option:`CONFIG_BT_MESH_NRF_RPL_STORAGE_MODE_ZMS` Kconfig option, the RPL is stored directly in a dedicated :ref:`Zephyr Memory Storage (ZMS) <zephyr:zms_api>` partition.
This storage mode does not use the Settings subsystem for the RPL.
The rest of the Bluetooth Mesh data (such as keys, addresses, and model data) is still stored as described in :ref:`ug_bt_mesh_configuring`.

The feature is implemented in the :ncs-file:`/subsys/bluetooth/mesh/rpl.c` file and the Kconfig options are defined in :ncs-file:`/subsys/bluetooth/mesh/Kconfig.rpl`.

Compatibility with other RPL storage modes
******************************************

.. important::
   Plan carefully the firmware updates and rollbacks that change the RPL storage mode.
   If restored sequence numbers are missing or stale, the node might accept messages that it would have rejected before the switch.

The dedicated ZMS mode does not read or migrate RPL entries stored through Settings or EMDS.
Likewise, those modes do not read entries from the dedicated ZMS partitions.
After a switch, the node restores only the entries present in the selected backend.
If that backend has not stored an RPL before, the list starts empty.
If you switch back to a previously used backend, it might restore stale entries left there before the switch.

.. _ug_bt_mesh_rpl_zms_requirements:

Requirements
************

The ZMS RPL storage has the following requirements:

* The :kconfig:option:`CONFIG_BT_MESH_NRF_RPL_STORAGE_MODE_ZMS` Kconfig option is set.
  It depends on :kconfig:option:`CONFIG_ZMS`, :kconfig:option:`CONFIG_FLASH_PAGE_LAYOUT`, and :kconfig:option:`CONFIG_FLASH_MAP`.
  It selects the RPL implementation of the |NCS| instead of the one from Zephyr.
* Two dedicated devicetree partitions, ``rpl_partition`` and ``rpl_backup_partition``, as described in :ref:`ug_bt_mesh_rpl_zms_partitions`.
* The application must call the :c:func:`bt_mesh_rpl_init` function, as described in :ref:`ug_bt_mesh_rpl_zms_init`.

Behavior on power loss and IV Index update
******************************************

Ordinary RPL updates are scheduled for storage using the :kconfig:option:`CONFIG_BT_MESH_RPL_STORE_TIMEOUT` Kconfig option.
Set this option to ``-1`` to disable automatic scheduling for ordinary updates.
Updates that have not been written when power is lost are not restored on the next boot.

An IV Index update schedules a rewrite of the whole RPL without waiting for the store timeout, even when the timeout is set to ``-1``.
Before rewriting ``rpl_partition``, the stack attempts to save a backup in ``rpl_backup_partition``.
A successfully saved backup protects the RPL if power is lost during the rewrite.
When the device boots, the :c:func:`bt_mesh_rpl_init` function restores the RPL from the backup if a valid one is found.
Otherwise, it restores the RPL from ``rpl_partition``.
After restoring a backup into RAM, the function attempts to rewrite ``rpl_partition``.
Rewrite failures are logged and can occur even if initialization returns success.

.. _ug_bt_mesh_rpl_zms_partitions:

Setting up the RPL partitions in devicetree
*******************************************

The ZMS RPL storage uses the partitions that have the following devicetree node labels:

``rpl_partition``
   The partition that is mounted as a ZMS file system and holds the RPL entries.
   It must meet the following requirements:

   * It must be at least two ZMS sectors.
   * Its size must be a multiple of the sector size.
     The sector size is the size of the flash page (erase block) that the flash driver reports for the start of the partition.

``rpl_backup_partition``
   The partition that holds the backup of the RPL while the ZMS partition is rewritten after an IV Index update.
   It must meet the following requirements:

   * It must hold the backup header and the backup data, as described in :ref:`ug_bt_mesh_rpl_zms_backup_size`.
   * The write block size of its flash device must be a divisor of 64 bytes.
   * On flash that requires an explicit erase, such as the internal flash of the nRF53 Series devices, its start offset and size must be aligned to the flash page size.

The partitions are defined by the node labels, not by the ``label`` property.
They can be located on different flash devices.
Each of them must be dedicated to the RPL, and they must not overlap each other or any other partition, such as the Settings storage partition (``storage_partition``), the application image slots, or the bootloader partitions.
The partition layout must be consistent with the rest of the memory layout of your project.
For information about how partitions are handled in the |NCS|, see :ref:`migration_partitions`.

The partition layout usually cannot change in a firmware update, because the new layout must be consistent with the one that the bootloader and the already installed firmware use.
Size the partitions for the largest :kconfig:option:`CONFIG_BT_MESH_CRPL` value that any future firmware version may use.

.. _ug_bt_mesh_rpl_zms_backup_size:

Backup partition size
=====================

The backup partition must hold the following:

* A 6-byte header, rounded up to the write block size of the flash.
* 8 bytes for each RPL entry (:kconfig:option:`CONFIG_BT_MESH_CRPL`), with the total rounded up to the write block size.

For example, with a write block size of 16 bytes and :kconfig:option:`CONFIG_BT_MESH_CRPL` set to ``255``, the size is 16 + 2048 = 2064 bytes.
With a write block size of 4 bytes and :kconfig:option:`CONFIG_BT_MESH_CRPL` set to ``32``, the size is 8 + 256 = 264 bytes.

On flash that requires an explicit erase, round the partition size up to a whole number of flash pages.

.. note::
   The initialization of the RPL fails if the backup partition is too small, if it is not aligned on flash that requires an explicit erase, or if the write block size is not supported.
   In these cases, :c:func:`bt_mesh_rpl_init` returns ``-EACCES``.
   See :ref:`ug_bt_mesh_rpl_zms_errors`.

.. _ug_bt_mesh_rpl_zms_sizing:

Sizing the RPL partition and write endurance
********************************************

The Bluetooth Mesh stack persists RPL entries through power cycles so that replay protection remains effective after a device reboot.
The RPL is small but updated often, so the write endurance of the partition, and not its capacity, usually decides how large ``rpl_partition`` must be.
The estimates on this page apply to the nRF54L Series devices, and the sector size is the 4 KiB flash page size.

**Per-entry storage footprint**

Each pair of consecutive RPL entries is stored in a single 16 B ZMS entry (ATE), so the RPL occupies ``ceil(occupied_slots / 2) x 16`` B.
With all slots occupied, this is 256 B when the :kconfig:option:`CONFIG_BT_MESH_CRPL` Kconfig option is set to ``32``, and 2,048 B when it is set to ``255``.

**Write endurance**

The write endurance of a ZMS partition is limited by the RRAM erase-block cycle count (10,000 cycles for each 16 byte wordline on nRF54L Series devices, see `nRF54L15 RRAM programming parameters`_).
ZMS rotates through all sectors of the partition, so all sectors wear at the same rate.
For more details, see the :ref:`ZMS documentation <zephyr:zms_api>`.

The lifetime of the partition can be estimated as follows:

.. code-block:: none

   usable_per_sector   = sector_size - 5 x ate_size
   valid_rpl_footprint = ceil(occupied_slots / 2) x 16
   gc_copy_per_sector  = valid_rpl_footprint / (sector_count - 1)
   net_writable        = sector_count x (usable_per_sector - gc_copy_per_sector)
   flushes_per_cycle   = net_writable / bytes_per_flush
   total_flushes       = 10,000 x flushes_per_cycle
   lifetime            = total_flushes x store_timeout

* ``usable_per_sector`` is the space of a sector available for entries.
  ZMS reserves five ATEs (``ate_size`` is 16 B) in each sector for its header and delete entries.
* ``gc_copy_per_sector`` is the part of each sector that is used by the valid entries that garbage collection copies forward.
  The estimate assumes the worst case, where none of the RPL entries is updated before garbage collection reaches it, so all of them are copied once for each rotation through the partition.
* ``net_writable`` is the amount of new data that can be written during one rotation of the empty sector through the partition.
* ``sector_count`` is the number of ZMS sectors in the partition (for example 8 for a 32 KB partition with 4 KiB sectors).
* ``bytes_per_flush`` equals the number of dirty entries written for each store event multiplied by 16 bytes (one ATE for each entry).

The number of dirty entries for each flush on a mesh node is bounded by the number of distinct source nodes that send a message within one store-timeout window to that node.
The store timeout is set by the :kconfig:option:`CONFIG_BT_MESH_RPL_STORE_TIMEOUT` Kconfig option.
The number of dirty entries can be estimated as follows:

.. code-block:: none

   dirty_entries_per_flush = ceil(message_rate_msg_per_s x store_timeout_s)

For a light bulb (or a mesh node) receiving messages at an average rate of 0.1 msg/s with a 30 s store timeout:

``ceil(0.1 x 30) = 3`` dirty entries for each flush, so ``bytes_per_flush = 3 x 16 = 48 B``

Here, it is assumed that all messages are from distinct source nodes and hence all are counted as dirty entries.
It is also assumed that the dirty entries are stored in distinct pairs, so each of them is written as a separate 16 B ATE.
If the entries share pairs, fewer writes are needed.

The estimate does not include the completion of half-filled pairs while the RPL fills, nor the rewrite of the partition at an IV Index update.
These account for a very small share of the writes.
The backup partition is written only at an IV Index update, so its wear can be ignored.

**Example (CRPL = 255, all slots occupied, 32 KB partition):**

.. code-block:: none

   usable_per_sector   = 4,096 − 5 × 16 = 4,016 B
   valid_rpl_footprint = 128 × 16 = 2,048 B
   gc_copy_per_sector  = 2,048 / 7 = 292.6 B
   net_writable        = 8 × (4,016 − 292.6) = 29,787 B
   flushes_per_cycle   = 29,787 / 48 = 620.6
   total_flushes       = 10,000 × 620.6 = 6,205,714
   lifetime            = 6,205,714 × 30 s = 186,171,429 s = 2,154.8 d (5.90 yr)

**RPL write endurance (ZMS, all slots occupied, 0.1 msg/s, 30 s store timeout)**

.. list-table::
   :header-rows: 1
   :widths: auto

   * - Partition size
     - Endurance for CRPL = 32 (yr)
     - Endurance for CRPL = 255 (yr)
   * - 32 KB
     - 6.31
     - 5.90
   * - 64 KB
     - 12.67
     - 12.29
   * - 72 KB
     - 14.26
     - 13.89
   * - 128 KB
     - 25.40
     - 25.03

At a fixed message rate, the estimated lifetime is largely independent of the :kconfig:option:`CONFIG_BT_MESH_RPL_STORE_TIMEOUT` Kconfig option, because a longer timeout collects more dirty entries for each flush.
A longer timeout extends the lifetime only when it lets several updates of the same pair be written as one.

Validate the lifetime for your RPL occupancy, traffic, and partition layout.

.. _ug_bt_mesh_rpl_zms_init:

Initializing the RPL storage in the application
***********************************************

The application must call :c:func:`bt_mesh_rpl_init` exactly once.
The call must happen before :c:func:`settings_load` and before the node is provisioned, so that no Bluetooth Mesh traffic is processed before the RPL is restored.
The function mounts the ZMS partition and restores the RPL.

Check the return value before allowing the node to operate on the mesh network.
See :ref:`ug_bt_mesh_rpl_zms_errors` for guidance on handling errors.

.. _ug_bt_mesh_rpl_zms_errors:

Handling restore errors
***********************

If :c:func:`bt_mesh_rpl_init` returns an error, the Bluetooth Mesh stack can still operate using the RPL in RAM.
However, that list might be incomplete, and future updates might not be persisted.
To maintain replay protection, do not allow the node to operate on the mesh network after a fatal restore error.

The following table describes the return values and how to handle them.
See the :c:func:`bt_mesh_rpl_init` function for the full API description.

.. list-table:: Return values of :c:func:`bt_mesh_rpl_init`
   :header-rows: 1
   :widths: auto

   * - Return value
     - State
     - Actions
   * - ``0``
     - Initialization succeeded. The RPL contains any entries restored from storage.
     - No action needed.
   * - ``-ENOMEM``
     - The stored list exceeds :kconfig:option:`CONFIG_BT_MESH_CRPL`.
       During backup restore, the stored slot count can include empty slots.
       This result does not rule out other restore errors.
     - Check the logs before allowing the node to operate.
       Treat this result as fatal unless you can confirm that it was caused only by an intentional reduction in RPL capacity.
   * - ``-EINVAL``
     - Some of the stored entries are malformed or inconsistent with the already restored ones.
       The RPL might be only partially restored.
     - Treat as fatal.
   * - ``-EIO``
     - The ZMS scan failed and the RPL might be only partially restored.
     - Treat as fatal.
   * - ``-EACCES``
     - The ZMS partition could not be mounted or the backup partition failed the checks.
       The RPL was not restored and its updates will not be persisted.
     - Treat as fatal.
   * - ``-EALREADY``
     - The storage was already mounted. This call did not restore anything.
     - Use the result of the first call to determine whether initialization succeeded, and remove the duplicate call.
   * - ``-EBUSY``
     - The function was called after the node was provisioned. The RPL was not restored.
     - Treat as fatal and correct the initialization order.

For diagnostic details, see the ``bt_mesh_rpl`` log module.
Configure its log level using the :kconfig:option:`CONFIG_BT_MESH_RPL_LOG_LEVEL` Kconfig option.

API documentation
*****************

| Header file: :ncs-file:`/include/bluetooth/mesh/rpl.h`
| Source file: :ncs-file:`/subsys/bluetooth/mesh/rpl.c`

.. doxygengroup:: bt_mesh_rpl
