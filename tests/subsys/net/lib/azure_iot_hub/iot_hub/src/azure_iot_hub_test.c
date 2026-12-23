/*
 * Copyright (c) 2022 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */
#include <unity.h>
#include <stdbool.h>
#include <zephyr/kernel.h>
#include <string.h>
#include <stdlib.h>
#include <zephyr/init.h>

#include <net/azure_iot_hub.h>

#include "cmock_mqtt_helper.h"
#include "cmock_azure_fota.h"

#define TEST_DEVICE_ID			"run-time-test-device-id"
#define TEST_DEVICE_ID_LEN		(sizeof(TEST_DEVICE_ID) - 1)

#define TEST_HOSTNAME			"run-time-test-hostname.test-server.com"
#define TEST_HOSTNAME_LEN		(sizeof(TEST_HOSTNAME) - 1)

#define	TEST_REQUEST_ID			"6549877"
#define	TEST_REQUEST_ID_LEN		(sizeof(TEST_REQUEST_ID) - 1)

#define EXPECTED_USER_NAME_RUN_TIME	TEST_HOSTNAME "/"					\
					TEST_DEVICE_ID						\
					"/?api-version=2020-09-30"

#define EXPECTED_USER_NAME_KCONFIG	CONFIG_AZURE_IOT_HUB_HOSTNAME "/"			\
					CONFIG_AZURE_IOT_HUB_DEVICE_ID				\
					"/?api-version=2020-09-30"

#define TEST_EXPECTED_TOPIC_EVENTS	"devices/" CONFIG_AZURE_IOT_HUB_DEVICE_ID		\
					"/messages/events/"
#define TEST_EXPECTED_TOPIC_EVENTS_LEN	(sizeof(TEST_EXPECTED_TOPIC_EVENTS) - 1)

#define TEST_EXPECTED_TOPIC_TWIN_GET	"$iothub/twin/GET/?$rid=" TEST_REQUEST_ID
#define TEST_EXPECTED_TOPIC_TWIN_GET_LEN	(sizeof(TEST_EXPECTED_TOPIC_TWIN_GET) - 1)

#define TEST_EXPECTED_TOPIC_TWIN_REPORTED	"$iothub/twin/PATCH/properties/reported/?$rid=" \
						TEST_REQUEST_ID
#define TEST_EXPECTED_TOPIC_TWIN_REPORTED_LEN	(sizeof(TEST_EXPECTED_TOPIC_TWIN_REPORTED) - 1)

#define TEST_EXPECTED_TOPIC_METHOD_RESPOND	"$iothub/methods/res/200/?$rid=" TEST_REQUEST_ID
#define TEST_EXPECTED_TOPIC_METHOD_RESPOND_LEN	(sizeof(TEST_EXPECTED_TOPIC_METHOD_RESPOND) - 1)

#define TEST_MSG			"This is a test message from the device to the cloud: "	\
					"1-2-testing-1-2"
#define TEST_MSG_LEN			(sizeof(TEST_MSG) - 1)

#define TEST_UPDATE_REPORTED_MSG	"{ \"doorLockState\": \"unlocked\"}"
#define TEST_UPDATE_REPORTED_MSG_LEN	(sizeof(TEST_UPDATE_REPORTED_MSG) - 1)

#define TEST_MSG_PROP_1_KEY		"property_key_1"
#define TEST_MSG_PROP_1_VALUE		"property_value_1"
#define TEST_MSG_PROP_2_KEY		"property_key_2"
#define TEST_MSG_PROP_2_VALUE		"property_value_2"
#define TEST_MSG_PROP_3_KEY		"very_much_a_quite_long_message_property_key"
#define TEST_MSG_PROP_3_VALUE		"and_this_is_a_fairly_long_message_property_value"

#define TEST_EXPECTED_TOPIC_1_PROP	TEST_EXPECTED_TOPIC_EVENTS TEST_MSG_PROP_1_KEY "="	\
					TEST_MSG_PROP_1_VALUE
#define TEST_EXPECTED_TOPIC_1_PROP_LEN	(sizeof(TEST_EXPECTED_TOPIC_1_PROP) - 1)

#define TEST_EXPECTED_TOPIC_2_PROPS	TEST_EXPECTED_TOPIC_1_PROP "&"				\
					TEST_MSG_PROP_2_KEY "=" TEST_MSG_PROP_2_VALUE
#define TEST_EXPECTED_TOPIC_2_PROPS_LEN	(sizeof(TEST_EXPECTED_TOPIC_2_PROPS) - 1)

#define TEST_FOTA_REPORT		"{\"firmware\":{\"fwUpdateStatus\":\"applying\"}}"
#define TEST_OTHER_REQUEST_ID		"1"

/* The library waits up to 5 seconds for the device twin to acknowledge the FOTA report */
#define TEST_FOTA_REPORT_TIMEOUT_MS	5000
/* Upper bound for a FOTA done event that did not wait for the timeout */
#define TEST_FOTA_DONE_FAST_MS		1000
/* Delay of a device twin answer that arrives while the library waits for it */
#define TEST_TWIN_ANSWER_DELAY_MS	100

/* Copy of the Azure IoT Hub internal states definitions. */
enum iot_hub_state {
	STATE_UNINIT,
	STATE_DISCONNECTED,
	STATE_CONNECTING,
	STATE_TRANSPORT_CONNECTED,
	STATE_CONNECTED,
	STATE_DISCONNECTING,

	STATE_COUNT,
};

/* Pull in variables and functions from the Azure IoT Hub library. */
/* It is required to be added to each test. That is because unity's
 * main may return nonzero, while zephyr's main currently must
 * return 0 in all cases (other values are reserved).
 */
extern int unity_main(void);
extern void iot_hub_state_set(enum iot_hub_state state);
extern enum iot_hub_state iot_hub_state;
extern void on_publish(struct mqtt_helper_buf topic, struct mqtt_helper_buf payload);

/* How the device twin answers the FOTA report published in the publish stub. */
enum twin_answer {
	TWIN_ANSWER_NONE,
	/* Answer before the library starts waiting for it. */
	TWIN_ANSWER_EARLY,
	/* Answer while the library waits for it. */
	TWIN_ANSWER_DELAYED,
	/* Failure answer before the library starts waiting for it. */
	TWIN_ANSWER_FAILURE,
	/* Answer to another request. */
	TWIN_ANSWER_OTHER_ID,
};

static azure_fota_callback_t fota_callback;
static enum twin_answer twin_answer;
static char published_request_id[20];
static int fota_done_count;

static int azure_fota_init_stub(azure_fota_callback_t evt_handler, int num_calls)
{
	fota_callback = evt_handler;

	return 0;
}

void setUp(void)
{
	iot_hub_state = STATE_UNINIT;
	twin_answer = TWIN_ANSWER_NONE;
	published_request_id[0] = '\0';
	fota_done_count = 0;

	__cmock_azure_fota_init_Stub(azure_fota_init_stub);
	__cmock_azure_fota_msg_process_IgnoreAndReturn(0);
}

/* Stubs */

static int mqtt_helper_connect_run_time_stub(struct mqtt_helper_conn_params *conn_params,
					     int num_calls)
{
	/* Verify that the incoming connection parameters are as expected when run-time provided
	 * values are used.
	 */
	TEST_ASSERT_EQUAL_STRING_LEN(TEST_HOSTNAME,
				     conn_params->hostname.ptr,
				     TEST_HOSTNAME_LEN);
	TEST_ASSERT_EQUAL_STRING_LEN(TEST_DEVICE_ID,
				     conn_params->device_id.ptr,
				    TEST_DEVICE_ID_LEN);
	TEST_ASSERT_EQUAL_STRING_LEN(EXPECTED_USER_NAME_RUN_TIME,
				     conn_params->user_name.ptr,
				     sizeof(EXPECTED_USER_NAME_RUN_TIME) - 1);

	return 0;
}

static int mqtt_helper_connect_kconfig_stub(struct mqtt_helper_conn_params *conn_params,
					     int num_calls)
{
	/* Verify that the incoming connection parameters are as expected when Kconfig values are
	 * used.
	 */
	TEST_ASSERT_EQUAL_STRING_LEN(CONFIG_AZURE_IOT_HUB_HOSTNAME,
				     conn_params->hostname.ptr,
				     sizeof(CONFIG_AZURE_IOT_HUB_HOSTNAME) - 1);
	TEST_ASSERT_EQUAL_STRING_LEN(CONFIG_AZURE_IOT_HUB_DEVICE_ID,
				     conn_params->device_id.ptr,
				    sizeof(EXPECTED_USER_NAME_KCONFIG) - 1);
	TEST_ASSERT_EQUAL_STRING_LEN(EXPECTED_USER_NAME_KCONFIG,
				     conn_params->user_name.ptr,
				     sizeof(EXPECTED_USER_NAME_KCONFIG) - 1);

	return 0;
}

static int mqtt_helper_publish_stub(const struct mqtt_publish_param *param, int num_calls)
{
	TEST_ASSERT_EQUAL(0, param->dup_flag);
	TEST_ASSERT_EQUAL(0, param->retain_flag);
	TEST_ASSERT_EQUAL(TEST_EXPECTED_TOPIC_EVENTS_LEN, param->message.topic.topic.size);
	TEST_ASSERT_EQUAL_STRING_LEN(TEST_EXPECTED_TOPIC_EVENTS, param->message.topic.topic.utf8,
				     param->message.topic.topic.size);
	TEST_ASSERT_EQUAL_STRING_LEN(TEST_MSG, param->message.payload.data,
				     param->message.payload.len);

	return 0;
}

static int mqtt_helper_publish_fail_stub(const struct mqtt_publish_param *param, int num_calls)
{
	return -1;
}

static int mqtt_helper_publish_1_prop_stub(const struct mqtt_publish_param *param, int num_calls)
{
	TEST_ASSERT_EQUAL(0, param->dup_flag);
	TEST_ASSERT_EQUAL(0, param->retain_flag);
	TEST_ASSERT_EQUAL(TEST_EXPECTED_TOPIC_1_PROP_LEN, param->message.topic.topic.size);
	TEST_ASSERT_EQUAL_STRING_LEN(TEST_EXPECTED_TOPIC_1_PROP, param->message.topic.topic.utf8,
				     param->message.topic.topic.size);
	TEST_ASSERT_EQUAL_STRING_LEN(TEST_MSG, param->message.payload.data,
				     param->message.payload.len);

	return 0;
}

static int mqtt_helper_publish_2_props_stub(const struct mqtt_publish_param *param, int num_calls)
{
	TEST_ASSERT_EQUAL(0, param->dup_flag);
	TEST_ASSERT_EQUAL(0, param->retain_flag);
	TEST_ASSERT_EQUAL(TEST_EXPECTED_TOPIC_2_PROPS_LEN, param->message.topic.topic.size);
	TEST_ASSERT_EQUAL_STRING_LEN(TEST_EXPECTED_TOPIC_2_PROPS, param->message.topic.topic.utf8,
				     param->message.topic.topic.size);
	TEST_ASSERT_EQUAL_STRING_LEN(TEST_MSG, param->message.payload.data,
				     param->message.payload.len);

	return 0;
}

static int mqtt_helper_publish_twin_request_stub(const struct mqtt_publish_param *param,
						 int num_calls)
{
	TEST_ASSERT_EQUAL(0, param->dup_flag);
	TEST_ASSERT_EQUAL(0, param->retain_flag);
	TEST_ASSERT_EQUAL(TEST_EXPECTED_TOPIC_TWIN_GET_LEN, param->message.topic.topic.size);
	TEST_ASSERT_EQUAL_STRING_LEN(TEST_EXPECTED_TOPIC_TWIN_GET, param->message.topic.topic.utf8,
				     param->message.topic.topic.size);
	TEST_ASSERT_EQUAL(0, param->message.payload.len);

	return 0;
}

static int mqtt_helper_publish_twin_update_reported_stub(const struct mqtt_publish_param *param,
							 int num_calls)
{
	TEST_ASSERT_EQUAL(0, param->dup_flag);
	TEST_ASSERT_EQUAL(0, param->retain_flag);
	TEST_ASSERT_EQUAL(TEST_EXPECTED_TOPIC_TWIN_REPORTED_LEN, param->message.topic.topic.size);
	TEST_ASSERT_EQUAL_STRING_LEN(TEST_EXPECTED_TOPIC_TWIN_REPORTED,
				     param->message.topic.topic.utf8,
				     param->message.topic.topic.size);
	TEST_ASSERT_EQUAL(TEST_UPDATE_REPORTED_MSG_LEN, param->message.payload.len);
	TEST_ASSERT_EQUAL_STRING_LEN(TEST_UPDATE_REPORTED_MSG, param->message.payload.data,
				     param->message.payload.len);

	return 0;
}

static int mqtt_helper_publish_method_respond_stub(const struct mqtt_publish_param *param,
						   int num_calls)
{
	TEST_ASSERT_EQUAL(0, param->dup_flag);
	TEST_ASSERT_EQUAL(0, param->retain_flag);
	TEST_ASSERT_EQUAL(TEST_EXPECTED_TOPIC_METHOD_RESPOND_LEN, param->message.topic.topic.size);
	TEST_ASSERT_EQUAL_STRING_LEN(TEST_EXPECTED_TOPIC_METHOD_RESPOND,
				     param->message.topic.topic.utf8,
				     param->message.topic.topic.size);
	TEST_ASSERT_EQUAL(TEST_MSG_LEN, param->message.payload.len);
	TEST_ASSERT_EQUAL_STRING_LEN(TEST_MSG, param->message.payload.data,
				     param->message.payload.len);

	return 0;
}

/* Gives a device twin answer to the library, like the MQTT helper does when it receives one. */
static void twin_answer_send(int status, const char *request_id)
{
	char topic[64];
	struct mqtt_helper_buf topic_buf = {
		.ptr = topic,
	};
	struct mqtt_helper_buf payload_buf = { 0 };

	topic_buf.size = snprintk(topic, sizeof(topic), "$iothub/twin/res/%d/?$rid=%s",
				  status, request_id);

	on_publish(topic_buf, payload_buf);
}

static void twin_answer_work_fn(struct k_work *work)
{
	twin_answer_send(204, published_request_id);
}

static K_WORK_DELAYABLE_DEFINE(twin_answer_work, twin_answer_work_fn);

static int mqtt_helper_publish_twin_report_stub(const struct mqtt_publish_param *param,
						int num_calls)
{
	char topic[CONFIG_AZURE_IOT_HUB_TOPIC_MAX_LEN + 1];
	const char *request_id;

	/* The library must not give the FOTA done event before the report is sent. */
	TEST_ASSERT_EQUAL(0, fota_done_count);

	TEST_ASSERT_LESS_THAN(sizeof(topic), param->message.topic.topic.size);
	memcpy(topic, param->message.topic.topic.utf8, param->message.topic.topic.size);
	topic[param->message.topic.topic.size] = '\0';

	request_id = strstr(topic, "$rid=");
	TEST_ASSERT_NOT_NULL(request_id);
	request_id += strlen("$rid=");
	TEST_ASSERT_LESS_THAN(sizeof(published_request_id), strlen(request_id));
	strcpy(published_request_id, request_id);

	switch (twin_answer) {
	case TWIN_ANSWER_EARLY:
		twin_answer_send(204, published_request_id);
		break;
	case TWIN_ANSWER_DELAYED:
		k_work_schedule(&twin_answer_work, K_MSEC(TEST_TWIN_ANSWER_DELAY_MS));
		break;
	case TWIN_ANSWER_FAILURE:
		twin_answer_send(400, published_request_id);
		break;
	case TWIN_ANSWER_OTHER_ID:
		twin_answer_send(204, TEST_OTHER_REQUEST_ID);
		break;
	default:
		break;
	}

	return 0;
}

/* Event handler used in tests. */
void evt_handler(struct azure_iot_hub_evt *evt)
{
	if (evt->type == AZURE_IOT_HUB_EVT_FOTA_DONE) {
		fota_done_count++;
	}
}

/* Initializes and connects the library, and sends a FOTA done event from Azure FOTA.
 * Returns the time in milliseconds until the library returned from the FOTA event.
 */
static uint32_t fota_done_run(void)
{
	struct azure_fota_event fota_evt = {
		.type = AZURE_FOTA_EVT_DONE,
		.report = TEST_FOTA_REPORT,
	};
	uint32_t start;

	TEST_ASSERT_EQUAL(0, azure_iot_hub_init(evt_handler));
	TEST_ASSERT_NOT_NULL(fota_callback);

	__cmock_mqtt_helper_init_ExpectAnyArgsAndReturn(0);
	__cmock_mqtt_helper_connect_ExpectAnyArgsAndReturn(0);
	TEST_ASSERT_EQUAL(0, azure_iot_hub_connect(NULL));

	iot_hub_state = STATE_CONNECTED;

	__cmock_mqtt_helper_msg_id_get_ExpectAndReturn(1);
	__cmock_mqtt_helper_publish_Stub(mqtt_helper_publish_twin_report_stub);

	start = k_uptime_get_32();
	fota_callback(&fota_evt);

	return k_uptime_get_32() - start;
}

void test_azure_iot_hub_init_valid_handler(void)
{
	TEST_ASSERT_EQUAL(0, azure_iot_hub_init(evt_handler));
	TEST_ASSERT_EQUAL(STATE_DISCONNECTED, iot_hub_state);
}

void test_azure_iot_hub_init_when_disconnected(void)
{
	iot_hub_state = STATE_DISCONNECTED;

	TEST_ASSERT_EQUAL(0, azure_iot_hub_init(evt_handler));
}

void test_azure_iot_hub_init_when_connected(void)
{
	iot_hub_state = STATE_CONNECTED;

	TEST_ASSERT_EQUAL(-EALREADY, azure_iot_hub_init(NULL));
}

void test_azure_iot_hub_init_invalid_handler(void)
{
	TEST_ASSERT_EQUAL(-EINVAL, azure_iot_hub_init(NULL));
}

void test_azure_iot_hub_connect_runtime_config_values(void)
{
	struct azure_iot_hub_config config = {
		.device_id = {
			.ptr = TEST_DEVICE_ID,
			.size = TEST_DEVICE_ID_LEN,
		},
		.hostname = {
			.ptr = TEST_HOSTNAME,
			.size = TEST_HOSTNAME_LEN,
		},
	};

	__cmock_mqtt_helper_init_ExpectAnyArgsAndReturn(0);
	__cmock_mqtt_helper_connect_Stub(mqtt_helper_connect_run_time_stub);

	iot_hub_state = STATE_DISCONNECTED;

	/* Verification of connection parameters passed to mqtt_helper_connect()
	 * os done in mqtt_helper_connect_run_time_stub.
	 */

	TEST_ASSERT_EQUAL(0, azure_iot_hub_connect(&config));
	TEST_ASSERT_EQUAL(STATE_CONNECTING, iot_hub_state);
}

void test_azure_iot_hub_connect_kconfig_values(void)
{
	__cmock_mqtt_helper_init_ExpectAnyArgsAndReturn(0);
	__cmock_mqtt_helper_connect_Stub(mqtt_helper_connect_kconfig_stub);

	iot_hub_state = STATE_DISCONNECTED;

	/* Verification of connection parameters passed to mqtt_helper_connect()
	 * os done in mqtt_helper_connect_run_time_stub.
	 */

	TEST_ASSERT_EQUAL(0, azure_iot_hub_connect(NULL));
	TEST_ASSERT_EQUAL(STATE_CONNECTING, iot_hub_state);
}

void test_azure_iot_hub_connect_when_not_initialized(void)
{
	TEST_ASSERT_EQUAL(-ENOENT, azure_iot_hub_connect(NULL));
}

void test_azure_iot_hub_connect_already_connected(void)
{
	iot_hub_state = STATE_CONNECTED;

	TEST_ASSERT_EQUAL(-EALREADY, azure_iot_hub_connect(NULL));
}

void test_azure_iot_hub_connect_not_disconnected(void)
{
	iot_hub_state = STATE_UNINIT;

	TEST_ASSERT_EQUAL(-ENOENT, azure_iot_hub_connect(NULL));
	TEST_ASSERT_EQUAL(STATE_UNINIT, iot_hub_state);
}

void test_azure_iot_hub_disconnect(void)
{
	__cmock_mqtt_helper_disconnect_ExpectAndReturn(0);

	iot_hub_state = STATE_CONNECTED;

	TEST_ASSERT_EQUAL(0, azure_iot_hub_disconnect());
	TEST_ASSERT_EQUAL(STATE_DISCONNECTING, iot_hub_state);
}

void test_azure_iot_hub_disconnect_not_connected(void)
{
	TEST_ASSERT_EQUAL(-ENOTCONN, azure_iot_hub_disconnect());
}

void test_azure_iot_hub_send(void)
{
	struct azure_iot_hub_msg msg = {
		.topic.type = AZURE_IOT_HUB_TOPIC_EVENT,
		.payload = {
			.ptr = TEST_MSG,
			.size = TEST_MSG_LEN,
		},
		.qos = MQTT_QOS_0_AT_MOST_ONCE,
	};

	__cmock_mqtt_helper_publish_Stub(mqtt_helper_publish_stub);
	__cmock_mqtt_helper_msg_id_get_ExpectAndReturn(1);

	iot_hub_state = STATE_CONNECTED;

	TEST_ASSERT_EQUAL(0, azure_iot_hub_send(&msg));
}

void test_azure_iot_hub_send_1_property(void)
{
	struct azure_iot_hub_msg msg = {
		.topic.type = AZURE_IOT_HUB_TOPIC_EVENT,
		.payload = {
			.ptr = TEST_MSG,
			.size = TEST_MSG_LEN,
		},
		.qos = MQTT_QOS_0_AT_MOST_ONCE,
		.topic.properties = &(struct azure_iot_hub_property) {
				.key = {
					.ptr = TEST_MSG_PROP_1_KEY,
					.size = (sizeof(TEST_MSG_PROP_1_KEY) - 1),
				},
				.value = {
					.ptr = TEST_MSG_PROP_1_VALUE,
					.size = (sizeof(TEST_MSG_PROP_1_VALUE) - 1),
				},
		},
		.topic.property_count = 1,
	};

	__cmock_mqtt_helper_publish_Stub(mqtt_helper_publish_1_prop_stub);
	__cmock_mqtt_helper_msg_id_get_ExpectAndReturn(1);

	iot_hub_state = STATE_CONNECTED;

	TEST_ASSERT_EQUAL(0, azure_iot_hub_send(&msg));
}

void test_azure_iot_hub_send_2_properties(void)
{
	struct azure_iot_hub_property properties[] = {
		{
			.key = {
				.ptr = TEST_MSG_PROP_1_KEY,
				.size = (sizeof(TEST_MSG_PROP_1_KEY) - 1),
			},
			.value = {
				.ptr = TEST_MSG_PROP_1_VALUE,
				.size = (sizeof(TEST_MSG_PROP_1_VALUE) - 1),
			},
		},
		{
			.key = {
				.ptr = TEST_MSG_PROP_2_KEY,
				.size = (sizeof(TEST_MSG_PROP_2_KEY) - 1),
			},
			.value = {
				.ptr = TEST_MSG_PROP_2_VALUE,
				.size = (sizeof(TEST_MSG_PROP_2_VALUE) - 1),
			},
		},
	};
	struct azure_iot_hub_msg msg = {
		.topic.type = AZURE_IOT_HUB_TOPIC_EVENT,
		.payload = {
			.ptr = TEST_MSG,
			.size = TEST_MSG_LEN,
		},
		.qos = MQTT_QOS_0_AT_MOST_ONCE,
		.topic.properties = properties,
		.topic.property_count = ARRAY_SIZE(properties),
	};

	__cmock_mqtt_helper_publish_Stub(mqtt_helper_publish_2_props_stub);
	__cmock_mqtt_helper_msg_id_get_ExpectAndReturn(1);

	iot_hub_state = STATE_CONNECTED;

	TEST_ASSERT_EQUAL(0, azure_iot_hub_send(&msg));
}

void test_azure_iot_hub_send_too_long_topic(void)
{
	struct azure_iot_hub_property properties[] = {
		{
			.key = {
				.ptr = TEST_MSG_PROP_3_KEY,
				.size = (sizeof(TEST_MSG_PROP_3_KEY) - 1),
			},
			.value = {
				.ptr = TEST_MSG_PROP_3_VALUE,
				.size = (sizeof(TEST_MSG_PROP_3_VALUE) - 1),
			},
		},
		{
			.key = {
				.ptr = TEST_MSG_PROP_3_KEY,
				.size = (sizeof(TEST_MSG_PROP_3_KEY) - 1),
			},
			.value = {
				.ptr = TEST_MSG_PROP_3_VALUE,
				.size = (sizeof(TEST_MSG_PROP_3_VALUE) - 1),
			},
		},
		{
			.key = {
				.ptr = TEST_MSG_PROP_3_KEY,
				.size = (sizeof(TEST_MSG_PROP_3_KEY) - 1),
			},
			.value = {
				.ptr = TEST_MSG_PROP_3_VALUE,
				.size = (sizeof(TEST_MSG_PROP_3_VALUE) - 1),
			},
		},
		{
			.key = {
				.ptr = TEST_MSG_PROP_3_KEY,
				.size = (sizeof(TEST_MSG_PROP_3_KEY) - 1),
			},
			.value = {
				.ptr = TEST_MSG_PROP_3_VALUE,
				.size = (sizeof(TEST_MSG_PROP_3_VALUE) - 1),
			},
		},
		{
			.key = {
				.ptr = TEST_MSG_PROP_3_KEY,
				.size = (sizeof(TEST_MSG_PROP_3_KEY) - 1),
			},
			.value = {
				.ptr = TEST_MSG_PROP_3_VALUE,
				.size = (sizeof(TEST_MSG_PROP_3_VALUE) - 1),
			},
		},
		{
			.key = {
				.ptr = TEST_MSG_PROP_3_KEY,
				.size = (sizeof(TEST_MSG_PROP_3_KEY) - 1),
			},
			.value = {
				.ptr = TEST_MSG_PROP_3_VALUE,
				.size = (sizeof(TEST_MSG_PROP_3_VALUE) - 1),
			},
		},
	};
	struct azure_iot_hub_msg msg = {
		.topic.type = AZURE_IOT_HUB_TOPIC_EVENT,
		.payload = {
			.ptr = TEST_MSG,
			.size = TEST_MSG_LEN,
		},
		.qos = MQTT_QOS_0_AT_MOST_ONCE,
		.topic.properties = properties,
		.topic.property_count = ARRAY_SIZE(properties),
	};

	__cmock_mqtt_helper_msg_id_get_ExpectAndReturn(1);

	iot_hub_state = STATE_CONNECTED;

	TEST_ASSERT_EQUAL(-EMSGSIZE, azure_iot_hub_send(&msg));
}

void test_azure_iot_hub_send_twin_get_request(void)
{
	struct azure_iot_hub_msg msg = {
		.topic.type = AZURE_IOT_HUB_TOPIC_TWIN_REQUEST,
		.request_id = {
			.ptr = TEST_REQUEST_ID,
			.size = TEST_REQUEST_ID_LEN,
		},
	};

	__cmock_mqtt_helper_publish_Stub(mqtt_helper_publish_twin_request_stub);
	__cmock_mqtt_helper_msg_id_get_ExpectAndReturn(1);

	iot_hub_state = STATE_CONNECTED;

	TEST_ASSERT_EQUAL(0, azure_iot_hub_send(&msg));
}

void test_azure_iot_hub_send_twin_update_reported(void)
{
	struct azure_iot_hub_msg msg = {
		.topic.type = AZURE_IOT_HUB_TOPIC_TWIN_REPORTED,
		.payload = {
			.ptr = TEST_UPDATE_REPORTED_MSG,
			.size = TEST_UPDATE_REPORTED_MSG_LEN,
		},
		.request_id = {
			.ptr = TEST_REQUEST_ID,
			.size = TEST_REQUEST_ID_LEN,
		},
	};

	__cmock_mqtt_helper_publish_Stub(mqtt_helper_publish_twin_update_reported_stub);
	__cmock_mqtt_helper_msg_id_get_ExpectAndReturn(1);

	iot_hub_state = STATE_CONNECTED;

	TEST_ASSERT_EQUAL(0, azure_iot_hub_send(&msg));
}

void test_azure_iot_hub_send_invalid_topic_type(void)
{
	struct azure_iot_hub_msg msg = {
		.topic.type = AZURE_IOT_HUB_TOPIC_UNKNOWN + 10,
	};

	__cmock_mqtt_helper_msg_id_get_ExpectAndReturn(1);

	iot_hub_state = STATE_CONNECTED;

	TEST_ASSERT_EQUAL(-ENOMSG, azure_iot_hub_send(&msg));
}

void test_azure_iot_hub_send_not_connected(void)
{
	struct azure_iot_hub_msg msg = {
		.topic.type = AZURE_IOT_HUB_TOPIC_TWIN_REPORTED,
		.payload = {
			.ptr = TEST_UPDATE_REPORTED_MSG,
			.size = TEST_UPDATE_REPORTED_MSG_LEN,
		},
		.request_id = {
			.ptr = TEST_REQUEST_ID,
			.size = TEST_REQUEST_ID_LEN,
		},
	};


	__cmock_mqtt_helper_msg_id_get_ExpectAndReturn(1);

	TEST_ASSERT_EQUAL(-ENOTCONN, azure_iot_hub_send(&msg));
}

void test_azure_iot_hub_send_invalid_msg(void)
{
	iot_hub_state = STATE_CONNECTED;

	TEST_ASSERT_EQUAL(-EINVAL, azure_iot_hub_send(NULL));
}

void test_azure_iot_hub_method_respond(void)
{
	struct azure_iot_hub_result result = {
		.request_id = {
			.ptr = TEST_REQUEST_ID,
			.size = TEST_REQUEST_ID_LEN,
		},
		.payload = {
			.ptr = TEST_MSG,
			.size = TEST_MSG_LEN,
		},
		.status = 200,
	};

	iot_hub_state = STATE_CONNECTED;

	__cmock_mqtt_helper_publish_Stub(mqtt_helper_publish_method_respond_stub);
	__cmock_mqtt_helper_msg_id_get_ExpectAndReturn(1);

	TEST_ASSERT_EQUAL(0, azure_iot_hub_method_respond(&result));
}

void test_azure_iot_hub_method_respond_not_connected(void)
{
	struct azure_iot_hub_result result_dummy;
	__cmock_mqtt_helper_msg_id_get_ExpectAndReturn(1);

	TEST_ASSERT_EQUAL(-ENOTCONN, azure_iot_hub_method_respond(&result_dummy));
}

void test_azure_iot_hub_method_respond_too_long_request_id(void)
{
	struct azure_iot_hub_result result = {
		.request_id = {
			.ptr = TEST_REQUEST_ID,
			.size = 2000,
		},
		.payload = {
			.ptr = TEST_MSG,
			.size = TEST_MSG_LEN,
		},
		.status = 200,
	};

	iot_hub_state = STATE_CONNECTED;
	__cmock_mqtt_helper_msg_id_get_ExpectAndReturn(1);

	TEST_ASSERT_EQUAL(-EFAULT, azure_iot_hub_method_respond(&result));
}

void test_azure_iot_hub_method_respond_null_pointer(void)
{
	TEST_ASSERT_EQUAL(-EINVAL, azure_iot_hub_method_respond(NULL));
}

void test_azure_iot_hub_method_respond_mqtt_fail(void)
{
	struct azure_iot_hub_result result = {
		.request_id = {
			.ptr = TEST_REQUEST_ID,
			.size = TEST_REQUEST_ID_LEN,
		},
		.payload = {
			.ptr = TEST_MSG,
			.size = TEST_MSG_LEN,
		},
		.status = 200,
	};

	iot_hub_state = STATE_CONNECTED;

	__cmock_mqtt_helper_publish_Stub(mqtt_helper_publish_fail_stub);
	__cmock_mqtt_helper_msg_id_get_ExpectAndReturn(1);

	TEST_ASSERT_EQUAL(-ENXIO, azure_iot_hub_method_respond(&result));
}

void test_azure_iot_hub_request_id_not_truncated(void)
{
	struct azure_iot_hub_msg msg = {
		.topic.type = AZURE_IOT_HUB_TOPIC_TWIN_REPORTED,
		.payload = {
			.ptr = TEST_UPDATE_REPORTED_MSG,
			.size = TEST_UPDATE_REPORTED_MSG_LEN,
		},
	};
	uint32_t before;
	uint32_t after;
	uint32_t request_id;

	/* Make the uptime, used as request ID, at least 4 digits long. */
	if (k_uptime_get_32() < 1000) {
		k_msleep(1000 - k_uptime_get_32());
	}

	__cmock_mqtt_helper_publish_Stub(mqtt_helper_publish_twin_report_stub);
	__cmock_mqtt_helper_msg_id_get_ExpectAndReturn(1);

	iot_hub_state = STATE_CONNECTED;

	before = k_uptime_get_32();
	TEST_ASSERT_EQUAL(0, azure_iot_hub_send(&msg));
	after = k_uptime_get_32();

	request_id = strtoul(published_request_id, NULL, 10);
	TEST_ASSERT_GREATER_OR_EQUAL(before, request_id);
	TEST_ASSERT_LESS_OR_EQUAL(after, request_id);
}

void test_azure_iot_hub_fota_done_after_early_twin_answer(void)
{
	twin_answer = TWIN_ANSWER_EARLY;

	TEST_ASSERT_LESS_THAN(TEST_FOTA_DONE_FAST_MS, fota_done_run());
	TEST_ASSERT_EQUAL(1, fota_done_count);
}

void test_azure_iot_hub_fota_done_after_delayed_twin_answer(void)
{
	uint32_t duration;

	twin_answer = TWIN_ANSWER_DELAYED;

	duration = fota_done_run();
	TEST_ASSERT_GREATER_OR_EQUAL(TEST_TWIN_ANSWER_DELAY_MS, duration);
	TEST_ASSERT_LESS_THAN(TEST_FOTA_DONE_FAST_MS, duration);
	TEST_ASSERT_EQUAL(1, fota_done_count);
}

void test_azure_iot_hub_fota_done_after_twin_failure(void)
{
	twin_answer = TWIN_ANSWER_FAILURE;

	TEST_ASSERT_LESS_THAN(TEST_FOTA_DONE_FAST_MS, fota_done_run());
	TEST_ASSERT_EQUAL(1, fota_done_count);
}

void test_azure_iot_hub_fota_done_after_timeout(void)
{
	/* An answer to another request must not end the wait. */
	twin_answer = TWIN_ANSWER_OTHER_ID;

	TEST_ASSERT_GREATER_OR_EQUAL(TEST_FOTA_REPORT_TIMEOUT_MS, fota_done_run());
	TEST_ASSERT_EQUAL(1, fota_done_count);
}

int main(void)
{
	(void)unity_main();

	return 0;
}
