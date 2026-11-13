/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @brief Header containing utility function declarations for the
 * Wi-Fi driver.
 */

#ifndef __UTIL_H__
#define __UTIL_H__

#include <common/log_cfg.h>
#include <common/fw_if/nrf71_wifi_ctrl.h>
#include <common/fw_if/pack_def.h>

/* Convert power from mBm to dBm */
#define MBM_TO_DBM(gain) ((gain) / 100)

#define NRF_WIFI_FMAC_ETH_ADDR_LEN 6
#define NRF_WIFI_FMAC_ETH_HDR_LEN 14

#define NRF_WIFI_FMAC_FTYPE_DATA 0x0008
#define NRF_WIFI_FMAC_STYPE_DATA 0x0000
#define NRF_WIFI_FMAC_STYPE_QOS_DATA 0x0080

#define NRF_WIFI_FMAC_FCTL_FTYPE 0x000c
#define NRF_WIFI_FMAC_FCTL_PROTECTED 0x4000
#define NRF_WIFI_FMAC_FCTL_TODS 0x0100
#define NRF_WIFI_FMAC_FCTL_FROMDS 0x0200

#define NRF_WIFI_FMAC_CIPHER_SUITE_WEP40 0x000FAC01
#define NRF_WIFI_FMAC_CIPHER_SUITE_WEP104 0x000FAC05
#define NRF_WIFI_FMAC_CIPHER_SUITE_TKIP 0x000FAC02
#define NRF_WIFI_FMAC_CIPHER_SUITE_CCMP 0x000FAC04
#define NRF_WIFI_FMAC_CIPHER_SUITE_AES_128_CMAC 0x000FAC06
#define NRF_WIFI_FMAC_CIPHER_SUITE_BIP_GMAC_128 0x000FAC0B
#define NRF_WIFI_FMAC_CIPHER_SUITE_BIP_GMAC_256 0x000FAC0C
#define NRF_WIFI_FMAC_CIPHER_SUITE_BIP_CMAC_256 0x000FAC0D
#define NRF_WIFI_FMAC_CIPHER_SUITE_CCMP_256 0x000FAC0A
#define NRF_WIFI_FMAC_CIPHER_SUITE_OPEN 0x0
#define NRF_WIFI_FMAC_CIPHER_SUITE_SMS4 0x00147201

/* Key indexes 0..3 are data keys, 4..7 are the IGTK and BIGTK. */
#define NRF_WIFI_FMAC_IGTK_KEY_IDX_MIN 4

#define NRF_WIFI_FMAC_CCMP_HDR_LEN 8
#define NRF_WIFI_FMAC_CCMP_256_HDR_LEN 8
#define NRF_WIFI_FMAC_SMS4_HDR_LEN 18

#define NRF_WIFI_FMAC_WEP_IV_LEN 4
#define NRF_WIFI_FMAC_TKIP_IV_LEN 8

#define NRF_WIFI_FCTL_TODS 0x0100
#define NRF_WIFI_FCTL_FROMDS 0x0200
#define NRF_WIFI_FMAC_ETH_P_8021Q 0x8100 /* 802.1Q VLAN Extended Header */
#define NRF_WIFI_FMAC_ETH_P_8021AD 0x88A8 /* 802.1ad Service VLAN */
#define NRF_WIFI_FMAC_ETH_P_MPLS_UC 0x8847 /* MPLS Unicast traffic */
#define NRF_WIFI_FMAC_ETH_P_MPLS_MC 0x8848 /* MPLS Multicast traffic */
#define NRF_WIFI_FMAC_ETH_P_IP 0x0800 /* Internet Protocol packet */
#define NRF_WIFI_FMAC_ETH_P_IPV6 0x86DD /* IPv6 over bluebook */
#define NRF_WIFI_FMAC_ETH_P_80221 0x8917 /* IEEE 802.21 Media Independent Handover Protocol */
#define NRF_WIFI_FMAC_ETH_P_PAE 0x888E /* Port Access Entity (IEEE 802.1X) */
#define NRF_WIFI_FMAC_ETH_P_AARP 0x80F3 /* Appletalk AARP */
#define NRF_WIFI_FMAC_ETH_P_IPX 0x8137 /* IPX over DIX */
#define NRF_WIFI_FMAC_ETH_P_802_3_MIN 0x0600 /* If the value in the ethernet type is less than
					      * this value then the frame is Ethernet II.
					      * Else it is 802.3
					      */
#define NRF_WIFI_FMAC_VLAN_PRIO_SHIFT 0x0D /* 13 bit */
#define NRF_WIFI_FMAC_VLAN_PRIO_MASK 0xE000
#define NRF_WIFI_FMAC_MPLS_LS_TC_MASK 0x00000E00
#define NRF_WIFI_FMAC_MPLS_LS_TC_SHIFT 0x09
#define NRF_WIFI_FMAC_IPV6_TOS_MASK 0x0FF0
#define NRF_WIFI_FMAC_IPV6_TOS_SHIFT 0x04 /* 4bit */
#define NRF_WIFI_FMAC_ETH_TYPE_MASK 0xFFFF

struct nrf_wifi_fmac_ieee80211_hdr {
	unsigned short fc;
	unsigned short dur_id;
	unsigned char addr_1[NRF_WIFI_FMAC_ETH_ADDR_LEN];
	unsigned char addr_2[NRF_WIFI_FMAC_ETH_ADDR_LEN];
	unsigned char addr_3[NRF_WIFI_FMAC_ETH_ADDR_LEN];
	unsigned short seq_ctrl;
	unsigned char addr_4[NRF_WIFI_FMAC_ETH_ADDR_LEN];
} __NRF_WIFI_PKD;

struct nrf_wifi_fmac_eth_hdr {
	unsigned char dst[NRF_WIFI_FMAC_ETH_ADDR_LEN]; /* destination eth addr */
	unsigned char src[NRF_WIFI_FMAC_ETH_ADDR_LEN]; /* source ether addr */
	unsigned short proto; /* packet type ID field */
} __NRF_WIFI_PKD;

struct nrf_wifi_fmac_amsdu_hdr {
	unsigned char dst[NRF_WIFI_FMAC_ETH_ADDR_LEN]; /* destination eth addr */
	unsigned char src[NRF_WIFI_FMAC_ETH_ADDR_LEN]; /* source ether addr */
	unsigned short length; /* length*/
} __NRF_WIFI_PKD;

struct nrf_wifi_fmac_priv;
struct nrf_wifi_fmac_dev_ctx;
#ifdef CONFIG_NRF71_WIFI_SYSTEM_MODE
struct nrf_wifi_fmac_vif_ctx;
#endif /* CONFIG_NRF71_WIFI_SYSTEM_MODE */

int nrf_wifi_utils_hex_str_to_val(unsigned char *hex_arr,
				  unsigned int hex_arr_sz,
				  unsigned char *str);

bool nrf_wifi_utils_is_mac_addr_valid(const char *mac_addr);

unsigned char nrf_wifi_utils_get_op_band(void);

bool nrf_wifi_util_is_multicast_addr(const unsigned char *addr);

bool nrf_wifi_util_is_unicast_addr(const unsigned char *addr);

bool nrf_wifi_util_ether_addr_equal(const unsigned char *addr_1,
				    const unsigned char *addr_2);

unsigned short nrf_wifi_util_rx_get_eth_type(void *nwb);
unsigned short nrf_wifi_util_tx_get_eth_type(void *nwb);

bool nrf_wifi_util_is_arr_zero(unsigned char *arr,
			       unsigned int arr_sz);

void *wifi_fmac_priv(struct nrf_wifi_fmac_priv *def);
void *wifi_dev_priv(struct nrf_wifi_fmac_dev_ctx *def);

#ifdef CONFIG_NRF71_WIFI_SYSTEM_MODE
unsigned char *nrf_wifi_util_get_ra(struct nrf_wifi_fmac_vif_ctx *vif, void *nwb);
#endif /* CONFIG_NRF71_WIFI_SYSTEM_MODE */

#endif /* __UTIL_H__ */
