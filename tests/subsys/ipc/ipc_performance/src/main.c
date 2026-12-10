/*
 * Copyright (c) 2026, Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/ztest.h>
#include <zephyr/sys/cpu_load.h>
#include <zephyr/random/random.h>
#include <zephyr/drivers/counter.h>
#include <zephyr/ipc/ipc_service.h>

#if defined(CONFIG_SOC_NRF5340_CPUAPP)
#include <nrf53_cpunet_mgmt.h>
#endif

#define IPC_TIMEOUT_MS		       5000
#define TEST_TIMER_COUNT_TIME_LIMIT_MS 500
#define NUMBER_OF_IPC_MESSAGES_TO_TEST 5000
#define DEAD_TIME_MS		       100
#define MAX_MESSAGE_SIZE	       128

const struct device *const ipc0_instance = DEVICE_DT_GET(DT_NODELABEL(ipc0));
const struct device *const tst_timer_dev = DEVICE_DT_GET(DT_ALIAS(tst_timer));

K_SEM_DEFINE(endpoint_bound_sem, 0, 1);
K_SEM_DEFINE(recv_data_ready_sem, 0, 1);

struct performance_counters {
	uint32_t correct_transmission_rounds;
	uint32_t rounds_skipped_due_to_send_error;
	uint32_t rounds_skipped_due_to_tx_busy;
	uint32_t rounds_skipped_due_to_sequence_number_mismatch;
	uint32_t rounds_without_full_message_transferred;
	uint32_t rounds_skipped_due_to_rx_timeout;
	uint32_t rounds_skipped_due_to_tx_rx_data_mismatch;
};

struct test_data {
	uint32_t sequence_number;
	uint8_t payload[MAX_MESSAGE_SIZE];
};

struct throughput_limit {
	size_t message_size;
	uint32_t min_throughput_bps;
};

/* Minimal full duplex throughput, ~15% below the measured values */
static const struct throughput_limit icmsg_throughput_limits[] = {
	{.message_size = 8, .min_throughput_bps = 200000},
	{.message_size = 32, .min_throughput_bps = 740000},
	{.message_size = 64, .min_throughput_bps = 1340000},
	{.message_size = 128, .min_throughput_bps = 2270000},
};

static const struct throughput_limit icbmsg_throughput_limits[] = {
	{.message_size = 8, .min_throughput_bps = 270000},
	{.message_size = 32, .min_throughput_bps = 1070000},
	{.message_size = 64, .min_throughput_bps = 2130000},
	{.message_size = 128, .min_throughput_bps = 3490000},
};

static const struct throughput_limit default_throughput_limits[] = {
	{.message_size = 8, .min_throughput_bps = 80000},
	{.message_size = 32, .min_throughput_bps = 310000},
	{.message_size = 64, .min_throughput_bps = 560000},
	{.message_size = 128, .min_throughput_bps = 930000},
};

struct ipc_performance_fixture {
	struct ipc_ept tst_endpoint;
	struct performance_counters tst_counters;
};

static struct test_data tst_tx_data;
static struct test_data tst_rx_data;

void configure_test_timer(const struct device *timer_dev, uint32_t count_time_ms)
{
	struct counter_alarm_cfg counter_cfg;

	counter_cfg.flags = 0;
	counter_cfg.ticks = counter_us_to_ticks(timer_dev, (uint64_t)count_time_ms * 1000);
	counter_cfg.user_data = &counter_cfg;
}

static void ep_bound_callback(void *priv)
{
	k_sem_give(&endpoint_bound_sem);
}

static void ep_unbound_callback(void *priv)
{
	TC_PRINT("IPC endpoint unbounded\n");
}

static void ep_recv_callback(const void *data, size_t len, void *priv)
{
	memcpy(&tst_rx_data, data, len);
	k_sem_give(&recv_data_ready_sem);
}

static void ep_error_callback(const char *message, void *priv)
{
	TC_PRINT("IPC data error: %s\n", message);
}

static struct ipc_ept_cfg test_ep_cfg = {
	.name = "ep0",
	.cb =
		{
			.bound = ep_bound_callback,
			.unbound = ep_unbound_callback,
			.received = ep_recv_callback,
			.error = ep_error_callback,
		},
};

static void configure_ipc(struct ipc_ept *endpoint)
{
	int ret;

	ret = ipc_service_open_instance(ipc0_instance);
	zassert_false((ret < 0) && (ret != -EALREADY), "IPC instance open failed\n");
	TC_PRINT("Instance opened\n");

	ret = ipc_service_register_endpoint(ipc0_instance, endpoint, &test_ep_cfg);
	zassert_ok(ret, "IPC endpoint register failed\n");
	TC_PRINT("Endpoint registered\n");

	TC_PRINT("Waiting for binding\n");
	ret = k_sem_take(&endpoint_bound_sem, K_MSEC(IPC_TIMEOUT_MS));
	TC_PRINT("ret = %d\n", ret);
	zassert_ok(ret, "IPC timeout occurred while waiting for endpoint bound\n");
	TC_PRINT("Binding done\n");
}

static void unconfigure_ipc(struct ipc_ept *endpoint)
{

	int ret;

	ret = ipc_service_deregister_endpoint(endpoint);
	if (ret) {
		TC_PRINT("Failed to deregister IPC endpoint: %d\n", ret);
	} else {
		TC_PRINT("IPC endpoint deregistered\n");
	}

	ret = ipc_service_close_instance(ipc0_instance);
	if (ret) {
		TC_PRINT("Failed to close IPC instance: %d\n", ret);
	} else {
		TC_PRINT("IPC instance closed\n");
	}
}

static uint32_t get_minimal_throughput(const struct throughput_limit *limits, size_t count,
				       size_t message_size)
{
	if (message_size <= limits[0].message_size) {
		return limits[0].min_throughput_bps;
	}

	/*
	 * If given message size has no assigned limit
	 * then interpolate it
	 */
	for (size_t i = 1; i < count; i++) {
		if (message_size <= limits[i].message_size) {
			const struct throughput_limit *lo = &limits[i - 1];
			const struct throughput_limit *hi = &limits[i];

			return lo->min_throughput_bps +
			       (uint32_t)(((uint64_t)(hi->min_throughput_bps -
						      lo->min_throughput_bps) *
					   (message_size - lo->message_size)) /
					  (hi->message_size - lo->message_size));
		}
	}

	return limits[count - 1].min_throughput_bps;
}

static void calculate_and_assess_ipc_throughput(uint32_t measured_time_us, size_t bytes_sent,
						size_t message_size)
{
	uint64_t throughput_milli_bps;
	uint32_t min_throughput_bps;

	if (measured_time_us == 0U) {
		TC_PRINT("IPC throughput [B/s]: invalid (measured time is 0)\n");
		return;
	}

	/*
	 * x2 - due to full duplex loop (send then recv the same size)
	 * B/s = total_bytes * 1000000 / measured_time_us
	 * Scale by 1000 for three fractional digits (fixed point, milli-B/s).
	 */
	throughput_milli_bps = (uint64_t)(2 * bytes_sent * 1000000000ULL) / measured_time_us;

	TC_PRINT("IPC %u bytes transceived over %u us\n", bytes_sent * 2, measured_time_us);
	TC_PRINT("IPC full duplex throughput [B/s]: %llu.%03llu\n", throughput_milli_bps / 1000ULL,
		 throughput_milli_bps % 1000ULL);

	if (DT_NODE_HAS_COMPAT(DT_NODELABEL(ipc0), zephyr_ipc_icmsg)) {
		min_throughput_bps = get_minimal_throughput(
			icmsg_throughput_limits, ARRAY_SIZE(icmsg_throughput_limits), message_size);
	} else if (DT_NODE_HAS_COMPAT(DT_NODELABEL(ipc0), zephyr_ipc_icbmsg)) {
		min_throughput_bps =
			get_minimal_throughput(icbmsg_throughput_limits,
					       ARRAY_SIZE(icbmsg_throughput_limits), message_size);
	} else {
		min_throughput_bps =
			get_minimal_throughput(default_throughput_limits,
					       ARRAY_SIZE(default_throughput_limits), message_size);
	}

	TC_PRINT("Minimal expected throughput [B/s]: %u\n", min_throughput_bps);
	zexpect_true(throughput_milli_bps >= (uint64_t)min_throughput_bps * 1000ULL,
		     "IPC throughput below limit: %llu < %u B/s\n", throughput_milli_bps / 1000ULL,
		     min_throughput_bps);
}

static void assess_test_counters(struct performance_counters *counters)
{
	TC_PRINT(" ### Summary ###\n");
	TC_PRINT("correct_transmission_rounds %u:\n", counters->correct_transmission_rounds);
	TC_PRINT("rounds_skipped_due_to_send_error %u:\n",
		 counters->rounds_skipped_due_to_send_error);
	TC_PRINT("rounds_skipped_due_to_tx_busy %u:\n", counters->rounds_skipped_due_to_tx_busy);
	TC_PRINT("rounds_skipped_due_to_sequence_number_mismatch %u:\n",
		 counters->rounds_skipped_due_to_sequence_number_mismatch);
	TC_PRINT("rounds_without_full_message_transferred %u:\n",
		 counters->rounds_without_full_message_transferred);
	TC_PRINT("rounds_skipped_due_to_rx_timeout %u:\n",
		 counters->rounds_skipped_due_to_rx_timeout);
	TC_PRINT("rounds_skipped_due_to_tx_rx_data_mismatch %u:\n",
		 counters->rounds_skipped_due_to_tx_rx_data_mismatch);

	zexpect_ok(counters->rounds_skipped_due_to_send_error);
	zexpect_ok(counters->rounds_skipped_due_to_tx_busy);
	zexpect_ok(counters->rounds_skipped_due_to_sequence_number_mismatch);
	zexpect_ok(counters->rounds_without_full_message_transferred);
	zexpect_ok(counters->rounds_skipped_due_to_rx_timeout);
	zexpect_ok(counters->rounds_skipped_due_to_tx_rx_data_mismatch);
}

static void benchmark_ipc_transmission(struct ipc_performance_fixture *fixture, size_t message_size)
{
	int ret, status;
	int32_t cpu_load;
	uint32_t tst_timer_value;
	uint32_t bytes_sent = 0;
	uint32_t measured_time_us = 0;
	size_t sequence_number_size = sizeof(tst_tx_data.sequence_number);

	TC_PRINT("*********************************************\n");
	TC_PRINT("IPC message size [B]: %u\n", message_size);
	TC_PRINT("Number of IPC messages: %u\n", NUMBER_OF_IPC_MESSAGES_TO_TEST);

	zassert_true(message_size <= MAX_MESSAGE_SIZE, "Message size too big %u > %u\n",
		     message_size, MAX_MESSAGE_SIZE);
	zassert_true(message_size >= (sequence_number_size + 4), "Message size too small %u < %u\n",
		     message_size, sequence_number_size + 4);

	memset(&fixture->tst_counters, 0x00, sizeof(fixture->tst_counters));

	(void)cpu_load_get(true);
	counter_reset(tst_timer_dev);
	counter_start(tst_timer_dev);

	for (uint32_t i = 0; i < NUMBER_OF_IPC_MESSAGES_TO_TEST; i++) {
		memset(tst_tx_data.payload, sys_rand8_get(), message_size);
		memset(tst_rx_data.payload, 0xFF, message_size);
		tst_tx_data.sequence_number = i;
		tst_rx_data.sequence_number = 0xFF;
		k_sem_reset(&recv_data_ready_sem);

		ret = ipc_service_send(&fixture->tst_endpoint, (const void *)&tst_tx_data,
				       message_size);
		if (ret > 0) {
			status = k_sem_take(&recv_data_ready_sem, K_MSEC(IPC_TIMEOUT_MS));
			if ((status == -EAGAIN) || (status == -EBUSY)) {
				fixture->tst_counters.rounds_skipped_due_to_rx_timeout++;
			} else {
				/* Count and verify data only if the tranmission succeeds */
				bytes_sent += ret;
				if (tst_tx_data.sequence_number != tst_rx_data.sequence_number) {
					fixture->tst_counters
						.rounds_skipped_due_to_sequence_number_mismatch++;
				} else {
					if (ret < message_size) {
						fixture->tst_counters
							.rounds_without_full_message_transferred++;
						if (memcmp(tst_tx_data.payload, tst_rx_data.payload,
							   ret - sequence_number_size) != 0) {
							fixture->tst_counters
								.rounds_skipped_due_to_tx_rx_data_mismatch++;
						} else {
							fixture->tst_counters
								.correct_transmission_rounds++;
						}
					} else {
						if (memcmp(tst_tx_data.payload, tst_rx_data.payload,
							   message_size - sequence_number_size) !=
						    0) {
							fixture->tst_counters
								.rounds_skipped_due_to_tx_rx_data_mismatch++;
						} else {
							fixture->tst_counters
								.correct_transmission_rounds++;
						}
					}
				}
			}
		} else if (ret == -EBUSY) {
			fixture->tst_counters.rounds_skipped_due_to_tx_busy++;
		} else {
			fixture->tst_counters.rounds_skipped_due_to_send_error++;
		}
	}

	counter_get_value(tst_timer_dev, &tst_timer_value);
	counter_stop(tst_timer_dev);

	measured_time_us = counter_ticks_to_us(tst_timer_dev, tst_timer_value);
	cpu_load = cpu_load_get(true);

	TC_PRINT("Average round-trip (ping-pong) time: %u us\n",
		 measured_time_us / NUMBER_OF_IPC_MESSAGES_TO_TEST);
	calculate_and_assess_ipc_throughput(measured_time_us, bytes_sent, message_size);
	if (cpu_load > 0) {
		TC_PRINT("Measured CPU load %d.%d%%\n", cpu_load / 10, cpu_load % 10);
	} else {
		TC_PRINT("CPU load measurement failed: %d\n", cpu_load);
	}
	assess_test_counters(&fixture->tst_counters);

	TC_PRINT("*********************************************\n");
	k_msleep(DEAD_TIME_MS);
}

void *test_setup(void)
{
	static struct ipc_performance_fixture fixture;

	TC_PRINT("Start\n");

	configure_test_timer(tst_timer_dev, TEST_TIMER_COUNT_TIME_LIMIT_MS);
	configure_ipc(&fixture.tst_endpoint);
	k_msleep(DEAD_TIME_MS * 10);

	return &fixture;
}

ZTEST_F(ipc_performance, test_ipc_reconnection_time)
{
	uint32_t tst_timer_value;
	uint32_t measured_time_us = 0;

	if (!DT_NODE_HAS_COMPAT(DT_NODELABEL(ipc0), zephyr_ipc_icmsg)) {
		ztest_test_skip();
	}

	TC_PRINT("*********************************************\n");
	TC_PRINT("Test IPC reconnect time\n");

	counter_reset(tst_timer_dev);
	counter_start(tst_timer_dev);
	unconfigure_ipc(&fixture->tst_endpoint);
	configure_ipc(&fixture->tst_endpoint);
	counter_get_value(tst_timer_dev, &tst_timer_value);
	counter_stop(tst_timer_dev);

	measured_time_us = counter_ticks_to_us(tst_timer_dev, tst_timer_value);

	TC_PRINT("IPC reconnect time [us]: %u\n", measured_time_us);
	TC_PRINT("*********************************************\n");
}

ZTEST_F(ipc_performance, test_ipc_throughput_and_delay)
{
	benchmark_ipc_transmission(fixture, 8);
	benchmark_ipc_transmission(fixture, 32);
	benchmark_ipc_transmission(fixture, 64);
	benchmark_ipc_transmission(fixture, 128);
}

ZTEST_SUITE(ipc_performance, NULL, test_setup, NULL, NULL, NULL);