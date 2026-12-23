/*
 * WPA3-SAE implementation using PSA APIs
 * Copyright (c) 2025 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 *
 * This implementation provides a drop-in replacement for the original SAE
 * implementation using PSA PAKE APIs, for both the station (sme.c) and the
 * SoftAP (hostapd) side. It supports:
 * - Group 19 (NIST P-256) only
 * - H2E (Hash-to-Element) support
 * - HNP (Hash-and-Password) support
 * - No GDH (Group-Dependent Hash) support, so no SAE-EXT-KEY AKMs
 * - No SAE-PK
 * - Exact same API as original SAE implementation
 */

#include "includes.h"
#include "common.h"
#include "common/defs.h"
#include "common/wpa_common.h"
#include "utils/const_time.h"
#include "crypto/crypto.h"
#include "crypto/sha256.h"
#include "ieee802_11_defs.h"
#include "sae.h"

#include "psa/crypto.h"
#include "psa/crypto_extra.h"
#include "mbedtls/md.h"
#include <stddef.h>
#include <string.h>

/* SAE commit: wire = [group(2)][scalar(32)][element(64)]; PSA/Oberon = [scalar][element] */
#define WPA3_PSA_SAE_GROUP_LEN       2
#define WPA3_PSA_SAE_COMMIT_PSA_LEN  96
#define WPA3_PSA_SAE_COMMIT_WIRE_LEN (WPA3_PSA_SAE_GROUP_LEN + WPA3_PSA_SAE_COMMIT_PSA_LEN)
/* SAE confirm: [send-confirm(2)][confirm(32)] */
#define WPA3_PSA_SAE_CONFIRM_LEN     (2 + SHA256_MAC_LEN)
#define WPA3_PSA_SAE_GROUP_19        19
#define WPA3_PSA_MAX_PT_PASSWORD_MAP 8
/* Password Identifier element length octet also covers the Element ID Extension */
#define WPA3_PSA_MAX_PW_ID_LEN       254

/* Password storage for PT-based operations */
struct wpa3_psa_pt_password {
	const struct sae_pt *pt;
	u8 password[256];
	size_t password_len;
	u8 ssid[32];
	size_t ssid_len;
	char *pw_id;
	size_t pw_id_len;
};

static struct wpa3_psa_pt_password pt_password_map[WPA3_PSA_MAX_PT_PASSWORD_MAP];
static int pt_password_map_count;

/* Password key import parameters */
struct wpa3_psa_key_params {
	const u8 *password;
	size_t password_len;
	const u8 *ssid;
	size_t ssid_len;
	const char *pw_id;
	size_t pw_id_len;
	bool h2e;
};

/* Internal PSA operation context */
struct wpa3_psa_operation {
	/*
	 * sme.c and hostapd (src/ap/ieee802_11.c) dereference sae->tmp as
	 * struct sae_temporary_data, so sae->tmp points at this member.
	 */
	struct sae_temporary_data tmp;
	psa_pake_operation_t pake_op;
	psa_key_id_t password_key;
	psa_algorithm_t pake_alg;
	u8 own_addr[ETH_ALEN];
	u8 peer_addr[ETH_ALEN];
	/* Own commit-scalar and COMMIT-ELEMENT, PSA layout */
	u8 local_commit[WPA3_PSA_SAE_COMMIT_PSA_LEN];
	size_t local_commit_len;
	/* Peer commit-scalar and PEER-COMMIT-ELEMENT, PSA layout */
	u8 peer_commit[WPA3_PSA_SAE_COMMIT_PSA_LEN];
	bool peer_commit_valid;
	/* The PAKE took peer_commit, it cannot take another one */
	bool peer_commit_consumed;
	u8 own_confirm[WPA3_PSA_SAE_CONFIRM_LEN];
	size_t own_confirm_len;
	u8 pmk[SAE_PMK_LEN_MAX];
	size_t pmk_len;
	u8 pmkid[SAE_PMKID_LEN];
};

BUILD_ASSERT(offsetof(struct wpa3_psa_operation, tmp) == 0,
	     "sae->tmp must point at the start of struct wpa3_psa_operation");

/*
 * One SAE context is allocated as a single chunk per peer. It is mostly the
 * embedded psa_pake_operation_t, which a PSA driver change can grow without
 * touching this file, so fail the build rather than fail to connect.
 */
#if CONFIG_HEAP_MEM_POOL_ADD_SIZE_WPA3_PSA > 0
BUILD_ASSERT(sizeof(struct wpa3_psa_operation) <=
	     CONFIG_HEAP_MEM_POOL_ADD_SIZE_WPA3_PSA,
	     "CONFIG_HEAP_MEM_POOL_ADD_SIZE_WPA3_PSA is too small to hold "
	     "struct wpa3_psa_operation");
#endif

static int wpa3_psa_import_password(struct wpa3_psa_operation *op,
				    const struct wpa3_psa_key_params *params);
static int wpa3_psa_start_exchange(struct wpa3_psa_operation *op);
static int wpa3_psa_derive_keys(struct wpa3_psa_operation *op);
static struct sae_pt *wpa3_psa_derive_pt_group(int group, const u8 *ssid, size_t ssid_len,
					       const u8 *password, size_t password_len,
					       const u8 *identifier, size_t identifier_len);

static struct wpa3_psa_operation *get_psa_op(struct sae_data *sae)
{
	if (!sae || !sae->tmp) {
		return NULL;
	}

	return (struct wpa3_psa_operation *)sae->tmp;
}

static struct wpa3_psa_operation *alloc_psa_op(struct sae_data *sae)
{
	struct wpa3_psa_operation *op;

	op = os_zalloc(sizeof(*op));
	if (!op) {
		wpa_printf(MSG_ERROR, "WPA3-PSA: Failed to allocate SAE context");
		return NULL;
	}

	op->pake_op = psa_pake_operation_init();
	op->password_key = PSA_KEY_ID_NULL;
	sae->tmp = &op->tmp;

	return op;
}

/* Drop the PAKE state of the current exchange, keeping the password key */
static void wpa3_psa_reset_exchange(struct wpa3_psa_operation *op)
{
	psa_pake_abort(&op->pake_op);
	op->pake_op = psa_pake_operation_init();
	op->local_commit_len = 0;
	op->peer_commit_valid = false;
	op->peer_commit_consumed = false;
	op->own_confirm_len = 0;
	op->pmk_len = 0;
	forced_memzero(op->pmk, sizeof(op->pmk));
}

static void wpa3_psa_destroy_password(struct wpa3_psa_operation *op)
{
	if (op->password_key != PSA_KEY_ID_NULL) {
		psa_destroy_key(op->password_key);
		op->password_key = PSA_KEY_ID_NULL;
	}
}

/**
 * sae_set_group - Set SAE group (exact same API as original)
 * @sae: SAE data
 * @group: DH group
 *
 * Returns: 0 on success, -1 on failure
 */
int sae_set_group(struct sae_data *sae, int group)
{
	if (!sae) {
		return -1;
	}

	if (group != WPA3_PSA_SAE_GROUP_19) {
		wpa_printf(MSG_DEBUG, "WPA3-PSA: Only group 19 (NIST P-256) is supported, got %d",
			   group);
		return -1;
	}

	sae_clear_data(sae);
	if (!alloc_psa_op(sae)) {
		return -1;
	}

	sae->group = group;
	return 0;
}

/**
 * sae_clear_temp_data - Clear temporary SAE data (exact same API as original)
 * @sae: SAE data
 */
void sae_clear_temp_data(struct sae_data *sae)
{
	struct wpa3_psa_operation *op = get_psa_op(sae);
	struct sae_temporary_data *tmp;

	if (!op) {
		return;
	}

	wpa3_psa_reset_exchange(op);
	wpa3_psa_destroy_password(op);

	tmp = &op->tmp;
	wpabuf_free(tmp->anti_clogging_token);
	wpabuf_free(tmp->own_rejected_groups);
	wpabuf_free(tmp->peer_rejected_groups);
	os_free(tmp->pw_id);
	os_free(tmp->parsed_pw_id);
	os_free(tmp->dec_pw_id);

	bin_clear_free(op, sizeof(*op));
	sae->tmp = NULL;
}

/**
 * sae_clear_data - Clear all SAE data (exact same API as original)
 * @sae: SAE data
 */
void sae_clear_data(struct sae_data *sae)
{
	unsigned int no_pw_id;

	if (!sae) {
		return;
	}

	sae_clear_temp_data(sae);

	/* Never allocated on the PSA path, the peer scalar lives in the PAKE */
	sae->peer_commit_scalar = NULL;
	sae->peer_commit_scalar_accepted = NULL;

	no_pw_id = sae->no_pw_id;
	os_memset(sae, 0, sizeof(*sae));
	sae->no_pw_id = no_pw_id;
}

static struct wpa3_psa_operation *get_or_alloc_psa_op(struct sae_data *sae)
{
	struct wpa3_psa_operation *op = get_psa_op(sae);

	if (op) {
		return op;
	}

	op = alloc_psa_op(sae);
	if (op && !sae->group) {
		sae->group = WPA3_PSA_SAE_GROUP_19;
	}

	return op;
}

static int wpa3_psa_prepare(struct sae_data *sae, const u8 *addr1, const u8 *addr2,
			    const struct wpa3_psa_key_params *params)
{
	struct wpa3_psa_operation *op;
	bool peer_valid;

	op = get_or_alloc_psa_op(sae);
	if (!op) {
		return -1;
	}

	/*
	 * hostapd parses the peer commit before preparing its own one, so a
	 * buffered peer commit has to survive the restart below.
	 */
	peer_valid = op->peer_commit_valid && !op->peer_commit_consumed;

	os_memcpy(op->own_addr, addr1, ETH_ALEN);
	os_memcpy(op->peer_addr, addr2, ETH_ALEN);

	if (wpa3_psa_import_password(op, params) < 0 || wpa3_psa_start_exchange(op) < 0) {
		return -1;
	}

	op->peer_commit_valid = peer_valid;
	return 0;
}

/**
 * sae_prepare_commit - Prepare SAE commit message (exact same API as original)
 * @addr1: First MAC address (typically own address)
 * @addr2: Second MAC address (typically peer address)
 * @password: Password for SAE
 * @password_len: Length of password
 * @sae: SAE data
 *
 * Returns: 0 on success, -1 on failure
 */
int sae_prepare_commit(const u8 *addr1, const u8 *addr2, const u8 *password, size_t password_len,
		       struct sae_data *sae)
{
	struct wpa3_psa_key_params params = {
		.password = password,
		.password_len = password_len,
	};

	if (!sae || !addr1 || !addr2 || !password) {
		wpa_printf(MSG_ERROR, "WPA3-PSA: sae_prepare_commit - invalid parameters");
		return -1;
	}

	sae->h2e = 0;
	sae->pk = 0;

	return wpa3_psa_prepare(sae, addr1, addr2, &params);
}

/**
 * sae_prepare_commit_pt - Prepare SAE commit message with PT (exact same API as original)
 * @sae: SAE data
 * @pt: SAE PT data
 * @addr1: First MAC address
 * @addr2: Second MAC address
 * @rejected_groups: Rejected groups
 * @pk: SAE PK data
 *
 * Returns: 0 on success, -1 on failure
 *
 * The PSA PT is a key derived from the password, so the password, SSID and
 * identifier stored by sae_derive_pt() are looked up for @pt.
 */
int sae_prepare_commit_pt(struct sae_data *sae, const struct sae_pt *pt, const u8 *addr1,
			  const u8 *addr2, int *rejected_groups, const struct sae_pk *pk)
{
	const struct wpa3_psa_pt_password *pt_entry = NULL;
	struct wpa3_psa_key_params params;
	struct sae_temporary_data *tmp;
	int i;

	if (!sae || !pt || !addr1 || !addr2) {
		wpa_printf(MSG_DEBUG, "WPA3-PSA: Invalid parameters for PT commit");
		return -1;
	}

	if (pk) {
		wpa_printf(MSG_DEBUG, "WPA3-PSA: SAE-PK is not supported");
		return -1;
	}

	for (i = 0; i < pt_password_map_count; i++) {
		if (pt_password_map[i].pt == pt && pt_password_map[i].password_len > 0) {
			pt_entry = &pt_password_map[i];
			break;
		}
	}

	if (!pt_entry) {
		wpa_printf(MSG_ERROR,
			   "WPA3-PSA: No password stored for PT, it should be set by "
			   "sae_derive_pt()");
		return -1;
	}

	params = (struct wpa3_psa_key_params) {
		.password = pt_entry->password,
		.password_len = pt_entry->password_len,
		.ssid = pt_entry->ssid,
		.ssid_len = pt_entry->ssid_len,
		.pw_id = pt_entry->pw_id,
		.pw_id_len = pt_entry->pw_id_len,
		.h2e = true,
	};

	/* So that the commit status code and peer H2E checks match */
	sae->h2e = 1;
	sae->pk = 0;

	if (wpa3_psa_prepare(sae, addr1, addr2, &params) < 0) {
		return -1;
	}

	tmp = sae->tmp;
	wpabuf_free(tmp->own_rejected_groups);
	tmp->own_rejected_groups = NULL;
	if (rejected_groups) {
		int count = int_array_len(rejected_groups);

		tmp->own_rejected_groups = wpabuf_alloc(count * 2);
		if (!tmp->own_rejected_groups) {
			return -1;
		}
		for (i = 0; i < count; i++) {
			wpabuf_put_le16(tmp->own_rejected_groups, rejected_groups[i]);
		}
	}

	return 0;
}

/**
 * sae_write_commit - Write SAE commit message to buffer (exact same API as original)
 * @sae: SAE data
 * @buf: Buffer to write commit message
 * @token: Token
 * @identifier: Identifier
 * @identifier_len: Identifier length
 *
 * Returns: 0 on success, -1 on failure
 */
int sae_write_commit(struct sae_data *sae, struct wpabuf *buf, const struct wpabuf *token,
		     const u8 *identifier, size_t identifier_len)
{
	struct wpa3_psa_operation *op = get_psa_op(sae);

	if (!op || op->local_commit_len != WPA3_PSA_SAE_COMMIT_PSA_LEN) {
		wpa_printf(MSG_DEBUG, "WPA3-PSA: No own commit to write");
		return -1;
	}

	/*
	 * IEEE Std 802.11-2020 requires H2E whenever a password identifier is
	 * used; only the H2E PT derivation takes the identifier into account.
	 */
	if (identifier && !sae->h2e) {
		wpa_printf(MSG_ERROR,
			   "WPA3-PSA: SAE Password Identifier requires H2E (identifier=%.*s)",
			   (int)identifier_len, identifier);
		return -1;
	}

	/* Field order follows IEEE 802.11 SAE commit and upstream sae_write_commit() */
	wpabuf_put_le16(buf, sae->group);
	if (!sae->h2e && token) {
		wpabuf_put_buf(buf, token);
		wpa_hexdump_buf(MSG_DEBUG, "WPA3-PSA: Anti-clogging token", token);
	}
	wpabuf_put_data(buf, op->local_commit, op->local_commit_len);

	if (identifier) {
		wpabuf_put_u8(buf, WLAN_EID_EXTENSION);
		wpabuf_put_u8(buf, 1 + identifier_len);
		wpabuf_put_u8(buf, WLAN_EID_EXT_PASSWORD_IDENTIFIER);
		wpabuf_put_data(buf, identifier, identifier_len);
		wpa_printf(MSG_DEBUG, "WPA3-PSA: own Password Identifier: %.*s",
			   (int)identifier_len, identifier);
	}

	if (sae->h2e && op->tmp.own_rejected_groups) {
		wpabuf_put_u8(buf, WLAN_EID_EXTENSION);
		wpabuf_put_u8(buf, 1 + wpabuf_len(op->tmp.own_rejected_groups));
		wpabuf_put_u8(buf, WLAN_EID_EXT_REJECTED_GROUPS);
		wpabuf_put_buf(buf, op->tmp.own_rejected_groups);
	}

	if (sae->h2e && token) {
		wpabuf_put_u8(buf, WLAN_EID_EXTENSION);
		wpabuf_put_u8(buf, 1 + wpabuf_len(token));
		wpabuf_put_u8(buf, WLAN_EID_EXT_ANTI_CLOGGING_TOKEN);
		wpabuf_put_buf(buf, token);
		wpa_hexdump_buf(MSG_DEBUG, "WPA3-PSA: Anti-clogging token (in container)", token);
	}

	return 0;
}

static bool is_ext_elem(const u8 *pos, const u8 *end, u8 ext_id, u8 min_len)
{
	return end - pos >= 3 && pos[0] == WLAN_EID_EXTENSION && pos[1] >= min_len &&
	       end - pos - 2 >= pos[1] && pos[2] == ext_id;
}

static u16 wpa3_psa_parse_password_identifier(struct sae_data *sae, bool h2e, const u8 **pos,
					      const u8 *end)
{
	struct sae_temporary_data *tmp = sae->tmp;
	const u8 *epos = *pos;
	u8 len;

	if (!is_ext_elem(epos, end, WLAN_EID_EXT_PASSWORD_IDENTIFIER, 1)) {
		if (tmp->pw_id) {
			wpa_printf(MSG_DEBUG,
				   "WPA3-PSA: No Password Identifier included, but expected one");
			return WLAN_STATUS_UNKNOWN_PASSWORD_IDENTIFIER;
		}
		os_free(tmp->parsed_pw_id);
		tmp->parsed_pw_id = NULL;
		tmp->parsed_pw_id_len = 0;
		return WLAN_STATUS_SUCCESS;
	}

	len = epos[1] - 1;
	epos += 3;

	if (!h2e || sae->no_pw_id) {
		wpa_printf(MSG_DEBUG, "WPA3-PSA: Unexpected Password Identifier (h2e=%d)", h2e);
		return WLAN_STATUS_UNKNOWN_PASSWORD_IDENTIFIER;
	}

	if (tmp->pw_id && (len != tmp->pw_id_len || os_memcmp(tmp->pw_id, epos, len) != 0)) {
		wpa_printf(MSG_DEBUG,
			   "WPA3-PSA: Password Identifier does not match the expected one");
		return WLAN_STATUS_UNKNOWN_PASSWORD_IDENTIFIER;
	}

	os_free(tmp->parsed_pw_id);
	tmp->parsed_pw_id = os_malloc(len + 1);
	if (!tmp->parsed_pw_id) {
		tmp->parsed_pw_id_len = 0;
		return WLAN_STATUS_UNSPECIFIED_FAILURE;
	}
	os_memcpy(tmp->parsed_pw_id, epos, len);
	tmp->parsed_pw_id[len] = '\0';
	tmp->parsed_pw_id_len = len;
	wpa_hexdump_ascii(MSG_DEBUG, "WPA3-PSA: Received Password Identifier", epos, len);

	*pos = epos + len;
	return WLAN_STATUS_SUCCESS;
}

static u16 wpa3_psa_parse_rejected_groups(struct sae_data *sae, const u8 **pos, const u8 *end)
{
	struct sae_temporary_data *tmp = sae->tmp;
	const u8 *epos = *pos;
	u8 len;

	wpabuf_free(tmp->peer_rejected_groups);
	tmp->peer_rejected_groups = NULL;

	if (!is_ext_elem(epos, end, WLAN_EID_EXT_REJECTED_GROUPS, 2)) {
		return WLAN_STATUS_SUCCESS;
	}

	len = epos[1] - 1;
	epos += 3;
	if (len & 1) {
		wpa_printf(MSG_DEBUG, "WPA3-PSA: Invalid Rejected Groups element length %u", len);
		return WLAN_STATUS_UNSPECIFIED_FAILURE;
	}

	tmp->peer_rejected_groups = wpabuf_alloc_copy(epos, len);
	if (!tmp->peer_rejected_groups) {
		return WLAN_STATUS_UNSPECIFIED_FAILURE;
	}

	*pos = epos + len;
	return WLAN_STATUS_SUCCESS;
}

static u16 wpa3_psa_parse_akm_suite_selector(struct sae_data *sae, const u8 **pos,
					     const u8 *end)
{
	const u8 *epos = *pos;

	if (!is_ext_elem(epos, end, WLAN_EID_EXT_AKM_SUITE_SELECTOR, 1 + RSN_SELECTOR_LEN)) {
		return WLAN_STATUS_SUCCESS;
	}

	sae->peer_akm_suite_selector = RSN_SELECTOR_GET(epos + 3);
	*pos = epos + 2 + epos[1];

	return WLAN_STATUS_SUCCESS;
}

/**
 * sae_parse_commit - Parse a received commit message (exact same API as original)
 * @sae: SAE data
 * @data: Commit message data
 * @len: Length of commit message
 * @token: Returns the Anti-Clogging Token, if any
 * @token_len: Returns the Anti-Clogging Token length
 * @allowed_groups: Allowed groups, or NULL for any supported group
 * @h2e: Whether the peer uses H2E
 * @ie_offset: Returns the offset of the elements after the commit-element
 *
 * The peer commit is only buffered here, sae_process_commit() hands it to the
 * PAKE. hostapd parses the peer commit before preparing its own commit.
 *
 * Returns: WLAN_STATUS_SUCCESS, SAE_SILENTLY_DISCARD or a failure status code
 */
u16 sae_parse_commit(struct sae_data *sae, const u8 *data, size_t len, const u8 **token,
		     size_t *token_len, int *allowed_groups, int h2e, int *ie_offset)
{
	const u8 *pos = data, *end = data + len;
	struct wpa3_psa_operation *op;
	const u8 *scalar_elem;
	u16 res;

	if (token) {
		*token = NULL;
	}
	if (token_len) {
		*token_len = 0;
	}

	if (end - pos < WPA3_PSA_SAE_GROUP_LEN) {
		return WLAN_STATUS_UNSPECIFIED_FAILURE;
	}

	res = sae_group_allowed(sae, allowed_groups, WPA_GET_LE16(pos));
	if (res != WLAN_STATUS_SUCCESS) {
		return res;
	}
	pos += WPA3_PSA_SAE_GROUP_LEN;

	/* Without H2E an Anti-Clogging Token precedes the scalar */
	if (!h2e && end - pos > WPA3_PSA_SAE_COMMIT_PSA_LEN) {
		size_t tlen = end - pos - WPA3_PSA_SAE_COMMIT_PSA_LEN;

		if (tlen >= SHA256_MAC_LEN) {
			wpa_hexdump(MSG_DEBUG, "WPA3-PSA: Anti-Clogging Token", pos, tlen);
			if (token) {
				*token = pos;
			}
			if (token_len) {
				*token_len = tlen;
			}
			pos += tlen;
		}
	}

	if (end - pos < WPA3_PSA_SAE_COMMIT_PSA_LEN) {
		wpa_printf(MSG_DEBUG, "WPA3-PSA: Too short commit (%zu bytes)", len);
		return WLAN_STATUS_UNSPECIFIED_FAILURE;
	}
	scalar_elem = pos;
	pos += WPA3_PSA_SAE_COMMIT_PSA_LEN;

	if (ie_offset) {
		*ie_offset = pos - data;
	}

	res = wpa3_psa_parse_password_identifier(sae, h2e, &pos, end);
	if (res != WLAN_STATUS_SUCCESS) {
		return res;
	}

	if (h2e) {
		res = wpa3_psa_parse_rejected_groups(sae, &pos, end);
		if (res != WLAN_STATUS_SUCCESS) {
			return res;
		}

		if (is_ext_elem(pos, end, WLAN_EID_EXT_ANTI_CLOGGING_TOKEN, 1)) {
			wpa_hexdump(MSG_DEBUG, "WPA3-PSA: Anti-Clogging Token (in container)",
				    pos + 3, pos[1] - 1);
			if (token) {
				*token = pos + 3;
			}
			if (token_len) {
				*token_len = pos[1] - 1;
			}
		}
	} else {
		wpabuf_free(sae->tmp->peer_rejected_groups);
		sae->tmp->peer_rejected_groups = NULL;
	}

	res = wpa3_psa_parse_akm_suite_selector(sae, &pos, end);
	if (res != WLAN_STATUS_SUCCESS) {
		return res;
	}

	if (sae->peer_akm_suite_selector == RSN_AUTH_KEY_MGMT_SAE_EXT_KEY ||
	    sae->peer_akm_suite_selector == RSN_AUTH_KEY_MGMT_FT_SAE_EXT_KEY ||
	    wpa_key_mgmt_sae_ext_key(sae->akmp)) {
		wpa_printf(MSG_DEBUG, "WPA3-PSA: SAE-EXT-KEY is not supported");
		return WLAN_STATUS_UNSPECIFIED_FAILURE;
	}

	op = get_psa_op(sae);

	/*
	 * A peer commit carrying our own scalar and element is a reflection
	 * attack. Discard it before it reaches PSA, which would otherwise
	 * accept it and derive a confirm.
	 */
	if (op->local_commit_len == WPA3_PSA_SAE_COMMIT_PSA_LEN &&
	    os_memcmp(scalar_elem, op->local_commit, WPA3_PSA_SAE_COMMIT_PSA_LEN) == 0) {
		wpa_printf(MSG_DEBUG, "WPA3-PSA: Peer commit reflects own commit, discarding");
		return SAE_SILENTLY_DISCARD;
	}

	if (op->peer_commit_consumed) {
		if (os_memcmp(scalar_elem, op->peer_commit, WPA3_PSA_SAE_COMMIT_PSA_LEN) == 0) {
			/* Retransmission of the commit the PAKE already took */
			return WLAN_STATUS_SUCCESS;
		}

		/*
		 * hostapd reuses the PWE when a peer restarts with the same
		 * group and then resends its commit without preparing a new
		 * one. A PSA PAKE takes one peer commit only, so start over with
		 * a fresh own commit that hostapd then writes.
		 */
		wpa_printf(MSG_DEBUG, "WPA3-PSA: New peer commit, restarting the exchange");
		if (wpa3_psa_start_exchange(op) < 0) {
			return WLAN_STATUS_UNSPECIFIED_FAILURE;
		}
	}

	os_memcpy(op->peer_commit, scalar_elem, WPA3_PSA_SAE_COMMIT_PSA_LEN);
	op->peer_commit_valid = true;

	return WLAN_STATUS_SUCCESS;
}

/**
 * sae_process_commit - Process SAE commit (exact same API as original)
 * @sae: SAE data
 *
 * Feeds the peer commit buffered by sae_parse_commit() to the PAKE and derives
 * the own confirm. Both the own commit and the peer commit must be available.
 *
 * Returns: 0 on success, -1 on failure
 */
int sae_process_commit(struct sae_data *sae)
{
	static const u8 send_confirm_counter[2] = {0x01, 0x00};
	struct wpa3_psa_operation *op = get_psa_op(sae);
	psa_status_t status;

	if (!op || op->local_commit_len != WPA3_PSA_SAE_COMMIT_PSA_LEN || !op->peer_commit_valid) {
		wpa_printf(MSG_DEBUG, "WPA3-PSA: Own or peer commit missing");
		return -1;
	}

	if (op->peer_commit_consumed) {
		return 0;
	}

	if (os_memcmp(op->peer_commit, op->local_commit, WPA3_PSA_SAE_COMMIT_PSA_LEN) == 0) {
		wpa_printf(MSG_DEBUG, "WPA3-PSA: Peer commit reflects own commit");
		return -1;
	}

	wpa_hexdump(MSG_DEBUG, "WPA3-PSA: Peer commit for PSA", op->peer_commit,
		    WPA3_PSA_SAE_COMMIT_PSA_LEN);
	status = psa_pake_input(&op->pake_op, PSA_PAKE_STEP_COMMIT, op->peer_commit,
				WPA3_PSA_SAE_COMMIT_PSA_LEN);
	if (status != PSA_SUCCESS) {
		wpa_printf(MSG_DEBUG, "WPA3-PSA: Invalid peer commit: %d", status);
		return -1;
	}
	op->peer_commit_consumed = true;

	/* The send-confirm counter must be set before the confirm is generated */
	status = psa_pake_input(&op->pake_op, PSA_PAKE_STEP_CONFIRM_COUNT, send_confirm_counter,
				sizeof(send_confirm_counter));
	if (status != PSA_SUCCESS) {
		wpa_printf(MSG_ERROR, "WPA3-PSA: Failed to set send_confirm counter: %d", status);
		return -1;
	}

	status = psa_pake_output(&op->pake_op, PSA_PAKE_STEP_CONFIRM, op->own_confirm,
				 sizeof(op->own_confirm), &op->own_confirm_len);
	if (status != PSA_SUCCESS) {
		wpa_printf(MSG_ERROR, "WPA3-PSA: Failed to derive confirm: %d", status);
		op->own_confirm_len = 0;
		return -1;
	}

	return 0;
}

/**
 * sae_write_confirm - Write SAE confirm message to buffer (exact same API as original)
 * @sae: SAE data
 * @buf: Buffer to write confirm message
 *
 * Returns: 0 on success, -1 on failure
 */
int sae_write_confirm(struct sae_data *sae, struct wpabuf *buf)
{
	struct wpa3_psa_operation *op = get_psa_op(sae);

	if (!op || op->own_confirm_len == 0) {
		return -1;
	}

	/* The PSA confirm output already starts with send-confirm */
	wpabuf_put_data(buf, op->own_confirm, op->own_confirm_len);

	return 0;
}

/**
 * sae_check_confirm - Check SAE confirm message (exact same API as original)
 * @sae: SAE data
 * @data: Confirm message data
 * @len: Length of confirm message
 * @ie_offset: IE offset
 *
 * Returns: 0 on success, -1 on failure
 */
int sae_check_confirm(struct sae_data *sae, const u8 *data, size_t len, int *ie_offset)
{
	struct wpa3_psa_operation *op = get_psa_op(sae);
	psa_status_t status;

	if (!op || !op->peer_commit_consumed) {
		wpa_printf(MSG_DEBUG, "WPA3-PSA: No processed commit to check confirm against");
		return -1;
	}

	if (len < WPA3_PSA_SAE_CONFIRM_LEN) {
		wpa_printf(MSG_DEBUG, "WPA3-PSA: Too short confirm (%zu bytes)", len);
		return -1;
	}

	status = psa_pake_input(&op->pake_op, PSA_PAKE_STEP_CONFIRM, data,
				WPA3_PSA_SAE_CONFIRM_LEN);
	if (status != PSA_SUCCESS) {
		wpa_printf(MSG_DEBUG, "WPA3-PSA: Confirm mismatch: %d", status);
		return -1;
	}

	if (wpa3_psa_derive_keys(op) < 0) {
		return -1;
	}

	os_memcpy(sae->pmk, op->pmk, op->pmk_len);
	sae->pmk_len = op->pmk_len;
	os_memcpy(sae->pmkid, op->pmkid, SAE_PMKID_LEN);

	if (ie_offset) {
		*ie_offset = WPA3_PSA_SAE_CONFIRM_LEN;
	}

	return 0;
}

/**
 * sae_group_allowed - Check if SAE group is allowed (exact same API as original)
 * @sae: SAE data
 * @allowed_groups: Allowed groups, or NULL for any supported group
 * @group: Group to check
 *
 * Selects @group if it differs from the current one, like the original.
 *
 * Returns: WLAN_STATUS_SUCCESS if allowed, failure status code otherwise
 */
u16 sae_group_allowed(struct sae_data *sae, int *allowed_groups, u16 group)
{
	if (allowed_groups) {
		int i;

		for (i = 0; allowed_groups[i] > 0; i++) {
			if (allowed_groups[i] == group) {
				break;
			}
		}
		if (allowed_groups[i] != group) {
			wpa_printf(MSG_DEBUG, "WPA3-PSA: Group %u not enabled in configuration",
				   group);
			return WLAN_STATUS_FINITE_CYCLIC_GROUP_NOT_SUPPORTED;
		}
	}

	if (sae->state == SAE_COMMITTED && group != sae->group) {
		wpa_printf(MSG_DEBUG, "WPA3-PSA: Do not allow group to be changed");
		return WLAN_STATUS_FINITE_CYCLIC_GROUP_NOT_SUPPORTED;
	}

	if ((group != sae->group || !sae->tmp) && sae_set_group(sae, group) < 0) {
		return WLAN_STATUS_FINITE_CYCLIC_GROUP_NOT_SUPPORTED;
	}

	return WLAN_STATUS_SUCCESS;
}

/**
 * sae_state_txt - Get SAE state text (exact same API as original)
 * @state: SAE state
 *
 * Returns: State text string
 */
const char *sae_state_txt(enum sae_state state)
{
	switch (state) {
	case SAE_NOTHING:
		return "Nothing";
	case SAE_COMMITTED:
		return "Committed";
	case SAE_CONFIRMED:
		return "Confirmed";
	case SAE_ACCEPTED:
		return "Accepted";
	}
	return "?";
}

/**
 * sae_derive_pt - Derive SAE PT (exact same API as original)
 * @groups: Groups array
 * @ssid: SSID
 * @ssid_len: SSID length
 * @password: Password
 * @password_len: Password length
 * @identifier: Identifier
 * @identifier_len: Identifier length
 *
 * Returns: SAE PT structure or NULL on failure
 */
struct sae_pt *sae_derive_pt(const int *groups, const u8 *ssid, size_t ssid_len,
			     const u8 *password, size_t password_len, const u8 *identifier,
			     size_t identifier_len)
{
	struct sae_pt *pt = NULL, *last = NULL, *tmp;
	int default_groups[] = {19, 0};
	int i;

	if (!groups) {
		groups = default_groups;
	}
	for (i = 0; groups[i] > 0; i++) {
		tmp = wpa3_psa_derive_pt_group(groups[i], ssid, ssid_len, password, password_len,
					       identifier, identifier_len);
		if (!tmp) {
			continue;
		}

		if (last) {
			last->next = tmp;
		} else {
			pt = tmp;
		}
		last = tmp;
	}

	return pt;
}

/**
 * sae_deinit_pt - Deinitialize SAE PT (exact same API as original)
 * @pt: SAE PT structure
 */
void sae_deinit_pt(struct sae_pt *pt)
{
	struct sae_pt *next;
	int i;

	while (pt) {
		next = pt->next;

		for (i = 0; i < pt_password_map_count; i++) {
			if (pt_password_map[i].pt == pt) {
				forced_memzero(pt_password_map[i].password,
					       sizeof(pt_password_map[i].password));
				os_memset(pt_password_map[i].ssid, 0,
					  sizeof(pt_password_map[i].ssid));
				os_free(pt_password_map[i].pw_id);
				pt_password_map[i].pw_id = NULL;
				pt_password_map[i].password_len = 0;
				pt_password_map[i].ssid_len = 0;
				pt_password_map[i].pw_id_len = 0;
				pt_password_map[i].pt = NULL;
			}
		}

		os_free(pt);
		pt = next;
	}
}

/**
 * sae_derive_pwe_from_pt_ecc - Derive PWE from PT for ECC (exact same API as original)
 * @pt: SAE PT structure
 * @addr1: First MAC address
 * @addr2: Second MAC address
 *
 * Returns: NULL, PSA PAKE derives the PWE internally
 */
struct crypto_ec_point *sae_derive_pwe_from_pt_ecc(const struct sae_pt *pt, const u8 *addr1,
						   const u8 *addr2)
{
	return NULL;
}

/**
 * sae_derive_pwe_from_pt_ffc - Derive PWE from PT for FFC (exact same API as original)
 * @pt: SAE PT structure
 * @addr1: First MAC address
 * @addr2: Second MAC address
 *
 * Returns: NULL, only ECC group 19 is supported
 */
struct crypto_bignum *sae_derive_pwe_from_pt_ffc(const struct sae_pt *pt, const u8 *addr1,
						 const u8 *addr2)
{
	return NULL;
}

/**
 * sae_ecc_prime_len_2_hash_len - Convert ECC prime length to hash length
 * @prime_len: Prime length
 *
 * Returns: Hash length, always SHA-256 as only group 19 is supported
 */
size_t sae_ecc_prime_len_2_hash_len(size_t prime_len)
{
	return SHA256_MAC_LEN;
}

/**
 * sae_ffc_prime_len_2_hash_len - Convert FFC prime length to hash length
 * @prime_len: Prime length
 *
 * Returns: Hash length, always SHA-256 as FFC groups are not supported
 */
size_t sae_ffc_prime_len_2_hash_len(size_t prime_len)
{
	return SHA256_MAC_LEN;
}

/**
 * sae_get_pmk - Get PMK from SAE data
 * @sae: SAE data
 * @pmk: Buffer for PMK
 * @pmk_len: Length of PMK buffer, updated with the PMK length
 *
 * Returns: 0 on success, -1 on failure
 */
int sae_get_pmk(struct sae_data *sae, u8 *pmk, size_t *pmk_len)
{
	struct wpa3_psa_operation *op = get_psa_op(sae);

	if (!op || !pmk || !pmk_len || *pmk_len < op->pmk_len) {
		return -1;
	}

	os_memcpy(pmk, op->pmk, op->pmk_len);
	*pmk_len = op->pmk_len;
	return 0;
}

/**
 * sae_get_pmkid - Get PMKID from SAE data
 * @sae: SAE data
 * @pmkid: Buffer for PMKID
 *
 * Returns: 0 on success, -1 on failure
 */
int sae_get_pmkid(struct sae_data *sae, u8 *pmkid)
{
	struct wpa3_psa_operation *op = get_psa_op(sae);

	if (!op || !pmkid) {
		return -1;
	}

	os_memcpy(pmkid, op->pmkid, SAE_PMKID_LEN);
	return 0;
}

/**
 * sae_get_kck - Get KCK from SAE data
 * @sae: SAE data
 * @kck: Buffer for KCK
 * @kck_len: Length of KCK buffer, updated with the KCK length
 *
 * The KCK stays inside the PSA PAKE, so this returns zeros of the right length.
 *
 * Returns: 0 on success, -1 on failure
 */
int sae_get_kck(struct sae_data *sae, u8 *kck, size_t *kck_len)
{
	if (!get_psa_op(sae) || !kck || !kck_len || *kck_len < SAE_KCK_LEN) {
		return -1;
	}

	os_memset(kck, 0, SAE_KCK_LEN);
	*kck_len = SAE_KCK_LEN;
	return 0;
}

/*
 * hostapd's sae_accept_sta() frees sae->peer_commit_scalar_accepted, but
 * crypto_mbedtls_alt.c only builds the bignum wrappers for internal SAE, DPP
 * and EAP-pwd. The PSA path never allocates SAE bignums, so a no-op is enough
 * when the real implementation is not linked in.
 */
__weak void crypto_bignum_deinit(struct crypto_bignum *n, int clear)
{
	ARG_UNUSED(n);
	ARG_UNUSED(clear);
}

/**
 * wpa3_psa_derive_pt_group - Derive PT for a specific group using PSA only
 * @group: SAE group number
 * @ssid: SSID
 * @ssid_len: SSID length
 * @password: Password
 * @password_len: Password length
 * @identifier: Password identifier
 * @identifier_len: Password identifier length
 *
 * Returns: SAE PT structure or NULL on failure
 */
static struct sae_pt *wpa3_psa_derive_pt_group(int group, const u8 *ssid, size_t ssid_len,
					       const u8 *password, size_t password_len,
					       const u8 *identifier, size_t identifier_len)
{
	size_t pw_id_len = identifier ? identifier_len : 0;
	char *pw_id = NULL;
	struct sae_pt *pt;
	int i;

	if (ssid_len > 32) {
		return NULL;
	}

	if (group != WPA3_PSA_SAE_GROUP_19) {
		wpa_printf(MSG_DEBUG,
			   "WPA3-PSA: Unsupported group %d for PT derivation (only group 19)",
			   group);
		return NULL;
	}

	if (pw_id_len > WPA3_PSA_MAX_PW_ID_LEN) {
		wpa_printf(MSG_ERROR, "WPA3-PSA: Password Identifier too long (%zu > %d)",
			   pw_id_len, WPA3_PSA_MAX_PW_ID_LEN);
		return NULL;
	}

	pt = os_zalloc(sizeof(*pt));
	if (!pt) {
		return NULL;
	}

	pt->group = group;

	/* Only allocated when an identifier is configured, as few networks use one */
	if (pw_id_len > 0) {
		pw_id = os_memdup(identifier, pw_id_len);
		if (!pw_id) {
			os_free(pt);
			return NULL;
		}
	}

	/* Store password, SSID and identifier for later use in sae_prepare_commit_pt */
	if (password && password_len > 0 &&
	    password_len <= sizeof(pt_password_map[0].password)) {
		for (i = 0; i < WPA3_PSA_MAX_PT_PASSWORD_MAP; i++) {
			if (pt_password_map[i].pt == NULL) {
				pt_password_map[i].pt = pt;
				os_memcpy(pt_password_map[i].password, password, password_len);
				pt_password_map[i].password_len = password_len;
				if (ssid && ssid_len > 0) {
					os_memcpy(pt_password_map[i].ssid, ssid, ssid_len);
					pt_password_map[i].ssid_len = ssid_len;
				} else {
					pt_password_map[i].ssid_len = 0;
				}
				pt_password_map[i].pw_id = pw_id;
				pt_password_map[i].pw_id_len = pw_id_len;
				pw_id = NULL;
				if (i >= pt_password_map_count) {
					pt_password_map_count = i + 1;
				}
				break;
			}
		}

		if (i == WPA3_PSA_MAX_PT_PASSWORD_MAP) {
			wpa_printf(MSG_ERROR, "WPA3-PSA: No room to store the PT password");
		}
	}

	os_free(pw_id);

	return pt;
}

/**
 * wpa3_psa_import_password - Import the password, or the H2E PT, as a PAKE key
 * @op: PSA operation structure
 * @params: Password, SSID and identifier
 *
 * The key outlives a single exchange, so a restart can reuse it.
 *
 * Returns: 0 on success, -1 on failure
 */
static int wpa3_psa_import_password(struct wpa3_psa_operation *op,
				    const struct wpa3_psa_key_params *params)
{
	psa_key_derivation_operation_t kdf = PSA_KEY_DERIVATION_OPERATION_INIT;
	psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
	psa_key_attributes_t pw_attr = PSA_KEY_ATTRIBUTES_INIT;
	psa_algorithm_t h2e_alg = PSA_ALG_WPA3_SAE_H2E(PSA_ALG_SHA_256);
	psa_key_id_t pw_key = PSA_KEY_ID_NULL;
	psa_status_t status;

	wpa3_psa_destroy_password(op);

	if (!params->password || params->password_len == 0) {
		wpa_printf(MSG_ERROR, "WPA3-PSA: Invalid password (len=%zu)",
			   params->password_len);
		return -1;
	}

	/* H2E only changes the PWE derivation, the PAKE is HnP (fixed) either way */
	op->pake_alg = PSA_ALG_WPA3_SAE_FIXED(PSA_ALG_SHA_256);

	if (!params->h2e) {
		psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_DERIVE);
		psa_set_key_lifetime(&attributes, PSA_KEY_LIFETIME_VOLATILE);
		psa_set_key_type(&attributes, PSA_KEY_TYPE_PASSWORD);
		psa_set_key_algorithm(&attributes, op->pake_alg);

		status = psa_import_key(&attributes, params->password, params->password_len,
					&op->password_key);
		if (status != PSA_SUCCESS) {
			wpa_printf(MSG_ERROR, "WPA3-PSA: Failed to import password key: %d",
				   status);
			return -1;
		}
		return 0;
	}

	/* SSID is the H2E KDF salt */
	if (!params->ssid || params->ssid_len == 0) {
		wpa_printf(MSG_ERROR, "WPA3-PSA: H2E requires the SSID");
		return -1;
	}

	psa_set_key_usage_flags(&pw_attr, PSA_KEY_USAGE_DERIVE);
	psa_set_key_lifetime(&pw_attr, PSA_KEY_LIFETIME_VOLATILE);
	psa_set_key_type(&pw_attr, PSA_KEY_TYPE_PASSWORD);
	psa_set_key_algorithm(&pw_attr, h2e_alg);

	status = psa_import_key(&pw_attr, params->password, params->password_len, &pw_key);
	if (status != PSA_SUCCESS) {
		wpa_printf(MSG_ERROR, "WPA3-PSA: Failed to import password for H2E: %d", status);
		return -1;
	}

	status = psa_key_derivation_setup(&kdf, h2e_alg);
	if (status == PSA_SUCCESS) {
		status = psa_key_derivation_input_bytes(&kdf, PSA_KEY_DERIVATION_INPUT_SALT,
							params->ssid, params->ssid_len);
	}
	if (status == PSA_SUCCESS) {
		status = psa_key_derivation_input_key(&kdf, PSA_KEY_DERIVATION_INPUT_PASSWORD,
						      pw_key);
	}
	psa_destroy_key(pw_key);

	/* Optional password identifier, appended to the password in the PT seed */
	if (status == PSA_SUCCESS && params->pw_id_len > 0) {
		status = psa_key_derivation_input_bytes(&kdf, PSA_KEY_DERIVATION_INPUT_INFO,
							(const u8 *)params->pw_id,
							params->pw_id_len);
	}

	if (status == PSA_SUCCESS) {
		/*
		 * PT for P-256: Oberon expands the 256-bit H2E KDF output to the
		 * 64-byte PT. The algorithm lets psa_pake_setup() use the key.
		 */
		psa_set_key_type(&attributes, PSA_KEY_TYPE_WPA3_SAE_ECC(PSA_ECC_FAMILY_SECP_R1));
		psa_set_key_bits(&attributes, 256);
		psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_DERIVE);
		psa_set_key_algorithm(&attributes, op->pake_alg);
		psa_set_key_lifetime(&attributes, PSA_KEY_LIFETIME_VOLATILE);

		status = psa_key_derivation_output_key(&attributes, &kdf, &op->password_key);
	}
	psa_key_derivation_abort(&kdf);

	if (status != PSA_SUCCESS) {
		wpa_printf(MSG_ERROR, "WPA3-PSA: Failed to derive PT key: %d", status);
		op->password_key = PSA_KEY_ID_NULL;
		return -1;
	}

	return 0;
}

/**
 * wpa3_psa_start_exchange - Set up a new PAKE and derive the own commit
 * @op: PSA operation structure with the password key imported
 *
 * Returns: 0 on success, -1 on failure
 */
static int wpa3_psa_start_exchange(struct wpa3_psa_operation *op)
{
	psa_pake_cipher_suite_t cipher_suite = psa_pake_cipher_suite_init();
	u8 commit[WPA3_PSA_SAE_COMMIT_WIRE_LEN];
	size_t commit_len = 0;
	psa_status_t status;

	wpa3_psa_reset_exchange(op);

	if (op->password_key == PSA_KEY_ID_NULL) {
		return -1;
	}

	psa_pake_cs_set_algorithm(&cipher_suite, op->pake_alg);
	psa_pake_cs_set_primitive(&cipher_suite,
				  PSA_PAKE_PRIMITIVE(PSA_PAKE_PRIMITIVE_TYPE_ECC,
						     PSA_ECC_FAMILY_SECP_R1, 256));

	status = psa_pake_setup(&op->pake_op, op->password_key, &cipher_suite);
	if (status != PSA_SUCCESS) {
		wpa_printf(MSG_ERROR, "WPA3-PSA: Failed to setup PAKE: %d%s", status,
			   status == PSA_ERROR_NOT_SUPPORTED ?
			   " (check CONFIG_PSA_NEED_OBERON_WPA3_SAE)" : "");
		return -1;
	}

	/* User and peer are the MAC addresses, PSA orders them for the KDF */
	status = psa_pake_set_user(&op->pake_op, op->own_addr, ETH_ALEN);
	if (status == PSA_SUCCESS) {
		status = psa_pake_set_peer(&op->pake_op, op->peer_addr, ETH_ALEN);
	}
	if (status != PSA_SUCCESS) {
		wpa_printf(MSG_ERROR, "WPA3-PSA: Failed to set user/peer: %d", status);
		return -1;
	}

	status = psa_pake_output(&op->pake_op, PSA_PAKE_STEP_COMMIT, commit, sizeof(commit),
				 &commit_len);
	if (status != PSA_SUCCESS) {
		wpa_printf(MSG_ERROR, "WPA3-PSA: Failed to derive commit: %d", status);
		return -1;
	}

	/* PSA outputs scalar and element, possibly with the group in front */
	if (commit_len == WPA3_PSA_SAE_COMMIT_WIRE_LEN) {
		os_memcpy(op->local_commit, commit + WPA3_PSA_SAE_GROUP_LEN,
			  WPA3_PSA_SAE_COMMIT_PSA_LEN);
	} else if (commit_len == WPA3_PSA_SAE_COMMIT_PSA_LEN) {
		os_memcpy(op->local_commit, commit, WPA3_PSA_SAE_COMMIT_PSA_LEN);
	} else {
		wpa_printf(MSG_ERROR, "WPA3-PSA: Unexpected commit length %zu", commit_len);
		return -1;
	}
	op->local_commit_len = WPA3_PSA_SAE_COMMIT_PSA_LEN;

	return 0;
}

/**
 * wpa3_psa_derive_keys - Derive PMK and PMKID once the peer confirm is verified
 * @op: PSA operation structure
 *
 * Returns: 0 on success, -1 on failure
 */
static int wpa3_psa_derive_keys(struct wpa3_psa_operation *op)
{
	psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
	psa_key_id_t shared_key_id = PSA_KEY_ID_NULL;
	size_t pmkid_len = 0;
	psa_status_t status;

	/* KEY_ID must be read before psa_pake_get_shared_key(), which ends the operation */
	status = psa_pake_output(&op->pake_op, PSA_PAKE_STEP_KEY_ID, op->pmkid,
				 sizeof(op->pmkid), &pmkid_len);
	if (status != PSA_SUCCESS || pmkid_len != SAE_PMKID_LEN) {
		wpa_printf(MSG_ERROR, "WPA3-PSA: Failed to get PMKID: %d", status);
		return -1;
	}

	psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_DERIVE | PSA_KEY_USAGE_EXPORT);
	psa_set_key_lifetime(&attributes, PSA_KEY_LIFETIME_VOLATILE);
	psa_set_key_type(&attributes, PSA_KEY_TYPE_DERIVE);

	/* The PAKE shared key is the PMK */
	status = psa_pake_get_shared_key(&op->pake_op, &attributes, &shared_key_id);
	if (status != PSA_SUCCESS) {
		wpa_printf(MSG_ERROR, "WPA3-PSA: Failed to get shared key: %d", status);
		return -1;
	}

	status = psa_export_key(shared_key_id, op->pmk, SHA256_MAC_LEN, &op->pmk_len);
	psa_destroy_key(shared_key_id);
	if (status != PSA_SUCCESS) {
		wpa_printf(MSG_ERROR, "WPA3-PSA: Failed to export PMK: %d", status);
		op->pmk_len = 0;
		return -1;
	}

	return 0;
}
