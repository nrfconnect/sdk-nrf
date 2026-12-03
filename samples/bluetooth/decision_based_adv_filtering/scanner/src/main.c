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

LOG_MODULE_REGISTER(dbaf_scanner, LOG_LEVEL_INF);

#define COMPANY_ID_NORDIC 0x0059U

#define NEARBY_RSSI_MAX 0

#define FILTER_BTN_MSK DK_BTN1_MSK
#define MODE_BTN_MSK   DK_BTN2_MSK

#define LED_DBAF_MODE         DK_LED1
#define LED_NORMAL_ADV        DK_LED2
#define LED_FILTER_COMPANY_ID DK_LED3
#define LED_FILTER_OR         DK_LED4

enum filter_mode {
	FILTER_RESOLVABLE_TAG = 0,
	FILTER_NORDIC_COMPANY_ID,
	FILTER_NORDIC_OR_NEARBY,
	FILTER_COUNT,
};

enum scan_mode {
	SCAN_MODE_DBAF_ONLY = 0,
	SCAN_MODE_DBAF_AND_NORMAL,
	SCAN_MODE_DBAF_OFF,
	SCAN_MODE_COUNT,
};

static uint8_t demo_key[BT_LE_DECISION_KEY_SIZE];
static enum filter_mode active_filter = FILTER_RESOLVABLE_TAG;
static enum scan_mode active_mode = SCAN_MODE_DBAF_ONLY;

static void filter_cycle_work_handler(struct k_work *work);
static void mode_cycle_work_handler(struct k_work *work);

static K_WORK_DEFINE(filter_cycle_work, filter_cycle_work_handler);
static K_WORK_DEFINE(mode_cycle_work, mode_cycle_work_handler);

static const char *filter_name(enum filter_mode mode)
{
	switch (mode) {
	case FILTER_RESOLVABLE_TAG:
		return "resolvable tag only";
	case FILTER_NORDIC_COMPANY_ID:
		return "Nordic Semiconductor company ID";
	case FILTER_NORDIC_OR_NEARBY:
		return "Nordic Semiconductor company ID OR nearby";
	default:
		return "unknown";
	}
}

static const char *scan_mode_name(enum scan_mode mode)
{
	switch (mode) {
	case SCAN_MODE_DBAF_ONLY:
		return "DBAF only";
	case SCAN_MODE_DBAF_AND_NORMAL:
		return "DBAF + normal";
	case SCAN_MODE_DBAF_OFF:
		return "DBAF off";
	default:
		return "unknown";
	}
}

static uint32_t scan_mode_options(enum scan_mode mode)
{
	switch (mode) {
	case SCAN_MODE_DBAF_ONLY:
		return BT_LE_SCAN_OPT_DECISIONS_ONLY;
	case SCAN_MODE_DBAF_AND_NORMAL:
		return BT_LE_SCAN_OPT_DECISIONS;
	case SCAN_MODE_DBAF_OFF:
	default:
		return BT_LE_SCAN_OPT_NONE;
	}
}

static int parse_demo_key(uint8_t out[BT_LE_DECISION_KEY_SIZE])
{
	const char *hex = CONFIG_SAMPLE_DBAF_KEY;
	size_t hex_len = strlen(hex);

	if (hex_len != BT_LE_DECISION_KEY_SIZE * 2) {
		return -EINVAL;
	}

	if (hex2bin(hex, hex_len, out, BT_LE_DECISION_KEY_SIZE) != BT_LE_DECISION_KEY_SIZE) {
		return -EINVAL;
	}

	return 0;
}

static void update_leds(void)
{
	bool dbaf_on;
	bool normal_on;

	dbaf_on = active_mode != SCAN_MODE_DBAF_OFF;
	normal_on = active_mode != SCAN_MODE_DBAF_ONLY;

	dk_set_led(LED_DBAF_MODE, dbaf_on ? 1 : 0);
	dk_set_led(LED_NORMAL_ADV, normal_on ? 1 : 0);
	dk_set_led(LED_FILTER_COMPANY_ID,
		   (dbaf_on && active_filter == FILTER_NORDIC_COMPANY_ID) ? 1 : 0);
	dk_set_led(LED_FILTER_OR,
		   (dbaf_on && active_filter == FILTER_NORDIC_OR_NEARBY) ? 1 : 0);
}

static int apply_decision_instructions(enum filter_mode mode)
{
	int err;

	switch (mode) {
	case FILTER_RESOLVABLE_TAG: {
		const struct bt_le_decision_test tests[] = {
			BT_LE_DECISION_TEST_TAG(demo_key),
		};
		const struct bt_le_decision_group groups[] = {
			BT_LE_DECISION_GROUP(tests),
		};

		err = bt_le_scan_set_decision_instructions(groups, ARRAY_SIZE(groups));
		break;
	}
	case FILTER_NORDIC_COMPANY_ID: {
		const struct bt_le_decision_test tests[] = {
			BT_LE_DECISION_TEST_TAG(demo_key),
			BT_LE_DECISION_TEST_DATA_EQUALS(BT_BYTES_LIST_LE16(COMPANY_ID_NORDIC)),
		};
		const struct bt_le_decision_group groups[] = {
			BT_LE_DECISION_GROUP(tests),
		};

		err = bt_le_scan_set_decision_instructions(groups, ARRAY_SIZE(groups));
		break;
	}
	case FILTER_NORDIC_OR_NEARBY: {
		const struct bt_le_decision_test company_tests[] = {
			BT_LE_DECISION_TEST_TAG(demo_key),
			BT_LE_DECISION_TEST_DATA_EQUALS(BT_BYTES_LIST_LE16(COMPANY_ID_NORDIC)),
		};
		const struct bt_le_decision_test nearby_tests[] = {
			BT_LE_DECISION_TEST_TAG(demo_key),
			BT_LE_DECISION_TEST_RSSI(CONFIG_SAMPLE_DBAF_NEARBY_RSSI_MIN,
						 NEARBY_RSSI_MAX),
		};
		const struct bt_le_decision_group groups[] = {
			BT_LE_DECISION_GROUP(company_tests),
			BT_LE_DECISION_GROUP(nearby_tests),
		};

		err = bt_le_scan_set_decision_instructions(groups, ARRAY_SIZE(groups));
		break;
	}
	default:
		return -EINVAL;
	}

	if (err != 0) {
		LOG_ERR("Failed to set decision instructions (err %d)", err);
		return err;
	}

	LOG_INF("Decision instructions set to: %s", filter_name(mode));

	return 0;
}

static int start_scanning(enum scan_mode mode)
{
	const struct bt_le_scan_param scan_param = {
		.type = BT_LE_SCAN_TYPE_PASSIVE,
		.options = scan_mode_options(mode),
		.interval = BT_GAP_SCAN_FAST_INTERVAL,
		.window = BT_GAP_SCAN_FAST_WINDOW,
	};
	int err;

	err = bt_le_scan_start(&scan_param, NULL);
	if (err != 0) {
		LOG_ERR("Failed to start scanning (err %d)", err);
		return err;
	}

	if (mode != SCAN_MODE_DBAF_OFF) {
		LOG_INF("Scanning started (%s, filter: %s)",
			scan_mode_name(mode), filter_name(active_filter));
	} else {
		LOG_INF("Scanning started (%s)", scan_mode_name(mode));
	}

	return 0;
}

static void scan_recv(const struct bt_le_scan_recv_info *info, struct net_buf_simple *buf)
{
	char addr_str[BT_ADDR_LE_STR_LEN];

	ARG_UNUSED(buf);

	bt_addr_le_to_str(info->addr, addr_str, sizeof(addr_str));

	if (info->rssi != BT_GAP_RSSI_INVALID) {
		LOG_INF("Adv received: %s, RSSI %d dBm", addr_str, info->rssi);
	} else {
		LOG_INF("Adv received: %s, RSSI N/A", addr_str);
	}
}

static struct bt_le_scan_cb scan_callbacks = {
	.recv = scan_recv,
};

static void filter_cycle_work_handler(struct k_work *work)
{
	ARG_UNUSED(work);

	enum filter_mode next_filter = (active_filter + 1) % FILTER_COUNT;

	if (apply_decision_instructions(next_filter) == 0) {
		active_filter = next_filter;
		update_leds();
	}
}

static void mode_cycle_work_handler(struct k_work *work)
{
	ARG_UNUSED(work);

	enum scan_mode prev_mode = active_mode;
	enum scan_mode next_mode = (active_mode + 1) % SCAN_MODE_COUNT;
	int err;

	err = bt_le_scan_stop();
	if (err != 0) {
		LOG_ERR("Failed to stop scanning (err %d)", err);
		return;
	}

	err = start_scanning(next_mode);
	if (err != 0) {
		(void)start_scanning(prev_mode);
		return;
	}

	active_mode = next_mode;
	update_leds();
}

static void button_changed(uint32_t button_state, uint32_t has_changed)
{
	uint32_t pressed = button_state & has_changed;

	if ((pressed & FILTER_BTN_MSK) != 0U) {
		k_work_submit(&filter_cycle_work);
	}

	if ((pressed & MODE_BTN_MSK) != 0U) {
		k_work_submit(&mode_cycle_work);
	}
}

int main(void)
{
	int err;

	LOG_INF("Starting Bluetooth Decision-Based Advertising Filtering scanner sample");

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

	bt_le_scan_cb_register(&scan_callbacks);

	err = apply_decision_instructions(active_filter);
	if (err != 0) {
		return err;
	}

	err = start_scanning(active_mode);
	if (err != 0) {
		return err;
	}

	update_leds();
	LOG_INF("Button %d: cycle DBAF filter (resolvable tag only "
		"/ Nordic Semiconductor company ID / Nordic Semiconductor company ID OR nearby)",
		IS_ENABLED(CONFIG_SOC_SERIES_NRF53) ? 1 : 0);
	LOG_INF("Button %d: cycle scan mode (DBAF only / DBAF + normal / DBAF off)",
		IS_ENABLED(CONFIG_SOC_SERIES_NRF53) ? 2 : 1);

	return 0;
}
