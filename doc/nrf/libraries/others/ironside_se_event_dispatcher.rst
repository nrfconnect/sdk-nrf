.. _lib_ironside_se_event_dispatcher:

IronSide SE event dispatcher
############################

.. contents::
   :local:
   :depth: 2

The IronSide SE event dispatcher library receives the events that IronSide SE reports to the application core and dispatches them to multiple handlers in the application.

Overview
********

IronSide SE reports hardware events, such as access errors, in an event report in memory shared with the application core, and signals new events on bells of the application core BELLBOARD.
The BELLBOARD driver supports only a single callback per bell, and an event cleared in the event report is no longer visible to any other reader.
Therefore, only one part of the application can handle the event report directly.

The IronSide SE event dispatcher library is that single owner.
It registers the bells, reads each reported event, passes a copy of it to all handlers that receive that event type, and then clears the event in the event report.
This allows multiple parts of the application, such as libraries and the application itself, to receive the same events.

The library dispatches the following event types, defined in :c:enum:`ironside_se_event_dispatcher_evt_type`:

.. list-table::
   :header-rows: 1

   * - Event type
     - Description
   * - :c:enumerator:`IRONSIDE_SE_EVENT_DISPATCHER_EVT_SPU_PERIPHACCERR`
     - SPU peripheral access error, with the address and information of the access.
   * - :c:enumerator:`IRONSIDE_SE_EVENT_DISPATCHER_EVT_MPC_MEMACCERR`
     - MPC memory access error, with the address and information of the access.
   * - :c:enumerator:`IRONSIDE_SE_EVENT_DISPATCHER_EVT_MRAMC_ECC_ERROR`
     - MRAMC ECC error, with the address of the error.
   * - :c:enumerator:`IRONSIDE_SE_EVENT_DISPATCHER_EVT_CELL_RESET`
     - CELL domain reset, with the reset reason.
       Only reported on SoCs that have a CELL domain, such as the nRF92 Series.

Configuration
*************

To enable the library, set the :kconfig:option:`CONFIG_IRONSIDE_SE_EVENT_DISPATCHER` Kconfig option to ``y``.

The library initializes automatically at boot.
It registers the bells on which IronSide SE signals the event report, and enables reporting in IronSide SE for the event types that the defined handlers receive.

.. note::
   When the library is enabled, the application must not register the bells for the IronSide SE event report itself.
   Use a handler instead.

Usage
*****

To receive IronSide SE events, define a handler with the :c:macro:`IRONSIDE_SE_EVENT_DISPATCHER_HANDLER` macro.
A handler has a name, a mask of the event types it receives, and a callback function.
Build the mask with the :c:macro:`IRONSIDE_SE_EVENT_DISPATCHER_EVT_BIT` macro.

The following code snippet shows how to define a handler that receives SPU peripheral access errors:

.. code-block:: c

   #include <ironside_se_event_dispatcher.h>

   IRONSIDE_SE_EVENT_DISPATCHER_HANDLER(
           my_handler,
           IRONSIDE_SE_EVENT_DISPATCHER_EVT_BIT(IRONSIDE_SE_EVENT_DISPATCHER_EVT_SPU_PERIPHACCERR),
           on_ironside_se_event);

   static void on_ironside_se_event(const struct ironside_se_event_dispatcher_evt *evt)
   {
           printk("SPU access error, address 0x%x\n", evt->spu_periphaccerr.address);
   }

The library calls the handlers from the BELLBOARD interrupt service routine, in no particular order.
Each handler receives a copy of the event, and must not clear the event in the event report, because the library clears it after it has called all handlers.

Dependencies
************

This library uses the following components:

* The IronSide SE API from the ``hal_nordic`` module.
* The :ref:`zephyr:mbox_api` driver API.

API documentation
*****************

| Header file: :ncs-file:`/include/ironside_se_event_dispatcher.h`
| Source files: :file:`lib/ironside_se_event_dispatcher/`

.. doxygengroup:: ironside_se_event_dispatcher
