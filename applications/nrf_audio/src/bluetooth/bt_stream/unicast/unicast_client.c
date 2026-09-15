/*
 * Copyright (c) 2022 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include "unicast_client.h"

#include <zephyr/kernel.h>
#include <zephyr/sys/atomic.h>
#include <zephyr/zbus/zbus.h>
#include <zephyr/bluetooth/att.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/iso.h>
#include <zephyr/bluetooth/audio/audio.h>
#include <zephyr/bluetooth/audio/bap.h>
#include <zephyr/bluetooth/audio/bap_lc3_preset.h>
#include <zephyr/bluetooth/audio/cap.h>
#include <zephyr/bluetooth/audio/csip.h>

#include "macros_common.h"
#include "zbus_common.h"
#include "bt_le_audio_tx.h"
#include "le_audio.h"
#include "bt_mgmt.h"
#include "server_store.h"

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(unicast_client, CONFIG_NRF_AUDIO_UNICAST_CLIENT_LOG_LEVEL);

/* Iterator callback return values used by the unicast client. */
#define ITER_CONTINUE true
#define ITER_STOP     false

static struct k_thread cap_state_machine_thread_data;
static k_tid_t cap_state_machine_thread_id;
K_THREAD_STACK_DEFINE(cap_state_machine_thread_stack,
		      CONFIG_NRF_AUDIO_CAP_STATE_MACHINE_STACK_SIZE);

ZBUS_CHAN_DEFINE(le_audio_chan, struct le_audio_msg, NULL, NULL, ZBUS_OBSERVERS_EMPTY,
		 ZBUS_MSG_INIT(0));

enum cap_action_type {
	CAP_ACTION_STOP, /* Highest pri */
	CAP_ACTION_STOP_THEN_START,
	CAP_ACTION_START,
	CAP_ACTION_NONE, /* Lowest pri */
};

/* Potential delay before starting the CAP action. Used e.g. on an error */
#define CAP_DELAY_START_MS 400

K_MUTEX_DEFINE(next_action_lock);
K_SEM_DEFINE(cap_state_machine_sem, 1, 1);
static enum cap_action_type next_action = CAP_ACTION_NONE;

static ATOMIC_DEFINE(cap_state_machine_delay_start, 1);
static struct k_poll_signal poll_sig = K_POLL_SIGNAL_INITIALIZER(poll_sig);
static struct k_poll_event poll_evt =
	K_POLL_EVENT_INITIALIZER(K_POLL_TYPE_SIGNAL, K_POLL_MODE_NOTIFY_ONLY, &poll_sig);

static const k_timeout_t LOCK_WAIT_TIME_MS = K_MSEC(10);
/* For unicast (as opposed to broadcast) level 2/subgroup is not defined in the specification */
#define LVL2 0
/**
 * @brief	Signal that we want to start a CAP action.
 *
 * @param	action	The CAP action type to signal.
 */
static void cap_thread_next_evt_set(enum cap_action_type action)
{
	int ret;

	ret = k_mutex_lock(&next_action_lock, K_FOREVER);
	if (ret != 0) {
		LOG_ERR("Failed to lock next action mutex: %d", ret);
		return;
	}

	if (action < next_action) {
		next_action = action;
	}

	int signal_ret = k_poll_signal_raise(poll_evt.signal, 1);

	if (signal_ret != 0) {
		LOG_ERR("Failed to raise CAP state machine signal: %d", signal_ret);
	}

	ret = k_mutex_unlock(&next_action_lock);
	if (ret != 0) {
		LOG_ERR("Failed to unlock next action mutex: %d", ret);
		return;
	}
}

/**
 * @brief	Signal that a CAP action has been completed.
 *
 * @param	err	The error code of the completed CAP action. 0 if successful.
 *		If there was a failure, we give the state machine a pause before continuing.
 */
static void cap_thread_mark_action_complete(int err)
{
	if (err) {
		atomic_set_bit(cap_state_machine_delay_start, 0);
	}

	k_sem_give(&cap_state_machine_sem);
}

struct discover_dir {
	struct bt_conn *conn;
	bool sink;
	bool source;
};

BUILD_ASSERT(CONFIG_BT_ISO_MAX_CIG == 1, "Only one CIG is supported");

static le_audio_receive_cb receive_cb;

BT_LE_AUDIO_TX_DEFINE(bt_le_audio_tx);

static struct bt_cap_unicast_group *unicast_group;
static bool unicast_group_recreate_pending;
static struct bt_cap_unicast_group_stream_pair_param
	pair_params[CONFIG_BT_BAP_UNICAST_CLIENT_GROUP_STREAM_COUNT];
static struct bt_cap_unicast_group_param group_param = {0};
static struct group_streams_populate_data data;

static bool in_playing_state = true;

static void le_audio_event_publish(enum le_audio_evt_type event, struct bt_conn *conn,
				   struct bt_bap_stream *stream, enum bt_audio_dir dir)
{
	int ret;
	struct le_audio_msg msg;

	msg.event = event;
	msg.stream = stream;
	msg.conn = conn;
	msg.dir = dir;

	ret = zbus_chan_pub(&le_audio_chan, &msg, LE_AUDIO_ZBUS_EVENT_WAIT_TIME);
	if (ret != 0) {
		LOG_ERR("Failed to publish LE Audio event: %d", ret);
	}
}

static int stream_idx_get(struct bt_bap_stream *stream, struct stream_index *idx)
{
	int ret;
	struct bt_iso_info info;

	ret = bt_iso_chan_get_info(stream->iso, &info);
	if (ret < 0) {
		LOG_ERR("Failed to get ISO channel info: %d", ret);
		return ret;
	}

	idx->lvl1 = info.unicast.cig_id;
	idx->lvl2 = LVL2;
	idx->lvl3 = info.unicast.cis_id;

	return 0;
}

struct num_eps_total {
	uint16_t sink;
	uint16_t source;
};

static int group_info_get(const struct bt_cap_unicast_group *cap_unicast_group,
			  struct bt_bap_unicast_group_info *bap_info)
{
	int ret;
	struct bt_cap_unicast_group_info cap_info;

	ret = bt_cap_unicast_group_get_info(cap_unicast_group, &cap_info);
	if (ret) {
		LOG_ERR("Failed to get unicast group info: %d", ret);
		return ret;
	}

	ret = bt_bap_unicast_group_get_info(cap_info.unicast_group, bap_info);
	if (ret) {
		LOG_ERR("Failed to get BAP unicast group info: %d", ret);
		return ret;
	}

	return 0;
}

struct group_streams_populate_data {
	uint8_t sink_iterator;
	uint8_t source_iterator;
	struct bt_cap_unicast_group_stream_param
		sink_stream_params[CONFIG_BT_BAP_UNICAST_CLIENT_GROUP_STREAM_COUNT];
	struct bt_cap_unicast_group_stream_param
		source_stream_params[CONFIG_BT_BAP_UNICAST_CLIENT_GROUP_STREAM_COUNT];
};

/* At least one direction must have completed discovery, and neither may be pending
 * or failed. NONE permits an unrequested direction; COMPLETED may have no endpoints.
 * Endpoint and codec validity are checked separately.
 */
static bool server_discovery_ready(const struct server_store *server)
{
	return (server->snk.discovery_state == DISCOVERY_STATE_COMPLETED ||
		server->src.discovery_state == DISCOVERY_STATE_COMPLETED) &&
	       (server->snk.discovery_state == DISCOVERY_STATE_NONE ||
		server->snk.discovery_state == DISCOVERY_STATE_COMPLETED) &&
	       (server->src.discovery_state == DISCOVERY_STATE_NONE ||
		server->src.discovery_state == DISCOVERY_STATE_COMPLETED);
}

static int server_source_stream_count_get(const struct server_store *server)
{
	int source_count = MIN(server->src.num_eps, bt_audio_get_chan_count(server->src.locations));

	/* The application currently uses only source stream index 0. */
	return (source_count != 0);
}

static bool is_pd_set(uint32_t pd)
{
	return ((pd != BT_AUDIO_PD_PREF_NONE) && (pd != BT_BAP_PD_UNSET));
}

static bool foreach_unicast_group_populate(struct server_store *server, void *user_data)
{
	struct group_streams_populate_data *dat = (struct group_streams_populate_data *)user_data;

	if (!server_discovery_ready(server)) {
		/* If this server is not discovered yet, skip for now */
		return ITER_CONTINUE;
	}

	if (server->snk.num_eps == 0 && server->src.num_eps == 0) {
		LOG_DBG("Server %s has no valid sink or source EPs, skipping", server->name);
		return ITER_CONTINUE;
	}

	/* Add only the streams that has a valid preset set */
	for (int i = 0;
	     i < MIN(server->snk.num_eps, bt_audio_get_chan_count(server->snk.locations)); i++) {
		if (!is_pd_set(server->snk.lc3_preset[i].qos.pd)) {
			LOG_DBG("Sink EP %d has no valid preset, skipping", i);
			continue;
		}

		if (dat->sink_iterator >= ARRAY_SIZE(dat->sink_stream_params)) {
			LOG_ERR("Too many sink streams for unicast group");
			return ITER_STOP;
		}

		if (dat->sink_iterator > 0) {
			server->snk.lc3_preset[i].qos.pd = dat->sink_stream_params[0].qos_cfg->pd;
		}

		dat->sink_stream_params[dat->sink_iterator].qos_cfg =
			&server->snk.lc3_preset[i].qos;
		dat->sink_stream_params[dat->sink_iterator].stream = &server->snk.cap_streams[i];
		dat->sink_iterator++;
	}

	/* Add only source stream 0, which is the only source stream currently used. */
	for (int i = 0; i < server_source_stream_count_get(server); i++) {
		if (!is_pd_set(server->src.lc3_preset[i].qos.pd)) {
			LOG_DBG("Source EP %d has no valid preset, skipping", i);
			continue;
		}

		if (dat->source_iterator >= ARRAY_SIZE(dat->source_stream_params)) {
			LOG_ERR("Too many source streams for unicast group");
			return ITER_STOP;
		}

		if (dat->source_iterator > 0) {
			server->src.lc3_preset[i].qos.pd = dat->source_stream_params[0].qos_cfg->pd;
		}

		dat->source_stream_params[dat->source_iterator].qos_cfg =
			&server->src.lc3_preset[i].qos;
		dat->source_stream_params[dat->source_iterator].stream =
			&server->src.cap_streams[i];
		dat->source_iterator++;
	}

	return ITER_CONTINUE;
}

static bool foreach_num_eps_count(struct server_store *server, void *user_data)
{
	struct num_eps_total *num_eps = (struct num_eps_total *)user_data;

	num_eps->sink += server->snk.num_eps;
	num_eps->source += server->src.num_eps;

	return ITER_CONTINUE;
}

/**
 * @brief	Create a unicast group with all connected servers and their valid EPs.
 *		Pair sink/source streams from the same server together to make sure they are
 *		part of the same CIS.
 */
static int unicast_group_create(void)
{
	int ret;

	/* Find out how many valid EPs we have */
	struct num_eps_total num_eps = {0, 0};

	ret = srv_store_foreach_server(foreach_num_eps_count, &num_eps);
	if (ret < 0) {
		LOG_ERR("Failed to count valid EPs: %d", ret);
		return ret;
	}

	if (num_eps.sink == 0 && num_eps.source == 0) {
		LOG_ERR("No valid sink or source EPs found, cannot create unicast "
			"group");
		return -ENODEV;
	}

	/* Populate the stream params arrays */
	(void)memset(&data, 0, sizeof(data));
	(void)memset(&group_param, 0, sizeof(group_param));
	(void)memset(&pair_params, 0, sizeof(pair_params));

	ret = srv_store_foreach_server(foreach_unicast_group_populate, &data);
	if (ret < 0) {
		LOG_ERR("Failed to populate unicast group stream params: %d", ret);
		return ret;
	}

	int stream_iterator = 0;

	/* Pair TX and RX from same server.
	 * We pair in the order of sink to source because the sink stream will
	 * always be created before the source stream
	 */
	for (int i = 0; i < data.sink_iterator; i++) {
		pair_params[i].tx_param = &data.sink_stream_params[i];

		/* Search streams for a matching source */
		bool source_found = false;
		struct server_store *sink_server = NULL;

		ret = srv_store_from_stream_get(&data.sink_stream_params[i].stream->bap_stream,
						&sink_server);
		if (ret < 0) {
			LOG_ERR("Failed to get server from sink stream %p: %d",
				&data.sink_stream_params[i].stream->bap_stream, ret);
			return ret;
		}

		for (int j = stream_iterator; j < data.source_iterator; j++) {
			/* Check if the source stream belongs to the same device */
			struct server_store *source_server = NULL;

			ret = srv_store_from_stream_get(
				&data.source_stream_params[j].stream->bap_stream, &source_server);
			if (ret < 0) {
				LOG_ERR("Failed to get server from source stream %p: %d",
					&data.source_stream_params[j].stream->bap_stream, ret);
				return ret;
			}

			if (sink_server == source_server) {
				pair_params[i].rx_param = &data.source_stream_params[j];
				source_found = true;
				stream_iterator++;
				break;
			}
		}

		if (!source_found) {
			LOG_DBG("Setting RX param for sink EP %d to NULL", i);
			pair_params[i].rx_param = NULL;
			stream_iterator++;
		}
	}

	/* Check if there are unpaired source streams, if so; add them */
	for (int i = 0; i < data.source_iterator; i++) {
		/* Check if the source has already been added */
		bool source_already_added = false;

		for (int j = 0; j < stream_iterator; j++) {
			if (pair_params[j].rx_param == &data.source_stream_params[i]) {
				source_already_added = true;
				break;
			}
		}

		if (source_already_added) {
			LOG_DBG("Source EP %d already added, skipping", i);
			continue;
		}

		LOG_DBG("Adding unpaired source EP %d", i);
		if (stream_iterator >= ARRAY_SIZE(pair_params)) {
			LOG_ERR("Too many stream pairs for unicast group");
			return -ENOMEM;
		}

		pair_params[stream_iterator].tx_param = NULL;
		pair_params[stream_iterator].rx_param = &data.source_stream_params[i];
		stream_iterator++;
	}

	group_param.params = pair_params;
	group_param.params_count = stream_iterator;

	if (group_param.params_count == 0) {
		LOG_ERR("No valid streams to create a unicast group");
		return -ENODEV;
	}

	if (IS_ENABLED(CONFIG_NRF_AUDIO_BT_PACKING_INTERLEAVED)) {
		group_param.packing = BT_ISO_PACKING_INTERLEAVED;
	} else {
		group_param.packing = BT_ISO_PACKING_SEQUENTIAL;
	}

	ret = bt_cap_unicast_group_create(&group_param, &unicast_group);
	if (ret != 0) {
		LOG_ERR("Failed to create unicast group: %d", ret);
	} else {
		LOG_INF("Created unicast group");
	}

	return ret;
}

/**
 * @brief	Function to check if a stream is already in the unicast group.
 *
 * @param[in] stream	Stream to check.
 * @param[in] user_data	User data, in this case a pointer to the server_store to
 *			check against.
 *
 * @retval		ITER_STOP	The stream is in the group.
 * @retval		ITER_CONTINUE	The stream is not already in the group.
 */
static bool foreach_stream_in_group_check(struct bt_cap_stream *stream, void *user_data)
{
	struct bt_cap_stream *server_stream = (struct bt_cap_stream *)user_data;

	if (stream == server_stream) {
		/* Found the stream in the group, stop iterating */
		return ITER_STOP;
	}

	return ITER_CONTINUE;
}

/**
 * @brief Check whether the server has any streams in the unicast group.
 *
 * @param[in] server	Server to check.
 * @param[in] user_data	Unused.
 *
 * @retval		ITER_CONTINUE	All eligible sink streams and the used source stream
 *				are present.
 * @retval		ITER_STOP	At least one used stream is missing from the group.
 */
static bool foreach_server_stream_in_unicast_group_check(struct server_store *server,
							 void *user_data)
{
	int ret;

	ARG_UNUSED(user_data);

	if (!server_discovery_ready(server)) {
		return ITER_CONTINUE;
	}

	/* Check that the server is connected */
	struct bt_conn_info info;

	ret = bt_conn_get_info(server->conn, &info);
	if (ret != 0) {
		LOG_ERR("Failed to get connection info for conn: %p", server->conn);
		return ITER_CONTINUE;
	}

	if (info.state != BT_CONN_STATE_CONNECTED) {
		LOG_DBG("Connection %p is not connected, skipping", server->conn);
		return ITER_CONTINUE;
	}

	/* Check each eligible sink stream against the streams in the group. */
	for (int i = 0;
	     i < MIN(server->snk.num_eps, bt_audio_get_chan_count(server->snk.locations)); i++) {
		if (!is_pd_set(server->snk.lc3_preset[i].qos.pd)) {
			continue;
		}

		/* Check whether the current sink stream is already in the group */
		ret = bt_cap_unicast_group_foreach_stream(
			unicast_group, foreach_stream_in_group_check, &server->snk.cap_streams[i]);
		if (ret == 0) {
			LOG_INF("Server %s sink stream %d (%p) not found in unicast group",
				server->name, i, &server->snk.cap_streams[i]);
			/* A stream is missing from the group, stop iterating */
			return ITER_STOP;
		} else if (ret != -ECANCELED) {
			LOG_ERR("Failed to check sink stream %d in unicast group: %d", i, ret);
			return ITER_STOP;
		}
	}

	/* Check each eligible source stream as well. */
	for (int i = 0; i < server_source_stream_count_get(server); i++) {
		if (!is_pd_set(server->src.lc3_preset[i].qos.pd)) {
			continue;
		}

		/* Check whether the current source stream is already in the group */
		ret = bt_cap_unicast_group_foreach_stream(
			unicast_group, foreach_stream_in_group_check, &server->src.cap_streams[i]);
		if (ret == 0) {
			LOG_INF("Server %s source stream %d (%p) not found in unicast group",
				server->name, i, &server->src.cap_streams[i]);
			return ITER_STOP;
		} else if (ret != -ECANCELED) {
			LOG_ERR("Failed to check source stream %d in unicast group: %d", i, ret);
			return ITER_STOP;
		}
	}

	return ITER_CONTINUE;
}

static bool is_connected(struct bt_conn const *const conn)
{
	int ret;

	/* Check if the connection is valid */
	struct bt_conn_info info;

	if (conn == NULL) {
		LOG_DBG("Connection is NULL, not connected");
		return false;
	}

	ret = bt_conn_get_info(conn, &info);
	if (ret != 0) {
		LOG_ERR("Failed to get connection info for conn %p: %d", conn, ret);
		return false;
	}

	if (info.state == BT_CONN_STATE_CONNECTED) {
		LOG_DBG("Connection %p is connected", conn);
		return true;
	}

	return false;
}

static bool foreach_add_to_start_params(struct server_store *server, void *user_data)
{
	int ret;
	struct bt_cap_unicast_audio_start_param *param = user_data;

	if (!server_discovery_ready(server)) {
		LOG_DBG("Server %s, discovery not complete, skipping", server->name);
		return ITER_CONTINUE;
	}

	if (!is_connected(server->conn)) {
		LOG_DBG("Server %s is not connected, skipping", server->name);
		return ITER_CONTINUE;
	}

	/* Check if we have valid sink endpoints to start */
	int iter_goal = MIN(server->snk.num_eps, bt_audio_get_chan_count(server->snk.locations));

	for (int i = 0; i < iter_goal; i++) {
		uint8_t state;

		/* Add existing sink streams to the start params if they are in the unicast group */
		ret = bt_cap_unicast_group_foreach_stream(
			unicast_group, foreach_stream_in_group_check, &server->snk.cap_streams[i]);
		if (ret == 0) {
			/* Stream was not found in the unicast group */
			continue;
		}
		if (ret != -ECANCELED) {
			LOG_ERR("Failed to check sink stream %d in unicast group: %d", i, ret);
			return ITER_STOP;
		}

		ret = le_audio_ep_state_get(server->snk.eps[i], &state);
		if (ret != 0) {
			LOG_ERR("Failed to get sink endpoint state: %d", ret);
			return ITER_STOP;
		}
		if (state == BT_BAP_EP_STATE_STREAMING) {
			LOG_DBG("Sink endpoint is already streaming, skipping start");
			continue;
		}

		param->stream_params[param->count].member.member = server->conn;
		param->stream_params[param->count].stream = &server->snk.cap_streams[i];
		param->stream_params[param->count].ep = server->snk.eps[i];
		param->stream_params[param->count].codec_cfg = &server->snk.lc3_preset[i].codec_cfg;
		param->count++;
	}

	/* Check if we have valid source endpoints to start */
	iter_goal = MIN(server->src.num_eps, bt_audio_get_chan_count(server->src.locations));

	for (int i = 0; i < iter_goal; i++) {
		uint8_t state;

		/* Add existing src streams to the start params if they are in the unicast group */
		ret = bt_cap_unicast_group_foreach_stream(
			unicast_group, foreach_stream_in_group_check, &server->src.cap_streams[i]);
		if (ret == 0) {
			/* Stream was not found in the unicast group */
			continue;
		}
		if (ret != -ECANCELED) {
			LOG_ERR("Failed to check source stream %d in unicast group: %d", i, ret);
			return ITER_STOP;
		}

		ret = le_audio_ep_state_get(server->src.eps[i], &state);
		if (ret != 0) {
			LOG_ERR("Failed to get source endpoint state: %d", ret);
			return ITER_STOP;
		}
		if (state == BT_BAP_EP_STATE_STREAMING) {
			LOG_DBG("Source endpoint is already streaming, skipping start");
			continue;
		}

		param->stream_params[param->count].member.member = server->conn;
		param->stream_params[param->count].stream = &server->src.cap_streams[i];
		param->stream_params[param->count].ep = server->src.eps[i];
		param->stream_params[param->count].codec_cfg = &server->src.lc3_preset[i].codec_cfg;
		param->count++;
	}

	return ITER_CONTINUE;
}

/**
 * @brief	Worker to start unicast streams. If a unicast group doesn't exist, it will
 *		be created. If it does exist, it will check if there is room for more streams, and
 *		if so, check if there are any connected servers that are not part of the group that
 *		can be added. If the group is full, or there are no more servers to add, it will
 *		start the streams in the unicast group.
 */
static int unicast_client_internal_start(void)
{
	int ret;

	/* Do not reuse a group marked for recreation or overwrite its pointer
	 * while it still owns streams and CIG resources.
	 */
	if (unicast_group_recreate_pending) {
		return -EBUSY;
	}

	ret = srv_store_lock(LOCK_WAIT_TIME_MS);
	if (ret < 0) {
		LOG_ERR("%s: Failed to lock server store: %d", __func__, ret);
		return ret;
	}

	/* Create a unicast group if it doesn't already exist */
	if (unicast_group == NULL) {
		LOG_DBG("Unicast group not created, creating unicast group");
		ret = unicast_group_create();
		if (ret != 0) {
			srv_store_unlock();
			return ret;
		}
		goto start_streams;
	}

	if (group_param.params_count >= CONFIG_BT_BAP_UNICAST_CLIENT_GROUP_STREAM_COUNT) {
		/* The group is as full as it can get, start the relevant streams */
		LOG_DBG("Unicast group is full, cannot add more streams");
		goto start_streams;
	}

	/* Group is created, but there is still room for more devices, check if
	 * there are any waiting to join.
	 */

	/* Check if each of the connected servers in srv_store are in the unicast_group */
	ret = srv_store_foreach_server(foreach_server_stream_in_unicast_group_check, NULL);

	if (ret == -ECANCELED) {
		srv_store_unlock();
		cap_thread_next_evt_set(CAP_ACTION_STOP_THEN_START);
		return -EAGAIN;
	}

	if (ret != 0) {
		srv_store_unlock();
		return ret;
	}

start_streams:

	/* Start all unicast_servers with valid endpoints */
	struct bt_cap_unicast_audio_start_stream_param
		cap_stream_params[2 * CONFIG_BT_BAP_UNICAST_CLIENT_GROUP_STREAM_COUNT];

	struct bt_cap_unicast_audio_start_param param;

	param.stream_params = cap_stream_params;
	param.count = 0;
	param.type = BT_CAP_SET_TYPE_AD_HOC;

	ret = srv_store_foreach_server(foreach_add_to_start_params, &param);
	if (ret != 0) {
		LOG_ERR("Failed to add streams to start params: %d", ret);
		srv_store_unlock();
		return ret;
	}

	if (param.count == 0) {
		LOG_DBG("No streams to start");
		srv_store_unlock();
		return -EIO;
	}

	ret = bt_cap_initiator_unicast_audio_start(&param);
	if (ret != 0) {
		LOG_ERR("Failed to start unicast sink audio: %d", ret);
		srv_store_unlock();
		return ret;
	}

	srv_store_unlock();
	return 0;
}

/* bt_bap_unicast_client_cb begin ----------------------------------------------------------------*/

/**
 * @brief	Callback for when a location is discovered. This function will store the location
 *		in the server_store struct for the corresponding connection and direction.
 *
 * @note	If both front left and front right channel locations are set, the device is
 *		considered a stereo device, and the location will be set to front left and
 *		front right. If only one of the channels are set, the location will be set to
 *		front left or front right accordingly. If the location is not supported, a
 *		warning will be logged and the LE_AUDIO_EVT_NO_VALID_CFG event will be
 *		published.
 *
 * @param[in]	conn	Connection pointer to the unicast_server where the location was discovered.
 * @param[in]	dir	Direction of the location (sink or source).
 * @param[in]	loc	Discovered location.
 */
static void bap_location_cb(struct bt_conn *conn, enum bt_audio_dir dir, enum bt_audio_location loc)
{
	int ret;
	struct server_store *server = NULL;

	LOG_DBG("CB BAP location discovered for conn %p dir %s loc %s", conn,
		bt_audio_dir_to_str(dir), bt_audio_location_bit_to_str(loc));

	ret = srv_store_lock(LOCK_WAIT_TIME_MS);
	if (ret < 0) {
		LOG_ERR("%s: Failed to lock server store: %d", __func__, ret);
		return;
	}

	ret = srv_store_from_conn_get(conn, &server);
	if (ret != 0) {
		LOG_ERR("%s: Unknown connection, should not reach here", __func__);
		srv_store_unlock();
		return;
	}

	if (loc & BT_AUDIO_LOCATION_FRONT_LEFT && loc & BT_AUDIO_LOCATION_FRONT_RIGHT &&
	    dir == BT_AUDIO_DIR_SINK) {
		LOG_INF("Both front left and right channel locations are set, stereo device found");

		ret = srv_store_location_set(
			conn, dir, BT_AUDIO_LOCATION_FRONT_LEFT | BT_AUDIO_LOCATION_FRONT_RIGHT);
		if (ret != 0) {
			LOG_ERR("Failed to set location for conn %p, dir %s, loc %s: %d", conn,
				bt_audio_dir_to_str(dir), bt_audio_location_bit_to_str(loc), ret);
			srv_store_unlock();
			return;
		}

		server->name = "STEREO";
		srv_store_unlock();
		return;
	}

	if ((loc & BT_AUDIO_LOCATION_FRONT_LEFT) || (loc & BT_AUDIO_LOCATION_BACK_LEFT) ||
	    (loc & BT_AUDIO_LOCATION_FRONT_LEFT_OF_CENTER) || (loc & BT_AUDIO_LOCATION_SIDE_LEFT) ||
	    (loc & BT_AUDIO_LOCATION_TOP_FRONT_LEFT) || (loc & BT_AUDIO_LOCATION_TOP_BACK_LEFT) ||
	    (loc & BT_AUDIO_LOCATION_TOP_SIDE_LEFT) ||
	    (loc & BT_AUDIO_LOCATION_BOTTOM_FRONT_LEFT) ||
	    (loc & BT_AUDIO_LOCATION_FRONT_LEFT_WIDE) || (loc & BT_AUDIO_LOCATION_LEFT_SURROUND) ||
	    (loc == BT_AUDIO_LOCATION_MONO_AUDIO)) {
		ret = srv_store_location_set(conn, dir, BT_AUDIO_LOCATION_FRONT_LEFT);
		if (ret != 0) {
			LOG_ERR("Failed to set location for conn %p, dir %s, loc %s: %d", conn,
				bt_audio_dir_to_str(dir), bt_audio_location_bit_to_str(loc), ret);
			srv_store_unlock();
			return;
		}

		server->name = "LEFT";

	} else if ((loc & BT_AUDIO_LOCATION_FRONT_RIGHT) || (loc & BT_AUDIO_LOCATION_BACK_RIGHT) ||
		   (loc & BT_AUDIO_LOCATION_FRONT_RIGHT_OF_CENTER) ||
		   (loc & BT_AUDIO_LOCATION_SIDE_RIGHT) ||
		   (loc & BT_AUDIO_LOCATION_TOP_FRONT_RIGHT) ||
		   (loc & BT_AUDIO_LOCATION_TOP_BACK_RIGHT) ||
		   (loc & BT_AUDIO_LOCATION_TOP_SIDE_RIGHT) ||
		   (loc & BT_AUDIO_LOCATION_BOTTOM_FRONT_RIGHT) ||
		   (loc & BT_AUDIO_LOCATION_FRONT_RIGHT_WIDE) ||
		   (loc & BT_AUDIO_LOCATION_RIGHT_SURROUND)) {
		ret = srv_store_location_set(conn, dir, BT_AUDIO_LOCATION_FRONT_RIGHT);
		if (ret != 0) {
			LOG_ERR("Failed to set location for conn %p, dir %s, loc %s: %d", conn,
				bt_audio_dir_to_str(dir), bt_audio_location_bit_to_str(loc), ret);
			srv_store_unlock();
			return;
		}

		server->name = "RIGHT";

	} else {
		LOG_WRN("Channel location not supported: %s", bt_audio_location_bit_to_str(loc));
		le_audio_event_publish(LE_AUDIO_EVT_NO_VALID_CFG, conn, NULL, dir);
	}

	srv_store_unlock();
}

/**
 * @brief	Callback for when available contexts are discovered. This function will store the
 *		available contexts in the server_store struct for the corresponding connection.
 *
 * @param[in]	conn	Connection pointer to the unicast_server where the available contexts
 *			was discovered.
 * @param[in]	snk_ctx	Available sink contexts.
 * @param[in]	src_ctx	Available source contexts.
 */
static void bap_available_contexts_cb(struct bt_conn *conn, enum bt_audio_context snk_ctx,
				      enum bt_audio_context src_ctx)
{
	int ret;

	LOG_DBG("CB BAP available contexts for conn %p snk ctx %d src ctx %d", conn, snk_ctx,
		src_ctx);

	ret = srv_store_lock(LOCK_WAIT_TIME_MS);
	if (ret < 0) {
		LOG_ERR("%s: Failed to lock server store: %d", __func__, ret);
		return;
	}

	ret = srv_store_avail_context_set(conn, snk_ctx, src_ctx);
	if (ret != 0) {
		LOG_ERR("Failed to set available contexts for conn %p, snk ctx %d src ctx %d: %d",
			conn, snk_ctx, src_ctx, ret);
	}

	srv_store_unlock();
}

/**
 * @brief	Callback for when a codec capability is discovered. This function will store the
 *		codec capability in the server_store struct for the corresponding connection and
 *		direction.
 *
 * @param[in]	conn	Connection pointer to the unicast_server where the codec capability was
 *			discovered.
 * @param[in]	dir	Direction of the codec capability (sink or source).
 * @param[in]	codec	Pointer to the discovered codec capability.
 */
static void bap_pac_record_cb(struct bt_conn *conn, enum bt_audio_dir dir,
			      const struct bt_audio_codec_cap *codec)
{
	int ret;

	LOG_DBG("CB BAP PAC record for conn %p, dir %d", conn, dir);

	if (codec->id != BT_HCI_CODING_FORMAT_LC3) {
		LOG_DBG("Only the LC3 codec is supported");
		return;
	}

	ret = srv_store_lock(LOCK_WAIT_TIME_MS);
	if (ret < 0) {
		LOG_ERR("%s: Failed to lock server store: %d", __func__, ret);
		return;
	}

	ret = srv_store_codec_cap_set(conn, dir, codec);
	if (ret != 0) {
		LOG_ERR("Failed to set codec capability: %d", ret);
	}

	srv_store_unlock();
}

/**
 * @brief	Callback for when an endpoint is discovered. This function will store the endpoint
 *		in the server_store struct for the corresponding connection and direction.
 *
 * @param[in]	conn	Connection pointer to the unicast_server where the endpoint was discovered.
 * @param[in]	dir	Direction of the endpoint (sink or source).
 * @param[in]	ep	Pointer to the discovered endpoint. NULL if the discovery is complete.
 */
static void bap_endpoint_cb(struct bt_conn *conn, enum bt_audio_dir dir, struct bt_bap_ep *ep)
{
	int ret;

	LOG_DBG("CB BAP endpoint discovery for conn %p, dir %d", conn, dir);

	ret = srv_store_lock(LOCK_WAIT_TIME_MS);
	if (ret < 0) {
		LOG_ERR("%s: Failed to lock server store: %d", __func__, ret);
		return;
	}

	struct server_store *server = NULL;

	ret = srv_store_from_conn_get(conn, &server);
	if (ret != 0) {
		LOG_ERR("%s: Unknown connection, should not reach here", __func__);
		srv_store_unlock();
		return;
	}

	if (ep == NULL) {
		if (dir == BT_AUDIO_DIR_SINK && server->snk.eps[0] == NULL) {
			LOG_WRN("No sink endpoints found");
		}

		if (dir == BT_AUDIO_DIR_SOURCE && server->src.eps[0] == NULL) {
			LOG_WRN("No source endpoints found");
		}

		srv_store_unlock();
		return;
	}

	if (dir == BT_AUDIO_DIR_SINK) {
		if (server->snk.num_eps >= ARRAY_SIZE(server->snk.eps)) {
			LOG_WRN("No more space (%d) for sink endpoints, increase "
				"CONFIG_BT_BAP_UNICAST_CLIENT_ASE_SNK_COUNT (%d)",
				server->snk.num_eps, ARRAY_SIZE(server->snk.eps));
			srv_store_unlock();
			return;
		}

		server->snk.eps[server->snk.num_eps] = ep;
		server->snk.num_eps++;

	} else if (dir == BT_AUDIO_DIR_SOURCE) {
		if (server->src.num_eps >= ARRAY_SIZE(server->src.eps)) {
			LOG_WRN("No more space for source endpoints, increase "
				"CONFIG_BT_BAP_UNICAST_CLIENT_ASE_SRC_COUNT");
			srv_store_unlock();
			return;
		}

		server->src.eps[server->src.num_eps] = ep;
		server->src.num_eps++;

	} else {
		LOG_WRN("Endpoint direction not recognized: %d", dir);
	}

	srv_store_unlock();
}

/**
 * @brief	Callback when sink discovery has finished. This function will also set the codec
 *		configuration to be used in the preset(s) based on the discovered codec capabilities
 *		and channel allocation.
 *
 * @note	If a stereo sink is found, the preset for both left and right channel will be set to
 *		the same preset, only differing in channel allocation.
 *
 * @param[in]	conn	Connection pointer to the unicast_server where the discovery was done.
 * @param[in]	err	Error code, 0 if successful.
 * @param[in]	server	Server pointer to the server_store struct where the discovered data will be
 *			stored.
 */
static void discover_cb_sink(struct bt_conn *conn, int err, struct server_store *server)
{
	int ret;

	if (err == BT_ATT_ERR_ATTRIBUTE_NOT_FOUND) {
		LOG_WRN("No sinks found");
		return;
	}

	if (err) {
		LOG_ERR("Discovery failed: %d", err);
		return;
	}

	uint32_t valid_sink_caps = 0;

	ret = srv_store_valid_codec_cap_check(conn, BT_AUDIO_DIR_SINK, &valid_sink_caps, NULL, 0);
	if (ret != 0) {
		LOG_ERR("Failed to check for valid codec capabilities: %d", ret);
		return;
	}

	if (!valid_sink_caps) {
		/* NOTE: The string below is used by the Nordic CI system */
		LOG_WRN("No valid codec capability found for %s sink", server->name);
		return;
	}

	/* Get the valid configuration to set for this stream and put that in the corresponding
	 * preset
	 */
	if (bt_audio_get_chan_count(server->snk.locations) == 1 && server->snk.num_eps >= 1) {
		ret = bt_audio_codec_cfg_set_val(
			&server->snk.lc3_preset[0].codec_cfg, BT_AUDIO_CODEC_CFG_CHAN_ALLOC,
			(uint8_t *)&server->snk.locations, sizeof(server->snk.locations));
		if (ret < 0) {
			LOG_ERR("Failed to set codec channel allocation: %d", ret);
			return;
		}

	} else if (bt_audio_get_chan_count(server->snk.locations) == 2 &&
		   server->snk.num_eps >= 2 &&
		   (server->snk.locations &
		    (BT_AUDIO_LOCATION_FRONT_LEFT | BT_AUDIO_LOCATION_FRONT_RIGHT)) ==
			   (BT_AUDIO_LOCATION_FRONT_LEFT | BT_AUDIO_LOCATION_FRONT_RIGHT)) {

		uint32_t left = BT_AUDIO_LOCATION_FRONT_LEFT;
		uint32_t right = BT_AUDIO_LOCATION_FRONT_RIGHT;

		LOG_INF("STEREO sink found, setting up stereo codec capabilities");
		ret = bt_audio_codec_cfg_set_val(&server->snk.lc3_preset[0].codec_cfg,
						 BT_AUDIO_CODEC_CFG_CHAN_ALLOC, (uint8_t *)&left,
						 sizeof(server->snk.locations));
		if (ret < 0) {
			LOG_ERR("Failed to set codec channel allocation: %d", ret);
			return;
		}

		/* Use the same preset for both channels */
		memcpy(&server->snk.lc3_preset[1], &server->snk.lc3_preset[0],
		       sizeof(struct bt_bap_lc3_preset));

		ret = bt_audio_codec_cfg_set_val(&server->snk.lc3_preset[1].codec_cfg,
						 BT_AUDIO_CODEC_CFG_CHAN_ALLOC, (uint8_t *)&right,
						 sizeof(server->snk.locations));
		if (ret < 0) {
			LOG_ERR("Failed to set codec channel allocation: %d", ret);
			return;
		}
	} else {
		LOG_WRN("Unsupported unicast server/headset configuration");
		LOG_WRN("Number of sink locations: %d, number of sink endpoints: %d",
			bt_audio_get_chan_count(server->snk.locations), server->snk.num_eps);

		le_audio_event_publish(LE_AUDIO_EVT_NO_VALID_CFG, conn, NULL, BT_AUDIO_DIR_SINK);

		return;
	}
}

/**
 * @brief	Callback when source discovery has finished. This function will also set the codec
 *		configuration to be used in the preset(s) based on the discovered codec capabilities
 *		and channel allocation.
 *
 * @param[in]	conn	Connection pointer to the unicast_server where the discovery was done.
 * @param[in]	err	Error code, 0 if successful.
 * @param[in]	server	Server pointer to the server_store struct where the discovered data will be
 *			stored.
 */
static void discover_cb_source(struct bt_conn *conn, int err, struct server_store *server)
{
	int ret;

	if (err == BT_ATT_ERR_ATTRIBUTE_NOT_FOUND) {
		LOG_WRN("No sources found");
		return;
	}

	if (err) {
		LOG_ERR("Discovery failed: %d", err);
		return;
	}

	uint32_t valid_source_caps = 0;

	ret = srv_store_valid_codec_cap_check(conn, BT_AUDIO_DIR_SOURCE, &valid_source_caps, NULL,
					      0);
	if (ret != 0) {
		LOG_ERR("Failed to check for valid codec capabilities: %d", ret);
		return;
	}

	if (!valid_source_caps) {
		LOG_WRN("No valid codec capability found for %s source", server->name);
		return;
	}

	ret = bt_audio_codec_cfg_set_val(
		&server->src.lc3_preset[0].codec_cfg, BT_AUDIO_CODEC_CFG_CHAN_ALLOC,
		(uint8_t *)&server->src.locations, sizeof(server->src.locations));
	if (ret < 0) {
		LOG_ERR("Failed to set codec channel allocation: %d", ret);
		return;
	}
}

static void bap_discover_cb(struct bt_conn *conn, int err, enum bt_audio_dir dir)
{
	int ret;

	if (err == BT_ATT_ERR_ATTRIBUTE_NOT_FOUND) {
		/* Will happen if e.g. the server does not have a source */
		LOG_DBG("CB BAP discover attribute not found for conn: %p", conn);
	} else if (err != 0) {
		LOG_ERR("CB BAP discover for conn %p, dir %d, err %d", conn, dir, err);
	} else {
		LOG_DBG("CB BAP discover for conn %p, dir %d", conn, dir);
	}

	ret = srv_store_lock(LOCK_WAIT_TIME_MS);
	if (ret < 0) {
		LOG_ERR("%s: Failed to lock server store: %d", __func__, ret);
		return;
	}

	struct server_store *server = NULL;

	ret = srv_store_from_conn_get(conn, &server);
	if (ret != 0) {
		LOG_ERR("%s: Unknown connection, should not reach here", __func__);
		srv_store_unlock();
		return;
	}

	if (dir == BT_AUDIO_DIR_SINK) {
		if (err == 0 || err == BT_ATT_ERR_ATTRIBUTE_NOT_FOUND) {
			server->snk.discovery_state = DISCOVERY_STATE_COMPLETED;
		} else {
			server->snk.discovery_state = DISCOVERY_STATE_FAILED;
		}
		discover_cb_sink(conn, err, server);
	} else if (dir == BT_AUDIO_DIR_SOURCE) {
		if (err == 0 || err == BT_ATT_ERR_ATTRIBUTE_NOT_FOUND) {
			server->src.discovery_state = DISCOVERY_STATE_COMPLETED;
		} else {
			server->src.discovery_state = DISCOVERY_STATE_FAILED;
		}
		discover_cb_source(conn, err, server);
	} else {
		LOG_ERR("%s: Unknown direction: %d", __func__, dir);
		srv_store_unlock();
		return;
	}

	if (err != 0 && err != BT_ATT_ERR_ATTRIBUTE_NOT_FOUND) {
		if (server->src.discovery_state == DISCOVERY_STATE_PENDING) {
			/* Sink discovery failed, so the queued source discovery was never
			 * started. Clear its pending state; the sink remains FAILED.
			 */
			server->src.discovery_state = DISCOVERY_STATE_NONE;
		}
		srv_store_unlock();
		le_audio_event_publish(LE_AUDIO_EVT_NO_VALID_CFG, conn, NULL, dir);
		return;
	}

	if (server->src.discovery_state == DISCOVERY_STATE_PENDING) {
		ret = bt_bap_unicast_client_discover(conn, BT_AUDIO_DIR_SOURCE);
		if (ret != 0) {
			LOG_WRN("Failed to start source discovery: %d", ret);
			server->src.discovery_state = DISCOVERY_STATE_FAILED;
			srv_store_unlock();
			/* Source discovery was not started, so no completion callback will
			 * finish the requested bidirectional setup. Keep the direction FAILED
			 * until disconnect cleanup resets its state to NONE.
			 * Report this setup failure to the application, whose NO_VALID_CFG
			 * handler disconnects the headset and allows disconnect cleanup to
			 * discard partial discovery data. Do not publish DISCOVERY_COMPLETE
			 * or request START here: that would silently accept a sink-only setup.
			 * Publish after unlocking so disconnect handling can access the store.
			 */
			le_audio_event_publish(LE_AUDIO_EVT_NO_VALID_CFG, conn, NULL,
					       BT_AUDIO_DIR_SOURCE);
			return;
		}

		srv_store_unlock();
		return;
	}

	le_audio_event_publish(LE_AUDIO_EVT_DISCOVERY_COMPLETE, conn, NULL, dir);

	srv_store_unlock();

	if (!in_playing_state) {
		/* Since we are not in a playing state we return before starting the new streams */
		return;
	}

	cap_thread_next_evt_set(CAP_ACTION_START);
}

static struct bt_bap_unicast_client_cb unicast_client_cbs = {
	.location = bap_location_cb,
	.available_contexts = bap_available_contexts_cb,
	.pac_record = bap_pac_record_cb,
	.endpoint = bap_endpoint_cb,
	.discover = bap_discover_cb,
};

/* bt_bap_unicast_client_cb end ------------------------------------------------------------------*/

/* bt_bap_stream_ops begin -----------------------------------------------------------------------*/

struct qos_settings_by_dir {
	uint32_t pres_dly_us;
	uint32_t transport_latency_ms;
	uint8_t framing;
};

struct qos_settings_write {
	struct qos_settings_by_dir snk;
	struct qos_settings_by_dir src;
};

/* Set common parameters for all existing streams */
static bool foreach_common_params_existing_streams_set(struct bt_cap_stream *stream,
						       void *user_data)
{
	int ret;
	struct qos_settings_write *qos_write = (struct qos_settings_write *)user_data;

	struct server_store *server = NULL;
	enum bt_audio_dir dir;

	ret = le_audio_stream_dir_get(&stream->bap_stream);
	if (ret < 0) {
		/* This stream is not yet configured */
		LOG_DBG("Failed to get dir of stream %p", (void *)&stream->bap_stream);
		return ITER_CONTINUE;
	}

	dir = (enum bt_audio_dir)ret;

	ret = srv_store_from_stream_get(&stream->bap_stream, &server);
	if (ret) {
		LOG_ERR("Srv store from stream get failed: %d", ret);
		return ITER_STOP;
	}

	switch (dir) {
	case BT_AUDIO_DIR_SINK:
		LOG_DBG("Setting common QoS params for existing sink stream %p, PD %d",
			(void *)&stream->bap_stream, qos_write->snk.pres_dly_us);

		for (int i = 0; i < CONFIG_BT_BAP_UNICAST_CLIENT_ASE_SNK_COUNT; i++) {
			server->snk.lc3_preset[i].qos.pd = qos_write->snk.pres_dly_us;
			/* TODO: Set framing and latency
			 * server->snk.lc3_preset[i].qos.framing = qos_write->snk.framing;
			 * server->snk.lc3_preset[i].qos.latency =
			 * qos_write->snk.transport_latency_ms;
			 */
		}
		break;
	case BT_AUDIO_DIR_SOURCE:
		LOG_DBG("Setting common QoS params for existing source stream %p, PD %d",
			(void *)&stream->bap_stream, qos_write->src.pres_dly_us);

		for (int i = 0; i < CONFIG_BT_BAP_UNICAST_CLIENT_ASE_SRC_COUNT; i++) {
			server->src.lc3_preset[i].qos.pd = qos_write->src.pres_dly_us;
			/* TODO: Set framing and latency
			 * server->src.lc3_preset[i].qos.framing = qos_write->src.framing;
			 * server->src.lc3_preset[i].qos.latency =
			 * qos_write->src.transport_latency_ms;
			 */
		}
		break;
	default:
		LOG_ERR("Unknown direction: %d", dir);
		break;
	}

	return ITER_CONTINUE;
}

static void bap_stream_codec_configured_cb(struct bt_bap_stream *stream,
					   const struct bt_bap_qos_cfg_pref *server_pref)
{
	LOG_DBG("CB BAP stream %p codec configured", stream);

	/* This can be optimized, get this once for all streams in each dir
	 */

	enum bt_audio_dir dir;

	dir = le_audio_stream_dir_get(stream);
	if (dir <= 0) {
		LOG_ERR("Failed to get dir of stream %p", stream);
		return;
	}

	/* NOTE: The string below is used by the Nordic CI system */
	LOG_INF("Stream %p configured. Dir: %s", stream,
		(dir == BT_AUDIO_DIR_SINK) ? "sink" : "source");

	le_audio_event_publish(LE_AUDIO_EVT_CONFIG_RECEIVED, stream->conn, stream, dir);
}

static void bap_stream_qos_configured_cb(struct bt_bap_stream *stream)
{
	LOG_DBG("CB BAP stream %p QoS configured", stream);
}

static void bap_stream_enabled_cb(struct bt_bap_stream *stream)
{
	LOG_DBG("CB BAP stream %p enabled", stream);
}

static void bap_stream_metadata_updated_cb(struct bt_bap_stream *stream)
{
	LOG_DBG("CB BAP stream %p metadata updated", stream);
}

static void bap_stream_disabled_cb(struct bt_bap_stream *stream)
{
	LOG_DBG("CB BAP stream %p disabled", stream);
}

static void bap_stream_released_cb(struct bt_bap_stream *stream)
{
	LOG_DBG("CB BAP stream %p released", stream);
}

static void bap_stream_started_cb(struct bt_bap_stream *stream)
{
	int ret;
	enum bt_audio_dir dir;

	LOG_DBG("CB BAP stream %p started", stream);

	dir = le_audio_stream_dir_get(stream);
	if (dir <= 0) {
		LOG_ERR("Failed to get dir of stream %p", stream);
		return;
	}

	struct stream_index idx = {0};

	ret = stream_idx_get(stream, &idx);
	if (ret != 0) {
		LOG_ERR("Failed to get stream index: %d", ret);
		return;
	}

	if (IS_ENABLED(CONFIG_BT_AUDIO_TX)) {
		ret = bt_le_audio_tx_stream_started(bt_le_audio_tx, idx);
		if (ret != 0) {
			LOG_ERR("Failed to mark TX stream started: %d", ret);
			return;
		}
	}

	/* NOTE: The string below is used by the Nordic CI system */
	LOG_INF("Stream %p started, idx: %d %d %d", stream, idx.lvl1, idx.lvl2, idx.lvl3);

	/* TODO: This call may be moved to the CAP layer (OCT-3885) */
	le_audio_event_publish(LE_AUDIO_EVT_STREAMING, stream->conn, stream, dir);
}

static void bap_stream_stopped_cb(struct bt_bap_stream *stream, uint8_t reason)
{
	int ret;

	LOG_DBG("CB BAP stream %p stopped. Reason 0x%02X", stream, reason);

	/* NOTE: The string below is used by the Nordic CI system */
	LOG_INF("Stream %p stopped. Reason %d", stream, reason);

	ret = srv_store_lock(LOCK_WAIT_TIME_MS);
	if (ret < 0) {
		LOG_ERR("%s: Failed to lock server store: %d", __func__, ret);
		return;
	}

	/* Check if the other streams are streaming, send event if not */
	int snk_count = srv_store_all_ep_state_count(BT_BAP_EP_STATE_STREAMING, BT_AUDIO_DIR_SINK);
	int src_count =
		srv_store_all_ep_state_count(BT_BAP_EP_STATE_STREAMING, BT_AUDIO_DIR_SOURCE);

	if (snk_count < 0 || src_count < 0) {
		LOG_ERR("Failed to get streaming count: snk %d, src %d", snk_count, src_count);
		srv_store_unlock();
		return;
	}

	if (snk_count > 0 || src_count > 0) {
		LOG_DBG("Other streams are still streaming, not publishing NOT_STREAMING event");
		srv_store_unlock();
		return;
	}

	srv_store_unlock();

	enum bt_audio_dir dir = 0;

	dir = le_audio_stream_dir_get(stream);
	if (dir <= 0) {
		LOG_ERR("Failed to get dir of stream %p", stream);
		return;
	}

	le_audio_event_publish(LE_AUDIO_EVT_NOT_STREAMING, stream->conn, stream, dir);
}

#if (CONFIG_BT_AUDIO_RX)
static void bap_stream_recv_cb(struct bt_bap_stream *stream, const struct bt_iso_recv_info *info,
			       struct net_buf *audio_frame)
{
	int ret;
	struct audio_metadata meta;

	if (receive_cb == NULL) {
		LOG_ERR("The RX callback has not been set");
		return;
	}

	ret = le_audio_metadata_populate(&meta, stream, info, audio_frame);
	if (ret != 0) {
		LOG_ERR("Failed to populate meta data: %d", ret);
		return;
	}

	struct stream_index idx;

	ret = stream_idx_get(stream, &idx);
	if (ret != 0) {
		LOG_ERR("Failed to get stream index: %d", ret);
		return;
	}

	receive_cb(audio_frame, &meta, idx.lvl3);
}
#endif /* (CONFIG_BT_AUDIO_RX) */

#if (CONFIG_BT_AUDIO_TX)
static void bap_stream_sent_cb(struct bt_bap_stream *stream)
{
	int ret;
	struct stream_index idx;
	uint8_t state;

	ret = le_audio_ep_state_get(stream->ep, &state);
	if (ret != 0) {
		LOG_ERR("Failed to get endpoint state: %d", ret);
		return;
	}

	if (state == BT_BAP_EP_STATE_STREAMING) {
		ret = stream_idx_get(stream, &idx);
		if (ret != 0) {
			LOG_ERR("Failed to get stream index: %d", ret);
			return;
		}
		ret = bt_le_audio_tx_stream_sent(bt_le_audio_tx, idx);
		if (ret != 0) {
			LOG_ERR("Failed to mark TX stream sent: %d", ret);
			return;
		}
	} else {
		LOG_WRN("Not in streaming state: %d", state);
	}
}
#endif /* CONFIG_BT_AUDIO_TX */

static void bap_stream_connected_cb(struct bt_bap_stream *stream)
{
	LOG_DBG("CB BAP stream %p connected", stream);
}

static void bap_stream_disconnected_cb(struct bt_bap_stream *stream, uint8_t reason)
{
	LOG_DBG("CB BAP stream %p disconnected. Reason 0x%02X", stream, reason);
}

static struct bt_bap_stream_ops stream_ops = {
	.codec_configured = bap_stream_codec_configured_cb,
	.qos_configured = bap_stream_qos_configured_cb,
	.enabled = bap_stream_enabled_cb,
	.metadata_updated = bap_stream_metadata_updated_cb,
	.disabled = bap_stream_disabled_cb,
	.released = bap_stream_released_cb,
	.started = bap_stream_started_cb,
	.stopped = bap_stream_stopped_cb,
#if (CONFIG_BT_AUDIO_RX)
	.recv = bap_stream_recv_cb,
#endif /* (CONFIG_BT_AUDIO_RX) */
#if (CONFIG_BT_AUDIO_TX)
	.sent = bap_stream_sent_cb,
#endif /* (CONFIG_BT_AUDIO_TX) */
	.connected = bap_stream_connected_cb,
	.disconnected = bap_stream_disconnected_cb,
};

/* bt_bap_stream_ops end -------------------------------------------------------------------------*/

/* bt_cap_initiator_cb begin ---------------------------------------------------------------------*/

static void cap_discovery_complete_cb(struct bt_conn *conn, int err,
				      const struct bt_csip_set_coordinator_set_member *member,
				      const struct bt_csip_set_coordinator_csis_inst *csis_inst)
{
	int ret;
	struct le_audio_msg msg;
	struct server_store *server = NULL;

	if (err != 0) {
		LOG_ERR("CB CAP discovery complete for conn: %p, err: %d", conn, err);
	} else {
		LOG_DBG("CB CAP discovery complete for conn: %p", conn);
	}

	ret = srv_store_lock(LOCK_WAIT_TIME_MS);
	if (ret < 0) {
		LOG_ERR("%s: Failed to lock server store: %d", __func__, ret);
		return;
	}

	ret = srv_store_from_conn_get(conn, &server);
	if (ret != 0) {
		LOG_ERR("%s: Unknown connection, should not reach here", __func__);
		srv_store_unlock();
		return;
	}

	if (err) {
		LOG_WRN("Got err: %d from conn: %p", err, conn);
		msg.set_size = 0;
		msg.sirk = NULL;
	} else if (csis_inst == NULL) {
		LOG_WRN("csis_inst is NULL from conn: %p", conn);
		msg.set_size = 0;
		msg.sirk = NULL;
	} else {
		LOG_DBG("\tErr: %d, set_size: %d", err, csis_inst->info.set_size);
		LOG_HEXDUMP_DBG(csis_inst->info.sirk, BT_CSIP_SIRK_SIZE, "\tSIRK:");
		server->member = member;
		msg.set_size = csis_inst->info.set_size;
		msg.sirk = csis_inst->info.sirk;
	}

	msg.event = LE_AUDIO_EVT_COORD_SET_DISCOVERED;
	msg.conn = conn;

	ret = zbus_chan_pub(&le_audio_chan, &msg, LE_AUDIO_ZBUS_EVENT_WAIT_TIME);
	if (ret != 0) {
		LOG_ERR("Failed to publish LE Audio event: %d", ret);
	}

	srv_store_unlock();
}

static void cap_start_complete_cb(int err, struct bt_conn *conn)
{
	if (err != 0) {
		LOG_ERR("CB CAP start complete for conn: %p, err: %d", conn, err);
	} else {
		LOG_DBG("CB CAP start complete for conn: %p", conn);
		in_playing_state = true;
	}

	/* Must always release the semaphore, even on error/cancel, or the CAP state
	 * machine thread deadlocks waiting for this procedure to complete.
	 */
	cap_thread_mark_action_complete(err);
}

static void cap_start_codec_configured_cb(void)
{
	LOG_INF("CB CAP codec configured");

	int ret;
	uint32_t new_pres_dly_snk_us = BT_BAP_PD_UNSET;
	uint32_t new_pres_dly_src_us = BT_BAP_PD_UNSET;
	bool group_reconfigure_needed_due_to_src_pd = false;
	bool group_reconfigure_needed_due_to_snk_pd = false;
	bool group_reconfigure_needed = false;

	/* The group is always created at the start, so we must have group here */
	__ASSERT(unicast_group != NULL, "Unicast group is NULL");

	ret = srv_store_lock(LOCK_WAIT_TIME_MS);
	if (ret < 0) {
		LOG_ERR("%s: Failed to lock server store: %d", __func__, ret);
		return;
	}

	/* All streams have been codec configured. Hence, we need to check
	 * both directions here.
	 */
	struct bt_bap_unicast_group_info bap_info;

	ret = group_info_get(unicast_group, &bap_info);
	if (ret != 0) {
		LOG_ERR("Failed to get group info: %d", ret);
		srv_store_unlock();
		return;
	}

	ret = srv_store_pres_dly_by_dir_find(BT_AUDIO_DIR_SINK, unicast_group, &new_pres_dly_snk_us,
					     &group_reconfigure_needed_due_to_snk_pd);
	if (ret != 0 && ret != -ENODATA) {
		LOG_ERR("Failed to find presentation delay for sink direction: %d", ret);
		srv_store_unlock();
		return;
	}

	ret = srv_store_pres_dly_by_dir_find(BT_AUDIO_DIR_SOURCE, unicast_group,
					     &new_pres_dly_src_us,
					     &group_reconfigure_needed_due_to_src_pd);
	if (ret != 0 && ret != -ENODATA) {
		LOG_ERR("Failed to find presentation delay for source direction: %d", ret);
		srv_store_unlock();
		return;
	}

	group_reconfigure_needed =
		group_reconfigure_needed_due_to_snk_pd || group_reconfigure_needed_due_to_src_pd;

	if (group_reconfigure_needed) {
		struct qos_settings_write qos_write;

		qos_write.snk.pres_dly_us = new_pres_dly_snk_us;
		qos_write.src.pres_dly_us = new_pres_dly_src_us;

		/* Need to update all streams with the new presentation delay in this direction */
		ret = bt_cap_unicast_group_foreach_stream(
			unicast_group, foreach_common_params_existing_streams_set,
			(void *)&qos_write);
		if (ret) {
			LOG_ERR("Failed to update presentation delay for unicast group: %d", ret);
			srv_store_unlock();
			return;
		}

		/* If the group has been connected we need to cancel and restart */
		if (bap_info.has_been_connected) {
			LOG_DBG("Recreating unicast group as it has been connected");
			/* Create the unicast group anew. This will happen when all streams have
			 * been released
			 */
			unicast_group_recreate_pending = true;
			srv_store_unlock();

			ret = bt_cap_initiator_unicast_audio_cancel();
			if (ret != 0 && ret != -EALREADY) {
				LOG_ERR("Failed to cancel unicast audio: %d", ret);
			}

			cap_thread_next_evt_set(CAP_ACTION_STOP_THEN_START);
			return;
		}

		LOG_DBG("Reconfiguring unicast group as it has not been connected yet");

		ret = bt_cap_unicast_group_reconfig(unicast_group, &group_param);
		if (ret) {
			LOG_ERR("Failed to reconfigure unicast group: %d", ret);
		}

		srv_store_unlock();
		return;
	}

	srv_store_unlock();

	ret = le_audio_print_unicast_group(unicast_group);
	if (ret != 0) {
		LOG_ERR("Failed to print unicast group info: %d", ret);
	}
}

static void cap_start_qos_configured_cb(void)
{
	int ret;

	LOG_INF("CB CAP QoS configured");

	ret = le_audio_print_unicast_group(unicast_group);
	if (ret != 0) {
		LOG_ERR("Failed to print unicast group info: %d", ret);
	}
}

static void cap_update_complete_cb(int err, struct bt_conn *conn)
{
	if (err != 0) {
		LOG_ERR("CB CAP update complete for conn: %p, err: %d", conn, err);
		return;
	}

	LOG_DBG("CB CAP update complete for conn: %p", conn);
}

static void cap_stop_complete_cb(int err, struct bt_conn *conn)
{
	int ret;

	if (err != 0) {
		LOG_ERR("CB CAP stop complete for conn: %p, err: %d", conn, err);
		cap_thread_mark_action_complete(err);
		return;
	}

	LOG_DBG("CB CAP stop complete for conn: %p", conn);

	if (unicast_group_recreate_pending && unicast_group != NULL) {
		ret = bt_cap_unicast_group_delete(unicast_group);
		if (ret != 0) {
			LOG_ERR("Failed to delete unicast group: %d", ret);
			cap_thread_mark_action_complete(ret);
			return;
		}

		unicast_group = NULL;
		unicast_group_recreate_pending = false;
	} else {
		in_playing_state = false;
	}

	cap_thread_mark_action_complete(0);
}

static void cap_stop_released_cb(void)
{
	LOG_DBG("CB CAP stop released");
}

static struct bt_cap_initiator_cb cap_cbs = {
	.unicast_discovery_complete = cap_discovery_complete_cb,
	.unicast_start_complete = cap_start_complete_cb,
	.unicast_start_codec_configured = cap_start_codec_configured_cb,
	.unicast_start_qos_configured = cap_start_qos_configured_cb,
	.unicast_update_complete = cap_update_complete_cb,
	.unicast_stop_complete = cap_stop_complete_cb,
	.unicast_stop_released = cap_stop_released_cb,
};

/* bt_cap_initiator_cb end -----------------------------------------------------------------------*/

struct first_source_params {
	enum bt_audio_location *locations;
	int ret;
};

static bool foreach_first_source_location_get(struct bt_cap_stream *stream, void *user_data)
{
	int ret;
	enum bt_audio_dir dir;
	struct stream_index idx;

	if (stream == NULL || user_data == NULL) {
		LOG_ERR("Invalid parameters");
		return ITER_CONTINUE;
	}

	struct first_source_params *params = (struct first_source_params *)user_data;

	ret = le_audio_stream_dir_get(&stream->bap_stream);
	if (ret < 0) {
		/* A released sink has no endpoint, continue searching */
		LOG_DBG("Could not get stream direction: %d", ret);
		return ITER_CONTINUE;
	}
	dir = (enum bt_audio_dir)ret;

	ret = stream_idx_get(&stream->bap_stream, &idx);
	if (ret != 0) {
		LOG_ERR("Failed to get stream index: %d", ret);
		params->ret = ret;
		return ITER_STOP;
	}

	if ((dir != BT_AUDIO_DIR_SOURCE) || (idx.lvl1 != 0) || (idx.lvl2 != 0) || (idx.lvl3 != 0)) {
		/* Not the first source stream, continue searching */
		return ITER_CONTINUE;
	}

	ret = bt_audio_codec_cfg_get_chan_allocation(stream->bap_stream.codec_cfg,
						     params->locations, false);
	if (ret != 0) {
		LOG_WRN("Failed to get channel allocation");
		params->ret = ret;
		return ITER_STOP;
	}

	/* Found the first source stream, stop iterating */
	return ITER_STOP;
}

int le_audio_concurrent_sync_num_get(uint8_t *num_streams, enum bt_audio_location *locations)
{
	int ret;

	if (num_streams == NULL || locations == NULL) {
		return -EINVAL;
	}

	/* Only one stream supported at the moment */
	*num_streams = 1;
	/* Get location of source stream with idx 0.0.0 */
	struct first_source_params params = {
		.locations = locations,
		.ret = 0,
	};

	ret = bt_cap_unicast_group_foreach_stream(unicast_group, foreach_first_source_location_get,
						  &params);

	if (params.ret != 0) {
		LOG_ERR("Failed to get source location: %d", params.ret);
		return params.ret;
	}

	if (ret != -ECANCELED) {
		LOG_ERR("Failed to get source location: %d", ret);
		return ret;
	}

	return 0;
}

int unicast_client_is_streaming(bool *is_streaming)
{
	int ret;
	int snk_count;
	int src_count;

	if (is_streaming == NULL) {
		return -EINVAL;
	}

	ret = srv_store_lock(LOCK_WAIT_TIME_MS);
	if (ret < 0) {
		LOG_ERR("%s: Failed to lock server store: %d", __func__, ret);
		return -EINVAL;
	}

	snk_count = srv_store_all_ep_state_count(BT_BAP_EP_STATE_STREAMING, BT_AUDIO_DIR_SINK);
	src_count = srv_store_all_ep_state_count(BT_BAP_EP_STATE_STREAMING, BT_AUDIO_DIR_SOURCE);

	srv_store_unlock();

	if (snk_count < 0 || src_count < 0) {
		LOG_ERR("Failed to get streaming count: snk %d, src %d", snk_count, src_count);
		return -EACCES;
	}

	*is_streaming = (snk_count > 0 || src_count > 0);

	return 0;
}

int unicast_client_config_get(struct bt_bap_stream *stream, uint32_t *bitrate,
			      uint32_t *sampling_rate_hz)
{
	int ret;

	if (stream == NULL) {
		LOG_ERR("No valid stream pointer received");
		return -EINVAL;
	}

	if (bitrate == NULL && sampling_rate_hz == NULL) {
		LOG_ERR("No valid pointers received");
		return -ENXIO;
	}

	if (stream->codec_cfg == NULL) {
		LOG_ERR("No codec found for the stream");
		return -ENXIO;
	}

	if (sampling_rate_hz != NULL) {
		ret = le_audio_freq_hz_get(stream->codec_cfg, sampling_rate_hz);
		if (ret != 0) {
			LOG_ERR("Invalid sampling frequency: %d", ret);
			return -ENXIO;
		}
	}

	if (bitrate != NULL) {
		ret = le_audio_bitrate_get(stream->codec_cfg, bitrate);
		if (ret != 0) {
			LOG_ERR("Unable to calculate bitrate: %d", ret);
			return -ENXIO;
		}
	}

	return 0;
}

/* Get the supported sink locations from all connected unicast servers, called once per server */
static bool foreach_sink_locations_get(struct server_store *server, void *user_data)
{
	uint32_t *locations = (uint32_t *)user_data;

	*locations |= server->snk.locations;

	return ITER_CONTINUE;
}

/* Get the supported source locations from all connected unicast servers, called once per server */
static bool foreach_source_locations_get(struct server_store *server, void *user_data)
{
	uint32_t *locations = (uint32_t *)user_data;

	*locations |= server->src.locations;

	return ITER_CONTINUE;
}

int unicast_client_locations_get(uint32_t *locations, enum bt_audio_dir dir)
{
	int ret;

	if (locations == NULL) {
		return -EINVAL;
	}

	*locations = 0;

	if (dir != BT_AUDIO_DIR_SINK && dir != BT_AUDIO_DIR_SOURCE) {
		return -EINVAL;
	}

	ret = srv_store_lock(LOCK_WAIT_TIME_MS);
	if (ret < 0) {
		LOG_ERR("%s: Failed to lock server store: %d", __func__, ret);
		return ret;
	}

	if (dir == BT_AUDIO_DIR_SINK) {
		ret = srv_store_foreach_server(foreach_sink_locations_get, locations);
		if (ret != 0) {
			LOG_ERR("Failed to get locations: %d", ret);
			srv_store_unlock();
			return ret;
		}
	} else if (dir == BT_AUDIO_DIR_SOURCE) {
		ret = srv_store_foreach_server(foreach_source_locations_get, locations);
		if (ret != 0) {
			LOG_ERR("Failed to get locations: %d", ret);
			srv_store_unlock();
			return ret;
		}
	}

	srv_store_unlock();

	return 0;
}

void unicast_client_conn_disconnected(struct bt_conn *conn)
{
	int ret;

	ret = srv_store_lock(LOCK_WAIT_TIME_MS);
	if (ret < 0) {
		LOG_ERR("%s: Failed to lock server store: %d", __func__, ret);
		return;
	}

	ret = srv_store_clear_by_conn(conn);
	if (ret != 0) {
		LOG_ERR("Failed to clear server store for conn %p: %d", conn, ret);
	}

	srv_store_unlock();
}

int unicast_client_discover(struct bt_conn *conn, enum unicast_discover_dir dir)
{
	int ret;

	if (dir != UNICAST_SERVER_SINK && dir != UNICAST_SERVER_SOURCE &&
	    dir != UNICAST_SERVER_BIDIR) {
		return -EINVAL;
	}

	ret = srv_store_lock(LOCK_WAIT_TIME_MS);
	if (ret < 0) {
		LOG_ERR("%s: Failed to lock server store: %d", __func__, ret);
		return ret;
	}

	struct server_store *server = NULL;

	ret = srv_store_from_conn_get(conn, &server);
	if (ret != 0) {
		LOG_ERR("%s: Unknown connection, should not reach here", __func__);
		srv_store_unlock();
		return ret;
	}

	if (server->snk.discovery_state == DISCOVERY_STATE_FAILED ||
	    server->src.discovery_state == DISCOVERY_STATE_FAILED) {
		srv_store_unlock();
		return -EIO;
	}

	if (server->snk.discovery_state == DISCOVERY_STATE_PENDING ||
	    server->src.discovery_state == DISCOVERY_STATE_PENDING) {
		srv_store_unlock();
		return -EINPROGRESS;
	}

	if (((dir & BT_AUDIO_DIR_SINK) &&
	     server->snk.discovery_state == DISCOVERY_STATE_COMPLETED) ||
	    ((dir & BT_AUDIO_DIR_SOURCE) &&
	     server->src.discovery_state == DISCOVERY_STATE_COMPLETED)) {
		srv_store_unlock();
		return -EALREADY;
	}

	/* Register ops */
	for (int i = 0; i < ARRAY_SIZE(server->snk.cap_streams); i++) {
		bt_cap_stream_ops_register(&server->snk.cap_streams[i], &stream_ops);
	}

	for (int i = 0; i < ARRAY_SIZE(server->src.cap_streams); i++) {
		bt_cap_stream_ops_register(&server->src.cap_streams[i], &stream_ops);
	}

	ret = bt_cap_initiator_unicast_discover(conn);
	if (ret != 0) {
		LOG_WRN("Failed to start cap discover: %d", ret);
		srv_store_unlock();
		return ret;
	}

	if (dir & BT_AUDIO_DIR_SOURCE) {
		server->src.discovery_state = DISCOVERY_STATE_PENDING;
	}

	if (dir & BT_AUDIO_DIR_SINK) {
		server->snk.discovery_state = DISCOVERY_STATE_PENDING;
	}

	if (dir == UNICAST_SERVER_BIDIR) {
		/* If we need to discover both source and sink, do sink first */
		ret = bt_bap_unicast_client_discover(conn, BT_AUDIO_DIR_SINK);
	} else {
		ret = bt_bap_unicast_client_discover(conn, dir);
	}

	if (ret != 0) {
		enum bt_audio_dir failed_dir;

		LOG_WRN("Failed to discover %d", ret);
		if (dir == UNICAST_SERVER_SOURCE) {
			server->src.discovery_state = DISCOVERY_STATE_FAILED;
			failed_dir = BT_AUDIO_DIR_SOURCE;
		} else {
			server->snk.discovery_state = DISCOVERY_STATE_FAILED;
			failed_dir = BT_AUDIO_DIR_SINK;
			if (dir == UNICAST_SERVER_BIDIR) {
				/* Source discovery was queued but never started. */
				server->src.discovery_state = DISCOVERY_STATE_NONE;
			}
		}
		srv_store_unlock();
		le_audio_event_publish(LE_AUDIO_EVT_NO_VALID_CFG, conn, NULL, failed_dir);
		return ret;
	}

	srv_store_unlock();

	return 0;
}

int unicast_client_start(uint8_t cig_index)
{
	if (cig_index >= CONFIG_BT_ISO_MAX_CIG) {
		LOG_ERR("Invalid CIG index: %d", cig_index);
		return -EINVAL;
	}

	if (cap_state_machine_thread_id == NULL) {
		LOG_ERR("CAP state machine thread not initialized");
		return -EACCES;
	}

	cap_thread_next_evt_set(CAP_ACTION_START);
	return 0;
}

int unicast_client_stop(uint8_t cig_index)
{
	if (cig_index >= CONFIG_BT_ISO_MAX_CIG) {
		LOG_ERR("Invalid CIG index: %d", cig_index);
		return -EINVAL;
	}

	if (cap_state_machine_thread_id == NULL) {
		LOG_ERR("CAP state machine thread not initialized");
		return -EACCES;
	}

	cap_thread_next_evt_set(CAP_ACTION_STOP);
	return 0;
}

static bool foreach_add_to_stop_params(struct bt_cap_stream *stream, void *user_data)
{
	struct bt_cap_unicast_audio_stop_param *param = user_data;

	if (stream->bap_stream.ep == NULL) {
		/* Stream already released */
		return ITER_CONTINUE;
	}

	param->streams[param->count++] = stream;

	return ITER_CONTINUE;
}

static bool foreach_server_connected_check(struct bt_cap_stream *stream, void *user_data)
{
	int ret;
	struct server_store *server = NULL;
	bool *connected_server_found = (bool *)user_data;

	ret = srv_store_from_stream_get(&stream->bap_stream, &server);
	if (ret != 0) {
		LOG_ERR("Failed to get server from stream: %d", ret);
		return ITER_CONTINUE;
	}

	if (server && is_connected(server->conn)) {
		*connected_server_found = true;
		/* Found a connected server, will stop iterating */
		return ITER_STOP;
	}

	return ITER_CONTINUE;
}

static int unicast_client_internal_group_conditional_delete(void)
{
	int ret;

	if (unicast_group_recreate_pending) {
		ret = bt_cap_unicast_group_delete(unicast_group);
		if (ret != 0) {
			LOG_ERR("Failed to delete unicast group: %d", ret);
			return ret;
		}

		unicast_group = NULL;
		unicast_group_recreate_pending = false;
		return 0;
	}

	/* No streams found. Check if devices are connected, if no, delete the group */
	bool connected_server_found = false;

	ret = srv_store_lock(LOCK_WAIT_TIME_MS);
	if (ret < 0) {
		LOG_ERR("%s: Failed to lock server store: %d", __func__, ret);
		return ret;
	}

	ret = bt_cap_unicast_group_foreach_stream(unicast_group, foreach_server_connected_check,
						  &connected_server_found);

	if (ret == -ECANCELED) {
		/* If cancelled a connected server has been found */
		srv_store_unlock();
		return ret;
	}

	if (ret != 0) {
		LOG_ERR("Failed to check if servers are connected: %d", ret);
		srv_store_unlock();
		return ret;
	}

	srv_store_unlock();

	if (!connected_server_found) {
		LOG_DBG("No connected servers found, deleting unicast group");
		ret = bt_cap_unicast_group_delete(unicast_group);
		if (ret != 0) {
			LOG_ERR("Failed to delete unicast group: %d", ret);
			return ret;
		}

		unicast_group = NULL;
		unicast_group_recreate_pending = false;

		return 0;
	}

	return -EIO;
}

static int unicast_client_internal_stop(void)
{
	int ret;
	struct bt_cap_stream *streams[(CONFIG_BT_BAP_UNICAST_CLIENT_ASE_SRC_COUNT +
				       CONFIG_BT_BAP_UNICAST_CLIENT_ASE_SNK_COUNT) *
				      CONFIG_BT_MAX_CONN];
	static struct bt_cap_unicast_audio_stop_param param;

	if (unicast_group == NULL) {
		LOG_WRN("No unicast group to stop");
		return -EIO;
	}

	param.streams = streams;
	param.count = 0;
	param.type = BT_CAP_SET_TYPE_AD_HOC;
	param.release = true;

	ret = bt_cap_unicast_group_foreach_stream(unicast_group, foreach_add_to_stop_params,
						  &param);
	if (ret != 0) {
		LOG_ERR("Failed to add streams to stop params: %d", ret);

		return ret;
	}

	if (param.count == 0) {
		LOG_DBG("No streams to stop");
		return -EALREADY;
	}

	ret = bt_cap_initiator_unicast_audio_stop(&param);
	if (ret != 0) {
		LOG_ERR("Failed to stop unicast audio: %d", ret);
		return ret;
	}

	return 0;
}

struct unicast_send_info {
	struct le_audio_tx_info *tx;
	uint8_t num_active_streams;
};

static bool foreach_unicast_send_info_populate(struct server_store *server, void *user_data)
{
	int ret;
	struct unicast_send_info *info = (struct unicast_send_info *)user_data;

	for (int i = 0; i < server->snk.num_eps; i++) {
		/* Skip unicast_servers not in a streaming state */
		if (!le_audio_ep_state_check(server->snk.cap_streams[i].bap_stream.ep,
					     BT_BAP_EP_STATE_STREAMING)) {
			continue;
		}

		/* Set cap stream pointer */
		info->tx[info->num_active_streams].cap_stream = &server->snk.cap_streams[i];

		/* Set index */
		ret = stream_idx_get(&server->snk.cap_streams[i].bap_stream,
				     &info->tx[info->num_active_streams].idx);
		if (ret != 0) {
			LOG_ERR("Failed to get stream index: %d", ret);
			return ITER_STOP;
		}

		const uint8_t *loc;

		ret = bt_audio_codec_cfg_get_val(server->snk.cap_streams[i].bap_stream.codec_cfg,
						 BT_AUDIO_CODEC_CFG_CHAN_ALLOC, &loc);
		if (ret < 0) {
			LOG_ERR("Failed to get channel allocation: %d", ret);
			return ITER_STOP;
		}

		/* Set channel location */
		/* Both mono and left unicast_servers will receive left channel */
		info->tx[info->num_active_streams].audio_location =
			*loc == BT_AUDIO_LOCATION_FRONT_RIGHT ? AUDIO_CH_R : AUDIO_CH_L;

		info->num_active_streams++;
	}

	return ITER_CONTINUE;
}

int unicast_client_send(struct net_buf const *const audio_frame, uint8_t cig_index)
{
#if (CONFIG_BT_AUDIO_TX)
	int ret;

	if (cig_index >= CONFIG_BT_ISO_MAX_CIG) {
		LOG_ERR("Trying to send to CIG %d out of %d", cig_index, CONFIG_BT_ISO_MAX_CIG);
		return -EINVAL;
	}

	ret = srv_store_lock(LOCK_WAIT_TIME_MS);
	if (ret < 0) {
		LOG_ERR("%s: Failed to lock server store: %d", __func__, ret);
		return ret;
	}

	int num_streaming =
		srv_store_all_ep_state_count(BT_BAP_EP_STATE_STREAMING, BT_AUDIO_DIR_SINK);
	if (num_streaming < 0) {
		LOG_ERR("Failed to get streaming count: %d", num_streaming);
		srv_store_unlock();
		return num_streaming;
	}

	struct le_audio_tx_info tx[num_streaming];

	struct unicast_send_info info = {
		.tx = tx,
		.num_active_streams = 0,
	};

	/* Populate tx struct */
	ret = srv_store_foreach_server(foreach_unicast_send_info_populate, &info);
	if (ret != 0) {
		LOG_ERR("Failed to populate send info: %d", ret);
		srv_store_unlock();
		return ret;
	}

	if (info.num_active_streams == 0) {
		/* This could happen if we had a sink + source and just the sink disconnected */
		LOG_DBG("No active streams");
		srv_store_unlock();
		return -ECANCELED;
	}

	ret = bt_le_audio_tx_send(bt_le_audio_tx, audio_frame, info.tx, info.num_active_streams);
	if (ret != 0) {
		srv_store_unlock();
		return ret;
	}

	srv_store_unlock();
#endif /* (CONFIG_BT_AUDIO_TX) */

	return 0;
}

int unicast_client_disable(uint8_t cig_index)
{
	ARG_UNUSED(cig_index);

	return -ENOTSUP;
}
enum cap_action_type cap_thread_next_action_get(void)
{
	int ret;

	LOG_DBG("Waiting for next event");
	ret = k_poll(&poll_evt, 1, K_FOREVER);
	if (ret != 0) {
		LOG_ERR("Failed to poll for CAP state machine event: %d", ret);
		return CAP_ACTION_NONE;
	}

	LOG_DBG("Waiting for CAP state machine semaphore");
	ret = k_sem_take(&cap_state_machine_sem, K_FOREVER);
	if (ret != 0) {
		LOG_ERR("Failed to take CAP state machine semaphore: %d", ret);
		return CAP_ACTION_NONE;
	}

	ret = k_mutex_lock(&next_action_lock, K_FOREVER);
	if (ret != 0) {
		LOG_ERR("Failed to lock next action mutex: %d", ret);
		return CAP_ACTION_NONE;
	}

	enum cap_action_type action = next_action;

	next_action = CAP_ACTION_NONE;
	k_poll_signal_reset(&poll_sig);
	poll_evt.state = K_POLL_STATE_NOT_READY;

	ret = k_mutex_unlock(&next_action_lock);
	if (ret != 0) {
		LOG_ERR("Failed to unlock next action mutex: %d", ret);
		return CAP_ACTION_NONE;
	}

	return action;
}

static int cap_thread_next_action_peek(enum cap_action_type *action_peek)
{
	int ret;

	ret = k_mutex_lock(&next_action_lock, K_FOREVER);
	if (ret != 0) {
		LOG_ERR("Failed to lock next action mutex: %d", ret);
		return ret;
	}

	/* Peek at the next action without modifying it to decide the next step */
	*action_peek = next_action;

	ret = k_mutex_unlock(&next_action_lock);
	if (ret != 0) {
		LOG_ERR("Failed to unlock next action mutex: %d", ret);
		return ret;
	}

	return 0;
}

static void cap_state_machine_runner(void)
{
	/* Must wait for previous CAP procedure to complete */
	bool waiting_for_async_cap_procedure = false;

	enum cap_action_type action;
	int ret;
	/* State machine is IDLE */
	LOG_DBG("Fetch next action");
	action = cap_thread_next_action_get();

	/* State machine is processing */
	if (atomic_test_and_clear_bit(cap_state_machine_delay_start, 0)) {
		LOG_DBG("CAP delay start");
		k_sleep(K_MSEC(CAP_DELAY_START_MS));
	}

	switch (action) {
	case CAP_ACTION_STOP:
		in_playing_state = false;
		ret = unicast_client_internal_stop();
		if (ret == -EALREADY) {
			ret = unicast_client_internal_group_conditional_delete();
			if (ret == 0) {
				LOG_DBG("Unicast group conditionally deleted");
				unicast_group = NULL;
				unicast_group_recreate_pending = false;
				break;
			}

			if (ret == -EIO) {
				LOG_DBG("No need to delete unicast group");
				break;
			}

			LOG_ERR("Failed to conditionally delete unicast group: %d", ret);
		}
		if (ret != 0) {
			LOG_ERR("Failed to stop unicast client: %d", ret);
			break;
		}

		waiting_for_async_cap_procedure = true;
		break;
	case CAP_ACTION_STOP_THEN_START:
		unicast_group_recreate_pending = true;
		ret = unicast_client_internal_stop();
		if (ret == 0) {
			waiting_for_async_cap_procedure = true;
			/* Will wait here for stop complete CB, which also delete the group */
			ret = k_sem_take(&cap_state_machine_sem, K_FOREVER);
			if (ret != 0) {
				LOG_ERR("Failed to take CAP state machine semaphore: %d", ret);
				break;
			}
			waiting_for_async_cap_procedure = false;
		} else if (ret == -EALREADY) {
			LOG_ERR("unicast_client_internal_stop returned: %d", ret);
			ret = bt_cap_unicast_group_delete(unicast_group);
			if (ret != 0) {
				LOG_ERR("Failed to delete unicast group: %d", ret);
				break;
			}

			unicast_group = NULL;
			unicast_group_recreate_pending = false;

		} else {
			unicast_group_recreate_pending = false;
			LOG_ERR("unicast_client_internal_stop returned: %d", ret);
			break;
		}

		enum cap_action_type next_action_peek;

		ret = cap_thread_next_action_peek(&next_action_peek);
		if (ret != 0) {
			LOG_ERR("Failed to peek next action: %d", ret);
			break;
		}

		bool stop_pending = (next_action_peek == CAP_ACTION_STOP);

		/* The next action is stop, and we have stopped */
		if (stop_pending) {
			in_playing_state = false;
			break;
		}

		/* The next action is not stop, proceed with starting */
		if (unicast_group == NULL) {
			LOG_DBG("Restarting CAP after unicast group release");
			ret = unicast_client_internal_start();
			if (ret == 0) {
				waiting_for_async_cap_procedure = true;
			} else {
				LOG_ERR("Failed to restart unicast client: %d", ret);
			}

			break;
		}

		LOG_ERR("CAP_ACTION_STOP_THEN_START failed");
		unicast_group_recreate_pending = false;
		break;
	case CAP_ACTION_START:
		ret = unicast_client_internal_start();
		if (ret == 0) {
			waiting_for_async_cap_procedure = true;
		} else if (ret != -EAGAIN) {
			LOG_ERR("Failed to start unicast client: %d", ret);
		}
		break;
	default:
		LOG_ERR("Unknown CAP action: %d", action);
		break;
	}

	if (!waiting_for_async_cap_procedure) {
		/* No asynchronous procedure started; release here.
		 * Otherwise, the completion callback releases the semaphore.
		 */
		cap_thread_mark_action_complete(-EAGAIN);
	}
}

/* CAP thread for the state machine. Must be a lower priority than
 * the system workqueue and bt_rx.
 */
static void cap_state_machine_thread(void *dummy1, void *dummy2, void *dummy3)
{
	while (true) {
		cap_state_machine_runner();
	}
}

int unicast_client_enable(uint8_t cig_index, le_audio_receive_cb recv_cb)
{
	int ret;
	static bool initialized;

	if (initialized) {
		LOG_WRN("Already initialized");
		return -EALREADY;
	}

	ret = srv_store_lock(LOCK_WAIT_TIME_MS);
	if (ret < 0) {
		LOG_ERR("%s: Failed to lock server store: %d", __func__, ret);
		return ret;
	}

	ret = srv_store_init();
	if (ret != 0) {
		srv_store_unlock();
		return ret;
	}

	if (recv_cb == NULL) {
		LOG_ERR("Receive callback is NULL");
		srv_store_unlock();
		return -EINVAL;
	}

	receive_cb = recv_cb;

	ret = bt_bap_unicast_client_register_cb(&unicast_client_cbs);
	if (ret != 0) {
		LOG_ERR("Failed to register client callbacks: %d", ret);
		srv_store_unlock();
		return ret;
	}

	ret = bt_cap_initiator_register_cb(&cap_cbs);
	if (ret != 0) {
		LOG_ERR("Failed to register cap callbacks: %d", ret);
		srv_store_unlock();
		return ret;
	}

	if (IS_ENABLED(CONFIG_BT_AUDIO_TX)) {
		/* A unicast client is the Bluetooth central device */
		ret = bt_le_audio_tx_init(bt_le_audio_tx, true);
		if (ret != 0) {
			LOG_ERR("Failed to initialize LE Audio TX: %d", ret);
			srv_store_unlock();
			return ret;
		}
	}

	cap_state_machine_thread_id = k_thread_create(
		&cap_state_machine_thread_data, cap_state_machine_thread_stack,
		CONFIG_NRF_AUDIO_CAP_STATE_MACHINE_STACK_SIZE,
		(k_thread_entry_t)cap_state_machine_thread, NULL, NULL, NULL,
		K_PRIO_PREEMPT(CONFIG_NRF_AUDIO_CAP_STATE_MACHINE_THREAD_PRIO), 0, K_NO_WAIT);
	ret = k_thread_name_set(cap_state_machine_thread_id, "CAP state machine");
	if (ret) {
		LOG_ERR("Failed to set cap_state_machine thread name: %d", ret);
	}

	initialized = true;

	srv_store_unlock();

	return 0;
}
