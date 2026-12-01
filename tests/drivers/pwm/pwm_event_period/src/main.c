/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/*
 * PWM PERIOD event (PWM_EVENT_TYPE_PERIOD) test for the nrfx PWM driver.
 *
 * The reference for every check is counted in hardware, independently of the driver,
 * with TIMERs in counter mode fed through DPPI:
 *  - PWMPERIODEND of the tested instance         -> test-timer-period-counter,
 *  - rising edges on the loopback input (GPIOTE) -> test-timer-edge-counter.
 *
 * Channel 0 of the tested instance (nodelabel "test-pwm") must be connected to the pin given by
 * the test-loopback-gpios property of the zephyr,user node (see the board overlays).
 */

#include <zephyr/kernel.h>
#include <zephyr/ztest.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/pm/device.h>
#include <zephyr/sys/atomic.h>

#include <gpiote_nrfx.h>
#include <nrfx_gpiote.h>
#include <helpers/nrfx_gppi.h>
#include <hal/nrf_gpio.h>
#include <hal/nrf_pwm.h>
#include <hal/nrf_timer.h>

#define PWM_NODE DT_NODELABEL(test_pwm)

#define PWM_REG  ((NRF_PWM_Type *)DT_REG_ADDR(PWM_NODE))

#define GPIOTE_INST NRF_DT_GPIOTE_INST(DT_PATH(zephyr_user), test_loopback_gpios)
#define GPIOTE_NODE DT_NODELABEL(CONCAT(gpiote, GPIOTE_INST))

#define LOOPBACK_PIN NRF_DT_GPIOS_TO_PSEL(DT_PATH(zephyr_user), test_loopback_gpios)

#define PERIOD_COUNTER_NODE DT_ALIAS(test_timer_period_counter)
#define EDGE_COUNTER_NODE   DT_ALIAS(test_timer_edge_counter)

BUILD_ASSERT(!DT_NODE_HAS_STATUS_OKAY(PERIOD_COUNTER_NODE) &&
	     !DT_NODE_HAS_STATUS_OKAY(EDGE_COUNTER_NODE),
	     "Timers must not be enabled in the devicetree as they are used directly by the test");

#define PERIOD_COUNTER ((NRF_TIMER_Type *)DT_REG_ADDR(PERIOD_COUNTER_NODE))
#define EDGE_COUNTER   ((NRF_TIMER_Type *)DT_REG_ADDR(EDGE_COUNTER_NODE))

/* Channel 0 is looped back, the remaining channels are not connected to any pin. */
#define CH_LOOP 0U
#define CH_1    1U
#define CH_2    2U

/* Default PWM period and an alternative one, used to test period conflicts. */
#define PERIOD_US     1000U
#define PERIOD_ALT_US 500U
/* Length of a single measurement window, and of a long one. */
#define WINDOW_MS      200U
#define LONG_WINDOW_MS 1000U
/* Number of test callbacks available (see test_cbs). */
#define CB_COUNT      3U
/* Initial value of the return code fields of test_cb, meaning "the action has not run yet". */
#define CB_NOT_RUN    1
/* Call number on which a callback performs its action (remove itself, set the duty cycle)... */
#define CB_ACT_AT        10U
/* ...and the time after which that action is certain to have happened. */
#define CB_ACT_WAIT_MS   ((CB_ACT_AT * PERIOD_US) / USEC_PER_MSEC + 10U)

/* Pulse widths for PERIOD_US: constant low, a signal, constant high. */
#define DUTY_0   0U
#define DUTY_50  (PERIOD_US / 2U)
#define DUTY_100 PERIOD_US

/* Bit selecting test_cbs[i] in the callback masks used by check_running(). */
#define CB(i) BIT(i)

/* A registered callback together with its invocation counters and optional actions. */
struct test_cb {
	struct pwm_event_callback cb;
	const struct device *dev;
	atomic_t calls;
	atomic_t bad_calls;
	/* Call number on which the callback removes itself (0: never). */
	uint32_t remove_at;
	int remove_ret;
	/* Call number on which the callback sets 0% duty on channel 0 (0: never). */
	uint32_t set_at;
	int set_ret;
};

/* Callbacks used by the tests. Tests take them with tcb_init() and the before hook
 * unregisters them, so that a failed test does not leave anything registered.
 */
static struct test_cb test_cbs[CB_COUNT];

static const struct device *const pwm_dev = DEVICE_DT_GET(PWM_NODE);

/* Hardware events and callback invocations counted over some time. */
struct window {
	uint32_t periods;
	uint32_t edges;
	uint32_t calls[CB_COUNT];
};

/* Set the PWM signal using microseconds instead of nanoseconds. */
static int pwm_set_us(const struct device *dev, uint32_t channel, uint32_t period_us,
		      uint32_t pulse_us)
{
	return pwm_set(dev, channel, period_us * NSEC_PER_USEC, pulse_us * NSEC_PER_USEC,
		       PWM_POLARITY_NORMAL);
}

/* Event handler: counts calls, validates its arguments and runs the configured actions. */
static void test_cb_handler(const struct device *dev, struct pwm_event_callback *cb,
			    uint32_t channel, pwm_events_t events)
{
	struct test_cb *tcb = CONTAINER_OF(cb, struct test_cb, cb);
	uint32_t n = (uint32_t)atomic_inc(&tcb->calls) + 1U;

	if ((dev != tcb->dev) || (channel != cb->channel) ||
	    (events != PWM_EVENT_TYPE_PERIOD) || !k_is_in_isr()) {
		(void)atomic_inc(&tcb->bad_calls);
	}

	if (n == tcb->remove_at) {
		tcb->remove_ret = pwm_remove_event_callback(dev, cb);
	}
	if (n == tcb->set_at) {
		tcb->set_ret = pwm_set_us(dev, CH_LOOP, PERIOD_US, DUTY_0);
	}
}

/* Prepare the callback slot idx for the given device and channel (not registered yet).
 * The fields not reset here (bad_calls, remove_at, set_at) are cleared by the before hook.
 */
static struct test_cb *tcb_init(size_t idx, const struct device *dev, uint32_t channel)
{
	struct test_cb *tcb = &test_cbs[idx];

	tcb->dev = dev;
	atomic_clear(&tcb->calls);
	tcb->remove_ret = CB_NOT_RUN;
	tcb->set_ret = CB_NOT_RUN;
	pwm_init_event_callback(&tcb->cb, test_cb_handler, channel, PWM_EVENT_TYPE_PERIOD);

	return tcb;
}

/* Register the callback and expect success. */
static void cb_add(struct test_cb *tcb)
{
	zassert_ok(pwm_add_event_callback(tcb->dev, &tcb->cb));
}

/* Unregister the callback and expect success. */
static void cb_remove(struct test_cb *tcb)
{
	zassert_ok(pwm_remove_event_callback(tcb->dev, &tcb->cb));
}

/* The callback is not (or no longer) registered. */
static void assert_cb_unregistered(struct test_cb *tcb)
{
	zassert_equal(pwm_remove_event_callback(tcb->dev, &tcb->cb), -EINVAL,
		      "callback is registered");
}

/* Adding the callback fails with the given error and leaves it unregistered. */
static void cb_add_expect(struct test_cb *tcb, int err)
{
	zassert_equal(pwm_add_event_callback(tcb->dev, &tcb->cb), err,
		      "unexpected return value");
	assert_cb_unregistered(tcb);
}

/* Read the current value of a counter timer. */
static uint32_t counter_get(NRF_TIMER_Type *timer)
{
	nrf_timer_task_trigger(timer, NRF_TIMER_TASK_CAPTURE0);

	return nrf_timer_cc_get(timer, NRF_TIMER_CC_CHANNEL0);
}

/* Start counting the events at the given address in the timer. */
static void counter_init(NRF_TIMER_Type *timer, uint32_t eep)
{
	nrfx_gppi_handle_t handle;

	nrf_timer_task_trigger(timer, NRF_TIMER_TASK_STOP);
	nrf_timer_mode_set(timer, NRF_TIMER_MODE_COUNTER);
	nrf_timer_bit_width_set(timer, NRF_TIMER_BIT_WIDTH_32);
	nrf_timer_task_trigger(timer, NRF_TIMER_TASK_CLEAR);
	nrf_timer_task_trigger(timer, NRF_TIMER_TASK_START);

	zassert_ok(nrfx_gppi_conn_alloc(eep,
					nrf_timer_task_address_get(timer, NRF_TIMER_TASK_COUNT),
					&handle));
	nrfx_gppi_conn_enable(handle);
}

/* Atomically read all hardware counters and callback call counts. */
static void snapshot(struct window *w)
{
	unsigned int key = irq_lock();

	w->periods = counter_get(PERIOD_COUNTER);
	w->edges = counter_get(EDGE_COUNTER);
	for (size_t i = 0; i < CB_COUNT; i++) {
		w->calls[i] = (uint32_t)atomic_get(&test_cbs[i].calls);
	}

	irq_unlock(key);
}

/* Count the hardware events and callback invocations that occur in the given time. */
static void measure(uint32_t ms, struct window *w)
{
	struct window start;

	snapshot(&start);
	k_msleep(ms);
	snapshot(w);

	/* Subtract the starting values from every counter of the window. */
	w->periods -= start.periods;
	w->edges -= start.edges;
	for (size_t i = 0; i < CB_COUNT; i++) {
		w->calls[i] -= start.calls[i];
	}
}

/* The number of periods counted in a window may differ from the ideal one by 2% + 3.
 * The values are cast to signed so that the tolerance range cannot wrap around.
 */
static void assert_period_rate(uint32_t periods, uint32_t ms, uint32_t period_us)
{
	int32_t expected = (ms * USEC_PER_MSEC) / period_us;

	zassert_within((int32_t)periods, expected, (expected / 50) + 3,
		       "%u periods in %u ms, expected %d", periods, ms, expected);
}

/* A count must follow the number of periods: snapshot boundaries allow one off. */
static void assert_count_match(uint32_t count, uint32_t periods)
{
	zassert_within((int32_t)count, (int32_t)periods, 1, "%u events for %u periods", count,
		       periods);
}

/*
 * Measure for window_ms and check that the PWM runs with the given period.
 * Callbacks selected in cb_mask are invoked once per period, all the others not at all.
 * Edges on the output are expected once per period if @p edges is set, never otherwise.
 */
static void check_running_for(uint32_t window_ms, uint32_t period_us, uint32_t cb_mask,
			      bool edges)
{
	struct window w;

	measure(window_ms, &w);
	assert_period_rate(w.periods, window_ms, period_us);

	for (size_t i = 0; i < CB_COUNT; i++) {
		if ((cb_mask & CB(i)) != 0U) {
			assert_count_match(w.calls[i], w.periods);
		} else {
			zassert_equal(w.calls[i], 0U, "callback %u invoked %u times", i,
				      w.calls[i]);
		}
	}

	if (edges) {
		assert_count_match(w.edges, w.periods);
	} else {
		zassert_equal(w.edges, 0U, "%u edges, expected none", w.edges);
	}
}

/* Measure over the default window and check that the PWM runs with the given period. */
static void check_running(uint32_t period_us, uint32_t cb_mask, bool edges)
{
	check_running_for(WINDOW_MS, period_us, cb_mask, edges);
}

/* Wait for a requested stop to take effect (the PWM stops at the end of a period), then
 * check that periods are not generated. Edges on the output are checked as well, unless
 * the output is not driven by the PWM (@p check_edges is false).
 */
static void check_stopped(bool check_edges)
{
	struct window w;

	k_msleep(5);
	measure(WINDOW_MS, &w);
	zassert_equal(w.periods, 0U, "PWM generates periods (%u) while it should be stopped",
		      w.periods);
	if (check_edges) {
		zassert_equal(w.edges, 0U, "%u edges while PWM should be stopped", w.edges);
	}
}

/* Set up the hardware counters and their DPPI connections, run once for the suite. */
static void *pwm_nrfx_event_setup(void)
{
	nrfx_gpiote_t *gpiote = &GPIOTE_NRFX_INST_BY_NODE(GPIOTE_NODE);
	static const nrf_gpio_pin_pull_t pull = NRF_GPIO_PIN_NOPULL;
	uint8_t gpiote_ch;
	int ret;

	zassert_true(device_is_ready(pwm_dev));
	TC_PRINT("PWM mode: %s\n",
		 DT_PROP(PWM_NODE, center_aligned) ? "center-aligned" : "edge-aligned");

	counter_init(PERIOD_COUNTER,
		     nrf_pwm_event_address_get(PWM_REG, NRF_PWM_EVENT_PWMPERIODEND));

	/* GPIOTE is normally initialized already by the GPIO driver. */
	ret = nrfx_gpiote_init(gpiote, 0);
	zassert_true((ret == 0) || (ret == -EALREADY), "nrfx_gpiote_init: %d", ret);
	zassert_ok(nrfx_gpiote_channel_alloc(gpiote, &gpiote_ch));

	nrfx_gpiote_trigger_config_t trigger = {
		.trigger = NRFX_GPIOTE_TRIGGER_LOTOHI,
		.p_in_channel = &gpiote_ch,
	};
	nrfx_gpiote_input_pin_config_t input = {
		.p_pull_config = &pull,
		.p_trigger_config = &trigger,
	};

	zassert_ok(nrfx_gpiote_input_configure(gpiote, LOOPBACK_PIN, &input));
	nrfx_gpiote_trigger_enable(gpiote, LOOPBACK_PIN, false);

	counter_init(EDGE_COUNTER, nrfx_gpiote_in_event_address_get(gpiote, LOOPBACK_PIN));

	return NULL;
}

/* Unregister leftover callbacks and reset the PWM before each test. */
static void pwm_nrfx_event_before(void *fixture)
{
	ARG_UNUSED(fixture);

	for (size_t i = 0; i < CB_COUNT; i++) {
		if (test_cbs[i].dev != NULL) {
			(void)pwm_remove_event_callback(test_cbs[i].dev, &test_cbs[i].cb);
		}
	}

	/* This also clears bad_calls, remove_at and set_at. */
	memset(test_cbs, 0, sizeof(test_cbs));

	/* Suspend and resume to bring the driver back to its initial state. */
	int ret = pm_device_action_run(pwm_dev, PM_DEVICE_ACTION_SUSPEND);

	zassert_true((ret == 0) || (ret == -EALREADY), "suspend failed: %d", ret);
	zassert_ok(pm_device_action_run(pwm_dev, PM_DEVICE_ACTION_RESUME));
}

/* Check that no callback was invoked with unexpected arguments or context. */
static void pwm_nrfx_event_after(void *fixture)
{
	ARG_UNUSED(fixture);

	for (size_t i = 0; i < CB_COUNT; i++) {
		zassert_equal(atomic_get(&test_cbs[i].bad_calls), 0, "callback %u: bad call", i);
	}
}

/* Invalid arguments of pwm_add_event_callback() are rejected.
 *
 * The channel is set to a constant 0% duty, so the PWM is stopped. A callback that was
 * mistakenly registered would start it. For each invalid combination (channel out of range,
 * empty or unsupported event mask) check the returned error, that the callback was not
 * registered, and at the end that the PWM is still stopped.
 */
ZTEST(pwm_nrfx_event, test_add_invalid_args)
{
	static const struct {
		uint32_t channel;
		pwm_events_t mask;
		int ret;
	} cases[] = {
		{ NRF_PWM_CHANNEL_COUNT, PWM_EVENT_TYPE_PERIOD, -EINVAL },
		{ CH_LOOP, 0U, -EINVAL },
		{ CH_LOOP, PWM_EVENT_TYPE_FAULT, -ENOTSUP },
		{ CH_LOOP, PWM_EVENT_TYPE_COMPARE_CAPTURE, -ENOTSUP },
		{ CH_LOOP, PWM_EVENT_TYPE_PERIOD | PWM_EVENT_TYPE_FAULT, -ENOTSUP },
	};
	struct test_cb *tcb = tcb_init(0, pwm_dev, CH_LOOP);

	zassert_ok(pwm_set_us(pwm_dev, CH_LOOP, PERIOD_US, DUTY_0));

	for (size_t i = 0; i < ARRAY_SIZE(cases); i++) {
		pwm_init_event_callback(&tcb->cb, test_cb_handler, cases[i].channel,
					cases[i].mask);
		cb_add_expect(tcb, cases[i].ret);
	}

	check_stopped(true);
}

/* pwm_remove_event_callback() reports whether the callback was registered.
 *
 * Removing is checked on an empty list and on a list that does not contain the callback.
 * Adding the same callback twice must register it only once, so a single remove is enough to
 * unregister it. No PWM signal is involved.
 */
ZTEST(pwm_nrfx_event, test_add_remove_status)
{
	struct test_cb *a = tcb_init(0, pwm_dev, CH_LOOP);
	struct test_cb *b = tcb_init(1, pwm_dev, CH_LOOP);

	/* Empty list. */
	assert_cb_unregistered(a);

	/* Non-empty list, but the callback is not on it. */
	cb_add(a);
	assert_cb_unregistered(b);

	/* Adding a registered callback again keeps a single registration. */
	cb_add(a);
	cb_remove(a);
	assert_cb_unregistered(a);
}

/* Callbacks are invoked only for their own channel, and only once that channel is set.
 *
 * "early" is registered on channel 1, which is not set yet. Channel 0 then generates a signal
 * and nothing must be invoked. After a callback is added on channel 0 it is invoked on every
 * period. Setting channel 1 makes "early" start, and removing the callback on channel 0
 * does not stop the PWM as channel 0 still generates a signal (edges are observed).
 */
ZTEST(pwm_nrfx_event, test_add_before_and_after_set)
{
	struct test_cb *tcb = tcb_init(0, pwm_dev, CH_LOOP);
	struct test_cb *early = tcb_init(1, pwm_dev, CH_1);

	cb_add(early);
	zassert_ok(pwm_set_us(pwm_dev, CH_LOOP, PERIOD_US, DUTY_50));
	check_running(PERIOD_US, 0U, true);

	cb_add(tcb);
	check_running(PERIOD_US, CB(0), true);

	zassert_ok(pwm_set_us(pwm_dev, CH_1, PERIOD_US, DUTY_0));
	cb_remove(tcb);
	check_running(PERIOD_US, CB(1), true);
}

/* Check the state of a PWM channel at a constant level: either the PWM runs (it generates
 * periods, but no edges) or it is stopped.
 */
static void check_const_level_state(bool runs)
{
	if (runs) {
		check_running(PERIOD_US, 0U, false);
	} else {
		check_stopped(true);
	}
}

/* Check the level of the loopback pin. */
static void assert_pin_level(bool high)
{
	zassert_equal(nrf_gpio_pin_read(LOOPBACK_PIN), (uint32_t)high, "unexpected pin level");
}

/* Check how a callback affects a channel set to a constant level (0% or 100% duty).
 *
 * A constant level normally needs no PWM, so it is stopped (@p idle_runs is false), but with
 * CONFIG_PWM_NRFX_NO_GLITCH_DUTY_100 it keeps running at 100% duty. Adding a callback must make
 * the PWM run and invoke the callback every period, with no edges generated and the pin level
 * unchanged. Removing the callback must bring back the initial state.
 *
 * Without IDLEOUT support in the PWM peripheral, starting the PWM at 100% duty can produce
 * a glitch (a single edge) on the output, as the output follows the PWM just after the start.
 * The test lets the start settle in that case, so that only edges generated later are counted.
 */
static void const_level_started_by_callback(uint32_t pulse_us, bool idle_runs)
{
	struct test_cb *tcb = tcb_init(0, pwm_dev, CH_LOOP);
	bool high = (pulse_us != 0U);
	bool start_glitch = high && !DT_PROP(PWM_NODE, idleout_supported);

	zassert_ok(pwm_set_us(pwm_dev, CH_LOOP, PERIOD_US, pulse_us));
	check_const_level_state(idle_runs);
	assert_pin_level(high);

	cb_add(tcb);
	if (start_glitch) {
		k_msleep(5);
	}
	check_running(PERIOD_US, CB(0), false);
	assert_pin_level(high);

	cb_remove(tcb);
	check_const_level_state(idle_runs);
	assert_pin_level(high);
}

/* Run the constant-level check for 0% and for 100% duty. */
ZTEST(pwm_nrfx_event, test_const_level_started_by_callback)
{
	const_level_started_by_callback(DUTY_0, false);
	const_level_started_by_callback(DUTY_100, IS_ENABLED(CONFIG_PWM_NRFX_NO_GLITCH_DUTY_100));
}

/* A constant channel with a callback needs a valid period.
 *
 * Without callbacks a constant output can be set with a period of 0, but then a callback
 * cannot be added to it. With a callback already registered, setting a period of 0 is rejected
 * and has no effect (the PWM keeps running with the callback invoked every period).
 */
ZTEST(pwm_nrfx_event, test_zero_period)
{
	struct test_cb *tcb = tcb_init(0, pwm_dev, CH_LOOP);

	/* Without a callback, a period of 0 is accepted for a constant output. */
	zassert_ok(pwm_set_us(pwm_dev, CH_LOOP, 0U, 0U));
	cb_add_expect(tcb, -EINVAL);
	check_stopped(true);

	/* Now with a callback registered. */
	zassert_ok(pwm_set_us(pwm_dev, CH_LOOP, PERIOD_US, DUTY_0));
	cb_add(tcb);
	zassert_equal(pwm_set_us(pwm_dev, CH_LOOP, 0U, 0U), -EINVAL);
	check_running(PERIOD_US, CB(0), false);
}

/* A callback cannot be added on a constant channel whose period conflicts with the period
 * of another channel generating a PWM signal.
 *
 * All channels share a single period. Channel 1 generates a signal with PERIOD_ALT_US, so the
 * callback on channel 0, which would need PERIOD_US, is rejected. Channel 1 must not be
 * disturbed by the failed request.
 */
ZTEST(pwm_nrfx_event, test_period_conflict_on_add)
{
	struct test_cb *tcb = tcb_init(0, pwm_dev, CH_LOOP);

	zassert_ok(pwm_set_us(pwm_dev, CH_1, PERIOD_ALT_US, PERIOD_ALT_US / 2U));
	/* Constant output does not need the period, so the conflict is accepted here. */
	zassert_ok(pwm_set_us(pwm_dev, CH_LOOP, PERIOD_US, DUTY_0));
	cb_add_expect(tcb, -EINVAL);
	/* Channel 1 is not disturbed (it is not connected to the loopback pin). */
	check_running(PERIOD_ALT_US, 0U, false);
}

/* With a callback registered, a constant duty cycle must use the period that is in use.
 *
 * The callback is added on channel 0 before that channel is set, so initially it does not
 * lock the period and channel 1 can start the PWM with PERIOD_ALT_US. Setting channel 0 with
 * a different period is then rejected, even as a constant level, because the callback needs
 * the period event. With the matching period it is accepted and the callback is invoked. After
 * that channel 0 holds the period, so channel 1 cannot change it either.
 */
ZTEST(pwm_nrfx_event, test_period_conflict_on_set)
{
	struct test_cb *tcb = tcb_init(0, pwm_dev, CH_LOOP);

	cb_add(tcb);
	zassert_ok(pwm_set_us(pwm_dev, CH_1, PERIOD_ALT_US, PERIOD_ALT_US / 2U));

	/* Rejected, the callback is not invoked as channel 0 is still not set. */
	zassert_equal(pwm_set_us(pwm_dev, CH_LOOP, PERIOD_US, DUTY_0), -EINVAL);
	zassert_equal(pwm_set_us(pwm_dev, CH_LOOP, PERIOD_US, DUTY_50), -EINVAL);
	check_running(PERIOD_ALT_US, 0U, false);

	/* Accepted with the period in use. */
	zassert_ok(pwm_set_us(pwm_dev, CH_LOOP, PERIOD_ALT_US, DUTY_0));
	check_running(PERIOD_ALT_US, CB(0), false);

	/* Channel 0 with a callback now locks the period for the other channels. */
	zassert_equal(pwm_set_us(pwm_dev, CH_1, PERIOD_US, DUTY_50), -EINVAL);
}

/* Several callbacks, on one channel and on different channels, are all invoked.
 *
 * Two callbacks are on channel 0 (generating a signal) and one on channel 2 (constant 0%).
 * All of them must be invoked once per period. Removing one of the two callbacks on
 * channel 0 stops only that one.
 */
ZTEST(pwm_nrfx_event, test_multiple_callbacks)
{
	struct test_cb *cbs[] = {
		tcb_init(0, pwm_dev, CH_LOOP),
		tcb_init(1, pwm_dev, CH_LOOP),
		tcb_init(2, pwm_dev, CH_2),
	};

	zassert_ok(pwm_set_us(pwm_dev, CH_LOOP, PERIOD_US, DUTY_50));
	zassert_ok(pwm_set_us(pwm_dev, CH_2, PERIOD_US, DUTY_0));
	for (size_t i = 0; i < ARRAY_SIZE(cbs); i++) {
		cb_add(cbs[i]);
	}
	check_running(PERIOD_US, CB(0) | CB(1) | CB(2), true);

	cb_remove(cbs[0]);
	check_running(PERIOD_US, CB(1) | CB(2), true);
}

/* Check a callback that removes itself from within its own handler.
 *
 * Callback "a" removes itself on its CB_ACT_AT-th invocation. The check verifies that:
 *  - the removal succeeded and "a" was invoked exactly CB_ACT_AT times,
 *  - with another callback "b" on the channel (@p with_other), "b" is not affected and keeps
 *    the PWM running. @p a_first selects whether "a" was added before or after "b",
 *    so that it is removed from either the head or the tail of the list,
 *  - without "b" the PWM stops once "a" is gone if the channel is at 0% duty (nothing else
 *    needs the PWM), and keeps generating the signal otherwise,
 *  - "a" can be registered again afterwards.
 */
static void remove_in_callback(uint32_t pulse_us, bool with_other, bool a_first)
{
	struct test_cb *a = tcb_init(0, pwm_dev, CH_LOOP);
	struct test_cb *b = tcb_init(1, pwm_dev, CH_LOOP);
	bool signal = (pulse_us != 0U);

	a->remove_at = CB_ACT_AT;
	zassert_ok(pwm_set_us(pwm_dev, CH_LOOP, PERIOD_US, pulse_us));
	if (with_other && !a_first) {
		cb_add(b);
	}
	cb_add(a);
	if (with_other && a_first) {
		cb_add(b);
	}

	k_msleep(CB_ACT_WAIT_MS);
	zassert_equal(a->remove_ret, 0, "removal in callback returned %d", a->remove_ret);
	zassert_equal(atomic_get(&a->calls), CB_ACT_AT);
	assert_cb_unregistered(a);

	if (with_other) {
		check_running(PERIOD_US, CB(1), signal);
		cb_remove(b);
	}
	/* Nothing registered now: the signal keeps running, a constant 0% stops the PWM. */
	if (signal) {
		check_running(PERIOD_US, 0U, true);
	} else {
		check_stopped(true);
	}

	/* The callback can be registered again. */
	a->remove_at = 0U;
	cb_add(a);
	check_running(PERIOD_US, CB(0), signal);
	cb_remove(a);
}

/* Run the self-removal check: alone at 0% and 50% duty, and next to another callback
 * on the channel, with the removed one added first and last.
 */
ZTEST(pwm_nrfx_event, test_remove_in_callback)
{
	remove_in_callback(DUTY_0, false, false);
	remove_in_callback(DUTY_50, false, false);
	remove_in_callback(DUTY_0, true, true);
	remove_in_callback(DUTY_0, true, false);
}

/* The duty cycle can be changed from the callback.
 *
 * Channel 0 generates a signal and its callback sets the channel to 0% on the CB_ACT_AT-th
 * call. The call must succeed, and as the callback is still registered, the PWM must keep
 * running (the callback is invoked every period) but without edges on the output.
 */
ZTEST(pwm_nrfx_event, test_set_in_callback)
{
	struct test_cb *tcb = tcb_init(0, pwm_dev, CH_LOOP);

	tcb->set_at = CB_ACT_AT;

	zassert_ok(pwm_set_us(pwm_dev, CH_LOOP, PERIOD_US, DUTY_50));
	cb_add(tcb);

	k_msleep(CB_ACT_WAIT_MS);
	zassert_equal(tcb->set_ret, 0, "pwm_set in callback returned %d", tcb->set_ret);

	/* The callback still needs the period event, so the PWM runs, but the output is low. */
	check_running(PERIOD_US, CB(0), false);
}

/* Adding a callback while a stop of the PWM is still pending restarts it once it stops.
 *
 * Setting a channel from a signal to 0% duty requests a stop of the PWM, which takes effect
 * at the end of the period. The sequences below are executed with interrupts locked, so
 * that the STOPPED event is not handled in between and the stop is still pending when the
 * callback is added. The PWM must then be restarted after the stop completes, and the callback
 * invoked every period. The same is verified for removing and adding the callback back
 * during a pending stop.
 */
ZTEST(pwm_nrfx_event, test_add_while_stop_pending)
{
	struct test_cb *tcb = tcb_init(0, pwm_dev, CH_LOOP);
	int set_ret;
	int add_ret;
	int remove_ret;
	unsigned int key;

	zassert_ok(pwm_set_us(pwm_dev, CH_LOOP, PERIOD_US, DUTY_50));
	check_running(PERIOD_US, 0U, true);

	key = irq_lock();
	set_ret = pwm_set_us(pwm_dev, CH_LOOP, PERIOD_US, DUTY_0);
	add_ret = pwm_add_event_callback(pwm_dev, &tcb->cb);
	irq_unlock(key);

	zassert_ok(set_ret);
	zassert_ok(add_ret);
	k_msleep(5);
	check_running(PERIOD_US, CB(0), false);

	/* The PWM is running again. Request a stop by removing the last callback, add it back. */
	key = irq_lock();
	remove_ret = pwm_remove_event_callback(pwm_dev, &tcb->cb);
	add_ret = pwm_add_event_callback(pwm_dev, &tcb->cb);
	irq_unlock(key);

	zassert_ok(remove_ret);
	zassert_ok(add_ret);
	k_msleep(5);
	check_running(PERIOD_US, CB(0), false);
}

/* Suspend stops the PWM and invalidates the channel settings, but keeps the callbacks.
 *
 * A running channel with a callback is suspended and the PWM must stop. After resume nothing
 * is generated either, as no channel is set, although the callback is still registered. When
 * the channel is set again, the registered callback is invoked.
 */
ZTEST(pwm_nrfx_event, test_suspend_resume)
{
	struct test_cb *tcb = tcb_init(0, pwm_dev, CH_LOOP);

	zassert_ok(pwm_set_us(pwm_dev, CH_LOOP, PERIOD_US, DUTY_50));
	cb_add(tcb);
	check_running(PERIOD_US, CB(0), true);

	/* The output pin is released by the PWM in the suspended state and may float, which
	 * is why only the generated periods are checked.
	 */
	zassert_ok(pm_device_action_run(pwm_dev, PM_DEVICE_ACTION_SUSPEND));
	check_stopped(false);

	zassert_ok(pm_device_action_run(pwm_dev, PM_DEVICE_ACTION_RESUME));

	/* No channel is set after resume, so registered callbacks do not start the PWM. */
	check_stopped(true);

	zassert_ok(pwm_set_us(pwm_dev, CH_LOOP, PERIOD_US, DUTY_0));
	check_running(PERIOD_US, CB(0), false);
}

/* Check the callback rate over 1 s for a range of periods (50 us to 20 ms).
 *
 * For each period the number of periods generated by the hardware (counted independently of
 * the driver) must match the requested period, and the callback invocations and edges on the
 * output must follow the number of generated periods.
 */
ZTEST(pwm_nrfx_event, test_callback_count)
{
	static const uint32_t periods_us[] = { 50U, 100U, 1000U, 20000U };

	for (size_t i = 0; i < ARRAY_SIZE(periods_us); i++) {
		struct test_cb *tcb = tcb_init(0, pwm_dev, CH_LOOP);
		uint32_t period_us = periods_us[i];

		zassert_ok(pwm_set_us(pwm_dev, CH_LOOP, period_us, period_us / 2U));
		cb_add(tcb);
		/* Let the PWM settle: skip the period in which the callback was added. */
		k_usleep(2U * period_us);

		check_running_for(LONG_WINDOW_MS, period_us, CB(0), true);

		cb_remove(tcb);
	}
}

ZTEST_SUITE(pwm_nrfx_event, NULL, pwm_nrfx_event_setup, pwm_nrfx_event_before,
	    pwm_nrfx_event_after, NULL);
