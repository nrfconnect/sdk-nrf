/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <zephyr/kernel.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/reboot.h>

#include <bootutil/boot_request.h>

LOG_MODULE_REGISTER(bc_serial_request, LOG_LEVEL_INF);

#define BUTTON_NODE    DT_ALIAS(sw0)
#define REQUEST_REGION DT_GPARENT(DT_CHOSEN(nrf_bootloader_request))

BUILD_ASSERT(DT_NODE_HAS_STATUS_OKAY(BUTTON_NODE), "The sw0 alias is required");
BUILD_ASSERT(DT_PROP(DT_GPIO_CTLR(BUTTON_NODE, gpios), port) == 1 &&
		     DT_GPIO_PIN(BUTTON_NODE, gpios) == 13,
	     "The L15 IO fixture BUTTON_1 must drive sw0 on P1.13");
BUILD_ASSERT(DT_GPIO_FLAGS(BUTTON_NODE, gpios) & GPIO_ACTIVE_LOW,
	     "The L15 IO fixture BUTTON_1 requires an active-low button");
/* The application must not be linked over the retained bootloader request. */
BUILD_ASSERT(CONFIG_SRAM_BASE_ADDRESS + KB(CONFIG_SRAM_SIZE) <= DT_REG_ADDR(REQUEST_REGION),
	     "The application RAM overlaps the bootloader request area");

static const struct gpio_dt_spec button = GPIO_DT_SPEC_GET(BUTTON_NODE, gpios);

static void request_recovery(void)
{
	int err;

	err = boot_request_enter_recovery();
	if (err != 0) {
		LOG_ERR("BC_SERIAL_REQUEST: boot request failed: %d", err);
		return;
	}

	LOG_INF("BC_SERIAL_REQUEST: serial recovery requested, rebooting");
	/* Let the deferred log reach the UART before the reset. */
	k_msleep(200);
	sys_reboot(SYS_REBOOT_COLD);
}

int main(void)
{
	int err;
	int button_state;

	if (!gpio_is_ready_dt(&button)) {
		LOG_ERR("BC_SERIAL_REQUEST: button is not ready");
		return -ENODEV;
	}

	err = gpio_pin_configure_dt(&button, GPIO_INPUT);
	if (err != 0) {
		LOG_ERR("BC_SERIAL_REQUEST: button configuration failed: %d", err);
		return err;
	}

	LOG_INF("BC_SERIAL_REQUEST: started");

	button_state = gpio_pin_get_dt(&button);
	if (button_state < 0) {
		LOG_ERR("BC_SERIAL_REQUEST: button read failed: %d", button_state);
		return button_state;
	}
	LOG_INF("BC_SERIAL_REQUEST: BUTTON_1 sw0 P1.13 active-low, pressed=%d", button_state);

	if (button_state != 0) {
		request_recovery();
	}

	return 0;
}
