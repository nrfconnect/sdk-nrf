/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include <dk_buttons_and_leds.h>
#include <zephyr/bluetooth/addr.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/decision.h>
#include <zephyr/bluetooth/gap.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>

LOG_MODULE_REGISTER(dbaf_advertiser, LOG_LEVEL_INF);

#define COMPANY_ID_NORDIC 0x0059U

#define COMPANY_ID_LED     DK_LED1
#define COMPANY_ID_BTN_MSK DK_BTN1_MSK

#define ADV_INTERVAL BT_GAP_MS_TO_ADV_INTERVAL(500)

static uint8_t demo_key[BT_LE_DECISION_KEY_SIZE];
static struct bt_le_ext_adv *adv_set;
static bool include_company_id;

static void decision_update_work_handler(struct k_work *work);

static K_WORK_DEFINE(decision_update_work, decision_update_work_handler);

static int parse_demo_key(uint8_t out[BT_LE_DECISION_KEY_SIZE])
{
	const char *hex = CONFIG_SAMPLE_DBAF_KEY;
	size_t hex_len = strlen(hex);

	if (hex_len != BT_LE_DECISION_KEY_SIZE * 2U) {
		return -EINVAL;
	}

	if (hex2bin(hex, hex_len, out, BT_LE_DECISION_KEY_SIZE) != BT_LE_DECISION_KEY_SIZE) {
		return -EINVAL;
	}

	return 0;
}

static void log_adv_addr(const char *label)
{
	struct bt_le_ext_adv_info info;
	char addr_str[BT_ADDR_LE_STR_LEN];
	int err;

	err = bt_le_ext_adv_get_info(adv_set, &info);
	if (err != 0) {
		LOG_ERR("Failed to read advertising set info (err %d)", err);
		return;
	}

	bt_addr_le_to_str(info.addr, addr_str, sizeof(addr_str));
	LOG_INF("%s: %s", label, addr_str);
}

static int apply_decision_data(bool with_company_id)
{
	const uint8_t company_id[] = {
		BT_BYTES_LIST_LE16(COMPANY_ID_NORDIC),
	};
	const struct bt_le_decision_data decision = {
		.key = demo_key,
		.data = with_company_id ? company_id : NULL,
		.data_len = with_company_id ? sizeof(company_id) : 0U,
	};
	int err;

	err = bt_le_ext_adv_set_decision_data(adv_set, &decision);
	if (err != 0) {
		LOG_ERR("Failed to set decision data (err %d)", err);
		return err;
	}

	dk_set_led(COMPANY_ID_LED, with_company_id ? 1U : 0U);

	if (with_company_id) {
		LOG_INF("Decision data: Resolvable Tag + Nordic Semiconductor company ID (0x%04x)",
			COMPANY_ID_NORDIC);
	} else {
		LOG_INF("Decision data: Resolvable Tag only");
	}

	return 0;
}

static void decision_update_work_handler(struct k_work *work)
{
	ARG_UNUSED(work);

	bool next = !include_company_id;

	if (apply_decision_data(next) == 0) {
		include_company_id = next;
	}
}

static void button_changed(uint32_t button_state, uint32_t has_changed)
{
	if ((button_state & has_changed & COMPANY_ID_BTN_MSK) != 0U) {
		k_work_submit(&decision_update_work);
	}
}

int main(void)
{
	const struct bt_le_adv_param adv_param = BT_LE_ADV_PARAM_INIT(
		BT_LE_ADV_OPT_EXT_ADV | BT_LE_ADV_OPT_DECISION_PDUS,
		ADV_INTERVAL,
		ADV_INTERVAL,
		NULL);
	int err;

	LOG_INF("Starting Bluetooth Decision-Based Advertising Filtering advertiser sample");

	err = parse_demo_key(demo_key);
	if (err != 0) {
		LOG_ERR("Invalid CONFIG_SAMPLE_DBAF_KEY (must be 32 hex chars)");
		return err;
	}

	dk_leds_init();
	dk_buttons_init(button_changed);

	err = bt_enable(NULL);
	if (err != 0) {
		LOG_ERR("Bluetooth init failed (err %d)", err);
		return err;
	}

	LOG_INF("Bluetooth initialized");

	err = bt_le_ext_adv_create(&adv_param, NULL, &adv_set);
	if (err != 0) {
		LOG_ERR("Failed to create advertising set (err %d)", err);
		return err;
	}

	err = apply_decision_data(include_company_id);
	if (err != 0) {
		return err;
	}

	err = bt_le_ext_adv_start(adv_set, BT_LE_EXT_ADV_START_DEFAULT);
	if (err != 0) {
		LOG_ERR("Failed to start advertising (err %d)", err);
		return err;
	}

	log_adv_addr("Advertising started with RPA");
	LOG_INF("Button %d: toggle Nordic Semiconductor company ID (0x%04x) in decision data",
		IS_ENABLED(CONFIG_SOC_SERIES_NRF53) ? 1 : 0, COMPANY_ID_NORDIC);

	return 0;
}
