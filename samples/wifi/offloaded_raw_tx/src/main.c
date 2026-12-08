/*
 * Copyright (c) 2024 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/** @file
 * @brief Wi-Fi Offloaded raw tx sample
 */

#include <zephyr/kernel.h>
#include <zephyr/sys/clock.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <zephyr/drivers/wifi/nrf_wifi/off_raw_tx/off_raw_tx_api.h>

#ifdef CONFIG_SAMPLE_OFFLOADED_RAW_TX_GENERATE_MAC_ADDRESS
#include <zephyr/random/random.h>

#define UNICAST_MASK GENMASK(7, 1)
#define LOCAL_BIT BIT(1)
#endif /* CONFIG_SAMPLE_OFFLOADED_RAW_TX_GENERATE_MAC_ADDRESS */

uint8_t bcn_extra_fields[] = {
0x03, 0x01, 0x01, 0x05, 0x04, 0x00, 0x01, 0x00, 0x00, 0x07, 0x06, 0x55, 0x53, 0x04, 0x01, 0x0b,
0x1e, 0x23, 0x02, 0x1c, 0x00, 0x2a, 0x01, 0x04, 0x32, 0x04, 0x0c, 0x12, 0x18, 0x60, 0x0b, 0x05,
0x00, 0x00, 0xd4, 0x00, 0x00, 0x46, 0x05, 0x32, 0x00, 0x00, 0x00, 0x00, 0x2d, 0x1a, 0xad, 0x09,
0x17, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3d, 0x16, 0x01, 0x08, 0x11, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x7f, 0x09, 0x04, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0xc0, 0x01, 0xdd, 0x18, 0x00, 0x50, 0xf2,
0x02, 0x01, 0x01, 0x8c, 0x00, 0x03, 0xa4, 0x00, 0x00, 0x27, 0xa4, 0x00, 0x00, 0x42, 0x43, 0x5e,
0x00, 0x62, 0x32, 0x2f, 0x00
};

#ifdef CONFIG_SAMPLE_OFFLOADED_RAW_TX_6GHZ
uint8_t bcn_extra_fields_6ghz[] = {
0x05, 0x04, 0x00, 0x01, 0x00, 0x00, 0x0b, 0x05, 0x00, 0x00, 0xd4, 0x00, 0x00, 0x46, 0x05, 0x32,
0x00, 0x00, 0x00, 0x00, 0x7f, 0x09, 0x04, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0xc0, 0x01, 0xff,
0x16, 0x23, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0xfc, 0xff, 0xfc, 0xff, 0xff, 0x0c, 0x24, 0xf0, 0x3f, 0x02, 0x01, 0xfc, 0xff,
0x05, 0x00, 0x05, 0x00, 0x06, 0xff, 0x03, 0x3b, 0x00, 0x06, 0xdd, 0x18, 0x00, 0x50, 0xf2, 0x02,
0x01, 0x01, 0x8c, 0x00, 0x03, 0xa4, 0x00, 0x00, 0x27, 0xa4, 0x00, 0x00, 0x42, 0x43, 0x5e, 0x00,
0x62, 0x32, 0x2f, 0x00
};

unsigned char bcn_supp_rates_6ghz[] = {0x8c, 0x12, 0x98, 0x24, 0xb0, 0x48, 0x60, 0x6c};
#endif /* CONFIG_SAMPLE_OFFLOADED_RAW_TX_6GHZ */


struct bcn_frame {
	uint8_t frame[NRF_WIFI_OFF_RAW_TX_FRAME_SIZE_MAX];
	uint16_t len;
} bcn;

unsigned char bssid[6] = {0xf4, 0xce, 0x36, 0x00, 0x10, 0xaa};

unsigned char bcn_supp_rates[] = {0x02, 0x04, 0x0b, 0x16};

/* Example function to build a beacon frame */
static int build_wifi_beacon(unsigned short beacon_interval,
			     unsigned short cap_info,
			     const char *ssid,
			     unsigned char *supp_rates,
			     unsigned int supp_rates_len,
			     unsigned char *extra_fields,
			     unsigned int extra_fields_len)
{
	unsigned int ssid_len = strlen(ssid);
	unsigned int pos = 0;
	unsigned char *bcn_frm = bcn.frame;
	unsigned int len = 0;

	len = sizeof(beacon_interval) + sizeof(cap_info) + ssid_len + extra_fields_len;

	if (len < NRF_WIFI_OFF_RAW_TX_FRAME_SIZE_MIN) {
		printf("Beacon frame exceeds maximum size\n");
		return -1;
	}

	if (len > NRF_WIFI_OFF_RAW_TX_FRAME_SIZE_MAX) {
		printf("Beacon frame exceeds maximum size\n");
		return 0;
	}

	/* Frame Control */
	bcn_frm[pos++] = 0x80; /* Beacon frame */
	bcn_frm[pos++] = 0x00;

	/* Duration */
	bcn_frm[pos++] = 0x00;
	bcn_frm[pos++] = 0x00;

	/* Destination Address (Broadcast) */
	memset(&bcn_frm[pos], 0xff, 6);
	pos += 6;

	if (nrf_wifi_off_raw_tx_mac_addr_get(bssid)) {
		printf("Failed to get MAC address\n");
		return -1;
	}

	/* Source Address */
	memcpy(&bcn_frm[pos], bssid, 6);
	pos += 6;

	/* BSSID */
	memcpy(&bcn_frm[pos], bssid, 6);
	pos += 6;

	/* Sequence Control */
	bcn_frm[pos++] = 0x00;
	bcn_frm[pos++] = 0x00;

	/* Timestamp */
	memset(&bcn_frm[pos], 0x00, 8);
	pos += 8;

	/* Beacon Interval */
	bcn_frm[pos++] = beacon_interval & 0xff;
	bcn_frm[pos++] = (beacon_interval >> 8) & 0xff;

	/* Capability Information */
	bcn_frm[pos++] = cap_info & 0xff;
	bcn_frm[pos++] = (cap_info >> 8) & 0xff;

	/* SSID Parameter Set */
	bcn_frm[pos++] = 0x00; /* SSID Element ID */
	bcn_frm[pos++] = ssid_len; /* SSID Length */
	memcpy(&bcn_frm[pos], ssid, ssid_len);
	pos += ssid_len;

	/* Supported Rates */
	bcn_frm[pos++] = 0x01; /* Supported Rates Element ID */
	bcn_frm[pos++] = supp_rates_len; /* Supported Rates Length */
	memcpy(&bcn_frm[pos], supp_rates, supp_rates_len);
	pos += supp_rates_len;

	/* Extra fields */
	memcpy(&bcn_frm[pos], extra_fields, extra_fields_len);
	pos += extra_fields_len;

	return pos;
}

static enum nrf_wifi_off_raw_tx_band set_band(void)
{
#if defined(CONFIG_SAMPLE_OFFLOADED_RAW_TX_BAND_2GHZ)
	return NRF_WIFI_OFF_RAW_TX_BAND_2GHZ;
#elif defined(CONFIG_SAMPLE_OFFLOADED_RAW_TX_BAND_5GHZ)
	return NRF_WIFI_OFF_RAW_TX_BAND_5GHZ;
#elif defined(CONFIG_SAMPLE_OFFLOADED_RAW_TX_BAND_6GHZ)
	return NRF_WIFI_OFF_RAW_TX_BAND_6GHZ;
#else
	return NRF_WIFI_OFF_RAW_TX_BAND_AUTO;
#endif
}

static const char *band_to_str(enum nrf_wifi_off_raw_tx_band band)
{
	switch (band) {
	case NRF_WIFI_OFF_RAW_TX_BAND_2GHZ:
		return "2.4 GHz";
	case NRF_WIFI_OFF_RAW_TX_BAND_5GHZ:
		return "5 GHz";
	case NRF_WIFI_OFF_RAW_TX_BAND_6GHZ:
		return "6 GHz";
	case NRF_WIFI_OFF_RAW_TX_BAND_AUTO:
	default:
		return "Auto";
	}
}

static const char rate_str[RATE_MAX][10] = {"1M", "2M", "5.5M", "11M", "6M", "9M", "12M", "18M",
					     "24M", "36M", "48M", "54M", "MC0", "MC1", "MC2",
					     "MC3", "MC4", "MC5", "MC6", "MC7"};
static const char tput_mode_str[TPUT_MODE_MAX][10] = {"Legacy", "HT", "VHT", "HE SU",
						      "HE ER SU", "HE TB"};

struct beacon_phase {
	const char *ssid;
	unsigned short cap_info;
	unsigned char *supp_rates;
	unsigned int supp_rates_len;
	unsigned char *extra_fields;
	unsigned int extra_fields_len;
	unsigned int tx_pwr;
	unsigned int chan;
	enum nrf_wifi_off_raw_tx_band band;
	enum nrf_wifi_off_raw_tx_rate rate;
};

/* Transmit beacons for one phase, either starting or updating the transmission */
static int run_beacon_phase(struct nrf_wifi_off_raw_tx_conf *conf,
			    const struct beacon_phase *phase,
			    bool start)
{
	struct nrf_wifi_off_raw_tx_stats stats;
	int len;

	len = build_wifi_beacon(CONFIG_SAMPLE_OFFLOADED_RAW_TX_BEACON_INTERVAL,
				phase->cap_info,
				phase->ssid,
				phase->supp_rates,
				phase->supp_rates_len,
				phase->extra_fields,
				phase->extra_fields_len);
	if (len <= 0) {
		printf("Failed to build the beacon frame\n");
		return -1;
	}

	conf->pkt = bcn.frame;
	conf->pkt_len = len;
	conf->tx_pwr = phase->tx_pwr;
	conf->chan = phase->chan;
	conf->band = phase->band;
	conf->rate = phase->rate;

	printf("----- %s -----\n",
	       start ? "Starting to transmit beacons with the following configuration" :
		       "Updating configuration to");
	printf("\tSSID: %s\n", phase->ssid);
	printf("\tPeriod: %d\n", conf->period_us);
	printf("\tTX Power: %d\n", conf->tx_pwr);
	printf("\tChannel: %d\n", conf->chan);
	printf("\tBand: %s\n", band_to_str(conf->band));
	printf("\tShort Preamble: %d\n", conf->short_preamble);
	printf("\tNumber of Retries: %d\n", conf->num_retries);
	printf("\tThroughput Mode: %s\n", tput_mode_str[conf->tput_mode]);
	printf("\tRate: %s\n", rate_str[conf->rate]);
	printf("\tHE GI: %d\n", conf->he_gi);
	printf("\tHE LTF: %d\n", conf->he_ltf);

	if (start) {
		if (nrf_wifi_off_raw_tx_start(conf)) {
			printf("Failed to start offloaded raw tx\n");
			return -1;
		}
	} else if (nrf_wifi_off_raw_tx_conf_update(conf)) {
		printf("Failed to update offloaded raw tx configuration\n");
		return -1;
	}

	k_sleep(K_SECONDS(30));

	memset(&stats, 0, sizeof(stats));
	if (nrf_wifi_off_raw_tx_stats(&stats)) {
		printf("Failed to read the offloaded raw tx statistics\n");
	} else {
		printf("-----  Statistics -----\n");
		printf("\tPacket sent: %u\n", stats.off_raw_tx_pkt_sent);
	}

	return 0;
}

int main(void)
{
	struct nrf_wifi_off_raw_tx_conf conf;
	uint8_t *mac_addr = NULL;
	unsigned char *country_code = NULL;
	const struct beacon_phase phases[] = {
		{
			.ssid = "nRF_wifi_off_raw_tx_1",
			.cap_info = 0x431,
			.supp_rates = bcn_supp_rates,
			.supp_rates_len = sizeof(bcn_supp_rates),
			.extra_fields = bcn_extra_fields,
			.extra_fields_len = sizeof(bcn_extra_fields),
			.tx_pwr = 15,
			.chan = 1,
			.band = set_band(),
			.rate = RATE_54M,
		},
		{
			.ssid = "nRF_wifi_off_raw_tx_2",
			.cap_info = 0x431,
			.supp_rates = bcn_supp_rates,
			.supp_rates_len = sizeof(bcn_supp_rates),
			.extra_fields = bcn_extra_fields,
			.extra_fields_len = sizeof(bcn_extra_fields),
			.tx_pwr = 11,
			.chan = 36,
			.band = NRF_WIFI_OFF_RAW_TX_BAND_5GHZ,
			.rate = RATE_12M,
		},
#ifdef CONFIG_SAMPLE_OFFLOADED_RAW_TX_6GHZ
		{
			.ssid = "nRF_wifi_off_raw_tx_3",
			.cap_info = 0x0001,
			.supp_rates = bcn_supp_rates_6ghz,
			.supp_rates_len = sizeof(bcn_supp_rates_6ghz),
			.extra_fields = bcn_extra_fields_6ghz,
			.extra_fields_len = sizeof(bcn_extra_fields_6ghz),
			.tx_pwr = 11,
			.chan = 5,
			.band = NRF_WIFI_OFF_RAW_TX_BAND_6GHZ,
			.rate = RATE_12M,
		},
#endif /* CONFIG_SAMPLE_OFFLOADED_RAW_TX_6GHZ */
	};

	printf("----- Initializing nRF wifi offloaded raw tx -----\n");

#ifdef CONFIG_SAMPLE_OFFLOADED_RAW_TX_GENERATE_MAC_ADDRESS
	mac_addr = malloc(6);
	if (!mac_addr) {
		printf("Failed to allocate memory for mac_addr\n");
		return -ENOMEM;
	}
	sys_rand_get(mac_addr, 6);
	mac_addr[0] = (mac_addr[0] & UNICAST_MASK) | LOCAL_BIT;
#endif /* CONFIG_SAMPLE_OFFLOADED_RAW_TX_GENERATE_MAC_ADDRESS */

	country_code = (unsigned char *)malloc(3 * sizeof(unsigned char));
	if (!country_code) {
		printf("Failed to allocate memory for country_code\n");
		return -ENOMEM;
	}

	strncpy((char *)country_code, "US", NRF_WIFI_COUNTRY_CODE_LEN + 1);
	if (nrf_wifi_off_raw_tx_init(mac_addr, country_code)) {
		printf("Failed to initialize nRF wifi offloaded raw tx\n");
		free(country_code);
		if (mac_addr) {
			free(mac_addr);
		}
		return -EIO;
	}

	memset(&conf, 0, sizeof(conf));
	conf.period_us = CONFIG_SAMPLE_OFFLOADED_RAW_TX_BEACON_INTERVAL * USEC_PER_MSEC;
	conf.short_preamble = false;
	conf.num_retries = 10;
	conf.tput_mode = TPUT_MODE_LEGACY;
	conf.he_gi = 1;
	conf.he_ltf = 1;

	if (run_beacon_phase(&conf, &phases[0], true)) {
		goto out;
	}

	for (int i = 1; i < ARRAY_SIZE(phases); i++) {
		if (run_beacon_phase(&conf, &phases[i], false)) {
			break;
		}
	}

	printf("----- Stopping transmission -----\n");
	nrf_wifi_off_raw_tx_stop();

out:
	printf("----- Deinitializing nRF wifi offloaded raw tx -----\n");
	nrf_wifi_off_raw_tx_deinit();

	free(country_code);
	if (mac_addr) {
		free(mac_addr);
	}

	return 0;
}
