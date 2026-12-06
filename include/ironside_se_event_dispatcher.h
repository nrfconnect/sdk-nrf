/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#ifndef IRONSIDE_SE_EVENT_DISPATCHER_H_
#define IRONSIDE_SE_EVENT_DISPATCHER_H_

#include <stdint.h>
#include <zephyr/sys/iterable_sections.h>
#include <zephyr/sys/util_macro.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @file ironside_se_event_dispatcher.h
 *
 * @defgroup ironside_se_event_dispatcher IronSide SE event dispatcher
 *
 * @{
 *
 * @brief Public APIs for the IronSide SE event dispatcher library.
 *
 * The library owns the application bellboard channels on which IronSide SE signals
 * its event report. It reads each event, passes it to the handlers defined with
 * @ref IRONSIDE_SE_EVENT_DISPATCHER_HANDLER, and then clears it in the event report.
 */

/** @brief IronSide SE event types. */
enum ironside_se_event_dispatcher_evt_type {
	/** SPU peripheral access error. */
	IRONSIDE_SE_EVENT_DISPATCHER_EVT_SPU_PERIPHACCERR,
	/** MPC memory access error. */
	IRONSIDE_SE_EVENT_DISPATCHER_EVT_MPC_MEMACCERR,
	/** MRAMC ECC error. */
	IRONSIDE_SE_EVENT_DISPATCHER_EVT_MRAMC_ECC_ERROR,
	/** CELL domain reset, only reported on SoCs that have a CELL domain. */
	IRONSIDE_SE_EVENT_DISPATCHER_EVT_CELL_RESET,
};

/** @brief Bit of an event type, to build the mask of event types a handler receives. */
#define IRONSIDE_SE_EVENT_DISPATCHER_EVT_BIT(_type) BIT(_type)

/** @brief IronSide SE event. */
struct ironside_se_event_dispatcher_evt {
	/** Event type. */
	enum ironside_se_event_dispatcher_evt_type type;
	union {
		/** @ref IRONSIDE_SE_EVENT_DISPATCHER_EVT_SPU_PERIPHACCERR */
		struct {
			/** SPU index in the event report. */
			uint8_t idx;
			/** SPU.PERIPHACCERR.ADDRESS */
			uint32_t address;
			/** SPU.PERIPHACCERR.INFO */
			uint32_t info;
		} spu_periphaccerr;
		/** @ref IRONSIDE_SE_EVENT_DISPATCHER_EVT_MPC_MEMACCERR */
		struct {
			/** MPC index in the event report. */
			uint8_t idx;
			/** MPC.MEMACCERR.ADDRESS */
			uint32_t address;
			/** MPC.MEMACCERR.INFO */
			uint32_t info;
		} mpc_memaccerr;
		/** @ref IRONSIDE_SE_EVENT_DISPATCHER_EVT_MRAMC_ECC_ERROR */
		struct {
			/** MRAMC index in the event report. */
			uint8_t idx;
			/** Address of the ECC error. */
			uint32_t erroraddr;
		} mramc_ecc_error;
		/** @ref IRONSIDE_SE_EVENT_DISPATCHER_EVT_CELL_RESET */
		struct {
			/** CELL domain reset reason (RESETHUB.RESETREAS.DOMAIN). */
			uint32_t resetreas;
		} cell_reset;
	};
};

/**
 * @brief IronSide SE event handler.
 *
 * @param evt The event.
 */
typedef void (*ironside_se_event_dispatcher_evt_handler_t)(
	const struct ironside_se_event_dispatcher_evt *evt);

/** @brief IronSide SE event handler entry. */
struct ironside_se_event_dispatcher_entry {
	/** Event types the handler receives, see @ref IRONSIDE_SE_EVENT_DISPATCHER_EVT_BIT. */
	uint32_t types;
	/** Event handler. */
	ironside_se_event_dispatcher_evt_handler_t handler;
};

/**
 * @brief Define a handler for IronSide SE events.
 *
 * The handler is called in the bellboard interrupt service routine. The event is cleared
 * in the event report once all handlers have been called, so handlers must not clear it.
 *
 * Events other than the CELL domain reset are enabled in IronSide SE at boot, if any
 * handler receives them.
 *
 * @param _name The handler entry name.
 * @param _types Event types the handler receives,
 *		 a mask of @ref IRONSIDE_SE_EVENT_DISPATCHER_EVT_BIT.
 * @param _handler The event handler.
 */
#define IRONSIDE_SE_EVENT_DISPATCHER_HANDLER(_name, _types, _handler)                             \
	static void _handler(const struct ironside_se_event_dispatcher_evt *evt);                  \
	static const STRUCT_SECTION_ITERABLE(ironside_se_event_dispatcher_entry, _name) = {        \
		.types = (_types),                                                                 \
		.handler = _handler,                                                               \
	}

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* IRONSIDE_SE_EVENT_DISPATCHER_H_ */
