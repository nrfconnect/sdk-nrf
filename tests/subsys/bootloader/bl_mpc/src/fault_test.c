/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <stdint.h>

#include <zephyr/ztest.h>
#include <zephyr/ztest_error_hook.h>

#include <bootloader/bl_mpc.h>
#include <hal/nrf_mpc.h>

#define FAULT_THREAD_STACK_SIZE 1024

static uint8_t protected_page[BL_MPC_REGION_GRANULARITY] __aligned(BL_MPC_REGION_GRANULARITY);
static K_THREAD_STACK_DEFINE(fault_thread_stack, FAULT_THREAD_STACK_SIZE);
static struct k_thread fault_thread;

static volatile uint32_t fault_count;
static volatile unsigned int fault_reason;
static volatile bool fault_memaccerr;
static volatile uint32_t fault_address;

void ztest_post_fatal_error_hook(unsigned int reason, const struct arch_esf *esf)
{
	ARG_UNUSED(esf);

	fault_count++;
	fault_reason = reason;
	fault_memaccerr = nrf_mpc_event_check(NRF_MPC00, NRF_MPC_EVENT_MEMACCERR);
	fault_address = nrf_mpc_memaccerr_address_get(NRF_MPC00);
}

static void write_protected_page(void *p1, void *p2, void *p3)
{
	ARG_UNUSED(p1);
	ARG_UNUSED(p2);
	ARG_UNUSED(p3);

	volatile uint8_t *protected_byte = protected_page;

	ztest_set_fault_valid(true);
	*protected_byte = 1U;
	/* A buffered write faults imprecisely and must be taken while the fault is still valid. */
	__DSB();
	ztest_set_fault_valid(false);
}

ZTEST(bl_mpc, test_protect_verify_and_fault)
{
	const struct bl_mpc_region region = {
		.start = (uint32_t)(uintptr_t)protected_page,
		.end = (uint32_t)(uintptr_t)(protected_page + sizeof(protected_page)),
		.permissions = BL_MPC_PERM_R,
	};

	zassert_ok(bl_mpc_protect_and_lock(&region, 1U));
	nrf_mpc_event_clear(NRF_MPC00, NRF_MPC_EVENT_MEMACCERR);

	/* The kernel aborts the faulting thread, so the write runs outside the test thread. */
	k_thread_create(&fault_thread, fault_thread_stack,
			K_THREAD_STACK_SIZEOF(fault_thread_stack), write_protected_page, NULL, NULL,
			NULL, k_thread_priority_get(k_current_get()), 0, K_NO_WAIT);
	zassert_ok(k_thread_join(&fault_thread, K_FOREVER));

	zassert_equal(fault_count, 1U, "write to a read-only region did not fault");
	zassert_equal(fault_reason, K_ERR_CPU_EXCEPTION);
	zassert_true(fault_memaccerr, "MPC did not report the access error");
	zassert_between_inclusive(fault_address, region.start, region.end - 1U);
	zassert_equal(protected_page[0], 0U, "write reached the read-only region");
}

ZTEST_SUITE(bl_mpc, NULL, NULL, NULL, NULL, NULL);
