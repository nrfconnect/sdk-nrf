/*
 * Copyright (c) 2022 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */
#include <unity.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <zephyr/device.h>
#include <modem/at_monitor.h>
#include <modem/location.h>
#include <modem/lte_lc.h>
#include <mock_nrf_modem_at.h>

#include "cmock_nrf_modem_at.h"
#include "cmock_nrf_modem_gnss.h"
#include "cmock_modem_key_mgmt.h"
#include "cmock_nrf_cloud.h"
#include "cmock_nrf_cloud_coap.h"
#include "cmock_nrf_cloud_agnss.h"
#include "cmock_device.h"
#include "cmock_net_if.h"
#include "cmock_net_mgmt.h"
#include "cmock_wifi_mgmt.h"

/* NOTE: Sleep, e.g. k_sleep(K_MSEC(1)), is used after many location library API
 *       function calls because otherwise some of the threaded work in location library
 *       may not run.
 */

#if defined(CONFIG_LOCATION_METHOD_WIFI)

#include <zephyr/net/wifi.h>
#include <zephyr/sys/util.h>

/* Define a dummy driver just that the linker finds it. Otherwise we get a complaint like:
 *     undefined reference to `__device_dts_ord_12'
 */
#define DT_DRV_COMPAT nordic_wlan0
DEVICE_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL, 0, NULL);

/* Custom mock for WiFi scan request net_mgmt_NET_REQUEST_WIFI_SCAN(). */
static struct net_if wifi_iface;
static int net_mgmt_NET_REQUEST_WIFI_SCAN_retval;
static bool net_mgmt_NET_REQUEST_WIFI_SCAN_expected;
static bool net_mgmt_NET_REQUEST_WIFI_SCAN_occurred;
static struct wifi_scan_params net_mgmt_NET_REQUEST_WIFI_SCAN_expected_params;
static bool net_mgmt_NET_REQUEST_WIFI_SCAN_check_params;

/* CMock doesn't support parsing of syntax used in net_mgmt requests:
 *     extern int net_mgmt_##_mgmt_request(
 *         uint32_t mgmt_request, struct net_if *iface, void *data, size_t len)
 */
void __cmock_net_mgmt_NET_REQUEST_WIFI_SCAN_ExpectAndReturn(int retval)
{
	net_mgmt_NET_REQUEST_WIFI_SCAN_retval = retval;
	net_mgmt_NET_REQUEST_WIFI_SCAN_check_params = false;
}

void net_mgmt_NET_REQUEST_WIFI_SCAN_ExpectParamsAndReturn(
	const struct wifi_scan_params *expected, int retval)
{
	net_mgmt_NET_REQUEST_WIFI_SCAN_retval = retval;
	net_mgmt_NET_REQUEST_WIFI_SCAN_check_params = true;
	net_mgmt_NET_REQUEST_WIFI_SCAN_expected_params = *expected;
}

static void assert_wifi_scan_params_equal(const struct wifi_scan_params *a,
					  const struct wifi_scan_params *b)
{
	TEST_ASSERT_EQUAL(a->scan_type, b->scan_type);
	TEST_ASSERT_EQUAL(a->bands, b->bands);
	TEST_ASSERT_EQUAL(a->dwell_time_active, b->dwell_time_active);
	TEST_ASSERT_EQUAL(a->dwell_time_passive, b->dwell_time_passive);
	TEST_ASSERT_EQUAL(a->max_bss_cnt, b->max_bss_cnt);

	for (int i = 0; i < ARRAY_SIZE(a->band_chan); i++) {
		TEST_ASSERT_EQUAL(a->band_chan[i].band, b->band_chan[i].band);
		TEST_ASSERT_EQUAL(a->band_chan[i].channel, b->band_chan[i].channel);
	}
}

int net_mgmt_NET_REQUEST_WIFI_SCAN(
	uint64_t mgmt_request,
	struct net_if *iface,
	void *data,
	size_t len)
{
	struct wifi_scan_params *params = data;

	TEST_ASSERT_EQUAL(false, net_mgmt_NET_REQUEST_WIFI_SCAN_occurred);

	TEST_ASSERT_EQUAL(NET_REQUEST_WIFI_SCAN, mgmt_request);
	TEST_ASSERT_EQUAL_PTR(&wifi_iface, iface);
	TEST_ASSERT_NOT_NULL(data);
	TEST_ASSERT_EQUAL(sizeof(struct wifi_scan_params), len);

	if (net_mgmt_NET_REQUEST_WIFI_SCAN_check_params) {
		assert_wifi_scan_params_equal(params,
					      &net_mgmt_NET_REQUEST_WIFI_SCAN_expected_params);
	} else {
		struct wifi_scan_params defaults = {0};

		defaults.scan_type = WIFI_SCAN_TYPE_ACTIVE;
		assert_wifi_scan_params_equal(params, &defaults);
	}

	net_mgmt_NET_REQUEST_WIFI_SCAN_occurred = true;

	return net_mgmt_NET_REQUEST_WIFI_SCAN_retval;
}

#endif /* defined(CONFIG_LOCATION_METHOD_WIFI) */

static struct location_event_data test_location_event_data[5] = {0};
static struct nrf_modem_gnss_pvt_data_frame test_pvt_data = {0};
static int location_cb_occurred;
static int location_cb_expected;
static int location_cb_occurred_2;
static int location_cb_expected_2;

K_SEM_DEFINE(event_handler_called_sem, 0, 1);
K_SEM_DEFINE(event_handler_called_sem_2, 0, 1);

/* Strings for GNSS positioning */
#if !defined(CONFIG_TEST_LOCATION_TEST_AGNSS)
static const char xmonitor_resp[] =
	"%XMONITOR: 1,\"Operator\",\"OP\",\"20065\",\"0140\",7,20,\"001F8414\","
	"334,6200,66,44,\"\","
	"\"11100000\",\"00010011\",\"01001001\"";

static const char xmonitor_resp_psm_on[] =
	"%XMONITOR: 1,\"Operator\",\"OP\",\"20065\",\"0140\",7,20,\"001F8414\","
	"334,6200,66,44,\"\","
	"\"00100001\",\"00101001\",\"01001001\"";
#endif

#if !defined(CONFIG_LOCATION_SERVICE_EXTERNAL)
/* PDN active response */
static const char cgact_resp_active[] = "+CGACT: 0,1";
#endif

/* Strings for cellular positioning */
static const char ncellmeas_resp_pci1[] =
	"%NCELLMEAS:0,\"00011B07\",\"26295\",\"00B7\",2300,7,63,31,"
	"150344527,2300,8,60,29,0,2400,11,55,26,184\r\n";

#if !defined(CONFIG_LOCATION_METHOD_WIFI) && !defined(CONFIG_LOCATION_SERVICE_EXTERNAL)

static const char ncellmeas_resp_gci1[] =
	"%NCELLMEAS:0,\"00011B07\",\"26295\",\"00B7\",10512,9034,2300,7,63,31,150344527,1,0,"
	"\"00011B08\",\"26295\",\"00B7\",65535,0,2300,9,62,30,150345527,0,0\r\n";

static const char ncellmeas_resp_gci5[] =
	"%NCELLMEAS:0,\"00011B07\",\"26295\",\"00B7\",10512,9034,2300,7,63,31,150344527,1,0,"
	"\"00011B66\",\"26287\",\"00C3\",65535,0,4300,6,71,30,150345527,0,0,"
	"\"0002ABCD\",\"26287\",\"00C3\",65535,0,4300,6,71,30,150345527,0,0,"
	"\"00103425\",\"26244\",\"0056\",65535,0,6400,6,71,30,150345527,0,0,"
	"\"00076543\",\"26256\",\"00C3\",65535,0,62000,6,71,30,150345527,0,0,"
	"\"00011B08\",\"26295\",\"00B7\",65535,0,2300,9,62,30,150345527,0,0\r\n";
#endif


/* at_monitor_dispatch() is implemented in at_monitor library and
 * we'll call it directly to fake received AT commands/notifications
 */
extern void at_monitor_dispatch(const char *at_notif);
/* method_gnss_event_handler() is implemented in the library and we'll call it directly
 * to fake received GNSS event.
 */
extern void method_gnss_event_handler(int event);

/* scan_wifi_net_mgmt_event_handler() is implemented in the library and we'll call it directly
 * to fake received Wi-Fi scan results.
 */
extern void scan_wifi_net_mgmt_event_handler(
	struct net_mgmt_event_callback *cb,
	uint64_t mgmt_event,
	struct net_if *iface);

static void helper_location_data_clear(void)
{
	memset(&test_location_event_data, 0, sizeof(test_location_event_data));
	memset(&test_pvt_data, 0, sizeof(test_pvt_data));
}

void setUp(void)
{
	helper_location_data_clear();
	location_cb_occurred = 0;
	location_cb_expected = 0;
	location_cb_occurred_2 = 0;
	location_cb_expected_2 = 0;
	k_sem_reset(&event_handler_called_sem);
	k_sem_reset(&event_handler_called_sem_2);

#if defined(CONFIG_LOCATION_METHOD_WIFI)
	net_mgmt_NET_REQUEST_WIFI_SCAN_retval = -1;
	net_mgmt_NET_REQUEST_WIFI_SCAN_expected = false;
	net_mgmt_NET_REQUEST_WIFI_SCAN_occurred = false;
	net_mgmt_NET_REQUEST_WIFI_SCAN_check_params = false;
	memset(&net_mgmt_NET_REQUEST_WIFI_SCAN_expected_params, 0,
	       sizeof(net_mgmt_NET_REQUEST_WIFI_SCAN_expected_params));
#endif
	mock_nrf_modem_at_Init();
}

void tearDown(void)
{
	int err;

	if (location_cb_expected != location_cb_occurred) {
		/* Wait for location_event_handler call for 3 seconds.
		 * If it doesn't happen, next assert will fail the test.
		 */
		err = k_sem_take(&event_handler_called_sem, K_SECONDS(3));
		TEST_ASSERT_EQUAL(0, err);
	}
	TEST_ASSERT_EQUAL(location_cb_expected, location_cb_occurred);

	if (location_cb_expected_2 != location_cb_occurred_2) {
		/* Wait for location_event_handler_2 call for 3 seconds.
		 * If it doesn't happen, next assert will fail the test.
		 */
		err = k_sem_take(&event_handler_called_sem_2, K_SECONDS(3));
		TEST_ASSERT_EQUAL(0, err);
	}
	TEST_ASSERT_EQUAL(location_cb_expected_2, location_cb_occurred_2);
#if defined(CONFIG_LOCATION_METHOD_WIFI)
	TEST_ASSERT_EQUAL(net_mgmt_NET_REQUEST_WIFI_SCAN_expected,
		net_mgmt_NET_REQUEST_WIFI_SCAN_occurred);
#endif
	k_sleep(K_MSEC(1));

	mock_nrf_modem_at_Verify();
}

#if defined(CONFIG_LOCATION_SERVICE_EXTERNAL)
static void agnss_request_verify(
	const struct nrf_modem_gnss_agnss_data_frame *expected,
	const struct nrf_modem_gnss_agnss_data_frame *request)
{
	TEST_ASSERT_EQUAL_HEX32(expected->data_flags, request->data_flags);
	TEST_ASSERT_EQUAL(expected->system_count, request->system_count);

	for (int i = 0; i < expected->system_count; i++) {
		TEST_ASSERT_EQUAL(expected->system[i].system_id, request->system[i].system_id);
		TEST_ASSERT_EQUAL_HEX64(
			expected->system[i].sv_mask_ephe, request->system[i].sv_mask_ephe);
		TEST_ASSERT_EQUAL_HEX64(
			expected->system[i].sv_mask_alm, request->system[i].sv_mask_alm);
	}
}
#endif

static void location_event_data_verify(
	const struct location_event_data *expected,
	const struct location_event_data *event_data)
{
	TEST_ASSERT_EQUAL(expected->id, event_data->id);
	TEST_ASSERT_EQUAL(expected->method, event_data->method);

	switch (event_data->id) {
	case LOCATION_EVT_LOCATION:
		TEST_ASSERT_EQUAL(expected->location.latitude, event_data->location.latitude);
		TEST_ASSERT_EQUAL(expected->location.longitude, event_data->location.longitude);
		TEST_ASSERT_EQUAL(expected->location.accuracy, event_data->location.accuracy);
		TEST_ASSERT_EQUAL(
			expected->location.datetime.valid,
			event_data->location.datetime.valid);

		/* Datetime verification is skipped if it's not valid.
		 * Cellular timestamps will be set but it's marked invalid because
		 * CONFIG_DATE_TIME=n. We cannot verify it anyway because it's read at runtime.
		 */
		if (event_data->location.datetime.valid) {
			TEST_ASSERT_EQUAL(
				expected->location.datetime.year,
				event_data->location.datetime.year);
			TEST_ASSERT_EQUAL(
				expected->location.datetime.month,
				event_data->location.datetime.month);
			TEST_ASSERT_EQUAL(
				expected->location.datetime.day,
				event_data->location.datetime.day);
			TEST_ASSERT_EQUAL(
				expected->location.datetime.hour,
				event_data->location.datetime.hour);
			TEST_ASSERT_EQUAL(
				expected->location.datetime.minute,
				event_data->location.datetime.minute);
			TEST_ASSERT_EQUAL(
				expected->location.datetime.second,
				event_data->location.datetime.second);
			TEST_ASSERT_EQUAL(
				expected->location.datetime.ms,
				event_data->location.datetime.ms);
		}
#if defined(CONFIG_LOCATION_DATA_DETAILS)
		TEST_ASSERT_GREATER_THAN_UINT32(
			0, event_data->location.details.elapsed_time_method);

		if (expected->method == LOCATION_METHOD_GNSS) {
			TEST_ASSERT_EQUAL(
				expected->location.details.gnss.satellites_tracked,
				event_data->location.details.gnss.satellites_tracked);
			TEST_ASSERT_EQUAL(
				expected->location.details.gnss.satellites_used,
				event_data->location.details.gnss.satellites_used);
			TEST_ASSERT_GREATER_THAN_UINT32(
				0, event_data->location.details.gnss.elapsed_time_gnss);
			TEST_ASSERT_EQUAL(
				expected->location.details.gnss.pvt_data.flags,
				event_data->location.details.gnss.pvt_data.flags);
			TEST_ASSERT_EQUAL_DOUBLE(
				expected->location.details.gnss.pvt_data.latitude,
				event_data->location.details.gnss.pvt_data.latitude);
			TEST_ASSERT_EQUAL_DOUBLE(
				expected->location.details.gnss.pvt_data.longitude,
				event_data->location.details.gnss.pvt_data.longitude);
			TEST_ASSERT_EQUAL_DOUBLE(
				expected->location.details.gnss.pvt_data.accuracy,
				event_data->location.details.gnss.pvt_data.accuracy);
			TEST_ASSERT_EQUAL(
				expected->location.details.gnss.pvt_data.datetime.year,
				event_data->location.details.gnss.pvt_data.datetime.year);
			TEST_ASSERT_EQUAL(
				expected->location.details.gnss.pvt_data.datetime.month,
				event_data->location.details.gnss.pvt_data.datetime.month);
			TEST_ASSERT_EQUAL(
				expected->location.details.gnss.pvt_data.datetime.day,
				event_data->location.details.gnss.pvt_data.datetime.day);
			TEST_ASSERT_EQUAL(
				expected->location.details.gnss.pvt_data.datetime.hour,
				event_data->location.details.gnss.pvt_data.datetime.hour);
			TEST_ASSERT_EQUAL(
				expected->location.details.gnss.pvt_data.datetime.minute,
				event_data->location.details.gnss.pvt_data.datetime.minute);
			TEST_ASSERT_EQUAL(
				expected->location.details.gnss.pvt_data.datetime.seconds,
				event_data->location.details.gnss.pvt_data.datetime.seconds);
			TEST_ASSERT_EQUAL(
				expected->location.details.gnss.pvt_data.datetime.ms,
				event_data->location.details.gnss.pvt_data.datetime.ms);
		}

		if (expected->method == LOCATION_METHOD_CELLULAR) {
			TEST_ASSERT_EQUAL(
				expected->location.details.cellular.ncells_count,
				event_data->location.details.cellular.ncells_count);
			TEST_ASSERT_EQUAL(
				expected->location.details.cellular.gci_cells_count,
				event_data->location.details.cellular.gci_cells_count);
		}

#if defined(CONFIG_LOCATION_METHOD_WIFI)
		if (expected->method == LOCATION_METHOD_WIFI) {
			TEST_ASSERT_EQUAL(
				expected->location.details.wifi.ap_count,
				event_data->location.details.wifi.ap_count);
		}
#endif
#endif
		break;
	case LOCATION_EVT_TIMEOUT:
	case LOCATION_EVT_ERROR:
		/* TODO: Verify data: event_data->error.details*/
		break;
	case LOCATION_EVT_GNSS_ASSISTANCE_REQUEST:
#if defined(CONFIG_LOCATION_SERVICE_EXTERNAL)
		/* A request always contains at least GPS, so zero system count in the expected
		 * data means that the test doesn't verify the request.
		 */
		if (expected->agnss_request.system_count > 0) {
			agnss_request_verify(&expected->agnss_request, &event_data->agnss_request);
		}
#endif
		break;
	case LOCATION_EVT_CLOUD_LOCATION_EXT_REQUEST:
		/* TODO: Verify data: event_data->cloud_location_request*/
		break;
	default:
		break;
	}

}

static void location_event_handler(const struct location_event_data *event_data)
{
	struct location_event_data *expected = &test_location_event_data[location_cb_occurred];

	location_event_data_verify(expected, event_data);

	location_cb_occurred++;

	k_sleep(K_MSEC(1));
	k_sem_give(&event_handler_called_sem);
}

/* 2nd event handler to test multiple event handlers. */
static void location_event_handler_2(const struct location_event_data *event_data)
{
	struct location_event_data *expected = &test_location_event_data[location_cb_occurred_2];

	location_event_data_verify(expected, event_data);

	location_cb_occurred_2++;

	k_sleep(K_MSEC(1));
	k_sem_give(&event_handler_called_sem_2);
}

/********* LOCATION INIT TESTS ***********************/

/* We need to test first init failures as initialization procedure cannot be made again
 * with different conditions once it's complete because there is no uninitialization function.
 */

/* Test event handler registration:
 * - Register NULL handler
 * - Deregister NULL handler
 * - Deregistration before handler is registered
 * - Register two handlers
 * - Deregister two handlers
 */
void test_location_handler_register(void)
{
	int ret;

	ret = location_handler_register(NULL);
	TEST_ASSERT_EQUAL(-EINVAL, ret);
	ret = location_handler_deregister(NULL);
	TEST_ASSERT_EQUAL(-EINVAL, ret);

	ret = location_handler_deregister(location_event_handler);
	TEST_ASSERT_EQUAL(-EINVAL, ret);
	ret = location_handler_register(location_event_handler);
	TEST_ASSERT_EQUAL(0, ret);
	ret = location_handler_register(location_event_handler_2);
	TEST_ASSERT_EQUAL(0, ret);
	ret = location_handler_deregister(location_event_handler);
	TEST_ASSERT_EQUAL(0, ret);
	ret = location_handler_deregister(location_event_handler_2);
	TEST_ASSERT_EQUAL(0, ret);
}

/* Test failure in setting gnss event handler. */
void test_location_init_fail_gnss_event_handler_set(void)
{
	int ret;

	__cmock_nrf_modem_gnss_event_handler_set_ExpectAndReturn(
		&method_gnss_event_handler,
		-EPERM);

	ret = location_init(location_event_handler);
	TEST_ASSERT_EQUAL(-EPERM, ret);
}

/* Test failure in setting NULL location event handler. */
void test_location_init_fail_event_handler_set(void)
{
	int ret;

	ret = location_init(NULL);
	TEST_ASSERT_EQUAL(-EINVAL, ret);
}

/* Test operations before initialization:
 * - location request
 * - cancel
 */
void test_location_operations_before_init(void)
{
	int ret;

	ret = location_request(NULL);
	TEST_ASSERT_EQUAL(-EPERM, ret);

	ret = location_request_cancel();
	TEST_ASSERT_EQUAL(-EPERM, ret);
}

/* Test successful initialization. */
void test_location_init(void)
{
	int ret;

	__cmock_nrf_modem_gnss_event_handler_set_ExpectAndReturn(&method_gnss_event_handler, 0);
	// TODO: Change Ignores to Expects
	__cmock_modem_key_mgmt_exists_IgnoreAndReturn(0);
	__cmock_modem_key_mgmt_write_IgnoreAndReturn(0);

#if !defined(CONFIG_TEST_LOCATION_TEST_AGNSS)
	__mock_nrf_modem_at_printf_ExpectAndReturn("AT%XMODEMSLEEP=1,0,10240", 0);
#endif

#if defined(CONFIG_LOCATION_METHOD_WIFI)
	/* __cmock_device_get_binding_ExpectAndReturn is not called for an unknown reason.
	 * __syscall in the function declaration may have something to do with it.
	 */
	__cmock_device_is_ready_IgnoreAndReturn(true);
	__cmock_net_if_lookup_by_dev_IgnoreAndReturn(&wifi_iface);
	__cmock_net_mgmt_init_event_callback_Ignore();
	__cmock_net_mgmt_add_event_callback_Ignore();

#endif
	ret = location_init(location_event_handler);
	TEST_ASSERT_EQUAL(0, ret);
}

/* Test location_method_str() function. */
void test_location_method_str(void)
{
	const char *method;

	method = location_method_str(LOCATION_METHOD_CELLULAR);
	TEST_ASSERT_EQUAL_STRING("Cellular", method);

	method = location_method_str(LOCATION_METHOD_GNSS);
	TEST_ASSERT_EQUAL_STRING("GNSS", method);

	method = location_method_str(LOCATION_METHOD_WIFI);
	TEST_ASSERT_EQUAL_STRING("Wi-Fi", method);

	method = location_method_str(99);
	TEST_ASSERT_EQUAL_STRING("Unknown", method);
}

/********* GNSS POSITIONING TESTS ***********************/

char test_agnss_data[] = "test agnss data";

int nrf_cloud_coap_agnss_data_get_Stub(
	struct nrf_cloud_coap_agnss_request const *const request,
	struct nrf_cloud_coap_agnss_result *result,
	int NumCalls)
{
	struct nrf_modem_gnss_agnss_data_frame test_agnss_request = {
		.data_flags = 0x3f,
		.system_count = 2,
		.system = {
			{
				.system_id = NRF_MODEM_GNSS_SYSTEM_GPS,
				.sv_mask_ephe = 0xffffffff,
				.sv_mask_alm = 0xffffffff
			},
			{
				.system_id = NRF_MODEM_GNSS_SYSTEM_QZSS,
				.sv_mask_ephe = 0x3ff,
				.sv_mask_alm = 0x3ff
			}
		}
	};

	TEST_ASSERT_EQUAL(NRF_CLOUD_COAP_AGNSS_REQ_CUSTOM, request->type);
	TEST_ASSERT_EQUAL(false, request->filtered);
	TEST_ASSERT_EQUAL(0, request->mask_angle);
	/* TODO: request->net_info not checked at the moment but could be done */

	TEST_ASSERT_EQUAL(test_agnss_request.data_flags, request->agnss_req->data_flags);
	TEST_ASSERT_EQUAL(test_agnss_request.system_count, request->agnss_req->system_count);
	TEST_ASSERT_EQUAL(
		test_agnss_request.system[0].system_id,
		request->agnss_req->system[0].system_id);
	TEST_ASSERT_EQUAL(
		test_agnss_request.system[0].sv_mask_ephe,
		request->agnss_req->system[0].sv_mask_ephe);
	TEST_ASSERT_EQUAL(
		test_agnss_request.system[0].sv_mask_alm,
		request->agnss_req->system[0].sv_mask_alm);
	TEST_ASSERT_EQUAL(
		test_agnss_request.system[1].system_id,
		request->agnss_req->system[1].system_id);
	TEST_ASSERT_EQUAL(
		test_agnss_request.system[1].sv_mask_ephe,
		request->agnss_req->system[1].sv_mask_ephe);
	TEST_ASSERT_EQUAL(
		test_agnss_request.system[1].sv_mask_alm,
		request->agnss_req->system[1].sv_mask_alm);

	memcpy(result->buf, test_agnss_data, sizeof(test_agnss_data));
	result->agnss_sz = sizeof(test_agnss_data);

	return 0;
}

/* Test that no A-GNSS data is requested when less than 3 GPS satellites have expired
 * ephemerides, even when all other data is expired.
 */
void test_location_gnss_agnss_no_request(void)
{
	int err;
	struct location_config config = { 0 };
	enum location_method methods[] = {LOCATION_METHOD_GNSS};

#if !defined(CONFIG_TEST_LOCATION_TEST_AGNSS)
	TEST_IGNORE();
#endif

	location_config_defaults_set(&config, 1, methods);

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_STARTED;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_GNSS;
	location_cb_expected++;
#endif

	test_pvt_data.flags = NRF_MODEM_GNSS_PVT_FLAG_FIX_VALID;
	test_pvt_data.latitude = 61.005;
	test_pvt_data.longitude = -45.997;
	test_pvt_data.accuracy = 15.83;
	test_pvt_data.datetime.year = 2021;
	test_pvt_data.datetime.month = 8;
	test_pvt_data.datetime.day = 13;
	test_pvt_data.datetime.hour = 12;
	test_pvt_data.datetime.minute = 34;
	test_pvt_data.datetime.seconds = 56;
	test_pvt_data.datetime.ms = 789;
	test_pvt_data.sv[0].sv = 2;
	test_pvt_data.sv[0].flags = NRF_MODEM_GNSS_SV_FLAG_USED_IN_FIX;
	test_pvt_data.sv[1].sv = 4;
	test_pvt_data.sv[1].flags = NRF_MODEM_GNSS_SV_FLAG_USED_IN_FIX;
	test_pvt_data.sv[2].sv = 6;
	test_pvt_data.sv[2].flags = NRF_MODEM_GNSS_SV_FLAG_USED_IN_FIX;
	test_pvt_data.sv[3].sv = 8;
	test_pvt_data.sv[3].flags = NRF_MODEM_GNSS_SV_FLAG_USED_IN_FIX;
	test_pvt_data.sv[4].sv = 10;
	test_pvt_data.sv[4].flags = NRF_MODEM_GNSS_SV_FLAG_USED_IN_FIX;

	test_location_event_data[location_cb_expected].id = LOCATION_EVT_LOCATION;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_GNSS;
	test_location_event_data[location_cb_expected].location.latitude = 61.005;
	test_location_event_data[location_cb_expected].location.longitude = -45.997;
	test_location_event_data[location_cb_expected].location.accuracy = 15.83;
	test_location_event_data[location_cb_expected].location.datetime.valid = true;
	test_location_event_data[location_cb_expected].location.datetime.year = 2021;
	test_location_event_data[location_cb_expected].location.datetime.month = 8;
	test_location_event_data[location_cb_expected].location.datetime.day = 13;
	test_location_event_data[location_cb_expected].location.datetime.hour = 12;
	test_location_event_data[location_cb_expected].location.datetime.minute = 34;
	test_location_event_data[location_cb_expected].location.datetime.second = 56;
	test_location_event_data[location_cb_expected].location.datetime.ms = 789;
#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].location.details.gnss.satellites_tracked = 5;
	test_location_event_data[location_cb_expected].location.details.gnss.satellites_used = 5;
	test_location_event_data[location_cb_expected].location.details.gnss.pvt_data =
		test_pvt_data;
#endif
	location_cb_expected++;

	__cmock_nrf_modem_gnss_event_handler_set_ExpectAndReturn(&method_gnss_event_handler, 0);

	/* The expiry times are in minutes. Most of the data types are considered expired when
	 * there's less than 80 minutes left.
	 */
	struct nrf_modem_gnss_agnss_expiry agnss_expiry = {
		/* All generic assistance data is expired. */
		.data_flags =
			NRF_MODEM_GNSS_AGNSS_GPS_UTC_REQUEST |
			NRF_MODEM_GNSS_AGNSS_KLOBUCHAR_REQUEST |
			NRF_MODEM_GNSS_AGNSS_NEQUICK_REQUEST |
			NRF_MODEM_GNSS_AGNSS_POSITION_REQUEST |
			NRF_MODEM_GNSS_AGNSS_INTEGRITY_REQUEST,
		.utc_expiry = 50, /* expired */
		.klob_expiry = 50, /* expired */
		.neq_expiry = 50, /* expired */
		.integrity_expiry = 50, /* expired */
		.position_expiry = 0, /* expired, no expiry threshold used for position */
		.sv_count = 32 + 10 /* expired */
	};

	/* Two GPS satellites have expired ephemerides, all GPS satellites have expired almanacs. */
	for (int i = 0; i < 32; i++) {
		agnss_expiry.sv[i].sv_id = i + 1;
		agnss_expiry.sv[i].system_id = NRF_MODEM_GNSS_SYSTEM_GPS;
		agnss_expiry.sv[i].ephe_expiry = 120; /* valid */
		agnss_expiry.sv[i].alm_expiry = 50; /* expired */
	}
	agnss_expiry.sv[0].ephe_expiry = 50; /* expired */
	agnss_expiry.sv[1].ephe_expiry = 50; /* expired */

	/* All QZSS satellites have expired ephemerides and almanacs. */
	for (int i = 0; i < 10; i++) {
		agnss_expiry.sv[i + 32].sv_id = i + 1;
		agnss_expiry.sv[i + 32].system_id = NRF_MODEM_GNSS_SYSTEM_QZSS;
		/* No expiry threshold used for QZSS. */
		agnss_expiry.sv[i + 32].ephe_expiry = 0; /* expired */
		agnss_expiry.sv[i + 32].alm_expiry = 0; /* expired */
	}

	__cmock_nrf_modem_gnss_agnss_expiry_get_ExpectAndReturn(NULL, 0);
	__cmock_nrf_modem_gnss_agnss_expiry_get_IgnoreArg_agnss_expiry();
	__cmock_nrf_modem_gnss_agnss_expiry_get_ReturnMemThruPtr_agnss_expiry(
		&agnss_expiry, sizeof(agnss_expiry));

	__cmock_nrf_modem_gnss_fix_interval_set_ExpectAndReturn(1, 0);
	__cmock_nrf_modem_gnss_use_case_set_ExpectAndReturn(
		NRF_MODEM_GNSS_USE_CASE_MULTIPLE_HOT_START, 0);
	__cmock_nrf_modem_gnss_start_ExpectAndReturn(0);

	__mock_nrf_modem_at_scanf_ExpectAndReturn(
		"AT%XSYSTEMMODE?", "%%XSYSTEMMODE: %d,%d,%d,%d,%d,%d", 4);
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* LTE-M support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* NB-IoT support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* GNSS support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(0); /* LTE preference */

	err = location_request(&config);
	TEST_ASSERT_EQUAL(0, err);
	k_sleep(K_MSEC(1));

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	err = k_sem_take(&event_handler_called_sem, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);
#endif

	/* An event other than NRF_MODEM_GNSS_EVT_PVT to see that no actions are done */
	method_gnss_event_handler(NRF_MODEM_GNSS_EVT_FIX);
	k_sleep(K_MSEC(1));

	__cmock_nrf_modem_gnss_read_ExpectAndReturn(
		NULL, sizeof(test_pvt_data), NRF_MODEM_GNSS_DATA_PVT, 0);
	__cmock_nrf_modem_gnss_read_IgnoreArg_buf();
	__cmock_nrf_modem_gnss_read_ReturnMemThruPtr_buf(&test_pvt_data, sizeof(test_pvt_data));
	__cmock_nrf_modem_gnss_stop_ExpectAndReturn(0);
	method_gnss_event_handler(NRF_MODEM_GNSS_EVT_PVT);
	k_sleep(K_MSEC(1));
}

#if defined(CONFIG_LOCATION_SERVICE_EXTERNAL)
#define TEST_GAL_SV_MASK 0xfffffffffULL

/* Performs a GNSS location request where GNSS reports the given A-GNSS expiry times and
 * verifies that the expected A-GNSS data request is made.
 *
 * LTE is reported as not registered, so that the A-GNSS request timestamp is not stored and
 * the A-GNSS request rate limiting doesn't affect the following tests.
 */
static void helper_location_gnss_agnss_request(
	struct nrf_modem_gnss_agnss_expiry *agnss_expiry,
	const struct nrf_modem_gnss_agnss_data_frame *expected_request)
{
	int err;
	struct location_config config = { 0 };
	enum location_method methods[] = {LOCATION_METHOD_GNSS};

	location_config_defaults_set(&config, 1, methods);

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_STARTED;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_GNSS;
	location_cb_expected++;
#endif

	test_location_event_data[location_cb_expected].id = LOCATION_EVT_GNSS_ASSISTANCE_REQUEST;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_GNSS;
	test_location_event_data[location_cb_expected].agnss_request = *expected_request;
	location_cb_expected++;

	test_pvt_data.flags = NRF_MODEM_GNSS_PVT_FLAG_FIX_VALID;
	test_pvt_data.latitude = 61.005;
	test_pvt_data.longitude = -45.997;
	test_pvt_data.accuracy = 15.83;
	test_pvt_data.datetime.year = 2026;
	test_pvt_data.datetime.month = 11;
	test_pvt_data.datetime.day = 13;
	test_pvt_data.datetime.hour = 12;
	test_pvt_data.datetime.minute = 34;
	test_pvt_data.datetime.seconds = 56;
	test_pvt_data.datetime.ms = 789;
	test_pvt_data.sv[0].sv = 2;
	test_pvt_data.sv[0].flags = NRF_MODEM_GNSS_SV_FLAG_USED_IN_FIX;

	test_location_event_data[location_cb_expected].id = LOCATION_EVT_LOCATION;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_GNSS;
	test_location_event_data[location_cb_expected].location.latitude = 61.005;
	test_location_event_data[location_cb_expected].location.longitude = -45.997;
	test_location_event_data[location_cb_expected].location.accuracy = 15.83;
	test_location_event_data[location_cb_expected].location.datetime.valid = true;
	test_location_event_data[location_cb_expected].location.datetime.year = 2026;
	test_location_event_data[location_cb_expected].location.datetime.month = 11;
	test_location_event_data[location_cb_expected].location.datetime.day = 13;
	test_location_event_data[location_cb_expected].location.datetime.hour = 12;
	test_location_event_data[location_cb_expected].location.datetime.minute = 34;
	test_location_event_data[location_cb_expected].location.datetime.second = 56;
	test_location_event_data[location_cb_expected].location.datetime.ms = 789;
#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].location.details.gnss.satellites_tracked = 1;
	test_location_event_data[location_cb_expected].location.details.gnss.satellites_used = 1;
	test_location_event_data[location_cb_expected].location.details.gnss.pvt_data =
		test_pvt_data;
#endif
	location_cb_expected++;

	__cmock_nrf_modem_gnss_event_handler_set_ExpectAndReturn(&method_gnss_event_handler, 0);

	__cmock_nrf_modem_gnss_agnss_expiry_get_ExpectAndReturn(NULL, 0);
	__cmock_nrf_modem_gnss_agnss_expiry_get_IgnoreArg_agnss_expiry();
	__cmock_nrf_modem_gnss_agnss_expiry_get_ReturnMemThruPtr_agnss_expiry(
		agnss_expiry, sizeof(*agnss_expiry));

	__mock_nrf_modem_at_scanf_ExpectAndReturn(
		"AT+CEREG?", "+CEREG: %*u,%hu,%*[^,],\"%x\",", 2);
	__mock_nrf_modem_at_scanf_ReturnVarg_int(LTE_LC_NW_REG_NOT_REGISTERED); /* Status */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(0x10012002); /* Cell ID */

	__cmock_nrf_modem_gnss_fix_interval_set_ExpectAndReturn(1, 0);
	__cmock_nrf_modem_gnss_use_case_set_ExpectAndReturn(
		NRF_MODEM_GNSS_USE_CASE_MULTIPLE_HOT_START, 0);
	__cmock_nrf_modem_gnss_start_ExpectAndReturn(0);

	__mock_nrf_modem_at_scanf_ExpectAndReturn(
		"AT%XSYSTEMMODE?", "%%XSYSTEMMODE: %d,%d,%d,%d,%d,%d", 4);
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* LTE-M support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* NB-IoT support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* GNSS support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(0); /* LTE preference */

	err = location_request(&config);
	TEST_ASSERT_EQUAL(0, err);
	k_sleep(K_MSEC(1));

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	err = k_sem_take(&event_handler_called_sem, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);
#endif
	err = k_sem_take(&event_handler_called_sem, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);
	/* Let GNSS start before sending the PVT event. */
	k_sleep(K_MSEC(1));

	__cmock_nrf_modem_gnss_read_ExpectAndReturn(
		NULL, sizeof(test_pvt_data), NRF_MODEM_GNSS_DATA_PVT, 0);
	__cmock_nrf_modem_gnss_read_IgnoreArg_buf();
	__cmock_nrf_modem_gnss_read_ReturnMemThruPtr_buf(&test_pvt_data, sizeof(test_pvt_data));
	__cmock_nrf_modem_gnss_stop_ExpectAndReturn(0);
	method_gnss_event_handler(NRF_MODEM_GNSS_EVT_PVT);
	k_sleep(K_MSEC(1));
}
#endif /* CONFIG_LOCATION_SERVICE_EXTERNAL */

/* Test that when GNSS uses Galileo, Galileo ephemerides and almanacs are requested together with
 * GPS ephemerides and almanacs, and that expired GGTO triggers the request of all additional
 * assistance data.
 */
void test_location_gnss_agnss_galileo(void)
{
#if !defined(CONFIG_TEST_LOCATION_TEST_AGNSS) || !defined(CONFIG_LOCATION_SERVICE_EXTERNAL)
	TEST_IGNORE();
#else
	struct nrf_modem_gnss_agnss_expiry agnss_expiry = {
		.utc_expiry = 120, /* valid */
		.klob_expiry = 120, /* valid */
		.neq_expiry = 120, /* valid */
		.integrity_expiry = 120, /* valid */
		.position_expiry = 120, /* valid */
		.ggto_expiry = 50, /* expired */
		.sv_count = 5,
		.sv = {
			/* Three expired GPS ephes and almanacs are needed to trigger a request. */
			{
				.sv_id = 1,
				.system_id = NRF_MODEM_GNSS_SYSTEM_GPS,
				.ephe_expiry = 50, /* expired */
				.alm_expiry = 50 /* expired */
			},
			{
				.sv_id = 2,
				.system_id = NRF_MODEM_GNSS_SYSTEM_GPS,
				.ephe_expiry = 50, /* expired */
				.alm_expiry = 50 /* expired */
			},
			{
				.sv_id = 3,
				.system_id = NRF_MODEM_GNSS_SYSTEM_GPS,
				.ephe_expiry = 50, /* expired */
				.alm_expiry = 50 /* expired */
			},
			{
				.sv_id = 193,
				.system_id = NRF_MODEM_GNSS_SYSTEM_QZSS,
				.ephe_expiry = 120, /* valid */
				.alm_expiry = 120 /* valid */
			},
			/* Galileo ephes and almanacs are requested at the same time with GPS, when
			 * Galileo is used. It's enough to have one Galileo SV and data doesn't even
			 * have to be expired.
			 */
			{
				.sv_id = 1,
				.system_id = NRF_MODEM_GNSS_SYSTEM_GAL,
				.ephe_expiry = 120, /* valid */
				.alm_expiry = 120 /* valid */
			},
		}
	};
	struct nrf_modem_gnss_agnss_data_frame expected_request = {
		.data_flags =
			NRF_MODEM_GNSS_AGNSS_GPS_UTC_REQUEST |
			NRF_MODEM_GNSS_AGNSS_KLOBUCHAR_REQUEST |
			NRF_MODEM_GNSS_AGNSS_NEQUICK_REQUEST |
			NRF_MODEM_GNSS_AGNSS_GPS_SYS_TIME_AND_SV_TOW_REQUEST |
			NRF_MODEM_GNSS_AGNSS_POSITION_REQUEST |
			NRF_MODEM_GNSS_AGNSS_INTEGRITY_REQUEST |
			NRF_MODEM_GNSS_AGNSS_GGTO_REQUEST,
		.system_count = 3,
		.system = {
			{
				.system_id = NRF_MODEM_GNSS_SYSTEM_GPS,
				.sv_mask_ephe = 0xffffffff,
				.sv_mask_alm = 0xffffffff
			},
			{
				.system_id = NRF_MODEM_GNSS_SYSTEM_QZSS,
				.sv_mask_ephe = 0x3ff,
				.sv_mask_alm = 0x3ff
			},
			{
				.system_id = NRF_MODEM_GNSS_SYSTEM_GAL,
				.sv_mask_ephe = TEST_GAL_SV_MASK,
				.sv_mask_alm = TEST_GAL_SV_MASK
			},
		}
	};

	helper_location_gnss_agnss_request(&agnss_expiry, &expected_request);
#endif
}

/* Test that expired Galileo ephemerides trigger an A-GNSS request even when no GPS assistance
 * data is needed, and that QZSS ephemerides are requested together with Galileo ephemerides.
 */
void test_location_gnss_agnss_galileo_ephe_only(void)
{
#if !defined(CONFIG_TEST_LOCATION_TEST_AGNSS) || !defined(CONFIG_LOCATION_SERVICE_EXTERNAL)
	TEST_IGNORE();
#else
	struct nrf_modem_gnss_agnss_expiry agnss_expiry = {
		.utc_expiry = 120, /* valid */
		.klob_expiry = 120, /* valid */
		.neq_expiry = 120, /* valid */
		.integrity_expiry = 120, /* valid */
		.position_expiry = 120, /* valid */
		.ggto_expiry = 120, /* valid */
		.sv_count = 5,
		.sv = {
			{
				.sv_id = 1,
				.system_id = NRF_MODEM_GNSS_SYSTEM_GPS,
				.ephe_expiry = 120, /* valid */
				.alm_expiry = 120 /* valid */
			},
			{
				.sv_id = 193,
				.system_id = NRF_MODEM_GNSS_SYSTEM_QZSS,
				.ephe_expiry = 120, /* valid */
				.alm_expiry = 120 /* valid */
			},
			/* Three expired Galileo ephes are needed to trigger a request. */
			{
				.sv_id = 1,
				.system_id = NRF_MODEM_GNSS_SYSTEM_GAL,
				.ephe_expiry = 50, /* expired */
				.alm_expiry = 120 /* valid */
			},
			{
				.sv_id = 2,
				.system_id = NRF_MODEM_GNSS_SYSTEM_GAL,
				.ephe_expiry = 50, /* expired */
				.alm_expiry = 120 /* valid */
			},
			{
				.sv_id = 36,
				.system_id = NRF_MODEM_GNSS_SYSTEM_GAL,
				.ephe_expiry = 50, /* expired */
				.alm_expiry = 120 /* valid */
			},
		}
	};
	struct nrf_modem_gnss_agnss_data_frame expected_request = {
		.data_flags = 0,
		.system_count = 3,
		.system = {
			{
				.system_id = NRF_MODEM_GNSS_SYSTEM_GPS,
				.sv_mask_ephe = 0x0,
				.sv_mask_alm = 0x0
			},
			{
				.system_id = NRF_MODEM_GNSS_SYSTEM_QZSS,
				.sv_mask_ephe = 0x3ff,
				.sv_mask_alm = 0x0
			},
			{
				.system_id = NRF_MODEM_GNSS_SYSTEM_GAL,
				.sv_mask_ephe = TEST_GAL_SV_MASK,
				.sv_mask_alm = 0x0
			},
		}
	};

	helper_location_gnss_agnss_request(&agnss_expiry, &expected_request);
#endif
}

/* Test that no Galileo assistance data or GGTO is requested when GNSS doesn't support Galileo,
 * that is, GNSS doesn't report expiry times for Galileo satellites.
 */
void test_location_gnss_agnss_galileo_not_supported(void)
{
#if !defined(CONFIG_TEST_LOCATION_TEST_AGNSS) || !defined(CONFIG_LOCATION_SERVICE_EXTERNAL)
	TEST_IGNORE();
#else
	struct nrf_modem_gnss_agnss_expiry agnss_expiry = {
		.utc_expiry = 120, /* valid */
		.klob_expiry = 120, /* valid */
		.neq_expiry = 120, /* valid */
		.integrity_expiry = 120, /* valid */
		.position_expiry = 0, /* expired */
		.ggto_expiry = 0, /* expired, but ignored because Galileo is not supported */
		.sv_count = 3,
		.sv = {
			{
				.sv_id = 1,
				.system_id = NRF_MODEM_GNSS_SYSTEM_GPS,
				.ephe_expiry = 50, /* expired */
				.alm_expiry = 50 /* expired */
			},
			{
				.sv_id = 2,
				.system_id = NRF_MODEM_GNSS_SYSTEM_GPS,
				.ephe_expiry = 50, /* expired */
				.alm_expiry = 50 /* expired */
			},
			{
				.sv_id = 3,
				.system_id = NRF_MODEM_GNSS_SYSTEM_GPS,
				.ephe_expiry = 50, /* expired */
				.alm_expiry = 50 /* expired */
			},
		}
	};
	struct nrf_modem_gnss_agnss_data_frame expected_request = {
		.data_flags =
			NRF_MODEM_GNSS_AGNSS_GPS_UTC_REQUEST |
			NRF_MODEM_GNSS_AGNSS_KLOBUCHAR_REQUEST |
			NRF_MODEM_GNSS_AGNSS_NEQUICK_REQUEST |
			NRF_MODEM_GNSS_AGNSS_GPS_SYS_TIME_AND_SV_TOW_REQUEST |
			NRF_MODEM_GNSS_AGNSS_POSITION_REQUEST |
			NRF_MODEM_GNSS_AGNSS_INTEGRITY_REQUEST,
		.system_count = 1,
		.system = {
			{
				.system_id = NRF_MODEM_GNSS_SYSTEM_GPS,
				.sv_mask_ephe = 0xffffffff,
				.sv_mask_alm = 0xffffffff
			},
		}
	};

	helper_location_gnss_agnss_request(&agnss_expiry, &expected_request);
#endif
}

/* Test successful GNSS location request. */
void test_location_gnss(void)
{
	int err;
	struct location_config config = { 0 };
	enum location_method methods[] = {LOCATION_METHOD_GNSS};

	location_config_defaults_set(&config, 1, methods);
	config.methods[0].gnss.timeout = 120 * MSEC_PER_SEC;
	config.methods[0].gnss.accuracy = LOCATION_ACCURACY_NORMAL;

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_STARTED;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_GNSS;
	location_cb_expected++;
#endif

#if defined(CONFIG_LOCATION_SERVICE_EXTERNAL) && defined(CONFIG_TEST_LOCATION_TEST_AGNSS)
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_GNSS_ASSISTANCE_REQUEST;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_GNSS;
	location_cb_expected++;
#endif
	test_pvt_data.flags = NRF_MODEM_GNSS_PVT_FLAG_FIX_VALID;
	test_pvt_data.latitude = 61.005;
	test_pvt_data.longitude = -45.997;
	test_pvt_data.accuracy = 15.83;
	test_pvt_data.datetime.year = 2021;
	test_pvt_data.datetime.month = 8;
	test_pvt_data.datetime.day = 13;
	test_pvt_data.datetime.hour = 12;
	test_pvt_data.datetime.minute = 34;
	test_pvt_data.datetime.seconds = 56;
	test_pvt_data.datetime.ms = 789;
	test_pvt_data.sv[0].sv = 2;
	test_pvt_data.sv[0].flags = NRF_MODEM_GNSS_SV_FLAG_USED_IN_FIX;
	test_pvt_data.sv[1].sv = 4;
	test_pvt_data.sv[1].flags = NRF_MODEM_GNSS_SV_FLAG_USED_IN_FIX;
	test_pvt_data.sv[2].sv = 6;
	test_pvt_data.sv[2].flags = NRF_MODEM_GNSS_SV_FLAG_USED_IN_FIX;
	test_pvt_data.sv[3].sv = 8;
	test_pvt_data.sv[3].flags = NRF_MODEM_GNSS_SV_FLAG_USED_IN_FIX;
	test_pvt_data.sv[4].sv = 10;
	test_pvt_data.sv[4].flags = NRF_MODEM_GNSS_SV_FLAG_USED_IN_FIX;

	test_location_event_data[location_cb_expected].id = LOCATION_EVT_LOCATION;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_GNSS;
	test_location_event_data[location_cb_expected].location.latitude = 61.005;
	test_location_event_data[location_cb_expected].location.longitude = -45.997;
	test_location_event_data[location_cb_expected].location.accuracy = 15.83;
	test_location_event_data[location_cb_expected].location.datetime.valid = true;
	test_location_event_data[location_cb_expected].location.datetime.year = 2021;
	test_location_event_data[location_cb_expected].location.datetime.month = 8;
	test_location_event_data[location_cb_expected].location.datetime.day = 13;
	test_location_event_data[location_cb_expected].location.datetime.hour = 12;
	test_location_event_data[location_cb_expected].location.datetime.minute = 34;
	test_location_event_data[location_cb_expected].location.datetime.second = 56;
	test_location_event_data[location_cb_expected].location.datetime.ms = 789;
#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].location.details.gnss.satellites_tracked = 5;
	test_location_event_data[location_cb_expected].location.details.gnss.satellites_used = 5;
	test_location_event_data[location_cb_expected].location.details.gnss.pvt_data =
		test_pvt_data;
#endif
	location_cb_expected++;

	__cmock_nrf_modem_gnss_event_handler_set_ExpectAndReturn(&method_gnss_event_handler, 0);

#if defined(CONFIG_TEST_LOCATION_TEST_AGNSS)
	/* The expiry times are in minutes. Most of the data types are considered expired when
	 * there's less than 80 minutes left.
	 */
	struct nrf_modem_gnss_agnss_expiry agnss_expiry = {
		/* Only position is expired, but all generic assistance data should be
		 * requested at the same time.
		 */
		.data_flags = NRF_MODEM_GNSS_AGNSS_POSITION_REQUEST,
		.utc_expiry = 120, /* valid */
		.klob_expiry = 120, /* valid */
		.neq_expiry = 120, /* valid */
		.integrity_expiry = 120, /* valid */
		.position_expiry = 0, /* expired */
		.sv_count = 4,
		.sv = {
			/* Three expired GPS ephes and almanacs are needed to trigger a request. */
			{
				.sv_id = 1,
				.system_id = NRF_MODEM_GNSS_SYSTEM_GPS,
				.ephe_expiry = 50, /* expired */
				.alm_expiry = 50 /* expired */
			},
			{
				.sv_id = 2,
				.system_id = NRF_MODEM_GNSS_SYSTEM_GPS,
				.ephe_expiry = 50, /* expired */
				.alm_expiry = 50 /* expired */
			},
			{
				.sv_id = 3,
				.system_id = NRF_MODEM_GNSS_SYSTEM_GPS,
				.ephe_expiry = 50, /* expired */
				.alm_expiry = 50 /* expired */
			},
			/* QZSS ephes and almanacs are requested at the same time with GPS, when
			 * QZSS is supported. It's enough to have one QZSS SV and data doesn't
			 * even have to be expired.
			 */
			{
				.sv_id = 193,
				.system_id = NRF_MODEM_GNSS_SYSTEM_QZSS,
				.ephe_expiry = 120, /* valid */
				.alm_expiry = 120 /* valid */
			},
		}
	};

	__cmock_nrf_modem_gnss_agnss_expiry_get_ExpectAndReturn(NULL, 0);
	__cmock_nrf_modem_gnss_agnss_expiry_get_IgnoreArg_agnss_expiry();
	__cmock_nrf_modem_gnss_agnss_expiry_get_ReturnMemThruPtr_agnss_expiry(
		&agnss_expiry, sizeof(agnss_expiry));
#endif
	__cmock_nrf_modem_gnss_fix_interval_set_ExpectAndReturn(1, 0);
	__cmock_nrf_modem_gnss_use_case_set_ExpectAndReturn(
		NRF_MODEM_GNSS_USE_CASE_MULTIPLE_HOT_START, 0);
	__cmock_nrf_modem_gnss_start_ExpectAndReturn(0);

#if defined(CONFIG_TEST_LOCATION_TEST_AGNSS)
	__mock_nrf_modem_at_scanf_ExpectAndReturn(
		"AT+CEREG?", "+CEREG: %*u,%hu,%*[^,],\"%x\",", 2);
	__mock_nrf_modem_at_scanf_ReturnVarg_int(LTE_LC_NW_REG_REGISTERED_HOME); /* Status */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(0x10012002); /* Cell ID */

#if !defined(CONFIG_LOCATION_SERVICE_EXTERNAL)
	__cmock_nrf_cloud_jwt_generate_ExpectAnyArgsAndReturn(0);

	__mock_nrf_modem_at_printf_ExpectAndReturn("AT%NCELLMEAS=1", 0);
#endif

	err = location_request(&config);
	TEST_ASSERT_EQUAL(0, err);
	k_sleep(K_MSEC(1));

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	err = k_sem_take(&event_handler_called_sem, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);
#endif

#if defined(CONFIG_LOCATION_SERVICE_EXTERNAL)

	err = k_sem_take(&event_handler_called_sem, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);

	__cmock_nrf_cloud_agnss_process_ExpectAndReturn(
		test_agnss_data, sizeof(test_agnss_data), 0);

	location_agnss_data_process(test_agnss_data, sizeof(test_agnss_data));
#else
	__cmock_nrf_cloud_coap_agnss_data_get_Stub(nrf_cloud_coap_agnss_data_get_Stub);
	__cmock_nrf_cloud_agnss_process_ExpectAndReturn(NULL, sizeof(test_agnss_data), 0);
	__cmock_nrf_cloud_agnss_process_IgnoreArg_buf();
#endif
#endif

	__mock_nrf_modem_at_scanf_ExpectAndReturn(
		"AT%XSYSTEMMODE?", "%%XSYSTEMMODE: %d,%d,%d,%d,%d,%d", 4);
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* LTE-M support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* NB-IoT support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* GNSS support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(0); /* LTE preference */

#if defined(CONFIG_TEST_LOCATION_TEST_AGNSS)

	/* A-GNSS gets updated current cell info using NCELLMEAS */
	at_monitor_dispatch(ncellmeas_resp_pci1);
	k_sleep(K_MSEC(1));

#else
	/* PSM is configured */
	__cmock_nrf_modem_at_cmd_ExpectAndReturn(NULL, 0, "AT%%XMONITOR", 0);
	__cmock_nrf_modem_at_cmd_IgnoreArg_buf();
	__cmock_nrf_modem_at_cmd_IgnoreArg_len();
	__cmock_nrf_modem_at_cmd_ReturnArrayThruPtr_buf(
		(char *)xmonitor_resp_psm_on, sizeof(xmonitor_resp_psm_on));

	err = location_request(&config);
	TEST_ASSERT_EQUAL(0, err);
	k_sleep(K_MSEC(1));

	/* Use CONFIG_LTE_LC_MODEM_SLEEP_PRE_WARNING_TIME_MS value to trigger
	 * LTE_LC_EVT_MODEM_SLEEP_EXIT_PRE_WARNING that causes no actions
	 */
	at_monitor_dispatch("%XMODEMSLEEP: 1, 5000");
	k_sleep(K_MSEC(1));

	/* Enter PSM */
	at_monitor_dispatch("%XMODEMSLEEP: 1, 10");
	k_sleep(K_MSEC(1));
#endif
	/* An event other than NRF_MODEM_GNSS_EVT_PVT to see that no actions are done */
	method_gnss_event_handler(NRF_MODEM_GNSS_EVT_FIX);
	k_sleep(K_MSEC(1));

	__cmock_nrf_modem_gnss_read_ExpectAndReturn(
		NULL, sizeof(test_pvt_data), NRF_MODEM_GNSS_DATA_PVT, 0);
	__cmock_nrf_modem_gnss_read_IgnoreArg_buf();
	__cmock_nrf_modem_gnss_read_ReturnMemThruPtr_buf(&test_pvt_data, sizeof(test_pvt_data));
	__cmock_nrf_modem_gnss_stop_ExpectAndReturn(0);
	method_gnss_event_handler(NRF_MODEM_GNSS_EVT_PVT);
	k_sleep(K_MSEC(1));
}

/* Test timeout for the entire location request during GNSS.
 * A-GNSS request is skipped because it was just done (in the previous test) and
 * an hour hasn't passed.
 *
 * Note: Depends on previous test and that A-GNSS data is retrieved there.
 */
void test_location_gnss_location_request_timeout(void)
{
	int err;
	struct location_config config = { 0 };
	enum location_method methods[] = {LOCATION_METHOD_GNSS};

	location_config_defaults_set(&config, 1, methods);
	config.timeout = 20;
	config.methods[0].gnss.timeout = 120 * MSEC_PER_SEC;
	config.methods[0].gnss.accuracy = LOCATION_ACCURACY_NORMAL;

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_STARTED;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_GNSS;
	location_cb_expected++;
#endif
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_TIMEOUT;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_GNSS;
	location_cb_expected++;

	__cmock_nrf_modem_gnss_event_handler_set_ExpectAndReturn(&method_gnss_event_handler, 0);

#if defined(CONFIG_TEST_LOCATION_TEST_AGNSS)
	/* Zero triggers new AGNSS data request */
	struct nrf_modem_gnss_agnss_expiry agnss_expiry = { 0 };

	__cmock_nrf_modem_gnss_agnss_expiry_get_ExpectAndReturn(NULL, 0);
	__cmock_nrf_modem_gnss_agnss_expiry_get_IgnoreArg_agnss_expiry();
	__cmock_nrf_modem_gnss_agnss_expiry_get_ReturnMemThruPtr_agnss_expiry(
		&agnss_expiry, sizeof(agnss_expiry));
#endif
	__cmock_nrf_modem_gnss_fix_interval_set_ExpectAndReturn(1, 0);
	__cmock_nrf_modem_gnss_use_case_set_ExpectAndReturn(
		NRF_MODEM_GNSS_USE_CASE_MULTIPLE_HOT_START, 0);
	__cmock_nrf_modem_gnss_start_ExpectAndReturn(0);

	__mock_nrf_modem_at_scanf_ExpectAndReturn(
		"AT%XSYSTEMMODE?", "%%XSYSTEMMODE: %d,%d,%d,%d,%d,%d", 4);
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* LTE-M support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* NB-IoT support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* GNSS support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(0); /* LTE preference */

	err = location_request(&config);
	TEST_ASSERT_EQUAL(0, err);

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	/* Wait for LOCATION_EVT_STARTED */
	err = k_sem_take(&event_handler_called_sem, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);
#endif

#if !defined(CONFIG_TEST_LOCATION_TEST_AGNSS)
	__cmock_nrf_modem_at_cmd_ExpectAndReturn(NULL, 0, "AT%%XMONITOR", 0);
	__cmock_nrf_modem_at_cmd_IgnoreArg_buf();
	__cmock_nrf_modem_at_cmd_IgnoreArg_len();
	__cmock_nrf_modem_at_cmd_ReturnArrayThruPtr_buf(
		(char *)xmonitor_resp, sizeof(xmonitor_resp));
#endif
	__cmock_nrf_modem_gnss_stop_ExpectAndReturn(0);

	at_monitor_dispatch("+CSCON: 0");
	k_sleep(K_MSEC(1));
}

/********* CELLULAR POSITIONING TESTS ***********************/

static struct nrf_cloud_location_result cellular_coap_result;

void cellular_coap_req_resp_handle(int test_event_data_index)
{
	cellular_coap_result.lat =
		test_location_event_data[test_event_data_index].location.latitude;
	cellular_coap_result.lon =
		test_location_event_data[test_event_data_index].location.longitude;
	cellular_coap_result.unc =
		(uint32_t)test_location_event_data[test_event_data_index].location.accuracy;
	cellular_coap_result.err = NRF_CLOUD_ERROR_NONE;

	__cmock_nrf_cloud_coap_location_get_ExpectAndReturn(NULL, NULL, 0);
	__cmock_nrf_cloud_coap_location_get_IgnoreArg_request();
	__cmock_nrf_cloud_coap_location_get_IgnoreArg_result();
	__cmock_nrf_cloud_coap_location_get_ReturnMemThruPtr_result(
		&cellular_coap_result, sizeof(cellular_coap_result));
}

/* Test successful cellular location request utilizing external service.
 * Also try to make a location request while previous one is still pending.
 */
void test_location_cellular(void)
{
	int err;
	struct location_config config = { 0 };
	enum location_method methods[] = {LOCATION_METHOD_CELLULAR};

	location_config_defaults_set(&config, 1, methods);

	config.methods[0].cellular.cell_count = 1;

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_STARTED;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_CELLULAR;
	location_cb_expected++;
#endif

#if defined(CONFIG_LOCATION_SERVICE_EXTERNAL)
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_CLOUD_LOCATION_EXT_REQUEST;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_CELLULAR;
	location_cb_expected++;
#endif

	test_location_event_data[location_cb_expected].id = LOCATION_EVT_LOCATION;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_CELLULAR;
	test_location_event_data[location_cb_expected].location.latitude = 61.50375;
	test_location_event_data[location_cb_expected].location.longitude = 23.896979;
	test_location_event_data[location_cb_expected].location.accuracy = 750.0;
	test_location_event_data[location_cb_expected].location.datetime.valid = false;
#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].location.details.cellular.ncells_count = 1;
	test_location_event_data[location_cb_expected].location.details.cellular.gci_cells_count =
		0;
#endif
	location_cb_expected++;

	__mock_nrf_modem_at_printf_ExpectAndReturn("AT%NCELLMEAS=1", 0);

#if !defined(CONFIG_LOCATION_SERVICE_EXTERNAL)
	__cmock_nrf_modem_at_cmd_ExpectAndReturn(NULL, 0, "AT+CGACT?", 0);
	__cmock_nrf_modem_at_cmd_IgnoreArg_buf();
	__cmock_nrf_modem_at_cmd_IgnoreArg_len();
	__cmock_nrf_modem_at_cmd_ReturnArrayThruPtr_buf(
		(char *)cgact_resp_active, sizeof(cgact_resp_active));

	cellular_coap_req_resp_handle(location_cb_expected - 1);

	/* TODO: Add support for nRF Cloud */
#endif
	err = location_request(&config);
	TEST_ASSERT_EQUAL(0, err);
	k_sleep(K_MSEC(1));

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	/* Wait for LOCATION_EVT_STARTED */
	err = k_sem_take(&event_handler_called_sem, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);
#endif

	err = location_request(&config);
	TEST_ASSERT_EQUAL(-EBUSY, err);
	k_sleep(K_MSEC(1));

	/* Send NCELLMEAS response which further triggers the rest of the location calculation */
	at_monitor_dispatch(ncellmeas_resp_pci1);
	k_sleep(K_MSEC(1));

#if defined(CONFIG_LOCATION_SERVICE_EXTERNAL)
	err = k_sem_take(&event_handler_called_sem, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);

	struct location_data location_data = {
		.latitude = 61.50375,
		.longitude = 23.896979,
		.accuracy = 750.0,
		.datetime.valid = false
	};

	location_cloud_location_ext_result_set(LOCATION_EXT_RESULT_SUCCESS, &location_data);
	k_sleep(K_MSEC(1));
#endif
}

/* Test cancelling cellular location request during NCELLMEAS. */
void test_location_cellular_cancel_during_ncellmeas(void)
{
	int err;
	struct location_config config = { 0 };
	enum location_method methods[] = {LOCATION_METHOD_CELLULAR};

	location_config_defaults_set(&config, 1, methods);
	config.methods[0].cellular.cell_count = 2;

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_STARTED;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_CELLULAR;
	location_cb_expected++;
#endif

	__mock_nrf_modem_at_printf_ExpectAndReturn("AT%NCELLMEAS=1", 0);

	err = location_request(&config);
	TEST_ASSERT_EQUAL(0, err);
	k_sleep(K_MSEC(1));

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	err = k_sem_take(&event_handler_called_sem, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);
#endif

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_CANCELLED;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_CELLULAR;
	location_cb_expected++;
#endif

	__mock_nrf_modem_at_printf_ExpectAndReturn("AT%NCELLMEASSTOP", 0);

	err = location_request_cancel();
	TEST_ASSERT_EQUAL(0, err);

	/* Need to wait a bit because no %NCELLMEAS notification is sent after AT%NCELLMEASSTOP. */
	k_sleep(K_MSEC(2100));
}

/* Test cellular timeout during the 1st NCELLMEAS. */
void test_location_cellular_timeout_during_1st_ncellmeas(void)
{
#if !defined(CONFIG_LOCATION_SERVICE_EXTERNAL)
	int err;
	struct location_config config = { 0 };
	enum location_method methods[] = {LOCATION_METHOD_CELLULAR};

	location_config_defaults_set(&config, 1, methods);

	config.methods[0].cellular.cell_count = 1;
	config.methods[0].cellular.timeout = 1;

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_STARTED;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_CELLULAR;
	location_cb_expected++;
#endif
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_LOCATION;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_CELLULAR;
	test_location_event_data[location_cb_expected].location.latitude = 61.50375;
	test_location_event_data[location_cb_expected].location.longitude = 23.896979;
	test_location_event_data[location_cb_expected].location.accuracy = 750.0;
	test_location_event_data[location_cb_expected].location.datetime.valid = false;
#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].location.details.cellular.ncells_count = 1;
	test_location_event_data[location_cb_expected].location.details.cellular.gci_cells_count =
		0;
#endif
	location_cb_expected++;

	__mock_nrf_modem_at_printf_ExpectAndReturn("AT%NCELLMEAS=1", 0);

	__cmock_nrf_modem_at_cmd_ExpectAndReturn(NULL, 0, "AT+CGACT?", 0);
	__cmock_nrf_modem_at_cmd_IgnoreArg_buf();
	__cmock_nrf_modem_at_cmd_IgnoreArg_len();
	__cmock_nrf_modem_at_cmd_ReturnArrayThruPtr_buf(
		(char *)cgact_resp_active, sizeof(cgact_resp_active));

	__mock_nrf_modem_at_printf_ExpectAndReturn("AT%NCELLMEASSTOP", 0);

	cellular_coap_req_resp_handle(location_cb_expected - 1);

	/* TODO: Add support for nRF Cloud */

	err = location_request(&config);
	TEST_ASSERT_EQUAL(0, err);
	/* Wait enough that cellular timeout occurs */
	k_sleep(K_MSEC(10));

	/* Send NCELLMEAS response which further triggers the rest of the location calculation */
	at_monitor_dispatch(ncellmeas_resp_pci1);
	k_sleep(K_MSEC(1));
#endif
}

/* Test cellular timeout during the 2nd NCELLMEAS for which indication is not sent
 * causing backup timer to expire.
 */
void test_location_cellular_timeout_during_2nd_ncellmeas_backup_timeout(void)
{
#if !defined(CONFIG_LOCATION_DATA_DETAILS)
#if !defined(CONFIG_LOCATION_SERVICE_EXTERNAL)
	int err;
	struct location_config config = { 0 };
	enum location_method methods[] = {LOCATION_METHOD_CELLULAR};

	location_config_defaults_set(&config, 1, methods);

	config.methods[0].cellular.cell_count = 2;
	config.methods[0].cellular.timeout = 100;

	test_location_event_data[location_cb_expected].id = LOCATION_EVT_LOCATION;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_CELLULAR;
	test_location_event_data[location_cb_expected].location.latitude = 61.50375;
	test_location_event_data[location_cb_expected].location.longitude = 23.896979;
	test_location_event_data[location_cb_expected].location.accuracy = 750.0;
	location_cb_expected++;

	__mock_nrf_modem_at_printf_ExpectAndReturn("AT%NCELLMEAS=1", 0);
	__cmock_nrf_modem_at_cmd_ExpectAndReturn(NULL, 0, "AT+CGACT?", 0);
	__cmock_nrf_modem_at_cmd_IgnoreArg_buf();
	__cmock_nrf_modem_at_cmd_IgnoreArg_len();
	__cmock_nrf_modem_at_cmd_ReturnArrayThruPtr_buf(
		(char *)cgact_resp_active, sizeof(cgact_resp_active));

	err = location_request(&config);
	TEST_ASSERT_EQUAL(0, err);

	__mock_nrf_modem_at_printf_ExpectAndReturn("AT%NCELLMEAS=3,5", 0);

	/* TODO: Add support for nRF Cloud */

	/* Wait a bit so that NCELLMEAS is sent from location lib before we send a response.
	 * Otherwise, lte_lc would ignore NCELLMEAS notification because no NCELLMEAS on going
	 * from lte_lc point of view.
	 */
	k_sleep(K_MSEC(1));

	at_monitor_dispatch(ncellmeas_resp_pci1);

	__mock_nrf_modem_at_printf_ExpectAndReturn("AT%NCELLMEASSTOP", 0);

	cellular_coap_req_resp_handle(location_cb_expected - 1);

	/* scan_cellular.c has a backup timer of 2s which we need to wait */
	k_sleep(K_MSEC(2200));
#endif
#endif
}

/********* WIFI POSITIONING TESTS ***********************/

/* Test successful Wi-Fi location request. */
void test_location_wifi(void)
{
#if !defined(CONFIG_LOCATION_METHOD_WIFI)
	TEST_IGNORE();
#else
#if !defined(CONFIG_LOCATION_SERVICE_EXTERNAL)
	int err;
	struct location_config config = { 0 };
	enum location_method methods[] = {LOCATION_METHOD_WIFI};

	location_config_defaults_set(&config, 1, methods);

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_STARTED;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_WIFI;
	location_cb_expected++;
#endif
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_LOCATION;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_WIFI;
	test_location_event_data[location_cb_expected].location.latitude = 51.98765;
	test_location_event_data[location_cb_expected].location.longitude = 13.12345;
	test_location_event_data[location_cb_expected].location.accuracy = 50.0;
	test_location_event_data[location_cb_expected].location.datetime.valid = false;
#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].location.details.wifi.ap_count = 2;
#endif

	location_cb_expected++;
	net_mgmt_NET_REQUEST_WIFI_SCAN_expected = true;

	__cmock_net_mgmt_NET_REQUEST_WIFI_SCAN_ExpectAndReturn(0);

	__cmock_nrf_modem_at_cmd_ExpectAndReturn(NULL, 0, "AT+CGACT?", 0);
	__cmock_nrf_modem_at_cmd_IgnoreArg_buf();
	__cmock_nrf_modem_at_cmd_IgnoreArg_len();
	__cmock_nrf_modem_at_cmd_ReturnArrayThruPtr_buf(
		(char *)cgact_resp_active, sizeof(cgact_resp_active));

	cellular_coap_req_resp_handle(location_cb_expected - 1);

	/* TODO: Add support for nRF Cloud */

	err = location_request(&config);
	TEST_ASSERT_EQUAL(0, err);
	k_sleep(K_MSEC(1));

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	/* Wait for LOCATION_EVT_STARTED */
	err = k_sem_take(&event_handler_called_sem, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);
#endif
	struct net_mgmt_event_callback cb;
	const struct wifi_status status = {
		.status = WIFI_STATUS_CONN_SUCCESS
	};
	const struct wifi_scan_result scan_result1 = {
		.ssid = "TestAP1",
		.ssid_length = 7,
		.channel = 36,
		.mac = {0x12, 0x34, 0x56, 0x78, 0x90, 0xAB},
		.mac_length = 6
	};
	const struct wifi_scan_result scan_result2 = {
		.ssid = "TestAP2",
		.ssid_length = 7,
		.channel = 36,
		.mac = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66},
		.mac_length = 6
	};

	/* Send Wi-Fi scan response which further triggers the rest of the location calculation */
	cb.info = &scan_result1;
	scan_wifi_net_mgmt_event_handler(&cb, NET_EVENT_WIFI_SCAN_RESULT, NULL);
	k_sleep(K_MSEC(1));

	/* Unknown event to make sure it's ignored */
	scan_wifi_net_mgmt_event_handler(&cb, NET_EVENT_WIFI_IFACE_STATUS, NULL);
	k_sleep(K_MSEC(1));

	cb.info = &scan_result2;
	scan_wifi_net_mgmt_event_handler(&cb, NET_EVENT_WIFI_SCAN_RESULT, NULL);
	k_sleep(K_MSEC(1));

	cb.info = &status;
	scan_wifi_net_mgmt_event_handler(&cb, NET_EVENT_WIFI_SCAN_DONE, NULL);
	k_sleep(K_MSEC(1));
#endif
#endif
}

#if defined(CONFIG_LOCATION_METHOD_WIFI)
/* Make a Wi-Fi location request with the given configuration and verify the scan parameters
 * passed to the Wi-Fi stack. The scan completes without results, so the request fails.
 */
static void wifi_scan_params_verify_and_fail(const struct location_config *config,
					     const struct wifi_scan_params *expected)
{
	int err;
	struct net_mgmt_event_callback cb;
	const struct wifi_status status = {
		.status = WIFI_STATUS_CONN_SUCCESS
	};

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_STARTED;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_WIFI;
	location_cb_expected++;
#endif
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_ERROR;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_WIFI;
	location_cb_expected++;

	net_mgmt_NET_REQUEST_WIFI_SCAN_expected = true;
	net_mgmt_NET_REQUEST_WIFI_SCAN_ExpectParamsAndReturn(expected, 0);

	err = location_request(config);
	TEST_ASSERT_EQUAL(0, err);
	k_sleep(K_MSEC(1));

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	err = k_sem_take(&event_handler_called_sem, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);
#endif

	cb.info = &status;
	scan_wifi_net_mgmt_event_handler(&cb, NET_EVENT_WIFI_SCAN_DONE, NULL);
	k_sleep(K_MSEC(1));
}

/* Make a Wi-Fi location request with the given configuration and verify that it is rejected. */
static void wifi_config_invalid_verify(const struct location_config *config)
{
	int err;

	err = location_request(config);
	TEST_ASSERT_EQUAL(-EINVAL, err);
}
#endif /* CONFIG_LOCATION_METHOD_WIFI */

/* Test Wi-Fi scan parameters are passed to the Wi-Fi stack. */
void test_location_wifi_scan_params(void)
{
#if !defined(CONFIG_LOCATION_METHOD_WIFI)
	TEST_IGNORE();
#else
	struct location_config config = { 0 };
	enum location_method methods[] = {LOCATION_METHOD_WIFI};
	struct wifi_scan_params expected = {0};

	location_config_defaults_set(&config, 1, methods);

	config.methods[0].wifi.scan_type = LOCATION_WIFI_SCAN_TYPE_PASSIVE;
	config.methods[0].wifi.bands = LOCATION_WIFI_BAND_2_4_GHZ;
	config.methods[0].wifi.dwell_time_active = 100;
	config.methods[0].wifi.dwell_time_passive = 300;
	config.methods[0].wifi.max_bss_cnt = 5;
	config.methods[0].wifi.channels[0].band = WIFI_FREQ_BAND_2_4_GHZ;
	config.methods[0].wifi.channels[0].channel = 6;

	expected.scan_type = WIFI_SCAN_TYPE_PASSIVE;
	expected.bands = BIT(WIFI_FREQ_BAND_2_4_GHZ);
	expected.dwell_time_active = 100;
	expected.dwell_time_passive = 300;
	expected.max_bss_cnt = 5;
	expected.band_chan[0].band = WIFI_FREQ_BAND_2_4_GHZ;
	expected.band_chan[0].channel = 6;

	wifi_scan_params_verify_and_fail(&config, &expected);
#endif
}

/* Test a full channel list in both bands with both bands selected. */
void test_location_wifi_scan_params_full_channel_list(void)
{
#if CONFIG_LOCATION_METHOD_WIFI_SCANNING_CHANNELS_MAX != 3
	TEST_IGNORE();
#else
	struct location_config config = { 0 };
	enum location_method methods[] = {LOCATION_METHOD_WIFI};
	struct wifi_scan_params expected = {0};

	location_config_defaults_set(&config, 1, methods);

	config.methods[0].wifi.bands = LOCATION_WIFI_BAND_2_4_GHZ | LOCATION_WIFI_BAND_5_GHZ;
	config.methods[0].wifi.channels[0].band = WIFI_FREQ_BAND_2_4_GHZ;
	config.methods[0].wifi.channels[0].channel = 1;
	config.methods[0].wifi.channels[1].band = WIFI_FREQ_BAND_2_4_GHZ;
	config.methods[0].wifi.channels[1].channel = 11;
	config.methods[0].wifi.channels[2].band = WIFI_FREQ_BAND_5_GHZ;
	config.methods[0].wifi.channels[2].channel = 36;

	expected.bands = BIT(WIFI_FREQ_BAND_2_4_GHZ) | BIT(WIFI_FREQ_BAND_5_GHZ);
	expected.band_chan[0].band = WIFI_FREQ_BAND_2_4_GHZ;
	expected.band_chan[0].channel = 1;
	expected.band_chan[1].band = WIFI_FREQ_BAND_2_4_GHZ;
	expected.band_chan[1].channel = 11;
	expected.band_chan[2].band = WIFI_FREQ_BAND_5_GHZ;
	expected.band_chan[2].channel = 36;

	wifi_scan_params_verify_and_fail(&config, &expected);
#endif
}

/* Test channels without a bands bitmap. Entries after the terminating zero channel are
 * ignored.
 */
void test_location_wifi_scan_params_channels_without_bands(void)
{
#if CONFIG_LOCATION_METHOD_WIFI_SCANNING_CHANNELS_MAX != 3
	TEST_IGNORE();
#else
	struct location_config config = { 0 };
	enum location_method methods[] = {LOCATION_METHOD_WIFI};
	struct wifi_scan_params expected = {0};

	location_config_defaults_set(&config, 1, methods);

	config.methods[0].wifi.channels[0].band = WIFI_FREQ_BAND_5_GHZ;
	config.methods[0].wifi.channels[0].channel = 36;
	config.methods[0].wifi.channels[1].band = WIFI_FREQ_BAND_2_4_GHZ;
	config.methods[0].wifi.channels[1].channel = 0;
	config.methods[0].wifi.channels[2].band = 9;
	config.methods[0].wifi.channels[2].channel = 200;

	expected.band_chan[0].band = WIFI_FREQ_BAND_5_GHZ;
	expected.band_chan[0].channel = 36;

	wifi_scan_params_verify_and_fail(&config, &expected);
#endif
}

/* Test Wi-Fi location request with an invalid scan type. */
void test_location_wifi_scan_params_invalid_scan_type(void)
{
#if !defined(CONFIG_LOCATION_METHOD_WIFI)
	TEST_IGNORE();
#else
	struct location_config config = { 0 };
	enum location_method methods[] = {LOCATION_METHOD_WIFI};

	location_config_defaults_set(&config, 1, methods);
	config.methods[0].wifi.scan_type = (enum location_wifi_scan_type)2;

	wifi_config_invalid_verify(&config);
#endif
}

/* Test Wi-Fi location request with an unknown bit in the bands bitmap. */
void test_location_wifi_scan_params_invalid_bands(void)
{
#if !defined(CONFIG_LOCATION_METHOD_WIFI)
	TEST_IGNORE();
#else
	struct location_config config = { 0 };
	enum location_method methods[] = {LOCATION_METHOD_WIFI};

	location_config_defaults_set(&config, 1, methods);
	config.methods[0].wifi.bands = BIT(7);

	wifi_config_invalid_verify(&config);
#endif
}

/* Test Wi-Fi location request with a channel in an unsupported band. */
void test_location_wifi_scan_params_invalid_channel_band(void)
{
#if !defined(CONFIG_LOCATION_METHOD_WIFI)
	TEST_IGNORE();
#else
	struct location_config config = { 0 };
	enum location_method methods[] = {LOCATION_METHOD_WIFI};

	location_config_defaults_set(&config, 1, methods);
	config.methods[0].wifi.channels[0].band = WIFI_FREQ_BAND_6_GHZ;
	config.methods[0].wifi.channels[0].channel = 1;

	wifi_config_invalid_verify(&config);
#endif
}

/* Test Wi-Fi location request with an invalid 2.4 GHz channel. */
void test_location_wifi_scan_params_invalid_channel_2_4_ghz(void)
{
#if !defined(CONFIG_LOCATION_METHOD_WIFI)
	TEST_IGNORE();
#else
	struct location_config config = { 0 };
	enum location_method methods[] = {LOCATION_METHOD_WIFI};

	location_config_defaults_set(&config, 1, methods);
	config.methods[0].wifi.channels[0].band = WIFI_FREQ_BAND_2_4_GHZ;
	config.methods[0].wifi.channels[0].channel = 15;

	wifi_config_invalid_verify(&config);
#endif
}

/* Test Wi-Fi location request with an invalid 5 GHz channel after a valid channel. */
void test_location_wifi_scan_params_invalid_channel_5_ghz(void)
{
#if CONFIG_LOCATION_METHOD_WIFI_SCANNING_CHANNELS_MAX < 2
	TEST_IGNORE();
#else
	struct location_config config = { 0 };
	enum location_method methods[] = {LOCATION_METHOD_WIFI};

	location_config_defaults_set(&config, 1, methods);
	config.methods[0].wifi.channels[0].band = WIFI_FREQ_BAND_5_GHZ;
	config.methods[0].wifi.channels[0].channel = 36;
	config.methods[0].wifi.channels[1].band = WIFI_FREQ_BAND_5_GHZ;
	config.methods[0].wifi.channels[1].channel = 37;

	wifi_config_invalid_verify(&config);
#endif
}

/* Test Wi-Fi location request with a channel in a band that is not in the bands bitmap. */
void test_location_wifi_scan_params_channel_band_not_in_bands(void)
{
#if CONFIG_LOCATION_METHOD_WIFI_SCANNING_CHANNELS_MAX < 2
	TEST_IGNORE();
#else
	struct location_config config = { 0 };
	enum location_method methods[] = {LOCATION_METHOD_WIFI};

	location_config_defaults_set(&config, 1, methods);
	config.methods[0].wifi.bands = LOCATION_WIFI_BAND_2_4_GHZ;
	config.methods[0].wifi.channels[0].band = WIFI_FREQ_BAND_2_4_GHZ;
	config.methods[0].wifi.channels[0].channel = 6;
	config.methods[0].wifi.channels[1].band = WIFI_FREQ_BAND_5_GHZ;
	config.methods[0].wifi.channels[1].channel = 36;

	wifi_config_invalid_verify(&config);
#endif
}

/* Test timeout during Wi-Fi scan. Only one scan result is received before the timeout and
 * hence position cannot be retrieved from the cloud.
 */
void test_location_wifi_timeout(void)
{
#if !defined(CONFIG_LOCATION_METHOD_WIFI)
	TEST_IGNORE();
#else
#if !defined(CONFIG_LOCATION_SERVICE_EXTERNAL)
	int err;
	struct location_config config = { 0 };
	enum location_method methods[] = {LOCATION_METHOD_WIFI};

	location_config_defaults_set(&config, 1, methods);
	config.methods[0].wifi.timeout = 1;

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_STARTED;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_WIFI;
	location_cb_expected++;
#endif
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_ERROR;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_WIFI;
#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].location.details.wifi.ap_count = 2;
#endif
	location_cb_expected++;

	net_mgmt_NET_REQUEST_WIFI_SCAN_expected = true;

	__cmock_net_mgmt_NET_REQUEST_WIFI_SCAN_ExpectAndReturn(0);

	err = location_request(&config);
	TEST_ASSERT_EQUAL(0, err);
	k_sleep(K_MSEC(1));

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	/* Wait for LOCATION_EVT_STARTED */
	err = k_sem_take(&event_handler_called_sem, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);
#endif
	struct net_mgmt_event_callback cb;
	const struct wifi_status status = {
		.status = WIFI_STATUS_CONN_SUCCESS
	};
	const struct wifi_scan_result scan_result1 = {
		.ssid = "TestAP1",
		.ssid_length = 7,
		.channel = 36,
		.mac = {0x12, 0x34, 0x56, 0x78, 0x90, 0xAB},
		.mac_length = 6
	};
	const struct wifi_scan_result scan_result2 = {
		.ssid = "TestAP2",
		.ssid_length = 7,
		.channel = 36,
		.mac = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66},
		.mac_length = 6
	};

	/* Send Wi-Fi scan response which further triggers the rest of the location calculation */
	cb.info = &scan_result1;
	scan_wifi_net_mgmt_event_handler(&cb, NET_EVENT_WIFI_SCAN_RESULT, NULL);
	k_sleep(K_MSEC(100));

	/* The following events are coming too late so they are ignored */
	cb.info = &scan_result2;
	scan_wifi_net_mgmt_event_handler(&cb, NET_EVENT_WIFI_SCAN_RESULT, NULL);
	k_sleep(K_MSEC(1));
	cb.info = &status;
	scan_wifi_net_mgmt_event_handler(&cb, NET_EVENT_WIFI_SCAN_DONE, NULL);
	k_sleep(K_MSEC(1));
#endif
#endif
}

/********* GENERAL ERROR TESTS ***********************/

/* Test location request with unknown method. */
void test_error_unknown_method(void)
{
	int err;
	struct location_config config = { 0 };
	enum location_method methods[] = {99}; /* Set unknown method */

	location_config_defaults_set(&config, 1, methods);

	err = location_request(&config);
	TEST_ASSERT_EQUAL(-EINVAL, err);
}

/* Test setting null default config. */
void test_error_default_config_set_null(void)
{
	enum location_method methods[] = {LOCATION_METHOD_CELLULAR};

	location_config_defaults_set(NULL, 1, methods);
}

/* Test location request with too many methods. */
void test_error_too_many_methods(void)
{
	int err;
	struct location_config config = { 0 };
	enum location_method methods[] = {
		LOCATION_METHOD_GNSS,
		LOCATION_METHOD_CELLULAR,
		LOCATION_METHOD_GNSS,
		LOCATION_METHOD_CELLULAR};

	/* Check that location_config_defaults_set returns an error with too many methods */
	location_config_defaults_set(&config, 4, methods);

	/* Check that location_request returns an error with too many methods */
	location_config_defaults_set(&config, 2, methods);
	config.methods_count = 4;

	err = location_request(&config);
	TEST_ASSERT_EQUAL(-EINVAL, err);
}

/* Test location request with LOCATION_METHOD_WIFI_CELLULAR in method list. */
void test_error_wifi_cellular_method(void)
{
	int err;
	struct location_config config = { 0 };
	enum location_method methods[] = {
		LOCATION_METHOD_GNSS,
		LOCATION_METHOD_WIFI_CELLULAR,
		LOCATION_METHOD_CELLULAR};

	/* Check that location_config_defaults_set returns an error with too many methods */
	location_config_defaults_set(&config, 3, methods);

	err = location_request(&config);
	TEST_ASSERT_EQUAL(-EINVAL, err);
}

/* Test cancelling location request when there is no pending location request. */
void test_error_cancel_no_operation(void)
{
/* TODO: This flagging is required due to a bug revealed accidentally while skipping
 *       many other tests before this.
 *       Method information from previously successful positioning in test_location_gnss()
 *       is still stored and we call nrf_modem_gnss_stop() here which is not expected.
 */
#if !defined(CONFIG_LOCATION_DATA_DETAILS)
	int err;

	err = location_request_cancel();
	TEST_ASSERT_EQUAL(0, err);
#endif
}

/* Test PGPS data processing not supported. */
void test_location_pgps_data_process_fail_notsup(void)
{
	int err;

	err = location_pgps_data_process("testi", 6);
	TEST_ASSERT_EQUAL(-ENOTSUP, err);
}

/* Tests a use case where external cloud location result is delayed and arrives at an unexpected
 * time during the next location request execution. This can happen when the request can not be
 * sent immediately to the cloud and the first location request times out before the results are
 * received. On the next location request, the results are received when GNSS is running and the
 * location_cloud_location_ext_result_set() is called. If the current method is GNSS, the cloud
 * location must be ignored. The test case simulates only the latter location request. Only GNSS
 * method is used in the test case for simplicity, because it makes no difference from
 * functional point of view.
 */
void test_location_gnss_unexpected_cloud_ext_result(void)
{
	int err;
	struct location_config config = { 0 };
	enum location_method methods[] = { LOCATION_METHOD_GNSS };

	if (!IS_ENABLED(CONFIG_LOCATION_SERVICE_EXTERNAL)) {
		TEST_IGNORE();
	}

	location_config_defaults_set(&config, 1, methods);

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_STARTED;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_GNSS;
	location_cb_expected++;
#endif

	test_pvt_data.flags = NRF_MODEM_GNSS_PVT_FLAG_FIX_VALID;
	test_pvt_data.latitude = 61.005;
	test_pvt_data.longitude = -45.997;
	test_pvt_data.accuracy = 15.83;
	test_pvt_data.datetime.year = 2021;
	test_pvt_data.datetime.month = 8;
	test_pvt_data.datetime.day = 13;
	test_pvt_data.datetime.hour = 12;
	test_pvt_data.datetime.minute = 34;
	test_pvt_data.datetime.seconds = 56;
	test_pvt_data.datetime.ms = 789;
	test_pvt_data.sv[0].sv = 2;
	test_pvt_data.sv[0].flags = NRF_MODEM_GNSS_SV_FLAG_USED_IN_FIX;
	test_pvt_data.sv[1].sv = 4;
	test_pvt_data.sv[1].flags = NRF_MODEM_GNSS_SV_FLAG_USED_IN_FIX;
	test_pvt_data.sv[2].sv = 6;
	test_pvt_data.sv[2].flags = NRF_MODEM_GNSS_SV_FLAG_USED_IN_FIX;
	test_pvt_data.sv[3].sv = 8;
	test_pvt_data.sv[3].flags = NRF_MODEM_GNSS_SV_FLAG_USED_IN_FIX;
	test_pvt_data.sv[4].sv = 10;
	test_pvt_data.sv[4].flags = NRF_MODEM_GNSS_SV_FLAG_USED_IN_FIX;

	test_location_event_data[location_cb_expected].id = LOCATION_EVT_LOCATION;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_GNSS;
	test_location_event_data[location_cb_expected].location.latitude = 61.005;
	test_location_event_data[location_cb_expected].location.longitude = -45.997;
	test_location_event_data[location_cb_expected].location.accuracy = 15.83;
	test_location_event_data[location_cb_expected].location.datetime.valid = true;
	test_location_event_data[location_cb_expected].location.datetime.year = 2021;
	test_location_event_data[location_cb_expected].location.datetime.month = 8;
	test_location_event_data[location_cb_expected].location.datetime.day = 13;
	test_location_event_data[location_cb_expected].location.datetime.hour = 12;
	test_location_event_data[location_cb_expected].location.datetime.minute = 34;
	test_location_event_data[location_cb_expected].location.datetime.second = 56;
	test_location_event_data[location_cb_expected].location.datetime.ms = 789;
#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].location.details.gnss.satellites_tracked = 5;
	test_location_event_data[location_cb_expected].location.details.gnss.satellites_used = 5;
	test_location_event_data[location_cb_expected].location.details.gnss.pvt_data =
		test_pvt_data;
#endif
	location_cb_expected++;

	__cmock_nrf_modem_gnss_event_handler_set_ExpectAndReturn(&method_gnss_event_handler, 0);

#if defined(CONFIG_TEST_LOCATION_TEST_AGNSS)
	struct nrf_modem_gnss_agnss_expiry agnss_expiry = {
		/* Only position is expired, but all generic assistance data should be
		 * requested at the same time.
		 */
		.data_flags = 0,
		.utc_expiry = 120, /* valid */
		.klob_expiry = 120, /* valid */
		.neq_expiry = 120, /* valid */
		.integrity_expiry = 120, /* valid */
		.position_expiry = 120, /* valid */
		.sv_count = 0
	};

	__cmock_nrf_modem_gnss_agnss_expiry_get_ExpectAndReturn(NULL, 0);
	__cmock_nrf_modem_gnss_agnss_expiry_get_IgnoreArg_agnss_expiry();
	__cmock_nrf_modem_gnss_agnss_expiry_get_ReturnMemThruPtr_agnss_expiry(
		&agnss_expiry, sizeof(agnss_expiry));
#endif

	__cmock_nrf_modem_gnss_fix_interval_set_ExpectAndReturn(1, 0);
	__cmock_nrf_modem_gnss_use_case_set_ExpectAndReturn(
		NRF_MODEM_GNSS_USE_CASE_MULTIPLE_HOT_START, 0);
	__cmock_nrf_modem_gnss_start_ExpectAndReturn(0);

	__mock_nrf_modem_at_scanf_ExpectAndReturn(
		"AT%XSYSTEMMODE?", "%%XSYSTEMMODE: %d,%d,%d,%d,%d,%d", 4);
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* LTE-M support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* NB-IoT support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* GNSS support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(0); /* LTE preference */

#if !defined(CONFIG_TEST_LOCATION_TEST_AGNSS)
	/* PSM is configured */
	__cmock_nrf_modem_at_cmd_ExpectAndReturn(NULL, 0, "AT%%XMONITOR", 0);
	__cmock_nrf_modem_at_cmd_IgnoreArg_buf();
	__cmock_nrf_modem_at_cmd_IgnoreArg_len();
	__cmock_nrf_modem_at_cmd_ReturnArrayThruPtr_buf(
		(char *)xmonitor_resp_psm_on, sizeof(xmonitor_resp_psm_on));
#endif

	err = location_request(&config);
	TEST_ASSERT_EQUAL(0, err);

	k_sleep(K_SECONDS(1));

	/* Make sure cellular location from cloud is ignored when GNSS method is
	 * being executed.
	 */
	struct location_data location_data = {
		.latitude = 61.50375,
		.longitude = 23.896979,
		.accuracy = 750.0,
		.datetime.valid = false
	};

	location_cloud_location_ext_result_set(LOCATION_EXT_RESULT_SUCCESS, &location_data);

	k_sleep(K_SECONDS(1));

	__cmock_nrf_modem_gnss_read_ExpectAndReturn(
		NULL, sizeof(test_pvt_data), NRF_MODEM_GNSS_DATA_PVT, 0);
	__cmock_nrf_modem_gnss_read_IgnoreArg_buf();
	__cmock_nrf_modem_gnss_read_ReturnMemThruPtr_buf(&test_pvt_data, sizeof(test_pvt_data));
	__cmock_nrf_modem_gnss_stop_ExpectAndReturn(0);
	method_gnss_event_handler(NRF_MODEM_GNSS_EVT_PVT);

	k_sleep(K_MSEC(1));
}

/********* TESTS WITH SEVERAL POSITIONING METHODS ***********************/

/* Test default location request where fallback from GNSS to cellular occurs. */
void test_location_request_default(void)
{
#if !defined(CONFIG_LOCATION_METHOD_WIFI)
#if !defined(CONFIG_LOCATION_SERVICE_EXTERNAL)
	int err;

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_STARTED;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_GNSS;
	location_cb_expected++;
#endif
#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_FALLBACK;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_GNSS;
	location_cb_expected++;
#endif
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_LOCATION;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_CELLULAR;
	test_location_event_data[location_cb_expected].location.latitude = 61.50375;
	test_location_event_data[location_cb_expected].location.longitude = 23.896979;
	test_location_event_data[location_cb_expected].location.accuracy = 750.0;
#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].location.details.cellular.ncells_count = 1;
	test_location_event_data[location_cb_expected].location.details.cellular.gci_cells_count =
		3;
#endif
	location_cb_expected++;

	test_pvt_data.flags = NRF_MODEM_GNSS_PVT_FLAG_FIX_VALID;

	__cmock_nrf_modem_gnss_event_handler_set_ExpectAndReturn(&method_gnss_event_handler, 0);

#if defined(CONFIG_TEST_LOCATION_TEST_AGNSS)
	/* Setting values which doesn't require new A-GNSS request */
	struct nrf_modem_gnss_agnss_expiry agnss_expiry = {
		.data_flags = 0,
		.utc_expiry = 0xffff,
		.klob_expiry = 0xffff,
		.neq_expiry = 0xffff,
		.integrity_expiry = 0xffff,
		.position_expiry = 0xffff };

	__cmock_nrf_modem_gnss_agnss_expiry_get_ExpectAndReturn(NULL, 0);
	__cmock_nrf_modem_gnss_agnss_expiry_get_IgnoreArg_agnss_expiry();
	__cmock_nrf_modem_gnss_agnss_expiry_get_ReturnMemThruPtr_agnss_expiry(
		&agnss_expiry, sizeof(agnss_expiry));
#endif
	__cmock_nrf_modem_gnss_fix_interval_set_ExpectAndReturn(1, 0);
	__cmock_nrf_modem_gnss_use_case_set_ExpectAndReturn(
		NRF_MODEM_GNSS_USE_CASE_MULTIPLE_HOT_START, 0);
	__cmock_nrf_modem_gnss_start_ExpectAndReturn(0);

	__mock_nrf_modem_at_scanf_ExpectAndReturn(
		"AT%XSYSTEMMODE?", "%%XSYSTEMMODE: %d,%d,%d,%d,%d,%d", 4);
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* LTE-M support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* NB-IoT support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* GNSS support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(0); /* LTE preference */

	err = location_request(NULL);
	TEST_ASSERT_EQUAL(0, err);

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	/* Wait for LOCATION_EVT_STARTED */
	err = k_sem_take(&event_handler_called_sem, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);
#endif

#if !defined(CONFIG_TEST_LOCATION_TEST_AGNSS)
	__cmock_nrf_modem_at_cmd_ExpectAndReturn(NULL, 0, "AT%%XMONITOR", 0);
	__cmock_nrf_modem_at_cmd_IgnoreArg_buf();
	__cmock_nrf_modem_at_cmd_IgnoreArg_len();
	__cmock_nrf_modem_at_cmd_ReturnArrayThruPtr_buf(
		(char *)xmonitor_resp, sizeof(xmonitor_resp));
#endif
	at_monitor_dispatch("+CSCON: 0");
	k_sleep(K_MSEC(1));

	__cmock_nrf_modem_gnss_read_ExpectAndReturn(
		NULL, sizeof(test_pvt_data), NRF_MODEM_GNSS_DATA_PVT, -EINVAL);
	__cmock_nrf_modem_gnss_read_IgnoreArg_buf();
	__cmock_nrf_modem_gnss_read_ReturnMemThruPtr_buf(&test_pvt_data, sizeof(test_pvt_data));
	method_gnss_event_handler(NRF_MODEM_GNSS_EVT_PVT);

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	/* Wait for LOCATION_EVT_FALLBACK */
	err = k_sem_take(&event_handler_called_sem, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);
#endif
	/***** Fallback to cellular *****/

	__mock_nrf_modem_at_printf_ExpectAndReturn("AT%NCELLMEAS=1", 0);
	__cmock_nrf_modem_at_cmd_ExpectAndReturn(NULL, 0, "AT+CGACT?", 0);
	__cmock_nrf_modem_at_cmd_IgnoreArg_buf();
	__cmock_nrf_modem_at_cmd_IgnoreArg_len();
	__cmock_nrf_modem_at_cmd_ReturnArrayThruPtr_buf(
		(char *)cgact_resp_active, sizeof(cgact_resp_active));

	__mock_nrf_modem_at_printf_ExpectAndReturn("AT%NCELLMEAS=3,5", 0);

	__mock_nrf_modem_at_printf_ExpectAndReturn("AT%NCELLMEAS=4,4", 0);

	/* TODO: Add support for nRF Cloud */

	/* Wait a bit so that NCELLMEAS is sent from location lib before we send a response.
	 * Otherwise, lte_lc would ignore NCELLMEAS notification because no NCELLMEAS on going
	 * from lte_lc point of view.
	 */
	k_sleep(K_MSEC(1));

	/* Trigger NCELLMEAS response which further triggers the rest of the location calculation */
	at_monitor_dispatch(ncellmeas_resp_pci1);

	k_sleep(K_MSEC(1));
	at_monitor_dispatch(ncellmeas_resp_gci1);
	k_sleep(K_MSEC(1));

	cellular_coap_req_resp_handle(location_cb_expected - 1);

	/* Although 5 cells are returned, we only request 4 including service cell so 3 GCI cells */
	at_monitor_dispatch(ncellmeas_resp_gci5);
	k_sleep(K_MSEC(1));
#endif
#endif
}

/* Test location request with:
 * - LOCATION_REQ_MODE_ALL for cellular and GNSS positioning
 * - undefined timeout
 * - negative timeout
 */
void test_location_request_mode_all_cellular_gnss(void)
{
#if !defined(CONFIG_LOCATION_SERVICE_EXTERNAL)
	int err;

	struct location_config config = { 0 };
	enum location_method methods[] = {LOCATION_METHOD_CELLULAR, LOCATION_METHOD_GNSS};

	location_config_defaults_set(&config, 2, methods);
	config.mode = LOCATION_REQ_MODE_ALL;
	config.methods[0].cellular.timeout = SYS_FOREVER_MS;
	config.methods[0].cellular.cell_count = 1;
	config.methods[1].gnss.timeout = -10;

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_STARTED;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_CELLULAR;
	location_cb_expected++;
#endif

	test_location_event_data[location_cb_expected].id = LOCATION_EVT_LOCATION;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_CELLULAR;
	test_location_event_data[location_cb_expected].location.latitude = 61.50375;
	test_location_event_data[location_cb_expected].location.longitude = 23.896979;
	test_location_event_data[location_cb_expected].location.accuracy = 750.0;
#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].location.details.cellular.ncells_count = 1;
	test_location_event_data[location_cb_expected].location.details.cellular.gci_cells_count =
		0;
#endif
	location_cb_expected++;
	location_cb_expected_2++;

	test_pvt_data.flags = NRF_MODEM_GNSS_PVT_FLAG_FIX_VALID;
	test_pvt_data.latitude = 60.987;
	test_pvt_data.longitude = -45.997;
	test_pvt_data.accuracy = 15.83;
	test_pvt_data.datetime.year = 2021;
	test_pvt_data.datetime.month = 8;
	test_pvt_data.datetime.day = 2;
	test_pvt_data.datetime.hour = 12;
	test_pvt_data.datetime.minute = 34;
	test_pvt_data.datetime.seconds = 23;
	test_pvt_data.datetime.ms = 789;
	test_pvt_data.sv[0].sv = 2;
	test_pvt_data.sv[0].flags = NRF_MODEM_GNSS_SV_FLAG_USED_IN_FIX;
	test_pvt_data.sv[1].sv = 4;
	test_pvt_data.sv[1].flags = NRF_MODEM_GNSS_SV_FLAG_USED_IN_FIX;
	test_pvt_data.sv[2].sv = 6;
	test_pvt_data.sv[2].flags = 0;
	test_pvt_data.sv[3].sv = 8;
	test_pvt_data.sv[3].flags = NRF_MODEM_GNSS_SV_FLAG_USED_IN_FIX;
	test_pvt_data.sv[4].sv = 10;
	test_pvt_data.sv[4].flags = NRF_MODEM_GNSS_SV_FLAG_USED_IN_FIX;
	test_pvt_data.sv[5].sv = 12;
	test_pvt_data.sv[5].flags = 0;

	test_location_event_data[location_cb_expected].id = LOCATION_EVT_LOCATION;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_GNSS;
	test_location_event_data[location_cb_expected].location.latitude = 60.987;
	test_location_event_data[location_cb_expected].location.longitude = -45.997;
	test_location_event_data[location_cb_expected].location.accuracy = 15.83;
	test_location_event_data[location_cb_expected].location.datetime.valid = true;
	test_location_event_data[location_cb_expected].location.datetime.year = 2021;
	test_location_event_data[location_cb_expected].location.datetime.month = 8;
	test_location_event_data[location_cb_expected].location.datetime.day = 2;
	test_location_event_data[location_cb_expected].location.datetime.hour = 12;
	test_location_event_data[location_cb_expected].location.datetime.minute = 34;
	test_location_event_data[location_cb_expected].location.datetime.second = 23;
	test_location_event_data[location_cb_expected].location.datetime.ms = 789;
#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].location.details.gnss.satellites_tracked = 6;
	test_location_event_data[location_cb_expected].location.details.gnss.satellites_used = 4;
	test_location_event_data[location_cb_expected].location.details.gnss.pvt_data =
		test_pvt_data;
#endif
	location_cb_expected++;
	location_cb_expected_2++;

	/* Add 2nd event handler to test that it receives the events too */
	err = location_handler_register(location_event_handler_2);
	TEST_ASSERT_EQUAL(0, err);

	/***** First cellular positioning *****/

	__mock_nrf_modem_at_printf_ExpectAndReturn("AT%NCELLMEAS=1", 0);
	__cmock_nrf_modem_at_cmd_ExpectAndReturn(NULL, 0, "AT+CGACT?", 0);
	__cmock_nrf_modem_at_cmd_IgnoreArg_buf();
	__cmock_nrf_modem_at_cmd_IgnoreArg_len();
	__cmock_nrf_modem_at_cmd_ReturnArrayThruPtr_buf(
		(char *)cgact_resp_active, sizeof(cgact_resp_active));

	err = location_request(&config);
	TEST_ASSERT_EQUAL(0, err);

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	/* Wait for LOCATION_EVT_STARTED */
	err = k_sem_take(&event_handler_called_sem, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);
	err = k_sem_take(&event_handler_called_sem_2, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);
#endif
	cellular_coap_req_resp_handle(location_cb_expected - 2);

	/* TODO: Add support for nRF Cloud */

	/* Wait a bit so that NCELLMEAS is sent before we send response */
	k_sleep(K_MSEC(1));

	/* Trigger NCELLMEAS response which further triggers the rest of the location calculation */
	at_monitor_dispatch(ncellmeas_resp_pci1);

	/* Wait for location_event_handler call for 3 seconds.
	 * If it doesn't happen, next assert will fail the test.
	 */
	err = k_sem_take(&event_handler_called_sem, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);

	err = k_sem_take(&event_handler_called_sem_2, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);

	/***** Then GNSS positioning *****/
	__cmock_nrf_modem_gnss_event_handler_set_ExpectAndReturn(&method_gnss_event_handler, 0);

#if defined(CONFIG_TEST_LOCATION_TEST_AGNSS)
	struct nrf_modem_gnss_agnss_expiry agnss_expiry = {
		.data_flags = 0,
		.utc_expiry = 0xffff,
		.klob_expiry = 0xffff,
		.neq_expiry = 0xffff,
		.integrity_expiry = 0xffff,
		.position_expiry = 0xffff };

	__cmock_nrf_modem_gnss_agnss_expiry_get_ExpectAndReturn(NULL, 0);
	__cmock_nrf_modem_gnss_agnss_expiry_get_IgnoreArg_agnss_expiry();
	__cmock_nrf_modem_gnss_agnss_expiry_get_ReturnMemThruPtr_agnss_expiry(
		&agnss_expiry, sizeof(agnss_expiry));
#endif
	__cmock_nrf_modem_gnss_fix_interval_set_ExpectAndReturn(1, 0);
	__cmock_nrf_modem_gnss_use_case_set_ExpectAndReturn(
		NRF_MODEM_GNSS_USE_CASE_MULTIPLE_HOT_START, 0);
	__cmock_nrf_modem_gnss_start_ExpectAndReturn(0);

	__mock_nrf_modem_at_scanf_ExpectAndReturn(
		"AT%XSYSTEMMODE?", "%%XSYSTEMMODE: %d,%d,%d,%d,%d,%d", 4);
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* LTE-M support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* NB-IoT support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* GNSS support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(0); /* LTE preference */

#if !defined(CONFIG_TEST_LOCATION_TEST_AGNSS)
	__cmock_nrf_modem_at_cmd_ExpectAndReturn(NULL, 0, "AT%%XMONITOR", 0);
	__cmock_nrf_modem_at_cmd_IgnoreArg_buf();
	__cmock_nrf_modem_at_cmd_IgnoreArg_len();
	__cmock_nrf_modem_at_cmd_ReturnArrayThruPtr_buf(
		(char *)xmonitor_resp, sizeof(xmonitor_resp));
#endif
	at_monitor_dispatch("+CSCON: 0");
	k_sleep(K_MSEC(1));

	__cmock_nrf_modem_gnss_read_ExpectAndReturn(
		NULL, sizeof(test_pvt_data), NRF_MODEM_GNSS_DATA_PVT, 0);
	__cmock_nrf_modem_gnss_read_IgnoreArg_buf();
	__cmock_nrf_modem_gnss_read_ReturnMemThruPtr_buf(&test_pvt_data, sizeof(test_pvt_data));
	__cmock_nrf_modem_gnss_stop_ExpectAndReturn(0);
	method_gnss_event_handler(NRF_MODEM_GNSS_EVT_PVT);
	k_sleep(K_MSEC(1));
#endif
}

/* Test location request error/timeout with :
 * - Use cellular and GNSS positioning and error and timeout occurs, respectively
 * - Use LOCATION_REQ_MODE_ALL so we can check timeout event ID for both methods
 * - Tests also case when all fallbacks are failing
 */
void test_location_request_mode_all_cellular_error_gnss_timeout(void)
{
	int err;

	struct location_config config = { 0 };
	enum location_method methods[] = {LOCATION_METHOD_CELLULAR, LOCATION_METHOD_GNSS};

	location_config_defaults_set(&config, 2, methods);
	config.mode = LOCATION_REQ_MODE_ALL;
	config.methods[0].cellular.cell_count = 1;
	config.methods[1].gnss.timeout = 100;

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_STARTED;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_CELLULAR;
	location_cb_expected++;
#endif
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_ERROR;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_CELLULAR;
	location_cb_expected++;

	test_location_event_data[location_cb_expected].id = LOCATION_EVT_TIMEOUT;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_GNSS;
	location_cb_expected++;

	/* Deregister 2nd event handler used in previous test.
	 * Ignoring return value as in some configurations it hasn't been registered
	 */
	(void)location_handler_deregister(location_event_handler_2);

	/***** First cellular positioning *****/
	__mock_nrf_modem_at_printf_ExpectAndReturn("AT%NCELLMEAS=1", -EFAULT);

	err = location_request(&config);
	TEST_ASSERT_EQUAL(0, err);

#if defined(CONFIG_LOCATION_DATA_DETAILS)
	/* Wait for LOCATION_EVT_STARTED */
	err = k_sem_take(&event_handler_called_sem, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);
#endif
	/* Wait for location_event_handler call for 3 seconds.
	 * If it doesn't happen, next assert will fail the test.
	 */
	err = k_sem_take(&event_handler_called_sem, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);

	/***** Then GNSS positioning *****/
	__cmock_nrf_modem_gnss_event_handler_set_ExpectAndReturn(&method_gnss_event_handler, 0);

#if defined(CONFIG_TEST_LOCATION_TEST_AGNSS)
	struct nrf_modem_gnss_agnss_expiry agnss_expiry = {
		.data_flags = 0,
		.utc_expiry = 0xffff,
		.klob_expiry = 0xffff,
		.neq_expiry = 0xffff,
		.integrity_expiry = 0xffff,
		.position_expiry = 0xffff };

	__cmock_nrf_modem_gnss_agnss_expiry_get_ExpectAndReturn(NULL, 0);
	__cmock_nrf_modem_gnss_agnss_expiry_get_IgnoreArg_agnss_expiry();
	__cmock_nrf_modem_gnss_agnss_expiry_get_ReturnMemThruPtr_agnss_expiry(
		&agnss_expiry, sizeof(agnss_expiry));
#endif
	__cmock_nrf_modem_gnss_fix_interval_set_ExpectAndReturn(1, 0);
	__cmock_nrf_modem_gnss_use_case_set_ExpectAndReturn(
		NRF_MODEM_GNSS_USE_CASE_MULTIPLE_HOT_START, 0);
	__cmock_nrf_modem_gnss_start_ExpectAndReturn(0);

	__mock_nrf_modem_at_scanf_ExpectAndReturn(
		"AT%XSYSTEMMODE?", "%%XSYSTEMMODE: %d,%d,%d,%d,%d,%d", 4);
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* LTE-M support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* NB-IoT support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* GNSS support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(0); /* LTE preference */

#if !defined(CONFIG_TEST_LOCATION_TEST_AGNSS)
	__cmock_nrf_modem_at_cmd_ExpectAndReturn(NULL, 0, "AT%%XMONITOR", 0);
	__cmock_nrf_modem_at_cmd_IgnoreArg_buf();
	__cmock_nrf_modem_at_cmd_IgnoreArg_len();
	__cmock_nrf_modem_at_cmd_ReturnArrayThruPtr_buf(
		(char *)xmonitor_resp, sizeof(xmonitor_resp));
#endif
	__cmock_nrf_modem_gnss_stop_ExpectAndReturn(0);

	at_monitor_dispatch("+CSCON: 0");
	k_sleep(K_MSEC(1));
}

/********* TESTS PERIODIC POSITIONING REQUESTS ***********************/

/* Test periodic location request and cancel it once some iterations are done. */
void test_location_gnss_periodic(void)
{
#if !defined(CONFIG_LOCATION_DATA_DETAILS)
	int err;
	struct location_config config = { 0 };
	enum location_method methods[] = {LOCATION_METHOD_GNSS};

	location_config_defaults_set(&config, 1, methods);
	config.interval = 1;
	config.methods[0].gnss.timeout = 120 * MSEC_PER_SEC;
	config.methods[0].gnss.accuracy = LOCATION_ACCURACY_NORMAL;

	test_location_event_data[location_cb_expected].id = LOCATION_EVT_LOCATION;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_GNSS;
	test_location_event_data[location_cb_expected].location.latitude = 61.005;
	test_location_event_data[location_cb_expected].location.longitude = -45.997;
	test_location_event_data[location_cb_expected].location.accuracy = 15.83;
	test_location_event_data[location_cb_expected].location.datetime.valid = true;
	test_location_event_data[location_cb_expected].location.datetime.year = 2021;
	test_location_event_data[location_cb_expected].location.datetime.month = 8;
	test_location_event_data[location_cb_expected].location.datetime.day = 13;
	test_location_event_data[location_cb_expected].location.datetime.hour = 12;
	test_location_event_data[location_cb_expected].location.datetime.minute = 34;
	test_location_event_data[location_cb_expected].location.datetime.second = 56;
	test_location_event_data[location_cb_expected].location.datetime.ms = 789;
	location_cb_expected++;

	test_location_event_data[location_cb_expected].id = LOCATION_EVT_LOCATION;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_GNSS;
	test_location_event_data[location_cb_expected].location.latitude = 61.005;
	test_location_event_data[location_cb_expected].location.longitude = -44.123;
	test_location_event_data[location_cb_expected].location.accuracy = 15.83;
	test_location_event_data[location_cb_expected].location.datetime.valid = true;
	test_location_event_data[location_cb_expected].location.datetime.year = 2021;
	test_location_event_data[location_cb_expected].location.datetime.month = 8;
	test_location_event_data[location_cb_expected].location.datetime.day = 13;
	test_location_event_data[location_cb_expected].location.datetime.hour = 12;
	test_location_event_data[location_cb_expected].location.datetime.minute = 34;
	test_location_event_data[location_cb_expected].location.datetime.second = 56;
	test_location_event_data[location_cb_expected].location.datetime.ms = 789;
	location_cb_expected++;

	test_pvt_data.flags = NRF_MODEM_GNSS_PVT_FLAG_FIX_VALID;
	test_pvt_data.latitude = 61.005;
	test_pvt_data.longitude = -45.997;
	test_pvt_data.accuracy = 15.83;
	test_pvt_data.datetime.year = 2021;
	test_pvt_data.datetime.month = 8;
	test_pvt_data.datetime.day = 13;
	test_pvt_data.datetime.hour = 12;
	test_pvt_data.datetime.minute = 34;
	test_pvt_data.datetime.seconds = 56;
	test_pvt_data.datetime.ms = 789;

	__cmock_nrf_modem_gnss_event_handler_set_ExpectAndReturn(&method_gnss_event_handler, 0);

#if defined(CONFIG_TEST_LOCATION_TEST_AGNSS)
	struct nrf_modem_gnss_agnss_expiry agnss_expiry = {
		.data_flags = 0,
		.utc_expiry = 0xffff,
		.klob_expiry = 0xffff,
		.neq_expiry = 0xffff,
		.integrity_expiry = 0xffff,
		.position_expiry = 0xffff };

	__cmock_nrf_modem_gnss_agnss_expiry_get_ExpectAndReturn(NULL, 0);
	__cmock_nrf_modem_gnss_agnss_expiry_get_IgnoreArg_agnss_expiry();
	__cmock_nrf_modem_gnss_agnss_expiry_get_ReturnMemThruPtr_agnss_expiry(
		&agnss_expiry, sizeof(agnss_expiry));
#endif
	__cmock_nrf_modem_gnss_fix_interval_set_ExpectAndReturn(1, 0);
	__cmock_nrf_modem_gnss_use_case_set_ExpectAndReturn(
		NRF_MODEM_GNSS_USE_CASE_MULTIPLE_HOT_START, 0);
	__cmock_nrf_modem_gnss_start_ExpectAndReturn(0);

	__mock_nrf_modem_at_scanf_ExpectAndReturn(
		"AT%XSYSTEMMODE?", "%%XSYSTEMMODE: %d,%d,%d,%d,%d,%d", 4);
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* LTE-M support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* NB-IoT support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* GNSS support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(0); /* LTE preference */

	err = location_request(&config);
	TEST_ASSERT_EQUAL(0, err);

#if !defined(CONFIG_TEST_LOCATION_TEST_AGNSS)
	__cmock_nrf_modem_at_cmd_ExpectAndReturn(NULL, 0, "AT%%XMONITOR", 0);
	__cmock_nrf_modem_at_cmd_IgnoreArg_buf();
	__cmock_nrf_modem_at_cmd_IgnoreArg_len();
	__cmock_nrf_modem_at_cmd_ReturnArrayThruPtr_buf(
		(char *)xmonitor_resp, sizeof(xmonitor_resp));
#endif
	at_monitor_dispatch("+CSCON: 0");
	k_sleep(K_MSEC(1));

	__cmock_nrf_modem_gnss_read_ExpectAndReturn(
		NULL, sizeof(test_pvt_data), NRF_MODEM_GNSS_DATA_PVT, 0);
	__cmock_nrf_modem_gnss_read_IgnoreArg_buf();
	__cmock_nrf_modem_gnss_read_ReturnMemThruPtr_buf(&test_pvt_data, sizeof(test_pvt_data));
	__cmock_nrf_modem_gnss_stop_ExpectAndReturn(0);
	method_gnss_event_handler(NRF_MODEM_GNSS_EVT_PVT);
	k_sleep(K_MSEC(1));

	/* Wait for location_event_handler call for 3 seconds.
	 * If it doesn't happen, next assert will fail the test.
	 */
	err = k_sem_take(&event_handler_called_sem, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);
	k_sleep(K_MSEC(1));

	/* 2nd GNSS fix */
	test_pvt_data.flags = NRF_MODEM_GNSS_PVT_FLAG_FIX_VALID;
	test_pvt_data.latitude = 61.005;
	test_pvt_data.longitude = -44.123;
	test_pvt_data.accuracy = 15.83;
	test_pvt_data.datetime.year = 2021;
	test_pvt_data.datetime.month = 8;
	test_pvt_data.datetime.day = 13;
	test_pvt_data.datetime.hour = 12;
	test_pvt_data.datetime.minute = 34;
	test_pvt_data.datetime.seconds = 56;
	test_pvt_data.datetime.ms = 789;

	__cmock_nrf_modem_gnss_event_handler_set_ExpectAndReturn(&method_gnss_event_handler, 0);

#if defined(CONFIG_TEST_LOCATION_TEST_AGNSS)
	__cmock_nrf_modem_gnss_agnss_expiry_get_ExpectAndReturn(NULL, 0);
	__cmock_nrf_modem_gnss_agnss_expiry_get_IgnoreArg_agnss_expiry();
	__cmock_nrf_modem_gnss_agnss_expiry_get_ReturnMemThruPtr_agnss_expiry(
		&agnss_expiry, sizeof(agnss_expiry));
#endif
	__cmock_nrf_modem_gnss_fix_interval_set_ExpectAndReturn(1, 0);
	__cmock_nrf_modem_gnss_use_case_set_ExpectAndReturn(
		NRF_MODEM_GNSS_USE_CASE_MULTIPLE_HOT_START, 0);
	__cmock_nrf_modem_gnss_start_ExpectAndReturn(0);

	__mock_nrf_modem_at_scanf_ExpectAndReturn(
		"AT%XSYSTEMMODE?", "%%XSYSTEMMODE: %d,%d,%d,%d,%d,%d", 4);
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* LTE-M support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* NB-IoT support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(1); /* GNSS support */
	__mock_nrf_modem_at_scanf_ReturnVarg_int(0); /* LTE preference */

#if !defined(CONFIG_TEST_LOCATION_TEST_AGNSS)
	__cmock_nrf_modem_at_cmd_ExpectAndReturn(NULL, 0, "AT%%XMONITOR", 0);
	__cmock_nrf_modem_at_cmd_IgnoreArg_buf();
	__cmock_nrf_modem_at_cmd_IgnoreArg_len();
	__cmock_nrf_modem_at_cmd_ReturnArrayThruPtr_buf(
		(char *)xmonitor_resp, sizeof(xmonitor_resp));
#endif
	k_sleep(K_MSEC(1500));
	at_monitor_dispatch("+CSCON: 0");
	k_sleep(K_MSEC(1));

	__cmock_nrf_modem_gnss_read_ExpectAndReturn(
		NULL, sizeof(test_pvt_data), NRF_MODEM_GNSS_DATA_PVT, 0);
	__cmock_nrf_modem_gnss_read_IgnoreArg_buf();
	__cmock_nrf_modem_gnss_read_ReturnMemThruPtr_buf(&test_pvt_data, sizeof(test_pvt_data));
	__cmock_nrf_modem_gnss_stop_ExpectAndReturn(0);
	method_gnss_event_handler(NRF_MODEM_GNSS_EVT_PVT);

	/* Wait for location_event_handler call for 3 seconds.
	 * If it doesn't happen, next assert will fail the test.
	 */
	err = k_sem_take(&event_handler_called_sem, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);
	k_sleep(K_MSEC(1));

	/* Stop periodic by cancelling location request */
	__cmock_nrf_modem_gnss_stop_ExpectAndReturn(0);
	err = location_request_cancel();
	TEST_ASSERT_EQUAL(0, err);
	k_sleep(K_MSEC(1));

	/* Check that no actions are taken if GNSS event is sent after cancelling */
	method_gnss_event_handler(NRF_MODEM_GNSS_EVT_PVT);
	k_sleep(K_MSEC(1));
#endif
}

/* Test periodic location request and cancel it once some iterations are done. */
void test_location_cellular_periodic(void)
{
#if !defined(CONFIG_LOCATION_DATA_DETAILS)
#if !defined(CONFIG_LOCATION_SERVICE_EXTERNAL)
	int err;
	struct location_config config = { 0 };
	enum location_method methods[] = {LOCATION_METHOD_CELLULAR};

	location_config_defaults_set(&config, 1, methods);
	config.interval = 1;
	config.methods[0].cellular.cell_count = 1;

	test_location_event_data[location_cb_expected].id = LOCATION_EVT_LOCATION;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_CELLULAR;
	test_location_event_data[location_cb_expected].location.latitude = 61.50375;
	test_location_event_data[location_cb_expected].location.longitude = 23.896979;
	test_location_event_data[location_cb_expected].location.accuracy = 750.0;
	test_location_event_data[location_cb_expected].location.datetime.valid = false;
	location_cb_expected++;

	/* TODO: Set different values to first iteration */
	test_location_event_data[location_cb_expected].id = LOCATION_EVT_LOCATION;
	test_location_event_data[location_cb_expected].method = LOCATION_METHOD_CELLULAR;
	test_location_event_data[location_cb_expected].location.latitude = 61.5037;
	test_location_event_data[location_cb_expected].location.longitude = 23.896979;
	test_location_event_data[location_cb_expected].location.accuracy = 750.0;
	test_location_event_data[location_cb_expected].location.datetime.valid = false;
	location_cb_expected++;

	__mock_nrf_modem_at_printf_ExpectAndReturn("AT%NCELLMEAS=1", 0);
	__cmock_nrf_modem_at_cmd_ExpectAndReturn(NULL, 0, "AT+CGACT?", 0);
	__cmock_nrf_modem_at_cmd_IgnoreArg_buf();
	__cmock_nrf_modem_at_cmd_IgnoreArg_len();
	__cmock_nrf_modem_at_cmd_ReturnArrayThruPtr_buf(
		(char *)cgact_resp_active, sizeof(cgact_resp_active));

	cellular_coap_req_resp_handle(0);

	/* TODO: Add support for nRF Cloud */

	err = location_request(&config);
	TEST_ASSERT_EQUAL(0, err);
	k_sleep(K_MSEC(1));

	/* Trigger NCELLMEAS response which further triggers the rest of the location calculation */
	at_monitor_dispatch(ncellmeas_resp_pci1);

	/* Wait for location_event_handler call for 3 seconds.
	 * If it doesn't happen, next assert will fail the test.
	 */
	err = k_sem_take(&event_handler_called_sem, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);
	k_sleep(K_MSEC(1));

	cellular_coap_req_resp_handle(1);

	/* TODO: Add support for nRF Cloud */

	__mock_nrf_modem_at_printf_ExpectAndReturn("AT%NCELLMEAS=1", 0);
	__cmock_nrf_modem_at_cmd_ExpectAndReturn(NULL, 0, "AT+CGACT?", 0);
	__cmock_nrf_modem_at_cmd_IgnoreArg_buf();
	__cmock_nrf_modem_at_cmd_IgnoreArg_len();
	__cmock_nrf_modem_at_cmd_ReturnArrayThruPtr_buf(
		(char *)cgact_resp_active, sizeof(cgact_resp_active));
	/* Wait a bit more than the interval so that NCELLMEAS is sent before we send response
	 * Note that we could first send results and then location library would send NCELLMEAS and
	 * the test wouldn't see a failure so these things would need to be checked from the logs.
	 */
	k_sleep(K_MSEC(1500));
	/* Trigger NCELLMEAS response which further triggers the rest of the location calculation */
	at_monitor_dispatch(ncellmeas_resp_pci1);

	/* Wait for location_event_handler call for 3 seconds.
	 * If it doesn't happen, next assert will fail the test.
	 */
	err = k_sem_take(&event_handler_called_sem, K_SECONDS(3));
	TEST_ASSERT_EQUAL(0, err);
	k_sleep(K_MSEC(1));

	/* Stop periodic by cancelling location request */
	err = location_request_cancel();
	TEST_ASSERT_EQUAL(0, err);
	k_sleep(K_MSEC(1));
#endif
#endif
}

/* This is needed because AT Monitor library is initialized in SYS_INIT. */
static int location_test_sys_init(void)
{
	__cmock_nrf_modem_at_notif_handler_set_ExpectAnyArgsAndReturn(0);

	return 0;
}

/* It is required to be added to each test. That is because unity's
 * main may return nonzero, while zephyr's main currently must
 * return 0 in all cases (other values are reserved).
 */
extern int unity_main(void);

int main(void)
{
	(void)unity_main();

	return 0;
}

SYS_INIT(location_test_sys_init, POST_KERNEL, 0);
