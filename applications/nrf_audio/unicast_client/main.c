/*
 * Copyright (c) 2023 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include "streamctrl.h"

#include <zephyr/zbus/zbus.h>

#include "unicast_client.h"
#include "zbus_common.h"
#include "peripherals.h"
#include "led_assignments.h"
#include "led.h"
#include "button_assignments.h"
#include "macros_common.h"
#include "audio_system.h"
#include "button_handler.h"
#include "bt_le_audio_tx.h"
#include "bt_mgmt.h"
#include "bt_rendering_and_capture.h"
#include "bt_content_ctrl.h"
#include "le_audio_rx.h"
#include "fw_info_app.h"
#include "server_store.h"

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(main, CONFIG_NRF_AUDIO_MAIN_LOG_LEVEL);

BUILD_ASSERT(CONFIG_NRF_AUDIO_BT_CONCURRENT_RX_STREAMS_MAX <=
	     CONFIG_NRF_AUDIO_DECODE_CHANNELS_MAX);
BUILD_ASSERT(CONFIG_NRF_AUDIO_BT_CONCURRENT_TX_STREAMS_MAX <=
	     CONFIG_NRF_AUDIO_ENCODE_CHANNELS_MAX);

static enum stream_state strm_state = STATE_PAUSED;

#define CONTENT_CTRL_STATE_PLAYING true
#define CONTENT_CTRL_STATE_PAUSED  false

ZBUS_SUBSCRIBER_DEFINE(button_evt_sub, CONFIG_NRF_AUDIO_BUTTON_MSG_SUB_QUEUE_SIZE);
ZBUS_SUBSCRIBER_DEFINE(content_control_evt_sub,
		       CONFIG_NRF_AUDIO_CONTENT_CONTROL_MSG_SUB_QUEUE_SIZE);

ZBUS_MSG_SUBSCRIBER_DEFINE(le_audio_evt_sub);

ZBUS_CHAN_DECLARE(button_chan);
ZBUS_CHAN_DECLARE(le_audio_chan);
ZBUS_CHAN_DECLARE(bt_mgmt_chan);
ZBUS_CHAN_DECLARE(cont_media_chan);
ZBUS_CHAN_DECLARE(sdu_ref_chan);

ZBUS_OBS_DECLARE(sdu_ref_msg_listen);

static struct k_thread button_msg_sub_thread_data;
static struct k_thread le_audio_msg_sub_thread_data;
static struct k_thread content_control_msg_sub_thread_data;

static k_tid_t button_msg_sub_thread_id;
static k_tid_t le_audio_msg_sub_thread_id;
static k_tid_t content_control_thread_id;

K_THREAD_STACK_DEFINE(button_msg_sub_thread_stack, CONFIG_NRF_AUDIO_BUTTON_MSG_SUB_STACK_SIZE);
K_THREAD_STACK_DEFINE(le_audio_msg_sub_thread_stack, CONFIG_NRF_AUDIO_MSG_SUB_STACK_SIZE);
K_THREAD_STACK_DEFINE(content_control_msg_sub_thread_stack,
		      CONFIG_NRF_AUDIO_CONTENT_CONTROL_MSG_SUB_STACK_SIZE);

#define SRV_STORE_LOCK_WAIT_TIME_MS K_MSEC(50)

/* Function for handling all stream state changes */
static void stream_state_set(enum stream_state stream_state_new)
{
	strm_state = stream_state_new;
}

static void content_control_msg_sub_thread(void)
{
	int ret;
	const struct zbus_channel *chan;

	while (1) {
		ret = zbus_sub_wait(&content_control_evt_sub, &chan, K_FOREVER);
		ERR_CHK(ret);

		struct content_control_msg msg;

		ret = zbus_chan_read(chan, &msg, ZBUS_READ_TIMEOUT_MS);
		ERR_CHK(ret);

		switch (msg.event) {
		case MEDIA_START:
			ret = unicast_client_start(0);
			if (ret != 0) {
				LOG_ERR("Failed to start unicast client: %d", ret);
			}
			break;

		case MEDIA_STOP:
			ret = unicast_client_stop(0);
			if (ret != 0) {
				LOG_ERR("Failed to stop unicast client: %d", ret);
			}
			break;

		default:
			LOG_WRN("Unhandled event from content ctrl: %d", msg.event);
			break;
		}

		STACK_USAGE_PRINT("content_ctrl_msg_thread", &content_control_msg_sub_thread_data);
	}
}

/**
 * @brief	Handle button activity.
 */
static void button_msg_sub_thread(void)
{
	int ret;
	const struct zbus_channel *chan;

	while (1) {
		ret = zbus_sub_wait(&button_evt_sub, &chan, K_FOREVER);
		ERR_CHK(ret);

		struct button_msg msg;

		ret = zbus_chan_read(chan, &msg, ZBUS_READ_TIMEOUT_MS);
		ERR_CHK(ret);

		LOG_DBG("Got btn evt from queue - id = %d, action = %d", msg.button_pin,
			msg.button_action);

		if (msg.button_action != BUTTON_PRESS) {
			LOG_WRN("Unhandled button action");
			return;
		}

		switch (msg.button_pin) {
		case BUTTON_PLAY_PAUSE:
			if (!IS_ENABLED(CONFIG_NRF_AUDIO_CONTENT_CTRL_MEDIA)) {
				LOG_WRN("Play/pause not supported");
				break;
			}

			if (IS_ENABLED(CONFIG_NRF_AUDIO_WALKIE_TALKIE_DEMO)) {
				LOG_WRN("Play/pause not supported in walkie-talkie mode");
				break;
			}

			bool is_streaming;

			ret = unicast_client_is_streaming(&is_streaming);
			if (ret != 0) {
				LOG_WRN("Failed to get streaming state: %d", ret);
				break;
			}

			if (is_streaming) {
				ret = bt_content_ctrl_stop(NULL);
				if (ret == -EAGAIN) {
					/* Override and try again  [flesh out]*/
					bt_content_ctrl_state_override(CONTENT_CTRL_STATE_PLAYING);

					ret = bt_content_ctrl_stop(NULL);
					if (ret != 0) {
						LOG_ERR("Could not stop: %d", ret);
					}
				} else if (ret != 0) {
					LOG_WRN("Could not stop: %d", ret);
				}

			} else {
				ret = bt_content_ctrl_start(NULL);
				if (ret == -EAGAIN) {
					/* Override and try again */
					bt_content_ctrl_state_override(CONTENT_CTRL_STATE_PAUSED);

					ret = bt_content_ctrl_start(NULL);
					if (ret != 0) {
						LOG_ERR("Could not start: %d", ret);
					}
				} else if (ret != 0) {
					LOG_WRN("Could not start: %d", ret);
				}
			}

			break;

		case BUTTON_VOLUME_UP:
			ret = bt_r_and_c_volume_up();
			if (ret != 0) {
				LOG_WRN("Failed to increase volume: %d", ret);
			}

			break;

		case BUTTON_VOLUME_DOWN:
			ret = bt_r_and_c_volume_down();
			if (ret != 0) {
				LOG_WRN("Failed to decrease volume: %d", ret);
			}

			break;

		case BUTTON_4:
			if (IS_ENABLED(CONFIG_NRF_AUDIO_TEST_TONE)) {
				if (IS_ENABLED(CONFIG_NRF_AUDIO_WALKIE_TALKIE_DEMO)) {
					LOG_DBG("Test tone is disabled in walkie-talkie mode");
					break;
				}

				bool is_streaming;

				ret = unicast_client_is_streaming(&is_streaming);
				if (ret != 0) {
					LOG_WRN("Failed to get streaming state: %d", ret);
					break;
				}

				if (!is_streaming) {
					LOG_WRN("Not in streaming state");
					break;
				}

				ret = audio_system_encode_test_tone_step();
				if (ret != 0) {
					LOG_WRN("Failed to play test tone, ret: %d", ret);
				}

				break;
			}

			break;

		case BUTTON_5:
			if (IS_ENABLED(CONFIG_NRF_AUDIO_MUTE)) {
				ret = bt_r_and_c_volume_mute(false);
				if (ret != 0) {
					LOG_WRN("Failed to mute, ret: %d", ret);
				}

				break;
			}

			break;

		default:
			LOG_WRN("Unexpected/unhandled button id: %d", msg.button_pin);
		}

		STACK_USAGE_PRINT("button_msg_thread", &button_msg_sub_thread_data);
	}
}

/**
 * @brief	Handle Bluetooth LE audio events.
 */
static void le_audio_msg_sub_thread(void)
{
	int ret;
	uint32_t bitrate_bps;
	uint32_t sampling_rate_hz;
	const struct zbus_channel *chan;

	while (1) {
		struct le_audio_msg msg;

		ret = zbus_sub_wait_msg(&le_audio_evt_sub, &chan, &msg, K_FOREVER);
		ERR_CHK(ret);

		LOG_DBG("Received event = %d, current state = %d", msg.event, strm_state);

		switch (msg.event) {
		case LE_AUDIO_EVT_STREAMING:
			LOG_DBG("LE audio evt streaming");

			if (msg.dir == BT_AUDIO_DIR_SINK) {
				audio_system_encoder_start();
			}

			if (strm_state == STATE_STREAMING) {
				LOG_DBG("Got streaming event in streaming state");
				break;
			}

			audio_system_start();
			stream_state_set(STATE_STREAMING);

			ret = led_blink(LED_AUDIO_CONN_STATUS);
			ERR_CHK(ret);
			break;

		case LE_AUDIO_EVT_NOT_STREAMING:
			LOG_DBG("LE audio evt not_streaming");

			if (strm_state == STATE_PAUSED) {
				LOG_DBG("Got not_streaming event in paused state");
				break;
			}

			if (msg.dir == BT_AUDIO_DIR_SINK) {
				audio_system_encoder_stop();
			}

			stream_state_set(STATE_PAUSED);
			audio_system_stop();

			ret = led_on(LED_AUDIO_CONN_STATUS);
			ERR_CHK(ret);
			break;

		case LE_AUDIO_EVT_NO_VALID_CFG:
			LOG_WRN("No valid configurations found or CIS establishment failed, will "
				"disconnect");

			ret = bt_mgmt_conn_disconnect(msg.conn, BT_HCI_ERR_REMOTE_USER_TERM_CONN);
			if (ret != 0) {
				LOG_ERR("Failed to disconnect: %d", ret);
			}

			break;

		case LE_AUDIO_EVT_CONFIG_RECEIVED:
			LOG_DBG("LE audio config received");

			ret = unicast_client_config_get(msg.stream, &bitrate_bps,
							&sampling_rate_hz);
			if (ret != 0) {
				LOG_WRN("Failed to get config: %d", ret);
				break;
			}

			LOG_DBG("\tSampling rate: %d Hz", sampling_rate_hz);
			LOG_DBG("\tBitrate (compressed): %d bps", bitrate_bps);

			if (msg.dir == BT_AUDIO_DIR_SINK) {
				ret = audio_system_config_set(sampling_rate_hz, bitrate_bps,
							      VALUE_NOT_SET);
				ERR_CHK(ret);

				/* Update the locations / number of encoder channels */
				uint32_t locations = 0;

				ret = unicast_client_locations_get(&locations, BT_AUDIO_DIR_SINK);
				ERR_CHK(ret);

				ret = audio_system_encoder_num_ch_set(locations);
				ERR_CHK(ret);

			} else if (msg.dir == BT_AUDIO_DIR_SOURCE) {
				ret = audio_system_config_set(VALUE_NOT_SET, VALUE_NOT_SET,
							      sampling_rate_hz);
				ERR_CHK(ret);
			}

			break;

		case LE_AUDIO_EVT_COORD_SET_DISCOVERED:
			uint8_t num_conn = 0;
			uint8_t num_filled = 0;

			bt_mgmt_num_conn_get(&num_conn);

			if (msg.set_size > 0) {
				/* Check how many active connections we have for the given set */
				LOG_DBG("Setting SIRK");
				bt_mgmt_scan_sirk_set(msg.sirk);
				bt_mgmt_set_size_filled_get(&num_filled);

				LOG_INF("Set members found: %d of %d", num_filled, msg.set_size);

				if (num_filled == msg.set_size) {
					/* All devices in set found, clear SIRK before scanning */
					bt_mgmt_scan_sirk_set(NULL);
				}
			}

			if (num_conn < CONFIG_BT_MAX_CONN && num_filled < msg.set_size) {
				/* Room for more connections, start scanning again */
				ret = bt_mgmt_scan_start(0, 0, BT_MGMT_SCAN_TYPE_CONN, NULL,
							 BRDCAST_ID_NOT_USED);
				if (ret != 0) {
					LOG_ERR("Failed to resume scanning: %d", ret);
				}
			}

			break;

		case LE_AUDIO_EVT_STREAM_SENT:
			/* Nothing to do. */
			break;

		case LE_AUDIO_EVT_DISCOVERY_COMPLETE:
			LOG_DBG("Discovery complete event received");

			/* Only update conn param once */
			struct bt_conn_info conn_info;
			uint16_t interval = 0;

			ret = bt_conn_get_info(msg.conn, &conn_info);
			if (ret != 0) {
				LOG_ERR("Failed to get conn info");
			} else {
				interval = BT_GAP_US_TO_CONN_INTERVAL(conn_info.le.interval_us);
			}

			if (((IS_ENABLED(CONFIG_BT_AUDIO_TX) && msg.dir == BT_AUDIO_DIR_SINK) ||
			     (!IS_ENABLED(CONFIG_BT_AUDIO_TX) && msg.dir == BT_AUDIO_DIR_SOURCE)) &&
			    interval != CONFIG_NRF_AUDIO_BLE_ACL_CONN_INTERVAL_SLOW) {
				struct bt_le_conn_param param;

				/* Set the ACL interval up to allow more time for ISO packets */
				param.interval_min = CONFIG_NRF_AUDIO_BLE_ACL_CONN_INTERVAL_SLOW;
				param.interval_max = CONFIG_NRF_AUDIO_BLE_ACL_CONN_INTERVAL_SLOW;
				param.latency = CONFIG_NRF_AUDIO_BLE_ACL_SLAVE_LATENCY;
				param.timeout = CONFIG_NRF_AUDIO_BLE_ACL_SUP_TIMEOUT;

				ret = bt_conn_le_param_update(msg.conn, &param);
				if (ret != 0) {
					LOG_WRN("Failed to update conn parameters: %d", ret);
				}

				LOG_DBG("Updated ACL conn interval to %3.2f ms for conn 0x%p",
					1.25 * CONFIG_NRF_AUDIO_BLE_ACL_CONN_INTERVAL_SLOW,
					msg.conn);
			}

			break;

		default:
			LOG_WRN("Unexpected/unhandled le_audio event: %d", msg.event);
			break;
		}

		STACK_USAGE_PRINT("le_audio_msg_thread", &le_audio_msg_sub_thread_data);
	}
}

static void discovery_process_start(struct bt_conn *conn)
{
	int ret;

	ret = bt_r_and_c_discover(conn);
	if (ret != 0) {
		LOG_WRN("Failed to discover rendering services");
	}

	if (IS_ENABLED(CONFIG_NRF_AUDIO_STREAM_BIDIRECTIONAL)) {
		ret = unicast_client_discover(conn, UNICAST_SERVER_BIDIR);
	} else {
		ret = unicast_client_discover(conn, UNICAST_SERVER_SINK);
	}

	if (ret != 0) {
		LOG_ERR("Failed to handle unicast client discover: %d", ret);
	}
}

/**
 * @brief	Zbus listener to receive events from bt_mgmt.
 *
 * @param[in]	chan	Zbus channel.
 *
 * @note	Will in most cases be called from BT_RX context,
 *		so there should not be too much processing done here.
 */
static void bt_mgmt_evt_handler(const struct zbus_channel *chan)
{
	int ret;
	const struct bt_mgmt_msg *msg;
	uint8_t num_conn = 0;

	msg = zbus_chan_const_msg(chan);
	bt_mgmt_num_conn_get(&num_conn);

	switch (msg->event) {
	case BT_MGMT_CONNECTED:
		/* NOTE: The string below is used by the Nordic CI system */
		LOG_INF("Connection event. Num connections: %u", num_conn);

		break;

	case BT_MGMT_SECURITY_CHANGED:
		LOG_INF("Security changed");

		ret = srv_store_lock(SRV_STORE_LOCK_WAIT_TIME_MS);
		ERR_CHK_MSG(ret, "Failed to lock server store");

		if (srv_store_server_exists(&msg->addr)) {
			/* If the server is already in server_store, it must have already
			 * been paired with.
			 */

			ret = srv_store_conn_update(msg->conn, &msg->addr);
			if (ret != 0) {
				LOG_ERR("Failed to update conn in store: %d", ret);
				srv_store_unlock();
				return;
			}

			srv_store_unlock();
			discovery_process_start(msg->conn);
		} else {
			srv_store_unlock();
		}

		break;

	case BT_MGMT_PAIRING_COMPLETE:
		LOG_INF("Pairing complete event");

		ret = srv_store_lock(SRV_STORE_LOCK_WAIT_TIME_MS);
		ERR_CHK_MSG(ret, "Failed to lock server store");

		ret = srv_store_add_by_conn(msg->conn);
		if (ret != 0) {
			LOG_ERR("Failed to add server to store: %d", ret);
			srv_store_unlock();
			return;
		}

		srv_store_unlock();
		discovery_process_start(msg->conn);

		break;

	case BT_MGMT_DISCONNECTED:
		/* NOTE: The string below is used by the Nordic CI system */
		LOG_INF("Disconnection event. Num connections: %u", num_conn);

		if (msg->conn == NULL) {
			LOG_ERR("Disconnected event with NULL conn");
			return;
		}

		unicast_client_conn_disconnected(msg->conn);

		/* Update the locations / number of encoder channels */
		uint32_t locations = 0;

		ret = unicast_client_locations_get(&locations, BT_AUDIO_DIR_SINK);
		ERR_CHK(ret);

		ret = audio_system_encoder_num_ch_set(locations);
		ERR_CHK(ret);

		uint8_t num_filled = 0;

		bt_mgmt_set_size_filled_get(&num_filled);

		if (num_filled == 0) {
			/* All devices in set disconnected, clear SIRK before scanning */
			bt_mgmt_scan_sirk_set(NULL);
		}

		break;

	case BT_MGMT_BOND_DELETED:
		LOG_DBG("Bond deleted");

		ret = srv_store_lock(SRV_STORE_LOCK_WAIT_TIME_MS);
		ERR_CHK_MSG(ret, "Failed to lock server store");

		ret = srv_store_remove_by_addr(&msg->addr);
		if (ret != 0) {
			LOG_ERR("Failed to remove server from store: %d", ret);
		}

		srv_store_unlock();

		break;

	default:
		LOG_WRN("Unexpected/unhandled bt_mgmt event: %d", msg->event);

		break;
	}
}

ZBUS_LISTENER_DEFINE(bt_mgmt_evt_listen, bt_mgmt_evt_handler);

/**
 * @brief	Create zbus subscriber threads.
 *
 * @return	0 for success, error otherwise.
 */
static int zbus_subscribers_create(void)
{
	int ret;

	button_msg_sub_thread_id = k_thread_create(
		&button_msg_sub_thread_data, button_msg_sub_thread_stack,
		CONFIG_NRF_AUDIO_BUTTON_MSG_SUB_STACK_SIZE, (k_thread_entry_t)button_msg_sub_thread,
		NULL, NULL, NULL, K_PRIO_PREEMPT(CONFIG_NRF_AUDIO_BUTTON_MSG_SUB_THREAD_PRIO), 0,
		K_NO_WAIT);

	ret = k_thread_name_set(button_msg_sub_thread_id, "Msg_sub_btn");
	if (ret != 0) {
		LOG_ERR("Failed to create button_msg thread");
		return ret;
	}

	le_audio_msg_sub_thread_id =
		k_thread_create(&le_audio_msg_sub_thread_data, le_audio_msg_sub_thread_stack,
				CONFIG_NRF_AUDIO_MSG_SUB_STACK_SIZE,
				(k_thread_entry_t)le_audio_msg_sub_thread, NULL, NULL, NULL,
				K_PRIO_PREEMPT(CONFIG_NRF_AUDIO_MSG_SUB_THREAD_PRIO), 0, K_NO_WAIT);

	ret = k_thread_name_set(le_audio_msg_sub_thread_id, "Msg_sub_LE_Audio");
	if (ret != 0) {
		LOG_ERR("Failed to create le_audio_msg thread");
		return ret;
	}

	content_control_thread_id = k_thread_create(
		&content_control_msg_sub_thread_data, content_control_msg_sub_thread_stack,
		CONFIG_NRF_AUDIO_CONTENT_CONTROL_MSG_SUB_STACK_SIZE,
		(k_thread_entry_t)content_control_msg_sub_thread, NULL, NULL, NULL,
		K_PRIO_PREEMPT(CONFIG_NRF_AUDIO_CONTENT_CONTROL_MSG_SUB_THREAD_PRIO), 0, K_NO_WAIT);

	ret = k_thread_name_set(content_control_thread_id, "Msg_sub_content_ctrl");
	if (ret != 0) {
		return ret;
	}

	ret = zbus_chan_add_obs(&sdu_ref_chan, &sdu_ref_msg_listen, ZBUS_ADD_OBS_TIMEOUT_MS);
	if (ret != 0) {
		LOG_ERR("Failed to add timestamp listener");
		return ret;
	}

	return 0;
}

/**
 * @brief	Link zbus producers and observers.
 *
 * @return	0 for success, error otherwise.
 */
static int zbus_link_producers_observers(void)
{
	int ret;

	if (!IS_ENABLED(CONFIG_ZBUS)) {
		return -ENOTSUP;
	}

	ret = zbus_chan_add_obs(&button_chan, &button_evt_sub, ZBUS_ADD_OBS_TIMEOUT_MS);
	if (ret != 0) {
		LOG_ERR("Failed to add button sub");
		return ret;
	}

	ret = zbus_chan_add_obs(&le_audio_chan, &le_audio_evt_sub, ZBUS_ADD_OBS_TIMEOUT_MS);
	if (ret != 0) {
		LOG_ERR("Failed to add le_audio sub");
		return ret;
	}

	ret = zbus_chan_add_obs(&bt_mgmt_chan, &bt_mgmt_evt_listen, ZBUS_ADD_OBS_TIMEOUT_MS);
	if (ret != 0) {
		LOG_ERR("Failed to add bt_mgmt listener");
		return ret;
	}

	ret = zbus_chan_add_obs(&cont_media_chan, &content_control_evt_sub,
		ZBUS_ADD_OBS_TIMEOUT_MS);

	return 0;
}

uint8_t stream_state_get(void)
{
	return strm_state;
}

void streamctrl_send(struct net_buf const *const audio_frame)
{
	int ret;
	static int prev_ret;

	if (strm_state == STATE_STREAMING) {
		ret = unicast_client_send(audio_frame, 0);

		if (ret != 0 && ret != prev_ret) {
			if (ret == -ECANCELED) {
				LOG_WRN("Sending operation cancelled");
			} else {
				LOG_WRN("Problem with sending LE audio data, ret: %d", ret);
			}
		}

		prev_ret = ret;
	}
}

static void fill_server_store_by_bonded(const struct bt_bond_info *info, void *user_data)
{
	LOG_DBG("Traversing bonds to fill server store");
	int ret;

	if (!IS_ENABLED(CONFIG_BT_BONDABLE)) {
		return;
	}

	ret = srv_store_lock(SRV_STORE_LOCK_WAIT_TIME_MS);
	ERR_CHK_MSG(ret, "Failed to lock server store");

	ret = srv_store_add_by_addr(&info->addr);
	ERR_CHK_MSG(ret, "Failed to add server store");

	srv_store_unlock();
}

int main(void)
{
	int ret;

	LOG_DBG("Main started");

	ret = peripherals_init();
	ERR_CHK(ret);

	ret = fw_info_app_print();
	ERR_CHK(ret);

	ret = bt_mgmt_init();
	ERR_CHK(ret);

	ret = audio_system_init();
	ERR_CHK(ret);

	ret = zbus_subscribers_create();
	ERR_CHK_MSG(ret, "Failed to create zbus subscriber threads");

	ret = zbus_link_producers_observers();
	ERR_CHK_MSG(ret, "Failed to link zbus producers and observers");

	ret = le_audio_rx_init();
	ERR_CHK(ret);

	ret = bt_r_and_c_init();
	ERR_CHK(ret);

	ret = unicast_client_enable(0, le_audio_rx_data_handler);
	ERR_CHK(ret);

	ret = bt_content_ctrl_init();
	ERR_CHK(ret);

	/* Go through all existing bonds */
	bt_foreach_bond(BT_ID_DEFAULT, fill_server_store_by_bonded, NULL);

	ret = bt_mgmt_scan_start(0, 0, BT_MGMT_SCAN_TYPE_CONN, CONFIG_BT_DEVICE_NAME,
				 BRDCAST_ID_NOT_USED);
	if (ret != 0) {
		LOG_ERR("Failed to start scanning");
		return ret;
	}

	return 0;
}
