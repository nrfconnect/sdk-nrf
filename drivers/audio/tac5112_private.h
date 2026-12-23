/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/** @file
 * @brief Private register map and driver-internal API for the Texas Instruments
 * TAC5112 low-power audio codec.
 * @{
 */

#ifndef DRIVERS_AUDIO_TAC5112_PRIVATE_H_
#define DRIVERS_AUDIO_TAC5112_PRIVATE_H_

#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>
#include <zephyr/audio/codec.h>
#include <drivers/tac5112.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Paged register address.
 */
struct tac5112_reg {
	/** Register page selected through PAGE_CFG. */
	uint8_t page;
	/** Register address within the page. */
	uint8_t addr;
};

/** @brief Build a @ref tac5112_reg from a page number and address. */
#define TAC5112_REG(_page, _addr)                                                                  \
	((struct tac5112_reg){.page = (uint8_t)(_page), .addr = (uint8_t)(_addr)})

/* ---- Page 0: device, ASI, clock, ADC, DAC, and status registers ---- */
#define TAC5112_REG_PAGE_CFG	   TAC5112_REG(0, 0x00)
#define TAC5112_REG_SW_RESET	   TAC5112_REG(0, 0x01)
#define TAC5112_REG_DEV_MISC_CFG   TAC5112_REG(0, 0x02)
#define TAC5112_REG_AVDD_IOVDD_STS TAC5112_REG(0, 0x03)

#define TAC5112_REG_MISC_CFG	     TAC5112_REG(0, 0x04)
#define TAC5112_REG_MISC_CFG1	     TAC5112_REG(0, 0x05)
#define TAC5112_REG_DAC_CFG_A0	     TAC5112_REG(0, 0x06)
#define TAC5112_REG_MISC_CFG0	     TAC5112_REG(0, 0x0A)
#define TAC5112_REG_GPIO2_CFG0	     TAC5112_REG(0, 0x0B)
#define TAC5112_REG_GPO1_CFG0	     TAC5112_REG(0, 0x0C)
#define TAC5112_REG_GPI_CFG	     TAC5112_REG(0, 0x0D)
#define TAC5112_REG_GPO_GPI_VAL	     TAC5112_REG(0, 0x0E)
#define TAC5112_REG_INTF_CFG0	     TAC5112_REG(0, 0x0F)
#define TAC5112_REG_INTF_CFG1	     TAC5112_REG(0, 0x10)
#define TAC5112_REG_INTF_CFG2	     TAC5112_REG(0, 0x11)
#define TAC5112_REG_INTF_CFG3	     TAC5112_REG(0, 0x12)
#define TAC5112_REG_INTF_CFG4	     TAC5112_REG(0, 0x13)
#define TAC5112_REG_INTF_CFG5	     TAC5112_REG(0, 0x14)
#define TAC5112_REG_INTF_CFG6	     TAC5112_REG(0, 0x15)
#define TAC5112_REG_ASI_CFG0	     TAC5112_REG(0, 0x18)
#define TAC5112_REG_ASI_CFG1	     TAC5112_REG(0, 0x19)
#define TAC5112_REG_PASI_CFG0	     TAC5112_REG(0, 0x1A)
#define TAC5112_REG_PASI_TX_CFG0     TAC5112_REG(0, 0x1B)
#define TAC5112_REG_PASI_TX_CFG1     TAC5112_REG(0, 0x1C)
#define TAC5112_REG_PASI_TX_CFG2     TAC5112_REG(0, 0x1D)
#define TAC5112_REG_PASI_TX_CH1_CFG  TAC5112_REG(0, 0x1E)
#define TAC5112_REG_PASI_TX_CH2_CFG  TAC5112_REG(0, 0x1F)
#define TAC5112_REG_PASI_TX_CH3_CFG  TAC5112_REG(0, 0x20)
#define TAC5112_REG_PASI_TX_CH4_CFG  TAC5112_REG(0, 0x21)
#define TAC5112_REG_PASI_TX_CH5_CFG  TAC5112_REG(0, 0x22)
#define TAC5112_REG_PASI_TX_CH6_CFG  TAC5112_REG(0, 0x23)
#define TAC5112_REG_PASI_TX_CH7_CFG  TAC5112_REG(0, 0x24)
#define TAC5112_REG_PASI_TX_CH8_CFG  TAC5112_REG(0, 0x25)
#define TAC5112_REG_PASI_RX_CFG0     TAC5112_REG(0, 0x26)
#define TAC5112_REG_PASI_RX_CFG1     TAC5112_REG(0, 0x27)
#define TAC5112_REG_PASI_RX_CH1_CFG  TAC5112_REG(0, 0x28)
#define TAC5112_REG_PASI_RX_CH2_CFG  TAC5112_REG(0, 0x29)
#define TAC5112_REG_PASI_RX_CH3_CFG  TAC5112_REG(0, 0x2A)
#define TAC5112_REG_PASI_RX_CH4_CFG  TAC5112_REG(0, 0x2B)
#define TAC5112_REG_PASI_RX_CH5_CFG  TAC5112_REG(0, 0x2C)
#define TAC5112_REG_PASI_RX_CH6_CFG  TAC5112_REG(0, 0x2D)
#define TAC5112_REG_PASI_RX_CH7_CFG  TAC5112_REG(0, 0x2E)
#define TAC5112_REG_PASI_RX_CH8_CFG  TAC5112_REG(0, 0x2F)
#define TAC5112_REG_CLK_CFG0	     TAC5112_REG(0, 0x32)
#define TAC5112_REG_CLK_CFG1	     TAC5112_REG(0, 0x33)
#define TAC5112_REG_CLK_CFG2	     TAC5112_REG(0, 0x34)
#define TAC5112_REG_CNT_CLK_CFG0     TAC5112_REG(0, 0x35)
#define TAC5112_REG_CNT_CLK_CFG1     TAC5112_REG(0, 0x36)
#define TAC5112_REG_CNT_CLK_CFG2     TAC5112_REG(0, 0x37)
#define TAC5112_REG_CNT_CLK_CFG3     TAC5112_REG(0, 0x38)
#define TAC5112_REG_CNT_CLK_CFG4     TAC5112_REG(0, 0x39)
#define TAC5112_REG_CNT_CLK_CFG5     TAC5112_REG(0, 0x3A)
#define TAC5112_REG_CNT_CLK_CFG6     TAC5112_REG(0, 0x3B)
#define TAC5112_REG_CLK_ERR_STS0     TAC5112_REG(0, 0x3C)
#define TAC5112_REG_CLK_ERR_STS1     TAC5112_REG(0, 0x3D)
#define TAC5112_REG_CLK_DET_STS0     TAC5112_REG(0, 0x3E)
#define TAC5112_REG_CLK_DET_STS1     TAC5112_REG(0, 0x3F)
#define TAC5112_REG_CLK_DET_STS2     TAC5112_REG(0, 0x40)
#define TAC5112_REG_CLK_DET_STS3     TAC5112_REG(0, 0x41)
#define TAC5112_REG_INT_CFG	     TAC5112_REG(0, 0x42)
#define TAC5112_REG_DAC_FLT_CFG	     TAC5112_REG(0, 0x43)
#define TAC5112_REG_ADC_DAC_MISC_CFG TAC5112_REG(0, 0x4B)
#define TAC5112_REG_IADC_CFG	     TAC5112_REG(0, 0x4C)
#define TAC5112_REG_VREF_MICBIAS_CFG TAC5112_REG(0, 0x4D)
#define TAC5112_REG_PWR_TUNE_CFG0    TAC5112_REG(0, 0x4E)
#define TAC5112_REG_PWR_TUNE_CFG1    TAC5112_REG(0, 0x4F)
#define TAC5112_REG_ADC_CH1_CFG0     TAC5112_REG(0, 0x50)
#define TAC5112_REG_IADC_CH_CFG	     TAC5112_REG(0, 0x51)
#define TAC5112_REG_ADC_CH1_CFG2     TAC5112_REG(0, 0x52)
#define TAC5112_REG_ADC_CH1_CFG3     TAC5112_REG(0, 0x53)
#define TAC5112_REG_ADC_CH1_CFG4     TAC5112_REG(0, 0x54)
#define TAC5112_REG_ADC_CH2_CFG0     TAC5112_REG(0, 0x55)
#define TAC5112_REG_ADC_CH2_CFG2     TAC5112_REG(0, 0x57)
#define TAC5112_REG_ADC_CH2_CFG3     TAC5112_REG(0, 0x58)
#define TAC5112_REG_ADC_CH2_CFG4     TAC5112_REG(0, 0x59)
#define TAC5112_REG_ADC_CH3_CFG0     TAC5112_REG(0, 0x5A)
#define TAC5112_REG_ADC_CH3_CFG2     TAC5112_REG(0, 0x5B)
#define TAC5112_REG_ADC_CH3_CFG3     TAC5112_REG(0, 0x5C)
#define TAC5112_REG_ADC_CH3_CFG4     TAC5112_REG(0, 0x5D)
#define TAC5112_REG_ADC_CH4_CFG0     TAC5112_REG(0, 0x5E)
#define TAC5112_REG_ADC_CH4_CFG2     TAC5112_REG(0, 0x5F)
#define TAC5112_REG_ADC_CH4_CFG3     TAC5112_REG(0, 0x60)
#define TAC5112_REG_ADC_CH4_CFG4     TAC5112_REG(0, 0x61)
#define TAC5112_REG_ADC_CFG1	     TAC5112_REG(0, 0x62)
#define TAC5112_REG_DAC_CH1A_CFG0    TAC5112_REG(0, 0x67)
#define TAC5112_REG_DAC_CH1A_CFG1    TAC5112_REG(0, 0x68)
#define TAC5112_REG_DAC_CH1B_CFG0    TAC5112_REG(0, 0x69)
#define TAC5112_REG_DAC_CH1B_CFG1    TAC5112_REG(0, 0x6A)
#define TAC5112_REG_DAC_CH2A_CFG0    TAC5112_REG(0, 0x6E)
#define TAC5112_REG_DAC_CH2A_CFG1    TAC5112_REG(0, 0x6F)
#define TAC5112_REG_DAC_CH2B_CFG0    TAC5112_REG(0, 0x70)
#define TAC5112_REG_DAC_CH2B_CFG1    TAC5112_REG(0, 0x71)
#define TAC5112_REG_DSP_CFG0	     TAC5112_REG(0, 0x72)
#define TAC5112_REG_DSP_CFG1	     TAC5112_REG(0, 0x73)
#define TAC5112_REG_CH_EN	     TAC5112_REG(0, 0x76)
#define TAC5112_REG_DYN_PUPD_CFG     TAC5112_REG(0, 0x77)
#define TAC5112_REG_PWR_CFG	     TAC5112_REG(0, 0x78)
#define TAC5112_REG_DEV_STS0	     TAC5112_REG(0, 0x79)
#define TAC5112_REG_DEV_STS1	     TAC5112_REG(0, 0x7A)
#define TAC5112_REG_I2C_CKSUM	     TAC5112_REG(0, 0x7E)

/* ---- Page 1: DSP, limiter/AGC, interrupts, and diagnostics registers ---- */
/* Register 0 of every page is PAGE_CFG (the page-select). */
#define TAC5112_REG_DSP_CFG0_P1		    TAC5112_REG(1, 0x03)
#define TAC5112_REG_CLK_CFG0_P1		    TAC5112_REG(1, 0x0D)
#define TAC5112_REG_CHANNEL_CFG1	    TAC5112_REG(1, 0x0E)
#define TAC5112_REG_CHANNEL_CFG2	    TAC5112_REG(1, 0x0F)
#define TAC5112_REG_SRC_CFG0		    TAC5112_REG(1, 0x17)
#define TAC5112_REG_SRC_CFG1		    TAC5112_REG(1, 0x18)
#define TAC5112_REG_JACK_DET_CFG0	    TAC5112_REG(1, 0x19)
#define TAC5112_REG_JACK_DET_CFG1	    TAC5112_REG(1, 0x1A)
#define TAC5112_REG_JACK_DET_CFG2	    TAC5112_REG(1, 0x1B)
#define TAC5112_REG_JACK_DET_CFG3	    TAC5112_REG(1, 0x1C)
#define TAC5112_REG_LPAD_CFG1		    TAC5112_REG(1, 0x1E)
#define TAC5112_REG_LPSG_CFG1		    TAC5112_REG(1, 0x1F)
#define TAC5112_REG_LPAD_LPSG_CFG1	    TAC5112_REG(1, 0x20)
#define TAC5112_REG_LIMITER_CFG		    TAC5112_REG(1, 0x23)
#define TAC5112_REG_AGC_DRC_CFG		    TAC5112_REG(1, 0x24)
#define TAC5112_REG_PLIM_CFG0		    TAC5112_REG(1, 0x2B)
#define TAC5112_REG_MIXER_CFG0		    TAC5112_REG(1, 0x2C)
#define TAC5112_REG_MISC_CFG0_P1	    TAC5112_REG(1, 0x2D)
#define TAC5112_REG_BRWNOUT		    TAC5112_REG(1, 0x2E)
#define TAC5112_REG_INT_MASK0		    TAC5112_REG(1, 0x2F)
#define TAC5112_REG_INT_MASK4		    TAC5112_REG(1, 0x32)
#define TAC5112_REG_INT_MASK5		    TAC5112_REG(1, 0x33)
#define TAC5112_REG_INT_LTCH0		    TAC5112_REG(1, 0x34)
#define TAC5112_REG_OUT_CH1_LTCH	    TAC5112_REG(1, 0x38)
#define TAC5112_REG_OUT_CH2_LTCH	    TAC5112_REG(1, 0x39)
#define TAC5112_REG_INT_LTCH1		    TAC5112_REG(1, 0x3A)
#define TAC5112_REG_INT_LTCH2		    TAC5112_REG(1, 0x3B)
#define TAC5112_REG_INT_LIVE0		    TAC5112_REG(1, 0x3C)
#define TAC5112_REG_OUT_CH1_LIVE	    TAC5112_REG(1, 0x40)
#define TAC5112_REG_OUT_CH2_LIVE	    TAC5112_REG(1, 0x41)
#define TAC5112_REG_INT_LIVE1		    TAC5112_REG(1, 0x42)
#define TAC5112_REG_INT_LIVE2		    TAC5112_REG(1, 0x43)
#define TAC5112_REG_DIAG_CFG8		    TAC5112_REG(1, 0x4E)
#define TAC5112_REG_DIAG_CFG9		    TAC5112_REG(1, 0x4F)
#define TAC5112_REG_DIAG_CFG13		    TAC5112_REG(1, 0x53)
#define TAC5112_REG_DIAG_CFG14		    TAC5112_REG(1, 0x54)
#define TAC5112_REG_DIAGDATA_CFG	    TAC5112_REG(1, 0x55)
#define TAC5112_REG_DIAG_MON_MSB_MBIAS	    TAC5112_REG(1, 0x58)
#define TAC5112_REG_DIAG_MON_LSB_MBIAS	    TAC5112_REG(1, 0x59)
#define TAC5112_REG_DIAG_MON_MSB_OUT1P	    TAC5112_REG(1, 0x62)
#define TAC5112_REG_DIAG_MON_LSB_OUT1P	    TAC5112_REG(1, 0x63)
#define TAC5112_REG_DIAG_MON_MSB_OUT1M	    TAC5112_REG(1, 0x64)
#define TAC5112_REG_DIAG_MON_LSB_OUT1M	    TAC5112_REG(1, 0x65)
#define TAC5112_REG_DIAG_MON_MSB_OUT2P	    TAC5112_REG(1, 0x66)
#define TAC5112_REG_DIAG_MON_LSB_OUT2P	    TAC5112_REG(1, 0x67)
#define TAC5112_REG_DIAG_MON_MSB_OUT2M	    TAC5112_REG(1, 0x68)
#define TAC5112_REG_DIAG_MON_LSB_OUT2M	    TAC5112_REG(1, 0x69)
#define TAC5112_REG_DIAG_MON_MSB_TEMP	    TAC5112_REG(1, 0x6A)
#define TAC5112_REG_DIAG_MON_LSB_TEMP	    TAC5112_REG(1, 0x6B)
#define TAC5112_REG_DIAG_MON_MSB_MBIAS_LOAD TAC5112_REG(1, 0x6C)
#define TAC5112_REG_DIAG_MON_LSB_MBIAS_LOAD TAC5112_REG(1, 0x6D)
#define TAC5112_REG_DIAG_MON_MSB_AVDD	    TAC5112_REG(1, 0x6E)
#define TAC5112_REG_DIAG_MON_LSB_AVDD	    TAC5112_REG(1, 0x6F)
#define TAC5112_REG_DIAG_MON_MSB_GPA	    TAC5112_REG(1, 0x70)
#define TAC5112_REG_DIAG_MON_LSB_GPA	    TAC5112_REG(1, 0x71)

/* ---- Page 3: secondary ASI and PLL / clock divider registers ---- */
/* Register 0 of every page is PAGE_CFG (the page-select). */
#define TAC5112_REG_SASI_CFG0	    TAC5112_REG(3, 0x1A)
#define TAC5112_REG_SASI_TX_CFG0    TAC5112_REG(3, 0x1B)
#define TAC5112_REG_SASI_TX_CFG1    TAC5112_REG(3, 0x1C)
#define TAC5112_REG_SASI_TX_CFG2    TAC5112_REG(3, 0x1D)
#define TAC5112_REG_SASI_TX_CH1_CFG TAC5112_REG(3, 0x1E)
#define TAC5112_REG_SASI_TX_CH2_CFG TAC5112_REG(3, 0x1F)
#define TAC5112_REG_SASI_TX_CH3_CFG TAC5112_REG(3, 0x20)
#define TAC5112_REG_SASI_TX_CH4_CFG TAC5112_REG(3, 0x21)
#define TAC5112_REG_SASI_TX_CH5_CFG TAC5112_REG(3, 0x22)
#define TAC5112_REG_SASI_TX_CH6_CFG TAC5112_REG(3, 0x23)
#define TAC5112_REG_SASI_TX_CH7_CFG TAC5112_REG(3, 0x24)
#define TAC5112_REG_SASI_TX_CH8_CFG TAC5112_REG(3, 0x25)
#define TAC5112_REG_SASI_RX_CFG0    TAC5112_REG(3, 0x26)
#define TAC5112_REG_SASI_RX_CFG1    TAC5112_REG(3, 0x27)
#define TAC5112_REG_SASI_RX_CH1_CFG TAC5112_REG(3, 0x28)
#define TAC5112_REG_SASI_RX_CH2_CFG TAC5112_REG(3, 0x29)
#define TAC5112_REG_SASI_RX_CH3_CFG TAC5112_REG(3, 0x2A)
#define TAC5112_REG_SASI_RX_CH4_CFG TAC5112_REG(3, 0x2B)
#define TAC5112_REG_SASI_RX_CH5_CFG TAC5112_REG(3, 0x2C)
#define TAC5112_REG_SASI_RX_CH6_CFG TAC5112_REG(3, 0x2D)
#define TAC5112_REG_SASI_RX_CH7_CFG TAC5112_REG(3, 0x2E)
#define TAC5112_REG_SASI_RX_CH8_CFG TAC5112_REG(3, 0x2F)
#define TAC5112_REG_CLK_CFG12	    TAC5112_REG(3, 0x32)
#define TAC5112_REG_CLK_CFG13	    TAC5112_REG(3, 0x33)
#define TAC5112_REG_CLK_CFG14	    TAC5112_REG(3, 0x34)
#define TAC5112_REG_CLK_CFG15	    TAC5112_REG(3, 0x35)
#define TAC5112_REG_CLK_CFG16	    TAC5112_REG(3, 0x36)
#define TAC5112_REG_CLK_CFG17	    TAC5112_REG(3, 0x37)
#define TAC5112_REG_CLK_CFG18	    TAC5112_REG(3, 0x38)
#define TAC5112_REG_CLK_CFG19	    TAC5112_REG(3, 0x39)
#define TAC5112_REG_CLK_CFG20	    TAC5112_REG(3, 0x3A)
#define TAC5112_REG_CLK_CFG21	    TAC5112_REG(3, 0x3B)
#define TAC5112_REG_CLK_CFG22	    TAC5112_REG(3, 0x3C)
#define TAC5112_REG_CLK_CFG23	    TAC5112_REG(3, 0x3D)
#define TAC5112_REG_CLK_CFG24	    TAC5112_REG(3, 0x3E)
#define TAC5112_REG_CLK_CFG30	    TAC5112_REG(3, 0x44)
#define TAC5112_REG_CLK_CFG31	    TAC5112_REG(3, 0x45)
#define TAC5112_REG_CLKOUT_CFG1	    TAC5112_REG(3, 0x46)
#define TAC5112_REG_CLKOUT_CFG2	    TAC5112_REG(3, 0x47)
#define TAC5112_REG_SARCLK_CFG1	    TAC5112_REG(3, 0x49)
#define TAC5112_REG_ADC_OVRLD_FLAG  TAC5112_REG(3, 0x5B)

/**
 * @brief Highest page number this driver ever accesses.
 *
 * Used by the I2C emulator (test build) to size its backing store and to
 * reject out-of-range page selects.
 */
#define TAC5112_PAGE_MAX 3U

/** Maximum number of register addresses on each page (0x00 to 0x7F).
 * The actual value maybe less.
 */
#define TAC5112_REG_ADDR_COUNT 128U

/** Bitfields */
/* SW_RESET (P0_R1) */
#define TAC5112_SW_RESET_BIT BIT(0)

/* DEV_MISC_CFG (P0_R2) */
#define TAC5112_SLEEP_ENZ_BIT BIT(0) /**< 1 = active mode, 0 = sleep mode. */

/* MISC_CFG (P0_R4) */
#define TAC5112_I2C_BRDCAST_EN_BIT BIT(1)
#define TAC5112_IGNORE_CLK_ERR_BIT BIT(6)

/* PASI_CFG0 (P0_R26) */
#define TAC5112_PASI_FORMAT_SHIFT  6
#define TAC5112_PASI_FORMAT_MASK   GENMASK(7, 6)
#define TAC5112_PASI_WLEN_SHIFT	   4
#define TAC5112_PASI_WLEN_MASK	   GENMASK(5, 4)
#define TAC5112_PASI_FSYNC_POL_BIT BIT(3)
#define TAC5112_PASI_BCLK_POL_BIT  BIT(2)

#define TAC5112_PASI_FORMAT_TDM 0U
#define TAC5112_PASI_FORMAT_I2S 1U
#define TAC5112_PASI_FORMAT_LJ	2U

#define TAC5112_PASI_WLEN_16 0U
#define TAC5112_PASI_WLEN_20 1U
#define TAC5112_PASI_WLEN_24 2U
#define TAC5112_PASI_WLEN_32 3U

/* PASI_TX_CHn_CFG (P0_R30..) / PASI_RX_CHn_CFG (P0_R40..) */
#define TAC5112_PASI_CH_EN_BIT	  BIT(5)
#define TAC5112_PASI_CH_SLOT_MASK GENMASK(4, 0)
/** I2S/LJ slot numbers: 0 is left slot 0, 16 is right slot 0. */
#define TAC5112_PASI_SLOT_LEFT0	  0U
#define TAC5112_PASI_SLOT_RIGHT0  16U

/* PASI_TX_CFG0 (P0_R27) */
#define TAC5112_PASI_TX_USE_INT_FSYNC_BIT BIT(2)
#define TAC5112_PASI_TX_USE_INT_BCLK_BIT  BIT(1)

/* GPIO2_CFG0 (P0_R11) */
#define TAC5112_GPIO2_CFG_SHIFT 4
#define TAC5112_GPIO2_CFG_MASK	GENMASK(7, 4)
#define TAC5112_GPIO2_CFG_INPUT 1U

/* INTF_CFG0 (P0_R15) */
#define TAC5112_INTF_CFG0_CCLK_SEL_SHIFT 5
#define TAC5112_INTF_CFG0_CCLK_SEL_MASK	 GENMASK(6, 5)
#define TAC5112_INTF_CFG0_CCLK_SEL_GPIO2 2U

/* CNT_CLK_CFG0 (P0_R53) / CNT_CLK_CFG1 (P0_R54): CCLK to FSYNC ratio (14 bits) */
#define TAC5112_CCLK_FS_RATIO_MSB_MASK GENMASK(5, 0)
#define TAC5112_CCLK_FS_RATIO_MAX      16383U

/* CNT_CLK_CFG2 (P0_R55) */
#define TAC5112_CCLK_FREQ_SEL_SHIFT 5
#define TAC5112_CCLK_FREQ_SEL_MASK  GENMASK(7, 5)
#define TAC5112_PASI_CNT_CFG_BIT    BIT(4)
#define TAC5112_FS_MODE_BIT	    BIT(0)

/* CNT_CLK_CFG3 (P0_R56): MSBs of the PASI BCLK to FSYNC ratio */
#define TAC5112_PASI_BCLK_FS_RATIO_MSB_MASK GENMASK(5, 0)
#define TAC5112_PASI_BCLK_FS_RATIO_MAX	    16383U

/* CCLK input frequency limits (datasheet: up to 36.864 MHz). */
#define TAC5112_CCLK_MIN_HZ 256000U
#define TAC5112_CCLK_MAX_HZ 36864000U

/* CLK_CFG0 (P0_R50) */
#define TAC5112_CUSTOM_CLK_CFG_BIT   BIT(0)
#define TAC5112_PASI_SAMP_RATE_SHIFT 2
#define TAC5112_PASI_SAMP_RATE_MASK  GENMASK(7, 2)
#define TAC5112_PASI_SAMP_RATE_AUTO  0U
#define TAC5112_PASI_SAMP_RATE_MAX   40U

/* CLK_CFG2 (P0_R52) */
#define TAC5112_PLL_DIS_BIT	      BIT(7)
#define TAC5112_AUTO_PLL_FR_ALLOW_BIT BIT(6)
#define TAC5112_CLK_SRC_SEL_SHIFT     1
#define TAC5112_CLK_SRC_SEL_MASK      GENMASK(3, 1)
#define TAC5112_CLK_SRC_SEL_MAX	      5U

/* VREF_MICBIAS_CFG (P0_R77) */
#define TAC5112_MICBIAS_VAL_SHIFT 2
#define TAC5112_MICBIAS_VAL_MASK  GENMASK(3, 2)
#define TAC5112_VREF_FSCALE_SHIFT 0
#define TAC5112_VREF_FSCALE_MASK  GENMASK(1, 0)

/* ADC_CHx_CFG2 / DAC_CHxy_CFG0 digital volume field: full 8-bit register */
#define TAC5112_DVOL_MUTE    0x00U
#define TAC5112_DAC_DVOL_MIN 0x01U /**< DAC digital volume minimum, -100.0 dB. */
#define TAC5112_DAC_DVOL_0DB 0xC9U /**< DAC digital volume 0.0 dB (201 decimal). */
#define TAC5112_DAC_DVOL_MAX 0xFFU /**< DAC digital volume maximum, +27.0 dB. */
#define TAC5112_ADC_DVOL_MIN 0x01U /**< ADC digital volume minimum, -80.0 dB. */
#define TAC5112_ADC_DVOL_0DB 0xA1U /**< ADC digital volume 0.0 dB (161 decimal). */
#define TAC5112_ADC_DVOL_MAX 0xFFU /**< ADC digital volume maximum, +47.0 dB. */

/*
 * AUDIO_PROPERTY_{OUTPUT,INPUT}_VOLUME are expressed by this driver in units
 * of 0.5 dB (audio_property_value_t.vol == dB * 2), matching the codec's
 * native digital-volume register step size. The following macros give the
 * inclusive valid ranges for tac5112_dvol_from_half_db().
 */
#define TAC5112_DAC_VOL_HALF_DB_MIN ((int32_t)TAC5112_DAC_DVOL_MIN - (int32_t)TAC5112_DAC_DVOL_0DB)
#define TAC5112_DAC_VOL_HALF_DB_MAX ((int32_t)TAC5112_DAC_DVOL_MAX - (int32_t)TAC5112_DAC_DVOL_0DB)
#define TAC5112_ADC_VOL_HALF_DB_MIN ((int32_t)TAC5112_ADC_DVOL_MIN - (int32_t)TAC5112_ADC_DVOL_0DB)
#define TAC5112_ADC_VOL_HALF_DB_MAX ((int32_t)TAC5112_ADC_DVOL_MAX - (int32_t)TAC5112_ADC_DVOL_0DB)

/* CH_EN (P0_R118) */
#define TAC5112_CH_EN_IN_CH1_BIT  BIT(7)
#define TAC5112_CH_EN_IN_CH2_BIT  BIT(6)
#define TAC5112_CH_EN_IN_CH3_BIT  BIT(5)
#define TAC5112_CH_EN_IN_CH4_BIT  BIT(4)
#define TAC5112_CH_EN_OUT_CH1_BIT BIT(3)
#define TAC5112_CH_EN_OUT_CH2_BIT BIT(2)
#define TAC5112_CH_EN_OUT_CH3_BIT BIT(1)
#define TAC5112_CH_EN_OUT_CH4_BIT BIT(0)

/** Number of record/playback channels addressable through CH_EN. */
/** Delay before retrying a failed fault-register read. */
#define TAC5112_FAULT_RETRY_MS	    10U
/** Fast fault-read retries before falling back to slow recovery polling. */
#define TAC5112_FAULT_RETRY_MAX	    5U
/** Recovery polling period once the fast retries are exhausted. */
#define TAC5112_FAULT_SLOW_RETRY_MS 1000U
/** Polling period while the IRQ line is still asserted after a successful read. */
#define TAC5112_FAULT_POLL_MS	    100U

/** Only two channels supported by the driver */
#define TAC5112_MAX_CHANNELS 2U
/** Valid channel-mask range for the input/output channel bitmasks. */
#define TAC5112_CHAN_MASK    GENMASK(1, 0)

/* PWR_CFG (P0_R120) */
#define TAC5112_PWR_CFG_ADC_PDZ_BIT	BIT(7)
#define TAC5112_PWR_CFG_DAC_PDZ_BIT	BIT(6)
#define TAC5112_PWR_CFG_MICBIAS_PDZ_BIT BIT(5)

/* DEV_STS1 (P0_R122) */
#define TAC5112_DEV_STS1_PLL_STS_BIT BIT(4)

/* OUT_CHn_LTCH / OUT_CHn_LIVE (P1) fault bits, common layout */
#define TAC5112_OUT_CH_SC_OUTP_BIT	 BIT(7) /**< Output short-circuit, OUTP. */
#define TAC5112_OUT_CH_SC_OUTM_BIT	 BIT(6) /**< Output short-circuit, OUTM. */
#define TAC5112_OUT_CH_VG_FAULT_P_BIT	 BIT(5) /**< Virtual-ground fault, positive. */
#define TAC5112_OUT_CH_VG_FAULT_M_BIT	 BIT(4) /**< Virtual-ground fault, negative. */
#define TAC5112_OUT_CH_ADC_CH1_OVRLD_BIT BIT(3) /**< ADC CH1 OVRLD fault. */
#define TAC5112_OUT_CH_ADC_CH2_OVRLD_BIT BIT(2) /**< ADC CH2 OVRLD fault. */

/* Clock error and PLL lock interrupt bits */
#define TAC5112_INT_CLK_ERROR_BIT BIT(7) /**< Clock-error interrupt. */
#define TAC5112_INT_PLL_LOCK_BIT  BIT(6) /**< PLL-lock interrupt. */

/*
 * INT_CFG (P0_R66). Reset active-low IRQ, assert on unmasked latched
 * events, which is exactly the configuration this driver wants, written
 * explicitly rather than relied upon implicitly.
 */
#define TAC5112_INT_POL_ACTIVE_HIGH_BIT BIT(7) /**< 0 = active low (IRQZ). */
#define TAC5112_INT_EVENT_SHIFT		5
#define TAC5112_INT_EVENT_MASK		GENMASK(6, 5)
#define TAC5112_INT_EVENT_LATCHED	0U    /**< Assert on unmasked latched events. */
#define TAC5112_INT_CFG_FAULT_IRQ	0x00U /**< Active-low, latched-event IRQ. */

/* Interrupt mask registers (P1): bit set = masked, bit clear = enabled. */
/* INT_MASK0 (P1_R47) */
#define TAC5112_INT_MASK0_CLK_ERR_BIT  BIT(7)
#define TAC5112_INT_MASK0_PLL_LOCK_BIT BIT(6)
/* INT_MASK4 (P1_R50) */
#define TAC5112_INT_MASK4_OUT_SC_BIT   BIT(5) /**< Output short-circuit fault. */
#define TAC5112_INT_MASK4_DRVR_VG_BIT  BIT(4) /**< Driver virtual-ground fault. */

/* CLK_CFG16 (P3) */
#define TAC5112_PLL_JMUL_MSB_BIT  BIT(7)
#define TAC5112_PLL_DMUL_MSB_MASK GENMASK(5, 0)

/* CLK_CFG19 (P3) */
#define TAC5112_NDIV_SHIFT    5
#define TAC5112_NDIV_MASK     GENMASK(7, 5)
#define TAC5112_PDM_DIV_SHIFT 2
#define TAC5112_PDM_DIV_MASK  GENMASK(4, 2)

/* CLK_CFG20 (P3) */
#define TAC5112_MDIV_SHIFT	    2
#define TAC5112_MDIV_MASK	    GENMASK(7, 2)
#define TAC5112_ADC_MODCLK_DIV_MASK GENMASK(1, 0)

/* Raw field limits (used for bounds checking caller-supplied values) */
#define TAC5112_PLL_JMUL_MIN	       1U
#define TAC5112_PLL_JMUL_MAX	       511U
#define TAC5112_PLL_DMUL_MIN	       0U
#define TAC5112_PLL_DMUL_MAX	       9999U
#define TAC5112_PLL_NDIV_MAX	       7U
#define TAC5112_PLL_MDIV_MAX	       63U
#define TAC5112_PLL_PDM_DIV_SEL_MAX    4U
#define TAC5112_ADC_MODCLK_DIV_SEL_MAX 2U

/* Timing constants from datasheet Section 7.4 "Power Modes" */
#define TAC5112_T_SLEEP_EXIT_MIN_MS  2U	 /**< Wait after SLEEP_ENZ=1 before further I2C. */
#define TAC5112_T_SLEEP_ENTER_MIN_MS 10U /**< Wait after entering sleep before I2C. */
#define TAC5112_T_RESET_SETTLE_MS    2U	 /**< Conservative settle time after SW_RESET. */

/* Supported audio sample rate limits, datasheet Section 7.3.2. */
#define TAC5112_FS_MIN_HZ 4000U	  /**< Minimum supported sample rate, in Hz. */
#define TAC5112_FS_MAX_HZ 768000U /**< Maximum supported sample rate, in Hz. */

/*
 * ---------------------------------------------------------------------
 * Driver config / runtime data
 * ---------------------------------------------------------------------
 */

/** @brief Per-channel property cache so mute/unmute can restore the last volume. */
struct tac5112_chan_cache {
	/** Last requested volume, in 0.5 dB steps. */
	int16_t vol_half_db;

	/** Current mute state of the channel. */
	bool muted;
};

/** @brief TAC5112 driver runtime data. */
struct tac5112_data {
	/** Serializes multi-register sequences and the property cache. */
	struct k_mutex lock;
	/** Set once configure() has completed successfully. */
	bool configured;
	/** True once a custom-mode PLL is initialized, so runtime DMUL trim applies. */
	bool pll_custom_init;
	/** Baseline PLL integer multiplier (JMUL) from the last custom-mode config. */
	uint16_t pll_jmul;
	/** Baseline PLL fractional multiplier (DMUL) from the last custom-mode config. */
	uint16_t pll_dmul;
	/** Output (DAC) property cache, indexed by 0=left, 1=right. */
	struct tac5112_chan_cache out_cache[2];
	/** Input (ADC) property cache, indexed by 0=left, 1=right. */
	struct tac5112_chan_cache in_cache[2];
	/** User-registered fault callback, or NULL. */
	audio_codec_error_callback_t error_cb;
	/** Deferred (thread-context) fault processing work item. */
	struct k_work_delayable fault_work;
	/** Errors read (and thereby cleared) from the codec but not yet reported. */
	uint32_t fault_pending;
	/** Consecutive failed fault-read attempts for the current IRQ event. */
	uint8_t fault_retries;
	/** Delay before a failed fault read is retried (tests lengthen it to park a retry). */
	uint32_t fault_retry_ms;
	/** GPIO interrupt callback bookkeeping for the optional IRQ line. */
	struct gpio_callback interrupt_gpio_cb;
	/** Back-pointer so the work handler can reach the device. */
	const struct device *self;
};

/** @brief TAC5112 driver instance configuration (devicetree-derived). */
struct tac5112_config {
	/** I2C bus and address of the codec. */
	struct i2c_dt_spec bus;
	/** Optional hardware reset line. */
	struct gpio_dt_spec reset_gpio;
	/** Optional fault/IRQ input line. */
	struct gpio_dt_spec interrupt_gpio;
	/** Initial ADC input channel bitmask (bit0=CH1). */
	uint8_t input_channels;
	/** Initial DAC output channel bitmask (bit0=CH1). */
	uint8_t output_channels;
	/** Power MICBIAS with the ADC (microphone inputs); off for line-level inputs. */
	bool micbias_enable;
};

/**
 * @brief Write a single codec register.
 *
 * Selects the register's page, then writes @p val. Does not take the driver lock.
 *
 * @param[in] dev Codec device.
 * @param[in] reg Register (page and address) to write.
 * @param[in] val Value to write.
 *
 * @return	0 if successful, error otherwise.
 */
int tac5112_reg_write(const struct device *dev, struct tac5112_reg reg, uint8_t val);

/**
 * @brief Write consecutive codec registers in one I2C transfer.
 *
 * Selects the page of @p first_reg, then writes @p len bytes starting at its
 * address; the codec increments the register address after each byte. The
 * registers must all be on the same page. The codec applies each byte as it
 * arrives, so a failure part way through leaves the earlier registers written.
 * Does not take the driver lock.
 *
 * @param[in] dev        Codec device.
 * @param[in] first_reg  First register (page and address) to write.
 * @param[in] vals       Values to write, one per register.
 * @param[in] len        Number of registers to write.
 *
 * @retval 0 on success.
 * @retval -EINVAL @p dev or @p vals is invalid, @p len is 0, or the range runs past
 *         the end of the page.
 * @retval -errno Negative error code propagated from the I2C API.
 */
int tac5112_reg_write_burst(const struct device *dev, struct tac5112_reg first_reg,
			    const uint8_t *vals, size_t len);

/**
 * @brief Read a single codec register.
 *
 * Selects the register's page, then reads into @p val. Does not take the driver lock.
 *
 * @param[in]  dev Codec device.
 * @param[in]  reg Register (page and address) to read.
 * @param[out] val Location that receives the register value.
 *
 * @return	0 if successful, error otherwise.
 */
int tac5112_reg_read(const struct device *dev, struct tac5112_reg reg, uint8_t *val);

/**
 * @brief Read-modify-write a single codec register.
 *
 * Updates only the bits set in @p mask with the corresponding bits of
 * @p val, leaving the remaining bits unchanged. Does not take the driver
 * lock.
 *
 * @param[in] dev  Codec device.
 * @param[in] reg  Register (page and address) to update.
 * @param[in] mask Bits to modify.
 * @param[in] val  New values for the bits selected by @p mask.
 *
 * @return	0 if successful, error otherwise.
 */
int tac5112_reg_update(const struct device *dev, struct tac5112_reg reg, uint8_t mask, uint8_t val);

/** Controller-mode settings worked out from an audio_codec_cfg, ready to be written. */
struct tac5112_controller_cfg {
	/** CLK_SRC_SEL value tac5112_pll_configure() must use. */
	enum tac5112_pll_clk_src clk_src;
	/** Bits of CNT_CLK_CFG2 that are written. */
	uint8_t cnt_clk_cfg2_mask;
	/** Value of those bits: controller mode, rate family and fixed CCLK frequency. */
	uint8_t cnt_clk_cfg2;
	/** CCLK to FSYNC ratio; 0 when it is not programmed (fixed-CCLK mode). */
	uint32_t cclk_ratio;
	/** BCLK to FSYNC ratio (word size times channels). */
	uint32_t bclk_ratio;
	/** PASI_SAMP_RATE code. */
	uint8_t samp_rate_code;
};

/**
 * @brief Validate a controller-mode configuration and work out the register settings.
 *
 * Touches no hardware and no driver state. Visible here so that tests can check
 * the arithmetic without a device.
 *
 * @param[in]  cfg  Pointer to the configuration.
 * @param[out] out  Receives the settings to write.
 *
 * @retval 0 if the configuration is valid and @p out is filled in.
 * @retval -EINVAL if the clock, sample rate or BCLK ratio cannot be generated.
 */
int tac5112_controller_calc(const struct audio_codec_cfg *cfg, struct tac5112_controller_cfg *out);

#ifdef __cplusplus
}
#endif

#endif /* DRIVERS_AUDIO_TAC5112_PRIVATE_H_ */
