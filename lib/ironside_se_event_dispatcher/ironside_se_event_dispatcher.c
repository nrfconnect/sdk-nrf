/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <stdbool.h>
#include <stdint.h>
#include <zephyr/kernel.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/mbox.h>
#include <zephyr/init.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/iterable_sections.h>

#include <ironside/se/api.h>
#include <ironside/se/event_report.h>
#include <ironside/se/peripheral_interface.h>

#include <ironside_se_event_dispatcher.h>

LOG_MODULE_REGISTER(ironside_se_event_dispatcher, CONFIG_IRONSIDE_SE_EVENT_DISPATCHER_LOG_LEVEL);

/* Bell 1: SPU, MPC and MRAMC events. */
static const struct mbox_dt_spec event_bell = {
	.dev = DEVICE_DT_GET(DT_NODELABEL(cpuapp_bellboard)),
	.channel_id = IRONSIDE_SE_BELLBOARD_EVENT_RX_BELL_IDX,
};

#if CONFIG_SOC_SERIES_NRF92
/* Bell 2: CELL domain events. */
static const struct mbox_dt_spec cell_event_bell = {
	.dev = DEVICE_DT_GET(DT_NODELABEL(cpuapp_bellboard)),
	.channel_id = IRONSIDE_SE_BELLBOARD_CELL_EVENT_RX_BELL_IDX,
};
#endif

static bool is_received(uint32_t types, enum ironside_se_event_dispatcher_evt_type type)
{
	return (types & IRONSIDE_SE_EVENT_DISPATCHER_EVT_BIT(type)) != 0;
}

static void dispatch(const struct ironside_se_event_dispatcher_evt *evt)
{
	STRUCT_SECTION_FOREACH(ironside_se_event_dispatcher_entry, e) {
		if (is_received(e->types, evt->type)) {
			e->handler(evt);
		}
	}
}

/* Each event is cleared after dispatching it, as handlers only get a copy of it. */
static void event_report_dispatch(void)
{
	struct ironside_se_event_report *report = IRONSIDE_SE_EVENT_REPORT;
	struct ironside_se_event_dispatcher_evt evt;

	for (int i = 0; i < IRONSIDE_SE_EVENT_REPORT_SPU_NUM; i++) {
		if (ironside_se_spu_periphaccerr_event_check(report, i)) {
			NRF_SPU_PERIPHACCERR_Type periphaccerr;

			ironside_se_spu_periphaccerr_get(report, i, &periphaccerr);
			evt.type = IRONSIDE_SE_EVENT_DISPATCHER_EVT_SPU_PERIPHACCERR;
			evt.spu_periphaccerr.idx = i;
			evt.spu_periphaccerr.address = periphaccerr.ADDRESS;
			evt.spu_periphaccerr.info = periphaccerr.INFO;
			dispatch(&evt);
			ironside_se_spu_periphaccerr_event_clear(report, i);
		}
	}

	for (int i = 0; i < IRONSIDE_SE_EVENT_REPORT_MPC_NUM; i++) {
		if (ironside_se_mpc_memaccerr_event_check(report, i)) {
			NRF_MPC_MEMACCERR_Type memaccerr;

			ironside_se_mpc_memaccerr_get(report, i, &memaccerr);
			evt.type = IRONSIDE_SE_EVENT_DISPATCHER_EVT_MPC_MEMACCERR;
			evt.mpc_memaccerr.idx = i;
			evt.mpc_memaccerr.address = memaccerr.ADDRESS;
			evt.mpc_memaccerr.info = memaccerr.INFO;
			dispatch(&evt);
			ironside_se_mpc_memaccerr_event_clear(report, i);
		}
	}

	for (int i = 0; i < IRONSIDE_SE_EVENT_REPORT_MRAMC_NUM; i++) {
		if (ironside_se_mramc_ecc_error_event_check(report, i)) {
			uint32_t erroraddr;

			ironside_se_mramc_ecc_erroraddr_get(report, i, &erroraddr);
			evt.type = IRONSIDE_SE_EVENT_DISPATCHER_EVT_MRAMC_ECC_ERROR;
			evt.mramc_ecc_error.idx = i;
			evt.mramc_ecc_error.erroraddr = erroraddr;
			dispatch(&evt);
			ironside_se_mramc_ecc_error_event_clear(report, i);
		}
	}

#if CONFIG_SOC_SERIES_NRF92
	if (ironside_se_cell_reset_event_check(report)) {
		evt.type = IRONSIDE_SE_EVENT_DISPATCHER_EVT_CELL_RESET;
		ironside_se_cell_resetreas_get(report, &evt.cell_reset.resetreas);
		dispatch(&evt);
		ironside_se_cell_reset_event_clear(report);
	}
#endif
}

static void bell_callback(const struct device *dev, mbox_channel_id_t channel, void *user_data,
			  struct mbox_msg *data)
{
	ARG_UNUSED(dev);
	ARG_UNUSED(channel);
	ARG_UNUSED(user_data);
	ARG_UNUSED(data);

	event_report_dispatch();
}

static int bell_enable(const struct mbox_dt_spec *bell)
{
	int err;

	err = mbox_register_callback_dt(bell, bell_callback, NULL);
	if (err) {
		LOG_ERR("Failed to register callback for bell %u, err %d", bell->channel_id, err);
		return err;
	}

	err = mbox_set_enabled_dt(bell, true);
	if (err) {
		LOG_ERR("Failed to enable bell %u, err %d", bell->channel_id, err);
		return err;
	}

	return 0;
}

static uint64_t event_mask_get(void)
{
	uint32_t types = 0;
	uint64_t mask = 0;

	STRUCT_SECTION_FOREACH(ironside_se_event_dispatcher_entry, e) {
		types |= e->types;
	}

	if (is_received(types, IRONSIDE_SE_EVENT_DISPATCHER_EVT_SPU_PERIPHACCERR)) {
		mask |= IRONSIDE_SE_EVENT_SPU_ALL_MASK;
	}
	if (is_received(types, IRONSIDE_SE_EVENT_DISPATCHER_EVT_MPC_MEMACCERR)) {
		mask |= IRONSIDE_SE_EVENT_MPC_ALL_MASK;
	}
	if (is_received(types, IRONSIDE_SE_EVENT_DISPATCHER_EVT_MRAMC_ECC_ERROR)) {
		mask |= IRONSIDE_SE_EVENT_MRAMC_ECCERROR_ALL_MASK;
	}

	return mask;
}

static int ironside_se_event_dispatcher_init(void)
{
	int err;
	uint64_t mask;

	err = bell_enable(&event_bell);
	if (err) {
		return err;
	}

#if CONFIG_SOC_SERIES_NRF92
	err = bell_enable(&cell_event_bell);
	if (err) {
		return err;
	}
#endif

	/* CELL domain resets are always reported, the other events must be enabled. */
	mask = event_mask_get();
	if (mask == 0) {
		return 0;
	}

	err = ironside_se_events_enable(mask);
	if (err) {
		LOG_ERR("Failed to enable IronSide SE events, err %d", err);
		return -EIO;
	}

	return 0;
}

SYS_INIT(ironside_se_event_dispatcher_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
