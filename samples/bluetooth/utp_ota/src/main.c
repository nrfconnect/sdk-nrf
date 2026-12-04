/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <zephyr/kernel.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/hci.h>
#include <zephyr/logging/log.h>
#include <sdc_hci_cmd_le.h>

LOG_MODULE_REGISTER(utp_ota, LOG_LEVEL_INF);

static const struct bt_data ad[] = {
	BT_DATA_BYTES(BT_DATA_FLAGS, BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR),
	BT_DATA(BT_DATA_NAME_COMPLETE, CONFIG_BT_DEVICE_NAME, sizeof(CONFIG_BT_DEVICE_NAME) - 1),
};

static struct k_work adv_work;

static int adv_start(void)
{
	int err = bt_le_adv_start(BT_LE_ADV_CONN_FAST_1, ad, ARRAY_SIZE(ad), NULL, 0);

	if (err) {
		LOG_ERR("Advertising failed to start (err %d)", err);
		return err;
	}

	LOG_INF("Advertising successfully started");
	return 0;
}

static void adv_work_handler(struct k_work *work)
{
	(void)adv_start();
}

static void connected(struct bt_conn *conn, uint8_t err)
{
	LOG_INF("Connected (err 0x%02x)", err);
}

static void disconnected(struct bt_conn *conn, uint8_t reason)
{
	LOG_INF("Disconnected (reason 0x%02x)", reason);
}

static void recycled(void)
{
	LOG_INF("Connection object cleared. Disconnect is complete!");
	k_work_submit(&adv_work);
}

BT_CONN_CB_DEFINE(conn_cbs) = {
	.connected = connected,
	.disconnected = disconnected,
	.recycled = recycled,
};

static int utp_ota_enable(void)
{
	struct net_buf *buf;
	sdc_hci_cmd_le_enable_utp_ota_t *cp;

	buf = bt_hci_cmd_alloc(K_FOREVER);
	if (!buf) {
		return -ENOMEM;
	}

	cp = net_buf_add(buf, sizeof(*cp));
	cp->enable = 1;

	return bt_hci_cmd_send_sync(SDC_HCI_OPCODE_CMD_LE_ENABLE_UTP_OTA, buf, NULL);
}

int main(void)
{
	int err;

	k_work_init(&adv_work, adv_work_handler);

	err = bt_enable(NULL);
	if (err) {
		LOG_ERR("Bluetooth init failed (err %d)", err);
		return err;
	}

	err = utp_ota_enable();
	if (err) {
		LOG_ERR("Enabling UTP OTA failed (err %d)", err);
		return err;
	}

	return adv_start();
}
