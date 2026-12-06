/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <zephyr/kernel.h>

#include <ironside/se/event_report.h>
#include <ironside_se_event_dispatcher.h>

#define EVT_BIT(_type)                                                                             \
	IRONSIDE_SE_EVENT_DISPATCHER_EVT_BIT(IRONSIDE_SE_EVENT_DISPATCHER_EVT_##_type)

#define PRINTED_EVENT_TYPES                                                                        \
	(EVT_BIT(SPU_PERIPHACCERR) | EVT_BIT(MPC_MEMACCERR) | EVT_BIT(MRAMC_ECC_ERROR) |           \
	 EVT_BIT(CELL_RESET))

static const char *const spu_names[] = IRONSIDE_SE_EVENT_REPORT_SPU_NAME_ARRAY;
static const char *const mpc_names[] = IRONSIDE_SE_EVENT_REPORT_MPC_NAME_ARRAY;
static const char *const mramc_names[] = IRONSIDE_SE_EVENT_REPORT_MRAMC_NAME_ARRAY;

/**
 * Print an IronSide SE event.
 *
 * Called directly from the bellboard ISR context. The events reported here can coincide with,
 * or be caused by, a fault on this core, so the event is printed immediately with printk()
 * instead of being deferred to a workqueue.
 */
IRONSIDE_SE_EVENT_DISPATCHER_HANDLER(mosh_ironside_se_event, PRINTED_EVENT_TYPES,
				     ironside_se_event_print);

static void ironside_se_event_print(const struct ironside_se_event_dispatcher_evt *evt)
{
	switch (evt->type) {
	case IRONSIDE_SE_EVENT_DISPATCHER_EVT_SPU_PERIPHACCERR:
		printk("IronSide SE event: SPU%s PERIPHACCERR address=0x%x info=0x%x\n",
		       spu_names[evt->spu_periphaccerr.idx], evt->spu_periphaccerr.address,
		       evt->spu_periphaccerr.info);
		break;
	case IRONSIDE_SE_EVENT_DISPATCHER_EVT_MPC_MEMACCERR:
		printk("IronSide SE event: MPC%s MEMACCERR address=0x%x info=0x%x\n",
		       mpc_names[evt->mpc_memaccerr.idx], evt->mpc_memaccerr.address,
		       evt->mpc_memaccerr.info);
		break;
	case IRONSIDE_SE_EVENT_DISPATCHER_EVT_MRAMC_ECC_ERROR:
		printk("IronSide SE event: MRAMC%s ECC ERROR address=0x%x\n",
		       mramc_names[evt->mramc_ecc_error.idx], evt->mramc_ecc_error.erroraddr);
		break;
	case IRONSIDE_SE_EVENT_DISPATCHER_EVT_CELL_RESET:
		printk("IronSide SE event: CELL domain reset, resetreas=0x%x\n",
		       evt->cell_reset.resetreas);
		break;
	}
}
