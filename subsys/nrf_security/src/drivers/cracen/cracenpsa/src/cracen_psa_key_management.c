/*
 * Copyright (c) 2023 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <cracen_psa_key_management.h>

#include <cracen/common.h>
#include <cracen/statuscodes.h>
#include <cracen/cracen_kmu.h>
#include <cracen_psa.h>
#include <cracen_psa_ctr_drbg.h>
#include <cracen_psa_ikg.h>
#include <internal/ecc/cracen_ecc_key_management.h>
#include <internal/ml_dsa/cracen_ml_dsa_key_management.h>
#include <internal/ml_kem/cracen_ml_kem_key_management.h>
#include <internal/rsa/cracen_rsa_key_management.h>
#include <internal/pake/cracen_wpa3_key_management.h>
#include <internal/pake/cracen_spake2p_key_management.h>
#include <internal/pake/cracen_srp_key_management.h>
#include <cracen_psa_builtin_key_policy.h>
#include <nrf_security_mutexes.h>
#include <stddef.h>
#include <string.h>
#include <zephyr/sys/__assert.h>

extern nrf_security_mutex_t cracen_mutex_symmetric;

psa_status_t cracen_export_public_key(const psa_key_attributes_t *attributes,
				      const uint8_t *key_buffer, size_t key_buffer_size,
				      uint8_t *data, size_t data_size, size_t *data_length)
{
	__ASSERT_NO_MSG(data);
	__ASSERT_NO_MSG(data_length);

	psa_key_type_t key_type = psa_get_key_type(attributes);
	*data_length = 0;

	if (data_size == 0) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	if (IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_ECC_KEY_PAIR_EXPORT) &&
	    PSA_KEY_TYPE_IS_ECC_KEY_PAIR(key_type)) {
		return cracen_export_ecc_public_key_from_keypair(attributes, key_buffer,
								 key_buffer_size, data, data_size,
								 data_length);
	} else if (IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_ECC_PUBLIC_KEY) &&
		   PSA_KEY_TYPE_IS_ECC_PUBLIC_KEY(key_type)) {
		return cracen_export_ecc_key(key_buffer, key_buffer_size, data,
					     data_size, data_length);
	}

	if (IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_SPAKE2P_KEY_PAIR_EXPORT_SECP_R1_256)) {
		if (PSA_KEY_TYPE_IS_SPAKE2P_KEY_PAIR(key_type)) {
			return cracen_export_spake2p_public_key_from_keypair(attributes, key_buffer,
									     key_buffer_size, data,
									     data_size,
									     data_length);
		} else if (PSA_KEY_TYPE_IS_SPAKE2P_PUBLIC_KEY(key_type)) {
			return cracen_export_ecc_key(key_buffer, key_buffer_size, data,
						     data_size, data_length);
		} else {
			/* For compliance */
		}
	}

	if (key_type == PSA_KEY_TYPE_RSA_KEY_PAIR &&
	    IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_RSA_KEY_PAIR_EXPORT)) {
		return cracen_export_rsa_public_key_from_keypair(attributes,
								 key_buffer, key_buffer_size,
								 data, data_size, data_length);
	} else if (key_type == PSA_KEY_TYPE_RSA_PUBLIC_KEY &&
		   IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_RSA_PUBLIC_KEY)) {
		return cracen_rsa_export_public_key(attributes, key_buffer, key_buffer_size, data,
						    data_size, data_length);
	} else {
		/* For compliance */
	}

	if (IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_ML_DSA_KEY_PAIR_EXPORT) &&
	    key_type == PSA_KEY_TYPE_ML_DSA_KEY_PAIR) {
		return cracen_export_ml_dsa_public_key_from_keypair(attributes,
								    key_buffer, key_buffer_size,
								    data, data_size, data_length);
	} else if (IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_ML_DSA_PUBLIC_KEY) &&
		   key_type == PSA_KEY_TYPE_ML_DSA_PUBLIC_KEY) {
		return cracen_export_ml_dsa_public_key(key_buffer, key_buffer_size,
						       data, data_size, data_length);
	} else {
		/* For compliance */
	}

	if (key_type == PSA_KEY_TYPE_ML_KEM_KEY_PAIR &&
	    IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_ML_KEM_KEY_PAIR_EXPORT)) {
		return cracen_export_ml_kem_public_key_from_keypair(attributes,
								    key_buffer, key_buffer_size,
								    data, data_size, data_length);
	} else if (key_type == PSA_KEY_TYPE_ML_KEM_PUBLIC_KEY &&
		   IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_ML_KEM_PUBLIC_KEY)) {
		return cracen_export_ml_kem_public_key(attributes, key_buffer, key_buffer_size,
						       data, data_size, data_length);
	} else {
		/* For compliance */
	}

	return PSA_ERROR_NOT_SUPPORTED;
}

static psa_status_t import_key_for_kmu(const psa_key_attributes_t *attributes, const uint8_t *data,
				       size_t data_length, uint8_t *key_buffer,
				       size_t key_buffer_size, size_t *key_buffer_length,
				       size_t *key_bits)
{
	size_t opaque_key_size;
	psa_status_t status = PSA_ERROR_CORRUPTION_DETECTED;
	int slot_id =
		CRACEN_PSA_GET_KMU_SLOT(MBEDTLS_SVC_KEY_ID_GET_KEY_ID(psa_get_key_id(attributes)));
	psa_key_attributes_t stored_attributes;

	status = cracen_get_opaque_size(attributes, &opaque_key_size);
	if (status != PSA_SUCCESS) {
		return status;
	}

	if (key_buffer_size < opaque_key_size) {
		return PSA_ERROR_BUFFER_TOO_SMALL;
	}

	status = cracen_kmu_provision(attributes, slot_id, data, data_length);
	if (status != PSA_SUCCESS) {
		return status;
	}

	status = cracen_kmu_get_builtin_key(slot_id, &stored_attributes, key_buffer,
						key_buffer_size, key_buffer_length);
	if (status != PSA_SUCCESS) {
		psa_key_lifetime_t stored_lifetime;
		psa_drv_slot_number_t stored_slot;
		psa_status_t slot_status = PSA_ERROR_DOES_NOT_EXIST;

		/* The PSA core does not destroy a key whose import failed. Locked slots cannot be
		 * revoked, and the protected RAM invalidation slots are left as they are.
		 */
		if (slot_id != PROTECTED_RAM_INVALIDATION_DATA_SLOT1 &&
		    slot_id != PROTECTED_RAM_INVALIDATION_DATA_SLOT2) {
			slot_status = cracen_kmu_get_key_slot(psa_get_key_id(attributes),
							      &stored_lifetime, &stored_slot);
		}
		if (slot_status == PSA_SUCCESS &&
		    PSA_KEY_LIFETIME_GET_PERSISTENCE(stored_lifetime) !=
			    CRACEN_KEY_PERSISTENCE_READ_ONLY) {
			(void)cracen_kmu_destroy_key(attributes);
		}
		return status;
	}

	*key_bits = psa_get_key_bits(&stored_attributes);

	return status;
}

/* Run the same checks on the key data as an import to local storage does. */
static psa_status_t check_kmu_key_data(const psa_key_attributes_t *attributes,
				       const uint8_t *data, size_t data_length)
{
	psa_key_type_t key_type = psa_get_key_type(attributes);
	uint8_t key[PSA_KEY_EXPORT_ECC_PUBLIC_KEY_MAX_SIZE(PSA_VENDOR_ECC_MAX_CURVE_BITS)];
	size_t key_length;
	size_t key_bits;
	psa_status_t status = PSA_SUCCESS;

	if (IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_ECC_KEY_PAIR_IMPORT) &&
	    PSA_KEY_TYPE_IS_ECC_KEY_PAIR(key_type)) {
		status = cracen_import_ecc_private_key(attributes, data, data_length, key,
						       sizeof(key), &key_length, &key_bits);
	} else if (IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_ECC_PUBLIC_KEY) &&
		   PSA_KEY_TYPE_IS_ECC_PUBLIC_KEY(key_type)) {
		status = cracen_import_ecc_public_key(attributes, data, data_length, key,
						      sizeof(key), &key_length, &key_bits);
	} else {
		/* For compliance */
	}

	safe_memzero(key, sizeof(key));
	return status;
}

/* Provision a key to the KMU. The key data of an ECC key is checked when the import of that
 * key type is supported.
 */
static psa_status_t check_and_import_key_for_kmu(const psa_key_attributes_t *attributes,
						 const uint8_t *data, size_t data_length,
						 uint8_t *key_buffer, size_t key_buffer_size,
						 size_t *key_buffer_length, size_t *key_bits)
{
	/* The push area, plus the point format byte that is not pushed */
	uint8_t kmu_key_data[CRACEN_KMU_PUSH_AREA_SIZE + 1];
	psa_key_id_t key_id = MBEDTLS_SVC_KEY_ID_GET_KEY_ID(psa_get_key_id(attributes));
	psa_status_t status;

	*key_bits = 0;
	*key_buffer_length = 0;

	if (!IS_ENABLED(PSA_NEED_CRACEN_KMU_KEY_IMPORT)) {
		return PSA_ERROR_NOT_SUPPORTED;
	}

	if (key_buffer_size == 0) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	if (!CRACEN_PSA_KMU_KEY_ID_IS_CANONICAL(key_id)) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}

#ifdef CONFIG_CRACEN_PROVISION_PROT_RAM_INV_SLOTS_WITH_IMPORT
	int slot_id = CRACEN_PSA_GET_KMU_SLOT(key_id);

	if (slot_id == PROTECTED_RAM_INVALIDATION_DATA_SLOT1) {
		/* The key bits are required for the psa_import_key to succeed */
		*key_bits = 256;
		return cracen_provision_prot_ram_inv_slots();
	}
#endif
	status = cracen_kmu_check_attributes(attributes);
	if (status != PSA_SUCCESS) {
		return status;
	}

	if (!cracen_kmu_key_user_allowed(attributes)) {
		return PSA_ERROR_NOT_PERMITTED;
	}

	/* The caller can modify data while the key is imported. Copy it once, so that the
	 * key data that is checked is the key data that is provisioned.
	 */
	if (data_length > sizeof(kmu_key_data)) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}
	memcpy(kmu_key_data, data, data_length);

	status = check_kmu_key_data(attributes, kmu_key_data, data_length);
	if (status != PSA_SUCCESS) {
		safe_memzero(kmu_key_data, sizeof(kmu_key_data));
		return status;
	}

	status = import_key_for_kmu(attributes, kmu_key_data, data_length, key_buffer,
				    key_buffer_size, key_buffer_length, key_bits);
	safe_memzero(kmu_key_data, sizeof(kmu_key_data));
	return status;
}

/* Whether the import of an ECC key of this type, which checks the key data, is supported.
 * Other key types are not affected.
 */
static bool ecc_key_import_supported(psa_key_type_t key_type)
{
	if (PSA_KEY_TYPE_IS_ECC_KEY_PAIR(key_type)) {
		return IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_ECC_KEY_PAIR_IMPORT);
	}

	if (PSA_KEY_TYPE_IS_ECC_PUBLIC_KEY(key_type)) {
		return IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_ECC_PUBLIC_KEY);
	}

	return true;
}

psa_status_t cracen_import_key(const psa_key_attributes_t *attributes, const uint8_t *data,
			       size_t data_length, uint8_t *key_buffer, size_t key_buffer_size,
			       size_t *key_buffer_length, size_t *key_bits)
{
	__ASSERT_NO_MSG(key_buffer);
	__ASSERT_NO_MSG(key_buffer_length);
	__ASSERT_NO_MSG(key_bits);

	psa_key_type_t key_type = psa_get_key_type(attributes);
	*key_bits = 0;
	*key_buffer_length = 0;

	if (key_buffer_size == 0) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	psa_key_location_t location =
		PSA_KEY_LIFETIME_GET_LOCATION(psa_get_key_lifetime(attributes));

	if (IS_ENABLED(PSA_NEED_CRACEN_KMU_KEY_IMPORT) &&
	    location == PSA_KEY_LOCATION_CRACEN_KMU) {
		/* Without the import support the key data cannot be checked, and an import of the
		 * same key to local storage is not supported either. Key generation and copy
		 * provision valid keys with check_and_import_key_for_kmu() directly.
		 */
		if (!ecc_key_import_supported(key_type)) {
			return PSA_ERROR_NOT_SUPPORTED;
		}

		return check_and_import_key_for_kmu(attributes, data, data_length, key_buffer,
						    key_buffer_size, key_buffer_length, key_bits);
	}

	if (location != PSA_KEY_LOCATION_LOCAL_STORAGE) {
		return PSA_ERROR_NOT_SUPPORTED;
	}

	if (IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_ECC_KEY_PAIR_IMPORT) &&
	    PSA_KEY_TYPE_IS_ECC_KEY_PAIR(key_type)) {
		return cracen_import_ecc_private_key(attributes, data, data_length, key_buffer,
					      key_buffer_size, key_buffer_length, key_bits);

	}

	if (IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_ECC_PUBLIC_KEY) &&
	    PSA_KEY_TYPE_IS_ECC_PUBLIC_KEY(key_type)) {
		return cracen_import_ecc_public_key(attributes, data, data_length, key_buffer,
						    key_buffer_size, key_buffer_length, key_bits);
	}

	if (PSA_KEY_TYPE_IS_RSA(key_type) &&
	    IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_RSA_KEY_PAIR_IMPORT)) {
		return cracen_import_rsa_key(attributes, data, data_length,
					     key_buffer, key_buffer_size,
					     key_buffer_length, key_bits);
	}

	if (IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_ML_DSA_PUBLIC_KEY) &&
	    key_type == PSA_KEY_TYPE_ML_DSA_PUBLIC_KEY) {
		return cracen_import_ml_dsa_public_key(attributes, data, data_length,
						       key_buffer, key_buffer_size,
						       key_buffer_length, key_bits);
	}

	if (IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_ML_DSA_KEY_PAIR_IMPORT) &&
	    key_type == PSA_KEY_TYPE_ML_DSA_KEY_PAIR) {
		return cracen_import_ml_dsa_key_pair(attributes, data, data_length, key_buffer,
						     key_buffer_size, key_buffer_length, key_bits);
	}

	if (IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_ML_KEM_KEY_PAIR_IMPORT) &&
	    key_type == PSA_KEY_TYPE_ML_KEM_KEY_PAIR) {
		return cracen_import_ml_kem_private_key(attributes, data, data_length, key_buffer,
						key_buffer_size, key_buffer_length, key_bits);
	}

	if (IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_ML_KEM_PUBLIC_KEY) &&
	    key_type == PSA_KEY_TYPE_ML_KEM_PUBLIC_KEY) {
		return cracen_import_ml_kem_public_key(attributes, data, data_length,
						       key_buffer, key_buffer_size,
						       key_buffer_length, key_bits);
	}

	if (PSA_KEY_TYPE_IS_SPAKE2P(key_type) && IS_ENABLED(PSA_NEED_CRACEN_SPAKE2P)) {
		return cracen_import_spake2p_key(attributes, data, data_length, key_buffer,
						 key_buffer_size, key_buffer_length, key_bits);
	}

	if (PSA_KEY_TYPE_IS_SRP(key_type) && IS_ENABLED(PSA_NEED_CRACEN_SRP_6)) {
		return cracen_import_srp_key(attributes, data, data_length,
					     key_buffer, key_buffer_size,
					     key_buffer_length, key_bits);
	}

	if (PSA_KEY_TYPE_IS_WPA3_SAE_ECC(key_type) && IS_ENABLED(PSA_NEED_CRACEN_WPA3_SAE)) {
		return cracen_import_wpa3_sae_pt_key(attributes, data, data_length,
						     key_buffer, key_buffer_size,
						     key_buffer_length, key_bits);
	}

	return PSA_ERROR_NOT_SUPPORTED;
}

static psa_status_t generate_key_for_kmu(const psa_key_attributes_t *attributes,
					 uint8_t *key_buffer, size_t key_buffer_size,
					 size_t *key_buffer_length)
{
	psa_key_type_t key_type = psa_get_key_type(attributes);
	uint8_t key[CRACEN_KMU_MAX_KEY_SIZE];
	size_t key_bits;
	size_t key_size;
	psa_status_t status = PSA_ERROR_CORRUPTION_DETECTED;

	key_size = PSA_BITS_TO_BYTES(psa_get_key_bits(attributes));
	if (key_size > sizeof(key)) {
		return PSA_ERROR_NOT_SUPPORTED;
	}

	if (PSA_KEY_TYPE_IS_ECC_KEY_PAIR(key_type) &&
	    IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_ECC_KEY_PAIR_GENERATE)) {
		status = cracen_generate_ecc_private_key(attributes, key,
							 key_size, key_buffer_length);
		if (status != PSA_SUCCESS) {
			return status;
		}
	} else if (key_type == PSA_KEY_TYPE_AES || key_type == PSA_KEY_TYPE_HMAC ||
		   key_type == PSA_KEY_TYPE_CHACHA20) {
		status = cracen_get_random(NULL, key, key_size);
	} else {
		return PSA_ERROR_NOT_SUPPORTED;
	}

	if (status != PSA_SUCCESS) {
		goto cleanup;
	}

	status = check_and_import_key_for_kmu(attributes, key, key_size, key_buffer,
					      key_buffer_size, key_buffer_length, &key_bits);

cleanup:
	safe_memzero(key, sizeof(key));
	return status;
}

psa_status_t cracen_generate_key(const psa_key_attributes_t *attributes, uint8_t *key_buffer,
				 size_t key_buffer_size, size_t *key_buffer_length)
{
	__ASSERT_NO_MSG(key_buffer);
	__ASSERT_NO_MSG(key_buffer_length);

	psa_key_type_t key_type = psa_get_key_type(attributes);
	psa_key_location_t location =
		PSA_KEY_LIFETIME_GET_LOCATION(psa_get_key_lifetime(attributes));

	if (IS_ENABLED(PSA_NEED_CRACEN_KMU_KEY_GENERATE) &&
	    location == PSA_KEY_LOCATION_CRACEN_KMU) {
		psa_status_t status = cracen_kmu_check_attributes(attributes);

		if (status != PSA_SUCCESS) {
			return status;
		}

		if (!cracen_kmu_key_user_allowed(attributes)) {
			return PSA_ERROR_NOT_PERMITTED;
		}
		return generate_key_for_kmu(attributes, key_buffer, key_buffer_size,
					    key_buffer_length);
	}

	if (location != PSA_KEY_LOCATION_LOCAL_STORAGE) {
		return PSA_ERROR_NOT_SUPPORTED;
	}

	if (key_buffer_size == 0) {
		return PSA_ERROR_INVALID_ARGUMENT;
	}

	if (PSA_KEY_TYPE_IS_ECC_KEY_PAIR(key_type) &&
	    IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_ECC_KEY_PAIR_GENERATE)) {
		return cracen_generate_ecc_private_key(attributes, key_buffer, key_buffer_size,
						       key_buffer_length);
	}

	if (key_type == PSA_KEY_TYPE_RSA_KEY_PAIR &&
	    IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_RSA_KEY_PAIR_GENERATE)) {
		return cracen_generate_rsa_private_key(attributes, key_buffer, key_buffer_size,
						       key_buffer_length);
	}

	return PSA_ERROR_NOT_SUPPORTED;
}

psa_status_t cracen_get_builtin_key(psa_drv_slot_number_t slot_number,
				    psa_key_attributes_t *attributes, uint8_t *key_buffer,
				    size_t key_buffer_size, size_t *key_buffer_length)
{
	/* According to the PSA Crypto Driver specification, the PSA core will set the `id`
	 * and the `lifetime` field of the attribute struct. We will fill all the other
	 * attributes, and update the `lifetime` field to be more specific.
	 */

	switch (slot_number) {
	case CRACEN_BUILTIN_IDENTITY_KEY_ID:
	case CRACEN_BUILTIN_MKEK_ID:
	case CRACEN_BUILTIN_MEXT_ID:
		if (IS_ENABLED(CONFIG_CRACEN_IKG)) {
			return cracen_ikg_get_builtin_key(slot_number, attributes, key_buffer,
							  key_buffer_size, key_buffer_length);
		} else {
			return PSA_ERROR_NOT_SUPPORTED;
		}
	default:
		if (IS_ENABLED(PSA_NEED_CRACEN_KMU_DRIVER)) {
			if (!cracen_kmu_key_user_allowed(attributes)) {
				return PSA_ERROR_NOT_PERMITTED;
			}
			return cracen_kmu_get_builtin_key(slot_number, attributes, key_buffer,
							  key_buffer_size, key_buffer_length);
		} else {
			return PSA_ERROR_DOES_NOT_EXIST;
		}
	}
}

psa_status_t cracen_get_key_slot(mbedtls_svc_key_id_t key_id, psa_key_lifetime_t *lifetime,
				 psa_drv_slot_number_t *slot_number)
{
	switch (MBEDTLS_SVC_KEY_ID_GET_KEY_ID(key_id)) {
	case CRACEN_BUILTIN_IDENTITY_KEY_ID:
		*slot_number = CRACEN_BUILTIN_IDENTITY_KEY_ID;
		break;
	case CRACEN_BUILTIN_MKEK_ID:
		*slot_number = CRACEN_BUILTIN_MKEK_ID;
		break;
	case CRACEN_BUILTIN_MEXT_ID:
		*slot_number = CRACEN_BUILTIN_MEXT_ID;
		break;
	default:
		if (IS_ENABLED(PSA_NEED_CRACEN_KMU_DRIVER)) {
			return cracen_kmu_get_key_slot(key_id, lifetime, slot_number);
		} else {
			return PSA_ERROR_DOES_NOT_EXIST;
		}
	}

	*lifetime = PSA_KEY_LIFETIME_FROM_PERSISTENCE_AND_LOCATION(CRACEN_KEY_PERSISTENCE_READ_ONLY,
								   PSA_KEY_LOCATION_CRACEN);

	return PSA_SUCCESS;
}

static psa_status_t kmu_push_and_get_key(const uint8_t *kmu_key, uint8_t *pushed_key_buffer,
					 size_t pushed_key_buffer_size)
{
	int nested_err;
	int sx_status;

	if (pushed_key_buffer_size > CRACEN_KMU_PUSH_AREA_SIZE) {
		return PSA_ERROR_BUFFER_TOO_SMALL;
	}

	/* The kmu_push_area is guarded by the symmetric mutex since it is the most common
	 * use case. Here the decision was to avoid defining another mutex to handle the
	 * push buffer for the rest of the use cases.
	 */
	nrf_security_mutex_lock(cracen_mutex_symmetric);
	sx_status = cracen_kmu_prepare_key(kmu_key);
	if (sx_status == SX_OK) {
		memcpy(pushed_key_buffer, kmu_push_area, pushed_key_buffer_size);
	}

	nested_err = cracen_kmu_clean_key(kmu_key);

	nrf_security_mutex_unlock(cracen_mutex_symmetric);
	sx_status = sx_handle_nested_error(nested_err, sx_status);

	return silex_statuscodes_to_psa(sx_status);
}

psa_status_t cracen_export_key(const psa_key_attributes_t *attributes, const uint8_t *key_buffer,
			       size_t key_buffer_size, uint8_t *data, size_t data_size,
			       size_t *data_length)
{
	psa_status_t psa_status;
	size_t key_out_size;

	/* The keys will already be in the key buffer as they got loaded there by a previous
	 *  call to cracen_get_builtin_key or cached in the memory.
	 */
	psa_key_type_t key_type = psa_get_key_type(attributes);
	psa_ecc_family_t ecc_fam = PSA_KEY_TYPE_ECC_GET_FAMILY(key_type);

	if (IS_ENABLED(PSA_NEED_CRACEN_KEY_TYPE_ML_KEM_KEY_PAIR_EXPORT) &&
	    key_type == PSA_KEY_TYPE_ML_KEM_KEY_PAIR) {
		return cracen_export_ml_kem_key(attributes, key_buffer, key_buffer_size,
						data, data_size, data_length);
	}

	if (ecc_fam == PSA_ECC_FAMILY_TWISTED_EDWARDS ||
	    ecc_fam == PSA_ECC_FAMILY_MONTGOMERY ||
	    ecc_fam == PSA_ECC_FAMILY_SECP_R1 ||
	    key_type == PSA_KEY_TYPE_HMAC) {
		if (key_buffer_size > data_size) {
			return PSA_ERROR_BUFFER_TOO_SMALL;
		}
		memcpy(data, key_buffer, key_buffer_size);
		*data_length = key_buffer_size;
		return PSA_SUCCESS;
	}

	key_out_size = PSA_BITS_TO_BYTES(psa_get_key_bits(attributes));
	if (key_out_size > data_size) {
		return PSA_ERROR_BUFFER_TOO_SMALL;
	}

	psa_status = kmu_push_and_get_key(key_buffer, data, key_out_size);
	if (psa_status == PSA_SUCCESS) {
		*data_length = key_out_size;
	}

	return psa_status;
}

psa_status_t cracen_copy_key(psa_key_attributes_t *attributes, const uint8_t *source_key,
			     size_t source_key_length, uint8_t *target_key_buffer,
			     size_t target_key_buffer_size, size_t *target_key_buffer_length)
{
	size_t key_bits;
	psa_status_t psa_status = PSA_ERROR_CORRUPTION_DETECTED;
	size_t key_size = PSA_BITS_TO_BYTES(psa_get_key_bits(attributes));
	psa_key_type_t key_type;
	uint8_t local_key_buffer[CRACEN_KMU_PUSH_AREA_SIZE];

	/* PSA core only invokes this if source location matches target location.
	 * Whether copy usage is allowed has been validated at this point.
	 */
	key_type = psa_get_key_type(attributes);
	if (PSA_KEY_TYPE_IS_ECC(key_type) || key_type == PSA_KEY_TYPE_HMAC) {
		/* The source key is valid, so it is copied also without the ECC import support. */
		if (PSA_KEY_LIFETIME_GET_LOCATION(psa_get_key_lifetime(attributes)) ==
		    PSA_KEY_LOCATION_CRACEN_KMU) {
			return check_and_import_key_for_kmu(attributes, source_key,
							    source_key_length, target_key_buffer,
							    target_key_buffer_size,
							    target_key_buffer_length, &key_bits);
		}
		return cracen_import_key(attributes, source_key, source_key_length,
					 target_key_buffer, target_key_buffer_size,
					 target_key_buffer_length, &key_bits);
	}

	psa_status = kmu_push_and_get_key(source_key, local_key_buffer, key_size);
	if (psa_status != PSA_SUCCESS) {
		return psa_status;
	}

	psa_status = cracen_import_key(attributes, local_key_buffer, key_size, target_key_buffer,
				       target_key_buffer_size, target_key_buffer_length, &key_bits);
	safe_memzero(local_key_buffer, key_size);

	return psa_status;
}

psa_status_t cracen_destroy_key(const psa_key_attributes_t *attributes)
{
	return cracen_kmu_destroy_key(attributes);
}

psa_status_t cracen_derive_key(const psa_key_attributes_t *attributes, const uint8_t *input,
			       size_t input_length, uint8_t *key, size_t key_size,
			       size_t *key_length)
{
	psa_key_type_t key_type = psa_get_key_type(attributes);
	psa_key_location_t location =
		PSA_KEY_LIFETIME_GET_LOCATION(psa_get_key_lifetime(attributes));

	/* This is called from psa_key_derivation_output_key(), the arguments we
	 * receive here are for the newly-created key, so check that we are allowed
	 * to create that new key.
	 */
	if (IS_ENABLED(PSA_NEED_CRACEN_KMU_DRIVER) &&
	    location == PSA_KEY_LOCATION_CRACEN_KMU &&
	    !cracen_kmu_key_user_allowed(attributes)) {
		return PSA_ERROR_NOT_PERMITTED;
	}

	if (PSA_KEY_TYPE_IS_SPAKE2P_KEY_PAIR(key_type) && IS_ENABLED(PSA_NEED_CRACEN_SPAKE2P)) {
		return cracen_derive_spake2p_key(attributes, input, input_length, key,
						 key_length);
	}

	if (PSA_KEY_TYPE_IS_WPA3_SAE_ECC(key_type) && IS_ENABLED(PSA_NEED_CRACEN_WPA3_SAE)) {
		return cracen_derive_wpa3_sae_pt_key(attributes, input, input_length, key, key_size,
						     key_length);
	}

	return PSA_ERROR_NOT_SUPPORTED;
}
