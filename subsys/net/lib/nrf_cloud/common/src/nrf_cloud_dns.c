/*
 * Copyright (c) 2024 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/* Internal net lib utils for nrf_cloud. */

#include <stdlib.h>
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/net/socket_ncs.h>
#if defined(CONFIG_NRF_MODEM_LIB)
#include <nrf_modem_at.h>
#endif

#include "nrf_cloud_dns.h"

LOG_MODULE_REGISTER(nrf_cloud_dns, CONFIG_NRF_CLOUD_LOG_LEVEL);

int nrf_cloud_pdn_id_get(uint8_t cid)
{
	/* The default PDN always has PDN ID 0. */
	if (cid == 0) {
		return 0;
	}

#if defined(CONFIG_NRF_MODEM_LIB)
	char req[sizeof("AT%XGETPDNID=255")];
	uint16_t pdn_id;
	int err;

	snprintf(req, sizeof(req), "AT%%XGETPDNID=%u", cid);

	err = nrf_modem_at_scanf(req, "%%XGETPDNID: %hu", &pdn_id);

	if (err != 1) {
		LOG_ERR("Failed to read PDN ID for CID %u: %d", cid, err);
		return err >= 0 ? -ENOEXEC : err;
	}
	if (pdn_id > UINT8_MAX) {
		LOG_ERR("PDN ID %u invalid for CID %u", pdn_id, cid);
		return -ERANGE;
	}

	return (int)pdn_id;
#else
	return -ENOTSUP;
#endif
}

static int nrf_cloud_try_addresses(const char *const host_name, uint16_t port, uint8_t pdn_id,
				   struct zsock_addrinfo *hints,
				   nrf_cloud_connect_host_cb connect_cb, void *user_data)
{
	int err = 0;
	struct zsock_addrinfo *info;
	struct zsock_addrinfo *result;
	struct zsock_addrinfo dns_hints = *hints;
	char pdnserv[sizeof("255")];
	const char *service = NULL;

	if (pdn_id != 0) {
		dns_hints.ai_flags |= AI_PDNSERV;
		snprintk(pdnserv, sizeof(pdnserv), "%u", pdn_id);
		service = pdnserv;
	}

	err = zsock_getaddrinfo(host_name, service, &dns_hints, &info);
	if (err) {
		LOG_DBG("getaddrinfo for %s, port: %d failed: %d, errno: %d", host_name, port, err,
			errno);
		return -EADDRNOTAVAIL;
	}

	/* Hold copy of original result so that we can free it later. */
	result = info;

	/* Try to connect with whatever IP addresses we get.
	 * Stop and return the socket if one succeeds.
	 */
	for (; info != NULL; info = info->ai_next) {
		char ip[INET6_ADDRSTRLEN] = {0};
		struct sockaddr *const sa = info->ai_addr;

		switch (sa->sa_family) {
		case AF_INET6:
			((struct sockaddr_in6 *)sa)->sin6_port = htons(port);
			break;
		case AF_INET:
			((struct sockaddr_in *)sa)->sin_port = htons(port);
			break;
		}

		zsock_inet_ntop(sa->sa_family, (void *)&((struct sockaddr_in *)sa)->sin_addr, ip,
				sizeof(ip));

		LOG_DBG("Trying IP address and port for server %s: %s, port: %d", host_name, ip,
			port);

		/* The try_socket callback will attempt to create a socket, and either return that,
		 * or a negative error code.
		 */
		int sock = connect_cb(sa, user_data);

		if (sock < 0) {
			LOG_DBG("Failed to connect to IP address %s. Error: %d", ip, sock);
			continue;
		}

		/* Pass the socket back to the initial caller, if creating/connecting it was
		 * successful.
		 */
		zsock_freeaddrinfo(result);
		return sock;
	}

	zsock_freeaddrinfo(result);
	return -ECONNREFUSED;
}

int nrf_cloud_connect_host(const char *hostname, uint16_t port, uint8_t pdn_id,
			   struct zsock_addrinfo *hints,
			   nrf_cloud_connect_host_cb connect_cb, void *user_data)
{
	int sock;

	if (hints == NULL) {
		return -EINVAL;
	}

	LOG_DBG("Connecting to nRF Cloud");

#if defined(CONFIG_NRF_CLOUD_STATIC_IPV4)
	static struct sockaddr_in static_addr;
	uint16_t static_port = CONFIG_NRF_CLOUD_PORT;

	LOG_DBG("Trying static IPv4 address: %s, port: %d", CONFIG_NRF_CLOUD_STATIC_IPV4_ADDR,
		port);

	zsock_inet_pton(AF_INET, CONFIG_NRF_CLOUD_STATIC_IPV4_ADDR, &(static_addr.sin_addr));
	static_addr.sin_family = AF_INET;
	static_addr.sin_port = htons(static_port);

	sock = connect_cb((struct sockaddr *)&static_addr, user_data);

	if (sock >= 0) {
		goto out;
	}

	LOG_DBG("Failed to connect to static IP address %s", CONFIG_NRF_CLOUD_STATIC_IPV4_ADDR);

	/* Do not fall back to DNS if static IP address is set. */
	goto out;
#endif

	/* Query IPv6 first, then IPv4. This is necessary because some socket backends do not
	 * return all available IP addresses, so if we just use AF_UNSPEC, we might get only an
	 * IPv6 address, even if both IPv4 and IPv6 are available.
	 */

#if defined(CONFIG_NET_IPV6)
	LOG_DBG("Trying IPv6 addresses for %s", hostname);

	hints->ai_family = AF_INET6;
	sock = nrf_cloud_try_addresses(hostname, port, pdn_id, hints, connect_cb, user_data);

	if (sock >= 0) {
		goto out;
	}

#endif /* defined (CONFIG_NET_IPV6) */

#if defined(CONFIG_NET_IPV4) && !defined(CONFIG_NRF_CLOUD_IPV6)
	LOG_DBG("Trying IPv4 addresses for %s", hostname);

	hints->ai_family = AF_INET;
	sock = nrf_cloud_try_addresses(hostname, port, pdn_id, hints, connect_cb, user_data);

	if (sock >= 0) {
		goto out;
	}

#endif /* defined (CONFIG_NET_IPV4) */

out:
	if (sock < 0) {
		LOG_DBG("Cannot connect to nRF Cloud host: %s, error: %d", hostname, sock);
		return -ECONNREFUSED;
	}

	LOG_DBG("Connected to nRF Cloud host: %s. Socket ID: %d", hostname, sock);
	return sock;
}
