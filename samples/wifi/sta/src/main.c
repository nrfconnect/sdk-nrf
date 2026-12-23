/*
 * Copyright (c) 2022 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/** @file
 * @brief WiFi station sample
 */

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(sta, CONFIG_LOG_DEFAULT_LEVEL);

#include <zephyr/kernel.h>
#include <stdio.h>
#include <stdlib.h>
#include <zephyr/shell/shell.h>
#include <zephyr/sys/printk.h>
#include <zephyr/init.h>

#include <zephyr/net/net_if.h>
#include <zephyr/net/wifi_mgmt.h>
#include <zephyr/net/wifi.h>
#include <zephyr/net/net_event.h>

#ifdef CONFIG_WIFI_READY_LIB
#include <net/wifi_ready.h>
#endif /* CONFIG_WIFI_READY_LIB */

#ifdef CONFIG_SAMPLE_STA_LED_SUPPORT
#include "led.h"
#endif /* CONFIG_SAMPLE_STA_LED_SUPPORT */

#if defined(CONFIG_BOARD_NRF7002DK_NRF5340_CPUAPP_NRF7001) || \
	defined(CONFIG_BOARD_NRF7002DK_NRF5340_CPUAPP)
#include <zephyr/drivers/wifi/nrf_wifi/bus/qspi_if.h>
#endif

#include "net_private.h"

#if defined(CONFIG_NRF71_IDLE_POWER)
#include <nrf71_idle_power.h>
#endif

#if defined(CONFIG_STA_SAMPLE_ULTRA_LOW_POWER)
#include <drivers/wifi/nrf71/nrf71_wifi.h>
#endif

#ifdef CONFIG_STA_SAMPLE_SYSTEM_OFF
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/hwinfo.h>
#include <zephyr/logging/log_ctrl.h>
#include <zephyr/pm/device.h>
#include <zephyr/sys/poweroff.h>
#endif /* CONFIG_STA_SAMPLE_SYSTEM_OFF */

#define WIFI_SHELL_MODULE "wifi"

#ifdef CONFIG_SAMPLE_STA_MAC_CONFIG_SUPPORT
#include <zephyr/net/ethernet_mgmt.h>
/* DTS node for the Wi-Fi interface - MAC address from local-mac-address property */
#define WIFI_NODE DT_CHOSEN(zephyr_wifi)
static const uint8_t wifi_mac_addr[6] = DT_PROP_OR(WIFI_NODE, local_mac_address, {0});
#endif /* CONFIG_SAMPLE_STA_MAC_CONFIG_SUPPORT */

#define WIFI_SHELL_MGMT_EVENTS (NET_EVENT_WIFI_CONNECT_RESULT |		\
				NET_EVENT_WIFI_DISCONNECT_RESULT)

#define MAX_SSID_LEN        32
#define STATUS_POLLING_MS   300

static struct net_mgmt_event_callback wifi_shell_mgmt_cb;
static struct net_mgmt_event_callback net_shell_mgmt_cb;

#ifdef CONFIG_WIFI_READY_LIB
#define WIFI_READY_SYNC_TIMEOUT_S 10

static K_SEM_DEFINE(wifi_ready_state_changed_sem, 0, 1);
static bool wifi_ready_status;
static bool skip_next_ready_wait;
#endif /* CONFIG_WIFI_READY_LIB */

static struct {
	const struct shell *sh;
	union {
		struct {
			uint8_t connected	: 1;
			uint8_t connect_result	: 1;
			uint8_t disconnect_requested	: 1;
			uint8_t _unused		: 5;
		};
		uint8_t all;
	};
} context;

static int cmd_wifi_status(void)
{
	struct net_if *iface = net_if_get_default();
	struct wifi_iface_status status = { 0 };

	if (net_mgmt(NET_REQUEST_WIFI_IFACE_STATUS, iface, &status,
				sizeof(struct wifi_iface_status))) {
		LOG_INF("Status request failed");

		return -ENOEXEC;
	}

	LOG_INF("==================");
	LOG_INF("State: %s", wifi_state_txt(status.state));

	if (status.state >= WIFI_STATE_ASSOCIATED) {
		uint8_t mac_string_buf[sizeof("xx:xx:xx:xx:xx:xx")];

		LOG_INF("Interface Mode: %s",
		       wifi_mode_txt(status.iface_mode));
		LOG_INF("Link Mode: %s",
		       wifi_link_mode_txt(status.link_mode));
		LOG_INF("SSID: %.32s", status.ssid);
		LOG_INF("BSSID: %s",
		       net_sprint_ll_addr_buf(
				status.bssid, WIFI_MAC_ADDR_LEN,
				mac_string_buf, sizeof(mac_string_buf)));
		LOG_INF("Band: %s", wifi_band_txt(status.band));
		LOG_INF("Channel: %d", status.channel);
		LOG_INF("Security: %s", wifi_security_txt(status.security));
		LOG_INF("MFP: %s", wifi_mfp_txt(status.mfp));
		LOG_INF("RSSI: %d", status.rssi);
	}
	return 0;
}

#if defined(CONFIG_STA_SAMPLE_ULTRA_LOW_POWER)
static void ulp_work_handler(struct k_work *work)
{
	int ret;

	ARG_UNUSED(work);

	ret = nrf71_wifi_bcast_tim_ignore(net_if_get_first_wifi(), true);
	if (ret) {
		LOG_ERR("Ultra low power: failed to ignore the broadcast TIM (%d)", ret);
		return;
	}

	LOG_INF("Ultra low power: broadcast TIM ignored");
}

static K_WORK_DELAYABLE_DEFINE(ulp_work, ulp_work_handler);
#endif /* CONFIG_STA_SAMPLE_ULTRA_LOW_POWER */

static void handle_wifi_connect_result(struct net_mgmt_event_callback *cb)
{
	const struct wifi_status *status =
		(const struct wifi_status *) cb->info;

	if (context.connected) {
		return;
	}

	if (status->status) {
		if (status->status < WIFI_STATUS_CONN_LAST_STATUS) {
			LOG_ERR("Connection failed (%s)",
				wifi_conn_status_txt(status->status));
		} else {
			LOG_ERR("Connection failed (%d)", status->status);
		}
	} else {
		LOG_INF("Connected");
		context.connected = true;
#ifdef CONFIG_SAMPLE_STA_LED_SUPPORT
		led_set_connected(true);
#endif /* CONFIG_SAMPLE_STA_LED_SUPPORT */

	}

	context.connect_result = true;
}

static void handle_wifi_disconnect_result(struct net_mgmt_event_callback *cb)
{
	const struct wifi_status *status =
		(const struct wifi_status *) cb->info;

#if defined(CONFIG_STA_SAMPLE_ULTRA_LOW_POWER)
	k_work_cancel_delayable(&ulp_work);
#endif /* CONFIG_STA_SAMPLE_ULTRA_LOW_POWER */

	if (!context.connected) {
		return;
	}

	if (context.disconnect_requested) {
		LOG_INF("Disconnection request %s (%d)",
			 status->status ? "failed" : "done",
					status->status);
		context.disconnect_requested = false;
	} else {
		LOG_INF("Received Disconnected");
		context.connected = false;
#ifdef CONFIG_SAMPLE_STA_LED_SUPPORT
		led_set_connected(false);
#endif /* CONFIG_SAMPLE_STA_LED_SUPPORT */
	}

	cmd_wifi_status();
}

static void wifi_mgmt_event_handler(struct net_mgmt_event_callback *cb,
				     uint64_t mgmt_event, struct net_if *iface)
{
	switch (mgmt_event) {
	case NET_EVENT_WIFI_CONNECT_RESULT:
		handle_wifi_connect_result(cb);
		break;
	case NET_EVENT_WIFI_DISCONNECT_RESULT:
		handle_wifi_disconnect_result(cb);
		break;
	default:
		break;
	}
}

static void print_dhcp_ip(struct net_mgmt_event_callback *cb)
{
	/* Get DHCP info from struct net_if_dhcpv4 and print */
	const struct net_if_dhcpv4 *dhcpv4 = cb->info;
	const struct in_addr *addr = &dhcpv4->requested_ip;
	char dhcp_info[128];

	net_addr_ntop(AF_INET, addr, dhcp_info, sizeof(dhcp_info));

	LOG_INF("DHCP IP address: %s", dhcp_info);
}
static void net_mgmt_event_handler(struct net_mgmt_event_callback *cb,
				    uint64_t mgmt_event, struct net_if *iface)
{
	switch (mgmt_event) {
	case NET_EVENT_IPV4_DHCP_BOUND:
		print_dhcp_ip(cb);
#if defined(CONFIG_STA_SAMPLE_ULTRA_LOW_POWER)
		/* The firmware resets the setting on every connection */
		k_work_reschedule(&ulp_work,
				  K_SECONDS(CONFIG_STA_SAMPLE_ULTRA_LOW_POWER_DELAY_SEC));
#endif /* CONFIG_STA_SAMPLE_ULTRA_LOW_POWER */
		break;
	default:
		break;
	}
}

static int wifi_connect(void)
{
	struct net_if *iface = net_if_get_first_wifi();

	context.connected = false;
	context.connect_result = false;

	if (net_mgmt(NET_REQUEST_WIFI_CONNECT_STORED, iface, NULL, 0)) {
		LOG_ERR("Connection request failed");

		return -ENOEXEC;
	}

	LOG_INF("Connection requested");

	return 0;
}

int bytes_from_str(const char *str, uint8_t *bytes, size_t bytes_len)
{
	size_t i;
	char byte_str[3];

	if (strlen(str) != bytes_len * 2) {
		LOG_ERR("Invalid string length: %zu (expected: %d)\n",
			strlen(str), bytes_len * 2);
		return -EINVAL;
	}

	for (i = 0; i < bytes_len; i++) {
		memcpy(byte_str, str + i * 2, 2);
		byte_str[2] = '\0';
		bytes[i] = strtol(byte_str, NULL, 16);
	}

	return 0;
}

#ifdef CONFIG_SAMPLE_STA_MAC_CONFIG_SUPPORT
static bool is_mac_addr_set(struct net_if *iface)
{
	struct net_linkaddr *linkaddr = net_if_get_link_addr(iface);
	struct net_eth_addr wifi_addr;

	if (!linkaddr || linkaddr->len != WIFI_MAC_ADDR_LEN) {
		return false;
	}

	memcpy(wifi_addr.addr, linkaddr->addr, WIFI_MAC_ADDR_LEN);

	return net_eth_is_addr_valid(&wifi_addr);
}
#endif /* CONFIG_SAMPLE_STA_MAC_CONFIG_SUPPORT */

#ifdef CONFIG_WIFI_READY_LIB
static int sta_wifi_wait_ready_event(k_timeout_t timeout)
{
	int ret;

	ret = k_sem_take(&wifi_ready_state_changed_sem, timeout);
	if (ret) {
		LOG_ERR("Failed to take Wi-Fi ready semaphore: %d", ret);
		return ret;
	}

	return 0;
}

#endif /* CONFIG_WIFI_READY_LIB */

int start_app(void)
{
#if defined(CONFIG_BOARD_NRF7002DK_NRF5340_CPUAPP_NRF7001) || \
	defined(CONFIG_BOARD_NRF7002DK_NRF5340_CPUAPP)
	if (strlen(CONFIG_NRF70_QSPI_ENCRYPTION_KEY)) {
		int ret;
		char key[QSPI_KEY_LEN_BYTES];

		ret = bytes_from_str(CONFIG_NRF70_QSPI_ENCRYPTION_KEY, key, sizeof(key));
		if (ret) {
			LOG_ERR("Failed to parse encryption key: %d\n", ret);
			return 0;
		}

		LOG_DBG("QSPI Encryption key: ");
		for (int i = 0; i < QSPI_KEY_LEN_BYTES; i++) {
			LOG_DBG("%02x", key[i]);
		}
		LOG_DBG("\n");

		ret = qspi_enable_encryption(key);
		if (ret) {
			LOG_ERR("Failed to enable encryption: %d\n", ret);
			return 0;
		}
		LOG_INF("QSPI Encryption enabled");
	} else {
		LOG_INF("QSPI Encryption disabled");
	}
#endif /* CONFIG_BOARD_NRF7002DK_NRF5340_CPUAPP_NRF7001 || CONFIG_BOARD_NRF7002DK_NRF5340_CPUAPP */

	LOG_INF("Static IP address (overridable): %s/%s -> %s",
		CONFIG_NET_CONFIG_MY_IPV4_ADDR,
		CONFIG_NET_CONFIG_MY_IPV4_NETMASK,
		CONFIG_NET_CONFIG_MY_IPV4_GW);

#ifdef CONFIG_SAMPLE_STA_MAC_CONFIG_SUPPORT
	/* Set MAC from DTS if interface has no valid MAC and DTS provides one */
	if (!is_mac_addr_set(net_if_get_default())) {
		if (!net_eth_is_addr_valid((struct net_eth_addr *)wifi_mac_addr)) {
			LOG_ERR("No valid MAC address: OTP not programmed and no valid "
				"local-mac-address in DTS");
			return -EINVAL;
		}

		struct net_if *iface = net_if_get_default();
		int ret;
		struct ethernet_req_params params;

		/* Set a local MAC address from DTS overlay */
		if (net_if_is_admin_up(iface)) {
#ifdef CONFIG_WIFI_READY_LIB
			/* Reset semaphore to discard any stale events before bringing down */
			k_sem_reset(&wifi_ready_state_changed_sem);
#endif /* CONFIG_WIFI_READY_LIB */
			ret = net_if_down(iface);
			if (ret < 0 && ret != -EALREADY) {
				LOG_ERR("Cannot bring down iface (%d)", ret);
				return ret;
			}
#ifdef CONFIG_WIFI_READY_LIB
			/* Wait for Wi-Fi to be not ready (supplicant processed down event) */
			LOG_INF("Waiting for Wi-Fi to be not ready");
			ret = sta_wifi_wait_ready_event(K_SECONDS(WIFI_READY_SYNC_TIMEOUT_S));
			if (ret) {
				return ret;
			}
			if (wifi_ready_status) {
				LOG_WRN("Wi-Fi still ready after interface down");
			}
#endif /* CONFIG_WIFI_READY_LIB */
		}

		memcpy(params.mac_address.addr, wifi_mac_addr, sizeof(wifi_mac_addr));

		net_mgmt(NET_REQUEST_ETHERNET_SET_MAC_ADDRESS, iface,
				&params, sizeof(params));

#ifdef CONFIG_WIFI_READY_LIB
		/* Reset semaphore to discard any stale events before bringing up */
		k_sem_reset(&wifi_ready_state_changed_sem);
#endif /* CONFIG_WIFI_READY_LIB */
		ret = net_if_up(iface);
		if (ret < 0 && ret != -EALREADY) {
			LOG_ERR("Cannot bring up iface (%d)", ret);
			return ret;
		}
#ifdef CONFIG_WIFI_READY_LIB
		LOG_INF("Waiting for Wi-Fi to be ready after interface up");
		ret = sta_wifi_wait_ready_event(K_SECONDS(WIFI_READY_SYNC_TIMEOUT_S));
		if (ret) {
			return ret;
		}
		if (!wifi_ready_status) {
			LOG_ERR("Wi-Fi not ready after interface up");
			return -EIO;
		}
#endif /* CONFIG_WIFI_READY_LIB */

		LOG_INF("OTP not programmed, using MAC from DTS: %s", net_sprint_ll_addr(
							net_if_get_link_addr(iface)->addr,
							net_if_get_link_addr(iface)->len));
	}
#endif /* CONFIG_SAMPLE_STA_MAC_CONFIG_SUPPORT */

	while (1) {
#ifdef CONFIG_WIFI_READY_LIB
		int ret;

		if (!skip_next_ready_wait) {
			LOG_INF("Waiting for Wi-Fi to be ready");
#if defined(CONFIG_NRF71_IDLE_POWER)
			nrf71_idle_power_suspend_console();
#endif
			ret = sta_wifi_wait_ready_event(K_FOREVER);
#if defined(CONFIG_NRF71_IDLE_POWER)
			nrf71_idle_power_resume_console();
#endif
			if (ret) {
				return ret;
			}

			if (!wifi_ready_status) {
				continue;
			}
		}

		skip_next_ready_wait = false;
#endif /* CONFIG_WIFI_READY_LIB */
		wifi_connect();

		while (!context.connect_result) {
			cmd_wifi_status();
			k_sleep(K_MSEC(STATUS_POLLING_MS));
		}

		if (context.connected) {
			cmd_wifi_status();
#ifdef CONFIG_WIFI_READY_LIB
#if defined(CONFIG_NRF71_IDLE_POWER)
			nrf71_idle_power_suspend_console();
#endif
			ret = sta_wifi_wait_ready_event(K_FOREVER);
#if defined(CONFIG_NRF71_IDLE_POWER)
			nrf71_idle_power_resume_console();
#endif
			if (ret) {
				return ret;
			}
			/* Supplicant not-ready/ready (e.g. RPU recovery): reconnect. */
			continue;
#else
#if defined(CONFIG_NRF71_IDLE_POWER)
			nrf71_idle_power_suspend_console();
#endif
			k_sleep(K_FOREVER);
#endif /* CONFIG_WIFI_READY_LIB */
		}

		LOG_WRN("Connection failed, retrying in %d s",
			CONFIG_STA_SAMPLE_CONNECT_RETRY_DELAY_SEC);
#ifdef CONFIG_WIFI_READY_LIB
		skip_next_ready_wait = wifi_ready_status;
#endif /* CONFIG_WIFI_READY_LIB */
		k_sleep(K_SECONDS(CONFIG_STA_SAMPLE_CONNECT_RETRY_DELAY_SEC));
	}

	return 0;
}

#ifdef CONFIG_WIFI_READY_LIB
void start_wifi_thread(void);
#define THREAD_PRIORITY K_PRIO_COOP(CONFIG_NUM_COOP_PRIORITIES - 1)
K_THREAD_DEFINE(start_wifi_thread_id, CONFIG_STA_SAMPLE_START_WIFI_THREAD_STACK_SIZE,
		start_wifi_thread, NULL, NULL, NULL,
		THREAD_PRIORITY, 0, -1);

void start_wifi_thread(void)
{
	start_app();
}

void wifi_ready_cb(bool wifi_ready)
{
	if (wifi_ready_status != wifi_ready) {
		LOG_INF("Wi-Fi is %sready", wifi_ready ? "" : "not ");
	}

	wifi_ready_status = wifi_ready;
	k_sem_give(&wifi_ready_state_changed_sem);
}
#endif /* CONFIG_WIFI_READY_LIB */

void net_mgmt_callback_init(void)
{
	memset(&context, 0, sizeof(context));

	net_mgmt_init_event_callback(&wifi_shell_mgmt_cb,
				     wifi_mgmt_event_handler,
				     WIFI_SHELL_MGMT_EVENTS);

	net_mgmt_add_event_callback(&wifi_shell_mgmt_cb);

	net_mgmt_init_event_callback(&net_shell_mgmt_cb,
				     net_mgmt_event_handler,
				     NET_EVENT_IPV4_DHCP_BOUND);

	net_mgmt_add_event_callback(&net_shell_mgmt_cb);

	LOG_INF("Starting %s with CPU frequency: %d MHz", CONFIG_BOARD, SystemCoreClock/MHZ(1));
	k_sleep(K_SECONDS(1));
}

#ifdef CONFIG_WIFI_READY_LIB
static int register_wifi_ready(void)
{
	int ret = 0;
	wifi_ready_callback_t cb;
	struct net_if *iface = net_if_get_first_wifi();

	if (!iface) {
		LOG_ERR("Failed to get Wi-Fi interface");
		return -1;
	}

	cb.wifi_ready_cb = wifi_ready_cb;

	LOG_DBG("Registering Wi-Fi ready callbacks");
	ret = register_wifi_ready_callback(cb, iface);
	if (ret) {
		LOG_ERR("Failed to register Wi-Fi ready callbacks %s", strerror(ret));
		return ret;
	}

	return ret;
}

static int sta_sample_register_wifi_ready(void)
{
	int ret = register_wifi_ready();

	if (ret == -EALREADY) {
		return 0;
	}

	return ret;
}

SYS_INIT(sta_sample_register_wifi_ready, APPLICATION, 94);
#endif /* CONFIG_WIFI_READY_LIB */

#ifdef CONFIG_STA_SAMPLE_SYSTEM_OFF
#if DT_NODE_EXISTS(DT_ALIAS(sysoff_btn))
#define SYS_OFF_BTN_NODE DT_ALIAS(sysoff_btn)
#else
#define SYS_OFF_BTN_NODE DT_ALIAS(sw1)
#endif

static const struct gpio_dt_spec sys_off_btn = GPIO_DT_SPEC_GET(SYS_OFF_BTN_NODE, gpios);
static const struct gpio_dt_spec wake_btn = GPIO_DT_SPEC_GET(DT_ALIAS(sw0), gpios);
static struct gpio_callback sys_off_btn_cb;
static K_SEM_DEFINE(sys_off_sem, 0, 1);

static void sys_off_btn_handler(const struct device *dev, struct gpio_callback *cb,
				uint32_t pins)
{
	ARG_UNUSED(dev);
	ARG_UNUSED(cb);
	ARG_UNUSED(pins);

	/* Level interrupt: keeps firing while the button is held */
	gpio_pin_interrupt_configure_dt(&sys_off_btn, GPIO_INT_DISABLE);
	k_sem_give(&sys_off_sem);
}

static int sys_off_init(void)
{
	int ret;

#ifdef CONFIG_HWINFO
	uint32_t cause = 0;

	if (hwinfo_get_reset_cause(&cause) == 0 && (cause & RESET_LOW_POWER_WAKE)) {
		LOG_INF("Woke up from System OFF");
	}
	hwinfo_clear_reset_cause();
#endif /* CONFIG_HWINFO */

	if (!gpio_is_ready_dt(&sys_off_btn) || !gpio_is_ready_dt(&wake_btn)) {
		LOG_ERR("System OFF buttons not ready");
		return -ENODEV;
	}

	ret = gpio_pin_configure_dt(&sys_off_btn, GPIO_INPUT);
	if (ret) {
		LOG_ERR("Failed to configure System OFF button: %d", ret);
		return ret;
	}

	gpio_init_callback(&sys_off_btn_cb, sys_off_btn_handler, BIT(sys_off_btn.pin));

	ret = gpio_add_callback_dt(&sys_off_btn, &sys_off_btn_cb);
	if (ret) {
		LOG_ERR("Failed to add System OFF button callback: %d", ret);
		return ret;
	}

	/* Level (SENSE) rather than edge: an edge interrupt holds a GPIOTE
	 * channel and adds to the System ON idle current.
	 */
	ret = gpio_pin_interrupt_configure_dt(&sys_off_btn, GPIO_INT_LEVEL_ACTIVE);
	if (ret) {
		LOG_ERR("Failed to configure System OFF button interrupt: %d", ret);
		return ret;
	}

	LOG_INF("Press %s P%d.%02d to enter System OFF",
		DT_PROP_OR(SYS_OFF_BTN_NODE, label, "button"),
		DT_PROP(DT_GPIO_CTLR(SYS_OFF_BTN_NODE, gpios), port), sys_off_btn.pin);

	return 0;
}

static void sys_off_suspend_console(void)
{
#if defined(CONFIG_PM_DEVICE) && DT_HAS_CHOSEN(zephyr_console)
	const struct device *const cons = DEVICE_DT_GET(DT_CHOSEN(zephyr_console));

	if (device_is_ready(cons)) {
		(void)pm_device_action_run(cons, PM_DEVICE_ACTION_SUSPEND);
	}
#endif
}

static void sys_off_thread(void)
{
	struct net_if *iface = net_if_get_first_wifi();
	int ret;

	if (sys_off_init()) {
		return;
	}

	k_sem_take(&sys_off_sem, K_FOREVER);

	LOG_INF("Entering System OFF, press %s to wake up",
		DT_PROP_OR(DT_ALIAS(sw0), label, "sw0"));

	if (iface && net_if_is_admin_up(iface)) {
		ret = net_if_down(iface);
		if (ret && ret != -EALREADY) {
			LOG_WRN("Cannot bring down Wi-Fi interface: %d", ret);
		}
	}

	ret = gpio_pin_configure_dt(&wake_btn, GPIO_INPUT);
	if (ret == 0) {
		ret = gpio_pin_interrupt_configure_dt(&wake_btn, GPIO_INT_LEVEL_ACTIVE);
	}

	if (ret) {
		LOG_ERR("Failed to configure wake-up button: %d, staying on", ret);
		return;
	}

	log_panic();
	sys_off_suspend_console();
	sys_poweroff();
}

K_THREAD_DEFINE(sys_off_thread_id, CONFIG_STA_SAMPLE_SYSTEM_OFF_THREAD_STACK_SIZE,
		sys_off_thread, NULL, NULL, NULL,
		K_PRIO_COOP(CONFIG_NUM_COOP_PRIORITIES - 1), 0, 0);
#endif /* CONFIG_STA_SAMPLE_SYSTEM_OFF */

int main(void)
{
	net_mgmt_callback_init();

#ifdef CONFIG_WIFI_READY_LIB
	k_thread_start(start_wifi_thread_id);
#else
	start_app();
#endif /* CONFIG_WIFI_READY_LIB */
	return 0;
}
