/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @brief File containing power management definitions to control the power
 * state of the Wi-Fi subsystem.
 */

#include <zephyr/devicetree.h>
#include <zephyr/kernel.h>
#include <zephyr/devicetree.h>
#include <zephyr/devicetree/mbox.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/sys_io.h>

#include <hal/nrf_bellboard.h>
#include <hal/nrf_lrcconf.h>
#include <hal/nrf_vpr.h>
#include <nrfx.h>

#include <system/wifi_pm.h>

LOG_MODULE_REGISTER(wifi_pm, CONFIG_WIFI_NRF71_LOG_LEVEL);

/* MEMCONF_WIFI non-secure instance */
#define MEMCONF_WIFI_NS_BASE            ((NRF_MEMCONF_Type *) 0x400F0000UL)

/* WIFISYS RPUSYS instance */
#define WIFICORE_RPUSYS_BASE            0x48080000UL
#define WIFI_AUTOCG_SET_ALL             (WIFICORE_RPUSYS_BASE + 0x1B014UL)
#define WIFI_AUTOCG_CLR_ALL             (WIFICORE_RPUSYS_BASE + 0x1B018UL)
#define WIFI_RF_CLOCK_CTRL_SET          (WIFICORE_RPUSYS_BASE + 0x1B024UL)
#define WIFI_RF_CLOCK_CTRL_CLR          (WIFICORE_RPUSYS_BASE + 0x1B028UL)
#define WIFI_UPSCALE_REQ                (WIFICORE_RPUSYS_BASE + 0x1B038UL)
#define WIFI_RAM_ENABLE_SET_ALL         (WIFICORE_RPUSYS_BASE + 0x1B044UL)
#define WIFI_RAM_ENABLE_CLR_ALL         (WIFICORE_RPUSYS_BASE + 0x1B048UL)
#define WIFI_RESET_STATUS1              (WIFICORE_RPUSYS_BASE + 0x1B1A0UL)
#define WIFI_RESET_ASSERT1              (WIFICORE_RPUSYS_BASE + 0x1B1C0UL)
#define WIFI_RESET_DEASSERT1            (WIFICORE_RPUSYS_BASE + 0x1B1E0UL)

/* Enable-all trigger and RF internal+external clock mask */
#define WIFI_ENABLE_ALL_TRIGGER         1UL
#define WIFI_RF_CLOCK_INT_EXT           0x3UL

/* System off token for Wi-Fi subsystem */
#define WIFI_SYSTEM_OFF_TOKEN           0x280002FCUL

/* OSCILLATORS PLL.DBG.REQUESTMODE, not part of the public MDK. Only the
 * non-secure alias is writable, a write to the secure one bus faults.
 */
#define WIFI_PLL_DBG_REQUESTMODE        (NRF_OSCILLATORS_NS_BASE + 0x834UL)

/* RPU reset poll timeout */
#define RPU_RESET_TIMEOUT_US            3000

/* Bellboard and channel used by the host to ring the UMAC over ipc0 */
#define WIFI_IPC_NODE                   DT_NODELABEL(ipc0)
#define WIFI_IPC_TX_BELLBOARD \
	((NRF_BELLBOARD_Type *)DT_REG_ADDR(DT_MBOX_CTLR_BY_NAME(WIFI_IPC_NODE, tx)))
#define WIFI_IPC_TX_CHANNEL             DT_MBOX_CHANNEL_BY_NAME(WIFI_IPC_NODE, tx)

/* GRTC compare channels and SYSCOUNTER indices used by the Wi-Fi cores, as
 * set by the firmware (wifi_mdk_common.h). LMAC interrupts are routed through
 * INTEN4 and UMAC ones through INTEN5.
 */
#define WIFI_GRTC_LMAC_CC               15
#define WIFI_GRTC_UMAC_CC               14
#define WIFI_GRTC_LMAC_SYSCOUNTER       4
#define WIFI_GRTC_UMAC_SYSCOUNTER       5

int nrf_wifi_power_on(void)
{
	if (nrf_vpr_cpurun_get(NRF_WIFICORE_LMAC_VPR)) {
		int ret;

		LOG_WRN("LMAC running at power-on, restarting Wi-Fi");
		ret = nrf_wifi_power_off();
		if (ret) {
			LOG_ERR("Failed to reset running Wi-Fi subsystem: %d", ret);
			return ret;
		}
	}

	LOG_DBG("Powering on Wi-Fi subsystem");

	/* Assert the LRC power-on request for the WIFICORE domain */
	nrf_lrcconf_poweron_force_set(NRF_WIFICORE_LRCCONF_LRC0,
				      NRF_LRCCONF_POWER_MAIN, true);

	/* Clear the System Off token and restore Wi-Fi RAMs and automatic clock gating */
	sys_write32(0, WIFI_SYSTEM_OFF_TOKEN);
	sys_write32(WIFI_ENABLE_ALL_TRIGGER, WIFI_AUTOCG_SET_ALL);
	sys_write32(WIFI_ENABLE_ALL_TRIGGER, WIFI_RAM_ENABLE_SET_ALL);
	sys_write32(WIFI_RF_CLOCK_INT_EXT, WIFI_RF_CLOCK_CTRL_SET);
	__DSB();

	nrf_vpr_initpc_set(NRF_WIFICORE_LMAC_VPR,
			   (uint32_t)(uintptr_t)NRF_WICR->FIRMWARE.LMACINITPC);
	nrf_vpr_cpurun_set(NRF_WIFICORE_LMAC_VPR, true);

	return 0;
}

static void vpr_reset(NRF_VPR_Type *vpr)
{
	nrf_vpr_debugif_dmcontrol_mask_set(vpr, VPR_DEBUGIF_DMCONTROL_DMACTIVE_Msk |
						  VPR_DEBUGIF_DMCONTROL_NDMRESET_Msk |
						  VPR_DEBUGIF_DMCONTROL_ACKHAVERESET_Msk);

	nrf_vpr_debugif_dmcontrol_mask_set(vpr, VPR_DEBUGIF_DMCONTROL_ResetValue);
}

/* The cores only disarm their GRTC wake-up compare on wake and drop the
 * SYSCOUNTER active request right after reading it. A halt in between leaves
 * either one behind, and a compare firing later raises an interrupt towards a
 * core that is held in reset.
 */
static void wifi_grtc_release(void)
{
	NRF_GRTC_NS->INTENCLR4 = BIT(WIFI_GRTC_LMAC_CC);
	NRF_GRTC_NS->INTENCLR5 = BIT(WIFI_GRTC_UMAC_CC);

	NRF_GRTC_NS->CC[WIFI_GRTC_LMAC_CC].CCEN = 0;
	NRF_GRTC_NS->CC[WIFI_GRTC_UMAC_CC].CCEN = 0;
	NRF_GRTC_NS->EVENTS_COMPARE[WIFI_GRTC_LMAC_CC] = 0;
	NRF_GRTC_NS->EVENTS_COMPARE[WIFI_GRTC_UMAC_CC] = 0;

	NRF_GRTC_NS->SYSCOUNTER[WIFI_GRTC_LMAC_SYSCOUNTER].ACTIVE = 0;
	NRF_GRTC_NS->SYSCOUNTER[WIFI_GRTC_UMAC_SYSCOUNTER].ACTIVE = 0;
}

int nrf_wifi_power_off(void)
{
	NRF_BELLBOARD_Type *const wifi_bellboard =
		(NRF_BELLBOARD_Type *)DT_REG_ADDR(DT_NODELABEL(wifi_bellboard));
	uint32_t timeout_us = RPU_RESET_TIMEOUT_US;
	int ret = 0;

	LOG_DBG("Powering off Wi-Fi subsystem");

	/* Clearing CPURUN only takes effect at the next core reset, and the LMAC
	 * is the one that starts the UMAC. Stop and reset the LMAC first so it
	 * cannot set the UMAC running again after we clear it.
	 */
	nrf_vpr_cpurun_set(NRF_WIFICORE_LMAC_VPR, false);
	vpr_reset(NRF_WIFICORE_LMAC_VPR);
	nrf_vpr_cpurun_set(NRF_WIFICORE_UMAC_VPR, false);
	vpr_reset(NRF_WIFICORE_UMAC_VPR);

	wifi_grtc_release();

	/* A host doorbell that the UMAC did not service before being halted stays
	 * latched, and the interrupt it raises towards the halted Wi-Fi core keeps
	 * the WIFICORE domain from collapsing. The firmware set the interrupt enable
	 * at boot and the RPU reset below does not clear it, so drop the event here.
	 */
	nrf_bellboard_event_clear(WIFI_IPC_TX_BELLBOARD,
				  nrf_bellboard_triggered_event_get(WIFI_IPC_TX_CHANNEL));

	/* Force the next LMAC start to be classified as a cold boot. The RPU ROM
	 * checks these values before entering its startup sequence.
	 */
	MEMCONF_WIFI_NS_BASE->POWER[0].RET = 0;
	MEMCONF_WIFI_NS_BASE->POWER[0].RET2 = 0;
	MEMCONF_WIFI_NS_BASE->POWER[1].RET = 0;
	MEMCONF_WIFI_NS_BASE->POWER[1].RET2 = 0;

	/* Release the RF clock and voltage-upscale requests */
	sys_write32(WIFI_RF_CLOCK_INT_EXT, WIFI_RF_CLOCK_CTRL_CLR);
	sys_write32(0, WIFI_UPSCALE_REQ);

	/* The LMAC requests PLL locked mode at boot as a Wi-Fi clock workaround
	 * and only drops it on its own sleep entry. With the cores halted the
	 * request stays on, keeping the PLL and HFXO running and the system out
	 * of ELV (~1.5 mA), so drop it here.
	 * TODO: Only needed on the first nRF7120 revision, skip it once later
	 * revisions are supported.
	 */
	sys_write32(0, WIFI_PLL_DBG_REQUESTMODE);

	/* Assert RPU reset, wait for reset status, then deassert reset */
	sys_write32(0xFFFFFFFF, WIFI_RESET_ASSERT1);
	__DSB();

	while ((sys_read32(WIFI_RESET_STATUS1) == 0) && timeout_us > 0) {
		k_busy_wait(1);
		timeout_us--;
	}

	if (timeout_us == 0) {
		LOG_WRN("Timed out waiting for Wi-Fi RESETSTATUS1");
		ret = -EIO;
	}

	sys_write32(0xFFFFFFFF, WIFI_RESET_DEASSERT1);

	for (uint8_t event_index = 0; event_index < NRF_BELLBOARD_EVENTS_TRIGGERED_COUNT;
	     event_index++) {
		nrf_bellboard_event_clear(wifi_bellboard,
					 nrf_bellboard_triggered_event_get(event_index));
	}
	__DSB();

	/* Disable automatic clock gating and RAMs */
	sys_write32(1, WIFI_AUTOCG_CLR_ALL);
	sys_write32(1, WIFI_RAM_ENABLE_CLR_ALL);

	/* Disable retention for the WIFICORE active power domain so it starts from
	 * reset on the next power-on. The main domain retention is not configurable
	 * in hardware and is left as-is.
	 */
	nrf_lrcconf_retain_set(NRF_WIFICORE_LRCCONF_LRC0,
			       NRF_LRCCONF_POWER_DOMAIN_0, false);

	/* Drop the LRC power requests */
	nrf_lrcconf_poweron_force_set(NRF_WIFICORE_LRCCONF_LRC0,
				      NRF_LRCCONF_POWER_MAIN |
				      NRF_LRCCONF_POWER_DOMAIN_0,
				      false);
	__DSB();

	/* Allow the power-off sequence to settle. The 1 ms delay is empirical.
	 * A hardware-specified minimum has not been confirmed.
	 */
	k_busy_wait(1000);

	return ret;
}

#if defined(CONFIG_NRF71_WIFI_SYSTEM_MODE) || defined(CONFIG_NRF71_WIFI_OFFLOADED_RAW_TX_MODE)
/*
 * An application core reset can leave Wi-Fi state from the previous kernel.
 * SOC_NRF71_WIFI_BOOT currently starts LMAC before this hook, so cleanup
 * normally powers Wi-Fi off before system or offloaded-raw initialization restarts it.
 * CPURUN alone does not detect every retained state if that setup is removed.
 * SoC setup runs from the Arm reset hook before the init table. EARLY priority 0
 * places cleanup after that setup and before GRTC initialization at priority 1.
 */
static int nrf_wifi_power_init(void)
{
	int ret = 0;

	if (nrf_vpr_cpurun_get(NRF_WIFICORE_LMAC_VPR)) {
		ret = nrf_wifi_power_off();
	}

	return ret;
}

SYS_INIT(nrf_wifi_power_init, EARLY, 0);
#endif
