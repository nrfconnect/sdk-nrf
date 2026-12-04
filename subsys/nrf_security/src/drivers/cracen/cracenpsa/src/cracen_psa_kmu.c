/*
 * Copyright (c) 2024 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <zephyr/kernel.h>
#include <nrf_security_mem_helpers.h>
#include <cracen/statuscodes.h>
#include <nrf_security_mutexes.h>
#include <psa/crypto.h>
#include <stdint.h>
#include <string.h>
#include <sxsymcrypt/internal.h>
#include <hw_unique_key.h>
#include <cracen_psa.h>
#include <cracen_psa_ctr_drbg.h>
#include <cracen/common.h>
#include <internal/ecc/cracen_ecc_helpers.h>
#include <cracen/cracen_kmu.h>
#include <cracen_psa_builtin_key_policy.h>

#include <nrfx.h>
#include <nrfx_kmu.h>

#if defined(CONFIG_CRACEN_KMU_USES_RRAMC)
#include <nrfx_rramc.h>
#elif defined(CONFIG_CRACEN_KMU_USES_MRAMC)
#include <nrfx_mramc.h>
#define MRAM_CONFIGNVR_SICR_PAGE 3
#endif

/* The size of the key CBR (Compact Binary Representation), bytes */
#define CRACEN_KMU_CBR_SIZE		     1u
/* Public key sizes of ECC curves (secpXXXr1), bytes */
#define CRACEN_KMU_SECP_R1_256_PUB_KEY_SIZE  (CRACEN_KMU_CBR_SIZE + 64u)
#define CRACEN_KMU_SECP_R1_384_PUB_KEY_SIZE  (CRACEN_KMU_CBR_SIZE + 96u)

#define CRACEN_KMU_128_BIT_KEY_SIZE	     16u
#define CRACEN_KMU_192_BIT_KEY_SIZE	     24u
#define CRACEN_KMU_256_BIT_KEY_SIZE	     32u
#define CRACEN_KMU_384_BIT_KEY_SIZE	     48u

#define CRACEN_KMU_MIN_TAG_SIZE_CCM	     4u /* RFC-3610 */
#define CRACEN_KMU_MIN_TAG_SIZE_GCM	     4u /* NIST SP800-38D */

/* Reserved slot, used to record whether provisioning is in progress for a set of slots.
 * We only use the metadata field, formatted as follows:
 *      Bits 31-16: Unused
 *      Bits 15-8:  slot-id
 *      Bits 7-0:   number of slots
 */
#define PROVISIONING_SLOT 186

#define SECONDARY_SLOT_METADATA_VALUE UINT32_MAX

extern nrf_security_mutex_t cracen_mutex_symmetric;

#if DT_NODE_EXISTS(DT_NODELABEL(kmu_push_area))

#include <zephyr/dt-bindings/memory-attr/memory-attr.h>
#include <zephyr/linker/devicetree_regions.h>
#define KMU_PUSH_AREA_NODE DT_NODELABEL(kmu_push_area)
uint8_t kmu_push_area[CRACEN_KMU_PUSH_AREA_SIZE] Z_GENERIC_SECTION(
	LINKER_DT_NODE_REGION_NAME(KMU_PUSH_AREA_NODE));

/* nrfutil device provisions KMU slots with 0x20000000 as the push address, and the address
 * cannot be changed once a slot is provisioned.
 */
BUILD_ASSERT(DT_REG_ADDR(KMU_PUSH_AREA_NODE) == 0x20000000,
	     "The KMU push area (kmu_push_area) must start at 0x20000000, the push address "
	     "that nrfutil device writes into the KMU slots it provisions.");
BUILD_ASSERT(DT_REG_SIZE(KMU_PUSH_AREA_NODE) >= CRACEN_KMU_PUSH_AREA_SIZE,
	     "The KMU push area (kmu_push_area) is smaller than CRACEN_KMU_PUSH_AREA_SIZE.");

/* The KMU pushes keys to the kmu_push_area node, which is a linker region of its own,
 * so the RAM of the image must start after that node.
 */
BUILD_ASSERT(DT_REG_ADDR(DT_CHOSEN(zephyr_sram)) >=
		     DT_REG_ADDR(KMU_PUSH_AREA_NODE) + DT_REG_SIZE(KMU_PUSH_AREA_NODE),
	     "The node assigned to zephyr,sram overlaps the KMU push area (kmu_push_area). "
	     "Assign a node that starts after the push area, such as cpuapp_sram_app on "
	     "nRF54L and nRF71, instead of cpuapp_sram. Resize cpuapp_sram_app and not "
	     "cpuapp_sram when you shrink the RAM of the application.");

#else

/* Fallback for the builds where the kmu_push_area devicetree node is not available,
 * which is the case when building with TF-M. TF-M places the section
 * .nrf_kmu_reserved_push_area at the start of the secure RAM through its own linker
 * template. Since this buffer is placed at the start of a memory region we don't need
 * to have the alignment attribute.
 */
uint8_t
kmu_push_area[CRACEN_KMU_PUSH_AREA_SIZE] __attribute__((section(".nrf_kmu_reserved_push_area")));
#endif

typedef struct kmu_metadata {
	uint32_t metadata_version: 4;
	uint32_t key_usage_scheme: 2;
	uint32_t reserved: 8;
	uint32_t algorithm: 6;
	uint32_t size: 3;
	uint32_t rpolicy: 2;
	uint32_t usage_flags: 7;
} kmu_metadata;
_Static_assert(sizeof(kmu_metadata) == 4, "KMU Metadata must be 32 bits.");

/** The kmu_metadata_algorithm enumeration must contain integer constants that
 *  are bit-compatible with previously provisioned KMU slots to ensure that
 *  the implementation is backwards compatible.
 *
 *  For instance, if "algorithm" field of the kmu_metadata structure is increased
 *  by two bits, the constants stored by this enumeration must be updated to contain
 *  values left-shifted by two bits.
 */
enum kmu_metadata_algorithm {
	METADATA_ALG_KW = 1,
	METADATA_ALG_KWP = 2,
	METADATA_ALG_CHACHA20 = 4,
	METADATA_ALG_CHACHA20_POLY1305 = 8,
	METADATA_ALG_AES_GCM = 12,
	METADATA_ALG_AES_CCM = 16,
	METADATA_ALG_AES_CCM_STAR = 17,
	METADATA_ALG_AES_CCM_STAR_ANY_TAG = 18,
	METADATA_ALG_AES_ECB = 20,
	METADATA_ALG_AES_CTR = 24,
	METADATA_ALG_AES_CBC = 28,
	METADATA_ALG_SP800_108_COUNTER_CMAC = 32,
	METADATA_ALG_CMAC = 36,
	METADATA_ALG_ED25519 = 40,
	METADATA_ALG_ECDSA = 44,
	METADATA_ALG_ED25519PH = 48,
	METADATA_ALG_HMAC = 52,
	METADATA_ALG_ECDH = 56,
	METADATA_ALG_RESERVED5 = 60,
};

static const psa_key_usage_t metadata_usage_flags_mapping[] = {
	/* ENCRYPT */ PSA_KEY_USAGE_ENCRYPT | PSA_KEY_USAGE_WRAP,
	/* DECRYPT */ PSA_KEY_USAGE_DECRYPT | PSA_KEY_USAGE_UNWRAP,
	/* SIGN */ PSA_KEY_USAGE_SIGN_HASH | PSA_KEY_USAGE_SIGN_MESSAGE,
	/* VERIFY */ PSA_KEY_USAGE_VERIFY_HASH | PSA_KEY_USAGE_VERIFY_MESSAGE,
	/* DERIVE */ PSA_KEY_USAGE_DERIVE,
	/* EXPORT */ PSA_KEY_USAGE_EXPORT,
	/* COPY */ PSA_KEY_USAGE_COPY};

#ifdef PSA_NEED_CRACEN_KMU_ENCRYPTED_KEYS

/**
 * @brief Retrieve the encryption key used to encrypt the key for a KMU slot.
 *
 * @param[in]   context   16 byte input buffer.
 * @param[out]  key       32 byte output buffer for key material.
 *
 * @return psa_status_t
 */
static psa_status_t get_encryption_key(const uint8_t *context, uint8_t *key)
{
	psa_status_t psa_status;
	psa_key_attributes_t mkek_attr = PSA_KEY_ATTRIBUTES_INIT;

	psa_set_key_type(&mkek_attr, PSA_KEY_TYPE_AES);
	psa_set_key_id(&mkek_attr, mbedtls_svc_key_id_make(0, CRACEN_BUILTIN_MKEK_ID));
	psa_set_key_lifetime(&mkek_attr,
			     PSA_KEY_LIFETIME_FROM_PERSISTENCE_AND_LOCATION(
				     CRACEN_KEY_PERSISTENCE_READ_ONLY, PSA_KEY_LOCATION_CRACEN));

	cracen_key_derivation_operation_t op = {};

	psa_status = cracen_key_derivation_setup(&op, NULL, PSA_ALG_SP800_108_COUNTER_CMAC);
	if (psa_status != PSA_SUCCESS) {
		goto exit;
	}
	psa_status = cracen_key_derivation_input_key(&op, PSA_KEY_DERIVATION_INPUT_SECRET,
						     &mkek_attr, NULL, 0);
	if (psa_status != PSA_SUCCESS) {
		goto exit;
	}
	psa_status =
		cracen_key_derivation_input_bytes(&op, PSA_KEY_DERIVATION_INPUT_LABEL, "KMU", 3);
	if (psa_status != PSA_SUCCESS) {
		goto exit;
	}
	psa_status = cracen_key_derivation_input_bytes(&op, PSA_KEY_DERIVATION_INPUT_CONTEXT,
						       context, CRACEN_KMU_SLOT_KEY_SIZE);
	if (psa_status != PSA_SUCCESS) {
		goto exit;
	}
	psa_status = cracen_key_derivation_output_bytes(&op, key, 32);

exit:
	cracen_key_derivation_abort(&op);
	return psa_status;
}

static psa_status_t cracen_kmu_encrypt(const uint8_t *key, size_t key_length,
				       kmu_metadata *metadata, uint8_t *encrypted_buffer,
				       size_t encrypted_buffer_size,
				       size_t *encrypted_buffer_length)
{
	uint8_t key_buffer[32] = {};
	psa_status_t psa_status;
	psa_key_attributes_t attr = PSA_KEY_ATTRIBUTES_INIT;

	psa_set_key_algorithm(&attr, PSA_ALG_GCM);
	psa_set_key_type(&attr, PSA_KEY_TYPE_AES);
	psa_set_key_bits(&attr, 256);
	psa_set_key_usage_flags(&attr, PSA_KEY_USAGE_ENCRYPT);

	if (encrypted_buffer_size > CRACEN_KMU_SLOT_KEY_SIZE) {
		psa_status = cracen_get_random(NULL, encrypted_buffer, CRACEN_KMU_SLOT_KEY_SIZE);
		if (psa_status != PSA_SUCCESS) {
			return psa_status;
		}
	} else {
		return PSA_ERROR_GENERIC_ERROR;
	}

	uint8_t *nonce = encrypted_buffer;

	encrypted_buffer += CRACEN_KMU_SLOT_KEY_SIZE;
	encrypted_buffer_size -= CRACEN_KMU_SLOT_KEY_SIZE;

	psa_status = get_encryption_key(nonce, key_buffer);
	if (psa_status != PSA_SUCCESS) {
		safe_memzero(key_buffer, sizeof(key_buffer));
		return psa_status;
	}

	psa_status = cracen_aead_encrypt(&attr, key_buffer, sizeof(key_buffer), PSA_ALG_GCM, nonce,
					 12, (const uint8_t *)metadata, sizeof(*metadata), key,
					 key_length, encrypted_buffer, encrypted_buffer_size,
					 encrypted_buffer_length);
	safe_memzero(key_buffer, sizeof(key_buffer));

	if (psa_status == PSA_SUCCESS) {
		*encrypted_buffer_length += CRACEN_KMU_SLOT_KEY_SIZE;
	}
	return psa_status;
}

static psa_status_t cracen_kmu_decrypt(kmu_metadata *metadata, size_t number_of_slots)
{
	psa_key_attributes_t attr = PSA_KEY_ATTRIBUTES_INIT;

	psa_set_key_algorithm(&attr, PSA_ALG_GCM);
	psa_set_key_type(&attr, PSA_KEY_TYPE_AES);
	psa_set_key_bits(&attr, 256);
	psa_set_key_usage_flags(&attr, PSA_KEY_USAGE_DECRYPT);

	uint8_t key_buffer[32] = {50};
	psa_status_t psa_status = get_encryption_key(kmu_push_area, key_buffer);

	if (psa_status != PSA_SUCCESS) {
		safe_memzero(key_buffer, sizeof(key_buffer));
		return psa_status;
	}

	size_t outlen = 0;

	psa_status = cracen_aead_decrypt(&attr, key_buffer, sizeof(key_buffer), PSA_ALG_GCM,
					 kmu_push_area, 12, (const uint8_t *)metadata,
					 sizeof(*metadata),
					 kmu_push_area + CRACEN_KMU_SLOT_KEY_SIZE,
					 (number_of_slots - 1) * CRACEN_KMU_SLOT_KEY_SIZE,
					 kmu_push_area, sizeof(kmu_push_area), &outlen);
	safe_memzero(key_buffer, sizeof(key_buffer));
	return psa_status;
}

#endif /* PSA_NEED_CRACEN_KMU_ENCRYPTED_KEYS */

static void cracen_kmu_key_slot_provision_write_enable_set(bool enable,
							   uint8_t *orig_write_buf_size)
{
#if defined(CONFIG_CRACEN_KMU_USES_RRAMC)
#if defined(__NRF_TFM__)
	nrf_rramc_config_t rramc_config;

	nrf_rramc_config_get(NRF_RRAMC_S, &rramc_config);
	if (enable) {
		*orig_write_buf_size = rramc_config.write_buff_size;
		rramc_config.write_buff_size = 0;
	} else {
		rramc_config.write_buff_size = *orig_write_buf_size;
	}
	nrf_rramc_config_set(NRF_RRAMC_S, &rramc_config);
#else
	nrfx_rramc_write_enable_set(enable, 0);
#endif /* __NRF_TFM__ */

#elif defined(CONFIG_CRACEN_KMU_USES_MRAMC)
	/* Enable/disable write and erase from KMU to SICR in MRAM */
	nrfx_mramc_confignvr_perm_set(enable, MRAM_CONFIGNVR_SICR_PAGE);
#endif
}

static int cracen_kmu_key_slot_provision(const nrfx_kmu_key_slot_data_t *key_slot_data,
					 uint32_t slot_id)
{
	int kmu_status;
	uint8_t orig_write_buf_size;

	cracen_kmu_key_slot_provision_write_enable_set(true, &orig_write_buf_size);

	kmu_status = nrfx_kmu_key_slot_provision(key_slot_data, slot_id);

	cracen_kmu_key_slot_provision_write_enable_set(false, &orig_write_buf_size);
	return kmu_status;
}

static void cracen_kmu_key_slot_revoke_enable_set(bool enable)
{
#if !defined(__NRF_TFM__) && defined(CONFIG_CRACEN_KMU_USES_RRAMC)
	nrfx_rramc_write_enable_set(enable, 0);
#elif defined(CONFIG_CRACEN_KMU_USES_MRAMC)
	/* Enable/disable write and erase from KMU to SICR in MRAM */
	nrfx_mramc_confignvr_perm_set(enable, MRAM_CONFIGNVR_SICR_PAGE);
#endif
}

static int cracen_kmu_key_slots_revoke(uint32_t slot_id, uint32_t num_slots)
{
	int kmu_status;

	cracen_kmu_key_slot_revoke_enable_set(true);

	kmu_status = nrfx_kmu_key_slots_revoke(slot_id, num_slots);

	cracen_kmu_key_slot_revoke_enable_set(false);
	return kmu_status;
}

#if defined(CONFIG_CRACEN_PROVISION_PROT_RAM_INV_SLOTS_ON_INIT) ||                                 \
	defined(CONFIG_CRACEN_PROVISION_PROT_RAM_INV_SLOTS_WITH_IMPORT)
static psa_status_t clean_up_unfinished_provisioning(void);

psa_status_t cracen_provision_prot_ram_inv_slots(void)
{
	uint8_t rng_buffer[2 * CRACEN_KMU_SLOT_KEY_SIZE];
	bool needs_provisioning;
	psa_key_attributes_t key_attributes = PSA_KEY_ATTRIBUTES_INIT;
	psa_status_t psa_status;
	int kmu_slot;

	/* An interrupted provisioning can leave only one of the slots written, which the
	 * empty check below does not catch.
	 */
	psa_status = clean_up_unfinished_provisioning();
	if (psa_status != PSA_SUCCESS) {
		return psa_status;
	}

	if (nrfx_kmu_key_slots_empty_check(PROTECTED_RAM_INVALIDATION_DATA_SLOT1,
					   PROTECTED_RAM_INVALIDATION_DATA_SLOTS_COUNT,
					   &needs_provisioning) != 0) {
		return PSA_ERROR_HARDWARE_FAILURE;
	}

	if (!needs_provisioning) {
		return PSA_SUCCESS;
	}

	psa_status = cracen_get_random(NULL, rng_buffer, sizeof(rng_buffer));
	if (psa_status != PSA_SUCCESS) {
		return psa_status;
	}

	/* Just use attributes which are suitable for a normal protected RAM
	 * key so that the existed KMU provision API can be used.
	 */
	psa_set_key_usage_flags(&key_attributes, PSA_KEY_USAGE_ENCRYPT);
	psa_set_key_algorithm(&key_attributes, PSA_ALG_CTR);
	psa_set_key_type(&key_attributes, PSA_KEY_TYPE_AES);
	psa_set_key_bits(&key_attributes, 256);
	psa_set_key_lifetime(&key_attributes,
			     PSA_KEY_LIFETIME_FROM_PERSISTENCE_AND_LOCATION(
				     PSA_KEY_PERSISTENCE_DEFAULT, PSA_KEY_LOCATION_CRACEN_KMU));

	/* The rng material here is 256 bits so it will occupy 2 KMU slots during
	 * the provisioning call.
	 */
	psa_set_key_id(&key_attributes,
		       mbedtls_svc_key_id_make(0, PSA_KEY_ID_FROM_CRACEN_KMU_SLOT(
							  CRACEN_KMU_KEY_USAGE_SCHEME_PROTECTED,
							  PROTECTED_RAM_INVALIDATION_DATA_SLOT1)));

	kmu_slot = CRACEN_PSA_GET_KMU_SLOT(
		MBEDTLS_SVC_KEY_ID_GET_KEY_ID(psa_get_key_id(&key_attributes)));

	psa_status =
		cracen_kmu_provision(&key_attributes, kmu_slot, rng_buffer, sizeof(rng_buffer));
	safe_memzero(rng_buffer, sizeof(rng_buffer));
	return psa_status;
}
#endif /* CONFIG_CRACEN_PROVISION_PROT_RAM_INV_SLOTS_ON_INIT ||
	* CONFIG_CRACEN_PROVISION_PROT_RAM_INV_SLOTS_WITH_IMPORT
	*/
/* Used internally in sxsymcrypt so we use sx return codes here. */
int cracen_kmu_prepare_key(const uint8_t *user_data)
{
	const kmu_opaque_key_buffer *key = (const kmu_opaque_key_buffer *)user_data;

	switch (key->key_usage_scheme) {
	case CRACEN_KMU_KEY_USAGE_SCHEME_RAW:
#if defined(CONFIG_CRACEN_KMU_PROTECTED_RAM)
	case CRACEN_KMU_KEY_USAGE_SCHEME_PROTECTED:
#endif /* CONFIG_CRACEN_KMU_PROTECTED_RAM */
		if (nrfx_kmu_key_slots_push(key->slot_id, key->number_of_slots) != 0) {
			return SX_ERR_UNKNOWN_ERROR;
		}

		return SX_OK;
#ifdef PSA_NEED_CRACEN_KMU_ENCRYPTED_KEYS
	case CRACEN_KMU_KEY_USAGE_SCHEME_ENCRYPTED: {
		nrfx_kmu_key_slot_metadata_t metadata;

		if (nrfx_kmu_key_slot_metadata_read(key->slot_id, &metadata) != 0) {
			return SX_ERR_INVALID_KEYREF;
		}

		if (nrfx_kmu_key_slots_push(key->slot_id, key->number_of_slots) != 0) {
			return SX_ERR_UNKNOWN_ERROR;
		}

		psa_status_t psa_status = cracen_kmu_decrypt((kmu_metadata *)&metadata.metadata,
							     key->number_of_slots);

		if (psa_status != PSA_SUCCESS) {
			return SX_ERR_PLATFORM_ERROR;
		}

		return SX_OK;
	}
#endif /* PSA_NEED_CRACEN_KMU_ENCRYPTED_KEYS */
	default:
		return SX_ERR_INVALID_KEYREF;
	}

	return SX_OK;
}

#if defined(CONFIG_CRACEN_KMU_PROTECTED_RAM)
psa_status_t cracen_push_prot_ram_inv_slots(void)
{
	bool any_slot_empty;
	int kmu_status;

	kmu_status = nrfx_kmu_key_slots_empty_check(PROTECTED_RAM_INVALIDATION_DATA_SLOT1,
						    PROTECTED_RAM_INVALIDATION_DATA_SLOTS_COUNT,
						    &any_slot_empty);

	if (any_slot_empty || kmu_status != 0) {
		return PSA_ERROR_HARDWARE_FAILURE;
	}

	kmu_status = nrfx_kmu_key_slots_push(PROTECTED_RAM_INVALIDATION_DATA_SLOT1,
					     PROTECTED_RAM_INVALIDATION_DATA_SLOTS_COUNT);
	if (kmu_status != 0) {
		return PSA_ERROR_HARDWARE_FAILURE;
	}
	return PSA_SUCCESS;
}
#endif /* CONFIG_CRACEN_KMU_PROTECTED_RAM */

int cracen_kmu_clean_key(const uint8_t *user_data)
{
	ARG_UNUSED(user_data);

#if defined(CONFIG_CRACEN_KMU_PROTECTED_RAM)
	const kmu_opaque_key_buffer *key = (const kmu_opaque_key_buffer *)user_data;

	if (key->key_usage_scheme == CRACEN_KMU_KEY_USAGE_SCHEME_PROTECTED) {
		if (cracen_push_prot_ram_inv_slots() != PSA_SUCCESS) {
			safe_memzero(kmu_push_area, sizeof(kmu_push_area));
			return SX_ERR_UNKNOWN_ERROR;
		}
	}
#endif /* CONFIG_CRACEN_KMU_PROTECTED_RAM */

	safe_memzero(kmu_push_area, sizeof(kmu_push_area));

	return SX_OK;
}

/**
 * @brief Checks whether this is the secondary slot. If true, the metadata resides in
 *        one of the previous slots;
 */
static bool is_secondary_slot(kmu_metadata *metadata)
{
	const uint32_t value = SECONDARY_SLOT_METADATA_VALUE;

	_Static_assert(sizeof(value) == sizeof(*metadata), "");
	return memcmp(&value, metadata, sizeof(value)) == 0;
}

static psa_status_t read_primary_slot_metadata(unsigned int slot_id, kmu_metadata *metadata)
{
	int kmu_status;
	nrfx_kmu_key_slot_metadata_t slot_metadata;

	kmu_status = nrfx_kmu_key_slot_metadata_read(slot_id, &slot_metadata);
	if (kmu_status < 0) {
		if (kmu_status == -EACCES) {
			return PSA_ERROR_NOT_PERMITTED;
		}
		return PSA_ERROR_DOES_NOT_EXIST;
	}

	memcpy(metadata, &slot_metadata.metadata, sizeof(kmu_metadata));
	if (is_secondary_slot(metadata)) {
		return PSA_ERROR_DOES_NOT_EXIST;
	}

	return PSA_SUCCESS;
}

static psa_status_t get_kmu_slot_id_and_metadata(mbedtls_svc_key_id_t key_id,
						 unsigned int *slot_id, kmu_metadata *metadata)
{
	*slot_id = CRACEN_PSA_GET_KMU_SLOT(MBEDTLS_SVC_KEY_ID_GET_KEY_ID(key_id));
	return read_primary_slot_metadata(*slot_id, metadata);
}

#if	defined(PSA_NEED_CRACEN_PURE_EDDSA_TWISTED_EDWARDS) || \
	defined(PSA_NEED_CRACEN_ED25519PH)		    || \
	defined(PSA_NEED_CRACEN_ECDSA)
static bool can_sign(const psa_key_attributes_t *key_attr)
{
	return (psa_get_key_usage_flags(key_attr) & PSA_KEY_USAGE_SIGN_MESSAGE) ||
	       (psa_get_key_usage_flags(key_attr) & PSA_KEY_USAGE_SIGN_HASH);
}

/* The metadata does not store whether an ECC key is a key pair. A key that can sign is loaded
 * as a key pair, and any other key as a public key.
 */
static bool key_pair_matches_usage(const psa_key_attributes_t *key_attr)
{
	return can_sign(key_attr) == PSA_KEY_TYPE_IS_ECC_KEY_PAIR(psa_get_key_type(key_attr));
}
#endif

#if defined(PSA_NEED_CRACEN_ECDH)
static bool can_derive(const psa_key_attributes_t *key_attr)
{
	return psa_get_key_usage_flags(key_attr) & PSA_KEY_USAGE_DERIVE;
}
#endif /* PSA_NEED_CRACEN_ECDH */

/**
 * @brief Check provisioning state, and delete slots that were not completely provisioned.
 *
 * @return psa_status_t
 */
static psa_status_t clean_up_unfinished_provisioning(void)
{
	nrfx_kmu_key_slot_metadata_t slot_metadata;
	bool slot_empty;
	int kmu_status = nrfx_kmu_key_slot_metadata_read(PROVISIONING_SLOT, &slot_metadata);

	if (kmu_status == 0) {
		uint32_t slot_id = slot_metadata.metadata >> 8;
		uint32_t num_slots = slot_metadata.metadata & 0xff;

		for (uint32_t i = 0; i < num_slots; i++) {
			/** Revoking slots one-by-one here to be able to check
			 *  if specific slot is empty in case of failure
			 */
			kmu_status = cracen_kmu_key_slots_revoke(slot_id + i, 1);
			if (kmu_status != 0) {
				kmu_status = nrfx_kmu_key_slots_empty_check(slot_id + i, 1,
									    &slot_empty);
				if (kmu_status != 0 || !slot_empty) {
					return PSA_ERROR_HARDWARE_FAILURE;
				}
			}
		}

		kmu_status = cracen_kmu_key_slots_revoke(PROVISIONING_SLOT, 1);
		if (kmu_status != 0) {
			return PSA_ERROR_HARDWARE_FAILURE;
		}
	}

	/* An error reading metadata means the slot was empty, and there is no ongoing transaction.
	 */
	return PSA_SUCCESS;
}

/**
 * @brief Set the provisioning state to be in progress for a number of slots.
 *
 * @param slot_id
 * @param num_slots
 * @return psa_status_t
 */
static psa_status_t set_provisioning_in_progress(uint32_t slot_id, uint32_t num_slots)
{
	int kmu_status;
	nrfx_kmu_key_slot_data_t key_slot_data = {};

	key_slot_data.metadata.metadata = slot_id << 8 | num_slots;
	key_slot_data.revoke_policy = NRFX_KMU_RPOLICY_ROTATING;

	kmu_status = cracen_kmu_key_slot_provision(&key_slot_data, PROVISIONING_SLOT);
	if (kmu_status != 0) {
		return PSA_ERROR_HARDWARE_FAILURE;
	}

	return PSA_SUCCESS;
}

/**
 * @brief Signals that the provisioning of several key slots are finalized.
 *
 * @return psa_status_t
 */
static psa_status_t end_provisioning(void)
{
	if (cracen_kmu_key_slots_revoke(PROVISIONING_SLOT, 1) != 0) {
		return PSA_ERROR_HARDWARE_FAILURE;
	}
	return PSA_SUCCESS;
}

static psa_status_t get_kmu_slot_count(kmu_metadata metadata, const psa_key_attributes_t *key_attr,
				       unsigned int *slot_count)
{
	psa_key_type_t key_type = psa_get_key_type(key_attr);

	switch (metadata.size) {
	case METADATA_ALG_KEY_BITS_128:
		*slot_count = 1;
		break;
	case METADATA_ALG_KEY_BITS_192:
	case METADATA_ALG_KEY_BITS_255:
	case METADATA_ALG_KEY_BITS_256:
		if (IS_ENABLED(PSA_NEED_CRACEN_ECDSA) &&
		    key_type == PSA_KEY_TYPE_ECC_PUBLIC_KEY(PSA_ECC_FAMILY_SECP_R1)) {
			*slot_count = 4;
		} else {
			*slot_count = 2;
		}
		break;
	case METADATA_ALG_KEY_BITS_384_SEED:
		*slot_count = 3;
		break;
	case METADATA_ALG_KEY_BITS_384:
		if (IS_ENABLED(PSA_NEED_CRACEN_ECDSA) &&
		    key_type == PSA_KEY_TYPE_ECC_PUBLIC_KEY(PSA_ECC_FAMILY_SECP_R1)) {
			*slot_count = 6;
		} else {
			*slot_count = 3;
		}
		break;
	default:
		return PSA_ERROR_DATA_INVALID;
	}

	if (metadata.key_usage_scheme == CRACEN_KMU_KEY_USAGE_SCHEME_ENCRYPTED) {
		*slot_count += 2; /* nonce + tag */
	}

	return PSA_SUCCESS;
}

static psa_status_t get_kmu_slot_id_and_count(const psa_key_attributes_t *key_attr,
					      unsigned int *slot_id, unsigned int *slot_count)
{
	kmu_metadata metadata;
	psa_status_t psa_status;

	psa_status = get_kmu_slot_id_and_metadata(psa_get_key_id(key_attr), slot_id, &metadata);
	if (psa_status != PSA_SUCCESS) {
		return psa_status;
	}

	return get_kmu_slot_count(metadata, key_attr, slot_count);
}

psa_status_t cracen_kmu_destroy_key(const psa_key_attributes_t *attributes)
{
	psa_key_lifetime_t lifetime = psa_get_key_lifetime(attributes);

	psa_key_location_t location = PSA_KEY_LIFETIME_GET_LOCATION(lifetime);
	psa_key_persistence_t persistence = PSA_KEY_LIFETIME_GET_PERSISTENCE(lifetime);

	if (location == PSA_KEY_LOCATION_CRACEN_KMU) {
		psa_status_t psa_status;
		unsigned int slot_id, slot_count;
		kmu_metadata metadata;

		/* A volatile key is never in the KMU. The PSA core destroys the shared secret of a
		 * key agreement with a KMU key here, with key ID 0, which is not KMU slot 0.
		 */
		if (persistence == PSA_KEY_PERSISTENCE_VOLATILE) {
			return PSA_SUCCESS;
		}

		if (persistence == CRACEN_KEY_PERSISTENCE_READ_ONLY) {
			return PSA_ERROR_NOT_PERMITTED;
		}

		psa_status = get_kmu_slot_id_and_metadata(psa_get_key_id(attributes), &slot_id,
							  &metadata);
		if (psa_status != PSA_SUCCESS) {
			return psa_status;
		}

		/* The caller's persistence can differ from the stored policy. Revoking a locked
		 * slot fails and leaves the provisioning marker set.
		 */
		if (metadata.rpolicy == NRFX_KMU_RPOLICY_LOCKED) {
			return PSA_ERROR_NOT_PERMITTED;
		}

		psa_status = get_kmu_slot_count(metadata, attributes, &slot_count);
		if (psa_status != PSA_SUCCESS) {
			return psa_status;
		}

		/* The slots that are revoked are the stored ones, so check those. */
		if (!cracen_kmu_slots_user_allowed(attributes, slot_id, slot_count)) {
			return PSA_ERROR_NOT_PERMITTED;
		}

		/* The probe push below must not write past the push area. */
		if (slot_count * CRACEN_KMU_SLOT_KEY_SIZE > CRACEN_KMU_PUSH_AREA_SIZE) {
			return PSA_ERROR_DATA_INVALID;
		}

		/* If the slot we attempt to destroy is blocked we will get a hardware failure, and
		 * there is no way in hardware to distinguish between an actual failure and the slot
		 * being blocked. Therefore we attempt to push the key here to verify if the key is
		 * blocked or not.
		 *
		 * The push writes to kmu_push_area/protected RAM, which are guarded by the
		 * symmetric mutex.
		 */
		nrf_security_mutex_lock(cracen_mutex_symmetric);
		if (nrfx_kmu_key_slots_push(slot_id, slot_count) != 0) {
			/* The push can fail part-way and leave the first slots in the push area. */
			safe_memzero(kmu_push_area, sizeof(kmu_push_area));
			psa_status = PSA_ERROR_NOT_PERMITTED;
		} else {
			/* Clean the key data from the push area and protected ram to ensure it's
			 * not exposed. We use the protected scheme since the key type is not known
			 * at this point and that clears both.
			 */
			kmu_opaque_key_buffer temp_key_buffer = {
				.key_usage_scheme = CRACEN_KMU_KEY_USAGE_SCHEME_PROTECTED,
				.number_of_slots = slot_count,
				.slot_id = slot_id};
			cracen_kmu_clean_key((const uint8_t *)&temp_key_buffer);
			psa_status = PSA_SUCCESS;
		}
		nrf_security_mutex_unlock(cracen_mutex_symmetric);

		if (psa_status != PSA_SUCCESS) {
			return psa_status;
		}

		psa_status = set_provisioning_in_progress(slot_id, slot_count);
		if (psa_status != PSA_SUCCESS) {
			return psa_status;
		}
		/* This will revoke the related key slots. */
		return clean_up_unfinished_provisioning();
	}

	return PSA_ERROR_DOES_NOT_EXIST;
}

static psa_status_t convert_to_psa_attributes(kmu_metadata *metadata,
					      psa_key_attributes_t *key_attr)
{
	psa_key_persistence_t key_persistence;

	if (metadata->metadata_version != 0) {
		return PSA_ERROR_BAD_STATE;
	}

	switch (metadata->rpolicy) {
	case NRFX_KMU_RPOLICY_ROTATING:
		key_persistence = PSA_KEY_PERSISTENCE_DEFAULT;
		break;
	case NRFX_KMU_RPOLICY_REVOKED:
		key_persistence = CRACEN_KEY_PERSISTENCE_REVOKABLE;
		break;
	case NRFX_KMU_RPOLICY_LOCKED:
		key_persistence = CRACEN_KEY_PERSISTENCE_READ_ONLY;
		break;
	default:
		return PSA_ERROR_STORAGE_FAILURE;
	}

	psa_set_key_lifetime(key_attr, PSA_KEY_LIFETIME_FROM_PERSISTENCE_AND_LOCATION(
					       key_persistence, PSA_KEY_LOCATION_CRACEN_KMU));

	if (metadata->key_usage_scheme == CRACEN_KMU_KEY_USAGE_SCHEME_SEED) {
		psa_set_key_type(key_attr, PSA_KEY_TYPE_RAW_DATA);
		psa_set_key_bits(key_attr, PSA_BYTES_TO_BITS(HUK_SIZE_BYTES));
		return PSA_SUCCESS;
	}

	psa_key_usage_t usage_flags = 0;

	uint32_t metadata_usage_flags = metadata->usage_flags;
	size_t i = 0;

	while (metadata_usage_flags) {
		if (metadata_usage_flags & 1) {
			if (i >= ARRAY_SIZE(metadata_usage_flags_mapping)) {
				return PSA_ERROR_GENERIC_ERROR;
			}
			usage_flags |= metadata_usage_flags_mapping[i];
		}

		metadata_usage_flags >>= 1;
		i++;
	}

	psa_set_key_usage_flags(key_attr, usage_flags);

	switch (metadata->algorithm) {
#ifdef PSA_NEED_CRACEN_AES_KW
	case METADATA_ALG_KW:
		psa_set_key_type(key_attr, PSA_KEY_TYPE_AES);
		psa_set_key_algorithm(key_attr, PSA_ALG_KW);
		break;
#endif /* PSA_NEED_CRACEN_AES_KW */
#ifdef PSA_NEED_CRACEN_AES_KWP
	case METADATA_ALG_KWP:
		psa_set_key_type(key_attr, PSA_KEY_TYPE_AES);
		psa_set_key_algorithm(key_attr, PSA_ALG_KWP);
		break;
#endif /* PSA_NEED_CRACEN_AES_KWP */
#ifdef PSA_NEED_CRACEN_STREAM_CIPHER_CHACHA20
	case METADATA_ALG_CHACHA20:
		psa_set_key_type(key_attr, PSA_KEY_TYPE_CHACHA20);
		psa_set_key_algorithm(key_attr, PSA_ALG_STREAM_CIPHER);
		break;
#endif /* PSA_NEED_CRACEN_STREAM_CIPHER_CHACHA20 */
#ifdef PSA_NEED_CRACEN_CHACHA20_POLY1305
	case METADATA_ALG_CHACHA20_POLY1305:
		psa_set_key_type(key_attr, PSA_KEY_TYPE_CHACHA20);
		/** There is no need to build an AEAD minimum-tag-length
		 *  wildcard algorithm for ChaCha20-Poly1305 since it does not
		 *  support non-standard tag lengths (RFC-8439).
		 */
		psa_set_key_algorithm(key_attr, PSA_ALG_CHACHA20_POLY1305);
		break;
#endif /* PSA_NEED_CRACEN_CHACHA20_POLY1305 */
#ifdef PSA_NEED_CRACEN_GCM_AES
	case METADATA_ALG_AES_GCM:
		psa_set_key_type(key_attr, PSA_KEY_TYPE_AES);

		/** Building an AEAD minimum-tag-length wildcard algorithm
		 *  since we do not store non-default tag length to the metadata
		 *  during key provisioning.
		 */
		psa_set_key_algorithm(key_attr, PSA_ALG_AEAD_WITH_AT_LEAST_THIS_LENGTH_TAG(
						PSA_ALG_GCM, CRACEN_KMU_MIN_TAG_SIZE_GCM));
		break;
#endif /* PSA_NEED_CRACEN_GCM_AES */
#ifdef PSA_NEED_CRACEN_CCM_AES
	case METADATA_ALG_AES_CCM:
		psa_set_key_type(key_attr, PSA_KEY_TYPE_AES);

		/** Building an AEAD minimum-tag-length wildcard algorithm
		 *  since we do not store non-default tag length to the metadata
		 *  during key provisioning.
		 */
		psa_set_key_algorithm(key_attr, PSA_ALG_AEAD_WITH_AT_LEAST_THIS_LENGTH_TAG(
						PSA_ALG_CCM, CRACEN_KMU_MIN_TAG_SIZE_CCM));
		break;
#endif /* PSA_NEED_CRACEN_CCM_AES */
#ifdef PSA_NEED_CRACEN_CCM_STAR_NO_TAG_AES
	case METADATA_ALG_AES_CCM_STAR:
		psa_set_key_type(key_attr, PSA_KEY_TYPE_AES);
		psa_set_key_algorithm(key_attr, PSA_ALG_CCM_STAR_NO_TAG);
		break;
#endif /* PSA_NEED_CRACEN_CCM_STAR_NO_TAG_AES */
#if defined(PSA_NEED_CRACEN_CCM_AES) || defined(PSA_NEED_CRACEN_CCM_STAR_NO_TAG_AES)
	case METADATA_ALG_AES_CCM_STAR_ANY_TAG:
		psa_set_key_type(key_attr, PSA_KEY_TYPE_AES);
		psa_set_key_algorithm(key_attr, PSA_ALG_CCM_STAR_ANY_TAG);
		break;
#endif /* PSA_NEED_CRACEN_CCM_AES || PSA_NEED_CRACEN_CCM_STAR_NO_TAG_AES */
#ifdef PSA_NEED_CRACEN_ECB_NO_PADDING_AES
	case METADATA_ALG_AES_ECB:
		psa_set_key_type(key_attr, PSA_KEY_TYPE_AES);
		psa_set_key_algorithm(key_attr, PSA_ALG_ECB_NO_PADDING);
		break;
#endif /* PSA_NEED_CRACEN_ECB_NO_PADDING_AES */
#ifdef PSA_NEED_CRACEN_CTR_AES
	case METADATA_ALG_AES_CTR:
		psa_set_key_type(key_attr, PSA_KEY_TYPE_AES);
		psa_set_key_algorithm(key_attr, PSA_ALG_CTR);
		break;
#endif /* PSA_NEED_CRACEN_CTR_AES */
#ifdef PSA_NEED_CRACEN_CBC_NO_PADDING_AES
	case METADATA_ALG_AES_CBC:
		psa_set_key_type(key_attr, PSA_KEY_TYPE_AES);
		psa_set_key_algorithm(key_attr, PSA_ALG_CBC_NO_PADDING);
		break;
#endif /* PSA_NEED_CRACEN_CBC_NO_PADDING_AES */
#ifdef PSA_NEED_CRACEN_SP800_108_COUNTER_CMAC
	case METADATA_ALG_SP800_108_COUNTER_CMAC:
		psa_set_key_type(key_attr, PSA_KEY_TYPE_AES);
		psa_set_key_algorithm(key_attr, PSA_ALG_SP800_108_COUNTER_CMAC);
		break;
#endif /* PSA_NEED_CRACEN_SP800_108_COUNTER_CMAC */
#ifdef PSA_NEED_CRACEN_CMAC
	case METADATA_ALG_CMAC:
		psa_set_key_type(key_attr, PSA_KEY_TYPE_AES);
		psa_set_key_algorithm(key_attr, PSA_ALG_CMAC);
		break;
#endif /* PSA_NEED_CRACEN_CMAC */
#ifdef PSA_NEED_CRACEN_PURE_EDDSA_TWISTED_EDWARDS
	case METADATA_ALG_ED25519:
		/* If the key can sign it is assumed it is a private key */
		psa_set_key_type(
			key_attr,
			can_sign(key_attr)
				? PSA_KEY_TYPE_ECC_KEY_PAIR(PSA_ECC_FAMILY_TWISTED_EDWARDS)
				: PSA_KEY_TYPE_ECC_PUBLIC_KEY(PSA_ECC_FAMILY_TWISTED_EDWARDS));
		psa_set_key_algorithm(key_attr, PSA_ALG_PURE_EDDSA);
		break;
#endif /* PSA_NEED_CRACEN_PURE_EDDSA_TWISTED_EDWARDS */
#ifdef PSA_NEED_CRACEN_ED25519PH
	case METADATA_ALG_ED25519PH:
		/* If the key can sign it is assumed it is a private key */
		psa_set_key_type(
			key_attr,
			can_sign(key_attr)
				? PSA_KEY_TYPE_ECC_KEY_PAIR(PSA_ECC_FAMILY_TWISTED_EDWARDS)
				: PSA_KEY_TYPE_ECC_PUBLIC_KEY(PSA_ECC_FAMILY_TWISTED_EDWARDS));
		psa_set_key_algorithm(key_attr, PSA_ALG_ED25519PH);
		break;
#endif /* PSA_NEED_CRACEN_ED25519PH */
#ifdef PSA_NEED_CRACEN_ECDSA
	case METADATA_ALG_ECDSA:
		psa_set_key_type(key_attr,
				 can_sign(key_attr)
					 ? PSA_KEY_TYPE_ECC_KEY_PAIR(PSA_ECC_FAMILY_SECP_R1)
					 : PSA_KEY_TYPE_ECC_PUBLIC_KEY(PSA_ECC_FAMILY_SECP_R1));
		psa_set_key_algorithm(key_attr, PSA_ALG_ECDSA(PSA_ALG_ANY_HASH));
		break;
#endif /* PSA_NEED_CRACEN_ECDSA */
#ifdef PSA_NEED_CRACEN_HMAC
	case METADATA_ALG_HMAC:
		psa_set_key_type(key_attr, PSA_KEY_TYPE_HMAC);
		psa_set_key_algorithm(key_attr, PSA_ALG_HMAC(PSA_ALG_SHA_256));
		break;
#endif /* PSA_NEED_CRACEN_HMAC */
#ifdef PSA_NEED_CRACEN_ECDH
	case METADATA_ALG_ECDH:
		if (metadata->size == METADATA_ALG_KEY_BITS_255) {
			psa_set_key_type(key_attr,
					 PSA_KEY_TYPE_ECC_KEY_PAIR(PSA_ECC_FAMILY_MONTGOMERY));
		} else {
			psa_set_key_type(key_attr,
					 PSA_KEY_TYPE_ECC_KEY_PAIR(PSA_ECC_FAMILY_SECP_R1));
		}
		psa_set_key_algorithm(key_attr, PSA_ALG_ECDH);
		break;
#endif
	default:
		return PSA_ERROR_HARDWARE_FAILURE;
	}

	switch (metadata->size) {
	case METADATA_ALG_KEY_BITS_128:
		psa_set_key_bits(key_attr, 128);
		break;
	case METADATA_ALG_KEY_BITS_192:
		psa_set_key_bits(key_attr, 192);
		break;
	case METADATA_ALG_KEY_BITS_255:
		psa_set_key_bits(key_attr, 255);
		break;
	case METADATA_ALG_KEY_BITS_256:
		psa_set_key_bits(key_attr, 256);
		break;
	case METADATA_ALG_KEY_BITS_384:
		psa_set_key_bits(key_attr, 384);
		break;
	default:
		return PSA_ERROR_DATA_INVALID;
	}

#if defined(CONFIG_CRACEN_KMU_PROTECTED_RAM)
	if (metadata->key_usage_scheme == CRACEN_KMU_KEY_USAGE_SCHEME_PROTECTED) {
		/* Only AES keys are supported. */
		if (psa_get_key_type(key_attr) != PSA_KEY_TYPE_AES) {
			return PSA_ERROR_CORRUPTION_DETECTED;
		}

		/* It is not possible to provision protected keys with export or copy key usage. */
		if (usage_flags & PSA_KEY_USAGE_EXPORT) {
			return PSA_ERROR_CORRUPTION_DETECTED;
		}
		if (usage_flags & PSA_KEY_USAGE_COPY) {
			return PSA_ERROR_CORRUPTION_DETECTED;
		}
	}
#endif

	return PSA_SUCCESS;
}

static psa_status_t convert_from_psa_attributes(const psa_key_attributes_t *key_attr,
						kmu_metadata *metadata)
{
	int kmu_slot;
	psa_algorithm_t key_algorithm;
	psa_key_type_t key_type;
	uint32_t key_usage_scheme;

	memset(metadata, 0, sizeof(*metadata));
	metadata->metadata_version = 0;

	/* Validate the 4-bit scheme before it is stored in the 2-bit field. */
	key_usage_scheme = CRACEN_PSA_GET_KEY_USAGE_SCHEME(
		MBEDTLS_SVC_KEY_ID_GET_KEY_ID(psa_get_key_id(key_attr)));

	switch (key_usage_scheme) {
	case CRACEN_KMU_KEY_USAGE_SCHEME_PROTECTED:
#if !defined(CONFIG_CRACEN_KMU_PROTECTED_RAM)
		return PSA_ERROR_NOT_SUPPORTED;
#endif
	case CRACEN_KMU_KEY_USAGE_SCHEME_SEED:
	case CRACEN_KMU_KEY_USAGE_SCHEME_ENCRYPTED:
	case CRACEN_KMU_KEY_USAGE_SCHEME_RAW:
		break;
	default:
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	metadata->key_usage_scheme = key_usage_scheme;

#if defined(CONFIG_CRACEN_KMU_PROTECTED_RAM)
	if (metadata->key_usage_scheme == CRACEN_KMU_KEY_USAGE_SCHEME_PROTECTED) {
		if (psa_get_key_usage_flags(key_attr) & PSA_KEY_USAGE_EXPORT) {
			return PSA_ERROR_INVALID_ARGUMENT;
		}
		if (psa_get_key_usage_flags(key_attr) & PSA_KEY_USAGE_COPY) {
			return PSA_ERROR_INVALID_ARGUMENT;
		}
	}
#endif

	if (metadata->key_usage_scheme == CRACEN_KMU_KEY_USAGE_SCHEME_SEED) {
		metadata->rpolicy = NRFX_KMU_RPOLICY_LOCKED;
		metadata->size = METADATA_ALG_KEY_BITS_384_SEED;
		return PSA_SUCCESS;
	}

	key_algorithm = psa_get_key_algorithm(key_attr);
	if (PSA_ALG_IS_AEAD(key_algorithm)) {
		key_algorithm = PSA_ALG_AEAD_WITH_DEFAULT_LENGTH_TAG(key_algorithm);
	}

	key_type = psa_get_key_type(key_attr);

	switch (key_algorithm) {
#ifdef PSA_NEED_CRACEN_AES_KW
	case PSA_ALG_KW:
		metadata->algorithm = METADATA_ALG_KW;
		if (key_type != PSA_KEY_TYPE_AES) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		break;
#endif /* PSA_NEED_CRACEN_AES_KW */
#ifdef PSA_NEED_CRACEN_AES_KWP
	case PSA_ALG_KWP:
		metadata->algorithm = METADATA_ALG_KWP;
		if (key_type != PSA_KEY_TYPE_AES) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		break;
#endif /* PSA_NEED_CRACEN_AES_KWP */
#ifdef PSA_NEED_CRACEN_STREAM_CIPHER_CHACHA20
	case PSA_ALG_STREAM_CIPHER:
		metadata->algorithm = METADATA_ALG_CHACHA20;
		if (key_type != PSA_KEY_TYPE_CHACHA20) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		break;
#endif /* PSA_NEED_CRACEN_STREAM_CIPHER_CHACHA20 */
#ifdef PSA_NEED_CRACEN_CHACHA20_POLY1305
	case PSA_ALG_CHACHA20_POLY1305:
		metadata->algorithm = METADATA_ALG_CHACHA20_POLY1305;
		if (key_type != PSA_KEY_TYPE_CHACHA20) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		break;
#endif /* PSA_NEED_CRACEN_CHACHA20_POLY1305 */
#ifdef PSA_NEED_CRACEN_GCM_AES
	case PSA_ALG_GCM:
		metadata->algorithm = METADATA_ALG_AES_GCM;
		if (key_type != PSA_KEY_TYPE_AES) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		break;
#endif /* PSA_NEED_CRACEN_GCM_AES */
#ifdef PSA_NEED_CRACEN_CCM_AES
	case PSA_ALG_CCM:
		metadata->algorithm = METADATA_ALG_AES_CCM;
		if (key_type != PSA_KEY_TYPE_AES) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		break;
#endif /* PSA_NEED_CRACEN_CCM_AES */
#ifdef PSA_NEED_CRACEN_CCM_STAR_NO_TAG_AES
	case PSA_ALG_CCM_STAR_NO_TAG:
		metadata->algorithm = METADATA_ALG_AES_CCM_STAR;
		if (key_type != PSA_KEY_TYPE_AES) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		break;
#endif /* PSA_NEED_CRACEN_CCM_STAR_NO_TAG_AES */
#if defined(PSA_NEED_CRACEN_CCM_AES) || defined(PSA_NEED_CRACEN_CCM_STAR_NO_TAG_AES)
	case PSA_ALG_CCM_STAR_ANY_TAG:
		metadata->algorithm = METADATA_ALG_AES_CCM_STAR_ANY_TAG;
		if (key_type != PSA_KEY_TYPE_AES) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		break;
#endif /* PSA_NEED_CRACEN_CCM_AES || PSA_NEED_CRACEN_CCM_STAR_NO_TAG_AES */
#ifdef PSA_NEED_CRACEN_ECB_NO_PADDING_AES
	case PSA_ALG_ECB_NO_PADDING:
		metadata->algorithm = METADATA_ALG_AES_ECB;
		if (key_type != PSA_KEY_TYPE_AES) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		break;
#endif /* PSA_NEED_CRACEN_ECB_NO_PADDING_AES */
#ifdef PSA_NEED_CRACEN_CTR_AES
	case PSA_ALG_CTR:
		metadata->algorithm = METADATA_ALG_AES_CTR;
		if (key_type != PSA_KEY_TYPE_AES) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		break;
#endif /* PSA_NEED_CRACEN_CTR_AES */
#ifdef PSA_NEED_CRACEN_CBC_NO_PADDING_AES
	case PSA_ALG_CBC_NO_PADDING:
		metadata->algorithm = METADATA_ALG_AES_CBC;
		if (key_type != PSA_KEY_TYPE_AES) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		break;
#endif /* PSA_NEED_CRACEN_CBC_NO_PADDING_AES */
#ifdef PSA_NEED_CRACEN_SP800_108_COUNTER_CMAC
	case PSA_ALG_SP800_108_COUNTER_CMAC:
		metadata->algorithm = METADATA_ALG_SP800_108_COUNTER_CMAC;
		if (key_type != PSA_KEY_TYPE_AES) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		break;
#endif /* PSA_NEED_CRACEN_SP800_108_COUNTER_CMAC */
#ifdef PSA_NEED_CRACEN_CMAC
	case PSA_ALG_CMAC:
		metadata->algorithm = METADATA_ALG_CMAC;
		if (key_type != PSA_KEY_TYPE_AES) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		break;

#endif /* PSA_NEED_CRACEN_CMAC */
#ifdef PSA_NEED_CRACEN_ED25519PH
	case PSA_ALG_ED25519PH:
		if (PSA_KEY_TYPE_ECC_GET_FAMILY(key_type) != PSA_ECC_FAMILY_TWISTED_EDWARDS) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		if (!key_pair_matches_usage(key_attr)) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		metadata->algorithm = METADATA_ALG_ED25519PH;
		break;
#endif /* PSA_NEED_CRACEN_ED25519PH */
#ifdef PSA_NEED_CRACEN_PURE_EDDSA_TWISTED_EDWARDS
	case PSA_ALG_PURE_EDDSA:
		if (PSA_KEY_TYPE_ECC_GET_FAMILY(key_type) !=
		    PSA_ECC_FAMILY_TWISTED_EDWARDS) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		if (!key_pair_matches_usage(key_attr)) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		metadata->algorithm = METADATA_ALG_ED25519;
		break;
#endif /* PSA_NEED_CRACEN_PURE_EDDSA_TWISTED_EDWARDS */
#ifdef PSA_NEED_CRACEN_ECDSA
	case PSA_ALG_ECDSA(PSA_ALG_ANY_HASH):
	case PSA_ALG_ECDSA(PSA_ALG_SHA_256):
	case PSA_ALG_ECDSA(PSA_ALG_SHA_384):
		if (PSA_KEY_TYPE_ECC_GET_FAMILY(key_type) !=
		    PSA_ECC_FAMILY_SECP_R1) {
			return PSA_ERROR_NOT_SUPPORTED;
		}

		if (!key_pair_matches_usage(key_attr)) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		metadata->algorithm = METADATA_ALG_ECDSA;
		break;
#endif /* PSA_NEED_CRACEN_ECDSA */
#ifdef PSA_NEED_CRACEN_HMAC
	case PSA_ALG_HMAC(PSA_ALG_SHA_256):
		if (key_type != PSA_KEY_TYPE_HMAC) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		metadata->algorithm = METADATA_ALG_HMAC;
		break;
#endif /* PSA_NEED_CRACEN_HMAC */
#ifdef PSA_NEED_CRACEN_ECDH
	case PSA_ALG_ECDH:
		/* An ECDH key is always loaded as a key pair. */
		if (!can_derive(key_attr) || !PSA_KEY_TYPE_IS_ECC_KEY_PAIR(key_type) ||
		    (PSA_KEY_TYPE_ECC_GET_FAMILY(key_type) != PSA_ECC_FAMILY_SECP_R1 &&
		     PSA_KEY_TYPE_ECC_GET_FAMILY(key_type) != PSA_ECC_FAMILY_MONTGOMERY)) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		metadata->algorithm = METADATA_ALG_ECDH;
		break;
#endif /* PSA_NEED_CRACEN_ECDH */
	default:
#if defined(CONFIG_CRACEN_KMU_PROTECTED_RAM)
		/* Ignore the algorithm for the protected ram invalidation kmu slot because
		 * it will never be used for crypto operations.
		 */
		kmu_slot = CRACEN_PSA_GET_KMU_SLOT(
			MBEDTLS_SVC_KEY_ID_GET_KEY_ID(psa_get_key_id(key_attr)));
		if (kmu_slot != PROTECTED_RAM_INVALIDATION_DATA_SLOT1) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
#else
		return PSA_ERROR_NOT_SUPPORTED;
#endif
	}

	psa_key_usage_t resulting_usage = 0;

	for (size_t i = 0; i < ARRAY_SIZE(metadata_usage_flags_mapping); i++) {
		if (psa_get_key_usage_flags(key_attr) & metadata_usage_flags_mapping[i]) {
			metadata->usage_flags |= 1 << i;
			resulting_usage |= metadata_usage_flags_mapping[i];
		}
	}

	if (~resulting_usage & psa_get_key_usage_flags(key_attr)) {
		return PSA_ERROR_NOT_SUPPORTED;
	}

	switch (psa_get_key_bits(key_attr)) {
	case 128:
		metadata->size = METADATA_ALG_KEY_BITS_128;
		break;
	case 192:
		if (cracen_is_unsupported_aes_key(key_attr, psa_get_key_bits(key_attr))) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		metadata->size = METADATA_ALG_KEY_BITS_192;
		break;
	case 255:
		metadata->size = METADATA_ALG_KEY_BITS_255;
		break;
	case 256:
		metadata->size = METADATA_ALG_KEY_BITS_256;
		break;
	case 384:
		metadata->size = METADATA_ALG_KEY_BITS_384;
		break;
	default:
		return PSA_ERROR_NOT_SUPPORTED;
	}

	metadata->key_usage_scheme = CRACEN_PSA_GET_KEY_USAGE_SCHEME(
		MBEDTLS_SVC_KEY_ID_GET_KEY_ID(psa_get_key_id(key_attr)));

#if defined(CONFIG_CRACEN_KMU_PROTECTED_RAM)
	if (metadata->key_usage_scheme == CRACEN_KMU_KEY_USAGE_SCHEME_PROTECTED) {
		if (psa_get_key_usage_flags(key_attr) & PSA_KEY_USAGE_EXPORT) {
			return PSA_ERROR_INVALID_ARGUMENT;
		}
		if (psa_get_key_usage_flags(key_attr) & PSA_KEY_USAGE_COPY) {
			return PSA_ERROR_INVALID_ARGUMENT;
		}
	}
#endif

	switch (PSA_KEY_LIFETIME_GET_PERSISTENCE(psa_get_key_lifetime(key_attr))) {
	case PSA_KEY_PERSISTENCE_READ_ONLY:
	case CRACEN_KEY_PERSISTENCE_READ_ONLY:
		metadata->rpolicy = NRFX_KMU_RPOLICY_LOCKED;
		break;
	case PSA_KEY_PERSISTENCE_DEFAULT:
		metadata->rpolicy = NRFX_KMU_RPOLICY_ROTATING;
		break;
	case CRACEN_KEY_PERSISTENCE_REVOKABLE:
		metadata->rpolicy = NRFX_KMU_RPOLICY_REVOKED;
		break;
	default:
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	return PSA_SUCCESS;
}

psa_status_t cracen_kmu_get_slot_count(const psa_key_attributes_t *key_attr,
				       unsigned int *slot_count)
{
	kmu_metadata metadata;
	unsigned int slot_id =
		CRACEN_PSA_GET_KMU_SLOT(MBEDTLS_SVC_KEY_ID_GET_KEY_ID(psa_get_key_id(key_attr)));
	psa_status_t psa_status;

	psa_status = read_primary_slot_metadata(slot_id, &metadata);

	if (psa_status == PSA_SUCCESS) {
		/* The slot is populated but the caller's attributes may not contain
		 * the key_type. So just get it from the metadata.
		 */
		psa_key_attributes_t stored_attr = PSA_KEY_ATTRIBUTES_INIT;

		psa_status = convert_to_psa_attributes(&metadata, &stored_attr);
		if (psa_status != PSA_SUCCESS) {
			return psa_status;
		}

		return get_kmu_slot_count(metadata, &stored_attr, slot_count);

	}

	/* No readable key (empty or revoked), fill the metadata from the key attributes. */
	psa_status = convert_from_psa_attributes(key_attr, &metadata);
	if (psa_status != PSA_SUCCESS) {
		return psa_status;
	}

	return get_kmu_slot_count(metadata, key_attr, slot_count);
}

psa_status_t cracen_kmu_check_attributes(const psa_key_attributes_t *key_attr)
{
	kmu_metadata metadata;

	return convert_from_psa_attributes(key_attr, &metadata);
}

psa_status_t cracen_kmu_provision(const psa_key_attributes_t *key_attr, int slot_id,
				  const uint8_t *key_buffer, size_t key_buffer_size)
{
	kmu_metadata metadata;
	uint8_t *push_address;

#ifdef PSA_NEED_CRACEN_KMU_ENCRYPTED_KEYS
	/* Provisioning data for encrypted keys:
	 *     - Nonce
	 *     - Key material (first 128 bits)
	 *     - Key material (optional for keys > 128 bits. Up to 512 bits.)
	 *     - Tag
	 */
	uint8_t encrypted_workmem[CRACEN_KMU_SLOT_KEY_SIZE * 6] = {};
#endif
	psa_status_t psa_status = clean_up_unfinished_provisioning();

	if (psa_status != PSA_SUCCESS) {
		return psa_status;
	}
	psa_status = convert_from_psa_attributes(key_attr, &metadata);

	if (psa_status != PSA_SUCCESS) {
		return psa_status;
	}

	switch (metadata.key_usage_scheme) {
#if defined(CONFIG_CRACEN_KMU_PROTECTED_RAM)
	case CRACEN_KMU_KEY_USAGE_SCHEME_PROTECTED:
		/* Only AES keys are supported. */
		if (psa_get_key_type(key_attr) != PSA_KEY_TYPE_AES) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		push_address = (uint8_t *)CRACEN_PROTECTED_RAM_AES_KEY0;
		/* Only 128, 192 and 256 bit keys are supported. */
		if (key_buffer_size != CRACEN_KMU_128_BIT_KEY_SIZE &&
		    key_buffer_size != CRACEN_KMU_192_BIT_KEY_SIZE &&
		    key_buffer_size != CRACEN_KMU_256_BIT_KEY_SIZE) {
			return PSA_ERROR_INVALID_ARGUMENT;
		}
		break;
#endif /* CONFIG_CRACEN_KMU_PROTECTED_RAM */
#ifdef PSA_NEED_CRACEN_KMU_ENCRYPTED_KEYS
	case CRACEN_KMU_KEY_USAGE_SCHEME_ENCRYPTED:
		if (key_buffer_size > CRACEN_KMU_PUSH_AREA_SIZE) {
			/** ECC keys longer than CRACEN_KMU_PUSH_AREA_SIZE are not supported,
			 *  e.g. secp384r1 public keys since it would require two more KMU slots
			 */
			return PSA_ERROR_NOT_SUPPORTED;
		}
#endif /* PSA_NEED_CRACEN_KMU_ENCRYPTED_KEYS */
	case CRACEN_KMU_KEY_USAGE_SCHEME_RAW:
		push_address = (uint8_t *)kmu_push_area;
		if (key_buffer_size == CRACEN_KMU_SECP_R1_256_PUB_KEY_SIZE ||
		    key_buffer_size == CRACEN_KMU_SECP_R1_384_PUB_KEY_SIZE) {
			/* ECC public keys are 65 bytes (or 97 bytes in case of P384 key),
			 * but the first byte is CBR and compressed points are not supported
			 * so the first byte is removed here and appended when retrieved
			 */
			if (key_buffer[0] != CRACEN_ECC_PUBKEY_UNCOMPRESSED) {
				return PSA_ERROR_INVALID_ARGUMENT;
			}
			key_buffer++;
			key_buffer_size--;
		} else if (key_buffer_size != CRACEN_KMU_128_BIT_KEY_SIZE &&
			   key_buffer_size != CRACEN_KMU_192_BIT_KEY_SIZE &&
			   key_buffer_size != CRACEN_KMU_256_BIT_KEY_SIZE &&
			   key_buffer_size != CRACEN_KMU_384_BIT_KEY_SIZE) {
			return PSA_ERROR_INVALID_ARGUMENT;
		} else {
			/* Nothing to do. Added for compliance */
		}
		break;
	case CRACEN_KMU_KEY_USAGE_SCHEME_SEED:
		push_address = (uint8_t *)NRF_CRACEN->SEED;
		if (key_buffer_size != HUK_SIZE_BYTES) {
			return PSA_ERROR_INVALID_ARGUMENT;
		}
		break;
	default:
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	/* Several key sizes use the same number of slots, so check the length against the key
	 * bits. SECP R1 public keys had their CBR byte removed above.
	 */
	if (metadata.key_usage_scheme != CRACEN_KMU_KEY_USAGE_SCHEME_SEED) {
		psa_key_type_t key_type = psa_get_key_type(key_attr);
		size_t expected_size = PSA_BITS_TO_BYTES(psa_get_key_bits(key_attr));

		if (PSA_KEY_TYPE_IS_ECC_PUBLIC_KEY(key_type) &&
		    PSA_KEY_TYPE_ECC_GET_FAMILY(key_type) == PSA_ECC_FAMILY_SECP_R1) {
			expected_size *= 2;
		}
		if (key_buffer_size != expected_size) {
			return PSA_ERROR_INVALID_ARGUMENT;
		}
	}

#ifdef PSA_NEED_CRACEN_KMU_ENCRYPTED_KEYS
	if (metadata.key_usage_scheme == CRACEN_KMU_KEY_USAGE_SCHEME_ENCRYPTED) {
		/* Copy key material to workbuffer, zero-pad key and align to key slot size. */
		memcpy(encrypted_workmem + CRACEN_KMU_SLOT_KEY_SIZE, key_buffer, key_buffer_size);
		psa_status = cracen_kmu_encrypt(encrypted_workmem + CRACEN_KMU_SLOT_KEY_SIZE,
						ROUND_UP(key_buffer_size, CRACEN_KMU_SLOT_KEY_SIZE),
						&metadata, encrypted_workmem,
						sizeof(encrypted_workmem), &key_buffer_size);

		if (psa_status != PSA_SUCCESS) {
			safe_memzero(encrypted_workmem, sizeof(encrypted_workmem));
			return psa_status;
		}
		key_buffer = encrypted_workmem;
	}
#endif /* PSA_NEED_CRACEN_KMU_ENCRYPTED_KEYS */

	/* Verify that required slots are empty */
	const size_t num_slots = DIV_ROUND_UP(key_buffer_size, CRACEN_KMU_SLOT_KEY_SIZE);
	unsigned int expected_num_slots;
	bool slots_empty;
	bool slots_revoked;

	/* The slot count used when reading the key back is derived from the metadata (declared
	 * key bits), so it must match the number of slots the key material occupies.
	 */
	psa_status = get_kmu_slot_count(metadata, key_attr, &expected_num_slots);
	if (psa_status != PSA_SUCCESS) {
		return psa_status;
	}

	if (num_slots != expected_num_slots) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	/* PROVISIONING_SLOT is reserved for the internal provisioning marker */
	if (slot_id <= PROVISIONING_SLOT && slot_id + num_slots > PROVISIONING_SLOT) {
		return PSA_ERROR_NOT_PERMITTED;
	}

	if (nrfx_kmu_key_slots_empty_check(slot_id, num_slots, &slots_empty) != 0) {
		return PSA_ERROR_HARDWARE_FAILURE;
	}

	if (!slots_empty) {
		if (nrfx_kmu_key_slots_revoked_check(slot_id, num_slots, &slots_revoked) != 0) {
			return PSA_ERROR_HARDWARE_FAILURE;
		}

		if (slots_revoked) {
			return PSA_ERROR_HARDWARE_FAILURE;
		}
		return PSA_ERROR_ALREADY_EXISTS;
	}

	if (num_slots > 1) {
		psa_status = set_provisioning_in_progress(slot_id, num_slots);
		if (psa_status != PSA_SUCCESS) {
			return psa_status;
		}
	}

	nrfx_kmu_key_slot_data_t key_slot_data = {};

	for (size_t i = 0; i < num_slots; i++) {
		key_slot_data.keyslot_dest =
			(uint32_t)push_address + (CRACEN_KMU_SLOT_KEY_SIZE * i);

		if (i == 0) {
			memcpy(&key_slot_data.metadata.metadata, &metadata,
			       sizeof(key_slot_data.metadata.metadata));
		} else {
			key_slot_data.metadata.metadata = SECONDARY_SLOT_METADATA_VALUE;
		}

		key_slot_data.revoke_policy = metadata.rpolicy;
		/* The last slot may be partial (e.g. 192-bit keys), zero-pad it */
		memset(key_slot_data.keyslot_value, 0, sizeof(key_slot_data.keyslot_value));
		memcpy(key_slot_data.keyslot_value, key_buffer + CRACEN_KMU_SLOT_KEY_SIZE * i,
		       MIN(CRACEN_KMU_SLOT_KEY_SIZE,
			   key_buffer_size - CRACEN_KMU_SLOT_KEY_SIZE * i));

		int kmu_status = cracen_kmu_key_slot_provision(&key_slot_data, slot_id + i);

		if (kmu_status != 0) {
			/* We've already verified that this slot empty, so it should not fail. */
			psa_status = PSA_ERROR_HARDWARE_FAILURE;

			safe_memzero(&key_slot_data, sizeof(nrfx_kmu_key_slot_data_t));
			clean_up_unfinished_provisioning();
			break;
		}

		safe_memzero(&key_slot_data, sizeof(nrfx_kmu_key_slot_data_t));
	}

	if (num_slots > 1 && psa_status == PSA_SUCCESS) {
		psa_status = end_provisioning();
	}

	return psa_status;
}

psa_status_t cracen_kmu_get_key_slot(mbedtls_svc_key_id_t key_id, psa_key_lifetime_t *lifetime,
				     psa_drv_slot_number_t *slot_number)
{
	psa_status_t psa_status;
	unsigned int slot_id;
	kmu_metadata metadata;
	psa_key_persistence_t persistence;

	psa_status = get_kmu_slot_id_and_metadata(key_id, &slot_id, &metadata);
	if (psa_status != PSA_SUCCESS) {
		return psa_status;
	}

	/* The PSA core keeps a loaded key under the ID it was opened with, so a second ID for the
	 * same slot would stay usable after the key is destroyed. Only accept the canonical ID
	 * for the stored usage scheme and slot.
	 */
	if (MBEDTLS_SVC_KEY_ID_GET_KEY_ID(key_id) !=
	    PSA_KEY_ID_FROM_CRACEN_KMU_SLOT(metadata.key_usage_scheme, slot_id)) {
		return PSA_ERROR_DOES_NOT_EXIST;
	}

	switch (metadata.rpolicy) {
	case NRFX_KMU_RPOLICY_ROTATING:
		persistence = PSA_KEY_PERSISTENCE_DEFAULT;
		break;
	case NRFX_KMU_RPOLICY_REVOKED:
		persistence = CRACEN_KEY_PERSISTENCE_REVOKABLE;
		break;
	case NRFX_KMU_RPOLICY_LOCKED:
		persistence = CRACEN_KEY_PERSISTENCE_READ_ONLY;
		break;
	default:
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	*lifetime = PSA_KEY_LIFETIME_FROM_PERSISTENCE_AND_LOCATION(persistence,
								   PSA_KEY_LOCATION_CRACEN_KMU);
	*slot_number = slot_id;

	return PSA_SUCCESS;
}

psa_status_t cracen_kmu_block(const psa_key_attributes_t *key_attr)
{
	psa_status_t psa_status;
	unsigned int slot_id, slot_count;
	int kmu_status;

	psa_status = get_kmu_slot_id_and_count(key_attr, &slot_id, &slot_count);
	if (psa_status != PSA_SUCCESS) {
		return psa_status;
	}

/* BLOCK also blocks revoking the slots, PUSHBLOCK only pushing them */
#if NRF_KMU_HAS_BLOCK
	kmu_status = nrfx_kmu_key_slots_block(slot_id, slot_count);
#elif NRF_KMU_HAS_PUSH_BLOCK
	kmu_status = nrfx_kmu_key_slots_push_block(slot_id, slot_count);
#else
#error "KMU block functionality is missing"
#endif

	if (kmu_status != 0) {
		return PSA_ERROR_GENERIC_ERROR;
	}
	return PSA_SUCCESS;
}

static psa_status_t push_kmu_key_to_ram(uint8_t *key_buffer, size_t key_buffer_size)
{
	if (key_buffer_size > sizeof(kmu_push_area)) {
		return PSA_ERROR_BUFFER_TOO_SMALL;
	}

	psa_status_t psa_status;

	/* The kmu_push_area is guarded by the symmetric mutex since it is the most common use case.
	 * Here the decision was to avoid defining another mutex to handle the push buffer for the
	 * rest of the use cases.
	 */
	nrf_security_mutex_lock(cracen_mutex_symmetric);
	psa_status = silex_statuscodes_to_psa(cracen_kmu_prepare_key(key_buffer));
	if (psa_status == PSA_SUCCESS) {
		memcpy(key_buffer, kmu_push_area, key_buffer_size);
	}
	/* A failed push or decryption can leave key bytes in the push area. */
	safe_memzero(kmu_push_area, sizeof(kmu_push_area));
	nrf_security_mutex_unlock(cracen_mutex_symmetric);

	return psa_status;
}

psa_status_t cracen_kmu_get_builtin_key(psa_drv_slot_number_t slot_number,
					psa_key_attributes_t *attributes, uint8_t *key_buffer,
					size_t key_buffer_size, size_t *key_buffer_length)
{
	kmu_metadata metadata;
	psa_status_t psa_status;
	psa_key_type_t key_type;
	size_t opaque_key_size;

	psa_status = read_primary_slot_metadata(slot_number, &metadata);
	if (psa_status != PSA_SUCCESS) {
		return psa_status;
	}

	if (slot_number == PROTECTED_RAM_INVALIDATION_DATA_SLOT1 ||
	    slot_number == PROTECTED_RAM_INVALIDATION_DATA_SLOT2) {
		/* The protected ram invalidation slots are not used for crypto operations. */
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	psa_status = clean_up_unfinished_provisioning();
	if (psa_status != PSA_SUCCESS) {
		return psa_status;
	}

	/* The cleanup may have revoked this key, so read its metadata again. */
	psa_status = read_primary_slot_metadata(slot_number, &metadata);
	if (psa_status != PSA_SUCCESS) {
		return psa_status;
	}

	if (!attributes) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	psa_status = convert_to_psa_attributes(&metadata, attributes);

	if (psa_status != PSA_SUCCESS) {
		return psa_status;
	}


	psa_status = cracen_get_opaque_size(attributes, &opaque_key_size);
	if (psa_status != PSA_SUCCESS) {
		return psa_status;
	}

	key_type = psa_get_key_type(attributes);

	if (key_buffer_size >= opaque_key_size) {
		if (IS_ENABLED(PSA_NEED_CRACEN_ECDSA) &&
		    key_type == PSA_KEY_TYPE_ECC_PUBLIC_KEY(PSA_ECC_FAMILY_SECP_R1)) {
			*key_buffer = CRACEN_ECC_PUBKEY_UNCOMPRESSED;
			key_buffer++;
			key_buffer_size--;
		}
		*key_buffer_length = opaque_key_size;
		kmu_opaque_key_buffer *key = (kmu_opaque_key_buffer *)key_buffer;
		unsigned int slot_count;

		key->key_usage_scheme = metadata.key_usage_scheme;

		psa_status = get_kmu_slot_count(metadata, attributes, &slot_count);
		if (psa_status != PSA_SUCCESS) {
			return psa_status;
		}
		/* Also keeps slot_count within the 3-bit number_of_slots field. */
		if (slot_count * CRACEN_KMU_SLOT_KEY_SIZE > CRACEN_KMU_PUSH_AREA_SIZE) {
			return PSA_ERROR_NOT_SUPPORTED;
		}
		key->number_of_slots = slot_count;

		key->slot_id = slot_number;
	} else {
		return PSA_ERROR_BUFFER_TOO_SMALL;
	}

	/* ECC keys are getting loading into the key buffer like volatile keys */
	if (IS_ENABLED(PSA_NEED_CRACEN_ASYMMETRIC_SIGNATURE_ANY_ECC) &&
	    PSA_KEY_TYPE_IS_ECC(key_type)) {
		return push_kmu_key_to_ram(key_buffer, key_buffer_size);
	}

	/* HMAC keys are getting loading into the key buffer like volatile keys */
	if (IS_ENABLED(PSA_NEED_CRACEN_HMAC) && key_type == PSA_KEY_TYPE_HMAC) {
		return push_kmu_key_to_ram(key_buffer, key_buffer_size);
	}

	return PSA_SUCCESS;
}
